/*
 * WSM host interface (HI) implementation for altobeam APOLLO mac80211 drivers.
 *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 *  Based on 2010, ST-Ericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/skbuff.h>
#include <linux/wait.h>
#include <linux/skbuff.h>
#include <linux/delay.h>
#include <linux/sched.h>
#include <linux/random.h>

#include "apollo.h"
#include "wsm.h"
#include "bh.h"
#include "debug.h"
#include "hwio.h"
#include "sbus.h"
#include "mac80211/ieee80211_i.h"
#include "mac80211/rc80211_minstrel.h"
#include "mac80211/rc80211_minstrel_ht.h"


extern void etf_v2_scan_rx(struct atbm_common *hw_priv,struct sk_buff *skb,u8 rssi );
//#define CONFIG_ATBM_APOLLO_WSM_DEBUG
#if defined(CONFIG_ATBM_APOLLO_WSM_DEBUG)
#define wsm_printk  printk
#else
#define wsm_printk(...)
#endif
extern int test_cnt_packet;


#define WSM_CMD_TIMEOUT		(60 * HZ) /* With respect to interrupt loss */
#define WSM_CMD_SCAN_TIMEOUT	(15 * HZ) /* With respect to interrupt loss */
#define WSM_CMD_JOIN_TIMEOUT	(18 * HZ) /* Join timeout is 5 sec. in FW   */
#define WSM_CMD_START_TIMEOUT	(17 * HZ)
#define WSM_CMD_RESET_TIMEOUT	(14 * HZ) /* 2 sec. timeout was observed.   */
#define WSM_CMD_DEFAULT_TIMEOUT	(40 * HZ)
#define WSM_CMD_DONOT_CONFIRM_TIMEOUT	(-1)
#define WSM_SKIP(buf, size)						\
	do {								\
		if (unlikely((buf)->data + size > (buf)->end))		\
			goto underflow;					\
		(buf)->data += size;					\
	} while (0)

#define WSM_GET(buf, ptr, size)						\
	do {								\
		if (unlikely((buf)->data + size > (buf)->end))		\
			goto underflow;					\
		memcpy(ptr, (buf)->data, size);				\
		(buf)->data += size;					\
	} while (0)

#define __WSM_GET(buf, type, cvt)					\
	({								\
		type val;						\
		if (unlikely((buf)->data + sizeof(type) > (buf)->end))	\
			goto underflow;					\
		val = cvt(*(type *)(buf)->data);			\
		(buf)->data += sizeof(type);				\
		val;							\
	})
#if 0
#define WSM_SKIP(buf,size)								\
	do {												\
		if(unlikely((buf)->data + size > (buf)->end))	\
			goto underflow;								\
		(buf)->data += size;							\
	}while(0)
#endif
#define WSM_GET8(buf)  __WSM_GET(buf, u8, (u8))
#define WSM_GET16(buf) __WSM_GET(buf, u16, __le16_to_cpu)
#define WSM_GET32(buf) __WSM_GET(buf, u32, __le32_to_cpu)

#define WSM_PUT(buf, ptr, size)						\
	do {								\
		if(buf == NULL)					\
			goto nomem;					\
		if (unlikely((buf)->data + size > (buf)->end))		\
			if (unlikely(wsm_buf_reserve((buf), size)))	\
				goto nomem;				\
		memcpy((buf)->data, ptr, size);				\
		(buf)->data += size;					\
	} while (0)

#define __WSM_PUT(buf, val, type, cvt)					\
	do {								\
		if(buf == NULL)					\
			goto nomem;					\
		if (unlikely((buf)->data + sizeof(type) > (buf)->end))	\
			if (unlikely(wsm_buf_reserve((buf), sizeof(type)))) \
				goto nomem;				\
		*(type *)(buf)->data = cvt(val);			\
		(buf)->data += sizeof(type);				\
	} while (0)

#define WSM_PUT8(buf, val)  __WSM_PUT(buf, val, u8, (u8))
#define WSM_PUT16(buf, val) __WSM_PUT(buf, val, u16, __cpu_to_le16)
#define WSM_PUT32(buf, val) __WSM_PUT(buf, val, u32, __cpu_to_le32)
struct wsm_shmem_arg_s {
	void *buf;
	size_t buf_size;
};
static void wsm_buf_reset(struct wsm_buf *buf);
static int wsm_buf_reserve(struct wsm_buf *buf, size_t extra_size);
static int get_interface_id_scanning(struct atbm_common *hw_priv);
int wsm_write_shmem_confirm(struct atbm_common *hw_priv,
				struct wsm_shmem_arg_s *arg,
				struct wsm_buf *buf);
int wsm_read_shmem_confirm(struct atbm_common *hw_priv,
				struct wsm_shmem_arg_s *arg,
				struct wsm_buf *buf);
int wsm_efuse_change_data_confirm(struct atbm_common *hw_priv, struct wsm_buf *buf);

static int wsm_cmd_send(struct atbm_common *hw_priv,
			struct wsm_buf *buf,
			void *arg, u16 cmd, long tmo, int if_id);

static struct atbm_vif
	*wsm_get_interface_for_tx(struct atbm_common *hw_priv);

extern char *atbm_get_rate_power_cfg_pathfile(struct atbm_common *hw_priv, bool b2G4);

/**********************/
//1: Exception  0: Normal
int wifi_run_sta = 0;
void atbm_wifi_run_status_set(int status)
{
	wifi_run_sta = status;
	return;
}
int atbm_wifi_run_status_get(void)
{
	return wifi_run_sta;
}
/***********************/
void wsm_alloc_tx_buffer(struct atbm_common *hw_priv)
{
	spin_lock_bh(&hw_priv->tx_com_lock);
	++hw_priv->hw_bufs_used;
	spin_unlock_bh(&hw_priv->tx_com_lock);
}

int wsm_release_tx_buffer(struct atbm_common *hw_priv, int count)
{
	spin_lock_bh(&hw_priv->tx_com_lock);
	hw_priv->hw_bufs_used -= count;
	if (WARN_ON(hw_priv->hw_bufs_used < 0))
		hw_priv->hw_bufs_used=0;
	spin_unlock_bh(&hw_priv->tx_com_lock);
	if (!(hw_priv->hw_bufs_used))
		wake_up(&hw_priv->bh_evt_wq);

	return 1;
}

void wsm_alloc_tx_and_vif_buffer(struct atbm_common *hw_priv,int if_id)
{
	spin_lock_bh(&hw_priv->tx_com_lock);
	++hw_priv->hw_bufs_used;
	hw_priv->hw_bufs_used_vif[if_id] ++;
	spin_unlock_bh(&hw_priv->tx_com_lock);
}
static void wsm_release_err_data(struct atbm_common	*hw_priv,struct wsm_tx *wsm)
{
	struct atbm_queue *queue;
	u8 queue_id;
	struct sk_buff *skb;
	const struct atbm_txpriv *txpriv;

	BUG_ON(wsm == NULL);
	queue_id = atbm_queue_get_queue_id(wsm->packetID);

	BUG_ON(queue_id >= 4);
	queue = &hw_priv->tx_queue[queue_id];
	BUG_ON(queue == NULL);

	if(!atbm_queue_get_skb(queue, wsm->packetID, &skb, &txpriv)) {

//		struct ieee80211_tx_info *tx = IEEE80211_SKB_CB(skb);
		//int tx_count = 0;
//		int i;
		wsm_release_vif_tx_buffer(hw_priv,txpriv->if_id,1);
		atbm_queue_remove(queue, wsm->packetID);
	}else {
		atbm_printk_err("pkg has been free(%d)(%d)(%d)\n",hw_priv->hw_bufs_used,
			hw_priv->hw_bufs_used_vif[0],hw_priv->hw_bufs_used_vif[1]);
		wsm_release_vif_tx_buffer(hw_priv,atbm_queue_get_if_id(wsm->packetID),1);
	}
	wsm_release_tx_buffer(hw_priv, 1);
}

void wsm_force_free_tx(struct atbm_common	*hw_priv,struct wsm_tx *wsm)
{
	int wsm_id;

	if(wsm == NULL)
		return;

	wsm_id = __le16_to_cpu(wsm->hdr.id) & 0x3F;

	switch(wsm_id){
	case WSM_FIRMWARE_CHECK_ID:
		break;
	case WSM_TRANSMIT_REQ_MSG_ID:
		if(wsm->htTxParameters & __cpu_to_le32(WSM_NEED_TX_CONFIRM)){
			atbm_printk_err("release:WSM_TRANSMIT_REQ_MSG_ID\n");
			wsm_release_err_data(hw_priv,wsm);
		}
		break;
	default:
		atbm_printk_err("release:cmd\n");
		wsm_release_tx_buffer(hw_priv, 1);
		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		if(hw_priv->wsm_cmd.cmd != 0XFFFF){
			hw_priv->wsm_cmd.ret = -1;
			hw_priv->wsm_cmd.done = 1;
			hw_priv->wsm_cmd.cmd = 0xFFFF;
			hw_priv->wsm_cmd.ptr = NULL;
			hw_priv->wsm_cmd.arg = NULL;
			wake_up(&hw_priv->wsm_cmd_wq);
		}
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		break;
	}
}

static inline void wsm_cmd_lock(struct atbm_common *hw_priv)
{
	mutex_lock(&hw_priv->wsm_cmd_mux);
}

static inline void wsm_cmd_unlock(struct atbm_common *hw_priv)
{
	mutex_unlock(&hw_priv->wsm_cmd_mux);
}
static int wsm_oper_lock_flag=0;
static inline void wsm_oper_lock(struct atbm_common *hw_priv)
{
	down(&hw_priv->wsm_oper_lock);
	wsm_oper_lock_flag=1;
}

void wsm_oper_unlock(struct atbm_common *hw_priv)
{
	wsm_oper_lock_flag=0;
	up(&hw_priv->wsm_oper_lock);
}
struct wsm_arg {
	__le32 req_id;
	void *buf;
	size_t buf_size;
};
/*
*init check cmd,not need confirm
*/
/**
 * @brief 检查固件初始化状态
 *
 * @details 在驱动初始化时调用，用于检查固件是否已准备好。此命令不需要确认响应。
 *
 * **处理流程**:
 * 1. 获取 WSM 命令缓冲区
 * 2. 锁定 WSM 命令互斥锁
 * 3. 发送 WSM_FIRMWARE_CHECK_ID (0x0002) 命令，使用 WSM_CMD_DONOT_CONFIRM_TIMEOUT
 * 4. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动初始化流程
 * - 可能阻塞: 是（等待命令发送完成）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 *
 * @return 0 成功，负数表示错误
 *
 * @note 此命令不需要确认响应（WSM_CMD_DONOT_CONFIRM_TIMEOUT）
 * @note 请求 ID: 0x0002，响应 ID: 0x0402 (WSM_FIRMWARE_CHECK_CONFIRM_ID)
 *
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_firmware_init_check_req(struct atbm_common *hw_priv)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_FIRMWARE_CHECK_ID, WSM_CMD_DONOT_CONFIRM_TIMEOUT,
			   0);
	wsm_cmd_unlock(hw_priv);
	return ret;
}
static int wsm_generic_req_confirm(struct atbm_common *hw_priv,
				struct wsm_arg *arg,
				struct wsm_buf *buf)
{
	u32 req_id = WSM_GET32(buf);
	u32 status = WSM_GET32(buf);

	if(req_id != arg->req_id){
		atbm_printk_err("%s:req_id[%d][%d] err\n",__func__,arg->req_id,req_id);
		return -EINVAL;
	}

	if(status != WSM_STATUS_SUCCESS){
		atbm_printk_err("%s:status err[%d]\n",__func__,req_id);
		return -EINVAL;
	}

	WSM_GET(buf, arg->buf, arg->buf_size);

	return 0;
underflow:
	WARN_ON(1);
	return -EINVAL;
}
/**
 * @brief 通用请求（用于扩展功能）
 *
 * @details 发送通用 WSM 请求，支持子命令扩展。此函数用于发送各种扩展功能的请求，
 *          如获取 STA 信息等。
 *
 * **处理流程**:
 * 1. 验证请求数据长度（必须是 4 字节对齐）
 * 2. 锁定 WSM 命令互斥锁
 * 3. 构建 WSM 消息：写入请求 ID（req_id）和请求参数（params）
 * 4. 发送 WSM_GENERIC_REQ_ID (0x0003) 命令
 * 5. 等待响应并处理（通过 wsm_generic_req_confirm()）
 * 6. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层各种功能调用
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param req 指向 wsm_gen_req 结构体的指针，包含请求 ID、参数指针和长度
 * @param _buf 响应缓冲区指针，用于接收响应数据
 * @param buf_size 响应缓冲区大小（字节）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误（-ENOMEM 表示内存不足，-EINVAL 表示参数错误）
 *
 * @note 请求 ID: 0x0003，响应 ID: 0x0403 (WSM_GENERIC_RESP_ID)
 * @note 请求数据长度必须是 4 字节对齐
 * @note 子命令示例：WSM_GENERIC_REQ_CHILD__STA_INFO (4) - 获取 STA 信息
 *
 * @see wsm_generic_req_confirm() - 通用请求确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_generic_req(struct atbm_common *hw_priv,const struct wsm_gen_req *req,void *_buf,size_t buf_size,int if_id)
{

	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	struct wsm_arg arg;
	WARN_ON(req->req_len%4);
	wsm_cmd_lock(hw_priv);
	arg.req_id = req->req_id;
	arg.buf    = _buf;
	arg.buf_size = buf_size;
	WSM_PUT32(buf, req->req_id);
	WSM_PUT(buf, req->params, req->req_len);

	ret = wsm_cmd_send(hw_priv, buf, &arg, WSM_GENERIC_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

	nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */
/* WSM API implementation						*/

static int wsm_stop_scan_confirm(struct atbm_common *hw_priv,
			     void *arg,
			     struct wsm_buf *buf)
{
	u32 status = WSM_GET32(buf);

	atbm_printk_scan("wsm_stop_scan_confirm %x wait_complete %d\n",status,hw_priv->scan.wait_complete);
	if (status == WSM_STATUS_NOEFFECT){

		if(hw_priv->scan.wait_complete)
		{
		}

	}
	else if (status != WSM_STATUS_SUCCESS){
		atbm_printk_scan("%s:status(%d)\n",__func__,status);
		return -EINVAL;
	}
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

/* ******************************************************************** */
/* WSM API implementation						*/

static int wsm_generic_confirm(struct atbm_common *hw_priv,
			     void *arg,
			     struct wsm_buf *buf)
{
	u32 status = WSM_GET32(buf);
	if (status != WSM_STATUS_SUCCESS){
		atbm_printk_err( "%s:status(%d)\n",__func__,status);
		return -EINVAL;
	}
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

/**
 * @brief 配置驱动参数
 *
 * @details 配置驱动的基本参数，包括最大传输/接收生存时间、RTS 阈值、站点 ID、
 *          DPD 数据等。此命令会返回固件支持的频段、速率掩码和 TX 功率范围。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入配置参数（最大传输/接收生存时间、RTS 阈值、站点 ID、DPD 数据等）
 * 3. 发送 WSM_CONFIGURATION_REQ_ID (0x0009) 命令
 * 4. 等待响应并处理（通过 wsm_configuration_confirm()）
 * 5. 从响应中提取支持的频段、速率掩码和 TX 功率范围
 * 6. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动初始化流程（mac80211 .start 回调）
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_configuration 结构体的指针，包含输入和输出参数
 *            - [in]: dot11MaxTransmitMsduLifeTime, dot11MaxReceiveLifeTime, dot11RtsThreshold,
 *                    dot11StationId, dpdData, dpdData_size
 *            - [out]: dot11FrequencyBandsSupported, supportedRateMask, txPowerRange[2]
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x0009，响应 ID: 0x0409 (WSM_CONFIGURATION_RESP_ID)
 * @note 此命令在驱动初始化时调用，用于获取固件能力信息
 * @note dot11StationId 是输入输出参数，固件可能会修改 MAC 地址
 *
 * @see wsm_configuration_confirm() - 配置命令确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_configuration(struct atbm_common *hw_priv,
		      struct wsm_configuration *arg,
		      int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);
	WSM_PUT32(buf, arg->dot11MaxTransmitMsduLifeTime);

	WSM_PUT32(buf, arg->dot11MaxReceiveLifeTime);
	WSM_PUT32(buf, arg->dot11RtsThreshold);


	/* DPD block. */
	WSM_PUT16(buf, arg->dpdData_size + 12);

	WSM_PUT16(buf, 1); /* DPD version */

	WSM_PUT(buf, arg->dot11StationId, ETH_ALEN);

	WSM_PUT16(buf, 5); /* DPD flags */

	WSM_PUT(buf, arg->dpdData, arg->dpdData_size);



