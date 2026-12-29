#include <net/atbm_mac80211.h>
#include <linux/kthread.h>

#include "apollo.h"
#include "bh.h"
#include "bh_usb.h"
#include "hwio.h"
#include "wsm.h"
#include "sbus.h"
#include "debug.h"
#include "apollo_plat.h"
#include "sta.h"
#include "ap.h"
#include "scan.h"
//#define DBG_EVENT_LOG
#include "dbg_event.h"
#if defined(CONFIG_ATBM_APOLLO_BH_DEBUG)
#define bh_printk  atbm_printk_always
#else
#define bh_printk(...)
#endif
extern void atbm_hif_status_set(int status);
static int atbm_usb_bh_proc(void *arg);
void atbm_monitor_pc(struct atbm_common *hw_priv);
extern 	int atbm_usb_pm(struct sbus_priv *self, bool  suspend);

int atbm_register_bh(struct atbm_common *hw_priv)
{
	int err = 0;

	

	bh_printk( "[BH] register.\n");
	BUG_ON(hw_priv->bh_thread);
	atomic_set(&hw_priv->bh_rx, 0);
	atomic_set(&hw_priv->bh_tx, 0);
	atomic_set(&hw_priv->bh_halt,0);
	atomic_set(&hw_priv->bh_term, 0);
	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUMED);
	
	hw_priv->wsm_rx_seq = 0;
	hw_priv->wsm_tx_seq = 0;
	hw_priv->buf_id_tx = 0;
	hw_priv->buf_id_rx = 0;
	init_waitqueue_head(&hw_priv->bh_wq);
	init_waitqueue_head(&hw_priv->bh_evt_wq);

	hw_priv->bh_thread = kthread_create(&atbm_usb_bh_proc, hw_priv, ieee80211_alloc_name(hw_priv->hw,"atbm_usb_bh_proc"));

	if (IS_ERR(hw_priv->bh_thread)) {
		err = PTR_ERR(hw_priv->bh_thread);
		hw_priv->bh_thread = NULL;
	} else {
#if (LINUX_VERSION_CODE > KERNEL_VERSION(5, 9, 8))
		sched_set_fifo_low(hw_priv->bh_thread);
#else
		struct sched_param param = { .sched_priority = 1 };
		sched_setscheduler(hw_priv->bh_thread,
			SCHED_FIFO, &param);
#endif
#ifdef HAS_PUT_TASK_STRUCT
		get_task_struct(hw_priv->bh_thread);
#endif
		wake_up_process(hw_priv->bh_thread);
	}
	return err;
}

void atbm_unregister_bh(struct atbm_common *hw_priv)
{
	struct task_struct *thread = hw_priv->bh_thread;
	if (WARN_ON(!thread))
		return;

	hw_priv->bh_thread = NULL;
	bh_printk(KERN_ERR "[BH] unregister.\n");
	atomic_add(1, &hw_priv->bh_term);
	wake_up(&hw_priv->bh_wq);
	kthread_stop(thread);
#ifdef HAS_PUT_TASK_STRUCT
	put_task_struct(thread);
#endif
}

int atbm_reset_driver(struct atbm_common *hw_priv)
{
	return 0;
}

