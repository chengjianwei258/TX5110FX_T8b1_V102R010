/*
 * Device handling thread implementation for mac80211 altobeam APOLLO drivers
 *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 * Based on:
 * Atbm UMAC CW1200 driver, which is
 * Copyright (c) 2010, ST-Ericsson
 * Author: Ajitpal Singh <ajitpal.singh@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
//#undef CONFIG_ATBM_APOLLO_USE_GPIO_IRQ
#include <net/atbm_mac80211.h>
#include <linux/kthread.h>
#include <linux/prefetch.h>
#include <linux/cpufreq.h>


#include "apollo.h"
#include "bh.h"
#include "hwio.h"
#include "wsm.h"
#include "sbus.h"
#include "debug.h"
#include "apollo_plat.h"
#include "sta.h"
#include "ap.h"
#include "scan.h"
#if defined(CONFIG_ATBM_APOLLO_BH_DEBUG)
#define bh_printk  atbm_printk_always
#else
#define bh_printk(...)
#endif
#define IS_SMALL_MSG(wsm_id) (wsm_id & 0x1000)
static int atbm_bh(void *arg);
extern void atbm_monitor_pc(struct atbm_common *hw_priv);

int atbm_bh_read_ctrl_reg(struct atbm_common *hw_priv,
					  u16 *ctrl_reg);
int atbm_bh_read_ctrl_reg_unlock(struct atbm_common *hw_priv,
					  u16 *ctrl_reg);

typedef int (*reed_ctrl_handler_t)(struct atbm_common *hw_priv,u16 *ctrl_reg);
typedef int (*reed_data_handler_t)(struct atbm_common *hw_priv, void *buf, u32 buf_len);
extern  bool atbm_sdio_wait_enough_space(struct atbm_common	*hw_priv,u32 n_needs);
extern  bool atbm_sdio_have_enough_space(struct atbm_common	*hw_priv,u32 n_needs);

/* TODO: Verify these numbers with WSM specification. */
#define DOWNLOAD_BLOCK_SIZE_WR	(0x4000 - 4)
/* an SPI message cannot be bigger than (2"12-1)*2 bytes
 * "*2" to cvt to bytes */
#define MAX_SZ_RD_WR_BUFFERS	(DOWNLOAD_BLOCK_SIZE_WR*2)
#define PIGGYBACK_CTRL_REG	(2)
#define EFFECTIVE_BUF_SIZE	(MAX_SZ_RD_WR_BUFFERS - PIGGYBACK_CTRL_REG)
#define ATBM_MAX_OVERFLOW_SIZE	(1024)
typedef int (*atbm_wsm_handler)(struct atbm_common *hw_priv,
	u8 *data, size_t size);

#ifdef MCAST_FWDING
int wsm_release_buffer_to_fw(struct atbm_vif *priv, int count);
#endif
/*Os wake lock*/
#define ATBM_OS_WAKE_LOCK(WAKELOCK)			atbm_os_wake_lock(WAKELOCK)
#define ATBM_OS_WAKE_UNLOCK(WAKELOCK)		atbm_os_wake_unlock(WAKELOCK)
/*BH wake lock*/
#define ATBM_BH_WAKE_LOCK(WAKELOCK)         atbm_bh_wake_lock(WAKELOCK)
#define ATBM_BH_WAKE_UNLOCK(WAKELOCK)         atbm_bh_wake_unlock(WAKELOCK)
int atbm_os_check_wakelock(struct atbm_common *hw_priv)
{
	if (!hw_priv)
		return 0;
#ifdef CONFIG_HAS_WAKELOCK
	/* Indicate to the SD Host to avoid going to suspend if internal locks are up */
	if (wake_lock_active(&hw_priv->hw_wake) ||
		(wake_lock_active(&hw_priv->bh_wake)))
		return 1;
#endif
	return 0;
}

int atbm_os_wake_lock(struct atbm_common *hw_priv)
{
	unsigned long flags;
	int ret = 0;
	ret=atbm_os_check_wakelock(hw_priv);
	if(ret){
		return 0;
	}
	if (hw_priv) {
		spin_lock_irqsave(&hw_priv->wakelock_spinlock, flags);
		if (hw_priv->wakelock_hw_counter == 0) {
#ifdef CONFIG_HAS_WAKELOCK
			wake_lock(&hw_priv->hw_wake);
#elif defined(SDIO_BUS) && (LINUX_VERSION_CODE > KERNEL_VERSION(2, 6, 36))
			//pm_stay_awake(hw_priv);
#endif
		}
		hw_priv->wakelock_hw_counter++;
		ret = hw_priv->wakelock_hw_counter;
		spin_unlock_irqrestore(&hw_priv->wakelock_spinlock, flags);
	}
	return ret;
}

int atbm_os_wake_unlock(struct atbm_common *hw_priv)
{
	unsigned long flags;
	int ret = 0;

	if (hw_priv) {
		spin_lock_irqsave(&hw_priv->wakelock_spinlock, flags);
		if (hw_priv->wakelock_hw_counter > 0) {
			hw_priv->wakelock_hw_counter--;
			if (hw_priv->wakelock_hw_counter == 0) {
#ifdef CONFIG_HAS_WAKELOCK
				wake_unlock(&hw_priv->hw_wake);
#elif defined(SDIO_BUS) && (LINUX_VERSION_CODE > KERNEL_VERSION(2, 6, 36))
				//pm_relax(hw_priv);
#endif
			}
			ret = hw_priv->wakelock_hw_counter;
		}
		spin_unlock_irqrestore(&hw_priv->wakelock_spinlock, flags);
	}
	return ret;
}
int atbm_bh_wake_lock(struct atbm_common *hw_priv)
{
	unsigned long flags;
	int ret;
	ret=atbm_os_check_wakelock(hw_priv);
	if(ret){
		return 0;
	}
	if (hw_priv) {
		spin_lock_irqsave(&hw_priv->wakelock_spinlock, flags);
		if (hw_priv->wakelock_bh_counter == 0) {
#ifdef CONFIG_HAS_WAKELOCK
			wake_lock(&hw_priv->bh_wake);
#elif defined(SDIO_BUS) && (LINUX_VERSION_CODE > KERNEL_VERSION(2, 6, 36))
			//pm_stay_awake(hw_priv);
#endif		
			hw_priv->wakelock_bh_counter++;
		}
		spin_unlock_irqrestore(&hw_priv->wakelock_spinlock, flags);
	}
	return 0;
}