	ret = wsm_cmd_send(hw_priv, buf, arg, WSM_CONFIGURATION_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

static int wsm_configuration_confirm(struct atbm_common *hw_priv,
				     struct wsm_configuration *arg,
				     struct wsm_buf *buf)
{
//	int i;
	int status;

	status = WSM_GET32(buf);
	if (WARN_ON(status != WSM_STATUS_SUCCESS))
		return -EINVAL;
#if 0
	WSM_GET(buf, arg->dot11StationId, ETH_ALEN);
	arg->dot11FrequencyBandsSupported = WSM_GET8(buf);
	WSM_SKIP(buf, 1);
	arg->supportedRateMask = WSM_GET32(buf);
	for (i = 0; i < 2; ++i) {
		arg->txPowerRange[i].min_power_level = WSM_GET32(buf);
		arg->txPowerRange[i].max_power_level = WSM_GET32(buf);
		arg->txPowerRange[i].stepping = WSM_GET32(buf);
	}
#endif
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

/* ******************************************************************** */

/**
 * @brief 复位固件
 *
 * @details 复位固件，可选择是否复位统计信息。此命令用于恢复固件状态或清除统计计数器。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入链路 ID 和复位统计标志
 * 3. 发送 WSM_RESET_REQ_ID (0x000A) 命令，包含链路 ID
 * 4. 等待响应并处理（通过 wsm_reset_confirm()）
 * 5. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动错误恢复流程、固件重启流程，断网
 * - 可能阻塞: 是（等待命令响应，超时 14 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_reset 结构体的指针，包含复位参数
 *            - link_id: 链路 ID（多链路场景，单链路通常为 0）
 *            - reset_statistics: 是否复位统计信息（true: 复位, false: 保留）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x000A，响应 ID: 0x040A (WSM_RESET_RESP_ID)
 * @note 命令超时时间：14 秒 (WSM_CMD_RESET_TIMEOUT)
 * @note 如果 reset_statistics = true，会复位所有统计计数器
 *
 * @see wsm_reset_confirm() - 复位命令确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_reset(struct atbm_common *hw_priv, const struct wsm_reset *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 cmd = 0x000A | WSM_TX_LINK_ID(arg->link_id);

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, arg->reset_statistics ? 0 : 1);
	ret = wsm_cmd_send(hw_priv, buf, NULL, cmd, WSM_CMD_RESET_TIMEOUT,
				if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

struct wsm_mib {
	u16 mibId;
	void *buf;
	size_t buf_size;
};

/**
 * @brief 读取 MIB（Management Information Base）值
 *
 * @details 从固件读取指定的 MIB 值。MIB 用于存储和查询各种配置和状态信息。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入 MIB ID
 * 3. 发送 WSM_READ_MIB_REQ_ID (0x0005) 命令
 * 4. 等待响应并处理（通过 wsm_read_mib_confirm()）
 * 5. 从响应中提取 MIB 值到缓冲区
 * 6. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层各种功能调用（查询状态、获取配置等）
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param mibId MIB ID（见 WSM_MIB_ID_* 定义，如 WSM_MIB_ID_DOT11_STATION_ID、
 *              WSM_MIB_ID_DOT11_CURRENT_TX_POWER_LEVEL、WSM_MIB_ID_STATISTICS_TABLE 等）
 * @param _buf 读取缓冲区指针，用于接收 MIB 值
 * @param buf_size 缓冲区大小（字节）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x0005，响应 ID: 0x0405 (WSM_READ_MIB_RESP_ID)
 * @note 常用 MIB ID 见 wsm.h:451-678
 * @note 缓冲区大小必须足够容纳 MIB 值
 *
 * @see wsm_read_mib_confirm() - 读取 MIB 命令确认处理函数
 * @see wsm_write_mib() - 写入 MIB 函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_read_mib_tmo(struct atbm_common *hw_priv, u16 mibId, void *_buf,
		     size_t buf_size, int if_id, long tmo)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	struct wsm_mib mib_buf = {
		.mibId = mibId,
		.buf = _buf,
		.buf_size = buf_size,
	};

	wsm_cmd_lock(hw_priv);

	WSM_PUT16(buf, mibId);
	WSM_PUT16(buf, 0);

	ret = wsm_cmd_send(hw_priv, buf, &mib_buf, WSM_READ_MIB_REQ_ID, tmo, if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

int wsm_read_mib(struct atbm_common *hw_priv, u16 mibId, void *_buf,
			size_t buf_size,int if_id)
{
	return wsm_read_mib_tmo(hw_priv, mibId, _buf, buf_size, if_id,
				WSM_CMD_TIMEOUT);
}

static int wsm_read_mib_confirm(struct atbm_common *hw_priv,
				struct wsm_mib *arg,
				struct wsm_buf *buf)
{
	u16 size;
	if (WARN_ON(WSM_GET32(buf) != WSM_STATUS_SUCCESS))
		return -EINVAL;

	if (WARN_ON(WSM_GET16(buf) != arg->mibId))
		return -EINVAL;

	size = WSM_GET16(buf);
	if (size > arg->buf_size)
		size = arg->buf_size;

	WSM_GET(buf, arg->buf, size);
	arg->buf_size = size;
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

/* ******************************************************************** */

/**
 * @brief 写入 MIB（Management Information Base）值
 *
 * @details 向固件写入指定的 MIB 值。MIB 用于配置和更新各种参数。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入 MIB ID 和 MIB 值
 * 3. 发送 WSM_WRITE_MIB_REQ_ID (0x0006) 命令
 * 4. 等待响应并处理（通过 wsm_write_mib_confirm()）
 * 5. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层各种功能调用（配置参数、更新状态等）
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param mibId MIB ID（见 WSM_MIB_ID_* 定义，如 WSM_MIB_ID_DOT11_RTS_THRESHOLD、
 *              WSM_MIB_ID_OPERATIONAL_POWER_MODE、WSM_MIB_ID_SET_ASSOCIATION_MODE 等）
 * @param _buf 写入数据缓冲区指针，包含要写入的 MIB 值
 * @param buf_size 数据大小（字节）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x0006，响应 ID: 0x0406 (WSM_WRITE_MIB_RESP_ID)
 * @note 常用 MIB ID 见 wsm.h:451-678
 * @note 数据大小必须与 MIB 值类型匹配
 *
 * @see wsm_write_mib_confirm() - 写入 MIB 命令确认处理函数
 * @see wsm_read_mib() - 读取 MIB 函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_write_mib(struct atbm_common *hw_priv, u16 mibId, void *_buf,
			size_t buf_size, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	struct wsm_mib mib_buf = {
		.mibId = mibId,
		.buf = _buf,
		.buf_size = buf_size,
	};

	wsm_cmd_lock(hw_priv);

	WSM_PUT16(buf, mibId);
	WSM_PUT16(buf, buf_size);
	WSM_PUT(buf, _buf, buf_size);

	ret = wsm_cmd_send(hw_priv, buf, &mib_buf, WSM_WRITE_MIB_REQ_ID, WSM_CMD_TIMEOUT,
			if_id);
	if(ret == -3){
		goto disconnect;
	}
	else if(ret){
		goto nomem;
	}
	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	atbm_printk_err("<WARNING> wsm_write_mib fail !!! mibId=%d\n",mibId);
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;

disconnect:
	atbm_printk_err("<WARNING> wsm_write_mib fail !!! mibId=%d, HIF disconnect\n",mibId);
	wsm_cmd_unlock(hw_priv);
	return 0;

}

static int wsm_write_mib_confirm(struct atbm_common *hw_priv,
				struct wsm_mib *arg,
				struct wsm_buf *buf,
				int interface_link_id)
{
	int ret;
	struct atbm_vif *priv;

		interface_link_id = 0;

	ret = wsm_generic_confirm(hw_priv, arg, buf);
	if (ret)
		return ret;

	if (arg->mibId == WSM_MIB_ID_OPERATIONAL_POWER_MODE) {
		const char *p = arg->buf;

		/* Power save is enabled before add_interface is called */
		if (!hw_priv->vif_list[interface_link_id])
			return 0;
		/* OperationalMode: update PM status. */
		priv = ABwifi_hwpriv_to_vifpriv(hw_priv,
					interface_link_id);
		if (!priv)
			return 0;
		atbm_enable_powersave(priv,
				(p[0] & 0x0F) ? true : false);
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	}
	return 0;
}



/* ******************************************************************** */

extern struct sk_buff *ieee80211_probereq_get_etf(struct ieee80211_hw *hw,
				       struct ieee80211_vif *vif,
				       const u8 *ssid, size_t ssid_len,
				       size_t total_len);

extern struct sk_buff *ieee80211_probereq_get_etf_v2(struct ieee80211_hw *hw,
				       struct ieee80211_vif *vif,
				       const u8 *ssid, size_t ssid_len,
				       size_t total_len);
#ifdef CONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED
extern struct sk_buff *ieee80211_probereq_get_etf_for_send_result(struct ieee80211_hw *hw,
				       struct ieee80211_vif *vif,
				       const u8 *ssid, size_t ssid_len,
				       size_t total_len);
#endif
int wsm_start_tx_param_set(struct atbm_common *hw_priv, struct ieee80211_vif *vif,bool start)
{
	int ret = 0;
	u32 len = 0;
	struct wsm_set_chantype arg = {
	.band = 0,			//0:2.4G,1:5G
	.flag = start? BIT(WSM_SET_CHANTYPE_FLAGS__ETF_TEST_START):0,			//no use
	.channelNumber = hw_priv->etf_channel , // channel number
	.channelType =  hw_priv->etf_channel_type,	// channel type
	};

	struct wsm_template_frame frame = {
		.frame_type = WSM_FRAME_TYPE_PROBE_REQUEST,
	};
	len = hw_priv->etf_len;

	if(hw_priv->etf_greedfiled == 1){
		arg.flag |= BIT(WSM_SET_CHANTYPE_FLAGS__ETF_GREEDFILED);
	}

	//printk("hw_priv->etf_greedfiled:%d\n", hw_priv->etf_greedfiled);

	atbm_printk_always("etf_channel = %d etf_channel_type %d\n", hw_priv->etf_channel,hw_priv->etf_channel_type);
	ret = wsm_set_chantype_func(hw_priv,&arg,0);

	if(start==0)
		return ret;

	if(len>1000)
		len = 1000;

	if(len<200)
		len = 200;

	frame.skb = ieee80211_probereq_get_etf(hw_priv->hw, vif, "tttttttt", 8,len);

	ret = wsm_set_template_frame(hw_priv, &frame, 0);
	if (frame.skb)
		atbm_dev_kfree_skb(frame.skb);


	return ret;
}


int wsm_start_tx_param_set_v2(struct atbm_common *hw_priv, struct ieee80211_vif *vif,bool start)
{
	int ret = 0;
	struct wsm_set_chantype arg = {
	.flag = start? BIT(WSM_SET_CHANTYPE_PRB_TPC):0,			//probreq use tpc
	};


	struct wsm_template_frame frame = {
		.frame_type = WSM_FRAME_TYPE_PROBE_REQUEST,
	};

	ret = wsm_set_chantype_func(hw_priv,&arg,0);
	//printk("wsm_start_tx_param_set_v2\n");
	frame.skb = ieee80211_probereq_get_etf_v2(hw_priv->hw, vif, "tttttttt", 0,1000);
	if(ret == 0)
		ret = wsm_set_template_frame(hw_priv, &frame, 0);
	if (frame.skb)
		atbm_dev_kfree_skb(frame.skb);


	return ret;


}
#ifdef CONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED
int wsm_send_result_param_set(struct atbm_common *hw_priv, struct ieee80211_vif *vif,bool start)
{
	struct wsm_set_chantype arg = {
	.flag = start? BIT(WSM_SET_CHANTYPE_PRB_TPC):0,			//probreq use tpc
	};


	struct wsm_template_frame frame = {
		.frame_type = WSM_FRAME_TYPE_PROBE_REQUEST,
	};

	wsm_set_chantype_func(hw_priv,&arg,0);
	frame.skb = ieee80211_probereq_get_etf_for_send_result(hw_priv->hw, vif, "tttttttt", 0,1000);

	 wsm_set_template_frame(hw_priv, &frame, 0);
	if (frame.skb)
		atbm_dev_kfree_skb(frame.skb);


	return 1;


}
#endif
int wsm_start_scan_etf(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{

	struct wsm_scan scan;
	struct wsm_ssid  ssids;
	struct wsm_scan_ch	ch[2];
	struct atbm_vif *priv = ABwifi_get_vif_from_ieee80211(vif);


	u32 channel = hw_priv->etf_channel;
	u32 rate = hw_priv->etf_rate;
	hw_priv->scan.if_id = priv->if_id;
	memset(&scan,0,sizeof(struct wsm_scan));



	scan.scanFlags = 0; /* bit 0 set => forced background scan */
	scan.maxTransmitRate = rate;
	scan.autoScanInterval = (0xbaU << 24)|(30 * 1024); /* 30 seconds, -70 rssi */
	scan.numOfProbeRequests = 0xff;
	scan.numOfChannels =2;
	scan.numOfSSIDs = 1;
	scan.probeDelay = 1;
	scan.scanType =WSM_SCAN_TYPE_FOREGROUND;


	scan.ssids = &ssids;
	scan.ssids->length = 4;
	memcpy(ssids.ssid,"tttt",4);
	scan.ch = &ch[0];
	scan.ch[0].number = channel;
	scan.ch[0].minChannelTime= 10;
	scan.ch[0].maxChannelTime= 11;
	scan.ch[0].txPowerLevel= 3;
	scan.ch[1].number = channel;
	scan.ch[1].minChannelTime= 10;
	scan.ch[1].maxChannelTime= 11;
	scan.ch[1].txPowerLevel= 3;

	return wsm_scan(hw_priv,&scan,0);
}


int wsm_start_scan_etf_v2(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{

	struct wsm_scan scan;
	struct wsm_ssid  ssids;
	struct wsm_scan_ch	ch[2];
	struct atbm_vif *priv = ABwifi_get_vif_from_ieee80211(vif);


	u32 channel = hw_priv->etf_channel;
	u32 rate = hw_priv->etf_rate;
	hw_priv->scan.if_id = priv->if_id;
	memset(&scan,0,sizeof(struct wsm_scan));



	scan.scanFlags = 0; /* bit 0 set => forced background scan */
	scan.maxTransmitRate = rate;
	scan.autoScanInterval = (0xbaU << 24)|(30 * 1024); /* 30 seconds, -70 rssi */
	scan.numOfProbeRequests = 200;
	scan.numOfChannels =1;
	scan.numOfSSIDs = 1;
	scan.probeDelay = 5;
	scan.scanType =WSM_SCAN_TYPE_FOREGROUND;


	scan.ssids = &ssids;
	scan.ssids->length = 0;
	memcpy(ssids.ssid,"tttttttt",8);
	scan.ch = &ch[0];
	scan.ch[0].number = channel;
	scan.ch[0].minChannelTime= 10;
	scan.ch[0].maxChannelTime= 11;
	scan.ch[0].txPowerLevel= 3;

	return wsm_scan(hw_priv,&scan,0);
}
#ifdef CONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED
int wsm_send_result_start_scan_etf(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{

	struct wsm_scan scan;
	struct wsm_ssid  ssids;
	struct wsm_scan_ch	ch[2];
	struct atbm_vif *priv = ABwifi_get_vif_from_ieee80211(vif);


	u32 channel = hw_priv->etf_channel;
	u32 rate = hw_priv->etf_rate;
	hw_priv->scan.if_id = priv->if_id;
	memset(&scan,0,sizeof(struct wsm_scan));



	scan.scanFlags = 0; /* bit 0 set => forced background scan */
	scan.maxTransmitRate = rate;
	scan.autoScanInterval = (0xbaU << 24)|(30 * 1024); /* 30 seconds, -70 rssi */
	scan.numOfProbeRequests = 30;
	scan.numOfChannels =1;
	scan.numOfSSIDs = 1;
	scan.probeDelay = 5;
	scan.scanType =WSM_SCAN_TYPE_FOREGROUND;


	scan.ssids = &ssids;
	scan.ssids->length = 0;
	memcpy(ssids.ssid,"tttttttt",8);
	scan.ch = &ch[0];
	scan.ch[0].number = channel;
	scan.ch[0].minChannelTime= 10;
	scan.ch[0].maxChannelTime= 11;
	scan.ch[0].txPowerLevel= 3;

	return wsm_scan(hw_priv,&scan,0);
}
#endif
//get efuse remain bits
int wsm_get_efuse_status(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{
	int remainBit = 0;
	//struct efuse_headr efuse_temp;
	//memset(&efuse_temp, 0, sizeof(struct efuse_headr));
	wsm_get_efuse_remain_bit(hw_priv, &remainBit, sizeof(int));
	//printk("remainBit:%d\n", remainBit);

	return remainBit;
}


int wsm_start_tx(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{
	int ret = 0;
	hw_priv->bStartTx = 1;
	hw_priv->bStartTxWantCancel = 0;
	hw_priv->etf_test_v2 =0;
	ret = wsm_start_tx_param_set(hw_priv,vif,1);
	if(ret == 0){
		ret = wsm_start_scan_etf(hw_priv,vif);
		if(ret){
			atbm_printk_err("wsm_start_scan_etf error %d\n",ret);
		}
	}
	return ret;
}


extern u32 chipversion;
extern struct efuse_headr efuse_data_etf;
int wsm_start_tx_v2(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{
//	u8 CodeValue;
	int ret = 0;
	int efuse_remainbit = 0;
	hw_priv->bStartTx = 1;
	hw_priv->bStartTxWantCancel = 1;
	hw_priv->etf_test_v2 =1;

	efuse_remainbit = wsm_get_efuse_status(hw_priv, vif);
	atbm_printk_debug("efuse remain bit:%d\n", efuse_remainbit);

	memset(&efuse_data_etf, 0, sizeof(struct efuse_headr));
	ret = wsm_get_efuse_data(hw_priv,(void *)&efuse_data_etf,sizeof(struct efuse_headr));
	if(chipversion == 0x24)
	{
		if(efuse_remainbit <= 12)
			atbm_printk_always("This board already tested and passed!\n");
	}
	else if(chipversion == 0x49)
	{
		if(efuse_remainbit <= 503)
			atbm_printk_always("This board already tested and passed!\n");
	}

	//init_timer(&hw_priv->etf_expire_timer);
	//hw_priv->etf_expire_timer.expires = jiffies+10*100;
	//hw_priv->etf_expire_timer.data = (unsigned long)hw_priv;
	//hw_priv->etf_expire_timer.function = atbm_etf_test_expire_timer;
	//add_timer(&hw_priv->etf_expire_timer);
	if(ret == 0)
	{
		ret = wsm_start_tx_param_set_v2(hw_priv,vif,1);
		if(ret == 0)
			ret = wsm_start_scan_etf_v2(hw_priv,vif);
		else
			atbm_printk_err("%s:%d\n", __func__, __LINE__);
	}
	else
	{
		atbm_printk_err("%s:%d\n", __func__, __LINE__);
	}

	return ret;
}
#ifdef CONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED
int wsm_send_result(struct atbm_common *hw_priv, struct ieee80211_vif *vif )
{
	//hw_priv->bStartTx = 1;
	/* sigmastar test:send package for control golden`s led, and golden do not send response,
		so bStartTxWantCancel must set 0
	*/
	//hw_priv->bStartTxWantCancel = 1;//bStartTxWantCancel=1:get rxrssi and rxevm from lmc
	//hw_priv->etf_test_v2 =1;


	wsm_send_result_param_set(hw_priv,vif,1);
	wsm_send_result_start_scan_etf(hw_priv,vif);

	return 0;
}
#endif
int wsm_stop_tx(struct atbm_common *hw_priv)
{
	int ret = 0;
	struct atbm_vif *priv = __ABwifi_hwpriv_to_vifpriv(hw_priv,
					hw_priv->scan.if_id);
	wsm_start_tx_param_set(hw_priv,priv->vif,0);
	//hw_priv->bStartTx = 0;
	hw_priv->bStartTxWantCancel = 1;
	return ret;
}


/* ******************************************************************** */

/**
 * @brief 启动扫描
 *
 * @details 启动 WiFi 网络扫描，支持主动扫描和被动扫描。可以扫描指定频段、信道和 SSID。
 *
 * **处理流程**:
 * 1. 验证参数（信道数量、SSID 数量、频段）
 * 2. 锁定 WSM 操作锁和命令锁
 * 3. 构建 WSM 消息：写入扫描参数（频段、扫描类型、扫描标志、最大传输速率、
 *    自动扫描间隔、Probe Request 数量、信道数量、SSID 数量、Probe 延迟、
 *    SSID 列表、信道列表）
 * 4. 发送 WSM_START_SCAN_REQ_ID (0x0007) 命令
 * 5. 等待响应并处理（通过 wsm_start_scan_confirm()）
 * 6. 解锁 WSM 命令锁和操作锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层扫描流程（mac80211 扫描请求）
 * - 可能阻塞: 是（等待命令响应，超时 15 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_scan 结构体的指针，包含扫描参数
 *            - band: 频段（WSM_PHY_BAND_2_4G 或 WSM_PHY_BAND_5G）
 *            - scanType: 扫描类型（WSM_SCAN_TYPE_FOREGROUND/BACKGROUND/AUTO）
 *            - scanFlags: 扫描标志（WSM_SCAN_FLAG_*）
 *            - numOfChannels: 扫描信道数量（最大 14）
 *            - numOfSSIDs: SSID 数量（最大 2）
 *            - ssids: SSID 列表（用于定向扫描）
 *            - ch: 信道列表（包含每个信道的扫描参数）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示参数错误）
 *
 * @note 请求 ID: 0x0007，响应 ID: 0x0407 (WSM_START_SCAN_RESP_ID)
 * @note 命令超时时间：15 秒 (WSM_CMD_SCAN_TIMEOUT)
 * @note 扫描完成后会收到 WSM_SCAN_COMPLETE_IND_ID (0x0806) 事件
 * @note 如果 numOfProbeRequests = 0，执行被动扫描（不发送 Probe Request）
 *
 * @see wsm_stop_scan() - 停止扫描函数
 * @see wsm_scan_complete_indication() - 扫描完成事件处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_scan(struct atbm_common *hw_priv, const struct wsm_scan *arg,
		int if_id)
{
	int i;
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	if (unlikely(arg->numOfChannels > 48))
		return -EINVAL;

	if (unlikely(arg->numOfSSIDs > WSM_SCAN_MAX_NUM_OF_SSIDS))
		return -EINVAL;

	if (unlikely(arg->band > 1))
		return -EINVAL;

	wsm_oper_lock(hw_priv);
	wsm_cmd_lock(hw_priv);
	WSM_PUT8(buf, arg->band);
	WSM_PUT8(buf, arg->scanType);
	WSM_PUT8(buf, arg->scanFlags);
	WSM_PUT8(buf, arg->maxTransmitRate);
	WSM_PUT32(buf, arg->autoScanInterval);
	WSM_PUT8(buf, arg->numOfProbeRequests);
	WSM_PUT8(buf, arg->numOfChannels);
	WSM_PUT8(buf, arg->numOfSSIDs);
	WSM_PUT8(buf, arg->probeDelay);

	for (i = 0; i < arg->numOfChannels; ++i) {
		WSM_PUT16(buf, arg->ch[i].number);
		WSM_PUT16(buf, arg->ch[i].flags);
		WSM_PUT32(buf, arg->ch[i].minChannelTime);
		WSM_PUT32(buf, arg->ch[i].maxChannelTime);
		WSM_PUT32(buf, 0);
	}

	for (i = 0; i < arg->numOfSSIDs; ++i) {
		WSM_PUT32(buf, arg->ssids[i].length);
		WSM_PUT(buf, &arg->ssids[i].ssid[0],
				sizeof(arg->ssids[i].ssid));
	}

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_START_SCAN_REQ_ID, WSM_CMD_SCAN_TIMEOUT,
			   if_id);
	wsm_cmd_unlock(hw_priv);
	if (ret){
		wsm_oper_unlock(hw_priv);
	}
//	printk("wsm_scan2--\n");
	return ret;

nomem:
//	printk("wsm_scan3--\n");
	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

int wsm_stop_scan(struct atbm_common *hw_priv, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_STOP_SCAN_REQ_ID, WSM_CMD_TIMEOUT,
			   if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;
}
#ifdef  CONFIG_SUPPORT_MIAP_BUG
	extern int g_havetxfailsn;
	extern unsigned long g_havetxfailsn_time;
#endif  //#ifdef  CONFIG_SUPPORT_MIAP_BUG

/**
 * @brief TX 确认处理函数
 *
 * @details 处理固件发送的 TX 确认消息。当数据包发送完成后，固件会发送此消息，
 *          包含发送状态、发送速率、ACK 失败次数、延迟信息等。
 *
 * **处理流程**:
 * 1. 从 WSM 缓冲区提取 TX 确认信息（packetID, status, txedRate, ackFailures,
 *    flags, mediaDelay, txQueueDelay 等）
 * 2. 根据 flags 判断是否需要提取速率表（NumOfTxRate, RateTable）
 * 3. 调用回调函数 `hw_priv->wsm_cbc.tx_confirm()` 处理 TX 确认
 * 4. 回调函数会更新速率控制、释放 skb、更新统计信息等
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param buf 指向 wsm_buf 结构体的指针，包含 TX 确认数据
 * @param interface_link_id 接口/链路 ID（从 WSM ID 中提取）
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示缓冲区下溢）
 *
 * @note 这不是命令请求，而是固件发送的 TX 确认消息（WSM_TX_REQ_ID = 0x0404）
 * @note packetID 用于匹配发送时的数据包 ID
 * @note status 表示发送状态（WSM_STATUS_*）
 * @note 如果 flags & BIT(8)，表示包含速率表信息
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see wsm_tx() - TX 请求函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
static int wsm_tx_confirm(struct atbm_common *hw_priv,
			  struct wsm_buf *buf,
			  int interface_link_id)
{
	struct wsm_tx_confirm tx_confirm;
	tx_confirm.packetID = WSM_GET32(buf);
	tx_confirm.status = WSM_GET32(buf);
	tx_confirm.txedRate = WSM_GET8(buf);
	tx_confirm.ackFailures = WSM_GET8(buf);
	tx_confirm.flags = WSM_GET16(buf);
	tx_confirm.mediaDelay = WSM_GET32(buf);
	tx_confirm.txQueueDelay = WSM_GET32(buf);

	/* TODO:COMBO:linkID will be stored in packetID*/
	/* TODO:COMBO: Extract traffic resumption map */
	if(tx_confirm.flags & BIT(8)){
	   tx_confirm.NumOfTxRate = WSM_GET32(buf);
	   tx_confirm.RateTable   = buf->data;
	}


	tx_confirm.if_id = atbm_queue_get_if_id(tx_confirm.packetID);
	tx_confirm.link_id = atbm_queue_get_link_id(tx_confirm.packetID);
	spin_lock_bh(&hw_priv->tx_com_lock);
	hw_priv->wsm_txconfirm_num++;
	spin_unlock_bh(&hw_priv->tx_com_lock);

	wsm_release_vif_tx_buffer(hw_priv, tx_confirm.if_id, 1);

	if (hw_priv->wsm_cbc.tx_confirm)
		hw_priv->wsm_cbc.tx_confirm(hw_priv, &tx_confirm);
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}
static int wsm_multi_tx_confirm(struct atbm_common *hw_priv,
				struct wsm_buf *buf, int interface_link_id)
{
	struct atbm_vif *priv;
	int ret;
	int count;
	int i;
	count = WSM_GET32(buf);
	if (WARN_ON(count <= 0))
		return -EINVAL;
	else if (count > 1) {
		ret = wsm_release_tx_buffer(hw_priv,  count - 1);
		if (ret < 0)
			return ret;
		if (ret > 0)
			atbm_bh_wakeup(hw_priv);
	}
	priv = ABwifi_hwpriv_to_vifpriv(hw_priv, interface_link_id);
	if (priv) {
		atbm_debug_txed_multi(priv, count);
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	}
	for (i = 0; i < count; ++i) {
		ret = wsm_tx_confirm(hw_priv, buf, interface_link_id);
		if (ret)
			return ret;
	}
	return ret;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

/* ******************************************************************** */

extern const s8 MCS_LUT_20M[];
extern const s8 MCS_LUT_40M[];
extern const s8 MCS_LUT_20M_Cronus[];
extern const s8 MCS_LUT_40M_Cronus[];
#if ATBM_COUNTRY_POWER_LIMIT_EN
extern s8 MCS_LUT_20UL_OFDM_5G[];
extern s8 MCS_LUT_40M_OFDM_5G[];
extern s8 MCS_LUT_20M_OFDM_NEW[];
extern s8 MCS_LUT_40M_OFDM_NEW[];
extern s8 MCS_LUT_20UL_OFDM_5G_NEW[];
extern s8 MCS_LUT_40M_OFDM_5G_NEW[];
#endif

extern int rate_txpower_cfg[RATE_CFG_TXPOWER_ARRY_MAX];
extern int rate_txpower_cfg_5g[RATE_CFG_TXPOWER_ARRY_MAX];
extern int atbm_get_rate_delta_gain(char *src_file, int *dst, int itemMax);
extern int atbm_cronus_get_rate_delta_gain(char *src_file, int *dst);
extern int atbm_rate_power_cfg_validate(u32 chip_id, const char *src_file, bool b2G4);

extern void atbm_set_power_by_mode(int wifi_mode, int ofdm_mode, int bw, int rateIndex, int delfault_power, int power_delta, int powerTarFlag);
extern void atbm_cronus_set_power_by_mode(int wifi_mode, int ofdm_mode, int bw, int rateIndex, int delfault_power, int power_delta, int powerTarFlag);

#if ATBM_COUNTRY_POWER_LIMIT_EN
struct atbm_country_power_limit {
	const char code[2];
	u16 max_2g4_01dbm;
	u16 max_5g_01dbm;
};

static const struct atbm_country_power_limit atbm_oceanus_country_power_limits[] = {
	{{'C', 'N'}, 200, 200},
	{{'U', 'S'}, 230, 230},
	{{'J', 'P'}, 200, 170},
};

static const struct atbm_country_power_limit *
atbm_get_country_power_limit(const char *country_code)
{
	int i = 0;

	if (!country_code)
		return NULL;

	for (i = 0; i < ARRAY_SIZE(atbm_oceanus_country_power_limits); i++) {
		if ((atbm_oceanus_country_power_limits[i].code[0] == country_code[0]) &&
		    (atbm_oceanus_country_power_limits[i].code[1] == country_code[1]))
			return &atbm_oceanus_country_power_limits[i];
	}

	return NULL;
}

static void atbm_cap_rate_power_array(u8 *rate_power, int start, int end, u8 max_power_qdbm)
{
	int i = 0;

	if (!rate_power)
		return;

	for (i = start; i <= end; i++) {
		if (rate_power[i] > max_power_qdbm)
			rate_power[i] = max_power_qdbm;
	}
}
#endif //#if ATBM_COUNTRY_POWER_LIMIT_EN

//------------------------------------------------cronus lite/demeter/oceanus

//target_power[0]:0:2.4G;1:5G;
//target_power[1]:0:20M;1:40M;
//target_power[2]:power target
//2.4G:
//20M:11b 1M~11ax mcs11  summary 33
//40M:11g 6M~11ax mcs11  summary 31
//5G:
//20M:11g 6M~11ax mcs11  summary 31
//40M:11g 6M~11ax mcs11  summary 31

//------------------------------------------------oceanus lite

//target_power[0]:0:2.4G;1:5G;
//target_power[1]:0:20M;1:40M;
//target_power[2]:power target
//2.4G:
//20M:11b 1M~11ax mcs11  summary 40 不包含ER SU
//40M:11g 6M~11ax mcs11  summary 38 不包含ER SU
//5G:
//20M:11g 6M~11ax mcs11  summary 38 不包含ER SU
//40M:11g 11n MCS0~11ax mcs11  summary 30 不包含ER SU

int wsm_set_rate_power(struct atbm_common *hw_priv, u8 *rate_txpower, bool b5G)
{
	u8 target_power[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	int ret = -1;
	int power_20M_max = 0;
	int power_40M_max = 0;
	char *str = NULL;
	//int power_20M_5g_max = 0;
	//int power_40M_5g_max = 0;

	if(IS_CRONUS_LITE((hw_priv->chip_id))||
		(IS_DEMETER(hw_priv->chip_id)))
	{
#if SET_TXPOWER_SUPPORT_VHT_2G4
		//cronus lite support 11ac
		//20M:rate_txpower[1]~rate_txpower[33] 33=11b(2)+11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[34]~rate_txpower[64] 31=11gn(9)+11ac(10)+11ax(12)
		//20M

		power_20M_max = POW_20M_MAX;
		power_40M_max = POW_40M_MAX;

#else
		//cronus lite not support 11ac
		//20M:rate_txpower[1]~rate_txpower[23] 23=11b(2)+11gn(9)+11ax(12)
		//40M:rate_txpower[24]~rate_txpower[44] 21=11gn(9)+11ax(12)
		//20M

		power_20M_max = POW_20M_MAX_NO_AC;
		power_40M_max = POW_40M_MAX_NO_AC;
#endif

	}
	else if(IS_OCEANUS(hw_priv->chip_id))
	{
		//---------------------------------------------------Oceanus 2.4G
		//20M:rate_txpower[1]~rate_txpower[33] 33=11b(2)+11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[34]~rate_txpower[64] 31=11gn(9)+11ac(10)+11ax(12)
		//20M
		power_20M_max = POW_20M_MAX;
		power_40M_max = POW_40M_MAX;
		//---------------------------------------------------Oceanus 5G
		//20M:rate_txpower[1]~rate_txpower[31] 31=11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[32]~rate_txpower[62] 31=11gn(9)+11ac(10)+11ax(12)
		if(b5G)
		{
			power_20M_max = POW_20M_5G_MAX;
			power_40M_max = POW_40M_5G_MAX;
		}
		//power_20M_5g_max = POW_20M_5G_MAX;
		//power_40M_5g_max = POW_40M_5G_MAX;
	}
	else if(IS_OCEANUS_LITE(hw_priv->chip_id))
	{
		//---------------------------------------------------Oceanus lite 2.4G
		//rate_txpower arrary:
		//20M:rate_txpower[1]~rate_txpower[40] 40=11b(2)+11g(8)+11n(8)+11ac(10)+11ax(12)
		//40M:rate_txpower[41]~rate_txpower[70] 30=11n(8)+11ac(10)+11ax(12)
		power_20M_max = POW_20M_MAX_NEW;
		power_40M_max = POW_40M_MAX_NEW;
		//---------------------------------------------------Oceanus lite 5G
		//rate_txpower arrary:
		//20M:rate_txpower[1]~rate_txpower[38] 38=11g(8)+11n(8)+11ac(10)+11ax(12)
		//40M:rate_txpower[39]~rate_txpower[68] 30=11n(8)+11ac(10)+11ax(12)
		if(b5G)
		{
			power_20M_max = POW_20M_5G_MAX_NEW;
			power_40M_max = POW_40M_5G_MAX_NEW;
		}
		//power_20M_5g_max = POW_20M_5G_MAX_NEW;
		//power_40M_5g_max = POW_40M_5G_MAX_NEW;
	}

	if(NULL == rate_txpower)
	{
		atbm_printk_err("rate_txpower is null\n");
		return -EINVAL;
	}

	str = b5G?"5G":"2G4";
/*
	atbm_printk_always("=====%s 20M====\n", str);
	for(i=1;i<=power_20M_max;i++)
		atbm_printk_always("[%d]=%d\n", i, (s8)rate_txpower[i]);
*/
	target_power[0] = b5G;

	target_power[1] = 0;
	memcpy(&target_power[2], &rate_txpower[1], power_20M_max);
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_TX_TARGET_POWER_CONFIG, target_power, power_20M_max+2, 0);
	if(ret != 0){
		atbm_printk_err("%s:set %s 20M power fail(%d)\n", __func__, str, ret);
	}
/*
	atbm_printk_always("=====%s 40M====\n", str);
	for(i=power_20M_max+1;i<power_20M_max+1+power_40M_max;i++)
		atbm_printk_always("[%d]=%d\n", i, (s8)rate_txpower[i]);
*/
	//40M
	target_power[1] = 1;
	memcpy(&target_power[2], &rate_txpower[power_20M_max+1], power_40M_max);
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_TX_TARGET_POWER_CONFIG, target_power, power_40M_max+2, 0);
	if(ret != 0){
		atbm_printk_err("%s:set %s 40M power fail(%d)\n", __func__, str, ret);
	}

	return ret;
}


/*
	rate_txpower value = 10*dB
	power index offset:
	[4,5]:dsss
	[6,14]:gn
	[15,24]:VHT MCS0-MCS9
	[25,36]:HE-SU MCS0-MCS11
	[50,58]:gn 40M
	[59,68]:VHT 40M MCS0-MCS9
	[69,80]:HE-SU 40M MCS0-MCS11
*/

int atbm_rate_power_cfg_set_power(struct atbm_common *hw_priv)
{
	int rate_txpower[RATE_CFG_TXPOWER_ARRY_MAX] = {0};//validfalg,data
	int rate_txpower_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};//validfalg,data
	u8 u8_rate_txpower[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	u8 u8_rate_txpower_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	int i = 0;
	char *file = NULL;
	char *file_5g = NULL;
	int item_max = 0;
	bool valid_2g_file = true;

#ifdef SPECIFY_CONFIG_FILE_PATH
	file = atbm_get_rate_power_cfg_pathfile(hw_priv, true);
	if(IS_SUPPORT_5G(hw_priv->chip_id))
		file_5g = atbm_get_rate_power_cfg_pathfile(hw_priv, false);
#else

#ifdef CONFIG_RATE_TXPOWER
	file = CONFIG_RATE_TXPOWER;
	file_5g = CONFIG_RATE_TXPOWER_5G;
#else
	file = atbm_get_rate_power_cfg_pathfile(hw_priv, true);
	file_5g = atbm_get_rate_power_cfg_pathfile(hw_priv, false);
#endif

#endif

	if (file && atbm_rate_power_cfg_validate(hw_priv->chip_id, file, true) != 0) {
		atbm_printk_always("==validate %s fail==\n", file);
		valid_2g_file = false;
	}

	if(IS_CRONUS_LITE((hw_priv->chip_id))||
		(IS_DEMETER(hw_priv->chip_id)))
	{
		if (!valid_2g_file)
			return -1;
#if SET_TXPOWER_SUPPORT_VHT_2G4
		//cronus lite support 11ac
		//20M:rate_txpower[1]~rate_txpower[33] 33=11b(2)+11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[34]~rate_txpower[64] 31=11gn(9)+11ac(10)+11ax(12)
		if((atbm_get_rate_delta_gain(file, &rate_txpower[0], RATE_CFG_FILE_ITEM_MAX) !=  0)){
			atbm_printk_always("==read %s fail==\n", file);
		}
		else
		{
			for(i=1;i<RATE_CFG_FILE_ITEM_MAX;i++)
				u8_rate_txpower[i] = (rate_txpower[i] * 4)/10;

			wsm_set_rate_power(hw_priv, u8_rate_txpower, 0);
			memcpy(rate_txpower_cfg, rate_txpower, sizeof(rate_txpower));
		}
#else
		//cronus lite not support 11ac
		//20M:rate_txpower[1]~rate_txpower[23] 23=11b(2)+11gn(9)+11ax(12)
		//40M:rate_txpower[24]~rate_txpower[44] 21=11gn(9)+11ax(12)
		if((atbm_cronus_get_rate_delta_gain(file, &rate_txpower[0]) !=  0)){
			atbm_printk_always("==read file fail==\n");
		}
		else
		{
			for(i=1;i<RATE_CFG_FILE_ITEM_MAX;i++)
				u8_rate_txpower[i] = (rate_txpower[i] * 4)/10;

			wsm_set_rate_power(hw_priv, u8_rate_txpower, 0);
			memcpy(rate_txpower_cfg, rate_txpower, sizeof(rate_txpower));
		}
#endif
	}
	else
	{


		if(IS_OCEANUS_LITE(hw_priv->chip_id))
			item_max = RATE_CFG_FILE_ITEM_MAX_NEW;//Oceanus lite
		else
			item_max = RATE_CFG_FILE_ITEM_MAX;//Oceanus

		memset(rate_txpower, 0, sizeof(rate_txpower));
		//---------------------------------------------------Oceanus/Oceanus lite 2.4G
		if (!valid_2g_file) {
			atbm_printk_always("==skip 2.4G rate power apply due to validate fail==\n");
		} else {
			if((atbm_get_rate_delta_gain(file, &rate_txpower[0], item_max ) !=  0)){
				atbm_printk_always("==read %s fail==\n", file);
			}
			else
			{
				for(i=1;i<item_max;i++)
					u8_rate_txpower[i] = (rate_txpower[i] * 4)/10;

				wsm_set_rate_power(hw_priv, u8_rate_txpower, 0);
				memcpy(rate_txpower_cfg, rate_txpower, sizeof(rate_txpower));
			}
		}

		memset(rate_txpower_5g, 0, sizeof(rate_txpower_5g));
		//---------------------------------------------------Oceanus/Oceanus lite 5G
		if (file_5g && atbm_rate_power_cfg_validate(hw_priv->chip_id, file_5g, false) != 0) {
			atbm_printk_always("==validate %s fail==\n", file_5g);
		} else if((atbm_get_rate_delta_gain(file_5g, &rate_txpower_5g[0], item_max) !=  0)){
			atbm_printk_always("==read %s fail==\n", file_5g);
		}
		else
		{
			for(i=1;i<item_max;i++)
				u8_rate_txpower_5g[i] = (rate_txpower_5g[i] * 4)/10;

			wsm_set_rate_power(hw_priv, u8_rate_txpower_5g, 1);
			memcpy(rate_txpower_cfg_5g, rate_txpower_5g, sizeof(rate_txpower_5g));
		}
	}

	return 0;
}

extern void atbm_get_40M_power_mcs_lut(struct atbm_common *hw_priv, s8 *pMcsLut);
#if ATBM_COUNTRY_POWER_LIMIT_EN
int atbm_apply_country_power_limit(struct atbm_common *hw_priv, const char *country_code)
{
	const struct atbm_country_power_limit *limit = NULL;
	u8 rate_power_2g4[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	u8 rate_power_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	u8 max_2g4_qdbm = 0;
	u8 max_5g_qdbm = 0;
	int i = 0;
	int ret = 0;
	s8 mcs_lut_40m_real[OFDM_40M_INDEX_MAX] = {0};

	if (!hw_priv || !country_code)
		return -EINVAL;

	limit = atbm_get_country_power_limit(country_code);
	if (!limit)
		return 0;

	max_2g4_qdbm = (u8)((limit->max_2g4_01dbm * 4) / 10);
	max_5g_qdbm = (u8)((limit->max_5g_01dbm * 4) / 10);

	if ((IS_CRONUS_LITE(hw_priv->chip_id)) ||
	    (IS_DEMETER(hw_priv->chip_id))) {
		memset(rate_txpower_cfg_5g, 0, sizeof(rate_txpower_cfg_5g));
		atbm_get_40M_power_mcs_lut(hw_priv, mcs_lut_40m_real);
#if SET_TXPOWER_SUPPORT_VHT_2G4
		memcpy(&rate_power_2g4[1], &MCS_LUT_20M[0], POW_20M_MAX);
		memcpy(&rate_power_2g4[POW_20M_MAX + 1], &mcs_lut_40m_real[0], POW_40M_MAX);
		atbm_cap_rate_power_array(rate_power_2g4, 1, POW_20M_MAX + POW_40M_MAX, max_2g4_qdbm);
		ret = wsm_set_rate_power(hw_priv, rate_power_2g4, 0);
		if (ret)
			return ret;

		rate_txpower_cfg[0] = 1;
		for (i = 1; i <= (POW_20M_MAX + POW_40M_MAX); i++)
			rate_txpower_cfg[i] = (rate_power_2g4[i] * 10) / 4;
#else
		memcpy(&rate_power_2g4[1], &MCS_LUT_20M[0], 11);
		memcpy(&rate_power_2g4[12], &MCS_LUT_20M[21], 12);
		memcpy(&rate_power_2g4[POW_20M_MAX_NO_AC + 1], &mcs_lut_40m_real[0], 9);
		memcpy(&rate_power_2g4[POW_20M_MAX_NO_AC + 1 + 11], &mcs_lut_40m_real[19], 12);
		atbm_cap_rate_power_array(rate_power_2g4, 1, POW_20M_MAX_NO_AC + POW_40M_MAX_NO_AC, max_2g4_qdbm);
		ret = wsm_set_rate_power(hw_priv, rate_power_2g4, 0);
		if (ret)
			return ret;

		rate_txpower_cfg[0] = 1;
		for (i = 1; i <= (POW_20M_MAX_NO_AC + POW_40M_MAX_NO_AC); i++)
			rate_txpower_cfg[i] = (rate_power_2g4[i] * 10) / 4;
#endif
	} else if (IS_OCEANUS(hw_priv->chip_id)) {
		memcpy(&rate_power_2g4[1], &MCS_LUT_20M[0], POW_20M_MAX);
		memcpy(&rate_power_2g4[POW_20M_MAX + 1], &MCS_LUT_40M[0], POW_40M_MAX);
		atbm_cap_rate_power_array(rate_power_2g4, 1, POW_20M_MAX + POW_40M_MAX, max_2g4_qdbm);

		memcpy(&rate_power_5g[1], &MCS_LUT_20UL_OFDM_5G[2], POW_20M_5G_MAX);
		memcpy(&rate_power_5g[POW_20M_5G_MAX + 1], &MCS_LUT_40M_OFDM_5G[0], POW_40M_5G_MAX);
		atbm_cap_rate_power_array(rate_power_5g, 1, POW_20M_5G_MAX + POW_40M_5G_MAX, max_5g_qdbm);

		ret = wsm_set_rate_power(hw_priv, rate_power_2g4, 0);
		if (ret)
			return ret;

		ret = wsm_set_rate_power(hw_priv, rate_power_5g, 1);
		if (ret)
			return ret;

		rate_txpower_cfg[0] = 1;
		rate_txpower_cfg_5g[0] = 1;
		for (i = 1; i <= (POW_20M_MAX + POW_40M_MAX); i++)
			rate_txpower_cfg[i] = (rate_power_2g4[i] * 10) / 4;
		for (i = 1; i <= (POW_20M_5G_MAX + POW_40M_5G_MAX); i++)
			rate_txpower_cfg_5g[i] = (rate_power_5g[i] * 10) / 4;
	} else if (IS_OCEANUS_LITE(hw_priv->chip_id)) {
		memcpy(&rate_power_2g4[1], &MCS_LUT_20M_OFDM_NEW[0], POW_20M_MAX_NEW);
		memcpy(&rate_power_2g4[POW_20M_MAX_NEW + 1], &MCS_LUT_40M_OFDM_NEW[8], POW_40M_MAX_NEW);
		atbm_cap_rate_power_array(rate_power_2g4, 1, POW_20M_MAX_NEW + POW_40M_MAX_NEW, max_2g4_qdbm);

		memcpy(&rate_power_5g[1], &MCS_LUT_20UL_OFDM_5G_NEW[2], POW_20M_5G_MAX_NEW);
		memcpy(&rate_power_5g[POW_20M_5G_MAX_NEW + 1], &MCS_LUT_40M_OFDM_5G_NEW[8], POW_40M_5G_MAX_NEW);
		atbm_cap_rate_power_array(rate_power_5g, 1, POW_20M_5G_MAX_NEW + POW_40M_5G_MAX_NEW, max_5g_qdbm);

		ret = wsm_set_rate_power(hw_priv, rate_power_2g4, 0);
		if (ret)
			return ret;

		ret = wsm_set_rate_power(hw_priv, rate_power_5g, 1);
		if (ret)
			return ret;

		rate_txpower_cfg[0] = 1;
		rate_txpower_cfg_5g[0] = 1;
		for (i = 1; i <= (POW_20M_MAX_NEW + POW_40M_MAX_NEW); i++)
			rate_txpower_cfg[i] = (rate_power_2g4[i] * 10) / 4;
		for (i = 1; i <= (POW_20M_5G_MAX_NEW + POW_40M_5G_MAX_NEW); i++)
			rate_txpower_cfg_5g[i] = (rate_power_5g[i] * 10) / 4;
	} else {
		return 0;
	}

	atbm_printk_always("apply country power limit: chip=%d %c%c, 2.4G=%d.%ddBm, 5G=%d.%ddBm\n",
		hw_priv->chip_id,
		country_code[0], country_code[1],
		limit->max_2g4_01dbm / 10, limit->max_2g4_01dbm % 10,
		limit->max_5g_01dbm / 10, limit->max_5g_01dbm % 10);

	return 0;
}
#endif //#if ATBM_COUNTRY_POWER_LIMIT_EN

int atbm_cronus_wsm_set_rate_power(struct atbm_common *hw_priv)
{
	int rate_txpower[RATE_CFG_TXPOWER_ARRY_MAX] = {0};//validfalg,data
	int i;
	int power = 0;
	int powerTarFlag = 0;
	char *file = NULL;
#ifdef SPECIFY_CONFIG_FILE_PATH
	file = atbm_get_rate_power_cfg_pathfile(hw_priv, true);
#else

#ifdef CONFIG_RATE_TXPOWER
	file = CONFIG_RATE_TXPOWER;
#else
	file = "/tmp/set_rate_power.txt";
#endif

#endif

	if (file && atbm_rate_power_cfg_validate(hw_priv->chip_id, file, true) != 0) {
		atbm_printk_always("==validate %s fail==\n", file);
		return -1;
	}

 	if((atbm_cronus_get_rate_delta_gain(file, &rate_txpower[0]) !=  0)){
			atbm_printk_always("==read file fail==\n");
			return -1;
	}


	memcpy(rate_txpower_cfg, rate_txpower, sizeof(rate_txpower));

	atbm_printk_always("==read success==\n");
	powerTarFlag = rate_txpower[0];//1:absolute power;0:delta power;

	if(powerTarFlag)
		atbm_printk_always("set absolute power\n");
	else
		atbm_printk_always("set delta power\n");

	for(i=1;i<=44;i++)
	{

		power = (rate_txpower[i] * 4)/10;

		if(i<=2)
			atbm_cronus_set_power_by_mode(1, 0, 0, i, MCS_LUT_20M_Cronus[i-1], power, powerTarFlag);//rateIndex 0,1,2,3 --> 1:(0,1);2:(2,3)
		else if(i<=11)
		{
			if(i<=10)
				atbm_cronus_set_power_by_mode(0, 0, 0, (i-3), MCS_LUT_20M_Cronus[i-1], power, powerTarFlag);
			else
				atbm_cronus_set_power_by_mode(0, 1, 0, (i-4), MCS_LUT_20M_Cronus[i-1], power, powerTarFlag);
		}
		else if(i<=23)
			atbm_cronus_set_power_by_mode(0, 2, 0, (i-12), MCS_LUT_20M_Cronus[i-1], power, powerTarFlag);
		else if(i<=32)
		{
			if(i<=31)
				atbm_cronus_set_power_by_mode(0, 0, 1, (i-24), MCS_LUT_40M_Cronus[i-22], power, powerTarFlag);
			else
				atbm_cronus_set_power_by_mode(0, 1, 1, (i-25), MCS_LUT_40M_Cronus[i-22], power, powerTarFlag);
		}
		else
			atbm_cronus_set_power_by_mode(0, 2, 1, (i-33), MCS_LUT_40M_Cronus[i-22], power, powerTarFlag);
	}
	//atbm_printk_always("rate_txpower[%d]:%d\n",i, rate_txpower[i]);

	return 0;
}

static int wsm_join_confirm(struct atbm_common *hw_priv,
			    struct wsm_join *arg,
			    struct wsm_buf *buf)
{
	if (WSM_GET32(buf) != WSM_STATUS_SUCCESS){
		atbm_printk_err("<ATBM WIFI>: connect FAIL \n");
		return -EINVAL;
	}
	arg->minPowerLevel = WSM_GET32(buf);
	arg->maxPowerLevel = WSM_GET32(buf);

	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

#if ATBM_CHAN_POWER_BY_COUNTRY_ON_SWITCH_EN
static int atbm_set_chan_power_by_country_on_switch(struct atbm_common *hw_priv,
						     u8 band, u16 channel_number, int if_id);
#endif

/**
 * @brief 加入 BSS/IBSS
 *
 * @details 加入指定的 BSS（Infrastructure 模式）或 IBSS（Ad-hoc 模式）。此命令用于
 *          STA 模式连接到 AP，或创建 Ad-hoc 网络。
 *
 * **处理流程**:
 * 1. 锁定 WSM 操作锁和命令锁
 * 2. 构建 WSM 消息：写入连接参数（模式、频段、信道号、BSSID、ATIM 窗口、前导码类型、
 *    Probe Request 标志、DTIM 周期、标志、SSID、Beacon 间隔、基本速率集、信道类型、
 *    传输 BSSID、BSSID 索引等）
 * 3. 发送 WSM_JOIN_REQ_ID (0x000B) 命令
 * 4. 等待响应并处理（通过 wsm_join_confirm()）
 * 5. 从响应中提取最小/最大功率级别
 * 6. 解锁 WSM 命令锁和操作锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层连接流程（mac80211 连接请求）
 * - 可能阻塞: 是（等待命令响应，超时 18 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_join 结构体的指针，包含连接参数
 *            - [in]: mode, band, channelNumber, bssid, ssid, beaconInterval,
 *                    basicRateSet, channel_type 等
 *            - [out]: minPowerLevel, maxPowerLevel
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x000B，响应 ID: 0x040B (WSM_JOIN_RESP_ID)
 * @note 命令超时时间：18 秒 (WSM_CMD_JOIN_TIMEOUT)
 * @note 连接成功后需要调用 wsm_set_bss_params() 设置 BSS 参数
 * @note 支持多 BSSID 场景（transbssid, bssid_index, max_bssid_index）
 *
 * @see wsm_set_bss_params() - 设置 BSS 参数函数
 * @see wsm_join_confirm() - Join 命令确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_join(struct atbm_common *hw_priv, struct wsm_join *arg,
	     int if_id)
/*TODO: combo: make it work per vif.*/
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_oper_lock(hw_priv);
	wsm_cmd_lock(hw_priv);

#ifdef ATBM_USE_FASTLINK
		arg->flags |=  WSM_JOIN_FLAGS_FORCE;
		arg->probeForJoin = 0;
#endif

	WSM_PUT8(buf, arg->mode);
	WSM_PUT8(buf, arg->band);
	WSM_PUT16(buf, arg->channelNumber);
	WSM_PUT(buf, &arg->bssid[0], sizeof(arg->bssid));
	WSM_PUT16(buf, arg->atimWindow);
	WSM_PUT8(buf, arg->preambleType);
	WSM_PUT8(buf, arg->probeForJoin);
	WSM_PUT8(buf, arg->dtimPeriod);
	WSM_PUT8(buf, arg->flags);
	WSM_PUT32(buf, arg->ssidLength);
	WSM_PUT(buf, &arg->ssid[0], sizeof(arg->ssid));
	WSM_PUT32(buf, arg->beaconInterval);
	WSM_PUT32(buf, arg->basicRateSet);
	WSM_PUT32(buf, arg->channel_type);
	WSM_PUT(buf,arg->transbssid,sizeof(arg->transbssid));
	WSM_PUT16(buf,arg->bssid_index);
	WSM_PUT8(buf,arg->max_bssid_index);
	WSM_PUT8(buf,arg->wifi4_option);
	WSM_PUT8(buf,arg->not_support_multi_bssid);
	WSM_PUT8(buf,arg->is_trans_bssid);

	hw_priv->tx_burst_idx = -1;
	ret = wsm_cmd_send(hw_priv, buf, arg, WSM_JOIN_REQ_ID, WSM_CMD_JOIN_TIMEOUT,
			   if_id);
	wsm_cmd_unlock(hw_priv);

	/* MIB 在 wsm_write_mib 内会再拿 wsm_cmd_mux，须先释 cmd 锁；在 oper 释放前写功率 */
#if ATBM_CHAN_POWER_BY_COUNTRY_ON_SWITCH_EN
	if (!ret)
		ret = atbm_set_chan_power_by_country_on_switch(hw_priv, arg->band,
							 arg->channelNumber, if_id);
#endif

	wsm_oper_unlock(hw_priv);

	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

/**
 * @brief 设置 BSS 参数
 *
 * @details 设置 BSS 的运行参数，包括 Beacon 丢失计数阈值、关联 ID（AID）、操作速率集、
 *          HE 支持标志、HTC 标志、BSS 颜色、UORA OCW 范围、多 BSSID 参数、HE 包扩展参数等。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入 BSS 参数结构体（完整结构体）
 * 3. 发送 WSM_SET_BSS_PARAMS_REQ_ID (0x0011) 命令
 * 4. 等待响应并处理（通过 wsm_set_bss_params_confirm()）
 * 5. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层连接流程（在 wsm_join() 成功后调用）
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_set_bss_params 结构体的指针，包含 BSS 参数
 *            - beaconLostCount: Beacon 丢失计数阈值（触发 BSS Lost 事件）
 *            - aid: 关联 ID（从 Association Response 获取）
 *            - operationalRateSet: 操作速率集（位掩码）
 *            - he_support_flag: HE 支持标志（F_HE_SUPPORT_*）
 *            - htc_flags: HTC 标志（F_HTC_SUPPORT_*）
 *            - color: BSS 颜色（HE 特性，0-63）
 *            - uora_ocw_range: UORA OCW 范围
 *            - transmitter_bssid: 传输 BSSID（多 BSSID）
 *            - pkt_ext: HE 包扩展参数
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x0011，响应 ID: 0x0411 (WSM_SET_BSS_PARAMS_RESP_ID)
 * @note 此命令通常在 wsm_join() 成功后调用
 * @note beaconLostCount 用于触发 WSM_EVENT_BSS_LOST 事件
 *
 * @see wsm_join() - Join BSS 函数
 * @see wsm_set_bss_params_confirm() - 设置 BSS 参数命令确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_set_bss_params(struct atbm_common *hw_priv,
			const struct wsm_set_bss_params *arg,
			int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	//WSM_PUT8(buf, 0);
	WSM_PUT(buf, arg, sizeof(struct wsm_set_bss_params));
	//WSM_PUT8(buf, arg->beaconLostCount);
	//WSM_PUT16(buf, arg->aid);
	//WSM_PUT32(buf, arg->operationalRateSet);
	/*
	*he
	*/
/*	WSM_PUT32(buf,arg->he_support_flag);
	WSM_PUT32(buf,arg->htc_flags);
	WSM_PUT16(buf,arg->frame_time_rts_th);
	WSM_PUT8(buf,arg->color);
	WSM_PUT8(buf,arg->uora_ocw_range);
	WSM_PUT(buf,arg->transmitter_bssid,6);
	WSM_PUT8(buf,arg->max_bssid_indicator);
	WSM_PUT8(buf,arg->bssid_index);
	WSM_PUT8(buf,arg->ema_ap);
	WSM_PUT8(buf,arg->profile_periodicity);
	WSM_PUT(buf,&arg->pkt_ext,1*4*2);*/

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_SET_BSS_PARAMS_REQ_ID, WSM_CMD_TIMEOUT,
			if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

/**
 * @brief 添加密钥
 *
 * @details 向固件添加加密密钥，支持 WEP、TKIP、AES（CCMP）、IGTK（802.11w）、WAPI 等
 *          多种加密类型。密钥可以是成对密钥（Pairwise）或组密钥（Group）。
 *
 * **处理流程**:
 * 1. 锁定 WSM 命令互斥锁
 * 2. 构建 WSM 消息：写入密钥结构体（根据密钥类型选择不同的联合体成员）
 * 3. 发送 WSM_ADD_KEY_REQ_ID (0x000C) 命令
 * 4. 等待响应并处理（通过 wsm_add_key_confirm()）
 * 5. 解锁 WSM 命令互斥锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层密钥管理流程（mac80211 密钥设置）
 * - 可能阻塞: 是（等待命令响应，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_add_key 结构体的指针，包含密钥信息
 *            - type: 密钥类型（WSM_KEY_TYPE_*）
 *            - entryIndex: 密钥条目索引（0-20）
 *            - union: 根据 type 选择不同的密钥结构（wep/tkip/aes/igtk/wapi）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x000C，响应 ID: 0x040C (WSM_ADD_KEY_RESP_ID)
 * @note 支持的密钥类型：WEP、TKIP、AES（CCMP）、IGTK（802.11w）、WAPI
 * @note 成对密钥需要对等站地址，组密钥需要密钥 ID
 * @note TKIP 密钥需要额外的 MIC 密钥（RX/TX）
 *
 * @see wsm_remove_key() - 删除密钥函数
 * @see wsm_add_key_confirm() - 添加密钥命令确认处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_add_key(struct atbm_common *hw_priv, const struct wsm_add_key *arg,
			int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	WSM_PUT(buf, arg, sizeof(*arg));

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_ADD_KEY_REQ_ID, WSM_CMD_TIMEOUT,
				if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */
#if 0
int wsm_remove_key(struct atbm_common *hw_priv,
		   const struct wsm_remove_key *arg, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf, arg->entryIndex);
	WSM_PUT8(buf, 0);
	WSM_PUT16(buf, 0);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_REMOVE_KEY_REQ_ID, WSM_CMD_TIMEOUT,
			   if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#else
int wsm_remove_key(struct atbm_common *hw_priv, const struct wsm_add_key *arg,
			int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	WSM_PUT(buf, arg, sizeof(*arg));

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_REMOVE_KEY_REQ_ID, WSM_CMD_TIMEOUT,
				if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#endif
/* ******************************************************************** */

int wsm_set_tx_queue_params(struct atbm_common *hw_priv,
				const struct wsm_set_tx_queue_params *arg,
				u8 id, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u8 queue_id_to_wmm_aci[] = {3, 2, 0, 1};

	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf, queue_id_to_wmm_aci[id]);
	WSM_PUT8(buf, 0);
	WSM_PUT8(buf, arg->ackPolicy);
	WSM_PUT8(buf, 0);
	WSM_PUT32(buf, arg->maxTransmitLifetime);
	WSM_PUT16(buf, arg->allowedMediumTime);
	WSM_PUT16(buf, 0);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_QUEUE_PARAMS_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

int wsm_set_edca_params(struct atbm_common *hw_priv,
				const struct wsm_edca_params *arg,
				int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	/* Implemented according to specification. */

	WSM_PUT16(buf, arg->params[3].cwMin);
	WSM_PUT16(buf, arg->params[2].cwMin);
	WSM_PUT16(buf, arg->params[1].cwMin);
	WSM_PUT16(buf, arg->params[0].cwMin);

	WSM_PUT16(buf, arg->params[3].cwMax);
	WSM_PUT16(buf, arg->params[2].cwMax);
	WSM_PUT16(buf, arg->params[1].cwMax);
	WSM_PUT16(buf, arg->params[0].cwMax);

	WSM_PUT8(buf, arg->params[3].aifns);
	WSM_PUT8(buf, arg->params[2].aifns);
	WSM_PUT8(buf, arg->params[1].aifns);
	WSM_PUT8(buf, arg->params[0].aifns);

	WSM_PUT16(buf, arg->params[3].txOpLimit);
	WSM_PUT16(buf, arg->params[2].txOpLimit);
	WSM_PUT16(buf, arg->params[1].txOpLimit);
	WSM_PUT16(buf, arg->params[0].txOpLimit);

	WSM_PUT32(buf, arg->params[3].maxReceiveLifetime);
	WSM_PUT32(buf, arg->params[2].maxReceiveLifetime);
	WSM_PUT32(buf, arg->params[1].maxReceiveLifetime);
	WSM_PUT32(buf, arg->params[0].maxReceiveLifetime);



	/*add MU edca*/
	WSM_PUT32(buf, arg->mu_edca);
    	if(arg->mu_edca){
        	WSM_PUT8(buf, arg->mu_params[3].ecw_min_max);
        	WSM_PUT8(buf, arg->mu_params[2].ecw_min_max);
        	WSM_PUT8(buf, arg->mu_params[1].ecw_min_max);
        	WSM_PUT8(buf, arg->mu_params[0].ecw_min_max);

        	WSM_PUT8(buf, arg->mu_params[3].aifns);
        	WSM_PUT8(buf, arg->mu_params[2].aifns);
        	WSM_PUT8(buf, arg->mu_params[1].aifns);
        	WSM_PUT8(buf, arg->mu_params[0].aifns);

        	WSM_PUT8(buf, arg->mu_params[3].mu_edca_timer);
        	WSM_PUT8(buf, arg->mu_params[2].mu_edca_timer);
        	WSM_PUT8(buf, arg->mu_params[1].mu_edca_timer);
        	WSM_PUT8(buf, arg->mu_params[0].mu_edca_timer);
    	}
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_EDCA_PARAMS_REQ_ID, WSM_CMD_TIMEOUT, if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */
void atbm_pm_timer(unsigned long arg)
{
	struct atbm_common *hw_priv = (struct atbm_common *)arg;
	atbm_printk_err( "%s\n",__func__);
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
	if(atomic_read(&hw_priv->wsm_pm_running) == 1){
		atomic_set(&hw_priv->wsm_pm_running, 0);
		wsm_oper_unlock(hw_priv);
		atbm_release_suspend(hw_priv);
		atbm_printk_err("%s:pm timeout\n",__func__);
	}
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
}
static void atbm_pm_timer_setup(struct atbm_common *hw_priv)
{
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
	atomic_set(&hw_priv->wsm_pm_running, 1);
	atbm_mod_timer(&hw_priv->wsm_pm_timer,
		jiffies + 2*HZ);
	atbm_hold_suspend(hw_priv);
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
}

static void atbm_pm_timer_cancle(struct atbm_common *hw_priv)
{
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
    if(atomic_read(&hw_priv->wsm_pm_running) == 1){
        atomic_set(&hw_priv->wsm_pm_running, 0);
        atbm_del_timer(&hw_priv->wsm_pm_timer);
        atbm_release_suspend(hw_priv);
    }
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
}
/* ******************************************************************** */
void wsm_wait_pm_sync(struct atbm_common *hw_priv)
{
	wsm_oper_lock(hw_priv);
	/*
	*wait pm indication
	*/
	wsm_oper_unlock(hw_priv);
	atbm_printk_err("%s:complete\n",__func__);
}
/**
 * @brief 设置功率管理模式
 *
 * @details 设置接口的功率管理模式，包括活动模式、省电模式、快速省电模式等。
 *          此命令会触发功率模式设置完成指示（WSM_SET_PM_MODE_CMPL_IND_ID）。
 *
 * **处理流程**:
 * 1. 锁定 WSM 操作锁和命令锁
 * 2. 构建 WSM 消息：写入功率管理参数（功率模式、快速 PS 空闲周期、
 *    AP PS 变化周期、最小自动 PS-Poll 周期）
 * 3. 设置 PM 定时器（超时 2 秒）
 * 4. 发送 WSM_SET_PM_REQ_ID (0x0010) 命令
 * 5. 等待响应和功率模式设置完成指示
 * 6. 解锁 WSM 命令锁和操作锁
 *
 * **线程上下文**:
 * - 调用上下文: 驱动层电源管理流程（mac80211 电源管理设置）
 * - 可能阻塞: 是（等待命令响应和功率模式设置完成，默认超时 60 秒）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param arg 指向 wsm_set_pm 结构体的指针，包含功率管理参数
 *            - pmMode: 功率模式（WSM_PSM_ACTIVE/PS/FAST_PS 等）
 *            - fastPsmIdlePeriod: 快速 PS 空闲周期（单位：500us，0 使用默认值）
 *            - apPsmChangePeriod: AP PS 变化周期（单位：500us，0 使用默认值）
 *            - minAutoPsPollPeriod: 最小自动 PS-Poll 周期（单位：500us，0 禁用）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 请求 ID: 0x0010，响应 ID: 0x0410 (WSM_SET_PM_RESP_ID)
 * @note 功率模式设置完成后会收到 WSM_SET_PM_MODE_CMPL_IND_ID (0x0809) 事件
 * @note 如果命令超时，会取消 PM 定时器并解锁操作锁
 *
 * @see wsm_set_pm_indication() - 功率模式设置完成事件处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_set_pm(struct atbm_common *hw_priv, const struct wsm_set_pm *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_oper_lock(hw_priv);

	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf, arg->pmMode);
	WSM_PUT8(buf, arg->fastPsmIdlePeriod);
	WSM_PUT8(buf, arg->apPsmChangePeriod);
	WSM_PUT8(buf, arg->minAutoPsPollPeriod);
	atbm_printk_err("%s:pmMode:%d,fastPsmIdlePeriod:%d,apPsmChangePeriod:%d,minAutoPsPollPeriod:%d\n",
				__func__,arg->pmMode,arg->fastPsmIdlePeriod,arg->apPsmChangePeriod,arg->minAutoPsPollPeriod);

	atbm_pm_timer_setup(hw_priv);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_SET_PM_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	if (ret){
		atbm_pm_timer_cancle(hw_priv);
        wsm_oper_unlock(hw_priv);
	}
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

int wsm_start(struct atbm_common *hw_priv, const struct wsm_start *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_oper_lock(hw_priv);
	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf, arg->mode);
	WSM_PUT8(buf, arg->band);
	WSM_PUT16(buf, arg->channelNumber);
	WSM_PUT32(buf, arg->CTWindow);
	WSM_PUT32(buf, arg->beaconInterval);
	WSM_PUT8(buf, arg->DTIMPeriod);
	WSM_PUT8(buf, arg->preambleType);
	WSM_PUT8(buf, arg->probeDelay);
	WSM_PUT8(buf, arg->ssidLength);
	WSM_PUT(buf, arg->ssid, sizeof(arg->ssid));
	WSM_PUT32(buf, arg->basicRateSet);
	WSM_PUT32(buf, arg->channel_type);
	hw_priv->tx_burst_idx = -1;
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_START_REQ_ID, WSM_CMD_START_TIMEOUT,
			if_id);

	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return -ENOMEM;
}


/* ******************************************************************** */
/* [ Notice ] this msgid used by efuse change data
*
int wsm_start_find(struct atbm_common *hw_priv, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_START_FIND_ID, WSM_CMD_TIMEOUT, if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;
}
*/
/* ******************************************************************** */

int wsm_stop_find(struct atbm_common *hw_priv, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_STOP_FIND_ID, WSM_CMD_TIMEOUT, if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;
}

/* ******************************************************************** */

int wsm_map_link(struct atbm_common *hw_priv, const struct wsm_map_link *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 cmd = WSM_MAP_LINK_REQ_ID;

	wsm_cmd_lock(hw_priv);

	WSM_PUT(buf, &arg->mac_addr[0], sizeof(arg->mac_addr));

	WSM_PUT8(buf, arg->unmap);
	WSM_PUT8(buf, arg->link_id);
	WSM_PUT8(buf, arg->mfp);
    WSM_PUT(buf, arg->rev,3);
    WSM_PUT(buf,&arg->supp_rate,sizeof(struct wsm_supp_rate));

	ret = wsm_cmd_send(hw_priv, buf, NULL, cmd, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

/* ******************************************************************** */

int wsm_update_ie(struct atbm_common *hw_priv,
		  const struct wsm_update_ie *arg, int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	WSM_PUT16(buf, arg->what);
	WSM_PUT16(buf, arg->count);
	WSM_PUT(buf, arg->ies, arg->length);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_UPDATE_IE_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;

}
/* ******************************************************************** */
#ifdef MCAST_FWDING
/* 3.66 */
static int wsm_give_buffer_confirm(struct atbm_common *hw_priv,
                            struct wsm_buf *buf)
{
	wsm_printk( "[WSM] HW Buf count %d\n", hw_priv->hw_bufs_used);
	wsm_printk( "[WSM] HW Buf short count %d\n", hw_priv->hw_bufs_used_short);
	if (!(hw_priv->hw_bufs_used))
		wake_up(&hw_priv->bh_evt_wq);
	return 0;
}

/* 3.65 */
int wsm_init_release_buffer_request(struct atbm_common *hw_priv, u8 index)
{
	struct wsm_buf *buf = &hw_priv->wsm_release_buf[index];
	u16 cmd = 0x0022; /* Buffer Request */
	u8 flags;
	size_t buf_len;

	wsm_buf_init(buf);

	flags = index ? 0: 0x1;

	WSM_PUT8(buf, flags);
	WSM_PUT8(buf, 0);
	WSM_PUT16(buf, 0);

	buf_len = buf->data - buf->begin;

	/* Fill HI message header */
	((__le16 *)buf->begin)[0] = __cpu_to_le16(buf_len);
	((__le16 *)buf->begin)[1] = __cpu_to_le16(cmd);

	return 0;
nomem:
	return -ENOMEM;
}

/* 3.68 */
static int wsm_request_buffer_confirm(struct atbm_vif *priv,
                            u8 *arg,
                            struct wsm_buf *buf)
{
	u8 count;
	u32 sta_asleep_mask = 0;
	int i;
	u32 mask = 0;
	u32 change_mask = 0;
	struct atbm_common *hw_priv = priv->hw_priv;

	/* There is no status field in this message */
	sta_asleep_mask = WSM_GET32(buf);
	count = WSM_GET8(buf);
	count -= 1; /* Current workaround for FW issue */

	spin_lock_bh(&priv->ps_state_lock);
	change_mask = (priv->sta_asleep_mask ^ sta_asleep_mask);
	wsm_printk( "CM %x, HM %x, FWM %x\n", change_mask,priv->sta_asleep_mask, sta_asleep_mask);
	spin_unlock_bh(&priv->ps_state_lock);

	if (change_mask) {
		struct ieee80211_sta *sta;
		int ret = 0;


		for (i = 0; i < ATBMWIFI_MAX_STA_IN_AP_MODE ; ++i) {

			if(ATBM_APOLLO_LINK_HARD != priv->link_id_db[i].status)
				continue;

			mask = BIT(i + 1);

			/* If FW state and host state for this link are different then notify OMAC */
			if(change_mask & mask) {

				wsm_printk( "PS State Changed %d for sta %pM\n", (sta_asleep_mask & mask) ? 1:0, priv->link_id_db[i].mac);


				rcu_read_lock();
				sta = ieee80211_find_sta(priv->vif, priv->link_id_db[i].mac);
				if (!sta) {
					wsm_printk( "[WSM] WRBC - could not find sta %pM\n",
							priv->link_id_db[i].mac);
				} else {
					ret = ieee80211_sta_ps_transition_ni(sta, (sta_asleep_mask & mask) ? true: false);
					wsm_printk( "PS State NOTIFIED %d\n", ret);
					WARN_ON(ret);
				}
				rcu_read_unlock();
			}
		}
		/* Replace STA mask with one reported by FW */
		spin_lock_bh(&priv->ps_state_lock);
		priv->sta_asleep_mask = sta_asleep_mask;
		spin_unlock_bh(&priv->ps_state_lock);
	}

	wsm_printk( "[WSM] WRBC - HW Buf count %d SleepMask %d\n",
					hw_priv->hw_bufs_used, sta_asleep_mask);
	hw_priv->buf_released = 0;
	WARN_ON(count != (hw_priv->wsm_caps.numInpChBufs - 1));

    return 0;

underflow:
    WARN_ON(1);
    return -EINVAL;
}

/* 3.67 */
int wsm_request_buffer_request(struct atbm_vif *priv,
				u8 *arg)
{
	int ret;
	struct wsm_buf *buf = &priv->hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(priv->hw_priv);

	WSM_PUT8(buf, (*arg));
	WSM_PUT8(buf, 0);
	WSM_PUT16(buf, 0);

	ret = wsm_cmd_send(priv->hw_priv, buf, arg, WSM_REQUEST_BUFFER_REQ_ID, WSM_CMD_JOIN_TIMEOUT,priv->if_id);

	wsm_cmd_unlock(priv->hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(priv->hw_priv);
	return -ENOMEM;
}

#endif
#ifdef ATBM_SUPPORT_WOW
int wsm_set_keepalive_filter(struct atbm_vif *priv, bool enable)
{
        struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);

        priv->rx_filter.keepalive = enable;
        return wsm_set_rx_filter(hw_priv, &priv->rx_filter, priv->if_id);
}
#endif
int wsm_set_probe_responder(struct atbm_vif *priv, bool enable)
{
        struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);

        priv->rx_filter.probeResponder = enable;
        return wsm_set_rx_filter(hw_priv, &priv->rx_filter, priv->if_id);
}
/* ******************************************************************** */
/* WSM indication events implementation					*/
atbm_caps_display caps_display[]={
	{"CAPABILITIES_ATBM_PRIVATE_IE",CAPABILITIES_ATBM_PRIVATE_IE},
	{"CAPABILITIES_NVR_IPC",CAPABILITIES_NVR_IPC},
	{"CAPABILITIES_NO_CONFIRM",CAPABILITIES_NO_CONFIRM},
	{"CAPABILITIES_WOW",CAPABILITIES_WOW},
	{"CAPABILITIES_NO_BACKOFF",CAPABILITIES_NO_BACKOFF},
	{"CAPABILITIES_CFO",CAPABILITIES_CFO},
	{"CAPABILITIES_CHIP_FLAG",CAPABILITIES_CHIP_FLAG},
	{"CAPABILITIES_TXCAL",CAPABILITIES_TXCAL},
	{"CAPABILITIES_HIF_TRACE",CAPABILITIES_HIF_TRACE},
	{"CAPABILITIES_SMARTCONFIG",CAPABILITIES_SMARTCONFIG},
	{"CAPABILITIES_ETF",CAPABILITIES_ETF},
	{"CAPABILITIES_BLE",CAPABILITIES_BLE},
	{"CAPABILITIES_40M",CAPABILITIES_40M},
	{"CAPABILITIES_LDPC",CAPABILITIES_LDPC},
	{"CAPABILITIES_NAV_ENABLE",CAPABILITIES_NAV_ENABLE},
	{"CAPABILITIES_USE_IPC",CAPABILITIES_USE_IPC},
	{"CAPABILITIES_OUTER_PA",CAPABILITIES_OUTER_PA},
	{"CAPABILITIES_WFA",CAPABILITIES_WFA},
	{"CAPABILITIES_EAP_GROUP_REKEY",CAPABILITIES_EAP_GROUP_REKEY},
	{"CAPABILITIES_RTS_LONG_DURATION",CAPABILITIES_RTS_LONG_DURATION},
	{"CAPABILITIES_TX_CFO_PPM_CORRECTION",CAPABILITIES_TX_CFO_PPM_CORRECTION},
	{"CAPABILITIES_RXCAL",CAPABILITIES_RXCAL},
	{"CAPABILITIES_HW_CHECKSUM",CAPABILITIES_HW_CHECKSUM},
	{"CAPABILITIES_80211_TO_8023",CAPABILITIES_80211_TO_8023},
	{"CAPABILITIES_NEW_CHIPER",CAPABILITIES_NEW_CHIPER},
	{NULL,0},
};

/**
 * @brief 固件启动完成指示处理函数
 *
 * @details 处理固件启动完成指示事件。固件启动完成后发送此事件，通知驱动固件已准备好。
 *          此事件包含固件版本、能力信息等。
 *
 * **处理流程**:
 * 1. 从 WSM 缓冲区提取启动信息（状态、固件类型、固件标签、能力标志等）
 * 2. 解析固件能力标志（CAPABILITIES_*）
 * 3. 调用回调函数 `hw_priv->wsm_cbc.startup()` 通知上层
 * 4. 设置固件就绪标志
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param buf 指向 wsm_buf 结构体的指针，包含启动指示数据
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示缓冲区下溢）
 *
 * @note 事件 ID: 0x0801 (WSM_STARTUP_IND_ID)
 * @note 此事件在固件初始化完成后自动发送
 * @note 包含固件版本、能力标志等重要信息
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
static int wsm_startup_indication(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	u16 status;
	u16 Resv;
	char fw_label[129];
	static const char * const fw_types[] = {
		"ETF",
		"WFM",
		"WSM",
		"HI test",
		"Platform test"
	};
	u32 Config[4];
	u16 firmwareCap2;
	atbm_caps_display* caps_ptr = caps_display;

	hw_priv->wsm_caps.NumOfHwAggrSupports = 16;
	hw_priv->hw->max_hw_support_rx_aggs = hw_priv->wsm_caps.NumOfHwAggrSupports;
	hw_priv->wsm_caps.numInpChBufs	= WSM_GET16(buf);
	hw_priv->wsm_caps.sizeInpChBuf	= WSM_GET16(buf);
	hw_priv->wsm_caps.hardwareId	= WSM_GET16(buf);
	hw_priv->wsm_caps.hardwareSubId	= WSM_GET16(buf);
	status				= WSM_GET16(buf);
	hw_priv->wsm_caps.firmwareCap	= WSM_GET16(buf);
	atbm_printk_init("firmwareCap %x\n",hw_priv->wsm_caps.firmwareCap);
	hw_priv->wsm_caps.firmwareType	= WSM_GET16(buf);
	hw_priv->wsm_caps.firmwareApiVer	= WSM_GET16(buf);
	hw_priv->wsm_caps.firmwareBuildNumber = WSM_GET16(buf);
	hw_priv->wsm_caps.firmwareVersion	= WSM_GET16(buf);
	WSM_GET(buf, &fw_label[0], sizeof(fw_label) - 1);
	fw_label[sizeof(fw_label) - 1] = 0; /* Do not trust FW too much. */
	memcpy(hw_priv->fw_lable,fw_label,sizeof(fw_label));
	Config[0]	= WSM_GET32(buf);
	Config[1]	= WSM_GET32(buf);
	Config[2]	= WSM_GET32(buf);
	Config[3]	= WSM_GET32(buf);
	firmwareCap2 =WSM_GET16(buf);
	hw_priv->wsm_caps.firmwareExCap = 0;
	if( buf->data + 2 <= buf->end ){
		Resv = WSM_GET16(buf);
		atbm_printk_debug("wsm_startup_indication : resv[%d] \n",Resv);
	}
	if( buf->data + 4<= buf->end )
		hw_priv->wsm_caps.firmwareExCap = WSM_GET32(buf);

	hw_priv->wsm_caps.NumOfStations = Config[0] & 0x000000FF;
	hw_priv->wsm_caps.NumOfInterfaces = (Config[0] & 0xFFFF0000) >> 16;
	hw_priv->hw->max_hw_support_rx_aggs = (Config[0] & 0x0000FF00) >> 8;
	hw_priv->wsm_caps.NumOfHwAggrSupports = (Config[0] & 0x0000FF00) >> 8;
	atbm_printk_init("firmwareCap2 %x\n",firmwareCap2);
	hw_priv->wsm_caps.firmwareCap	|= (firmwareCap2<<16);
	hw_priv->wsm_caps.NumOfHwXmitedAddr = Config[3];
	hw_priv->hw_bufs_free = hw_priv->wsm_caps.numInpChBufs;
	hw_priv->hw_bufs_free_init = hw_priv->hw_bufs_free;
	if(hw_priv->hw->max_hw_support_rx_aggs  ==0)
		hw_priv->hw->max_hw_support_rx_aggs  = 16;

//	printk("wsm_caps.firmwareCap %x firmware used %s-rate policy\n",hw_priv->wsm_caps.firmwareCap,hw_priv->wsm_caps.firmwareCap&CAPABILITIES_NEW_RATE_POLICY?"new":"old");
	atbm_printk_init("wsm_caps.firmwareCap %x %d",hw_priv->wsm_caps.firmwareCap,hw_priv->hw->max_hw_support_rx_aggs);


	if (WARN_ON(status))
		return -EINVAL;

	if (WARN_ON(hw_priv->wsm_caps.firmwareType > 4))
		return -EINVAL;

	atbm_printk_init("apollo wifi WSM init done.\n"
		"   Input buffers: %d x %d bytes\n"
		"   Hardware: %d.%d\n"
		"   %s firmware [%s], ver: %d, build: %d,"
		    " api: %d, cap: 0x%.4X Config[%x]  expection %x, ep0 cmd addr %x NumOfStations[0x%x] NumOfInterfaces[%x]\n",
		hw_priv->wsm_caps.numInpChBufs,
		hw_priv->wsm_caps.sizeInpChBuf,
		hw_priv->wsm_caps.hardwareId,
		hw_priv->wsm_caps.hardwareSubId,
		fw_types[hw_priv->wsm_caps.firmwareType],
		&fw_label[0],
		hw_priv->wsm_caps.firmwareVersion,
		hw_priv->wsm_caps.firmwareBuildNumber,
		hw_priv->wsm_caps.firmwareApiVer,
		hw_priv->wsm_caps.firmwareCap,Config[0],Config[1],Config[2],hw_priv->wsm_caps.NumOfStations,hw_priv->wsm_caps.NumOfInterfaces);
	BUG_ON(hw_priv->wsm_caps.NumOfStations == 0);
	BUG_ON(hw_priv->wsm_caps.NumOfStations > ATBMWIFI_MAX_STA_IN_AP_MODE);
	hw_priv->wsm_caps.firmwareReady = 1;
	hw_priv->wsm_caps.exceptionaddr =Config[1];
	hw_priv->wsm_caps.HiHwCnfBufaddr = Config[2];//ep0 addr
#if (PROJ_TYPE==ARES_B)
	atbm_printk_init("EFUSE(8)				[%d]\n",!!(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSE8));
	atbm_printk_init("EFUSE(I)					[%d]\n",!!(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSEI));
	atbm_printk_init("EFUSE(B)			[%d]\n",!!(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSEB));
#endif

	while(caps_ptr->name != NULL){
		atbm_printk_init("%s  [%d]\n" ,caps_ptr->name,!!(hw_priv->wsm_caps.firmwareCap & caps_ptr->wsm_cap_flag));
		caps_ptr++;
	}

	atbm_printk_init("EXCAPABILITIES_BLE_50		[%d]\n" ,!!(hw_priv->wsm_caps.firmwareExCap &EXCAPABILITIES_BLE_50));
	atbm_printk_init("EXCAPABILITIES_WIFI6	[%d]\n" ,!!(hw_priv->wsm_caps.firmwareExCap &EXCAPABILITIES_WIFI6));

	#ifdef CONFIG_SUPPORT_MIAP_BUG
	atbm_printk_init("EXCAPABILITIES_MIAP_BUG	[%d]\n" ,!!(hw_priv->wsm_caps.firmwareExCap &EXCAPABILITIES_MIAP_BUG));
	if(!(hw_priv->wsm_caps.firmwareExCap &EXCAPABILITIES_MIAP_BUG)){
		atbm_printk_init("*******************************ERROR!!!**********************************\n");
		atbm_printk_init("LMAC NOT EXCAPABILITIES_MIAP_BUG <ERROR>\n");
	}
	#endif

#ifdef ATBM_P2P_ADDR_USE_LOCAL_BIT
	if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_VIFADDR_LOCAL_BIT)==0){
		atbm_printk_init("LMAC NOT CAPABILITIES_VIFADDR_LOCAL_BIT <ERROR>\n");
//		BUG_ON(1);
	}
#else
	if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_VIFADDR_LOCAL_BIT)){
		atbm_printk_init("LMAC SET CAPABILITIES_VIFADDR_LOCAL_BIT <ERROR>\n");
//		BUG_ON(1);
	}
#endif

#ifdef ATBM_PRODUCT_TEST_USE_FEATURE_ID
	atbm_printk_init("CONFIG_PRODUCT_TEST_USE_FEATURE_ID [1]\n");
#else
	atbm_printk_init("CONFIG_PRODUCT_TEST_USE_FEATURE_ID [0]\n");
#endif
#ifdef CONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED
	atbm_printk_init("CONFIG_PRODUCT_TEST_USE_GOLDEN_LED [1]\n");
#else
	atbm_printk_init("CONFIG_PRODUCT_TEST_USE_GOLDEN_LED [0]\n");
#endif
#ifdef CONFIG_SDIO_SUPPORT_PS
	atbm_printk_init("CONFIG_SDIO_SUPPORT_PS\n");
#endif //CONFIG_SDIO_SUPPORT_PS

#ifdef CONFIG_ATBM_USB_AUTO_WAKEUP
	atbm_printk_init("CONFIG_ATBM_USB_AUTO_WAKEUP\n");
#endif //CONFIG_ATBM_USB_AUTO_WAKEUP

#ifdef ATBM_SUPPORT_WOW
	atbm_printk_init("ATBM_SUPPORT_WOW\n");
#endif //ATBM_SUPPORT_WOW


	BUG_ON(atbm_hif_trace_cap_valid(hw_priv));
	wake_up(&hw_priv->wsm_startup_done);
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

static int wsm_get_git_ver(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	hw_priv->wsm_caps.firmwareGitVersion	= WSM_GET32(buf);
	atbm_printk_init("firmware git version 0x%x\n",hw_priv->wsm_caps.firmwareGitVersion);
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

#define DBG_PRINT_BUF_SIZE_MAX 390
static int wsm_debug_print_indication(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	char fw_debug_print[DBG_PRINT_BUF_SIZE_MAX + 1];
	u16 length;

	length = WSM_GET16(buf);
	if (length > DBG_PRINT_BUF_SIZE_MAX)
		length = DBG_PRINT_BUF_SIZE_MAX;
	WSM_GET(buf, &fw_debug_print[0], length);
	fw_debug_print[length] = '\0';

	atbm_printk_lmac("[lmac]:%s", fw_debug_print);
	return 0;
underflow:
	atbm_printk_err("wsm_debug_print_indication:EINVAL\n");
	return -EINVAL;
}

int wsm_8023_format(struct wsm_hdr *wsm)
{
	struct wsm_buf wsmbuf;
	u32 flags;

	wsmbuf.begin = (u8 *)&wsm[0];
	wsmbuf.data = (u8 *)&wsm[1];
	wsmbuf.end = &wsmbuf.begin[__le32_to_cpu(wsm->len)];
	WSM_SKIP(&wsmbuf,8);
	flags = WSM_GET32(&wsmbuf);

	return  !!(WSM_RX_STATUS_8023_FRAME & flags);
underflow:
	return 0;
}
static int wsm_fill_wsm_rx_info(struct wsm_buf *wsmbuf,struct wsm_rx *rx)
{
	rx->status = WSM_GET32(wsmbuf);
	rx->channelNumber = WSM_GET16(wsmbuf);
	rx->rxedRate = WSM_GET8(wsmbuf);
	rx->rcpiRssi = WSM_GET8(wsmbuf);
	rx->flags = WSM_GET32(wsmbuf);
	rx->flags2 = WSM_GET32(wsmbuf);
	/*8023 Frame*/
	if(rx->flags & WSM_RX_STATUS_8023_FRAME){
		rx->frame_ctrl = WSM_GET16(wsmbuf);
		rx->seq_ctrl   = WSM_GET16(wsmbuf);
		rx->qos_ctrl   = WSM_GET16(wsmbuf);
		rx->resv0      = WSM_GET16(wsmbuf);
		rx->iv_len	   = WSM_GET8(wsmbuf);
		rx->icv_len    = WSM_GET8(wsmbuf);
		rx->resv1      = WSM_GET8(wsmbuf);
		rx->offset     = WSM_GET8(wsmbuf);
		BUG_ON(rx->offset == 0 ||rx->offset > (24 + 2 + 4 + 6)  || (rx->offset < 8));
		WSM_GET(wsmbuf,rx->iv,8);
		WSM_SKIP(wsmbuf,rx->offset-8);
	}

	rx->link_id = ((rx->flags & (0xf << 25)) >> 25);
	rx->channel_type = rx->flags2 & 0x07;

	if(rx->flags2 & ((0x1F) << 3)){
		rx->link_id = (rx->flags2 & ((0x1F) << 3))>>3;
	}

	if(rx->rcpiRssi > 128)
		rx->rcpiRssi = rx->rcpiRssi - 256;
	return  0;
underflow:
	return -1;

}
static void wsm_fill_rx_cb_info(struct ieee80211_rx_status *hdr,struct wsm_rx *rx)
{
	hdr->mactime = jiffies;
	hdr->flag  = 0;
	/*in mac80211,if_id and aid not used*/
	hdr->if_id = rx->if_id;
	hdr->aid   =  rx->link_id;
	/*used by 8023*/
	hdr->frame_ctrl =  rx->frame_ctrl;
	hdr->qos_ctrl   =  rx->qos_ctrl;
	hdr->seq_ctrl	=  rx->seq_ctrl;
	memcpy(hdr->iv,rx->iv,8);
	hdr->band = (rx->channelNumber > 14) ? IEEE80211_BAND_5GHZ : IEEE80211_BAND_2GHZ;
	hdr->freq = ieee80211_channel_to_frequency( rx->channelNumber,hdr->band);

    if(rx->rxedRate >= 38){
        hdr->flag |= RX_FLAG_VHT;
		hdr->rate_idx =  rx->rxedRate - 38;
    }else if(rx->rxedRate >= 26){
		hdr->flag |= RX_FLAG_HE;
		hdr->rate_idx =  rx->rxedRate - 26;
	}else if ( rx->rxedRate >= 23) {
		hdr->flag |= RX_FLAG_HE_ER;
		hdr->rate_idx =  rx->rxedRate - 23;
	}else if ( rx->rxedRate >= 14) {
		hdr->flag |= RX_FLAG_HT;
		hdr->rate_idx =  rx->rxedRate - 14;
	} else if (rx->rxedRate >= 4) {
		hdr->flag |= RX_FLAG_11G;
		if (hdr->band == IEEE80211_BAND_5GHZ)
			hdr->rate_idx =  rx->rxedRate - 6;
		else
			hdr->rate_idx =  rx->rxedRate - 2;
	} else {
		hdr->rate_idx =  rx->rxedRate;
	}

	hdr->signal = (s8) rx->rcpiRssi;
#ifdef ATBM_RADIO_MEAS_CHANGE
	hdr->snr = (le32_to_cpu(rx->flags2) >> 8) & 0xff;
#endif
	hdr->antenna = 0;

	if ( rx->flags & WSM_RX_STATUS_AGGREGATE){
		atbm_printk_once("<WIFI> rx ampdu ++ \n");
		hdr->flag |= RX_FLAG_AMPDU;
	}

#ifdef CHKSUM_HW_SUPPORT
	if (rx->flags & WSM_RX_STATUS_CHKSUM_ERROR){
		hdr->flag &=~RX_FLAG_HW_CHKSUM_ERROR;
		hdr->flag |= RX_FLAG_HW_CHKSUM_ERROR;
	}else{
		hdr->flag &=~RX_FLAG_HW_CHKSUM_ERROR;
	}
#endif
	if(rx->flags & WSM_RX_STATUS_8023_FRAME)
		hdr->flag |= RX_FLAG_8023;

	if(rx->flags & (WSM_RX_STATUS_GROUP|WSM_RX_STATUS_BROADCAST))
		hdr->flag |= RX_FLAG_MULTICAST;


}
struct sk_buff *wsm_rx_alloc_8023_frame(struct atbm_common *hw_priv,struct wsm_hdr *wsm)
{
	size_t len;
	struct wsm_buf wsmbuf;
	struct sk_buff *skb = NULL;
	struct wsm_rx rx;
	int interface_link_id = ((__le32_to_cpu(wsm->id)&0xfff) >> 6) & 0x0F;

	wsmbuf.begin = (u8 *)&wsm[0];
	wsmbuf.data = (u8 *)&wsm[1];
	wsmbuf.end = &wsmbuf.begin[__le32_to_cpu(wsm->len)];

	skb = atbm_dev_alloc_skb(wsm->len + 64+64);

	if(unlikely(skb == NULL)){
		goto underflow;
	}

	if(unlikely(wsm_fill_wsm_rx_info(&wsmbuf,&rx))){
		goto underflow;
	}

	rx.if_id = interface_link_id;

	atbm_skb_reserve(skb,64+64-14);

	len = wsm->len - (wsmbuf.data - wsmbuf.begin);
	WSM_GET(&wsmbuf,atbm_skb_put(skb,len),len);
	atbm_skb_trim(skb,skb->len - rx.icv_len);

	wsm_fill_rx_cb_info(IEEE80211_SKB_RXCB(skb),&rx);

	return skb;
underflow:
	if(skb)
		atbm_dev_kfree_skb(skb);
	return NULL;
}
int wsm_receive_indication_8023_frame(struct atbm_common *hw_priv,struct sk_buff* skb)
{
	struct atbm_vif *priv = NULL;
	struct ieee80211_rx_status *hdr = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_sta* sta = NULL;

	priv = ABwifi_hwpriv_to_vifpriv(hw_priv, hdr->if_id);

	if (unlikely(!priv)) {
		goto drop;
	}

	BUG_ON(hdr->aid > ATBMWIFI_MAX_STA_IN_AP_MODE+1);
	sta = rcu_dereference(priv->linked_sta[hdr->aid]);

	/*
	*sta not exit but fw translate to 8023,that situation
	*only opened when in 4way handshake or disconnneting state.
	*/
	if(unlikely(sta == NULL)){
		atbm_printk_err("[RX]:try to find rx sta\n");
		switch(priv->join_status){
		case ATBM_APOLLO_JOIN_STATUS_STA:
			/*
			*use join_bssid find sta
			*/
			sta = ieee80211_find_sta_by_ifaddr(priv->hw, priv->join_bssid, NULL);
			break;
		case ATBM_APOLLO_JOIN_STATUS_AP:
			/*
			*use SA to find sta
			*/
			sta = ieee80211_find_sta_by_ifaddr(priv->hw,skb->data + 6,NULL);
			break;
		default:
			atbm_printk_err("join status[%d] not support 8023\n",priv->join_status);
			goto drop;
		}
		/*
		*frame not for us
		*/
		if(unlikely(sta == NULL)){
			/*
			*if in ap mode ,need to send deauthen.
			*if in sta mode,firmware can not receied the package
			*/
			atbm_printk_err("STA not found[%pM][%pM]\n",skb->data,skb->data+6);
			goto drop;
		}
	}
	atbm_printk_debug("[8023]:[%pM][%pM][%x:%x]\n",
					skb->data,skb->data+6,*(skb->data + 12),
					*(skb->data + 13));

#ifdef CONFIG_TCP_ACK_OFFLOAD
	atbm_tcpack_update_when_rx(hw_priv,skb);
#endif //CONFIG_TCP_ACK_OFFLOAD

	atbm_ieee80211_rx_8023(priv->hw,sta,skb);
	atbm_priv_vif_list_read_unlock(&priv->vif_lock);

	return 0;
drop:
	if(priv)
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	atbm_dev_kfree_skb(skb);
	return -1;
}
/**
 * @brief 接收数据包指示处理函数
 *
 * @details 处理固件发送的接收数据包指示事件。当固件接收到数据包时，发送此事件通知驱动。
 *          此函数提取接收信息（状态、信道、速率、RSSI、标志等），并调用回调函数处理数据包。
 *
 * **处理流程**:
 * 1. 从 WSM 缓冲区提取接收信息（status, channelNumber, rxedRate, rcpiRssi, flags,
 *    flags2, link_id, channel_type 等）
 * 2. 如果是 802.3 帧格式，提取额外的帧控制字段（frame_ctrl, seq_ctrl, qos_ctrl,
 *    iv_len, icv_len, offset, iv 等）
 * 3. 从 skb 中提取数据包内容
 * 4. 填充接收状态信息到 `ieee80211_rx_status`
 * 5. 调用回调函数 `hw_priv->wsm_cbc.rx()` 处理接收数据包
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param interface_link_id 接口/链路 ID（从 WSM ID 中提取）
 * @param buf 指向 wsm_buf 结构体的指针，包含接收指示数据
 * @param skb_p 指向 sk_buff 指针的指针，包含接收到的数据包
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示缓冲区下溢）
 *
 * @note 事件 ID: 0x0804 (WSM_RECEIVE_INDICATION_ID)
 * @note 接收信息包含在 WSM 头部之后的 `struct wsm_rx` 结构中
 * @note 支持 802.11 和 802.3 两种帧格式
 * @note 如果接口不存在或 RSSI 异常，会丢弃数据包
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see atbm_rx_multi_rx() - 多数据包接收处理函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
static int wsm_receive_indication(struct atbm_common *hw_priv,
					int interface_link_id,
					struct wsm_buf *buf,
					struct sk_buff **skb_p)
{
	struct atbm_vif *priv;
	if (hw_priv->wsm_cbc.rx) {
		struct wsm_rx rx;
		struct ieee80211_hdr *hdr;
		size_t hdr_len;
		__le16 fctl;

		if(wsm_fill_wsm_rx_info(buf,&rx)){
			goto underflow;
		}
		/*
		*receive 8023 frame
		*/
		if(rx.flags & WSM_RX_STATUS_8023_FRAME){

			rx.if_id = interface_link_id;
			atbm_skb_pull(*skb_p, buf->data - buf->begin);
			wsm_fill_rx_cb_info(IEEE80211_SKB_RXCB(*skb_p),&rx);
			wsm_receive_indication_8023_frame(hw_priv,*skb_p);
			*skb_p = NULL;
			return 0;
		}
//#ifdef CONFIG_WIRELESS_EXT
		if (hw_priv->bStartTx && hw_priv->etf_test_v2){
			fctl = *(__le16 *)buf->data;
			//printk("rx etf data %x\n",fctl);
			if(ieee80211_is_probe_resp(fctl )){
				hdr_len = buf->data - buf->begin;
				atbm_skb_pull(*skb_p, hdr_len);
				etf_v2_scan_rx(hw_priv,*skb_p,rx.rcpiRssi);
				if (*skb_p)
					atbm_skb_push(*skb_p, hdr_len);
			}
			return 0;
		}
//#endif //#ifdef CONFIG_WIRELESS_EXT
	/* TODO:COMBO: Frames received from scanning are received
		* with interface ID == 2 */
		if (interface_link_id == ATBM_WIFI_GENERIC_IF_ID) {
			/* Frames received in response to SCAN
			 * Request */
			interface_link_id = get_interface_id_scanning(hw_priv);
			if (interface_link_id == -1) {
#ifdef CONFIG_ATBM_SUPPORT_P2P
				interface_link_id = hw_priv->roc_if_id;
#endif
//				printk("%s %d if_id=%d\n",__func__,__LINE__,interface_link_id);
				if (interface_link_id < 0)
					interface_link_id = hw_priv->monitor_if_id;
#ifdef CONFIG_ATBM_STA_LISTEN
				if (interface_link_id < 0)
					interface_link_id = hw_priv->sta_listen_if;
#endif
			}
		}
		/* linkid (peer sta id is encoded in bit 25-28 of
		   flags field */
		rx.if_id = interface_link_id;

		/* FW Workaround: Drop probe resp or
		beacon when RSSI is 0 */
		hdr = (struct ieee80211_hdr *) buf->data;

		//printk("wifi rx fc 0x%x if_id=%d,frame len %d\n",hdr->frame_control,rx.if_id,(*skb_p)->len-(buf->data - buf->begin));
		//print_hex_dump_bytes("rxframe<-- ",
		//		DUMP_PREFIX_NONE,
		//		 hdr,32);

		priv = ABwifi_hwpriv_to_vifpriv(hw_priv, rx.if_id);
		if (!priv) {
			//printk(KERN_ERR "wsm_receive_indication: NULL priv drop frame(%d)\n",rx.if_id);
			return 0;
		}

		/* FW Workaround: Drop probe resp or
		beacon when RSSI is 0 */
		if (((s8)(rx.rcpiRssi)>5) &&
		    (ieee80211_is_probe_resp(hdr->frame_control) ||
		    ieee80211_is_beacon(hdr->frame_control))) {
			atbm_priv_vif_list_read_unlock(&priv->vif_lock);
			atbm_printk_err("rcpiRssi %d\n",(s8)(rx.rcpiRssi));
			return 0;
		}

		hdr_len = buf->data - buf->begin;
		atbm_skb_pull(*skb_p, hdr_len);
		wsm_fill_rx_cb_info(IEEE80211_SKB_RXCB(*skb_p),&rx);
		hw_priv->wsm_cbc.rx(priv, &rx, skb_p);
		if (*skb_p)
			atbm_skb_push(*skb_p, hdr_len);
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	}
	return 0;

underflow:
	return -EINVAL;
}

/**
 * @brief 通用事件指示处理函数
 *
 * @details 处理固件发送的各种事件通知，如 Beacon Loss、链路丢失、雷达检测、
 *          RCPI/RSSI 阈值触发、BT 活动/非活动、PS 模式错误、非活动事件、
 *          TWT 状态、CSA 完成等。
 *
 * **处理流程**:
 * 1. 从 WSM 缓冲区提取事件信息（eventId, eventData）
 * 2. 根据 eventId 调用相应的处理逻辑：
 *    - `WSM_EVENT_ERROR (0)`: 错误事件
 *    - `WSM_EVENT_BSS_LOST (1)`: BSS 丢失事件
 *    - `WSM_EVENT_BSS_REGAINED (2)`: BSS 恢复事件
 *    - `WSM_EVENT_RADAR_DETECTED (3)`: 雷达检测事件
 *    - `WSM_EVENT_RCPI_RSSI (4)`: RCPI/RSSI 阈值触发事件
 *    - `WSM_EVENT_BT_INACTIVE (5)`: BT 非活动事件
 *    - `WSM_EVENT_BT_ACTIVE (6)`: BT 活动事件
 *    - `WSM_EVENT_PS_MODE_ERROR (7)`: PS 模式错误事件
 *    - `WSM_EVENT_INACTIVITY (9)`: 非活动事件
 *    - `WSM_EVENT_TWT_STATE (10)`: TWT 状态事件
 *    - `WSM_EVENT_CSA_DONE (11)`: CSA 完成事件
 * 3. 调用回调函数 `hw_priv->wsm_cbc.event()` 通知上层
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param buf 指向 wsm_buf 结构体的指针，包含事件指示数据
 * @param interface_link_id 接口/链路 ID（从 WSM ID 中提取）
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示缓冲区下溢）
 *
 * @note 事件 ID: 0x0805 (WSM_EVENT_INDICATION_ID)
 * @note eventData 的含义取决于 eventId：
 *       - 错误指示：32 位 WSM 状态码
 *       - RCPI/RSSI 指示：8 位 RCPI 或 RSSI 值（低 8 位有效）
 * @note 某些事件（如雷达检测）可能需要特殊处理
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
static int wsm_event_indication(struct atbm_common *hw_priv,
				struct wsm_buf *buf,
				int interface_link_id)
{
	struct atbm_vif *priv;
	struct wsm_event event;

#ifdef CONFIG_ATBM_RADAR_DETECT
	if(interface_link_id == 2 && hw_priv->cac_started){
		if(hw_priv->dfs_if_id < 2){
			interface_link_id = hw_priv->dfs_if_id;
		}else{
			goto underflow;
		}
	}
#endif

	priv = ABwifi_hwpriv_to_vifpriv(hw_priv, interface_link_id);

	if (unlikely(!priv)) {
		wsm_printk( "[WSM] Event: %d(%d) for removed "
			   "interface, ignoring\n", event->evt.eventId,
			   event->evt.eventData);
		goto underflow;
	}
	if (unlikely(priv->mode == NL80211_IFTYPE_UNSPECIFIED)) {
		/* STA is stopped. */
		goto underflow;
	}
	event.eventId   = __le32_to_cpu(WSM_GET32(buf));
	event.eventData = __le32_to_cpu(WSM_GET32(buf));

	ieee80211_event_work(priv->vif,event.eventId,event.eventData);

	atbm_priv_vif_list_read_unlock(&priv->vif_lock);

	return 0;
underflow:
	if(priv)
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	return -EINVAL;
}
static int wsm_set_pm_indication(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	atbm_printk_pm("[PM]:rev ind\n");
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
	if(atomic_read(&hw_priv->wsm_pm_running) == 1){
		atomic_set(&hw_priv->wsm_pm_running, 0);
		atbm_del_timer(&hw_priv->wsm_pm_timer);
		wsm_oper_unlock(hw_priv);
		atbm_release_suspend(hw_priv);
		atbm_printk_pm("[PM]:up pm lock\n");
	}
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
	return 0;
}
/**
 * @brief 扫描完成指示处理函数
 *
 * @details 处理固件发送的扫描完成指示事件。扫描完成后，固件发送此事件通知驱动。
 *          此事件包含扫描状态、功率管理模式、完成的信道数量和每个信道的占空比。
 *
 * **处理流程**:
 * 1. 清除扫描等待标志：`hw_priv->scan.wait_complete = 0`
 * 2. 解锁 WSM 操作锁
 * 3. 从 WSM 缓冲区提取扫描完成信息（status, psm, numChannels, busy_ratio[14]）
 * 4. 如果启用 CCA（Clear Channel Assessment），提取雷达检测信息
 * 5. 调用回调函数 `hw_priv->wsm_cbc.scan_complete()` 通知上层
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param buf 指向 wsm_buf 结构体的指针，包含扫描完成指示数据
 *
 * @return 0 成功，负数表示错误（-EINVAL 表示缓冲区下溢）
 *
 * @note 事件 ID: 0x0806 (WSM_SCAN_COMPLETE_IND_ID)
 * @note 此事件在扫描完成后自动发送（无论是正常完成还是被取消）
 * @note busy_ratio[14] 表示每个信道的占空比（0-100%），用于信道选择
 *
 * @see wsm_scan() - 启动扫描函数
 * @see wsm_stop_scan() - 停止扫描函数
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
static int wsm_scan_complete_indication(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	hw_priv->scan.wait_complete = 0;

	wsm_oper_unlock(hw_priv);

	if (hw_priv->wsm_cbc.scan_complete) {
		struct wsm_scan_complete arg;
		arg.status = WSM_GET32(buf);
		arg.psm = WSM_GET8(buf);
		arg.numChannels = WSM_GET8(buf);
#ifndef SIGMSTAR_SCAN_FEATURE
		if(hw_priv->scan.cca){
			WSM_GET(buf, arg.busy_ratio, sizeof(arg.busy_ratio));
			/*
			 * bug修复说明（对应 doc/develop分支问题Review.md 2026-01~02 第1条）：
			 * commit 49cbbdc6（2026-02-05，"[新增功能]redmine 10893:驱动新增ACS功能支持"）
			 * 把原来对 radar_exist 按剩余缓冲区长度可选读取的保护去掉了，改成
			 * WSM_GET 无条件强读 radar_exist，还新增了同样无条件强读的 noise_dbm。
			 * 这段代码只受 hw_priv->scan.cca 控制，不受 CONFIG_ATBM_SUPPORT_ACS 保护
			 * （该宏 Makefile 默认关闭也挡不住这里执行）——`atbm_internal_channel_auto_select()`
			 * / best_ch_scan() 这些早于 ACS 就存在的"最佳信道扫描"功能会把
			 * scan.cca 置位，因此不管有没有编 ACS 都会走到这里。
			 * WSM_GET 一旦因为固件版本旧、下发的扫描完成指示里没有 radar_exist/
			 * noise_dbm 这两段数据而失败，会直接 goto underflow 提前返回，
			 * 此时 hw_priv->wsm_cbc.scan_complete() 还没被调用，相当于整次
			 * 扫描完成事件被吞掉：上层等不到完成回调，只能一直等扫描超时定时器
			 * 兜底，选信道流程表现为变慢甚至超时失败。
			 * 修复方式：按缓冲区剩余长度对 radar_exist / noise_dbm 做可选读取
			 * （顺序必须和固件下发顺序一致，radar_exist 读不到就不可能有
			 * noise_dbm，所以 noise_dbm 的判断嵌在 radar_exist 读取成功之后），
			 * 长度不够就清零对应字段而不是直接 underflow，保证不管固件新旧、
			 * 是否下发 radar_exist/noise_dbm，scan_complete 回调都能正常被调用。
			 */
			memset(arg.radar_exist, 0, sizeof(arg.radar_exist));
			memset(arg.noise_dbm, 0, sizeof(arg.noise_dbm));
			if(buf->data + sizeof(arg.radar_exist) <= buf->end){
				WSM_GET(buf, arg.radar_exist, sizeof(arg.radar_exist));

				if(buf->data + sizeof(arg.noise_dbm) <= buf->end){
					WSM_GET(buf, arg.noise_dbm, sizeof(arg.noise_dbm));
				}
			}
		}
#else //SIGMSTAR_SCAN_FEATURE
		WSM_GET(buf, arg.busy_ratio, sizeof(arg.busy_ratio));
#endif //#ifdef SIGMSTAR_SCAN_FEATURE
		hw_priv->wsm_cbc.scan_complete(hw_priv, &arg);
	}
	return 0;

underflow:
	return -EINVAL;
}

static int wsm_find_complete_indication(struct atbm_common *hw_priv,
					struct wsm_buf *buf)
{
	/* TODO: Implement me. */
	//STUB();
	return 0;
}

static int wsm_suspend_resume_indication(struct atbm_common *hw_priv,
					 int interface_link_id,
					 struct wsm_buf *buf)
{
	if (hw_priv->wsm_cbc.suspend_resume) {
		u32 flags;
		struct wsm_suspend_resume arg;
		struct atbm_vif *priv;

		int i;
		arg.if_id = interface_link_id;
		/* TODO:COMBO: Extract bitmap from suspend-resume
		* TX indication */
		atbm_for_each_vif(hw_priv, priv, i) {
			if (!priv)
					continue;
				if (priv->join_status ==
					ATBM_APOLLO_JOIN_STATUS_AP) {
				 arg.if_id = priv->if_id;
				 break;
			}
			arg.link_id = 0;
		}


		flags = WSM_GET32(buf);
		arg.stop = !(flags & 1);
		arg.multicast = !!(flags & 8);
		arg.queue = (flags >> 1) & 3;

		priv = ABwifi_hwpriv_to_vifpriv(hw_priv, arg.if_id);
		if (unlikely(!priv)) {
			wsm_printk( "[WSM] suspend-resume indication"
				   " for removed interface!\n");
			return 0;
		}
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		hw_priv->wsm_cbc.suspend_resume(priv, &arg);
	}
	return 0;

underflow:
	return -EINVAL;
}
#define WSM_DEBUG_IND_EPTA_RT_STATS     0
#define WSM_DEBUG_IND_EPTA_NRT_STATS    1
#define WSM_DEBUG_IND_EPTA_DBG_INFO    	2
#define WSM_DEBUG_IND_PS_DBG_INFO    	3
#define WSM_DEBUG_IND_PAS_DBG_INFO    	4
#define WSM_DEBUG_IND_TEMP   			5
#define WSM_DEBUG_IND_CPU_PROFILING   	6
#define WSM_HI_DEBUG_IND__EPTA_NRT_STATS__RESERVED  6
typedef struct WSM_HI_DEBUG_IND_S {
	u16 MsgLen;
	u16 Msgid;
	union WSM_HI_DEBUG_IND__DEBUG_DATA_U{
		struct WSM_HI_DEBUG_IND__EPTA_RT_STATS_S{
			u32 MsgStartId;
			u32 IsBtRt;
			u32 Timestamp;
			u32 LinkId;
			u32 NumRequests;
			u32 NumGrants;
		}EptaRtStats;
		struct WSM_HI_DEBUG_IND__EPTA_NRT_STATS_S{
		}EptaNRtStats;
		u32 RawData[1];

	}uDbgData;
}WSM_HI_DEBUG_IND;
static int wsm_debug_indication(struct atbm_common *hw_priv,
					 struct wsm_buf *buf)
{