/**
 * @brief BH 线程休眠处理函数（USB 接口）
 * 
 * @details 挂起后台处理（Background Handler）线程，用于 USB 接口的休眠流程。
 *          设置挂起标志，唤醒 BH 线程，等待线程进入挂起状态。
 * 
 * **主要步骤**:
 * 1. **设置挂起标志**: 设置 `hw_priv->bh_suspend = ATBM_APOLLO_BH_SUSPEND` 并唤醒 BH 线程
 * 2. **等待挂起完成**: 等待 BH 线程进入挂起状态（超时 1 秒）
 * 
 * **线程上下文**:
 * - 调用上下文: 驱动层 WOW suspend 流程（`_atbm_wow_suspend()`）或 USB suspend 流程
 * - 可能阻塞: 是（等待 BH 线程挂起，最多 1 秒）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 0 成功，负数表示错误（-ETIMEDOUT 表示超时，-EINVAL 表示 BH 错误）
 * 
 * @note 此函数会等待 BH 线程主动进入挂起状态
 * @note 如果 BH 线程有错误（`bh_error`），会拒绝挂起并返回 -EINVAL
 * @note SDIO 接口有对应的实现（`hal_apollo/bh_sdio.c:484`），超时时间更长（60 秒）
 * 
 * @see atbm_bh_resume() - BH 线程 resume 函数
 * @see atbm_bh_suspend() (SDIO) - SDIO 接口的 BH suspend 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_bh_suspend(struct atbm_common *hw_priv)
{

	bh_printk( "[BH] suspend.\n");
	if (hw_priv->bh_error) {
		atbm_printk_err("BH error -- can't suspend\n");
		return -EINVAL;
	}

	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_SUSPEND);
	wake_up(&hw_priv->bh_wq);
	return atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq, hw_priv->bh_error ||
		(ATBM_APOLLO_BH_SUSPENDED == atomic_read(&hw_priv->bh_suspend)),
		 1 * HZ,false) ? 0 : -ETIMEDOUT;
}

/**
 * @brief BH 线程唤醒处理函数（USB 接口）
 * 
 * @details 恢复后台处理（Background Handler）线程，用于 USB 接口的唤醒流程。
 *          设置恢复标志，唤醒 BH 线程。
 * 
 * **主要步骤**:
 * 1. **设置恢复标志**: 设置 `hw_priv->bh_suspend = ATBM_APOLLO_BH_RESUME` 并唤醒 BH 线程
 * 
 * **线程上下文**:
 * - 调用上下文: 驱动层 WOW resume 流程（`atbm_wow_resume()`）或 USB resume 流程
 * - 可能阻塞: 否（立即返回）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 0 成功，负数表示错误（-EINVAL 表示 BH 错误）
 * 
 * @note 此函数会唤醒 BH 线程，线程会在下次循环时检测到恢复标志并继续运行
 * @note 如果 BH 线程有错误（`bh_error`），会拒绝恢复并返回 -EINVAL
 * @note SDIO 接口有对应的实现（`hal_apollo/bh_sdio.c:519`）
 * 
 * @see atbm_bh_suspend() - BH 线程 suspend 函数
 * @see atbm_bh_resume() (SDIO) - SDIO 接口的 BH resume 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_bh_resume(struct atbm_common *hw_priv)
{

	bh_printk( "[BH] resume.\n");
	if (hw_priv->bh_error) {
		atbm_printk_err("BH error -- can't resume\n");
		return -EINVAL;
	}

	atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUME);
	wake_up(&hw_priv->bh_wq);

	return atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq,hw_priv->bh_error ||
		(ATBM_APOLLO_BH_RESUMED == atomic_read(&hw_priv->bh_suspend)),
		1 * HZ,false) ? 0 : -ETIMEDOUT;

}

void atbm_tx_tasklet(unsigned long priv)
{
	/*
	 * atbm_tx_tasklet
	 * ----------------
	 * 简要说明:
	 *  这是负责启动向设备发送（TX）数据传输的 tasklet/软中断处理函数（在 USB 后台处理路径中使用）。
	 *
	 * 参数:
	 *  - priv: 通过 unsigned long 传入的指针，实际为 struct atbm_common *hw_priv。
	 *
	 * 行为与意图:
	 *  - 此函数循环调用底层 sbus 接口的 sbus_memcpy_toio(...) 将缓冲区内容写入到设备。
	 *  - 当 sbus_memcpy_toio 返回 >0 时表示还有数据/缓冲区需要继续写入，函数会继续循环，直到返回 <= 0。
	 *  - 在循环开始会检查若干中止/错误条件（bh 线程终止标志、全局 bh_error、bh_thread == NULL），若满足则记录错误并返回。
	 *
	 *  - 该函数并不直接管理 sk_buff 队列或具体的 TX 抽象，而是驱动层与 sbus 传输接口之间的桥梁：触发/推进硬件端的 DMA/写入操作。
	 *
	 * 线程/并发注意事项:
	 *  - 函数以 tasklet/软中断的形式被调度（从上下文上需要短而确定的执行），因此应避免长时间阻塞。
	 *  - 在检查 hw_priv 状态时使用原子/全局变量（atomic_read、hw_priv->bh_error）来判断是否需要提前退出。
	 *  - 若底层 sbus 操作需要锁，请参见 sbus_ops 的实现（sbus_priv/tie-in），此处假定 sbus_ops 内部已经处理了并发保护或采用异步接口。
	 *
	 * 退出条件与错误处理:
	 *  - 遇到 bh 终止（atomic bh_term 非 0）或 hw_priv->bh_error 或 bh_thread == NULL，会打印错误并立即返回，不再尝试写入。
	 *  - sbus_memcpy_toio 返回值用于驱动循环控制：返回值 > 0 表示仍需继续写入，返回值 <= 0 则结束循环并退出 tasklet。
	 *
	 * 与其它组件的关系:
	 *  - 与 `atbm_rx_tasklet` 对应处理 RX 路径；BH 线程（atbm_usb_bh_proc）负责唤醒/安排这些 tasklet。
	 *  - 具体写入地址/通道由 sbus 协议（USB）约定，此处传入的 0x1 表示 TX 通道/端点（见 sbus/hal 接口实现）。
	 *
	 * 可查文件/参考:
	 *  - 本文件同目录下的 sbus_ops 定义（查找 sbus_ops->sbus_memcpy_toio 的实现）。
	 *  - `hal_apollo/bh_sdio.c` 中 SDIO 对应实现以了解不同总线的差异。
	 */

	struct atbm_common *hw_priv  = (struct atbm_common *)priv;
	int status = 0;

	do {

		/* 若 BH 被要求终止或发生错误，立即退出，不再提交 TX */
		if (atomic_read(&hw_priv->bh_term) || hw_priv->bh_error || (hw_priv->bh_thread == NULL)) {
			atbm_printk_err("atbm_tx_tasklet term(%d),err(%d)\n",
				atomic_read(&hw_priv->bh_term), hw_priv->bh_error);
			return;
		}

		/* 调用底层 sbus 接口将 TX 数据写入设备
		 * 参数说明（按约定）:
		 *  - sbus_priv: sbus 上下文
		 *  - 0x1: 表示 TX 通道/端点（协议约定），请参考 sbus 实现
		 *  - NULL: 这里传 NULL，具体实现可能在 sbus 内部管理要写的数据缓冲区或使用 hw_priv 指定的缓冲区
		 *  - TX_BUFFER_SIZE: 每次写入的最大大小
		 *
		 * 返回值语义:
		 *  - > 0 : 还有未写完的数据/需要继续写入，继续循环
		 *  - <=0 : 没有更多数据或发生不可恢复的错误，退出循环
		 */
		status = hw_priv->sbus_ops->sbus_memcpy_toio(hw_priv->sbus_priv, 0x1, NULL, TX_BUFFER_SIZE);

	} while (status > 0);
}
//EXPORT_SYMBOL(atbm_tx_tasklet);