void atbm_bh_wake_unlock(struct atbm_common *hw_priv)
{
	unsigned long flags;
	if (hw_priv) {
		spin_lock_irqsave(&hw_priv->wakelock_spinlock, flags);
		if (hw_priv->wakelock_bh_counter > 0) {
			hw_priv->wakelock_bh_counter = 0;
#ifdef CONFIG_HAS_WAKELOCK
		wake_unlock(&hw_priv->bh_wake);
#elif defined(SDIO_BUS) && (LINUX_VERSION_CODE > KERNEL_VERSION(2, 6, 36))
		//pm_relax(hw_priv);
#endif
		}
		spin_unlock_irqrestore(&hw_priv->wakelock_spinlock, flags);
	}

}
int atbm_register_bh(struct atbm_common *hw_priv)
{
	int err = 0;
	struct sched_param param = { .sched_priority = 1 };
	atbm_printk_init("[BH] register.\n");
	BUG_ON(hw_priv->bh_thread);
	atomic_set(&hw_priv->bh_rx, 0);
	atomic_set(&hw_priv->bh_tx, 0);
	atomic_set(&hw_priv->bh_term, 0);
	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUMED);
	hw_priv->buf_id_tx = 0;
	hw_priv->buf_id_rx = 0;
	init_waitqueue_head(&hw_priv->bh_wq);
	init_waitqueue_head(&hw_priv->bh_evt_wq);
	hw_priv->bh_thread = kthread_create(&atbm_bh, hw_priv, ieee80211_alloc_name(hw_priv->hw,"atbm_bh"));
	if (IS_ERR(hw_priv->bh_thread)) {
		err = PTR_ERR(hw_priv->bh_thread);
		hw_priv->bh_thread = NULL;
	} else {
#if (LINUX_VERSION_CODE > KERNEL_VERSION(5, 9, 0))
        	sched_set_fifo_low(current);
#else
		WARN_ON(sched_setscheduler(hw_priv->bh_thread,
			SCHED_FIFO, &param));
#endif
#ifdef HAS_PUT_TASK_STRUCT
		get_task_struct(hw_priv->bh_thread);
#endif
		wake_up_process(hw_priv->bh_thread);
	}
	return err;
}

/*
static void atbm_hw_buff_reset(struct atbm_common *hw_priv)
{
	int i;
	hw_priv->wsm_tx_seq = 0;
	hw_priv->buf_id_tx = 0;
	hw_priv->wsm_rx_seq = 0;
	hw_priv->hw_bufs_used = 0;
	hw_priv->save_buf = NULL;
	hw_priv->save_buf_len = 0;
	hw_priv->save_buf_vif_selected = -1;
	hw_priv->buf_id_rx = 0;
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++)
		hw_priv->hw_bufs_used_vif[i] = 0;
}
*/

void atbm_unregister_bh(struct atbm_common *hw_priv)
{
	struct task_struct *thread = hw_priv->bh_thread;
	if (WARN_ON(!thread))
		return;

	hw_priv->bh_thread = NULL;
	atbm_printk_exit( "[BH] unregister.\n");
	atomic_add(1, &hw_priv->bh_term);
	wake_up(&hw_priv->bh_wq);
	kthread_stop(thread);
#ifdef HAS_PUT_TASK_STRUCT
	put_task_struct(thread);
#endif
}
static void atbm_sdio_napi_sched(struct wsm_rx_encap *encap)
{
	if(encap->gro_flush){
		ieee80211_napi_sched(encap->hw_priv->hw);
	}else {
		struct sk_buff *skb_flush;

		skb_flush = atbm_alloc_skb(0,GFP_KERNEL);

		if(unlikely(!skb_flush)){
			WARN_ON(1);
			return;
		}
		skb_flush->pkt_type = ATBM_RX_WSM_GRO_FLUSH;
		
		encap->rx_func(encap,skb_flush);
	}
}
/**
 * @brief SDIO 接收数据读取和处理函数
 * 
 * @details 此函数负责从 SDIO 控制寄存器读取数据长度，然后从 SDIO 读取数据到 skb 缓冲区，
 *          验证数据合法性，检查序列号，并调用 atbm_rx_tasklet_process_encap() 处理接收数据。
 *          支持 Piggyback 机制，可以连续读取多个数据包。
 * 
 * **处理流程**:
 * 1. **读取数据长度**: 从控制寄存器读取 read_len_lsb 和 read_len_msb，计算总长度
 * 2. **验证数据长度**: read_len >= sizeof(struct wsm_hdr) && read_len <= EFFECTIVE_BUF_SIZE
 * 3. **计算对齐长度**: 按 SDIO_BLOCK_SIZE 对齐分配长度
 * 4. **读取数据**: 从 SDIO 读取数据到预分配的 skb 缓冲区 (hw_priv->recv_skb)
 * 5. **设置帧类型**: skb->pkt_type = ATBM_RX_RAW_FRAME
 * 6. **设置 WSM 信息**: encap->wsm 和 encap->wsm_id
 * 7. **序列号检查**: 调用 atbm_rx_serial() 检查接收序列号
 * 8. **分发处理**: 调用 atbm_rx_tasklet_process_encap() 处理接收数据
 * 9. **Piggyback 检查**: 如果还有更多数据，继续读取下一个数据包
 * 
 * **线程上下文**:
 * - 调用上下文: SDIO 后台线程或中断处理上下文
 * - 线程切换: 通过 atbm_rx_tasklet_process_encap() → atbm_sdio_submit_recv_skb() 提交到 rx_frame_queue
 * 
 * **队列切换**:
 * - 从: SDIO 硬件接收缓冲区
 * - 到: 通过 atbm_sdio_submit_recv_skb() 提交到 rx_frame_queue
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含接收上下文信息
 *              - encap->hw_priv: 硬件私有数据指针
 *              - encap->rx_func: 接收处理函数指针（通常为 atbm_sdio_submit_recv_skb）
 * 
 * @return int
 *         - >= 0: 成功处理的接收帧数量
 *         - -1: 处理失败（错误）
 * 
 * @note 此函数支持 Piggyback 机制，可以连续读取多个数据包，提高接收效率
 * @note 如果序列号检查失败，会设置 HIF 错误状态并触发 BH halt
 * @note 数据读取使用预分配的 skb 缓冲区 (hw_priv->recv_skb)，避免频繁分配
 * 
 * @see atbm_rx_serial() - WSM 序列号检查函数
 * @see atbm_rx_tasklet_process_encap() - Tasklet 接收处理函数
 * @see atbm_sdio_submit_recv_skb() - SDIO 接收帧提交函数
 */