	u32 dbg_id = WSM_GET32(buf);

	switch(dbg_id){
		case WSM_DEBUG_IND_EPTA_RT_STATS:
			break;
		case WSM_DEBUG_IND_EPTA_NRT_STATS:
			break;
		case WSM_DEBUG_IND_EPTA_DBG_INFO:
			break;
		case WSM_DEBUG_IND_PS_DBG_INFO:
			break;
		case WSM_DEBUG_IND_PAS_DBG_INFO:
			break;
		case WSM_DEBUG_IND_TEMP:
			break;
		case WSM_DEBUG_IND_CPU_PROFILING:
			break;
		default:
			break;
	}
	return 0;

underflow:
	return -EINVAL;
}

static int wsm_txfail_indication(struct atbm_common *hw_priv, struct wsm_buf *buf)
{
#ifdef  CONFIG_SUPPORT_MIAP_BUG
	g_havetxfailsn_time = jiffies;
	g_havetxfailsn++;
	printk("g_havetxfailsn\n");
#endif  //#ifdef  CONFIG_SUPPORT_MIAP_BUG
	return 0;
}
#ifdef CONFIG_ATBM_SUPPORT_CSI
void atbm_csi_cache_clear_all(struct atbm_common *hw_priv)
{
	struct atbm_vif *priv;
	int i, link_id;

	rcu_read_lock();
	atbm_for_each_vif_safe(hw_priv, priv, i) {
		if (!priv)
			continue;
		atbm_csi_info_clear(&priv->csi);
		for (link_id = 1; link_id <= ATBMWIFI_MAX_STA_IN_AP_MODE; link_id++) {
			struct ieee80211_sta *sta;

			sta = rcu_dereference(priv->linked_sta[link_id]);
			if (sta)
				atbm_csi_info_clear(
					&((struct atbm_sta_priv *)&sta->drv_priv)->csi);
		}
	}
	rcu_read_unlock();
}

/*
 * WSM_HI_CSI_IND_ID indication handler.
 * Payload (after the generic WSM MsgLen/MsgId header, already stripped by
 * wsm_handle_rx()): InterfaceId, PeerStaId, PeerlinkId, RxMode, RxRate,
 * Rssi, ChannelNumber, ChannelType, Reserved, CsiData[WSM_RX_CSI_NUM].
 */
static int wsm_csi_indication(struct atbm_common *hw_priv, struct wsm_buf *buf)
{
	struct atbm_vif *priv;
	struct atbm_csi_info *csi = NULL;
	u8 interface_id, peer_sta_id, peer_link_id, rx_mode, rx_rate, rssi;
	u16 channel_number, channel_type;

	interface_id   = WSM_GET8(buf);
	peer_sta_id    = WSM_GET8(buf);
	peer_link_id   = WSM_GET8(buf);
	rx_mode        = WSM_GET8(buf);
	rx_rate        = WSM_GET8(buf);
	rssi           = WSM_GET8(buf);
	channel_number = WSM_GET16(buf);
	channel_type   = WSM_GET16(buf);
	WSM_GET16(buf); /* Reserved */

	if (unlikely(buf->data + sizeof(u32) * WSM_RX_CSI_NUM > buf->end)) {
		wsm_printk("[WSM] CSI indication invalid len\n");
		goto underflow;
	}

	priv = ABwifi_hwpriv_to_vifpriv(hw_priv, interface_id);
	if (unlikely(!priv)) {
		wsm_printk("[WSM] CSI indication for unknown interface %d\n",
				interface_id);
		buf->data += sizeof(u32) * WSM_RX_CSI_NUM;
		return 0;
	}

	if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_STA) {
		csi = &priv->csi;
	} else if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP) {
		struct ieee80211_sta *sta;

		if (peer_sta_id <= ATBMWIFI_MAX_STA_IN_AP_MODE) {
			sta = rcu_dereference(priv->linked_sta[peer_sta_id + 1]);
			if (sta)
				csi = &((struct atbm_sta_priv *)&sta->drv_priv)->csi;
		}
	}