void atbm_rx_tasklet(unsigned long priv)
{
	/*
	 * atbm_rx_tasklet
	 * ----------------
	 * 简要说明:
	 *  这是处理设备接收（RX）缓冲并将数据交给上层解析的 tasklet/软中断处理函数。
	 *  它的核心职责是：
	 *   1) 将驱动级的 `hw_priv->rx_frame_queue` 中积累的 skb 拷贝到局部链表 `local_list`（减少持锁时间）；
	 *   2) 逐个处理 local_list 中的 skb，通过 `atbm_rx_tasklet_process_encap` 做解封装/交付；
	 *   3) 对未被消费者消费的 skb（返回 false）放回到 `hw_priv->rx_frame_free`，并在循环结束时通过
	 *      `sbus_read_async(..., 0x2, skb, RX_BUFFER_SIZE, NULL)` 复用这些 skb 以再次读取硬件数据；
	 *   4) 使用 goto restart 的模式在释放锁后重新检查队列，确保处理中不会丢失在处理期间到达的新帧。
	 *
	 * 参数:
	 *  - priv: unsigned long，实际为 `struct atbm_common *hw_priv`。
	 *
	 * RX 调用流程（逐步说明）:
	 *  1) 初始化本地队列 `local_list`，并拿住 `hw_priv->rx_frame_queue.lock`。
	 *  2) 标记 `hw_priv->bh_running = true` 表示 BH 正在处理 RX 数据（供其他路径查询）。
	 *  3) 使用 `atbm_skb_queue_splice_tail_init(&hw_priv->rx_frame_queue, &local_list)` 将共享队列的内容
	 *     原子地移动到 local_list，然后释放自旋锁（这能最小化持锁时间并允许中断/其他路径继续入队）。
	 *  4) 为每个从 local_list 弹出的 skb：
	 *       - 检查终止/错误/电源/插拔条件（`bh_term`、`bh_error`、`bh_thread == NULL`、`atbm_pluged==0`），
	 *         如遇异常则释放 skb 或跳过处理；
	 *       - 设置 `encap.check_seq = true`（要求按序检查/处理），并调用
	 *         `atbm_rx_tasklet_process_encap(&encap, skb)`：该函数负责解析 wsm/帧头并最终交给 mac80211/上层。
	 *       - 如果 `atbm_rx_tasklet_process_encap` 返回 false，表示 skb 未被消费（需要在后面再次用于读），
	 *         则将 skb 放到 `hw_priv->rx_frame_free`；否则 skb 已被消费/转交并无需复用。
	 *  5) 处理完 local_list 后，循环从 `hw_priv->rx_frame_free` 取出 skb，并通过
	 *     `hw_priv->sbus_ops->sbus_read_async(hw_priv->sbus_priv, 0x2, skb, RX_BUFFER_SIZE, NULL)` 提交异步读操作
	 *     以复用这些 skb 的内存读取新到达的数据（0x2 为 RX 通道/端点约定）。
	 *  6) 重新获取 `rx_frame_queue.lock`：若队列非空（在我们处理期间有新帧入队），使用 `goto restart`
	 *     再次处理，直到队列为空；随后将 `hw_priv->bh_running = false`。此模式避免了在持锁时进行耗时处理。
	 *  7) 调用 `ieee80211_napi_sched(hw_priv->hw)` 触发 mac80211 上层的 NAPI 处理（完成 RX 上层调度）。
	 *
	 * 关键数据结构与函数（可查处）:
	 *  - `hw_priv->rx_frame_queue`：接收帧的共享队列，通常由中断/底层 sbus 回调入队。
	 *  - `hw_priv->rx_frame_free`：用于保存需要复用的 skb（当本次未被消费时）。
	 *  - `atbm_rx_tasklet_process_encap(struct wsm_rx_encap *, struct sk_buff *)`：解析/解封装并交付 skb。
	 *  - `hw_priv->sbus_ops->sbus_read_async(...)`：提交异步读请求，从设备填充 skb，endpoint=0x2 表示 RX。
	 *  - `atbm_skb_queue_splice_tail_init` / `__atbm_skb_dequeue` / `__atbm_skb_queue_tail`：队列帮助函数。
	 *
	 * 并发与正确性注意事项:
	 *  - 使用自旋锁保护对 `rx_frame_queue` 的访问，但尽量缩短持锁时间：通过 splice 把要处理的数据一次性移出，
	 *    使处理在无锁状态下进行（降低中断延迟和死锁风险）。
	 *  - `goto restart` 保证在释放锁后若有新数据入队会再次被及时处理，避免丢帧或长时间等待。
	 *  - 对于未被消费的 skb，驱动将其放入 `rx_frame_free` 并在退出前提交 `sbus_read_async` 来复用 skb；
	 *    这避免了频繁分配/释放 skb，提高效率。
	 *  - 在检测到终止/错误/拔出时，skb 会被立即 kfree 或跳过复用，防止继续访问已失效的硬件。
	 */

	struct atbm_common *hw_priv  = (struct atbm_common *)priv;
	struct sk_buff *skb ;
	struct sk_buff_head local_list;
	unsigned long flags;
	struct wsm_rx_encap encap;

	__atbm_skb_queue_head_init(&local_list);

	/* 抢占式获取队列并标记正在运行 */
	spin_lock_irqsave(&hw_priv->rx_frame_queue.lock,flags);
	hw_priv->bh_running  = true;
restart:
	bh_printk("%s: restart\n",__func__);
	/* 原子地把共享队列的内容移动到 local_list，然后释放锁以便快速处理 */
	atbm_skb_queue_splice_tail_init(&hw_priv->rx_frame_queue, &local_list);
	spin_unlock_irqrestore(&hw_priv->rx_frame_queue.lock,flags);

	encap.hw_priv = hw_priv;
	encap.rx_func = atbm_rx_tasklet_process_encap;

	/* 处理本地队列中的每个 skb */
	while ((skb = __atbm_skb_dequeue(&local_list)) != NULL) {
		/* 运行时安全检查：若 BH 正在终止或出现错误/拔出，则丢弃 skb */
		if (unlikely(atomic_read(&hw_priv->bh_term) || hw_priv->bh_error || (hw_priv->bh_thread == NULL) ||
		   (atomic_read(&hw_priv->atbm_pluged) == 0))) {
			atbm_dev_kfree_skb(skb);
			continue;
		}

		encap.check_seq = true;

		/* 调用解封装处理。返回 false 表示 skb 尚未被消费，需要复用 */
		if (atbm_rx_tasklet_process_encap(&encap, skb) == false) {
			/* skb not consumed, reuse later by placing into rx_frame_free */
			__atbm_skb_queue_tail(&hw_priv->rx_frame_free, skb);
		}
	}

	/* 对于未消费的 skb，复用其内存，发起异步读以填充新数据（endpoint 0x2 = RX） */
	while ((skb = __atbm_skb_dequeue(&hw_priv->rx_frame_free)) != NULL) {
		hw_priv->sbus_ops->sbus_read_async(hw_priv->sbus_priv, 0x2, skb, RX_BUFFER_SIZE, NULL);
	}

	/* 重新检查共享队列：若在处理期间又来了数据，则重复处理 */
	spin_lock_irqsave(&hw_priv->rx_frame_queue.lock,flags);
	if (!atbm_skb_queue_empty(&hw_priv->rx_frame_queue))
		goto restart;
	hw_priv->bh_running = false;
	spin_unlock_irqrestore(&hw_priv->rx_frame_queue.lock,flags);

	/* 告知 mac80211 层调度 NAPI 处理 RX 上层 */
	ieee80211_napi_sched(hw_priv->hw);
	bh_printk("%s:end\n",__func__);
}
int atbm_reset_lmc_cpu(struct atbm_common *hw_priv)
{
	return -1;
}
extern  int wifi_module_exit;
static int atbm_usb_bh_proc(void *arg)
{
	struct atbm_common *hw_priv = arg;
	int rx, tx=0, term, suspend;
	int pending_tx = 0;
	long status;

#define __ALL_HW_BUFS_USED (hw_priv->hw_bufs_used)


	while (1) {
		status = HZ*2;
		status = wait_event_interruptible_timeout(hw_priv->bh_wq, ({
				rx = atomic_xchg(&hw_priv->bh_rx, 0);
				tx = atomic_xchg(&hw_priv->bh_tx, 0);
				term = atomic_xchg(&hw_priv->bh_term, 0);
				suspend = pending_tx ?
					0 : atomic_read(&hw_priv->bh_suspend);
				(rx || tx || term || suspend || hw_priv->bh_error||atomic_read(&hw_priv->bh_halt));
			}), status);

		if (status < 0 || term || hw_priv->bh_error){
			atbm_printk_err("%s BH thread break %ld %d %d\n",__func__,status,term,hw_priv->bh_error);
			break;
		}

		if(atomic_read(&hw_priv->bh_halt)){
			atomic_set(&hw_priv->atbm_pluged,0);
			atbm_printk_err("%s:bh_halt\n",__func__);
			if(hw_priv->sbus_ops->lmac_restart(hw_priv->sbus_priv) != 0){
				atomic_xchg(&hw_priv->bh_halt,0);
				hw_priv->bh_error = 1;
				break;
			}
		}
		
		if(atbm_hif_trace_running(hw_priv)){
			if(atbm_hif_trace_process(hw_priv) == false){
				atbm_bh_halt(hw_priv);
			}
		}
#if 1
		if(1){
			unsigned long timestamp = jiffies;
			long timeout;
			bool pending = false;
			int i;

			for (i = 0; i < 4; ++i)
				pending |= atbm_queue_get_xmit_timestamp(
						&hw_priv->tx_queue[i],
						&timestamp, -1,
						hw_priv->pending_frame_id);

			/* Check if frame transmission is timed out.
			 * Add an extra second with respect to possible
			 * interrupt loss. */
			timeout = timestamp +
					2 * HZ  -
					jiffies;

			/* And terminate BH tread if the frame is "stuck" */
			if (pending && timeout < 0) {
				extern void atbm_usb_urb_map_show(struct sbus_priv *self);
				atbm_printk_err("tx rx schedule timeout................?\n");
				atbm_usb_urb_map_show(hw_priv->sbus_priv);
			}
		}
#endif
		if (!status && __ALL_HW_BUFS_USED)
		{
			unsigned long timestamp = jiffies;
			long timeout;
			bool pending = false;
			int i;

			//wiphy_warn(hw_priv->hw->wiphy, "Missed interrupt?\n");
			rx = 1;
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
				atbm_printk_err("atbm_bh: Timeout waiting for TX confirm. hw_bufs_used %d,hw_noconfirm_tx(%d)\n",hw_priv->hw_bufs_used,hw_priv->hw_noconfirm_tx);
				atbm_bh_halt(hw_priv);
			}
		} else if (!status) {
			//printk("%s %d ++ !!\n",__func__,__LINE__);

			/* Do not suspend when datapath is not idle */
			if (  !hw_priv->tx_queue[0].num_queued
				   && !hw_priv->tx_queue[1].num_queued
				   && !hw_priv->tx_queue[2].num_queued
				   && !hw_priv->tx_queue[3].num_queued
				   ){
					//usb suspend
					//hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, true);
					//printk( "[BH] USB suspend. true.\n");
			}

			if (!atomic_read(&hw_priv->recent_scan)) {
				bh_printk( "[BH] Device wakedown. Timeout.\n");
			}
			continue;
		} else if (suspend) {
			bh_printk( "[BH] Device suspend.\n");
			atbm_printk_err("%s %d ++ !!\n",__func__,__LINE__);
			atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_SUSPENDED);
			wake_up(&hw_priv->bh_evt_wq);
			status = wait_event_interruptible(hw_priv->bh_wq,
					ATBM_APOLLO_BH_RESUME == atomic_read(
						&hw_priv->bh_suspend));
			if (status < 0) {
				atbm_printk_err("Failed to wait for resume: %ld.\n", status);
				break;
			}
			bh_printk( "[BH] Device resume.\n");
			atomic_set(&hw_priv->bh_suspend, ATBM_APOLLO_BH_RESUMED);
			//wake_up(&hw_priv->bh_evt_wq);
			//atomic_add(1, &hw_priv->bh_rx);
			continue;
		}
	}

	atbm_printk_exit("%s %d \n",__func__,__LINE__);
	atbm_hif_status_set(1);
	
	//free rx buffer
	atbm_rx_bh_flush(hw_priv);