/**
 * @brief SDIO 数据读取处理函数，检测序列号错误和通信异常
 *
 * 此函数处理从 SDIO 接口读取的数据，包括检测数据长度异常、SDIO 读取失败
 * 和序列号错误，并在检测到错误时触发错误恢复流程。
 *
 * **执行流程**:
 * 1. **读取控制寄存器**: 从 SDIO 控制寄存器读取下一个数据包长度
 * 2. **检查数据长度**: 如果长度为 0，退出函数
 * 3. **验证数据长度**:
 *    - 如果 `read_len < sizeof(struct wsm_hdr)` 或 `read_len > EFFECTIVE_BUF_SIZE`，触发错误恢复
 * 4. **对齐数据长度**: 将数据长度对齐到 SDIO 块大小
 * 5. **读取数据**: 调用 `atbm_data_read_unlock()` 从 SDIO 读取数据
 *    - 如果读取失败，触发错误恢复
 * 6. **解析 WSM 头部**: 从数据中解析 WSM 头部和 ID
 * 7. **检查序列号**: 调用 `atbm_rx_serial()` 检查 RX 序列号
 *    - 如果序列号不连续（返回 false），触发错误恢复
 * 8. **处理数据包**: 调用 `atbm_rx_tasklet_process_encap()` 处理数据包
 * 9. **检查下一个数据包**: 从控制寄存器读取下一个数据包长度，如果有则继续处理
 *
 * **错误检测和触发**:
 * - **数据长度异常**:
 *   - `read_len < sizeof(struct wsm_hdr)` - 接收长度小于 WSM 头部大小
 *   - `read_len > EFFECTIVE_BUF_SIZE` - 接收长度超过有效缓冲区大小
 *   - 触发: `atbm_bh_halt(hw_priv)`
 * - **SDIO 读取失败**:
 *   - `atbm_data_read_unlock()` 返回错误（非 0）
 *   - 触发: `atbm_bh_halt(hw_priv)`
 * - **序列号错误**:
 *   - `atbm_rx_serial()` 返回 false（RX 序列号不连续）
 *   - 触发: `atbm_hif_status_set(1)` 和 `atbm_bh_halt(encap->hw_priv)`
 *
 * @param encap RX 封装结构指针，包含硬件私有数据指针
 *
 * @return 0 成功，负数表示失败
 *
 * @see atbm_rx_serial() - 检查 RX 序列号函数
 * @see atbm_bh_halt() - 触发错误恢复函数
 * @see atbm_data_read_unlock() - SDIO 数据读取函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
int atbm_sdio_process_read_data(struct wsm_rx_encap *encap)
{
	u32 read_len_lsb = 0;
	u32 read_len_msb = 0;
	u32 read_len;
	struct sk_buff *skb_rx = NULL;
	u16 ctrl_reg = 0;
	u32 alloc_len;
	u8 *data;
	int rx_continue_cnt = 0;
	struct atbm_common *hw_priv = encap->hw_priv;
	
rx_check:
	if (WARN_ON(atbm_bh_read_ctrl_reg_unlock(
			hw_priv, &ctrl_reg))){
			goto err;
	}

	read_len_lsb = (ctrl_reg & ATBM_HIFREG_CONT_NEXT_LEN_LSB_MASK)*2;
	read_len_msb = (ctrl_reg & ATBM_HIFREG_CONT_NEXT_LEN_MSB_MASK)*2;
	read_len=((read_len_msb>>2)+read_len_lsb);
	
	if (!read_len) {
		goto exit;
	}

rx_continue:
	if (WARN_ON((read_len < sizeof(struct wsm_hdr)) ||
			(read_len > EFFECTIVE_BUF_SIZE))) {
			atbm_printk_err("Invalid read len: %d,read_cnt(%d)\n",
				read_len,rx_continue_cnt);
		
		atbm_bh_halt(hw_priv);
		goto err;
	}
	/* Add SIZE of PIGGYBACK reg (CONTROL Reg)
	 * to the NEXT Message length + 2 Bytes for SKB */
	read_len = read_len + 2;
	alloc_len = read_len;
	if (alloc_len % SDIO_BLOCK_SIZE ) {
		alloc_len -= (alloc_len % SDIO_BLOCK_SIZE );
		alloc_len += SDIO_BLOCK_SIZE;
	}
	/* Check if not exceeding CW1200 capabilities */
	if (WARN_ON_ONCE(alloc_len > EFFECTIVE_BUF_SIZE)) {
		atbm_printk_err("Read aligned len: %d\n",
			alloc_len);
	}
	
	skb_rx = hw_priv->recv_skb;
	
	if (WARN_ON(!skb_rx)){
		goto err;
	}

	atbm_skb_trim(skb_rx, 0);
	data = skb_rx->data;
	
	if (WARN_ON(!data)){
		goto err;
	}
	
	if (WARN_ON(atbm_data_read_unlock(hw_priv, data, alloc_len))){
		atbm_bh_halt(hw_priv);
		goto err;
	}
	
	/* Piggyback */
	ctrl_reg = __le16_to_cpu(
		((__le16 *)data)[alloc_len / 2 - 1]);
	
	if(atbm_bh_is_term(hw_priv) || atomic_read(&hw_priv->bh_term)){
		goto err;
	}

	atbm_skb_put(skb_rx, read_len);
	
	rx_continue_cnt++;
	
	skb_rx->pkt_type = ATBM_RX_RAW_FRAME;
	
	encap->check_seq = true;
	encap->wsm = (struct wsm_hdr *)skb_rx->data;
	encap->wsm_id = (__le32_to_cpu(encap->wsm->id) & 0xFFF)  & (~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX));
	
	if (unlikely(WARN_ON(atbm_rx_serial(encap) == false))) {			
		atbm_hif_status_set(1);
		atbm_bh_halt(encap->hw_priv);
		goto err;
	}
	
	encap->check_seq = false;
	WARN_ON(atbm_rx_tasklet_process_encap(encap,skb_rx) == true);
	
	read_len_lsb = (ctrl_reg & ATBM_HIFREG_CONT_NEXT_LEN_LSB_MASK)*2;
	read_len_msb = (ctrl_reg & ATBM_HIFREG_CONT_NEXT_LEN_MSB_MASK)*2;
	
	read_len = ((read_len_msb>>2)+read_len_lsb);
	
	if(read_len)
		goto rx_continue;
	goto rx_check;
	