	if (csi) {
		spin_lock_bh(&csi->lock);
		csi->peer_sta_id = peer_sta_id;
		csi->peer_link_id = peer_link_id;
		csi->rx_mode = rx_mode;
		csi->rx_rate = rx_rate;
		csi->rssi = (s8)rssi;
		csi->channel_number = channel_number;
		csi->channel_type = channel_type;
		memcpy(csi->csi_data, buf->data, sizeof(csi->csi_data));
		csi->valid = true;
		spin_unlock_bh(&csi->lock);
	}
	buf->data += sizeof(u32) * WSM_RX_CSI_NUM;

	atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	return 0;

underflow:
	return -EINVAL;
}
#endif /* CONFIG_ATBM_SUPPORT_CSI */
/* ******************************************************************** */
/* WSM TX								*/
static void wsm_cmd_hif_ximt(struct atbm_common *hw_priv)
{
	if(!hw_priv->sbus_ops->sbus_wsm_write){
		atbm_bh_wakeup(hw_priv);
	}else {
		hw_priv->sbus_ops->sbus_wsm_write(hw_priv->sbus_priv);
	}
}
#ifdef CIPHER_HIF_COMBINED
u8 wsm_checksum_u8(u8 *p, int len)
{
	u16 sum = 0;
	while(len--){
		sum += *p++;
	}
	sum = (sum >> 8) + (sum & 0xff);
	sum += (sum >> 8);
	return (~sum & 0xff);
}
#endif