//	atomic_set(&hw_priv->bh_term, term);
	if ((!term)) {
		int loop = 3;
		atbm_printk_exit("%s %d ++ !!\n",__func__,__LINE__);
		atbm_dbg(ATBM_APOLLO_DBG_ERROR, "[BH] Fatal error, exitting.\n");

		if(!wifi_module_exit){
			hw_priv->bh_error = 1;
			while(loop-->0){
				atbm_monitor_pc(hw_priv);
				msleep(1);
			}
			
			#ifdef ATBM_USB_RESET
			hw_priv->bh_error = 0;
			atomic_set(&hw_priv->usb_reset,0);
	//		hw_priv->sbus_ops->wtd_wakeup(hw_priv->sbus_priv);
			hw_priv->sbus_ops->usb_reset(hw_priv->sbus_priv);
			status = HZ;
			status = wait_event_interruptible_timeout(hw_priv->bh_wq, ({
					term = atomic_xchg(&hw_priv->bh_term, 0);
					(term || hw_priv->bh_error);
				}), status);
			if(term)
				goto process_term;
			if(!status)
				atbm_printk_exit("%s:reset time out\n",__func__);
			if(hw_priv->bh_error)
				atbm_printk_exit("%s:hw_priv->bh_error\n",__func__);
			#endif
		}
		else {
			term = 1;
		}
#ifdef CONFIG_PM
		atbm_pm_stay_awake(&hw_priv->pm_state, 3*HZ);
#endif
		/* TODO: schedule_work(recovery) */
#ifndef HAS_PUT_TASK_STRUCT
		/* The only reason of having this stupid code here is
		 * that __put_task_struct is not exported by kernel. */
		for (;;) {
			int status = wait_event_interruptible(hw_priv->bh_wq, ({
				term = atomic_xchg(&hw_priv->bh_term, 0);
				(term);
				}));

			if (status || term)
				break;
		}
#endif
	}
	atbm_printk_exit("atbm_wifi_BH_thread stop ++\n");
	/*
	add this code just because 'linux kernel' need kthread not exit ,
	before kthread_stop func call,
	*/
	while(term){
		if(kthread_should_stop()){
			break;
		}
		schedule_timeout_uninterruptible(msecs_to_jiffies(100));
	}
	atbm_printk_exit("atbm_wifi_BH_thread stop --\n");
	return 0;
}