exit:
	if(rx_continue_cnt)
		atbm_sdio_napi_sched(encap);
	return rx_continue_cnt;
err:
	return -1;
}
/**
 * @brief SDIO 后台接收处理函数
 * 
 * @details 此函数是 SDIO 接口的后台接收处理函数，从 rx_frame_queue 队列获取接收帧，
 *          并调用 atbm_rx_tasklet_process_encap() 根据 pkt_type 分发处理。
 *          如果队列中还有数据，会继续处理直到队列为空。
 * 
 * **处理流程**:
 * 1. **初始化本地队列**: 创建本地 sk_buff_head 用于批量处理
 * 2. **设置运行标志**: 设置 hw_priv->bh_running = true
 * 3. **批量获取帧**: 从 rx_frame_queue 批量移动到本地队列
 * 4. **循环处理帧**:
 *    - 检查系统状态（bh_term, bh_error, bh_thread, atbm_pluged）
 *    - 如果状态异常，丢弃数据包并继续
 *    - 调用 atbm_rx_tasklet_process_encap() 根据 pkt_type 分发处理
 *    - 如果处理返回 false，说明是 GRO_FLUSH 帧，释放 skb
 * 5. **检查队列**: 如果队列中还有数据，继续处理（goto restart）
 * 6. **清除运行标志**: 设置 hw_priv->bh_running = false
 * 
 * **线程上下文**:
 * - 调用上下文: SDIO 后台线程上下文
 * - 无线程切换: 在当前上下文完成所有帧的处理
 * 
 * **队列切换**:
 * - 从: rx_frame_queue 队列
 * - 到: 通过 atbm_rx_tasklet_process_encap() 分发到相应的处理函数
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，包含硬件私有数据和队列信息
 * 
 * @note 此函数在 SDIO 后台线程上下文中被调用
 * @note 使用批量处理机制，减少锁竞争和提高处理效率
 * @note 如果系统状态异常（bh_term, bh_error 等），会丢弃所有待处理的帧
 * 
 * @see atbm_rx_tasklet_process_encap() - Tasklet 接收处理函数
 * @see atbm_sdio_submit_recv_skb() - SDIO 接收帧提交函数
 */