/**
 * @brief WSM 命令发送核心函数
 *
 * @details 这是所有 WSM 命令发送的统一入口函数。负责构建 WSM 消息头、发送命令到固件、
 *          等待响应并处理超时。支持同步和异步两种模式（通过 `tmo` 参数控制）。
 *
 * **处理流程**:
 * 1. **检查 BH 线程状态**: 如果 BH 线程已终止，直接返回错误
 * 2. **构建 WSM 消息头**: 填充 `wsm_hdr_tx` 结构（总长度、校验和、标志、命令 ID、接口 ID）
 * 3. **锁定命令互斥锁**: 保护 `wsm_cmd` 结构
 * 4. **设置命令上下文**: 保存命令参数、缓冲区指针、命令 ID、超时标志等
 * 5. **唤醒总线**: 调用 `hw_priv->sbus_ops->power_mgmt()` 确保总线处于活动状态
 * 6. **发送命令**: 调用 `wsm_cmd_hif_ximt()` 或 `atbm_ep0_write_cmd()` 发送命令到固件
 * 7. **等待响应**:
 *    - 如果 `tmo == WSM_CMD_DONOT_CONFIRM_TIMEOUT`，不等待响应（异步模式）
 *    - 否则，在 `wsm_cmd_wq` 等待队列上等待响应，超时时间根据命令类型调整
 *    - 如果超时且 BH 线程未终止，会重发命令（最多重试 4 次）
 * 8. **处理响应**:
 *    - 如果超时：清理命令上下文，调用 `atbm_bh_halt()` 停止 BH 线程，返回 `-ETIMEDOUT`
 *    - 如果成功：从 `wsm_cmd.ret` 获取返回值
 * 9. **重置缓冲区**: 调用 `wsm_buf_reset()` 重置缓冲区
 *
 * **线程上下文**:
 * - 调用上下文: 所有 WSM 命令发送函数（如 `wsm_configuration()`, `wsm_scan()`, `wsm_join()` 等）
 * - 可能阻塞: 是（等待命令响应，超时时间取决于 `tmo` 参数）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param buf 指向 wsm_buf 结构体的指针，包含已构建的 WSM 消息（不包括消息头）
 * @param arg 命令参数指针（用于在响应处理函数中传递数据）
 * @param cmd WSM 命令 ID（0x0000 - 0x003F）
 * @param tmo 超时时间（jiffies），特殊值：
 *            - `WSM_CMD_DONOT_CONFIRM_TIMEOUT`: 不等待响应（异步模式）
 *            - `WSM_CMD_START_TIMEOUT`: Start 命令超时（18 秒）
 *            - `WSM_CMD_SCAN_TIMEOUT`: 扫描命令超时（15 秒）
 *            - `WSM_CMD_JOIN_TIMEOUT`: Join 命令超时（18 秒）
 *            - `WSM_CMD_RESET_TIMEOUT`: Reset 命令超时（5 秒）
 *            - `WSM_CMD_TIMEOUT`: 默认超时（60 秒）
 * @param if_id 接口 ID（-1 表示硬件特定命令，使用接口 0）
 *
 * @return 0 成功，负数表示错误：
 *         - `-ETIMEDOUT`: 命令超时
 *         - `-1`: 命令上下文错误或 BH 线程终止
 *         - `-3`: BH 线程已终止
 *
 * @note 此函数是 WSM 命令发送的核心函数，所有 WSM 命令最终都通过此函数发送
 * @note 命令响应通过 `wsm_handle_rx()` 处理，会调用相应的 `*_confirm()` 函数
 * @note 如果命令超时，会触发 BH 线程停止和固件重启流程
 * @note 接口 ID 编码在命令 ID 中：`cmd | (if_id << 6)`
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see wsm_cmd_hif_ximt() - HIF 命令发送函数
 * @see atbm_wait_event_timeout_stay_awake() - 等待事件超时函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_cmd_send(struct atbm_common *hw_priv,
		 struct wsm_buf *buf,
		 void *arg, u16 cmd, long tmo, int if_id)
{
	size_t buf_len = buf->data - buf->begin;
	struct wsm_hdr_tx * wsm_h = (struct wsm_hdr_tx *)buf->begin;
	int ret;
	if(atbm_bh_is_term(hw_priv)){
		atbm_printk_err("bh_thread %p,bh_error %d pluged %d\n",(hw_priv->bh_thread), (hw_priv->bh_error),(atomic_read(&hw_priv->atbm_pluged)));
		wsm_buf_reset(buf);
		atbm_hif_status_set(1);
		return -3;
	}

	if (cmd == 0x0006) /* Write MIB */
		wsm_printk( "[WSM] >>> 0x%.4X [MIB: 0x%.4X] (%ld)\n",
			cmd, __le16_to_cpu(((__le16 *)buf->begin)[sizeof(struct wsm_hdr_tx)/2]),
			buf_len);
	else
		wsm_printk( "[WSM] >>> 0x%.4X (%ld)\n", cmd, buf_len);

	/* Fill HI message header */
	/* BH will add sequence number */

	/* TODO:COMBO: Add if_id from  to the WSM header */
	/* if_id == -1 indicates that command is HW specific,
	 * eg. wsm_configuration which is called during driver initialzation
	 *  (mac80211 .start callback called when first ifce is created. )*/

	/* send hw specific commands on if 0 */
	if (if_id == -1)
		if_id = 0;
	wsm_h = (struct wsm_hdr_tx *)buf->begin;

#ifdef CIPHER_HIF_COMBINED   //old wsm interface.

//new WSM interface. add enc header

	{
		//struct wsm_hdr *hdr = (struct wsm_hdr *)buf->begin;
		wsm_h->u.common.total_len =__cpu_to_le16(buf_len);
		wsm_h->u.common.checksum = wsm_checksum_u8(buf->begin, 7);
		wsm_h->u.common.flag = 0;
		wsm_h->len = __cpu_to_le16(buf_len);
		wsm_h->id = __cpu_to_le16(cmd |(if_id << 6) );
	}
#endif

//#ifdef USB_BUS
//	((__le16 *)buf->begin)[2] = __cpu_to_le16(buf_len);
//	((__le16 *)buf->begin)[3] = __cpu_to_le16(cmd |(if_id << 6) );
//#else
//
//        ((__le16 *)buf->begin)[0] = __cpu_to_le16(buf_len);
//        ((__le16 *)buf->begin)[1] = __cpu_to_le16(cmd |(if_id << 6) );
//#endif
	spin_lock_bh(&hw_priv->wsm_cmd.lock);
     //  BUG_ON(hw_priv->wsm_cmd.ptr);
	if(hw_priv->wsm_cmd.ptr){
		atbm_printk_err("%s %d ,ERROR !!! hw_priv->wsm_cmd.ptr is NULL\n",__func__,__LINE__);
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		return -1;
	}
	hw_priv->wsm_cmd.done = 0;
	hw_priv->wsm_cmd.ptr = buf->begin;
	hw_priv->wsm_cmd.len = buf_len;
	hw_priv->wsm_cmd.arg = arg;
	hw_priv->wsm_cmd.cmd = cmd;
	hw_priv->wsm_cmd.cnf = (tmo != WSM_CMD_DONOT_CONFIRM_TIMEOUT);
	tmo = (tmo == WSM_CMD_DONOT_CONFIRM_TIMEOUT ? WSM_CMD_TIMEOUT : tmo);
	spin_unlock_bh(&hw_priv->wsm_cmd.lock);
	hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, false);