//################################################################################################
//################################################################################################
//################################################################################################
//################################################################################################
//################################################################################################
//################################################################################################

#if 0
#define MAX_TX_TEST_LEN 1600
#define MIN_TX_TEST_LEN 10
struct sk_buff *test_skb[1000];
int test_skb_tx_id=0;
int test_skb_tx_end_id=0;
int test_len =  MAX_TX_TEST_LEN;
int test_skb_rx_id =0;

#define TEST_MAX_CNT 1000000
extern int wsm_test_cmd(struct atbm_common *hw_priv,u8 *buffer,int size);
int atbm_usb_xmit_test(struct sbus_priv *self,unsigned int addr, const void *pdata, int len);


void atbm_device_tx_test_complete(void *priv,void *arg);

int atbm_device_tx_test(struct atbm_common *hw_priv)
{
	int ret = 0;
	struct wsm_hdr_tx *hdr;
	u32 rand =0;

	get_random_bytes(&rand, sizeof(u32));
	rand = rand&0x3ff;
	rand += rand&0x1ff;
	rand += rand&0xff;
	if(rand >MAX_TX_TEST_LEN)
		rand = MAX_TX_TEST_LEN;
	if(rand < MIN_TX_TEST_LEN)
		rand = MIN_TX_TEST_LEN;
	//test_len = rand;
	hdr=(struct wsm_hdr_tx *)test_skb[test_skb_tx_id&0x7]->data;
	hdr->len = test_len;
	//txrx test
	hdr->id = 0x1e;
	//throughput test
	//hdr->id = 0xf;
	
	hw_priv->save_buf=(u8 *)hdr;
	hw_priv->save_buf_len = test_len;
	hw_priv->save_buf_vif_selected = 0;
	//printk("hw_priv->save_buf %x\n",hw_priv->save_buf);
	//printk( "test_tx_id %d len %d\n",test_skb_tx_id,test_len);
	//hw_priv->sbus_ops->lock(hw_priv->sbus_priv);
	ret = hw_priv->sbus_ops->sbus_write_async(hw_priv->sbus_priv,0x1,hdr,hdr->len,atbm_device_tx_test_complete);
	//hw_priv->sbus_ops->unlock(hw_priv->sbus_priv);
	if(ret){
		return ret;
	}
	test_skb_tx_id++;
	//test_skb_tx_id++;
	//ret = atbm_usb_xmit_test(hw_priv->sbus_priv,0x2,hdr,hdr->len);
	//test_skb_tx_id++;
	//ret = atbm_usb_xmit_test(hw_priv->sbus_priv,0x3,hdr,hdr->len);
	//test_skb_tx_id++;
	//ret = atbm_usb_xmit_test(hw_priv->sbus_priv,0x4,hdr,hdr->len);
	//test_skb_tx_id++;

	return ret;
}