void atbm_sdio_rx_bh(struct atbm_common *hw_priv)
{
	struct wsm_rx_encap encap;
	struct sk_buff *skb ;
	struct sk_buff_head local_list;
	unsigned long flags;
	
	__atbm_skb_queue_head_init(&local_list);

	spin_lock_irqsave(&hw_priv->rx_frame_queue.lock,flags);
	hw_priv->bh_running  = true;
restart:	
	bh_printk("%s: restart\n",__func__);
	atbm_skb_queue_splice_tail_init(&hw_priv->rx_frame_queue, &local_list);
	spin_unlock_irqrestore(&hw_priv->rx_frame_queue.lock,flags);

	encap.hw_priv = hw_priv;
	encap.check_seq = false;
	
	while ((skb = __atbm_skb_dequeue(&local_list)) != NULL) {
		if(unlikely(atomic_read(&hw_priv->bh_term)|| hw_priv->bh_error || (hw_priv->bh_thread == NULL)||
		   (atomic_read(&hw_priv->atbm_pluged)==0)))
		{
			atbm_dev_kfree_skb(skb);
			continue;
		}
		
		if(atbm_rx_tasklet_process_encap(&encap,skb) == false){
			BUG_ON(skb->pkt_type != ATBM_RX_WSM_GRO_FLUSH);
			atbm_dev_kfree_skb(skb);
		}
	}	
	
	spin_lock_irqsave(&hw_priv->rx_frame_queue.lock,flags);
	if(!atbm_skb_queue_empty(&hw_priv->rx_frame_queue))
		goto restart;
	hw_priv->bh_running = false;
	spin_unlock_irqrestore(&hw_priv->rx_frame_queue.lock,flags);
}
void atbm_irq_handler(void *priv)
{
}
/**
 * @brief BH 线程休眠处理函数（SDIO 接口）
 * 
 * @details 挂起后台处理（Background Handler）线程，用于 SDIO 接口的休眠流程。
 *          设置挂起标志，唤醒 BH 线程，等待线程进入挂起状态，然后调用硬件接口的
 *          suspend 函数。
 * 
 * **主要步骤**:
 * 1. **设置挂起标志**: 设置 `hw_priv->bh_suspend = ATBM_APOLLO_BH_SUSPEND` 并唤醒 BH 线程
 * 2. **等待挂起完成**: 等待 BH 线程进入挂起状态（超时 60 秒）
 * 3. **调用硬件接口 suspend**: 如果硬件接口支持，调用 `sbus_bh_suspend()`
 * 
 * **线程上下文**:
 * - 调用上下文: 驱动层 WOW suspend 流程（`_atbm_wow_suspend()`）或 SDIO suspend 流程
 * - 可能阻塞: 是（等待 BH 线程挂起，最多 60 秒）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 0 成功，负数表示错误（-ETIMEDOUT 表示超时，-EINVAL 表示 BH 错误）
 * 
 * @note 此函数会等待 BH 线程主动进入挂起状态
 * @note 如果 BH 线程有错误（`bh_error`），会拒绝挂起并返回 -EINVAL
 * @note USB 接口有对应的实现（`hal_apollo/bh_usb.c:90`）
 * 
 * @see atbm_bh_resume() - BH 线程 resume 函数
 * @see atbm_bh_suspend() (USB) - USB 接口的 BH suspend 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_bh_suspend(struct atbm_common *hw_priv)
{
	int i =0;
	int ret = 0;
	struct atbm_vif *priv = NULL;
	atbm_printk_pm("[BH] try suspend.\n");
	if (hw_priv->bh_error) {
		atbm_printk_warn("BH error -- can't suspend\n");
		return -EINVAL;
	}
#ifdef MCAST_FWDING

 	atbm_for_each_vif(hw_priv, priv, i) {
		if (!priv)
			continue;
		if ( (priv->multicast_filter.enable)
			&& (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP) ) {
			wsm_release_buffer_to_fw(priv,
				(hw_priv->wsm_caps.numInpChBufs - 1));
			break;
		}
	}
#endif
	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_SUSPEND);
	wake_up(&hw_priv->bh_wq);
	ret = atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq, hw_priv->bh_error ||
		(ATBM_APOLLO_BH_SUSPENDED == atomic_read(&hw_priv->bh_suspend)),
		 60 * HZ,false) ? 0 : -ETIMEDOUT;
	
	if((ret == 0)&&(hw_priv->sbus_ops->sbus_bh_suspend))
		ret = hw_priv->sbus_ops->sbus_bh_suspend(hw_priv->sbus_priv);

	return ret;
}

/**
 * @brief BH 线程唤醒处理函数（SDIO 接口）
 * 
 * @details 恢复后台处理（Background Handler）线程，用于 SDIO 接口的唤醒流程。
 *          设置恢复标志，唤醒 BH 线程，然后调用硬件接口的 resume 函数。
 * 
 * **主要步骤**:
 * 1. **设置恢复标志**: 设置 `hw_priv->bh_suspend = ATBM_APOLLO_BH_RESUME` 并唤醒 BH 线程
 * 2. **调用硬件接口 resume**: 如果硬件接口支持，调用 `sbus_bh_resume()`
 * 
 * **线程上下文**:
 * - 调用上下文: 驱动层 WOW resume 流程（`atbm_wow_resume()`）或 SDIO resume 流程
 * - 可能阻塞: 否（立即返回）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 0 成功，负数表示错误（-EINVAL 表示 BH 错误）
 * 
 * @note 此函数会唤醒 BH 线程，线程会在下次循环时检测到恢复标志并继续运行
 * @note 如果 BH 线程有错误（`bh_error`），会拒绝恢复并返回 -EINVAL
 * @note USB 接口有对应的实现（`hal_apollo/bh_usb.c:106`）
 * 
 * @see atbm_bh_suspend() - BH 线程 suspend 函数
 * @see atbm_bh_resume() (USB) - USB 接口的 BH resume 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_bh_resume(struct atbm_common *hw_priv)
{
	int i =0;
	int ret;
#ifdef MCAST_FWDING
	struct atbm_vif *priv =NULL;
#endif

	atbm_printk_pm("[BH] try resume.\n");
	if (hw_priv->bh_error) {
		atbm_printk_warn("BH error -- can't resume\n");
		return -EINVAL;
	}

	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUME);
	wake_up(&hw_priv->bh_wq);
    atbm_printk_pm("wakeup bh,wait evt_wq\n");
#ifdef MCAST_FWDING
	ret = atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq, hw_priv->bh_error ||
				(ATBM_APOLLO_BH_RESUMED == atomic_read(&hw_priv->bh_suspend)),
				1 * HZ,false) ? 0 : -ETIMEDOUT;

	atbm_for_each_vif(hw_priv, priv, i) {
		if (!priv)
			continue;
		if ((priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
				&& (priv->multicast_filter.enable)) {
			u8 count = 0;
			WARN_ON(wsm_request_buffer_request(priv, &count));
			bh_printk(
				"[BH] BH resume. Reclaim Buff %d \n",count);
			break;
		}
	}
#else
	ret = atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq,hw_priv->bh_error ||
		(ATBM_APOLLO_BH_RESUMED == atomic_read(&hw_priv->bh_suspend)),
		100 * HZ,false) ? 0 : -ETIMEDOUT;
#endif
	if((ret == 0)&&(hw_priv->sbus_ops->sbus_bh_resume))
		ret = hw_priv->sbus_ops->sbus_bh_resume(hw_priv->sbus_priv);
	return ret;
}
#ifdef MCAST_FWDING
#ifndef USB_BUS

//just for sdio
int wsm_release_buffer_to_fw(struct atbm_vif *priv, int count)
{
	int i;
	u8 flags;
	struct wsm_buf *buf;
	u32 buf_len;
	struct wsm_hdr_tx *wsm;
	struct atbm_common *hw_priv = priv->hw_priv;


	if (priv->join_status != ATBM_APOLLO_JOIN_STATUS_AP) {
		return 0;
	}

	bh_printk( "Rel buffer to FW %d, %d\n", count, hw_priv->hw_bufs_used);

	for (i = 0; i < count; i++) {
		if ((hw_priv->hw_bufs_used + 1) < hw_priv->wsm_caps.numInpChBufs) {
			flags = i ? 0: 0x1;

			wsm_alloc_tx_buffer(hw_priv);

			buf = &hw_priv->wsm_release_buf[i];
			buf_len = buf->data - buf->begin;

			/* Add sequence number */
			wsm = (struct wsm_hdr_tx *)buf->begin;
			BUG_ON(buf_len < sizeof(*wsm));

			wsm->id &= __cpu_to_le32(
				~WSM_TX_SEQ(WSM_TX_SEQ_MAX));
			wsm->id |= cpu_to_le32(
				WSM_TX_SEQ(hw_priv->wsm_tx_seq));

			atbm_printk_bh("REL %d\n", hw_priv->wsm_tx_seq);

			if (WARN_ON(atbm_data_write(hw_priv,
				buf->begin, buf_len))) {
				break;
			}


			hw_priv->buf_released = 1;
			hw_priv->wsm_tx_seq = (hw_priv->wsm_tx_seq + 1) & WSM_TX_SEQ_MAX;
		} else
			break;
	}

	if (i == count) {
		return 0;
	}

	/* Should not be here */
	atbm_printk_err("[BH] Less HW buf %d,%d.\n", hw_priv->hw_bufs_used,
			hw_priv->wsm_caps.numInpChBufs);
	WARN_ON(1);

	return -1;
}
#endif //USB_BUS
#endif