#ifdef USB_CMD_UES_EP0
	atbm_ep0_write_cmd(hw_priv,wsm_h);
#else
	wsm_cmd_hif_ximt(hw_priv);
#endif
	if (unlikely(hw_priv->bh_error)||atbm_bh_is_term(hw_priv)) {
		/* Do not wait for timeout if BH is dead. Exit immediately. */
		ret = 0;
	} else {
		long wsm_cmd_starttime = jiffies;
		long wsm_cmd_runtime;
		long wsm_cmd_max_tmo = WSM_CMD_DEFAULT_TIMEOUT;

		/* Give start cmd a little more time */
		if (tmo == WSM_CMD_START_TIMEOUT)
			wsm_cmd_max_tmo = WSM_CMD_START_TIMEOUT;

		if (tmo == WSM_CMD_SCAN_TIMEOUT)
			wsm_cmd_max_tmo = WSM_CMD_SCAN_TIMEOUT;

		tmo = wsm_cmd_max_tmo*4+1;

		/* Firmware prioritizes data traffic over control confirm.
		 * Loop below checks if data was RXed and increases timeout
		 * accordingly. */
		do {
			/* It's safe to use unprotected access to
			 * wsm_cmd.done here */
			ret = atbm_wait_event_timeout_stay_awake(hw_priv,
					hw_priv->wsm_cmd_wq,
					hw_priv->wsm_cmd.done
					, tmo,true);
			wsm_cmd_runtime = jiffies - wsm_cmd_starttime;
			if(!ret  &&
					wsm_cmd_runtime < wsm_cmd_max_tmo &&
					(atomic_read(&hw_priv->bh_term)!=0)){
				//wakeup again
				wsm_cmd_hif_ximt(hw_priv);
			}
		} while (!ret  &&
					wsm_cmd_runtime < wsm_cmd_max_tmo &&
					(atomic_read(&hw_priv->bh_term)!=0));
	}

	if (unlikely(ret == 0)) {

		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		if(hw_priv->wsm_cmd.ptr){
			atbm_printk_err("wsm_cmd_send cmd not send to fw\n");
		}
		atbm_printk_err("wsm_cmd_send,buffused(%d)\n",hw_priv->hw_bufs_used);
		hw_priv->wsm_cmd.arg = NULL;
		hw_priv->wsm_cmd.ptr = NULL;
		hw_priv->wsm_cmd.done = 1;
		ret = -1;
		hw_priv->wsm_cmd.ret = -1;
		hw_priv->wsm_cmd.cmd = 0xFFFF;
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		atbm_printk_err("wsm_cmd_send timeout cmd %x tmo %ld\n",cmd,tmo);
		/* Kill BH thread to report the error to the top layer. */
		//hw_priv->bh_error = 1;

		atbm_bh_halt(hw_priv);
		ret = -ETIMEDOUT;
	} else {
		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		//BUG_ON(!hw_priv->wsm_cmd.done);
		if(!hw_priv->wsm_cmd.done){
			atbm_printk_err("%s %d ,ERROR !!! hw_priv->wsm_cmd.done is NULL\n",__func__,__LINE__);
			spin_unlock_bh(&hw_priv->wsm_cmd.lock);
			hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, true);
			return -1;
		}

		ret = hw_priv->wsm_cmd.ret;
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
	}
	wsm_buf_reset(buf);
	hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, true);
	return ret;
}

/* ******************************************************************** */
/* WSM TX port control							*/

void wsm_lock_tx(struct atbm_common *hw_priv)
{
	wsm_cmd_lock(hw_priv);
	if (atomic_add_return(1, &hw_priv->tx_lock) == 1) {
		if (wsm_flush_tx(hw_priv))
			wsm_printk( "[WSM] TX is locked.\n");
	}
	wsm_cmd_unlock(hw_priv);
}

void wsm_vif_lock_tx(struct atbm_vif *priv)
{
	struct atbm_common *hw_priv = priv->hw_priv;
	wsm_cmd_lock(hw_priv);
	if (atomic_add_return(1, &hw_priv->tx_lock) == 1) {
		if (wsm_vif_flush_tx(priv))
			wsm_printk( "[WSM] TX is locked for"
					" if_id %d.\n", priv->if_id);
	}
	wsm_cmd_unlock(hw_priv);
}

void wsm_lock_tx_async(struct atbm_common *hw_priv)
{
	if (atomic_add_return(1, &hw_priv->tx_lock) == 1)
		wsm_printk( "[WSM] TX is locked (async).\n");
}

void wsm_unlock_tx_async(struct atbm_common *hw_priv)
{
	 atomic_sub_return(1, &hw_priv->tx_lock);
}





/**
 * @brief 等待 TX flush 完成，并在“持续无进展”时判定超时
 *
 * 使用场景：调用方先持有 tx_lock（禁止继续从队列取包），然后调用本函数，
 * 等待 LMAC/FW 把已下发但未确认的包发完（hw_bufs_used 变为 0）。
 *
 * **执行流程**:
 * 1. **检查 TX 锁**: 确保函数在持有 TX 锁的情况下被调用
 * 2. **快速路径检查**: 如果 `hw_bufs_used == 0`（没有待确认的数据包），直接返回成功
 * 3. **检查终止状态**: 如果 BH 线程已终止，返回失败
 * 4. **检查错误状态**: 如果已有错误，不等待直接返回失败
 * 5. **检查待发送数据包**: 获取所有队列中最老的数据包时间戳
 * 6. **等待 TX 确认**: 等待 `hw_bufs_used` 变为 0，超时时间为 `WSM_CMD_FLUSH_TIMEOUT`（10 秒）
 * 7. **超时处理**: 如果超时且 `hw_bufs_used > 0`，设置 `bh_error = 1` 并调用 `atbm_bh_halt()` 触发错误恢复

 * 判定策略：
 * 1) 每轮等待 WSM_CMD_FLUSH_STEP（10 秒）；
 * 2) 轮询后若 hw_bufs_used 减少，认为“有进展”，继续等待；
 * 3) 轮询后若 hw_bufs_used 不变，累计到 total_elapsed；
 * 4) total_elapsed 达到 WSM_CMD_FLUSH_TIMEOUT（60 秒）仍无进展，判定超时。

 * **触发条件**:
 * - `hw_bufs_used` 不为 0（有数据包在硬件缓冲区中等待确认）
 * - 等待 TX 确认超时（超过 `WSM_CMD_FLUSH_TIMEOUT = 10 秒`）
 * - 在等待期间，`hw_bufs_used` 没有变为 0
 *
 * 保护分支：
 * - 未持有 tx_lock：直接失败返回；
 * - bh 线程已终止/已有 bh_error：直接失败返回；
 * - 队列里无待发送帧（仅命令在 pipe 中）：允许直接返回成功。
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @return true 刷新成功（hw_bufs_used 归零）
 * @return false 刷新失败（非法调用、BH 错误、或持续无进展超时）
 *
 * @see atbm_bh_halt() - 触发错误恢复函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 * @see WSM_CMD_FLUSH_TIMEOUT - TX 刷新总超时时间（60 秒）
 * @see WSM_CMD_FLUSH_STEP   - 每次等待步长（10 秒）
 * @see atbm_bh_halt() - 超时后触发错误恢复
 */
bool wsm_flush_tx(struct atbm_common *hw_priv)
{
	unsigned long timestamp = jiffies;
	bool pending = false;
	long timeout;
	int i;
	int prev_bufs_used;
	int curr_bufs_used;
	unsigned long total_elapsed = 0;

	/* 必须在 tx_lock 持有状态下调用。 */
	if(!atomic_read(&hw_priv->tx_lock)){
		atbm_printk_err("%s %d ,ERROR !!! atomic_read(&hw_priv->tx_lock) is NULL\n",__func__,__LINE__);
		return false;
	}

	/* First check if we really need to do something.
	 * It is safe to use unprotected access, as hw_bufs_used
	 * can only decrements. */
	if (!(hw_priv->hw_bufs_used)){
		return true;
	}

	if(atbm_bh_is_term(hw_priv)){
//		hw_priv->bh_error = 1;
		return false;
	}

	if (hw_priv->bh_error) {
		/* 已处于错误态，不再等待。 */
		wsm_printk( "[WSM] Fatal error occured, "
				"will not flush TX.\n");
		return false;
	}

	/* 检查是否存在待发送数据帧。 */
	for (i = 0; i < 4; ++i)
		pending |= atbm_queue_get_xmit_timestamp(
				&hw_priv->tx_queue[i],
				&timestamp, ATBM_WIFI_ALL_IFS,
				0xffffffff);
	/* 仅命令在 pipe 中，允许直接返回。 */
	if (!pending)
		return true;

	prev_bufs_used = hw_priv->hw_bufs_used;

	/* 分段等待：只有“无进展”才累计超时。 */
	while (total_elapsed < WSM_CMD_FLUSH_TIMEOUT) {
		timeout = WSM_CMD_FLUSH_STEP;
		if (atbm_wait_event_timeout_stay_awake(hw_priv,
				hw_priv->bh_evt_wq,
				!(hw_priv->hw_bufs_used),
				timeout, true) > 0) {
			return true;
		}

		if (!(hw_priv->hw_bufs_used))
			return true;

		if (atbm_bh_is_term(hw_priv) || hw_priv->bh_error)
			return false;

		curr_bufs_used = hw_priv->hw_bufs_used;
		if (curr_bufs_used < prev_bufs_used) {
			atbm_printk_warn("%s: hw_bufs_used %d -> %d, TX still progressing, keep timeout\n",
				__func__, prev_bufs_used, curr_bufs_used);
			/* 有进展：不重置总超时，不增加超时，继续等待。 */
		} else {
			/* 无进展：累计本轮等待时长。 */
			total_elapsed += WSM_CMD_FLUSH_STEP;
			atbm_printk_err("%s: hw_bufs_used=%d no progress, elapsed %lu/%lu ms\n",
				__func__, curr_bufs_used,
				(unsigned long)jiffies_to_msecs(total_elapsed),
				(unsigned long)jiffies_to_msecs((unsigned long)WSM_CMD_FLUSH_TIMEOUT));
		}
		prev_bufs_used = curr_bufs_used;
	}

	/* 超时：抓取一份 pending 快照用于日志。 */
	pending = false;
	for (i = 0; i < 4; ++i)
		pending |= atbm_queue_get_xmit_timestamp(
				&hw_priv->tx_queue[i],
				&timestamp, ATBM_WIFI_ALL_IFS,
				0xffffffff);

	atbm_printk_err("<WARNING hw_bufs_use=%d,pending %x,but wait Timeout!!!!!!\n",
		hw_priv->hw_bufs_used, pending);
	atbm_printk_err("%s: TX flush timeout! hw_bufs_used=%d hw_noconfirm_tx=%d total=%lu ms\n",
		__func__, hw_priv->hw_bufs_used, hw_priv->hw_noconfirm_tx,
		(unsigned long)jiffies_to_msecs(total_elapsed));
	WARN_ON(1);
	atbm_bh_halt(hw_priv);
	return false;
}

bool wsm_vif_flush_tx(struct atbm_vif *priv)
{
	struct atbm_common *hw_priv = priv->hw_priv;
	unsigned long timestamp = jiffies;
	long timeout;
	int i;
	int if_id = priv->if_id;
	/* Flush must be called with TX lock held. */
	//BUG_ON(!atomic_read(&hw_priv->tx_lock));
	if(!atomic_read(&hw_priv->tx_lock)){
		atbm_printk_err("%s %d ,ERROR !!! atomic_read(&hw_priv->tx_lock) is NULL\n",__func__,__LINE__);
		WARN_ON(1);
		return false;
	}

	/* First check if we really need to do something.
	 * It is safe to use unprotected access, as hw_bufs_used
	 * can only decrements. */
	if (!hw_priv->hw_bufs_used_vif[priv->if_id])
		return true;
	if (hw_priv->bh_error) {
		/* In case of failure do not wait for magic. */
		wsm_printk(KERN_ERR "[WSM] Fatal error occured, "
				"will not flush TX.\n");
		return false;
	} else {
		/* Get a timestamp of "oldest" frame */
		for (i = 0; i < 4; ++i)
			atbm_queue_get_xmit_timestamp(
					&hw_priv->tx_queue[i],
					&timestamp, if_id,
					0xffffffff);
		/* It is allowed to lock TX with only a command in the pipe. */
		if (!hw_priv->hw_bufs_used_vif[if_id])
			return true;

		timeout =WSM_CMD_FLUSH_TIMEOUT ;
		if (timeout < 0 || atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq,
				!hw_priv->hw_bufs_used_vif[if_id],
				timeout,true) <= 0) {

			atbm_printk_err("%s:++  bh_error=1 hw_bufs_used_vif %d,hw_bufs_used %d,timeout %ld\n", __func__,
						hw_priv->hw_bufs_used_vif[priv->if_id],hw_priv->hw_bufs_used,timeout);
			//
			{
				/* Hmmm... Not good. Frame had stuck in firmware. */
//				hw_priv->bh_error = 1;
				atbm_printk_err("%s:  bh_error=1 hw_bufs_used_vif %d,hw_bufs_used %d,timeout %ld\n", __func__,
						hw_priv->hw_bufs_used_vif[priv->if_id],hw_priv->hw_bufs_used,timeout);
				WARN_ON(1);
//				wake_up(&hw_priv->bh_wq);
				atbm_bh_halt(hw_priv);
				return false;
			}
		}
		/* Ok, everything is flushed. */
		return true;
	}
}


void wsm_unlock_tx(struct atbm_common *hw_priv)
{
	int tx_lock;
	if (hw_priv->bh_error
		)
		atbm_printk_err("fatal error occured, unlock is unsafe\n");
	else {
		tx_lock = atomic_sub_return(1, &hw_priv->tx_lock);
		if (tx_lock < 0) {
			atbm_printk_err("%s %d ,ERROR !!! tx_lock < 0\n",__func__,__LINE__);
			WARN_ON(1);
		} else if (tx_lock == 0) {
			atbm_bh_wakeup(hw_priv);
			wsm_printk(KERN_DEBUG "[WSM] TX is unlocked.\n");
		}
	}
}

/* ******************************************************************** */
/* WSM RX								*/

/**
 * @brief 固件异常/断言失败处理函数
 *
 * @details 处理固件异常/断言失败事件。当固件发生断言失败或其他异常时，发送此事件。
 *          此事件包含详细的异常信息，如寄存器状态、文件名、行号等。处理后会触发
 *          `atbm_bh_halt()` 重启固件。
 *
 * **处理流程**:
 * 1. 从 WSM 缓冲区提取异常信息（原因、寄存器状态、文件名、行号等）
 * 2. 打印异常信息（寄存器状态、文件名、行号等）
 * 3. 设置 BH 错误标志：`hw_priv->bh_error = 1`
 * 4. 调用 `atbm_bh_halt()` 停止 BH 线程并重启固件
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`wsm_handle_rx()`）
 * - 可能阻塞: 是（等待固件重启）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param data 异常数据指针（WSM 消息数据部分）
 * @param len 异常数据长度（字节）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 事件 ID: 0x0800 (WSM Exception)
 * @note 此事件表示固件发生严重错误，需要重启固件
 * @note 异常信息包含寄存器状态、文件名、行号等，用于调试
 * @note 处理后会触发固件重启流程
 *
 * @see wsm_handle_rx() - WSM 消息统一处理函数
 * @see atbm_bh_halt() - BH 线程停止和固件重启函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
/**
 * @brief 处理固件异常，解析并打印异常信息
 *
 * 此函数在接收到 WSM Exception 消息（0x0800）时被调用，用于解析固件异常信息
 * 并打印详细的调试信息，包括异常原因、寄存器状态和断言位置。
 *
 * **处理流程**:
 * 1. **保持系统唤醒**（如果启用 PM）: 调用 `atbm_pm_stay_awake()` 保持系统唤醒 3 秒
 * 2. **通知所有 VIF**: 遍历所有虚拟接口，准备通知上层（当前已注释）
 * 3. **解析异常数据**:
 *    - `reason`: 异常原因（32 位）
 *    - `reg[18]`: 寄存器状态数组（R0-R12, SP, LR, PC, CPSR, SPSR）
 *    - `fname[32]`: 断言文件名
 * 4. **打印异常信息**:
 *    - 异常原因
 *    - 断言位置（文件名和行号）
 *    - 所有寄存器值（R0-R12, SP, LR, PC, CPSR, SPSR）
 *    - 文件名的十六进制转储
 *
 * **注意**: 此函数仅用于解析和打印异常信息，实际的错误恢复由调用者
 * 通过 `atbm_bh_halt()` 触发。
 *
 * @param hw_priv 硬件私有数据结构指针
 * @param data 异常数据缓冲区指针（不包含 WSM 头部）
 * @param len 异常数据长度（字节）
 *
 * @return 0 总是返回成功
 *
 * @see atbm_rx_wsm_cmd_bh_cb() - WSM 命令回调函数（调用此函数）
 * @see atbm_bh_halt() - 触发错误恢复函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
int wsm_handle_exception(struct atbm_common *hw_priv, u8 *data, u32 len)
{
	struct atbm_vif *priv = NULL;
	struct wsm_buf buf;
	u32 reason;
	u32 reg[18];
	char fname[32];
	int i;
	int if_id = 0;

#ifdef CONFIG_PM

	/* Send the event upwards on the FW exception */
	atbm_pm_stay_awake(&hw_priv->pm_state, 3*HZ);

#endif

	atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
	atbm_for_each_vif_safe(hw_priv, priv, if_id) {
		if (!priv)
			continue;
//		ieee80211_driver_hang_notify(priv->vif, GFP_KERNEL);
	}
	atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);

	buf.begin = buf.data = data;
	buf.end = &buf.begin[len];

	reason = WSM_GET32(&buf);
	atbm_printk_always("wsm_handle_exception :reason[%d] \n ",reason);
	for (i = 0; i < ARRAY_SIZE(reg); ++i)
		reg[i] = WSM_GET32(&buf);
	WSM_GET(&buf, fname, sizeof(fname));


	atbm_printk_always("Firmware assert at %d,%s, line %d\n",
			(int)sizeof(fname), fname, (int)reg[1]);

	for (i = 0; i < 12; i += 4)
		atbm_printk_always("R%d: 0x%.8X, R%d: 0x%.8X, R%d: 0x%.8X, R%d: 0x%.8X,\n",
			i + 0, reg[i + 0], i + 1, reg[i + 1],
			i + 2, reg[i + 2], i + 3, reg[i + 3]);
	atbm_printk_always("R12: 0x%.8X, SP: 0x%.8X, LR: 0x%.8X, PC: 0x%.8X,\n",
		reg[i + 0], reg[i + 1], reg[i + 2], reg[i + 3]);
	i += 4;
	atbm_printk_always("CPSR: 0x%.8X, SPSR: 0x%.8X\n",
		reg[i + 0], reg[i + 1]);

	print_hex_dump_bytes("R1: ", DUMP_PREFIX_NONE,
		fname, sizeof(fname));

	atbm_wifi_run_status_set(1);
	return 0;

underflow:
	atbm_printk_always("Firmware exception.\n");
	print_hex_dump_bytes("Exception: ", DUMP_PREFIX_NONE,
		data, len);
	atbm_wifi_run_status_set(1);
	return -EINVAL;
}
#if 0
static int wsm_test_confirm(struct atbm_common *hw_priv,
				struct wsm_buf *buf)
{
	int ret = 0;
	int count;

	count =WSM_GET32(buf);
	ret = wsm_release_tx_buffer(hw_priv, count-1);
	//printk("count:%d,hw_bufs_used:%d\n",count,hw_priv->hw_bufs_used);
	return ret;

underflow:
	WARN_ON(1);
	return -EINVAL;
}
#endif
extern int atbm_rx_cnt;
/**
 * @brief WSM 消息统一处理函数
 *
 * @details 统一处理所有从固件接收的 WSM 消息，包括命令响应、事件指示和 TX 确认。
 *          这是 WSM 消息处理的核心函数，根据消息 ID 分发到不同的处理函数。
 *
 * **处理流程**:
 * 1. **提取接口/链路 ID**: 从 `id` 中提取 `interface_link_id = (id >> 6) & 0x0F`
 * 2. **清除链路 ID**: 从 `id` 中清除链路 ID 位，得到纯消息 ID
 * 3. **初始化 WSM 缓冲区**: 设置 `wsm_buf` 的 begin、data、end 指针
 * 4. **分类处理**:
 *    - **TX 确认** (`WSM_TX_REQ_ID = 0x0404`): 调用 `wsm_tx_confirm()`
 *    - **命令响应** (`id & WSM_CNF_BASE`): 根据 ID 调用相应的 `*_confirm()` 函数
 *      - 从 `wsm_cmd` 中获取等待的 arg 和 cmd
 *      - 调用对应的 confirm 函数处理响应
 *      - 唤醒 `wsm_cmd_wq` 等待队列
 *    - **事件指示** (`id & WSM_IND_BASE`): 根据 ID 调用相应的 `*_indication()` 函数
 *      - `WSM_STARTUP_IND_ID (0x0801)`: `wsm_startup_indication()`
 *      - `WSM_RECEIVE_INDICATION_ID (0x0804)`: `wsm_receive_indication()`
 *      - `WSM_EVENT_INDICATION_ID (0x0805)`: `wsm_event_indication()`
 *      - `WSM_SCAN_COMPLETE_IND_ID (0x0806)`: `wsm_scan_complete_indication()`
 *      - `WSM_SET_PM_MODE_CMPL_IND_ID (0x0809)`: `wsm_set_pm_indication()`
 *      - `WSM_FIND_CMPL_IND_ID (0x080B)`: `wsm_find_complete_indication()`
 *      - `WSM_SUSP_RESUME_TX_IND_ID (0x080C)`: `wsm_suspend_resume_indication()`
 *      - `WSM_DEBUG_IND_ID (0x080E)`: `wsm_debug_indication()`
 *      - `WSM_DEBUG_PRINT_IND_ID (0x0810)`: `wsm_debug_print_indication()`
 *      - `WSM_BLE_IND_ID (0x0821)`: `wsm_ble_indication()`
 *      - `WSM Exception (0x0800)`: `wsm_handle_exception()`
 *
 * **线程上下文**:
 * - 调用上下文: WSM 消息接收流程（`atbm_rx_directly()` -> `wsm_handle_rx()`）
 * - 可能阻塞: 否（立即处理，但某些处理函数可能阻塞）
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param id WSM 消息 ID（包含链路 ID，需要清除）
 * @param wsm 指向 wsm_hdr 结构体的指针，表示 WSM 消息头部
 * @param skb_p 指向 sk_buff 指针的指针，用于接收数据包（某些事件需要）
 *
 * @return 0 成功，负数表示错误
 *
 * @note 此函数是 WSM 消息处理的统一入口
 * @note 命令响应会唤醒等待队列，事件指示会调用回调函数
 * @note 消息 ID 编码规则：
 *       - 命令请求: 0x0000 - 0x003F
 *       - 命令响应: 0x0400 - 0x043F
 *       - 事件指示: 0x0800 - 0x083F
 *
 * @see atbm_rx_directly() - RX 直接处理函数
 * @see wsm_cmd_send() - WSM 命令发送函数
 * @see doc/WSM命令和事件说明.md - WSM 命令和事件详细说明
 */
int wsm_handle_rx(struct atbm_common *hw_priv, int id,
		  struct wsm_hdr *wsm, struct sk_buff **skb_p)
{
	struct wsm_buf wsm_buf;
#ifdef MCAST_FWDING
	struct atbm_vif *priv = NULL;
	int i = 0;
#endif
	int interface_link_id = (id >> 6) & 0x0F;
	int ret = 0;
	/* Strip link id. */
	id &= ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);

	wsm_buf.begin = (u8 *)&wsm[0];
	wsm_buf.data = (u8 *)&wsm[1];
	wsm_buf.end = &wsm_buf.begin[__le32_to_cpu(wsm->len)];

	wsm_printk("[WSM][vid=%d] <<< 0x%.4X (%d)\n",interface_link_id, id,
			wsm_buf.end - wsm_buf.begin);
//	frame_hexdump(__func__,(u32*)wsm,32);
	if (id == WSM_TX_REQ_ID) {
		ret = wsm_tx_confirm(hw_priv, &wsm_buf, interface_link_id);
#ifdef MCAST_FWDING
	} else if (id == WSM_GIVE_BUFFER_REQ_ID) {
		ret = wsm_give_buffer_confirm(hw_priv, &wsm_buf);
#endif
	}
	else if (id == WSM_FIRMWARE_CHECK_CONFIRM_ID) {
		//ret = wsm_multi_tx_confirm(hw_priv, &wsm_buf,
		//			   interface_link_id);
		atbm_printk_bus("WSM_FIRMWARE_CHECK_CONFIRM_ID \n");

	}
	else if (id == WSM_LEGACY_MULTI_TX_CNF_ID) {
		ret = wsm_multi_tx_confirm(hw_priv, &wsm_buf,
					   interface_link_id);
	}
	else if (id & WSM_CNF_BASE) {
		void *wsm_arg;
		u16 wsm_cmd;

		/* Do not trust FW too much. Protection against repeated
		 * response and race condition removal (see above). */
		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		wsm_arg = hw_priv->wsm_cmd.arg;
		wsm_cmd = hw_priv->wsm_cmd.cmd &
				~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);
		hw_priv->wsm_cmd.last_send_cmd=hw_priv->wsm_cmd.cmd = 0xFFFF;

		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		if (WARN_ON((id & ~WSM_CNF_BASE) != wsm_cmd)) {
			/* Note that any non-zero is a fatal retcode. */
			atbm_printk_err("WSM response id 0x%.4X does not "
				"match sent command 0x%.4X.\n",
				id & ~WSM_CNF_BASE, wsm_cmd);
			ret = -EINVAL;
			goto out;
		}
		switch (id) {

		case 0x0400:
			if (likely(wsm_arg))
				ret = wsm_read_shmem_confirm(hw_priv,
									wsm_arg,
									&wsm_buf);
			break;
		case 0x0401:
			if (likely(wsm_arg))
				ret = wsm_write_shmem_confirm(hw_priv,
									wsm_arg,
									&wsm_buf);
			break;
		case WSM_GENERIC_RESP_ID:
			if (likely(wsm_arg))
				ret = wsm_generic_req_confirm(hw_priv, wsm_arg, &wsm_buf);
			break;
		case WSM_CONFIGURATION_RESP_ID:
			/* Note that wsm_arg can be NULL in case of timeout in
			 * wsm_cmd_send(). */
			if (likely(wsm_arg))
				ret = wsm_configuration_confirm(hw_priv,
								wsm_arg,
								&wsm_buf);
			break;
		case WSM_READ_MIB_RESP_ID:
			if (likely(wsm_arg))
				ret = wsm_read_mib_confirm(hw_priv, wsm_arg,
								&wsm_buf);
			break;
		case WSM_WRITE_MIB_RESP_ID:
			if (likely(wsm_arg))
				ret = wsm_write_mib_confirm(hw_priv, wsm_arg,
							    &wsm_buf,
							    interface_link_id);
			break;
		case WSM_JOIN_RESP_ID:
			if (likely(wsm_arg))
				ret = wsm_join_confirm(hw_priv, wsm_arg,
						       &wsm_buf);
			break;
		case WSM_HI_EFUSE_CHANGE_DATA_CNF_ID:
				ret = wsm_efuse_change_data_confirm(hw_priv, &wsm_buf);
			break;
#ifdef MCAST_FWDING
		case WSM_REQUEST_BUFFER_REQ_CNF_ID: /* req buffer cfm*/
			if (likely(wsm_arg)){
				atbm_for_each_vif(hw_priv, priv, i) {
					if (priv && (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP))
						ret = wsm_request_buffer_confirm(priv,
								wsm_arg, &wsm_buf);
				}
			}
			break;
#endif
		case WSM_STOP_SCAN_RESP_ID: /* stop-scan */
			{
				wsm_stop_scan_confirm(hw_priv, wsm_arg, &wsm_buf);
				break;
			}
		case WSM_START_SCAN_RESP_ID: /* start-scan */
			//must be no break here!!!!!!!!!!!!!
#ifdef CONFIG_ATBM_SUPPORT_CSA
		case WSM_CSA_RESP_ID:
		case WSM_CSA_RESP_CONCURRENT_ID:
#endif
		case WSM_SET_CHANTYPE_RESP_ID:
		case WSM_RESET_RESP_ID: /* wsm_reset */
		case WSM_ADD_KEY_RESP_ID: /* add_key */
		case WSM_REMOVE_KEY_RESP_ID: /* remove_key */
		case WSM_SET_PM_RESP_ID: /* wsm_set_pm */
		case WSM_SET_BSS_PARAMS_RESP_ID: /* set_bss_params */
		case WSM_QUEUE_PARAMS_RESP_ID: /* set_tx_queue_params */
		case WSM_EDCA_PARAMS_RESP_ID: /* set_edca_params */
		case WSM_SWITCH_CHANNEL_RESP_ID: /* switch_channel */
		case WSM_START_RESP_ID: /* start */
		case WSM_BEACON_TRANSMIT_RESP_ID: /* beacon_transmit */
		//case WSM_START_FIND_RESP_ID: /* start_find */
		case WSM_STOP_FIND_RESP_ID: /* stop_find */
		case WSM_UPDATE_IE_RESP_ID: /* update_ie */
		case WSM_MAP_LINK_RESP_ID: /* map_link */
		case WSM_RX_BA_SESSION_RESP_ID:
#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
		case WSM_BLE_MSG_RESP_ID:
#endif
			WARN_ON(wsm_arg != NULL);
			ret = wsm_generic_confirm(hw_priv, wsm_arg, &wsm_buf);
			if (ret)
				atbm_printk_warn("wsm_generic_confirm "
					"failed for request 0x%.4X.\n",
					id & ~0x0400);
			break;
		default:
			atbm_printk_err("%s %d ,ERROR !!! id is %x\n",__func__,__LINE__,id);

			ret = -1;
			goto out ;
		}

		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		hw_priv->wsm_cmd.ret = ret;
		hw_priv->wsm_cmd.done = 1;
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		ret = 0; /* Error response from device should ne stop BH. */

		wake_up(&hw_priv->wsm_cmd_wq);
	} else if (id & WSM_IND_BASE) {
		switch (id) {
		case WSM_DEBUG_PRINT_IND_ID:
			ret = wsm_debug_print_indication(hw_priv, &wsm_buf);
			break;
		case WSM_STARTUP_IND_ID:
			ret = wsm_startup_indication(hw_priv, &wsm_buf);
			break;
		case WSM_RECEIVE_INDICATION_ID:
			ret = wsm_receive_indication(hw_priv, interface_link_id,
					&wsm_buf, skb_p);
			break;
		case WSM_EVENT_INDICATION_ID:
			ret = wsm_event_indication(hw_priv, &wsm_buf,
					interface_link_id);
			break;
		case WSM_SWITCH_CHANNLE_IND_ID:
	//		ret = wsm_channel_switch_indication(hw_priv, &wsm_buf);
			break;
		case WSM_SET_PM_MODE_CMPL_IND_ID:
			ret = wsm_set_pm_indication(hw_priv, &wsm_buf);
			break;
		case WSM_SCAN_COMPLETE_IND_ID:
			ret = wsm_scan_complete_indication(hw_priv, &wsm_buf);
			break;
		case WSM_FIND_CMPL_IND_ID:
			ret = wsm_find_complete_indication(hw_priv, &wsm_buf);
			break;
		case WSM_SUSP_RESUME_TX_IND_ID:
			ret = wsm_suspend_resume_indication(hw_priv,
					interface_link_id, &wsm_buf);
			break;
		case WSM_DEBUG_IND_ID:
			ret = wsm_debug_indication(hw_priv, &wsm_buf);
			break;
		case WSM_GIT_VER_IND_ID:
			ret = wsm_get_git_ver(hw_priv, &wsm_buf);
			break;
		case WSM_TXFAIL_ID:
			ret = wsm_txfail_indication(hw_priv, &wsm_buf);
			break;
#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
		case WSM_BLE_IND_ID:
			ret = wsm_ble_indication(hw_priv, &wsm_buf, interface_link_id);
			break;
#endif
#ifdef CONFIG_ATBM_SUPPORT_CSI
		case WSM_HI_CSI_IND_ID:
			ret = wsm_csi_indication(hw_priv, &wsm_buf);
			break;
#endif
		default:
			//STUB();
			break;
		}
	} else {
		atbm_printk_err("%s:id(%x)\n",__func__,id);
		WARN_ON(1);
		ret = -EINVAL;
	}