void atbm_device_tx_test_complete(void *priv,void *arg)
{
	struct atbm_common *hw_priv =priv;

	//printk( "tx_test_complete %d %d \n",test_skb_tx_id,test_skb_tx_end_id);
	if(++test_skb_tx_end_id < TEST_MAX_CNT){
		atbm_device_tx_test(hw_priv);
	}
	else {
		atbm_printk_bh("atbm_device_tx_test_complete %d \n",test_skb_tx_end_id);
		atbm_printk_bh("atbm_device_tx_test_END\n");
	}

}
void atbm_device_rx_test_complete(void *priv,void *arg);
#ifdef USB_BUS

typedef struct usb_reg_bit_t{
  u32 addr;
  u32 endbit;
  u32 startbit;
  u32 data;
}usb_reg_bit;
const usb_reg_bit usb_reg_table[]=
{
 	{0x16200024,	3,	0	,	1},
	{0x1620002c,	7,	0	,	2},
	{0x16400014,	15,	0	,	3},
	{0x1640001c,	15,	0	,	4},
	{0x16600000,	6,	0	,	5},
	{0x16700000,	16,	0	,	6},
	//{0x16700018,	7,	0	,	7},
	{0x16800024,	10,	0	,	8},
	//{0x1680005c,	2,	0 , 9 },
	//{0x1680005c,	6,	4 , 10 },
	//{0x1680005c,	10,	8 ,	11},
	//{0x1680005c,	14,	12,	12},
	//{0x1680005c,	18,	16,	13},
	//{0x1680005c,	22,	20,	14},
	//{0x1680005c,	26,	24,	15},
	//{0x1680005c,	30,	28,	16},
	{0x16900014,	9,	0 , 17 },
	{0x16900024,	12,	0	,	18},
	{0x16a00010,	4,	0 , 19 },
	{0x16a00020,	30,	0	,	20},
	{0x16100040,	31,	0	,	21},
	{0x16100020,	17,	0	,	22},
	{0x0acc01e0,	15,	0	,	23},
	{0x0acc0218,	31,	0	,	24},
	{0x09000000,	31,	0	,	25},
	{0x09003fff,	31,	0	,	26},
	{0x09004000,	31,	0	,	27},
	{0x09004fff,	31,	0	,	28},
	{0x00000000,	31,	0	,	29},
	{0x00003fff,	31,	0	,	30},
	{0x00004000,	31,	0	,	31},
	{0x00007fff,	31,	0	,	32},
	{0x00800000,	31,	0	,	33},
	{0x008027fc,	31,	0	,	34},
	{0x0ab00000,  	17,0,  	 35},
	{0x0ab0011c,	14,0,		36},
	{0x09c00004,	31,0,		37},
	{0x09c000ac,	31,0,		38},
	{0x0ac00004,	6,0,		39},
 	{0x16101004,	11,8,		15},
 	{0x16101004,	3,0,		15},
	{0x1610100c,	21,0,		42},
	//{0x0ac0036c,	31,0,		40},
	{0xff,31,0,0xff},
};
int test_tt =0;
void atbm_test_usb_reg_bit(struct atbm_common *hw_priv,const usb_reg_bit * usb_reg_bit_table)
{
   u32  uiRegValue=0;
   u32  regmask=0;
   u32  startbit,endbit;
   u32 Value,RegAddr;
   u32 const *Ptr;
   int i=0;

	//test_tt = 1;
	atbm_printk_bh("%s\n",__func__);
    Ptr = (u32*)usb_reg_bit_table;
    while (*Ptr != 0xff)
    {
         RegAddr = *Ptr++;
         endbit =  *Ptr++;
         startbit = *Ptr++;
         Value  =  *Ptr++;
	 	 atbm_printk_bh("RegAddr=%x,bit%d~bit%d\n",RegAddr,endbit,startbit);
         hw_priv->sbus_ops->sbus_read_sync(hw_priv->sbus_priv,RegAddr,&uiRegValue,4);
         regmask = ~((1<<startbit) -1);
         regmask &= ((1<<endbit) -1)|(1<<endbit);
         uiRegValue &= ~regmask;
         uiRegValue |= (Value<<startbit)&regmask;
		 atbm_printk_bh("start write reg number=%d,value=0x%x,uiRegValue=%x\n",i,uiRegValue,(Value<<startbit));
		 hw_priv->sbus_ops->sbus_write_sync(hw_priv->sbus_priv,RegAddr,&uiRegValue,4);
		 mdelay(2);
		 hw_priv->sbus_ops->sbus_read_sync(hw_priv->sbus_priv,RegAddr,&uiRegValue,4);
		 atbm_printk_bh("start read reg number=%d,value=0x%x\n",i,uiRegValue);
		 i++;

    };
	}