void atbm_put_skb(struct atbm_common *hw_priv, struct sk_buff *skb)
{
	if (hw_priv->skb_cache){
		//printk("%s atbm_kfree_skb skb=%p\n",__func__,skb);
		atbm_dev_kfree_skb(skb);
	}
	else
		hw_priv->skb_cache = skb;
}

int atbm_bh_read_ctrl_reg(struct atbm_common *hw_priv,
					  u16 *ctrl_reg)
{
	int ret=0,retry=0;
	if(hw_priv->sdio_status == -1){
		return -1;
	}
	while (retry <= MAX_RETRY) {
		ret = atbm_reg_read_16(hw_priv,
				ATBM_HIFREG_CONTROL_REG_ID, ctrl_reg);
		if(!ret){
				break;
		}else{
			/*reset sdio internel reg by send cmd52 to abort*/
			WARN_ON(hw_priv->sbus_ops->abort(hw_priv->sbus_priv));
			retry++;
			mdelay(retry);
			atbm_printk_err(
				"[BH] Failed to read control register.ret=%x\n",ret);
		}
	}
	return ret;
}
int atbm_bh_read_ctrl_reg_unlock(struct atbm_common *hw_priv,
					  u16 *ctrl_reg)
{
	int ret=0,retry=0;
	while (retry <= MAX_RETRY) {
		ret = atbm_reg_read_16_unlock(hw_priv,
				ATBM_HIFREG_CONTROL_REG_ID, ctrl_reg);
		if(!ret){
				break;
		}else{
			/*reset sdio internel reg by send cmd52 to abort*/
			WARN_ON(hw_priv->sbus_ops->abort(hw_priv->sbus_priv));
			retry++;
			mdelay(retry);
			atbm_printk_err(
				"[BH] Failed to read control register.ret=%x\n",ret);
		}
	}
	return ret;
}

//just ARESB have this function
//used this function to clear sdio rtl bug register
// if not do this sdio direct mode (wr/read reigster) will not work
// this function is the same to atbm_data_force_write (used queue mode clear bit to clear)
// 
int atbm_powerave_sdio_sync(struct atbm_common *hw_priv)
{
	int ret=0;
	//int retry=0;
	u32 config_reg;
	ret = atbm_reg_read_unlock_32(hw_priv, ATBM_HIFREG_CONFIG_REG_ID, &config_reg);
	if (ret < 0) {
		atbm_printk_err("%s: enable_irq: can't read config register.\n", __func__);
	}

	if(config_reg & ATBM_HIFREG_PS_SYNC_SDIO_FLAG)
	{
		atbm_printk_err("%s:%d\n",__func__,__LINE__);
		//atbm_hw_buff_reset(hw_priv);
		config_reg |= ATBM_HIFREG_PS_SYNC_SDIO_CLEAN;
		atbm_reg_write_unlock_32(hw_priv,ATBM_HIFREG_CONFIG_REG_ID,config_reg);
	}
	return ret;
}

int atbm_device_hibernate(struct atbm_common *hw_priv)
{

//	u16 ctrl_reg;
	int ret=0;
#if 0
	//if (hw_priv->is_sdio_hibernated){
		//atbm_printk_bh("sdio device is already hibernated\n");
	//	return 1;
	//}

	if(atomic_read(&hw_priv->bh_rx) || atomic_read(&hw_priv->bh_tx) || (hw_priv->hw_bufs_used))
		return 0;

	ret = atbm_reg_read_16(hw_priv, ATBM_HIFREG_CONTROL_REG_ID, &ctrl_reg);
	if (WARN_ON(ret))
		return ret;

	ctrl_reg &= (~ATBM_HIFREG_CONT_WUP_BIT);
	ret = atbm_reg_write_16(hw_priv, ATBM_HIFREG_CONTROL_REG_ID, ctrl_reg);
	if (WARN_ON(ret))
		return ret;
	
	while(1){
		mdelay(5);
		ret = atbm_bh_read_ctrl_reg(hw_priv, &ctrl_reg);
		if (WARN_ON(ret)){
		}
		/* If the device returns WLAN_RDY as 0, the device is inactive and will
		 * remain inactive. */
		atbm_printk_always("Rdy =%x\n",ctrl_reg);
		if (!(ctrl_reg & ATBM_HIFREG_CONT_RDY_BIT)) {
			atbm_printk_always("[BH] Device sleeping.\n");
			//hw_priv->is_sdio_hibernated = 1;
			ret= 1;
			break;
		}
	}
#endif
	return ret;
}

int atbm_device_wakeup(struct atbm_common *hw_priv)
{
//	u16 ctrl_reg;
	int ret=0;
//	int loop = 1;
#if 0
#ifdef PS_SETUP

	/* To force the device to be always-on, the host sets WLAN_UP to 1 */
	ret = atbm_reg_write_16(hw_priv, ATBM_HIFREG_CONTROL_REG_ID,
			ATBM_HIFREG_CONT_WUP_BIT);
	if (WARN_ON(ret))
		return ret;
#endif
	while(1){
		mdelay(5);
		ret = atbm_bh_read_ctrl_reg(hw_priv, &ctrl_reg);
		if (WARN_ON(ret)){
		}
		/* If the device returns WLAN_RDY as 1, the device is active and will
		 * remain active. */
		atbm_printk_bh("Rdy =%x\n",ctrl_reg);
		if (ctrl_reg & ATBM_HIFREG_CONT_RDY_BIT) {
			atbm_printk_bh("[BH] Device awake.<%d>\n",loop);
			ret= 1;
			break;
		}
	}
#endif
	return ret;
}