out:
    if(ret){
        print_hex_dump_bytes("wsm err-->",DUMP_PREFIX_NONE,wsm,wsm->len);
    }
	return ret;
}
/**
 * @brief 802.11 帧构建函数
 *
 * @details 构建 802.11 帧，将 mac80211 层的数据转换为 802.11 格式。
 *          此函数调用 mac80211 层的帧构建函数，将数据包转换为 802.11 帧格式。
 *
 * **处理流程**:
 * 1. **初始化构建结构** (ieee80211_build_frame):
 *    - vif: VIF 指针（wsm_encap->priv->vif）
 *    - hw_key: 硬件密钥指针（初始化为 NULL）
 *    - skb: 网络数据包指针（wsm_encap->skb）
 *    - xmit_buff: 发送缓冲区指针（wsm_encap->data + sizeof(struct wsm_tx)）
 *    - buff_len: 缓冲区长度（wsm_encap->buff_len - sizeof(struct wsm_tx)）
 *    - sta: STA 指针（从 wsm_encap->priv->linked_sta[wsm_encap->txpriv->raw_link_id] 获取）
 *
 * 2. **设置 STA 指针**:
 *    - 设置 info->control.sta = sta（用于后续处理）
 *
 * 3. **构建 802.11 帧**:
 *    - 调用 ieee80211_build_80211_frame(&build) 构建 802.11 帧
 *    - 返回构建的帧长度（wsm_encap->len）
 *
 * 4. **保存硬件密钥**:
 *    - 设置 wsm_encap->hw_key = build.hw_key（用于后续加密处理）
 *
 * **线程上下文**:
 * - 调用上下文: 后台线程或软中断上下文
 * - 无线程切换: 在当前上下文完成
 *
 * @param wsm_encap 指向 wsm_tx_encap 结构体的指针，包含发送封装信息
 *                  - wsm_encap->priv: VIF 私有数据指针
 *                  - wsm_encap->skb: 网络数据包指针
 *                  - wsm_encap->data: 发送缓冲区指针
 *                  - wsm_encap->buff_len: 缓冲区长度
 *                  - wsm_encap->txpriv: 发送私有信息指针
 *                  - wsm_encap->len: 构建的帧长度（输出）
 *                  - wsm_encap->hw_key: 硬件密钥指针（输出）
 *
 * @note 此函数由 wsm_handle_tx_data() 调用，用于构建 802.11 帧
 * @note 构建的 802.11 帧存储在 wsm_encap->data + sizeof(struct wsm_tx) 位置
 * @note 硬件密钥信息用于后续的加密处理
 *
 * @see wsm_handle_tx_data() - WSM 发送数据处理函数
 * @see ieee80211_build_80211_frame() - mac80211 层帧构建函数
 */
static void wsm_build_80211_frame(struct wsm_tx_encap *wsm_encap)
{
	struct ieee80211_tx_info* info = IEEE80211_SKB_CB(wsm_encap->skb);
    struct ieee80211_build_frame build;

    build.vif    = wsm_encap->priv->vif;
    build.hw_key = NULL;
    build.skb    = wsm_encap->skb;
    build.xmit_buff = wsm_encap->data + sizeof(struct wsm_tx);
    build.buff_len  = wsm_encap->buff_len - sizeof(struct wsm_tx);
    build.sta       = rcu_dereference(wsm_encap->priv->linked_sta[wsm_encap->txpriv->raw_link_id]);

	/*
	*set sta for later use
	*/
	info->control.sta = rcu_dereference(wsm_encap->priv->linked_sta[wsm_encap->txpriv->raw_link_id]);

	wsm_encap->len = ieee80211_build_80211_frame(&build);
    wsm_encap->hw_key = build.hw_key;
}
/**
 * @brief WSM 发送数据处理函数
 *
 * @details 构建 802.11 帧，构建 WSM 头部，构建速率策略，并根据 VIF 模式验证发送合法性。
 *          此函数是 WSM 层发送处理的核心函数，负责将数据包转换为 WSM 格式并验证发送条件。
 *
 * **处理流程**:
 * 1. **验证 WSM 对齐**:
 *    - 检查 wsm 指针是否 4 字节对齐
 *
 * 2. **清空 WSM 结构**:
 *    - 调用 memset(wsm, 0, sizeof(*wsm)) 清空 WSM 结构
 *
 * 3. **构建 802.11 帧**:
 *    - 调用 wsm_build_80211_frame(wsm_encap) 构建 802.11 帧
 *    - 如果构建失败（wsm_encap->len == 0），跳转到 doDrop
 *
 * 4. **构建 WSM 头部**:
 *    - 调用 atbm_build_wsm_hdr(wsm_encap) 构建 WSM 头部
 *
 * 5. **构建速率策略**:
 *    - 调用 atbm_build_rate_policy(wsm_encap) 构建速率策略
 *
 * 6. **验证发送合法性**（根据 VIF 模式）:
 *    - **STA 模式** (NL80211_IFTYPE_STATION):
 *      - 检查 join_status 是否合法
 *      - 处理监听模式、监控模式、P2P 剩余信道等特殊情况
 *    - **AP 模式** (NL80211_IFTYPE_AP):
 *      - 检查 join_status 是否非零
 *      - 检查链路 ID 是否有效
 *    - **IBSS 模式** (NL80211_IFTYPE_ADHOC):
 *      - 检查 join_status 是否为 ATBM_APOLLO_JOIN_STATUS_IBSS
 *    - **监控模式** (NL80211_IFTYPE_MONITOR):
 *      - 检查 join_status 是否为 ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR
 *    - **其他模式**: 跳转到 doDrop
 *
 * 7. **处理发送或丢弃**:
 *    - **doDrop**:
 *      - 从队列移除数据包（atbm_queue_remove()）
 *      - 设置 handled = true
 *    - **doTx**:
 *      - 如果需要 TX 确认（WSM_NEED_TX_CONFIRM）:
 *        - 设置 *wsm_encap->source = wsm_encap->data
 *        - 增加 hw_priv->hw_noconfirm_tx 计数
 *        - 分配 TX 和 VIF 缓冲区（wsm_alloc_tx_and_vif_buffer()）
 *      - 否则:
 *        - 从队列移除数据包（atbm_queue_remove() 或 atbm_queue_requeue()）
 *
 * **返回值**:
 * - true: 数据包已被处理（已发送或已丢弃）
 * - false: 数据包未被处理（需要继续处理）
 *
 * **线程上下文**:
 * - 调用上下文: 后台线程或软中断上下文
 * - 无线程切换: 在当前上下文完成
 *
 * @param wsm_encap 指向 wsm_tx_encap 结构体的指针，包含发送封装信息
 *                  - wsm_encap->priv: VIF 私有数据指针
 *                  - wsm_encap->skb: 网络数据包指针
 *                  - wsm_encap->data: 发送缓冲区指针
 *                  - wsm_encap->queue: 发送队列指针
 *                  - wsm_encap->packetID: 包 ID
 *                  - wsm_encap->source: 源数据指针（用于 TX 确认）
 *
 * @return bool
 *         - true: 数据包已被处理
 *         - false: 数据包未被处理
 *
 * @note 此函数由 wsm_get_tx() 调用，用于处理发送数据
 * @note 如果发送不合法或构建失败，数据包会被丢弃
 * @note TX 确认用于需要硬件返回发送状态的数据包
 *
 * @see wsm_get_tx() - WSM 发送获取函数
 * @see wsm_build_80211_frame() - 802.11 帧构建函数
 * @see atbm_build_wsm_hdr() - WSM 头部构建函数
 * @see atbm_build_rate_policy() - 速率策略构建函数
 * @see wsm_alloc_tx_and_vif_buffer() - 分配 TX 和 VIF 缓冲区函数
 */
static bool wsm_handle_tx_data(struct wsm_tx_encap *wsm_encap)
{
	struct wsm_tx* wsm = (struct wsm_tx*)wsm_encap->data;
	struct atbm_vif *priv = wsm_encap->priv;
	struct atbm_common* hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	struct atbm_txpriv *txpriv = wsm_encap->txpriv;
	struct ieee80211_tx_info* tx_info = IEEE80211_SKB_CB(wsm_encap->skb);
	bool handled = false;
	enum
	{
		doDrop,
		doTx,
	} action = doTx;

#if __SIZEOF_POINTER__  == 8
	BUG_ON((u64)wsm % 4);
#else
	BUG_ON((u32)wsm % 4);
#endif
	memset(wsm, 0, sizeof(*wsm));
	wsm_build_80211_frame(wsm_encap);

	if (unlikely(wsm_encap->len == 0)) {
		atbm_printk_err("%s:build 80211 err\n", __func__);
		action = doDrop;
	}else {
		/*
		*build wsm hdr
		*/
		atbm_build_wsm_hdr(wsm_encap);
		/*
		*build rate policy
		*/
		atbm_build_rate_policy(wsm_encap);

		switch (wsm_encap->priv->mode) {
		case NL80211_IFTYPE_STATION:
#ifdef CONFIG_ATBM_STA_LISTEN
			if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_STA_LISTEN) {
				txpriv->offchannel_if_id = ATBM_WIFI_GENERIC_IF_ID;
			}
			else
#endif
			if (unlikely(priv->join_status <= ATBM_APOLLO_JOIN_STATUS_MONITOR)) {
#ifdef CONFIG_ATBM_SUPPORT_P2P
				if ((atomic_read(&hw_priv->remain_on_channel) || (hw_priv->roc_if_id != -1)) &&
					(hw_priv->roc_if_id == priv->if_id) &&
					priv->join_status <= ATBM_APOLLO_JOIN_STATUS_MONITOR) {

					txpriv->offchannel_if_id = ATBM_WIFI_GENERIC_IF_ID;
					atbm_printk_mgmt("%s:remain_on_channel tx\n", __func__);
				}
				else
#endif
				{
					/*
					*the current priv is not joined and in listenning mode,so we dont kown
					*the channel.
					*/
					atbm_printk_err("drop\n");
					action = doDrop;
				}

			}
			break;
		case NL80211_IFTYPE_AP:
			if (unlikely(!priv->join_status))
				action = doDrop;
			else if (unlikely(!(BIT(txpriv->raw_link_id) &
				(BIT(0) | priv->link_id_map)))) {
				atbm_printk_warn("A frame with expired link id "
					"is dropped.\n");
				action = doDrop;
			}
			break;
#ifdef CONFIG_ATBM_SUPPORT_IBSS
		case NL80211_IFTYPE_ADHOC:
			if (priv->join_status != ATBM_APOLLO_JOIN_STATUS_IBSS)
				action = doDrop;
			break;
#endif
		case NL80211_IFTYPE_MESH_POINT:
			//STUB();
		case NL80211_IFTYPE_MONITOR:
			if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR) {
				txpriv->offchannel_if_id = ATBM_WIFI_GENERIC_IF_ID;
				action = doTx;
				break;
			}
			atbm_fallthrough;
		default:
			action = doDrop;
			break;
		}

	}

	*wsm_encap->source = NULL;

	switch (action) {
	case doDrop:
	{
#ifdef CONFIG_ATBM_NETDEV_STATS_SYNC
		struct net_device *ndev;
		if (priv && priv->vif) {
			ndev = vif_to_sdata(priv->vif)->dev;
			if (ndev)
				ndev->stats.tx_dropped++;
		}
#endif /* CONFIG_ATBM_NETDEV_STATS_SYNC */
		/* See detailed description of "join" below.
		 * We are dropping everything except AUTH in non-joined mode. */
		atbm_printk_err( "[WSM] Drop frame\n");
		BUG_ON(atbm_queue_remove(wsm_encap->queue,
			__le32_to_cpu(wsm_encap->packetID)));
		handled = true;
	}
	break;
	case doTx:
	{
		atbm_printk_debug("[WSM] Tx frame\n");
		if (wsm->htTxParameters & __cpu_to_le32(WSM_NEED_TX_CONFIRM)){
			*wsm_encap->source = wsm_encap->data;
			hw_priv->hw_noconfirm_tx++;
			wsm_alloc_tx_and_vif_buffer(hw_priv,priv->if_id);
		}else {
#ifdef CONFIG_ATBM_SUPPORT_TSO
			if(tx_info->requeue == 0){
				BUG_ON(atbm_queue_remove(wsm_encap->queue,
					__le32_to_cpu(wsm_encap->packetID)));
			}else {
				WARN_ON(atbm_queue_requeue(wsm_encap->queue,
						wsm_encap->packetID, true));
			}
#else //CONFIG_ATBM_SUPPORT_TSO
			WARN_ON(atbm_queue_remove(wsm_encap->queue,
					wsm_encap->packetID));
#endif//CONFIG_ATBM_SUPPORT_TSO
		}
	}
	break;
	}
	return handled;
}

static int atbm_get_prio_queue(struct atbm_vif *priv,
				 u32 link_id_map, int *total)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	static u32 urgent;
	struct wsm_edca_queue_params *edca;
	unsigned score, best = -1;
	int winner = -1;
	int queued;
	int i;
	urgent = BIT(atbm_dtim_virtual_linkid()) | BIT(atbm_uapsd_virtual_linkid());

	/* search for a winner using edca params */
	for (i = 0; i < 4; ++i) {
		queued = atbm_queue_get_num_queued(priv,
				&hw_priv->tx_queue[i],
				link_id_map);
		if (!queued)
			continue;
		*total += queued;
		edca = &priv->edca.params[i];

		score = ((edca->aifns + edca->cwMin) << 16) +
				(edca->cwMax - edca->cwMin) *
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,1,0))
				(get_random_u32() & 0xFFFF);
#else
				(prandom_u32() & 0xFFFF);
#endif

		//score = ((edca->aifns) << 8) +
		//		((1<<edca->cwMin) &random32());
//#define EDCA_QUEUE_FIX
#ifdef EDCA_QUEUE_FIX
		if(((hw_priv->wsm_caps.numInpChBufs -hw_priv->hw_bufs_used) < (hw_priv->wsm_caps.numInpChBufs /2))
			&&	(hw_priv->tx_queue[i].num_pending_vif[priv->if_id] <= (hw_priv->wsm_caps.numInpChBufs /8))){
		//	printk("decl score queue[%d] \n",i);

		//printk("queuePending :[VO]<%d>[Vi]<%d>[BE]<%d>[BK]<%d> \n",
		//	 hw_priv->tx_queue[0].num_pending,
		//	 hw_priv->tx_queue[1].num_pending,
		//	 hw_priv->tx_queue[2].num_pending,
		//   	 hw_priv->tx_queue[3].num_pending);
			score = score>>2;
		}
#endif /*add by wp*/
		if (score < best && (winner < 0 || i != 3)) {
			best = score;
			winner = i;
		}
	}

	/* override winner if bursting */
	if (winner >= 0 && hw_priv->tx_burst_idx >= 0 &&
			winner != hw_priv->tx_burst_idx &&
			!atbm_queue_get_num_queued(priv,
				&hw_priv->tx_queue[winner],
				link_id_map & urgent) &&
			atbm_queue_get_num_queued(priv,
				&hw_priv->tx_queue[hw_priv->tx_burst_idx],
				link_id_map))
		winner = hw_priv->tx_burst_idx;

	return winner;
}

static int wsm_get_tx_queue_and_mask(struct wsm_tx_encap *wsm_encap)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(wsm_encap->priv);
	int idx;
	u32 tx_allowed_mask;
	int total = 0;

	/* Search for a queue with multicast frames buffered */
	if (wsm_encap->priv->tx_multicast) {
		tx_allowed_mask = BIT(atbm_dtim_virtual_linkid());
		idx = atbm_get_prio_queue(wsm_encap->priv,
				tx_allowed_mask, &total);
		if (idx >= 0) {
			wsm_encap->more = total > 1;
			goto found;
		}
	}

	/* Search for unicast traffic */
	tx_allowed_mask = ~wsm_encap->priv->sta_asleep_mask;
	tx_allowed_mask |= BIT(atbm_uapsd_virtual_linkid());
	if (wsm_encap->priv->sta_asleep_mask) {
		tx_allowed_mask |= wsm_encap->priv->pspoll_mask;
		tx_allowed_mask &= ~BIT(atbm_dtim_virtual_linkid());
	} else {
		tx_allowed_mask |= BIT(atbm_dtim_virtual_linkid());
	}
	idx = atbm_get_prio_queue(wsm_encap->priv,
			tx_allowed_mask, &total);
	if (idx < 0)
		return -ENOENT;

found:
	wsm_encap->queue = &hw_priv->tx_queue[idx];
	wsm_encap->tx_allowed_mask = tx_allowed_mask;
	return 0;
}

/**
 * @brief WSM 发送获取函数
 *
 * @details 从发送队列获取数据包，构建 WSM 封装，并调用 wsm_handle_tx_data() 处理。
 *          此函数遍历所有 VIF，查找有数据待发送的 VIF，并从队列中获取数据包进行处理。
 *
 * **处理流程**:
 * 1. **遍历 VIF 列表**:
 *    - 加锁 hw_priv->vif_list_lock
 *    - 遍历所有 VIF，查找有数据待发送的 VIF
 *
 * 2. **验证 VIF 状态**:
 *    - 检查 VIF 是否启用（atomic_read(&priv->enabled) == 0）
 *
 * 3. **获取发送队列**:
 *    - 加锁 priv->ps_state_lock
 *    - 调用 wsm_get_tx_queue_and_mask() 获取发送队列和允许发送的链路掩码
 *    - 处理组播缓冲状态
 *    - 解锁 priv->ps_state_lock
 *
 * 4. **从队列获取数据包**:
 *    - 调用 atbm_queue_get() 从队列获取 skb 和 txpriv
 *    - 如果队列为空，继续下一个 VIF
 *
 * 5. **初始化 WSM 封装**:
 *    - 设置 wsm_encap.data = encap->data
 *    - 设置 wsm_encap.source = &encap->source
 *
 * 6. **处理发送数据**:
 *    - 调用 wsm_handle_tx_data(&wsm_encap) 处理发送数据
 *    - 如果处理成功，继续下一个 VIF
 *
 * 7. **设置接口 ID**:
 *    - 从 WSM 头部清除接口 ID 字段
 *    - 根据 offchannel_if_id 或 priv->if_id 设置接口 ID
 *
 * 8. **处理 MoreData 标志**:
 *    - 如果 wsm_encap.more == true，设置 802.11 帧头部的 MoreData 标志
 *
 * 9. **计算发送长度**:
 *    - 从 WSM 头部获取发送长度（encap->tx_len = __le16_to_cpu(wsm->hdr.len)）
 *
 * 10. **处理突发发送**:
 *     - 如果 EDCA 参数中设置了 txOpLimit，允许突发发送
 *     - 计算突发大小（encap->burst）
 *     - 记录突发队列索引（hw_priv->tx_burst_idx）
 *
 * **线程上下文**:
 * - 调用上下文: 后台线程或软中断上下文
 * - 无线程切换: 在当前上下文完成
 *
 * @param hw_priv 指向 atbm_common 结构体的指针，包含硬件私有数据
 * @param encap 指向 hif_tx_encap 结构体的指针，包含 HIF 发送封装信息
 *              - encap->data: 发送缓冲区指针
 *              - encap->source: 源数据指针（用于 TX 确认）
 *              - encap->tx_len: 发送长度（输出）
 *              - encap->burst: 突发大小（输出）
 *
 * @return int
 *         - 0: 成功获取并处理数据包
 *         - 其他: 错误码
 *
 * @note 此函数由硬件接口发送函数调用，用于从队列获取数据包并处理
 * @note 此函数会遍历所有 VIF，查找有数据待发送的 VIF
 * @note 突发发送用于提高传输效率，特别是在 TXOP 场景下
 *
 * @see wsm_get_tx_queue_and_mask() - 获取发送队列和掩码函数
 * @see atbm_queue_get() - 从队列获取数据包函数
 * @see wsm_handle_tx_data() - WSM 发送数据处理函数
 */
int wsm_get_tx(struct atbm_common *hw_priv, struct hif_tx_encap *encap)
{
	//static int count_my = 0;//xingyanyu
	struct wsm_tx_encap wsm_encap;
	struct wsm_tx* wsm = NULL;
	int queue_num;
	/*
	 * Count was intended as an input for wsm->more flag.
	 * During implementation it was found that wsm->more
	 * is not usable, see details above. It is kept just
	 * in case you would like to try to implement it again.
	 */
	int count = 0;
	int if_pending = 1;

#ifdef CONFIG_ATBM_PERF
	if(atbm_perf_get_tx(encap) == true){
        encap->source = NULL;
        encap->burst  = 1;
        return 1;
    }
#endif

	/* More is used only for broadcasts. */
#ifndef USB_CMD_UES_EP0
	if (hw_priv->wsm_cmd.ptr) {

		spin_lock_bh(&hw_priv->wsm_cmd.lock);

        if(unlikely(encap->buff_len >= hw_priv->wsm_cmd.len)){
		    ++count;
		    memcpy(encap->data, hw_priv->wsm_cmd.ptr, hw_priv->wsm_cmd.len);
		    encap->tx_len = hw_priv->wsm_cmd.len;
		    encap->burst = 1;
		    hw_priv->wsm_cmd.last_send_cmd = hw_priv->wsm_cmd.cmd;
		    if(unlikely(hw_priv->wsm_cmd.cnf == 0)){
		    	encap->source = NULL;
		    	hw_priv->wsm_cmd.ret = 0;
		    	hw_priv->wsm_cmd.done = 1;
		    	hw_priv->wsm_cmd.cmd = 0xFFFF;
		    	hw_priv->wsm_cmd.last_send_cmd = 0xFFFF;
		    	wake_up(&hw_priv->wsm_cmd_wq);
		    }else {
		    	encap->source = hw_priv->wsm_cmd.ptr;
		    	wsm_alloc_tx_buffer(hw_priv);
		    }
		    hw_priv->wsm_cmd.ptr = NULL;
        }else {
            atbm_printk_err("wsm len err(%d)(%d)\n",encap->buff_len,hw_priv->wsm_cmd.len);
        }

		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		return count;
	} else
#endif //USB_CMD_UES_EP0
	{
		memset(&wsm_encap,0,sizeof(wsm_encap));
        wsm_encap.buff_len = encap->buff_len;

		for (;;) {
			int ret;
			struct atbm_vif *priv;
			if (atomic_add_return(0, &hw_priv->tx_lock))
			{
				break;
			}

            if(unlikely(encap->buff_len < sizeof(struct wsm_tx))){
                atbm_printk_err("%s:buff_len too short(%d)\n",__func__,encap->buff_len);
                break;
            }
			/* Keep one buffer reserved for commands. Note
			   that, hw_bufs_used has already been incremented
			   before reaching here. */

			priv = wsm_get_interface_for_tx(hw_priv);
			/* go to next interface ID to select next packet */
			hw_priv->if_id_selected ^= 1;

			/* There might be no interface before add_interface
			 * call */
			if (!priv) {
				if (if_pending) {
					if_pending = 0;
					continue;
				}
				break;
			}
			wsm_encap.priv = priv;
			/* This can be removed probably: atbm_vif will not
			 * be in hw_priv->vif_list (as returned from
			 * wsm_get_interface_for_tx) until it's fully
			 * enabled, so statement above will take case of that*/
			if (
				!atomic_read(&priv->enabled)
				) {
				atbm_priv_vif_list_read_unlock(&priv->vif_lock);
				if (if_pending) {
					if_pending = 0;
					continue;
				}
				break;
			}

			/* TODO:COMBO: Find the next interface for which
			* packet needs to be found */
			spin_lock_bh(&priv->ps_state_lock);
			ret = wsm_get_tx_queue_and_mask(&wsm_encap);
			queue_num = wsm_encap.queue - hw_priv->tx_queue;

			if (priv->buffered_multicasts &&
					(ret || !wsm_encap.more) &&
					(priv->tx_multicast ||
					 !priv->sta_asleep_mask)) {
				priv->buffered_multicasts = false;
				if (priv->tx_multicast) {
					priv->tx_multicast = false;
					atbm_hw_priv_queue_work(hw_priv,
						&priv->multicast_stop_work);
				}
			}

			spin_unlock_bh(&priv->ps_state_lock);

			if (ret) {
				atbm_priv_vif_list_read_unlock(&priv->vif_lock);
				if (if_pending == 1) {
					if_pending = 0;
					continue;
				}
				break;
			}

			if (atbm_queue_get(&wsm_encap)) {
				atbm_priv_vif_list_read_unlock(&priv->vif_lock);
				if_pending = 0;
				continue;
			}

			wsm_encap.data = encap->data;
			wsm_encap.source = &encap->source;

			if (wsm_handle_tx_data(&wsm_encap)) {
				atbm_priv_vif_list_read_unlock(&priv->vif_lock);
				if_pending = 0;
				continue;  /* Handled by WSM */
			}

			wsm = (struct wsm_tx*)encap->data;

			wsm->hdr.id &= __cpu_to_le16(
					~WSM_TX_IF_ID(WSM_TX_IF_ID_MAX));

			if (wsm_encap.txpriv->offchannel_if_id)
				wsm->hdr.id |= cpu_to_le16(
					WSM_TX_IF_ID(wsm_encap.txpriv->offchannel_if_id));
			else
				wsm->hdr.id |= cpu_to_le16(
					WSM_TX_IF_ID(priv->if_id));

			priv->pspoll_mask &= ~BIT(wsm_encap.txpriv->raw_link_id);

			encap->tx_len = __le16_to_cpu(wsm->hdr.len);

			/* allow bursting if txop is set */
			if (priv->edca.params[queue_num].txOpLimit)
				encap->burst = min(encap->burst,
					(int)atbm_queue_get_num_queued(priv,
						wsm_encap.queue, wsm_encap.tx_allowed_mask) + 1);
			else
				encap->burst = 1;

			/* store index of bursting queue */
			if (encap->burst > 1)
				hw_priv->tx_burst_idx = queue_num;
			else
				hw_priv->tx_burst_idx = -1;

			if (wsm_encap.more) {
				struct ieee80211_hdr *hdr =
					(struct ieee80211_hdr *)
					&((u8*)wsm)[sizeof(struct wsm_tx)];
				/* more buffered multicast/broadcast frames
				*  ==> set MoreData flag in IEEE 802.11 header
				*  to inform PS STAs */
				hdr->frame_control |= cpu_to_le16(IEEE80211_FCTL_MOREDATA);
			}
			wsm_printk( "[WSM] >>> 0x%.4X (%d) %p %c\n",
				0x0004, encap->tx_len, encap->data,
				wsm->more ? 'M' : ' ');
			++count;
			atbm_priv_vif_list_read_unlock(&priv->vif_lock);
			break;
		}
	}

	return count;
}