#endif
int atbm_device_rx_test(struct atbm_common *hw_priv)
{
	int ret = 0;

	test_skb_rx_id++;
	//printk( "test_rx_id %d\n",test_skb_rx_id);

	hw_priv->sbus_ops->lock(hw_priv->sbus_priv);
	hw_priv->sbus_ops->sbus_read_async(hw_priv->sbus_priv,0x2,NULL,RX_BUFFER_SIZE,atbm_device_rx_test_complete);
	hw_priv->sbus_ops->unlock(hw_priv->sbus_priv);

	return ret;
}

void atbm_device_rx_test_complete(void *priv,void *arg)
{
	struct atbm_common *hw_priv =priv;
	struct wsm_hdr *wsm=arg;
	//printk( "rx_test_complete %d  \n",test_skb_rx_id);

	if(wsm->id == 0x2e){
		test_skb_rx_id += wsm->len/4 -1;
	}

	if(test_skb_rx_id < TEST_MAX_CNT){
		atbm_device_rx_test(hw_priv);
	}
	else {
		atbm_printk_bh("atbm_device_rx_test END %d  \n",test_skb_rx_id);
	}
}
void atbm_usb_receive_data_cancel(struct sbus_priv *self);
int atbm_usb_pm(struct sbus_priv *self, bool  suspend);

int atbm_device_txrx_test_init(struct atbm_common *hw_priv,int caseNum)
{
	if(caseNum ==1){
		memset(test_skb,0,sizeof(test_skb));
		test_skb_tx_id=0;
		test_skb_tx_end_id=0;
		test_skb_rx_id = 0;
		test_skb[0] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[1] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[2] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[3] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[4] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[5] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[6] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		test_skb[7] = atbm_dev_alloc_skb(MAX_TX_TEST_LEN+64);
		atbm_device_rx_test(hw_priv);
		atbm_device_rx_test(hw_priv);
		atbm_device_tx_test(hw_priv);
		atbm_device_tx_test(hw_priv);
		atbm_device_tx_test(hw_priv);
		atbm_device_tx_test(hw_priv);
		//atbm_usb_pm(hw_priv->sbus_priv,1);
	}
	else if(caseNum ==0){
		//atbm_test_usb_reg_bit(hw_priv,usb_reg_table);
		//atbm_usb_pm(hw_priv->sbus_priv,0);
	}
	return 0;
}

#endif