/**
 * atbm_bh - SDIO 总线的 BH(bottom half) 主线程
 * @arg: struct atbm_common *hw_priv
 *
 * 这是驱动的核心后台控制线程，负责在“中断上半部只置位标志”的模型下，
 * 串行处理事件、状态机和恢复流程，避免在中断上下文做重活。
 * 注意：该函数并不是 SDIO TX/RX 数据搬运主流程。
 * 真正的数据接收处理主要在 atbm_sdio_rx_bh() / atbm_sdio_process_read_data()。
 *
 * 主要职责：
 * 1) 睡眠等待 bh_wq 事件（bh_rx / bh_tx / bh_term / bh_suspend / bh_halt / bh_error）。
 *    其中 bh_rx/bh_tx 仅用于唤醒本线程，实际 TX/RX 数据处理不在此函数中进行。
 * 2) 在收到 bh_term 或 bh_error 时退出主循环，并进入错误收尾流程
 *    （读取 ctrl_reg、monitor_pc、通知上层）。
 * 3) 在 bh_halt 置位时调用 lmac_restart() 进行固件重启恢复；
 *    若 restart 失败则设置 bh_error 并退出。
 * 4) 处理 suspend/resume 握手：设置 bh_suspend 状态、唤醒 bh_evt_wq 等待方、
 *    阻塞等待 ATBM_APOLLO_BH_RESUME 恢复信号。
 * 5) 等待超时（status==0）时直接 continue 继续下一轮，维持事件节拍。
 *
 * 返回值：
 * - 0: 线程正常退出
 * - <0: 等待/恢复流程异常导致退出
 */
static int atbm_bh(void *arg)
{
	struct atbm_common *hw_priv = arg;
	struct atbm_vif *priv = NULL;
	int rx, tx=0, term, suspend;
	u16 ctrl_reg = 0;
	int pending_tx = 0;
	long status;
	bool powersave_enabled;
	int i;
	
#define __ALL_HW_BUFS_USED (hw_priv->hw_bufs_used)

	/* ======================== 主循环 ======================== */
	while (1) {

		/*
		 * [1] 省电判定：遍历所有 vif，判断是否全部处于 powersave。
		 *     结合 hw_bufs_used 和 recent_scan 决定等待超时时长。
		 *     当前三种分支都设为 4*HZ，保留框架供后续差异化调整。
		 */
		powersave_enabled = 1;
		atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
		atbm_for_each_vif_safe(hw_priv, priv, i) 
		{
			if (!priv)
				continue;
			powersave_enabled &= !!priv->powersave_enabled;
		}
		atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);
		if (!__ALL_HW_BUFS_USED
				&& powersave_enabled
				&& !atomic_read(&hw_priv->recent_scan)) {
			status = 4*HZ;
			bh_printk( "[BH] No Device wakedown.\n");
		} else if (__ALL_HW_BUFS_USED)
			/* Interrupt loss detection */
			status = 4*HZ;
		else
			status = 4*HZ;

		/*
		 * [2] 核心等待：阻塞在 bh_wq 上，等待以下任一事件置位：
		 *     - bh_rx / bh_tx：仅用于唤醒本线程，实际数据处理不在此函数
		 *     - bh_term：外部请求终止 BH 线程
		 *     - bh_suspend：PM 挂起请求（pending_tx 时忽略）
		 *     - bh_error：已发生错误
		 *     - bh_halt：需要 lmac_restart 恢复
		 *     超时时长由上面 [1] 计算的 status 决定。
		 */
		status = wait_event_interruptible_timeout(hw_priv->bh_wq, ({
				rx = atomic_xchg(&hw_priv->bh_rx, 0);
				tx = atomic_xchg(&hw_priv->bh_tx, 0);
				term = atomic_xchg(&hw_priv->bh_term, 0);
				suspend = pending_tx ?
					0 : atomic_read(&hw_priv->bh_suspend);
				(rx || tx || term || suspend || hw_priv->bh_error || atomic_read(&hw_priv->bh_halt));
			}), status);

		/*
		 * [3] 错误/终止退出：被信号打断(status<0)、收到 term、或已有 bh_error 时，
		 *     读一次 ctrl_reg 留日志，然后跳出主循环进入收尾。
		 */
		if (status < 0 || term || hw_priv->bh_error){
			atbm_bh_read_ctrl_reg(hw_priv, &ctrl_reg);
			//printk(" ++ctrl_reg= %x,\n",ctrl_reg);
			atbm_printk_err("%s BH thread break %ld %d %d ctrl_reg=%x\n",__func__,status,term,hw_priv->bh_error,ctrl_reg);
			break;
		}

		/*
		 * [4] 固件恢复：bh_halt 被置位（由 wsm_flush_tx 超时或 FW assert 触发），
		 *     标记设备已拔出，调用 lmac_restart() 重新加载固件。
		 *     若 restart 失败，设置 bh_error 并退出。
		 */
		if(atomic_read(&hw_priv->bh_halt)){
			atomic_set(&hw_priv->atbm_pluged,0);
			atbm_printk_err("%s:bh_halt\n", __func__);
			if (hw_priv->sbus_ops->lmac_restart(hw_priv->sbus_priv) != 0) {
				atomic_xchg(&hw_priv->bh_halt,0);
				atomic_set(&hw_priv->bh_term,1);
				hw_priv->bh_error = 1;
				break;
			}
		}

		/*
		 * [5] 中断丢失检测（已禁用）：if(0) 编译保留但不执行。
		 *     原用于在等待超时后检查是否有帧卡住，目前不启用。
		 */
		if (0)
		{
			unsigned long timestamp = jiffies;
			long timeout;
			bool pending = false;
			int i;
			
			atbm_printk_warn("Missed interrupt Status =%d, buffused=%d\n",(int)status,(int)__ALL_HW_BUFS_USED);
			rx = 1;
			atbm_printk_debug("[bh] next wsm_rx_seq %d wsm_tx_seq %d\n",hw_priv->wsm_rx_seq,hw_priv->wsm_tx_seq);
			atbm_printk_debug("[bh] wsm_hiftx_cmd_num %d wsm_hif_cmd_conf_num %d\n",hw_priv->wsm_hiftx_num,hw_priv->wsm_hifconfirm_num);
			atbm_printk_debug("[bh] wsm_txframe_num %d wsm_txconfirm_num %d\n",hw_priv->wsm_txframe_num,hw_priv->wsm_txconfirm_num);
			atbm_printk_debug("[bh] num_pending[0]=%d num_pending[1]=%d pending[2]=%d pending[3]=%d\n",
															hw_priv->tx_queue[0].num_pending,
															hw_priv->tx_queue[1].num_pending,
															hw_priv->tx_queue[2].num_pending,
															hw_priv->tx_queue[3].num_pending);
			//atbm_monitor_pc(hw_priv);

			atbm_bh_read_ctrl_reg(hw_priv, &ctrl_reg);
			atbm_printk_err(" ++ctrl_reg= %x,\n",ctrl_reg);

			/* Get a timestamp of "oldest" frame */
			for (i = 0; i < 4; ++i)
				pending |= atbm_queue_get_xmit_timestamp(
						&hw_priv->tx_queue[i],
						&timestamp, -1,
						hw_priv->pending_frame_id);

			/* Check if frame transmission is timed out.
			 * Add an extra second with respect to possible
			 * interrupt loss. */
			timeout = timestamp +
					WSM_CMD_LAST_CHANCE_TIMEOUT +
					1 * HZ  -
					jiffies;

			/* And terminate BH tread if the frame is "stuck" */
			if (pending && timeout < 0) {
			}

		/*
		 * [6] 等待超时（status==0）：没有事件到来，直接 continue 开始下一轮等待。
		 */
		} else if (!status) {
			continue;

		/*
		 * [7] Suspend 握手：
		 *     a) 再次确认所有 vif 的 powersave 状态；
		 *     b) 设置 bh_suspend = SUSPENDED，唤醒 bh_evt_wq 通知 PM 层；
		 *     c) 阻塞等待 bh_suspend 被改为 RESUME（由 PM resume 路径设置）；
		 *     d) 恢复后设置 RESUMED，唤醒 bh_evt_wq，触发一次 bh_rx 继续循环。
		 */
		} else if (suspend) {
			atbm_printk_err("[BH] Device suspend.\n");
			powersave_enabled = 1;
			atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
			atbm_for_each_vif_safe(hw_priv, priv, i) {
				if (!priv)
					continue;
				powersave_enabled &= !!priv->powersave_enabled;
			}
			atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);
			if (powersave_enabled) {
				bh_printk( "[BH] No Device wakedown. Suspend.\n");
			}

			atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_SUSPENDED);
			wake_up(&hw_priv->bh_evt_wq);
			atbm_printk_err("[BH] wait resume..\n");
			status = wait_event_interruptible(hw_priv->bh_wq,
					ATBM_APOLLO_BH_RESUME == atomic_read(
						&hw_priv->bh_suspend));
			if (status < 0) {
				atbm_printk_err("%s: Failed to wait for resume: %ld.\n",
					__func__, status);
				break;
			}
			atbm_printk_err("[BH] Device resume.\n");
			atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUMED);
			wake_up(&hw_priv->bh_evt_wq);
			atomic_add(1, &hw_priv->bh_rx);
			continue;
		}
	}
	/* ======================== 主循环结束 ======================== */

	/*
	 * [8] 异常退出收尾（非 term 退出，即因 bh_error/信号异常跳出主循环）：
	 *     a) 设置 bh_error = 1；
	 *     b) 多次 monitor_pc 抓取固件 PC 指针用于离线分析；
	 *     c) 保持 PM 唤醒 3 秒，防止收尾期间系统进入 suspend；
	 *     d) 若内核未导出 __put_task_struct，则在此死等 bh_term 信号，
	 *        避免 kthread 退出后 task_struct 无法释放。
	 */
	if (!term) {
		int loop = 3;
		atbm_dbg(ATBM_APOLLO_DBG_ERROR, "[BH] Fatal error, exitting.\n");
		hw_priv->bh_error = 1;
		while(loop-->0){
			atbm_monitor_pc(hw_priv);
			msleep(10);
		}

//		hw_priv->sbus_ops->wtd_wakeup(hw_priv->sbus_priv);
		atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
		atbm_for_each_vif_safe(hw_priv, priv, i) {
			if (!priv)
				continue;
//			ieee80211_driver_hang_notify(priv->vif, GFP_KERNEL);
		}
		atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);