int wsm_txed(struct atbm_common *hw_priv, u8 *data)
{
	if (data == hw_priv->wsm_cmd.ptr) {
		spin_lock_bh(&hw_priv->wsm_cmd.lock);
		hw_priv->wsm_cmd.last_send_cmd = hw_priv->wsm_cmd.cmd;
		hw_priv->wsm_cmd.ptr = NULL;
		spin_unlock_bh(&hw_priv->wsm_cmd.lock);
		return  1;
	}
	return 0;
}

/* ******************************************************************** */
/* WSM buffer*/
#ifdef USB_BUS_BUG
#define MAX_WSM_BUF_LEN (1632)//
#else
#define MAX_WSM_BUF_LEN (528)//
#endif
void wsm_buf_init(struct wsm_buf *buf)
{
	if(buf->begin){
		atbm_printk_err("%s %d ,ERROR !!! buf->begin is used\n",__func__,__LINE__);
		WARN_ON(1);
		return;
	}
	buf->begin = atbm_kmalloc(/*SDIO_BLOCK_SIZE*/ MAX_WSM_BUF_LEN, GFP_KERNEL | GFP_DMA);
	buf->end = buf->begin ? &buf->begin[MAX_WSM_BUF_LEN] : buf->begin;
	wsm_buf_reset(buf);
	//printk("%s hw_priv->wsm_cmd_buf begin 0x%x.data 0x%x \n",__func__,buf->begin,buf->data);

}

void wsm_buf_deinit(struct wsm_buf *buf)
{
	if(buf->begin)
		atbm_kfree(buf->begin);
	buf->begin = buf->data = buf->end = NULL;
}

static void wsm_buf_reset(struct wsm_buf *buf)
{
	if (buf->begin) {
//#ifdef USB_BUS
#ifdef CIPHER_HIF_COMBINED
      buf->data = buf->begin + sizeof(struct wsm_hdr_tx);
      memset(buf->begin + offsetof(struct wsm_hdr_tx, enc_hdr), 0, sizeof(struct hw_enc_hdr));
#else
	  buf->data = &buf->begin[sizeof(struct wsm_hdr_tx)];
#endif
//#else
//		buf->data = &buf->begin[4];
//#endif
		*(u32 *)buf->begin = 0;
	}
	else
		buf->data = buf->begin;
}

static int wsm_buf_reserve(struct wsm_buf *buf, size_t extra_size)
{
	size_t pos = buf->data - buf->begin;
	size_t size = pos + extra_size;

	if (size % (SDIO_BLOCK_SIZE) ) {
		size -= (size % (SDIO_BLOCK_SIZE) );
		size += SDIO_BLOCK_SIZE;
	}

	buf->begin = atbm_krealloc(buf->begin, size, GFP_KERNEL | GFP_DMA);
	if (buf->begin) {
		buf->data = &buf->begin[pos];
		buf->end = &buf->begin[size];
		return 0;
	} else {
		buf->end = buf->data = buf->begin;
		return -ENOMEM;
	}
}

static struct atbm_vif
	*wsm_get_interface_for_tx(struct atbm_common *hw_priv)
{
	struct atbm_vif *priv = NULL;
	int i = hw_priv->if_id_selected;
	struct ieee80211_vif  *i_priv = NULL;
	atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
	i_priv = ATBM_HW_VIF_GET(hw_priv->vif_list[i]);

	if(i_priv)
		priv = ABwifi_get_vif_from_ieee80211(i_priv);

	if(!priv)
		atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);
	/* TODO:COMBO:
	* Find next interface based on TX bitmap announced by the FW
	* Find next interface based on load balancing */

	return priv;
}

static inline int get_interface_id_scanning(struct atbm_common *hw_priv)
{
	//fix passive scan bug
	if (hw_priv->scan.req)
		return hw_priv->scan.if_id;
	else
		return -1;
}

int wsm_read_shmem(struct atbm_common *hw_priv, u32 address, void *buffer,
			size_t buf_size)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 flags = 0;//0x80|0x40;
	struct wsm_shmem_arg_s wsm_shmem_arg = {
		.buf = buffer,
		.buf_size = buf_size,
	};

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, address);
	WSM_PUT16(buf, buf_size);
	WSM_PUT16(buf, flags);
	ret = wsm_cmd_send(hw_priv, buf, &wsm_shmem_arg, 0x0000, WSM_CMD_TIMEOUT,
				0);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#define HI_STATUS_SUCCESS (0)

int wsm_read_shmem_confirm(struct atbm_common *hw_priv,
				struct wsm_shmem_arg_s *arg, struct wsm_buf *buf)
{
	u8 *ret_buf = arg->buf;

	if (WARN_ON(WSM_GET32(buf) != HI_STATUS_SUCCESS))
		return -EINVAL;

	WSM_GET(buf, ret_buf, arg->buf_size);

	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}

int wsm_write_shmem(struct atbm_common *hw_priv, u32 address,size_t size,
						void *buffer)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 flags = 0;//0x80|0x40;
	struct wsm_shmem_arg_s wsm_shmem_arg = {
		.buf = buffer,
		.buf_size = size,
	};

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, address);
	WSM_PUT16(buf, size);
	WSM_PUT16(buf, flags);
	WSM_PUT(buf, buffer, size);

	ret = wsm_cmd_send(hw_priv, buf, &wsm_shmem_arg, 0x0001, WSM_CMD_TIMEOUT,
				0);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}


int wsm_write_shmem_confirm(struct atbm_common *hw_priv,
				struct wsm_shmem_arg_s *arg, struct wsm_buf *buf)
{
	if (WARN_ON(WSM_GET32(buf) != HI_STATUS_SUCCESS))
		return -EINVAL;
	return 0;

underflow:
	WARN_ON(1);
	return -EINVAL;
}
/*
#define WSM_RX_BA_SESSION_REQ_ID 0x0014
#define WSM_RX_BA_SESSION_RESP_ID       0x0414
struct wsm_rx_ba_session{
        u8 mode;
        u8 win_size;
        u8 tid;
        u8 resv;
        u8 TA[6]
        u16 ssn;
        u16 timeout;
        u8 hw_token;
        u8 resv2;
};
*/
int wsm_req_rx_ba_session(struct atbm_common *hw_priv,
                                        struct wsm_rx_ba_session *arg,int if_id)
{
        int ret;
        struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

        wsm_cmd_lock(hw_priv);
        WSM_PUT8(buf,arg->mode);
        WSM_PUT8(buf,arg->win_size);
        WSM_PUT8(buf,arg->tid);
        WSM_PUT8(buf,arg->resv);
        WSM_PUT(buf,arg->TA,6);
        WSM_PUT16(buf,arg->ssn);
        WSM_PUT16(buf,arg->timeout);
        WSM_PUT8(buf,arg->hw_token);
        WSM_PUT8(buf,arg->resv2);

        ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_RX_BA_SESSION_REQ_ID, WSM_CMD_TIMEOUT,
                        if_id);

        wsm_cmd_unlock(hw_priv);
        return ret;

nomem:
        wsm_cmd_unlock(hw_priv);
        return -ENOMEM;
}

#if ATBM_CHAN_POWER_BY_COUNTRY_ON_SWITCH_EN

/* 国家/地区逐信道功率；pwr_01dbm 单位 0.1dBm（200 => 20.0dBm），与 rate 表一致 */
struct atbm_country_chan_pwr_ent {
	u8 band;	/* WSM_PHY_BAND_2_4G / WSM_PHY_BAND_5G */
	u8 channel;
	u16 pwr_01dbm;
};

struct atbm_country_chan_pwr_map {
	char code[2];
	const struct atbm_country_chan_pwr_ent *ents;
	unsigned int n_ents;
};

#define ATBM_CCP_2G(_ch, _dbm) \
	{ WSM_PHY_BAND_2_4G, (_ch), (_dbm) }
#define ATBM_CCP_5G(_ch, _dbm) \
	{ WSM_PHY_BAND_5G, (_ch), (_dbm) }

/* 默认表：CN/US/JP 共用，可按国家拆分并调整 pwr_01dbm */
static const struct atbm_country_chan_pwr_ent atbm_country_chan_pwr_default[] = {
	ATBM_CCP_2G(1, 200), ATBM_CCP_2G(2, 200), ATBM_CCP_2G(3, 200), ATBM_CCP_2G(4, 200),
	ATBM_CCP_2G(5, 200), ATBM_CCP_2G(6, 200), ATBM_CCP_2G(7, 200), ATBM_CCP_2G(8, 200),
	ATBM_CCP_2G(9, 200), ATBM_CCP_2G(10, 200), ATBM_CCP_2G(11, 200), ATBM_CCP_2G(12, 200),
	ATBM_CCP_2G(13, 200), ATBM_CCP_2G(14, 200),
	ATBM_CCP_5G(36, 230), ATBM_CCP_5G(40, 230), ATBM_CCP_5G(44, 230), ATBM_CCP_5G(48, 230),
	ATBM_CCP_5G(52, 230), ATBM_CCP_5G(56, 230), ATBM_CCP_5G(60, 230), ATBM_CCP_5G(64, 230),
	ATBM_CCP_5G(100, 230), ATBM_CCP_5G(104, 230), ATBM_CCP_5G(108, 230), ATBM_CCP_5G(112, 230),
	ATBM_CCP_5G(116, 230), ATBM_CCP_5G(120, 230), ATBM_CCP_5G(124, 230), ATBM_CCP_5G(128, 230),
	ATBM_CCP_5G(132, 230), ATBM_CCP_5G(136, 230), ATBM_CCP_5G(140, 230), ATBM_CCP_5G(144, 230),
	ATBM_CCP_5G(149, 230), ATBM_CCP_5G(153, 230), ATBM_CCP_5G(157, 230), ATBM_CCP_5G(161, 230),
	ATBM_CCP_5G(165, 230),
};

static const struct atbm_country_chan_pwr_map atbm_country_chan_pwr_maps[] = {
	{{'C', 'N'}, atbm_country_chan_pwr_default, ARRAY_SIZE(atbm_country_chan_pwr_default)},
	{{'U', 'S'}, atbm_country_chan_pwr_default, ARRAY_SIZE(atbm_country_chan_pwr_default)},
	{{'J', 'P'}, atbm_country_chan_pwr_default, ARRAY_SIZE(atbm_country_chan_pwr_default)},
};

static const struct atbm_country_chan_pwr_ent *
atbm_country_chan_pwr_find_map(const char country_code[2], unsigned int *n_ents)
{
	unsigned int i;

	if (!country_code || !n_ents)
		return NULL;

	for (i = 0; i < ARRAY_SIZE(atbm_country_chan_pwr_maps); i++) {
		if ((atbm_country_chan_pwr_maps[i].code[0] == country_code[0]) &&
		    (atbm_country_chan_pwr_maps[i].code[1] == country_code[1])) {
			*n_ents = atbm_country_chan_pwr_maps[i].n_ents;
			return atbm_country_chan_pwr_maps[i].ents;
		}
	}

	return NULL;
}

static int atbm_country_chan_power_qdbm(const char country_code[2], u8 channel, u8 band, u8 *qdbm)
{
	const struct atbm_country_chan_pwr_ent *ents;
	unsigned int n = 0;
	unsigned int i;

	if (!country_code || !qdbm)
		return -EINVAL;

	ents = atbm_country_chan_pwr_find_map(country_code, &n);
	if (!ents || n == 0)
		return -ENOENT;

	for (i = 0; i < n; i++) {
		if (ents[i].band == band && ents[i].channel == channel) {
			*qdbm = (u8)((ents[i].pwr_01dbm * 4) / 10);
			return 0;
		}
	}

	return -ENOENT;
}

static int atbm_set_chan_power_by_country_on_switch(struct atbm_common *hw_priv,
						     u8 band, u16 channel_number, int if_id)
{
	struct ieee80211_local *local = NULL;
	struct atbm_chan_max_power_table chan_max_power;
	u8 max_qdbm = 0;
	u8 ch = (u8)channel_number;
	int ret = 0;

	if (!hw_priv || !hw_priv->hw)
		return -EINVAL;

	local = hw_to_local(hw_priv->hw);
	if (!local)
		return -EINVAL;

	/* country code not ready, skip */
	if (((local->country_code[0] == '0') && (local->country_code[1] == '0')) ||
	    ((local->country_code[0] == 0) && (local->country_code[1] == 0)))
		return 0;

	ret = atbm_country_chan_power_qdbm(local->country_code, ch, band, &max_qdbm);
	if (ret)
		return 0;

	memset(&chan_max_power, 0, sizeof(chan_max_power));
	chan_max_power.flag = 1;
	chan_max_power.channel_tbl[0] = ch;
	chan_max_power.max_power_tbl[0] = max_qdbm;

	atbm_printk_always("%s: set chan[%d] max power %u qdbm, country=%c%c\n",
		__func__, (int)channel_number, max_qdbm,
		local->country_code[0], local->country_code[1]);

	ret = wsm_set_max_power_for_specific_channel(hw_priv, &chan_max_power, if_id);
	if (ret) {
		atbm_printk_err("%s: set chan[%d] max power fail(%d), country=%c%c\n",
			__func__, (int)channel_number, ret,
			local->country_code[0], local->country_code[1]);
	}

	return ret;
}
#endif//#if ATBM_CHAN_POWER_BY_COUNTRY_ON_SWITCH_EN

int wsm_set_chantype_func(struct atbm_common *hw_priv,
				    struct wsm_set_chantype *arg,int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	if (unlikely(arg->band > 1))
		return -EINVAL;
	wsm_oper_lock(hw_priv);
	wsm_cmd_lock(hw_priv);
	WSM_PUT8(buf, arg->band);
	WSM_PUT8(buf, arg->flag);
	WSM_PUT16(buf, arg->channelNumber);
	WSM_PUT32(buf, arg->channelType);
	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_SET_CHANTYPE_ID, WSM_CMD_TIMEOUT,
			if_id);
	wsm_cmd_unlock(hw_priv);

#if ATBM_CHAN_POWER_BY_COUNTRY_ON_SWITCH_EN
	if (!ret)
		ret = atbm_set_chan_power_by_country_on_switch(hw_priv, arg->band,
							 arg->channelNumber, if_id);
#endif

	wsm_oper_unlock(hw_priv);

	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	wsm_oper_unlock(hw_priv);
	return -ENOMEM;
}
#if 0
int wsm_test_cmd(struct atbm_common *hw_priv,u8 *buffer,int size)
{
	int ret;
	struct wsm_shmem_arg_s wsm_shmem_arg = {
		.buf = buffer,
		.buf_size = size,
	};
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	wsm_cmd_lock(hw_priv);
	WSM_PUT(buf, buffer, size);
	ret = wsm_cmd_send(hw_priv, buf, &wsm_shmem_arg, 0xe, WSM_CMD_TIMEOUT, 0);
	wsm_cmd_unlock(hw_priv);
	return 0;
nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#endif
/*
	@name: wsm_efuse_change_data_cmd
	@param: arg		efuse data
	@returns:	0,											success
				LMC_STATUS_CODE__EFUSE_VERSION_CHANGE	failed because efuse version change
				LMC_STATUS_CODE__EFUSE_FIRST_WRITE,		failed because efuse by first write
				LMC_STATUS_CODE__EFUSE_PARSE_FAILED,  		failed because efuse data wrong, cannot be parase
				LMC_STATUS_CODE__EFUSE_FULL,				failed because efuse have be writen full

	@description: this function proccesses change efuse data to chip
*/
int wsm_efuse_change_data_cmd(struct atbm_common *hw_priv, const struct efuse_headr *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 cmd = WSM_HI_EFUSE_CHANGE_DATA_REQ_ID;

	wsm_cmd_lock(hw_priv);
/*
	WSM_PUT8(buf, arg->specific);
	WSM_PUT8(buf, arg->version);
	WSM_PUT8(buf, arg->dcxo_trim);
	WSM_PUT8(buf, arg->delta_gain1);
	WSM_PUT8(buf, arg->delta_gain2);
	WSM_PUT8(buf, arg->delta_gain3);
	WSM_PUT8(buf, arg->Tj_room);
	WSM_PUT8(buf, arg->topref_ctrl_bias_res_trim);
	WSM_PUT8(buf, arg->PowerSupplySel);
	WSM_PUT(buf, &arg->mac[0], sizeof(arg->mac));
*/
	WSM_PUT(buf, arg, sizeof(struct efuse_headr));

	ret = wsm_cmd_send(hw_priv, buf, NULL, cmd, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

int wsm_efuse_change_data_confirm(struct atbm_common *hw_priv, struct wsm_buf *buf)
{
	u32 status = 0;
	status = WSM_GET32(buf);
	return status;
underflow:
    WARN_ON(1);
    return -EINVAL;
}


#ifdef CONFIG_ATBM_HE

int wsm_send_obss_color_collision_cfg_cmd(struct atbm_common *hw_priv,int if_id,u8 color,u8 enable)
{
	return 0;
}

#if 0
int wsm_set_muedca_params(struct atbm_common *hw_priv,const struct wsm_edca_params *arg,int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	wsm_cmd_lock(hw_priv);

	/* Implemented according to specification. */

	WSM_PUT(buf, &arg->mu_params[0],sizeof(struct wsm_muedca_queue_params)*4);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_MUEDCA_PARAMS_REQ_ID, WSM_CMD_TIMEOUT, if_id);
	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#endif  //0

#endif //#ifdef CONFIG_ATBM_HE

#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
int wsm_ble_msg_coexist_start(struct atbm_common *hw_priv, const struct wsm_ble_msg_coex_start *arg,
										int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	if (unlikely(arg->ble_id > BLE_MSG_MAX_ID))
		return -EINVAL;

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, arg->status);
	WSM_PUT8(buf, arg->ble_id);
	WSM_PUT8(buf, arg->reserved[0]);
	WSM_PUT8(buf, arg->reserved[1]);
	WSM_PUT8(buf, arg->reserved[2]);
	WSM_PUT32(buf, arg->interval);
	WSM_PUT32(buf, arg->coex_flag);
	WSM_PUT32(buf, arg->scan_win);
	WSM_PUT32(buf, arg->chan_flag);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_BLE_MSG_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

int wsm_ble_msg_coexist_stop(struct atbm_common *hw_priv, const struct wsm_ble_msg *arg,
										int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	if (unlikely(arg->ble_id > BLE_MSG_MAX_ID))
		return -EINVAL;

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, arg->status);
	WSM_PUT8(buf, arg->ble_id);
	WSM_PUT8(buf, arg->reserved[0]);
	WSM_PUT8(buf, arg->reserved[1]);
	WSM_PUT8(buf, arg->reserved[2]);

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_BLE_MSG_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;

}

int wsm_ble_msg_set_adv_data(struct atbm_common *hw_priv, const struct wsm_ble_msg_adv_data *arg,
										int if_id)
{
	int ret, i;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;

	if (unlikely(arg->ble_id > BLE_MSG_MAX_ID))
		return -EINVAL;

	wsm_cmd_lock(hw_priv);

	WSM_PUT32(buf, arg->status);
	WSM_PUT8(buf, arg->ble_id);
	WSM_PUT8(buf, arg->reserved[0]);
	WSM_PUT8(buf, arg->reserved[1]);
	WSM_PUT8(buf, arg->reserved[2]);

	for(i=0; i<6; i++){
		WSM_PUT8(buf, arg->mac[i]);
	}

	WSM_PUT8(buf, arg->adv_data_len);

	for(i=0; i<31; i++){
		WSM_PUT8(buf, arg->adv_data[i]);
	}

	ret = wsm_cmd_send(hw_priv, buf, NULL, WSM_BLE_MSG_REQ_ID, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;

}

int wsm_ble_indication(struct atbm_common *hw_priv, struct wsm_buf *buf, int if_id)
{
	u8 bleId;
	u8 reserved;
	struct wsm_ble_rpt *ble_rpt;

	bleId = WSM_GET8(buf);
	reserved = WSM_GET8(buf);
	reserved = WSM_GET8(buf);
	reserved = WSM_GET8(buf);

	switch(bleId){
		case WSM_BLE_IND_ADV_RPT:
			ble_rpt = (struct wsm_ble_rpt *)buf->data;
			atbm_ioctl_ble_adv_rpt_async(hw_priv->hw,(u8 *)ble_rpt, sizeof(struct wsm_ble_adv_rpt));
			break;
		case WSM_BLE_IND_CONN_RPT:
			ble_rpt = (struct wsm_ble_rpt *)buf->data;
			atbm_ioctl_ble_conn_rpt_async(hw_priv->hw,(u8 *)ble_rpt, sizeof(struct wsm_ble_rpt));
			break;
		default:
			break;
	}

underflow:
	return 0;
}

#endif
#ifdef CONFIG_ATBM_BLE
int wsm_ble_xmit(struct atbm_common *hw_priv,u8 *xmit,size_t len)
{
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	int ret;
	//printk("HI_MSG_ID_BLE_BASE %d\n",len);
	wsm_cmd_lock(hw_priv);
	WSM_PUT(buf,xmit,len);
	ret = wsm_cmd_send(hw_priv,buf,NULL,HI_MSG_ID_BLE_BASE,WSM_CMD_DONOT_CONFIRM_TIMEOUT,3);
	wsm_cmd_unlock(hw_priv);
	return 0;
nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}
#endif

#ifdef CONFIG_ATBM_SUPPORT_CSA

int wsm_csa_req(struct atbm_common *hw_priv, const struct wsm_csa *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 cmd = WSM_CSA_REQ_ID;

	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf, arg->flags);
	WSM_PUT8(buf, arg->csa_mode);
	WSM_PUT8(buf, arg->csa_channel);
	WSM_PUT8(buf, arg->csa_count);

	ret = wsm_cmd_send(hw_priv, buf, NULL, cmd, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

int wsm_csa_concurrent_req(struct atbm_common *hw_priv, const struct wsm_csa_concurrent *arg,
		int if_id)
{
	int ret;
	struct wsm_buf *buf = &hw_priv->wsm_cmd_buf;
	u16 cmd = WSM_CSA_REQ_CONCURRENT_ID;

	wsm_cmd_lock(hw_priv);

	WSM_PUT8(buf,  arg->vifs[0].if_id);
	WSM_PUT8(buf,  arg->vifs[0].chantyep);
	WSM_PUT16(buf, arg->vifs[0].channel);


	WSM_PUT8(buf,  arg->vifs[1].if_id);
	WSM_PUT8(buf,  arg->vifs[1].chantyep);
	WSM_PUT16(buf, arg->vifs[1].channel);
	ret = wsm_cmd_send(hw_priv, buf, NULL, cmd, WSM_CMD_TIMEOUT, if_id);

	wsm_cmd_unlock(hw_priv);
	return ret;

nomem:
	wsm_cmd_unlock(hw_priv);
	return -ENOMEM;
}

#endif

int wsm_set_pure_phy_param(struct atbm_common *hw_priv,
			   struct atbm_pure_phy_param *param, int if_id)
{
	return wsm_write_mib(hw_priv, WSM_MIB_ID_SET_PURE_PHY_PARAM, param,
			     sizeof(struct atbm_pure_phy_param), if_id);
}

int wsm_set_temp_dcxo_table(struct atbm_common *hw_priv, struct atbm_temp_dcxo_table *ptemp_dcxo_table, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_TEMP_DCXO_TABLE, ptemp_dcxo_table, sizeof(struct atbm_temp_dcxo_table), if_id);
	return ret;
}

int wsm_set_temp_coeff_config(struct atbm_common *hw_priv,
			      struct atbm_temp_coeff_config *cfg, int if_id)
{
	return wsm_write_mib(hw_priv, WSM_MIB_ID_SET_TEMP_COEFF_CONFIG, cfg,
			     sizeof(struct atbm_temp_coeff_config), if_id);
}

int wsm_set_temp_duty_table(struct atbm_common *hw_priv,
			    struct atbm_temp_duty_table *table, int if_id)
{
	return wsm_write_mib(hw_priv, WSM_MIB_ID_SET_TEMP_DUTY_TABLE, table,
			     sizeof(struct atbm_temp_duty_table), if_id);
}

int wsm_set_max_power_for_specific_channel(struct atbm_common *hw_priv, struct atbm_chan_max_power_table *pchan_max_power, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_CHANNEL_MAX_POWER, pchan_max_power, sizeof(struct atbm_chan_max_power_table), if_id);
	return ret;
}

int wsm_set_channel_max_power_table(struct atbm_common *hw_priv,
				    struct atbm_channel_max_power_table *ptable,
				    int if_id)
{
#if 0
	int i;
	u16 n;
	static const char * const band_str[] = {"2G4", "5G"};
	static const char * const bw_str[] = {"20M", "40M", "80M"};

	if (!ptable)
		return -EINVAL;

	n = ptable->entry_num;
	if (n > ATBM_CHANNEL_MAX_POWER_MAX_ENTRIES)
		n = ATBM_CHANNEL_MAX_POWER_MAX_ENTRIES;

	atbm_printk_always("%s: version=%u enable=%u entry_num=%u (print %u)\n",
			   __func__, ptable->version, ptable->enable,
			   ptable->entry_num, n);
	for (i = 0; i < n; i++) {
		const struct atbm_channel_max_power_entry *e = &ptable->entries[i];
		const char *b = (e->band < ARRAY_SIZE(band_str)) ? band_str[e->band] : "?";
		const char *bw = (e->bw < ARRAY_SIZE(bw_str)) ? bw_str[e->bw] : "?";

		atbm_printk_always("[%d] band=%s(%u) ch=%u bw=%s(%u) max=%d (0.1dBm)\n",
				   i, b, e->band, e->channel, bw, e->bw,
				   e->max_power_01dbm);
	}
#endif
	return wsm_write_mib(hw_priv, WSM_MIB_ID_CHANNEL_MAX_POWER_TABLE,
			     ptable, sizeof(struct atbm_channel_max_power_table), if_id);
}

int wsm_get_pdet_measuer_data(struct atbm_common *hw_priv, struct meas_power_t *pmeas_data, int if_id)
{
	return wsm_read_mib(hw_priv, WSM_MIB_ID_GET_PDET_MEAS_POWER_AND_NUM, pmeas_data, sizeof(struct meas_power_t), if_id);
}

int wsm_set_efuse_data_temporary(struct atbm_common *hw_priv, struct efuse_headr *pefuse_data, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_EFUSE_TEMP, pefuse_data, sizeof(struct efuse_headr), if_id);
	return ret;
}

int wsm_calc_delta_gain_by_pdet_k(struct atbm_common *hw_priv, u32 *pdata, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_CALC_DELTAGAIN_BY_K_VALUE, pdata, sizeof(u32), if_id);
	return ret;
}

int wsm_set_power_delta(struct atbm_common *hw_priv, u32 *power_delta, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_POWER_DELTA, power_delta, sizeof(u32), if_id);
	return ret;
}

int wsm_get_crystal_type(struct atbm_common *hw_priv, u32 *pcrystal_type, int if_id)
{
	int ret;
	ret = wsm_read_mib(hw_priv, WSM_MIB_ID_GET_CRYSTAL_TYPE, pcrystal_type, sizeof(u32), if_id);
	return ret;
}

int wsm_set_gpio_config(struct atbm_common *hw_priv, struct wsm_gpio_config* pwsm_gpio_config, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_GPIO_CONFIG, pwsm_gpio_config, sizeof(struct wsm_gpio_config), if_id);
	return ret;
}

int wsm_set_gpio_output(struct atbm_common *hw_priv, struct wsm_gpio_config* pwsm_gpio_config, int if_id)
{
	int ret;
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_GPIO_OUTPUT, pwsm_gpio_config, sizeof(struct wsm_gpio_config), if_id);
	return ret;
}