#ifdef CONFIG_PM
		atbm_pm_stay_awake(&hw_priv->pm_state, 3*HZ);
#endif
		atbm_dbg(ATBM_APOLLO_DBG_ERROR, "[BH] Fatal error, exitting.1\n");
		/* TODO: schedule_work(recovery) */
#ifndef HAS_PUT_TASK_STRUCT
		/* The only reason of having this stupid code here is
		 * that __put_task_struct is not exported by kernel. */
		for (;;) {
			int status = wait_event_interruptible(hw_priv->bh_wq, ({
				term = atomic_xchg(&hw_priv->bh_term, 0);
				(term);
				}));
			
			atbm_dbg(ATBM_APOLLO_DBG_ERROR, "[BH] Fatal error, exitting.2\n");
			if (status || term)
				break;
		}
#endif
	}
	atbm_printk_exit("atbm_wifi_BH_thread stop ++\n");
	/*
	 * [9] 正常终止收尾（term 退出）：
	 *     取消所有挂起的 work/timer（multicast、set_tim、P2P remain_chan 等），
	 *     然后轮询 kthread_should_stop() 等待 kthread_stop() 调用后退出，
	 *     防止 kthread 先于 kthread_stop 退出导致内核异常。
	 */
	atbm_printk_exit("atbm_wifi_BH_thread stop ++\n");
	if(term)
	{
		{
			u8 i = 0;
			//cancel pendding work
			#define ATBM_CANCEL_PENDDING_WORK(work,work_func)			\
				do{														\
					if(atbm_hw_cancel_queue_work(work,true)==true)			\
					{													\
						work_func(work);								\
					}													\
				}														\
				while(0)
					
#ifdef CONFIG_ATBM_SUPPORT_P2P
			if(atbm_hw_cancel_delayed_work(&hw_priv->rem_chan_timeout,true))
				atbm_rem_chan_timeout(&hw_priv->rem_chan_timeout.work);
#endif
			atbm_for_each_vif(hw_priv, priv, i) {
				if(priv == NULL)
					continue;
				ATBM_CANCEL_PENDDING_WORK(&priv->set_tim_work, atbm_set_tim_work);
				ATBM_CANCEL_PENDDING_WORK(&priv->multicast_start_work,atbm_multicast_start_work);
				ATBM_CANCEL_PENDDING_WORK(&priv->multicast_stop_work, atbm_multicast_stop_work);
				atbm_del_timer_sync(&priv->mcast_timeout);
			}
		}
	}
	while(term){
		if(kthread_should_stop()){
			break;
		}
		schedule_timeout_uninterruptible(msecs_to_jiffies(100));
	}
	atbm_printk_exit("atbm_wifi_BH_thread stop --\n");
	return 0;
}
