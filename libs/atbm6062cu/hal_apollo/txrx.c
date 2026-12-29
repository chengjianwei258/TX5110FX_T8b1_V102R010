/*
 * Datapath implementation for altobeam APOLLO mac80211 drivers
 * *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 *Based on apollo code
 * Copyright (c) 2010, ST-Ericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include <linux/version.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <net/atbm_mac80211.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/udp.h>
#include <net/ip.h>
#include <linux/bitops.h>
#include <linux/math64.h>
#include "apollo.h"
#include "wsm.h"
#include "bh.h"
#include "ap.h"
#include "debug.h"
#include "sta.h"
#include "sbus.h"
#include "atbm_p2p.h"
#include "mac80211/ieee80211_i.h"
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
#include "wifi_log_snmp.h"
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */


#if defined(CONFIG_ATBM_APOLLO_TX_POLICY_DEBUG)
#define tx_policy_printk(...) atbm_printk_always(__VA_ARGS__)
#else
#define tx_policy_printk(...)
#endif


int he_loops = 0;
module_param(he_loops,int,0);
/* ******************************************************************** */
/* TX policy cache implementation					*/
//extern int g_connetting;
extern int tx_longpreamble;
extern int he_dcm ;
extern int he_ltf_gi; 
extern int he_ldpc ;
extern int he_not_40M ;
extern int ht_vht_not_40M ;
//extern int he_ER_106tone ;
extern int he_pad8us;
extern int ht_sgi_tx;
extern int ht_ldpc;
extern int he_set_mcs_2x_p16;
extern int hi_rate_gi;
extern int low_rate_gi;
extern int ht_40M;
extern int vht_40M;

/* ******************************************************************** */
/* apollo TX implementation						*/

struct atbm_txinfo {
	struct sk_buff *skb;
	unsigned queue;
	struct ieee80211_tx_info *tx_info;
	struct atbm_sta_priv *sta_priv;
	struct atbm_txpriv txpriv;
};

u32 atbm_rate_mask_to_wsm(struct atbm_common *hw_priv, u32 rates)
{
	u32 ret = 0;
	int i;
	struct ieee80211_rate * bitrates =
		hw_priv->hw->wiphy->bands[hw_priv->channel->band]->bitrates;
	for (i = 0; i < 32; ++i) {
		if (rates & BIT(i))
			ret |= BIT(bitrates[i].hw_value);
	}
	return ret;
}
/**
 * @brief 计算发送链路 ID 函数
 * 
 * @details 根据 VIF 模式、STA 状态、帧类型等信息计算发送数据包的链路 ID。
 *          链路 ID 用于标识数据包发送的目标链路，支持多链路场景。
 * 
 * **计算逻辑**:
 * 1. **P2P 离信道处理**（如果启用 CONFIG_ATBM_SUPPORT_P2P）:
 *    - 如果 tx_info->flags & IEEE80211_TX_CTL_TX_OFFCHAN 或 roc_if_id == priv->if_id:
 *      - 设置 offchannel_if_id = 2
 * 
 * 2. **监听模式处理**（如果启用 CONFIG_ATBM_STA_LISTEN）:
 *    - 如果 join_status == ATBM_APOLLO_JOIN_STATUS_STA_LISTEN:
 *      - raw_link_id = 0, link_id = 0
 * 
 * 3. **监控模式处理**:
 *    - 如果 join_status == ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR:
 *      - raw_link_id = 0, link_id = 0
 * 
 * 4. **STA 链路 ID**:
 *    - 如果 tx_info->control.sta 存在且 sta_priv->link_id 有效:
 *      - raw_link_id = link_id = sta_priv->link_id
 * 
 * 5. **非 AP 模式**:
 *    - 如果 priv->mode != NL80211_IFTYPE_AP:
 *      - raw_link_id = link_id = 0
 * 
 * 6. **AP 模式组播/广播**:
 *    - 如果 !(tx_info->flags & IEEE80211_TX_UCAST):
 *      - 如果 enable_beacon: raw_link_id = 0, link_id = atbm_dtim_virtual_linkid()
 *      - 否则: raw_link_id = 0, link_id = 0
 * 
 * 7. **AP 模式单播**:
 *    - 如果是 802.3 帧且无可用链路 ID: 返回 -ENOENT
 *    - 如果是管理帧: link_id = 0
 *    - 否则: 返回 -ENOENT（无可用链路 ID）
 * 
 * 8. **UAPSD 处理**:
 *    - 如果 STA 存在且 uapsd_queues 包含当前队列:
 *      - link_id = atbm_uapsd_virtual_linkid()
 * 
 * **返回值**:
 * - 0: 成功计算链路 ID
 * - -ENOENT: 无可用链路 ID（数据包将被丢弃）
 * 
 * @param priv 指向 atbm_vif 结构体的指针，包含虚拟接口信息
 * @param t 指向 atbm_txinfo 结构体的指针，包含发送信息（会被修改）
 * 
 * @return int
 *         - 0: 成功计算链路 ID
 *         - -ENOENT: 无可用链路 ID
 * 
 * @note 链路 ID 的计算对于多链路场景和电源管理非常重要
 * @note 虚拟链路 ID（DTIM、UAPSD）用于组播和电源管理场景
 * 
 * @see atbm_dtim_virtual_linkid() - DTIM 虚拟链路 ID
 * @see atbm_uapsd_virtual_linkid() - UAPSD 虚拟链路 ID
 */
static int
atbm_tx_h_calc_link_ids(struct atbm_vif *priv,
			  struct atbm_txinfo *t)
{
#ifdef CONFIG_ATBM_SUPPORT_P2P
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	if ((t->tx_info->flags & IEEE80211_TX_CTL_TX_OFFCHAN) ||
			(hw_priv->roc_if_id == priv->if_id))
		t->txpriv.offchannel_if_id = 2;
	else
		t->txpriv.offchannel_if_id = 0;
#endif
#ifdef CONFIG_ATBM_STA_LISTEN
	if(priv->join_status == ATBM_APOLLO_JOIN_STATUS_STA_LISTEN){
		t->txpriv.raw_link_id = 0;
		t->txpriv.link_id = 0;
	}else
#endif
	if(priv->join_status == ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR){
		t->txpriv.raw_link_id = 0;
		t->txpriv.link_id = 0;
	}
	else if (likely(t->tx_info->control.sta && t->sta_priv->link_id))
		t->txpriv.raw_link_id = t->txpriv.link_id = t->sta_priv->link_id;
	else if (priv->mode != NL80211_IFTYPE_AP)
		t->txpriv.raw_link_id = t->txpriv.link_id = 0;
	else if (!(t->tx_info->flags & IEEE80211_TX_UCAST)) {
		if (priv->enable_beacon) {
			t->txpriv.raw_link_id = 0;
			t->txpriv.link_id = atbm_dtim_virtual_linkid();
		} else {
			t->txpriv.raw_link_id = 0;
			t->txpriv.link_id = 0;
		}
	}
	else {
		if (t->tx_info->flags & IEEE80211_TX_CTL_8023) {
			atbm_printk_err("No more link IDs available.\n");
			return -ENOENT;
		}
		if (ieee80211_is_mgmt(((struct atbm_ieee80211_mgmt *)t->skb->data)->frame_control)) {
			t->txpriv.link_id = 0;
		}
		else {
			atbm_printk_err("No more link IDs available.\n");
			return -ENOENT;
		}
		t->txpriv.raw_link_id = t->txpriv.link_id;
	}

	if (t->tx_info->control.sta &&
			(t->tx_info->control.sta->uapsd_queues & BIT(t->queue)))
		t->txpriv.link_id = atbm_uapsd_virtual_linkid();
	return 0;
}
#ifdef CONFIG_ATBM_BT_COMB
/* BT Coex specific handling */
static void
atbm_tx_h_bt(struct atbm_vif *priv,
	       struct atbm_txinfo *t,
	       struct wsm_tx *wsm)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);

	u8 priority = 0;

	if (!hw_priv->is_BT_Present)
		return;

	if (unlikely(ieee80211_is_nullfunc(t->hdr->frame_control)))
		priority = WSM_EPTA_PRIORITY_MGT;
	else if (ieee80211_is_data(t->hdr->frame_control)) {
		/* Skip LLC SNAP header (+6) */
		u8 *payload = &t->skb->data[t->hdrlen];
		u16 *ethertype = (u16 *) &payload[6];
		if (unlikely(*ethertype == __be16_to_cpu(ETH_P_PAE)))
			priority = WSM_EPTA_PRIORITY_EAPOL;
	} else if (unlikely(ieee80211_is_assoc_req(t->hdr->frame_control) ||
		ieee80211_is_reassoc_req(t->hdr->frame_control))) {
		struct atbm_ieee80211_mgmt *mgt_frame =
				(struct atbm_ieee80211_mgmt *)t->hdr;

		if (mgt_frame->u.assoc_req.listen_interval <
						priv->listen_interval) {
			txrx_printk(
				"Modified Listen Interval to %d from %d\n",
				priv->listen_interval,
				mgt_frame->u.assoc_req.listen_interval);
			/* Replace listen interval derieved from
			 * the one read from SDD */
			mgt_frame->u.assoc_req.listen_interval =
				priv->listen_interval;
		}
	}

	if (likely(!priority)) {
		if (ieee80211_is_action(t->hdr->frame_control))
			priority = WSM_EPTA_PRIORITY_ACTION;
		else if (ieee80211_is_mgmt(t->hdr->frame_control))
			priority = WSM_EPTA_PRIORITY_MGT;
		else if ((wsm->queueId == WSM_QUEUE_VOICE))
			priority = WSM_EPTA_PRIORITY_VOICE;
		else if ((wsm->queueId == WSM_QUEUE_VIDEO))
			priority = WSM_EPTA_PRIORITY_VIDEO;
		else
			priority = WSM_EPTA_PRIORITY_DATA;
	}

	txrx_printk( "[TX] EPTA priority %d.\n",
		priority);

	wsm->flags |= priority << 1;
}
#endif
#if defined(CONFIG_NL80211_TESTMODE) || defined(CONFIG_ATBM_IOCTRL)

extern int atbm_tool_shortGi;
#endif
/* ******************************************************************** */
/**
 * @brief HIF 发送触发函数
 * 
 * @details 触发硬件接口发送数据，根据接口类型调用相应的发送函数。
 *          如果接口支持直接发送（sbus_data_write），则直接调用；
 *          否则唤醒后台线程进行发送。
 * 
 * **处理流程**:
 * 1. **检查发送函数**:
 *    - 如果 hw_priv->sbus_ops->sbus_data_write 为空:
 *      - 调用 atbm_bh_wakeup(hw_priv) 唤醒后台线程
 *    - 否则:
 *      - 直接调用 hw_priv->sbus_ops->sbus_data_write(hw_priv->sbus_priv)
 * 
 * **接口差异**:
 * - **USB 接口**: 直接调用 atbm_usb_data_send() 发送数据
 * - **SDIO 接口**: 调用 atbm_sdio_network_path_encap() 封装并发送数据
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 线程切换: 可能切换到后台线程（如果 sbus_data_write 为空）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，包含硬件私有数据
 * 
 * @note 此函数由 __atbm_tx() 调用，用于触发硬件接口发送
 * @note 不同的硬件接口（USB/SDIO）有不同的发送实现
 * 
 * @see atbm_bh_wakeup() - 唤醒后台线程函数
 * @see atbm_usb_data_send() - USB 接口数据发送函数
 * @see atbm_sdio_network_path_encap() - SDIO 接口网络路径封装函数
 */
static void atbm_tx_hif_xmit(struct atbm_common *hw_priv)
{
	if(!hw_priv->sbus_ops->sbus_data_write){
		atbm_bh_wakeup(hw_priv);
	}else {
		hw_priv->sbus_ops->sbus_data_write(hw_priv->sbus_priv);
	}
}
/**
 * @brief WSM 头部构建函数
 * 
 * @details 构建 WSM 传输请求消息头部，设置消息 ID、长度、加密标志、队列 ID 和包 ID。
 *          此函数负责将驱动层的发送信息转换为 WSM 协议格式。
 * 
 * **处理流程**:
 * 1. **获取 WSM 和发送信息**:
 *    - wsm = (struct wsm_tx*)wsm_encap->data
 *    - info = IEEE80211_SKB_CB(wsm_encap->skb)
 * 
 * 2. **计算对齐大小**:
 *    - align_size = (info->flags & IEEE80211_TX_2BYTTES_OFF) ? 2 : 0
 * 
 * 3. **设置 WSM 头部**:
 *    - **USB 接口**（如果启用 USB_BUS_BUG）:
 *      - wsm->hdr.u.usb_hdr.usb_id = WSM_TRANSMIT_REQ_MSG_ID
 *    - **长度**: wsm->hdr.len = wsm_encap->len + sizeof(struct wsm_tx)
 *    - **消息 ID**: wsm->hdr.id = WSM_TRANSMIT_REQ_MSG_ID
 * 
 * 4. **设置加密标志**（如果启用 CIPHER_HIF_COMBINED）:
 *    - 设置接口 ID（ENC_INTERFACE_OFFSET）
 *    - 如果存在硬件密钥:
 *      - 设置加密命令标志（ENC_CMD_ENCRYPT）
 *      - 设置 11W 标志（ENC_ENABLE_11W）
 *      - 如果是 AES-CMAC 密钥，设置强制保护管理帧标志（ENC_FORCE_PROTECT_MGMT）
 *    - 设置 MAC 头部偏移量（MAC_HEADER_OFFSET_OFFSET）
 *    - **校验和测试**（如果启用 ATBM_ENC_CHECKSUM_TEST）:
 *      - 设置校验和使能标志（CHKSUM_ENABLE | CHKSUM_ENABLE_OPT）
 * 
 * 5. **设置通用头部**:
 *    - wsm->hdr.u.common.mark = 0xE569
 *    - wsm->hdr.u.common.flag |= (wsm_encap->len - align_size) & ENC_DATA_LEN_MASK
 *    - wsm->hdr.u.common.total_len = wsm->hdr.len
 *    - 如果 align_size > 0:
 *      - 设置硬件插入虚拟字节标志（HW_INSERT_DUMMY）
 *      - 设置 WSM TX 2 字节偏移标志（WSM_TX_2BYTES_SHIFT）
 * 
 * 6. **设置队列 ID 和包 ID**:
 *    - wsm->queueId = (wsm_encap->txpriv->raw_link_id << 2) | wsm_queue_id_to_wsm(skb_get_queue_mapping(wsm_encap->skb))
 *    - wsm->packetID = wsm_encap->packetID
 * 
 * 7. **更新封装长度**:
 *    - wsm_encap->len = wsm_encap->len + sizeof(struct wsm_tx)
 * 
 * **线程上下文**:
 * - 调用上下文: 后台线程或软中断上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param wsm_encap 指向 wsm_tx_encap 结构体的指针，包含发送封装信息
 *                  - wsm_encap->data: 指向 WSM 数据缓冲区的指针
 *                  - wsm_encap->skb: 指向网络数据包的指针
 *                  - wsm_encap->len: 数据长度（会被更新）
 *                  - wsm_encap->priv: VIF 私有数据指针
 *                  - wsm_encap->txpriv: 发送私有信息指针
 *                  - wsm_encap->hw_key: 硬件密钥指针（可能为 NULL）
 *                  - wsm_encap->packetID: 包 ID
 * 
 * @note 此函数由 wsm_handle_tx_data() 调用，用于构建 WSM 传输请求消息头部
 * @note WSM 头部包含加密信息、接口 ID、队列 ID 等关键信息
 * @note 对齐大小用于处理硬件对齐要求
 * 
 * @see wsm_handle_tx_data() - WSM 发送数据处理函数
 * @see wsm_queue_id_to_wsm() - 队列 ID 转换函数
 */
void atbm_build_wsm_hdr(struct wsm_tx_encap *wsm_encap)
{
	struct wsm_tx* wsm = (struct wsm_tx*)wsm_encap->data;
	struct ieee80211_tx_info* info = IEEE80211_SKB_CB(wsm_encap->skb);
	u8 align_size = (info->flags & IEEE80211_TX_2BYTTES_OFF) ? 2 : 0;
#ifdef USB_BUS_BUG
	wsm->hdr.u.usb_hdr.usb_id = __cpu_to_le16(WSM_TRANSMIT_REQ_MSG_ID);
#endif
	wsm->hdr.len = __cpu_to_le16(wsm_encap->len + sizeof(struct wsm_tx));
	wsm->hdr.id = __cpu_to_le16(WSM_TRANSMIT_REQ_MSG_ID);
#ifdef CIPHER_HIF_COMBINED
	wsm->hdr.enc_hdr.EncFlags = __cpu_to_le32((((wsm_encap->priv->if_id) << ENC_INTERFACE_OFFSET) & ENC_INTERFACE_MASK));
	if (wsm_encap->hw_key) {
		wsm->hdr.enc_hdr.EncFlags |= __cpu_to_le32(ENC_CMD_ENCRYPT | ENC_ENABLE_11W);
		if (wsm_encap->hw_key->cipher == WLAN_CIPHER_SUITE_AES_CMAC) {
			atbm_printk_debug("11w WLAN_CIPHER_SUITE_AES_CMAC\n");
			wsm->hdr.enc_hdr.EncFlags |= __cpu_to_le32(ENC_FORCE_PROTECT_MGMT);
		}
	}
    //atbm_printk_err("%s:%d\n",__func__,(u8*)wsm + sizeof(struct wsm_tx) - (u8*)(&wsm->hdr.enc_hdr.EncFlags));
	wsm->hdr.enc_hdr.EncFlags |= __cpu_to_le32(((((u8*)wsm + sizeof(struct wsm_tx) - (u8*)(&wsm->hdr.enc_hdr.EncFlags))) << MAC_HEADER_OFFSET_OFFSET) & MAC_HEADER_OFFSET_MASK);
#ifdef ATBM_ENC_CHECKSUM_TEST
	wsm->hdr.enc_hdr.EncFlags |= __cpu_to_le32((CHKSUM_ENABLE | CHKSUM_ENABLE_OPT));
#endif
	wsm->hdr.u.common.mark = __cpu_to_le16(0xE569);
	wsm->hdr.u.common.flag |= __cpu_to_le16((wsm_encap->len - align_size)&ENC_DATA_LEN_MASK);
	wsm->hdr.u.common.total_len = wsm->hdr.len;
	if(align_size){
		wsm->hdr.u.common.flag |= __cpu_to_le16(HW_INSERT_DUMMY);
		wsm->flags |= WSM_TX_2BYTES_SHIFT;
	}
#endif
	wsm->queueId = (wsm_encap->txpriv->raw_link_id << 2) | wsm_queue_id_to_wsm(skb_get_queue_mapping(wsm_encap->skb));
	wsm->packetID = wsm_encap->packetID;
	wsm_encap->len = wsm_encap->len + sizeof(struct wsm_tx);
	atbm_printk_debug("[BuildWsm][%x]\n", wsm->hdr.enc_hdr.EncFlags);
}
extern int ampdu;
void atbm_build_rate_policy(struct wsm_tx_encap *wsm_encap)
{	
	struct wsm_tx* wsm = (struct wsm_tx*)wsm_encap->data;
	struct ieee80211_tx_info* tx_info = IEEE80211_SKB_CB(wsm_encap->skb);
	struct atbm_common *hw_priv = wsm_encap->priv->hw_priv;
    u8 rate_mode = tx_info->control.txrc_out.tx_rate_sets & RATE_MODE_MASK;

	if(hw_priv->chip_version == CRONUS_NO_HT40_LDPC){
		ht_ldpc = 0;
		he_ldpc = 0;
		he_dcm = 0;
	}
	wsm->flags |= 0 << 4;

	wsm->maxTxRate   = tx_info->control.txrc_out.tx_max_rate;	
	wsm->txRateSets  = __cpu_to_le32(tx_info->control.txrc_out.tx_rate_sets);
   		
	wsm->htTxParameters &= ~(__cpu_to_le32(WSM_NEED_TX_CONFIRM));
	if (tx_info->flags & IEEE80211_TX_CTL_REQ_TX_STATUS) {
		wsm->htTxParameters |= __cpu_to_le32(WSM_NEED_TX_CONFIRM);
	}
    if (tx_info->flags & IEEE80211_TX_FIXED_RATE){
        wsm->htTxParameters |= __cpu_to_le32(WSM_HT_TX_USE_FIXED_RATE);
    }
#ifdef CONFIG_TX_NO_CONFIRM_DEBUG
	wsm->htTxParameters |= __cpu_to_le32(WSM_NEED_TX_CONFIRM);
	tx_info->flags |= IEEE80211_TX_CTL_REQ_TX_STATUS;
#endif
	//no confirm required packet, set as rate co
	if (!(wsm->htTxParameters&__cpu_to_le32(WSM_NEED_TX_CONFIRM))){
		if(tx_info->tx_update_rate){
			wsm->htTxParameters |=__cpu_to_le32(WSM_NEED_TX_CONFIRM);
			wsm->htTxParameters |=__cpu_to_le32(WSM_NEED_TX_RATE_CONFIRM);
			atbm_printk_rc(">>>>hmac_max_rate:%x  wsm->txRateSets :%x  WSM_NEED_TX_RATE_CONFIRM\n", wsm->maxTxRate,  wsm->txRateSets );
		}
	}

  if(((tx_info->control.txrc_out.force_policyid & 0x70) > 0))
  	{
  	    wsm->flags &= 0x8f;  //clear bit[4:6]
		wsm->flags |= (tx_info->control.txrc_out.force_policyid & 0x70) ;  //set bit[4:6]
  	}
	
	/*
	*try to set WSM_HT_AGGR_EN and WSM_HT_TX_WIDTH_40M
	*/
	if ((RATE_HT ==  rate_mode) || 
        (RATE_HE ==  rate_mode) ||
        (RATE_VHT == rate_mode)
       ){
		
		if ((tx_info->flags & IEEE80211_TX_CTL_AMPDU)&& ampdu) {
			wsm->htTxParameters |= __cpu_to_le32(WSM_HT_AGGR_EN);
		}
		if (tx_info->control.sta && ieee80211_sta_support_40w(tx_info->control.sta)) {
            atbm_printk_limit("[%pM] send 40M\n",__func__);
			wsm->htTxParameters |= __cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}
	}
	if (IEEE80211_TX_CTL_ASSIGN_SEQ & tx_info->flags) {
		wsm->htTxParameters |= __cpu_to_le32(WSM_HT_NEED_SEQ);
	}
	
	if((RATE_HT ==  rate_mode) || (RATE_VHT == rate_mode)) {
		wsm->htTxParameters |=	__cpu_to_le32(WSM_HT_TX_MIXED);
		//ht_sgi_tx:0 long-gi , 1 sgi, 2 based on peer flag
		if(ht_sgi_tx == 1){
			wsm->htTxParameters |=	__cpu_to_le32(WSM_HT_TX_SGI);
		}
		else if(ht_sgi_tx == 0){
			wsm->htTxParameters &=	~__cpu_to_le32(WSM_HT_TX_SGI);
		}
		else {

			//auto
			//HT short GI and bandwidth set, MCS7 use short GI, MCS0,1 force to 20M
			if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_SHORT_GI){
				if(wsm->htTxParameters &__cpu_to_le32(WSM_HT_TX_WIDTH_40M)){
					if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_SHORT_GI_40M)
					{
						wsm->htTxParameters |=	__cpu_to_le32(WSM_HT_TX_SGI);
						atbm_printk_rc("HT SHORT_GI_40M\n");
					}
				}else{  //20M
						if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_SHORT_GI_20M)
						{
							wsm->htTxParameters |=	__cpu_to_le32(WSM_HT_TX_SGI);
							atbm_printk_rc("HT SHORT_GI_20M\n");
						}
				}
			}
			//ht mcs0 mcs1 may force 20M
			if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_40M_TO_20M){
				if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_SHORT_GI_20M)
				{
					wsm->htTxParameters |= __cpu_to_le32(WSM_HT_TX_SGI);
				}
				else
				{
					wsm->htTxParameters &=~ __cpu_to_le32(WSM_HT_TX_SGI);
				}
			}
		}
		//ht mcs0 mcs1 may force 20M
		if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_40M_TO_20M){  
            atbm_printk_limit("%s: force to 20M\n",__func__);
			wsm->htTxParameters  &=	~__cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}			
		
        // ht_ldpc = 1;
		//0 bcc , 1 ldpc, 2 auto
		if((ht_ldpc==1)||(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_HT_LDPC)){
			wsm->htTxParameters |=	__cpu_to_le32(WSM_TX_HT_LDPC);
		}
		else if(ht_ldpc==0)	{
			wsm->htTxParameters &=	~__cpu_to_le32(WSM_TX_HT_LDPC);
		}
		else {
			//auto
		}
	}else {
	
		if (tx_longpreamble){
			wsm->htTxParameters |=	__cpu_to_le32(WSM_HT_TX_LONG_PREAMBLE);
		}	
	}
	if(RATE_HE <=  rate_mode){
		wsm->heTxParameters  = WSM_TX_HE_HTC;

        //if(he_ltf_gi == 0){
			//he_ltf_gi = ATBM_HE_4X32;
        //}		
		//he_ldpc = 1;

		
		//wsm->heTxParameters  = WSM_TX_HE_HTC
		if(he_ltf_gi==ATBM_HE_4X32){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_4X);			
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_32);
		}
		else if(he_ltf_gi==ATBM_HE_4X08){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_4X);			
			//wsm->heTxParameters |= WSM_TX_HE_GI_08;
		}
		else if(he_ltf_gi==ATBM_HE_2X16){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X);			
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_16);
		}
		else if(he_ltf_gi==ATBM_HE_2X08){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X);			
			//wsm->heTxParameters |= WSM_TX_HE_GI_08;
		}
		else  //not manual forced
		{
			if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_SHORT_GI){
				if(hi_rate_gi == ATBM_HE_2X16)
				{
					wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X); 		
					wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_16);	
				}
				else
				{
       		 		wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X);	
				}	
      	 	 }else{	
			//if set we not support mode 1X, set LTF to default
				if((wsm->heTxParameters &(WSM_TX_HE_LTF_2X|WSM_TX_HE_LTF_4X))==0){
					if(he_set_mcs_2x_p16)
					{
						if(low_rate_gi == ATBM_HE_4X32)
						{
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_4X); 		
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_32);	
						}else
						{
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X); 		
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_16);		
						}
					}else{
						if(low_rate_gi == ATBM_HE_2X16)
						{
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_2X); 		
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_16);	
						}else
						{
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LTF_4X);			
							wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_GI_32);	
						}
				    }		
				}
        	}
		}

        //DCM info from rate control
        if((tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_HE_SUPPORT_DCM)){
                wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_SUPPORT_DCM); 
        }        
        if((tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_HE_DCM)){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_DCM_USED);
		}		

        //manual set value:default DCM not set,  0xff
		if(he_dcm == 1)  //manual set DCM on
		{
		   wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_SUPPORT_DCM);
		   wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_DCM_USED);
		}
		if(he_dcm == 0)  //manual set no DCM 
		{
		   wsm->heTxParameters &= ~ __cpu_to_le32(WSM_TX_HE_SUPPORT_DCM);
		   wsm->heTxParameters &= ~ __cpu_to_le32(WSM_TX_HE_DCM_USED);
		}

		
		if((tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_HE_LDPC)){
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_LDPC);
		}		
		if((he_ldpc == 0) )  //default he_ldpc == 1, if manual set0, not use LDPC.
	    { 
          
	      wsm->heTxParameters &= ~__cpu_to_le32(WSM_TX_HE_LDPC);
	    	atbm_printk_rc(" heTxParerameters %x\n",wsm->heTxParameters);
	    }

		if((RATE_HE_ER == (wsm->txRateSets & RATE_MODE_MASK))){
			//atbm_printk_rc("heTxParameters not 40M set %x\n",wsm->heTxParameters);
			wsm->htTxParameters &= ~__cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}


		if(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_40M_TO_20M){		  
			wsm->htTxParameters  &=	~__cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}		

	if(((tx_info->control.txrc_out.force_policyid & HE_MODE_DOWN_TO_11B) > 0))
	   {
		 wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_DOWN_TO_11B);
		  atbm_printk_rc("set down to 11B heTxParameters:%x \n",  wsm->heTxParameters);
	   }

		
	/*
		if(he_ER_106tone){	
			atbm_printk_rc("er  heTxParerameters %x\n",wsm->heTxParameters);
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_ER_106);
			wsm->htTxParameters &= ~__cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}
		*/
		if(he_pad8us)		{
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_NORM_PAD8);
		}
		else  {
			wsm->heTxParameters |= __cpu_to_le32(WSM_TX_HE_NORM_PAD16);
		}

#if 0
		//add HT ldpc parameters, lmac may need ht info
		// ht_ldpc = 1;
		//0 bcc , 1 ldpc, 2 auto
		if((ht_ldpc==1)||(tx_info->control.txrc_out.tx_rc_flag & ATBM_IEEE80211_TX_RC_HT_LDPC)){
			wsm->htTxParameters |=	__cpu_to_le32(WSM_TX_HT_LDPC);
		}
		else if(ht_ldpc==0)	{
			wsm->htTxParameters &=	~__cpu_to_le32(WSM_TX_HT_LDPC);
		}
		else {
			//auto
		}
#endif

	}
	else {

	}

	  //manual force bandwidth
		//if(he_not_40M == 0 ||ht_vht_not_40M == 0)
		if(he_not_40M == 0)
		{
			wsm->htTxParameters |= __cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}

		//if(he_not_40M == 1 && ht_vht_not_40M==1)
		else if(he_not_40M == 1)
		{
			wsm->htTxParameters &= ~__cpu_to_le32(WSM_HT_TX_WIDTH_40M);
		}



	
	 if(tx_info->tx_update_rate){  //less print
			atbm_printk_rc("htTxParameters: 0x%x heTxParameters 0x%x\n",wsm->htTxParameters, wsm->heTxParameters);
	}

}
/**
 * @brief 发送电源管理处理函数
 * 
 * @details 处理发送过程中的电源管理相关操作，特别是认证帧的处理。
 *          当发送认证帧时，清除对应链路的睡眠状态和 PSPOLL 标志。
 * 
 * **处理流程**:
 * 1. **检查是否为认证帧**:
 *    - 检查帧控制字段是否为认证帧（ieee80211_is_auth()）
 * 
 * 2. **处理认证帧**:
 *    - 计算掩码: mask = ~BIT(t->txpriv.raw_link_id)
 *    - 加锁 priv->ps_state_lock
 *    - 清除睡眠状态: priv->sta_asleep_mask &= mask
 *    - 清除 PSPOLL 标志: priv->pspoll_mask &= mask
 *    - 解锁 priv->ps_state_lock
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param priv 指向 atbm_vif 结构体的指针，包含虚拟接口信息
 * @param t 指向 atbm_txinfo 结构体的指针，包含发送信息
 * 
 * @note 此函数由 __atbm_tx() 调用，仅处理非 802.3 帧
 * @note 认证帧的处理对于电源管理状态同步非常重要
 * 
 * @see __atbm_tx() - 驱动层发送处理函数
 * @see atbm_tx_h_pm_state() - 发送电源管理状态处理函数
 */
static void
atbm_tx_h_pm(struct atbm_vif* priv,
	struct atbm_txinfo* t)
{
	if (unlikely(ieee80211_is_auth(((struct atbm_ieee80211_mgmt *)t->skb->data)->frame_control))) {
		u32 mask = ~BIT(t->txpriv.raw_link_id);
		spin_lock_bh(&priv->ps_state_lock);
		priv->sta_asleep_mask &= mask;
		priv->pspoll_mask &= mask;
		spin_unlock_bh(&priv->ps_state_lock);
	}
}


/**
 * @brief 发送电源管理状态处理函数
 * 
 * @details 处理发送过程中的电源管理状态，包括组播缓冲状态和链路缓冲状态。
 *          此函数用于跟踪数据包的缓冲状态，用于电源管理决策。
 * 
 * **处理流程**:
 * 1. **处理组播缓冲状态**:
 *    - 如果 link_id == atbm_dtim_virtual_linkid() 且 !priv->buffered_multicasts:
 *      - 设置 priv->buffered_multicasts = true
 *      - 如果 priv->sta_asleep_mask 不为空，调度组播启动工作队列
 * 
 * 2. **处理链路缓冲状态**:
 *    - 如果 raw_link_id > 0 且 tid < ATBM_APOLLO_MAX_TID:
 *      - 增加链路缓冲计数: priv->link_id_db[raw_link_id - 1].buffered[tid]++
 *      - 如果链路不在睡眠状态（!(priv->sta_asleep_mask & BIT(raw_link_id))）:
 *        - was_buffered = 1
 * 
 * **返回值**:
 * - true: 数据包是新缓冲的（之前没有缓冲数据）
 * - false: 数据包是追加到已有缓冲数据的
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param priv 指向 atbm_vif 结构体的指针，包含虚拟接口信息
 * @param t 指向 atbm_txinfo 结构体的指针，包含发送信息
 * 
 * @return bool
 *         - true: 数据包是新缓冲的（需要通知 STA）
 *         - false: 数据包是追加到已有缓冲数据的
 * 
 * @note 此函数由 __atbm_tx() 调用，在加锁状态下调用
 * @note 返回值用于决定是否需要通知 STA 有缓冲数据
 * @note 组播缓冲状态用于 DTIM 时发送组播数据
 * 
 * @see __atbm_tx() - 驱动层发送处理函数
 * @see atbm_tx_h_pm() - 发送电源管理处理函数
 * @see atbm_dtim_virtual_linkid() - DTIM 虚拟链路 ID
 */
static bool
atbm_tx_h_pm_state(struct atbm_vif *priv,
		     struct atbm_txinfo *t)
{
	int was_buffered = 1;

	if (t->txpriv.link_id == atbm_dtim_virtual_linkid() &&
			!priv->buffered_multicasts) {
		priv->buffered_multicasts = true;
		if (priv->sta_asleep_mask)
			atbm_hw_priv_queue_work(priv->hw_priv,
				&priv->multicast_start_work);
	}

	if (t->txpriv.raw_link_id && t->txpriv.tid < ATBM_APOLLO_MAX_TID){
		was_buffered = priv->link_id_db[t->txpriv.raw_link_id - 1].buffered[t->txpriv.tid]++;

		if(!(priv->sta_asleep_mask & BIT(t->txpriv.raw_link_id))){
			was_buffered = 1;
		}
	}
	
	return !was_buffered;
}

/**
 * @brief 驱动层发送处理核心函数
 * 
 * @details 此函数是驱动层发送处理的核心函数，负责处理从 mac80211 层接收到的发送请求。
 *          函数会验证 VIF 状态、计算链路 ID、处理电源管理、将数据包放入发送队列，
 *          并触发硬件接口发送数据。
 * 
 * **处理流程**:
 * 1. **初始化发送信息结构体** (`struct atbm_txinfo`):
 *    - 设置 skb、队列映射、发送信息、TID、链路 ID 等
 *    - 初始化链路 ID 和接口 ID 为无效值
 * 
 * 2. **验证 VIF 状态**:
 *    - 从发送信息中获取 VIF 指针，转换为驱动层 VIF 结构
 *    - 检查 VIF 是否存在（如果为 NULL，跳转到 drop 处理）
 *    - 检查 VIF 是否已启用（如果未启用，跳转到 drop 处理）
 *    - 设置接口 ID (`txpriv.if_id`)
 *    - 获取 STA 私有数据指针 (`sta_priv`)
 * 
 * 3. **验证队列索引**:
 *    - 检查队列索引是否有效（必须 < 4，对应 4 个 WMM 队列）
 *    - 如果无效，跳转到 drop 处理
 * 
 * 4. **计算链路 ID**:
 *    - 调用 `atbm_tx_h_calc_link_ids()` 计算链路 ID
 *    - 根据目标地址、接口类型、多链路信息等计算 `raw_link_id` 和 `link_id`
 *    - 如果计算失败，跳转到 drop 处理
 * 
 * 5. **处理非 802.3 帧**（管理帧或控制帧）:
 *    - 检查是否为 802.3 帧（`IEEE80211_TX_CTL_8023` 标志）
 *    - 如果不是 802.3 帧（来自内部或 hostapd 的管理帧/控制帧）:
 *      - **认证帧处理**（如果启用 `CONFIG_PM`）:
 *        - 如果是认证帧（`ieee80211_is_auth()`），延迟 suspend 5 秒
 *        - 防止在认证过程中系统进入 suspend
 *      - **去认证帧处理**:
 *        - 打印去认证日志（包含接口 ID 和目标地址）
 *      - **电源管理处理**:
 *        - 调用 `atbm_tx_h_pm()` 处理电源管理
 *        - 检查 STA 是否处于睡眠状态，决定是否需要唤醒
 * 
 * 6. **P2P 帧处理**（如果启用 `CONFIG_ATBM_SUPPORT_P2P` 和 `ATBM_P2P_CHANGE`）:
 *    - 调用 `atbm_parase_p2p_action_frame()` 解析 P2P Action 帧
 *    - 用于 P2P 功能的状态跟踪和处理
 * 
 * 7. **电源管理状态更新和队列入队**（加锁保护）:
 *    - 获取 STA 指针（RCU 保护）
 *    - 加锁: `spin_lock_bh(&priv->ps_state_lock)`
 *    - **电源管理状态更新**:
 *      - 调用 `atbm_tx_h_pm_state()` 更新电源管理状态
 *      - 更新组播缓冲状态和链路缓冲状态
 *      - 返回 `tid_update` 标志（表示是否需要通知 STA 有缓冲数据）
 *    - **数据包入队**:
 *      - 调用 `atbm_queue_put()` 将 skb 放入发送队列
 *      - 队列索引: `hw_priv->tx_queue[t.queue]`
 *      - 如果入队失败（返回非 0），触发 BUG_ON（严重错误）
 *    - 解锁: `spin_unlock_bh(&priv->ps_state_lock)`
 * 
 * 8. **通知 STA 缓冲状态**（如果需要）:
 *    - 如果 `tid_update == true` 且 STA 存在:
 *      - 调用 `ieee80211_sta_set_buffered()` 通知 mac80211 层
 *      - 标记该 TID 有缓冲数据，用于 PS-Poll 或 U-APSD 机制
 * 
 * 9. **触发硬件接口发送**:
 *    - 调用 `atbm_tx_hif_xmit()` 触发硬件接口发送数据
 *    - 根据接口类型（USB/SDIO）调用相应的发送函数
 *    - 如果接口支持直接发送，直接调用发送函数
 *    - 否则唤醒后台线程进行发送
 * 
 * 10. **错误处理** (`drop` 标签):
 *     - 设置接口 ID 为 -1（无效值）
 *     - 调用 `atbm_skb_dtor()` 释放 skb 并通知 mac80211 层发送失败
 *     - 返回（不进行实际发送）
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 无线程切换: 在当前上下文完成（除了可能的后台线程唤醒）
 * 
 * **关键数据结构**:
 * - `struct atbm_txinfo`: 发送信息结构体，包含 skb、队列、发送信息、链路 ID 等
 * - `struct atbm_txpriv`: 发送私有信息，包含接口 ID、链路 ID、TID、速率 ID 等
 * 
 * **错误处理**:
 * - VIF 不存在或未启用 → drop
 * - 队列索引无效 → drop
 * - 链路 ID 计算失败 → drop
 * - 队列入队失败 → BUG_ON（严重错误）
 * 
 * @param dev 指向 ieee80211_hw 结构体的指针，包含硬件设备信息
 * @param skb 指向要发送的网络数据包的指针
 * 
 * @note 此函数由 `atbm_tx()` 调用，是驱动层发送处理的核心函数
 * @note 函数会处理电源管理、链路 ID 计算、队列入队等关键步骤
 * @note 非 802.3 帧（管理帧/控制帧）会进行特殊的电源管理处理
 * @note 队列入队操作在 `ps_state_lock` 保护下进行，确保线程安全
 * @note 如果数据包需要缓冲（STA 处于睡眠状态），会通知 mac80211 层
 * 
 * @see atbm_tx() - mac80211 层发送回调函数
 * @see atbm_tx_h_calc_link_ids() - 链路 ID 计算函数
 * @see atbm_tx_h_pm() - 电源管理处理函数
 * @see atbm_tx_h_pm_state() - 电源管理状态更新函数
 * @see atbm_queue_put() - 队列入队函数
 * @see atbm_tx_hif_xmit() - HIF 发送触发函数
 * @see atbm_skb_dtor() - SKB 析构函数（错误处理）
 */
void __atbm_tx(struct ieee80211_hw* dev, struct sk_buff* skb)
{
	struct atbm_common* hw_priv = dev->priv;
	/* 初始化发送信息结构体 */
	struct atbm_txinfo t = {
		.skb = skb,                                    /* 网络数据包指针 */
		.queue = skb_get_queue_mapping(skb),           /* 队列索引（0-3，对应 WMM 队列） */
		.tx_info = IEEE80211_SKB_CB(skb),              /* mac80211 发送信息指针 */
		.txpriv.tid = skb->priority & 0x07,           /* TID（从 skb->priority 提取，0-7） */
		.txpriv.rate_id = ATBM_APOLLO_INVALID_RATE_ID, /* 速率 ID（初始化为无效值） */
		.txpriv.raw_link_id = 0,                      /* 原始链路 ID（初始化为 0） */
		.txpriv.link_id = 0,                          /* 链路 ID（初始化为 0） */
		.txpriv.if_id = -1,                           /* 接口 ID（初始化为无效值） */
	};
	struct atbm_vif* priv;
	int ret = 0;
	struct ieee80211_sta *sta;
	bool tid_update = 0;  /* 是否需要通知 STA 有缓冲数据 */
	
	/* 1. 验证 VIF 状态 */
	/* 从发送信息中获取 VIF 指针，转换为驱动层 VIF 结构 */
	priv = ABwifi_get_vif_from_ieee80211(t.tx_info->control.vif);
	if (!priv) {
		atbm_printk_err("[TX]:vif is NULL 2\n");
		goto drop;  /* VIF 不存在，跳转到错误处理 */
	}
	
	/* 检查 VIF 是否已启用 */
	if (atomic_read(&priv->enabled) == 0) {
		atbm_printk_err("[TX]:vif not enable\n");
		goto drop;  /* VIF 未启用，跳转到错误处理 */
	}
	
	/* 设置接口 ID 和 STA 私有数据指针 */
	t.txpriv.if_id = priv->if_id;
	t.sta_priv = (struct atbm_sta_priv*)&t.tx_info->control.sta->drv_priv;

	/* 2. 验证队列索引 */
	/* 检查队列索引是否有效（必须 < 4，对应 4 个 WMM 队列：VO、VI、BE、BK） */
	if (WARN_ON(t.queue >= 4))
		goto drop;  /* 队列索引无效，跳转到错误处理 */

	/* 3. 计算链路 ID */
	/* 根据目标地址、接口类型、多链路信息等计算 raw_link_id 和 link_id */
	ret = atbm_tx_h_calc_link_ids(priv, &t);
	if (ret)
		goto drop;  /* 链路 ID 计算失败，跳转到错误处理 */
	
	/* 4. 处理非 802.3 帧（管理帧或控制帧） */
	/*
	 * 非 802.3 帧来自内部或 hostapd，包括管理帧（Beacon、Probe Request/Response、
	 * Authentication、Association 等）和控制帧（ACK、RTS、CTS 等）
	 */
	if (!(t.tx_info->flags & IEEE80211_TX_CTL_8023)) {
		struct ieee80211_hdr* frame = (struct ieee80211_hdr*)skb->data;
		
#ifdef CONFIG_PM
		/* 认证帧处理：延迟 suspend，防止在认证过程中系统进入 suspend */
		if (ieee80211_is_auth(frame->frame_control)) {
			atbm_printk_pm("[TX]:authen, delay suspend\n");
			atbm_pm_stay_awake(&hw_priv->pm_state, 5 * HZ);  /* 延迟 suspend 5 秒 */
		}
#endif

		/* 去认证帧处理：打印日志 */
		if (ieee80211_is_deauth(frame->frame_control)) {
			atbm_printk_pm("[TX]:[%d]:deatuhen[%pM]\n", priv->if_id, ieee80211_get_DA(frame));	
		}
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		if (ieee80211_is_mgmt(frame->frame_control)) {
			struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *)frame;
			u16 status_code = 0;
			u16 reason_code = 0;
			if (ieee80211_is_auth(mgmt->frame_control)) {
				status_code = mgmt->u.auth.status_code;
			} else if (ieee80211_is_deauth(mgmt->frame_control) ||
						ieee80211_is_disassoc(mgmt->frame_control)) {
				reason_code = mgmt->u.deauth.reason_code;
			} else if (ieee80211_is_assoc_resp(mgmt->frame_control) ||
						ieee80211_is_reassoc_resp(mgmt->frame_control)) {
				status_code = mgmt->u.assoc_resp.status_code;
			}

			atbm_wifi_log_mgmt_record(priv->mode, ieee80211_get_DA(frame), mgmt->frame_control & 0xF0, FRAME_ACTION_SEND, status_code, reason_code);
		} else if (unlikely(skb->protocol == cpu_to_be16(ETH_P_PAE))) {
			chr_wifi_write_log(
				"[SEND] EAPOL to ["ATBM_MACSTR"] skb_len:%u\n", 
				ATBM_MAC2STR(ieee80211_get_DA(frame)),skb->len);
		}
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		/* 电源管理处理：检查 STA 是否处于睡眠状态，决定是否需要唤醒 */
		atbm_tx_h_pm(priv, &t);
	}
	
#ifdef CONFIG_ATBM_SUPPORT_P2P
#ifdef ATBM_P2P_CHANGE
	/* 5. P2P 帧处理（如果启用 P2P 功能） */
	/* 解析 P2P Action 帧，用于 P2P 功能的状态跟踪和处理 */
	atbm_parase_p2p_action_frame(priv,skb,true);
#endif
#endif
	
	/* 6. 电源管理状态更新和队列入队（加锁保护） */
	/* 获取 STA 指针（RCU 保护，用于后续的缓冲状态通知） */
	sta = rcu_dereference(t.tx_info->control.sta);
	
	/* 加锁：保护电源管理状态和队列入队操作的原子性 */
	spin_lock_bh(&priv->ps_state_lock);
	{
		/* 6.1 电源管理状态更新 */
		/* 更新组播缓冲状态和链路缓冲状态，返回是否需要通知 STA 有缓冲数据 */
		tid_update = atbm_tx_h_pm_state(priv, &t);
		
		/* 6.2 数据包入队 */
		/* 将 skb 放入发送队列，队列索引为 t.queue（0-3） */
		/* 如果入队失败（返回非 0），触发 BUG_ON（严重错误，不应该发生） */
		BUG_ON(atbm_queue_put(&hw_priv->tx_queue[t.queue],
				t.skb, &t.txpriv));
	}
	/* 解锁 */
	spin_unlock_bh(&priv->ps_state_lock);

	/* 7. 通知 STA 缓冲状态（如果需要） */
	/* 如果 tid_update == true 且 STA 存在，通知 mac80211 层该 TID 有缓冲数据 */
	/* 用于 PS-Poll 或 U-APSD 机制，STA 可以通过 PS-Poll 或触发帧获取缓冲数据 */
	if (tid_update && sta)
		ieee80211_sta_set_buffered(sta,
				t.txpriv.tid, true);
	
	/* 8. 触发硬件接口发送 */
	/* 根据接口类型（USB/SDIO）调用相应的发送函数 */
	/* 如果接口支持直接发送，直接调用发送函数；否则唤醒后台线程进行发送 */
	atbm_tx_hif_xmit(hw_priv);

	return;  /* 发送成功，返回 */

drop:
	/* 错误处理：释放 skb 并通知 mac80211 层发送失败 */
    t.txpriv.if_id = -1;  /* 设置接口 ID 为无效值 */
	atbm_skb_dtor(hw_priv, skb, &t.txpriv);  /* 释放 skb 并通知 mac80211 层 */
	return;  /* 发送失败，返回 */
}

/**
 * @brief mac80211 层发送回调函数
 * 
 * @details 此函数是 mac80211 层发送回调，接收来自 mac80211 层的发送请求。
 *          在调用实际的发送处理函数之前，会检查是否需要 TCP ACK 卸载处理。
 * 
 * **处理流程**:
 * 1. **TCP ACK 卸载检查**（如果启用 CONFIG_TCP_ACK_OFFLOAD）:
 *    - 调用 atbm_tcpack_offload_tx_check() 检查是否为 TCP ACK 包
 *    - 如果是 TCP ACK 包且卸载成功，直接返回（不进行实际发送）
 * 2. **调用实际发送处理**: 调用 __atbm_tx() 进行实际的发送处理
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param dev 指向 ieee80211_hw 结构体的指针，包含硬件设备信息
 * @param skb 指向要发送的网络数据包的指针
 * 
 * @note 此函数由 mac80211 层调用，是驱动层发送的入口点
 * @note TCP ACK 卸载可以减轻驱动层的处理负担，提高性能
 * 
 * @see __atbm_tx() - 实际的发送处理函数
 * @see atbm_tcpack_offload_tx_check() - TCP ACK 卸载检查函数
 */
void atbm_tx(struct ieee80211_hw* dev, struct sk_buff* skb)
{

#ifdef CONFIG_TCP_ACK_OFFLOAD
	if (atbm_tcpack_offload_tx_check(dev->priv,skb)) {
		return ;
	} 
#endif //CONFIG_TCP_ACK_OFFLOAD

	__atbm_tx(dev, skb);

}

static int atbm_handle_pspoll(struct atbm_vif *priv,
				struct sk_buff *skb)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	struct ieee80211_sta *sta;
	struct ieee80211_pspoll *pspoll =
		(struct ieee80211_pspoll *) skb->data;
	int link_id = 0;
	u32 pspoll_mask = 0;
	int drop = 1;
	int i;

	if (priv->join_status != ATBM_APOLLO_JOIN_STATUS_AP)
		goto done;
	if (memcmp(priv->vif->addr, pspoll->bssid, ETH_ALEN))
		goto done;

	rcu_read_lock();
	sta = ieee80211_find_sta(priv->vif, pspoll->ta);
	if (sta) {
		struct atbm_sta_priv *sta_priv;
		sta_priv = (struct atbm_sta_priv *)&sta->drv_priv;
		link_id = sta_priv->link_id;
		pspoll_mask = BIT(sta_priv->link_id);
	}
	rcu_read_unlock();
	if (!link_id)
		goto done;

	priv->pspoll_mask |= pspoll_mask;
	drop = 0;

	/* Do not report pspols if data for given link id is
	 * queued already. */
	for (i = 0; i < 4; ++i) {
		if (atbm_queue_get_num_queued(priv,
				&hw_priv->tx_queue[i],
				pspoll_mask)) {
			atbm_bh_wakeup(hw_priv);
			drop = 1;
			break;
		}
	}
	txrx_printk( "[RX] PSPOLL: %s\n", drop ? "local" : "fwd");
done:
	return drop;
}

/* ******************************************************************** */
/**
 * @brief 速率状态更新函数
 * 
 * @details 更新 STA 的速率状态信息，用于速率控制算法。此函数从硬件返回的
 *          速率表中提取速率信息，并更新到 STA 结构中，供 mac80211 层使用。
 * 
 * **处理流程**:
 * 1. **获取 STA 指针**:
 *    - 从 priv->linked_sta[arg->link_id] 获取 STA 指针
 * 
 * 2. **验证 STA 和速率表**:
 *    - 检查 STA 是否为空
 *    - 检查 sta->txs_retrys 是否为空
 *    - 检查 arg->NumOfTxRate 是否等于 sta->n_rates
 * 
 * 3. **更新速率表**:
 *    - 将硬件返回的速率表数据复制到 sta->txs_retrys
 *    - 进行字节序转换（__le16_to_cpu()）
 *    - 复制 NumOfTxRate * 2 + 4 个 u16 值
 * 
 * 4. **通知 mac80211 层**:
 *    - 调用 ieee80211_sta_rate_status(sta) 通知 mac80211 层更新速率状态
 * 
 * **线程上下文**:
 * - 调用上下文: USB 中断上下文或 SDIO 后台线程上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param priv 指向 atbm_vif 结构体的指针，包含虚拟接口信息
 * @param arg 指向 wsm_tx_confirm 结构体的指针，包含发送确认信息
 *            - arg->link_id: 链路 ID
 *            - arg->NumOfTxRate: 速率表数量
 *            - arg->RateTable: 速率表数据指针
 * 
 * @note 此函数由 atbm_tx_confirm_cb() 调用，用于更新速率状态
 * @note 速率状态信息用于速率控制算法，影响后续数据包的发送速率选择
 * @note 如果 STA 或速率表无效，函数会直接返回，不进行更新
 * 
 * @see atbm_tx_confirm_cb() - TX 确认回调函数
 * @see ieee80211_sta_rate_status() - mac80211 层速率状态更新函数
 */
static void atbm_tx_rate_status(struct atbm_vif *priv,struct wsm_tx_confirm *arg)
{
	struct ieee80211_sta *sta;
	size_t i = 0;
	u16 *rate = (u16*)arg->RateTable;
	
	sta = rcu_dereference(priv->linked_sta[arg->link_id]);

	if(unlikely(sta == NULL)){
		return;
	}
	if(unlikely(sta->txs_retrys == NULL)){
		return;
	}
	if(unlikely(arg->NumOfTxRate != sta->n_rates)){
		return;
	}
	
	for(i = 0;i < (arg->NumOfTxRate * 2 + 4); i++){
		sta->txs_retrys[i] = __le16_to_cpu(rate[i]);
	}
        
    
    
      
	ieee80211_sta_rate_status(sta);
}
/**
 * @brief TX 确认回调函数
 * 
 * @details 硬件发送确认回调函数，处理硬件发送完成通知，包括成功、失败、重传等。
 *          此函数从发送队列中获取对应的数据包，处理发送状态，并通知 mac80211 层。
 * 
 * **处理流程**:
 * 1. **获取队列和 VIF**:
 *    - 从 packetID 获取队列 ID（atbm_queue_get_queue_id(arg->packetID)）
 *    - 从 if_id 获取 VIF 指针（ABwifi_hwpriv_to_vifpriv(hw_priv, arg->if_id)）
 * 
 * 2. **验证队列和 VIF**:
 *    - 检查队列 ID 是否小于 4
 *    - 检查 VIF 是否为空或已停止
 * 
 * 3. **处理重传请求**（如果启用 CONFIG_SUPPORT_LMC_REQUEUE）:
 *    - 如果 arg->status == WSM_REQUEUE 且 arg->flags & WSM_TX_STATUS_REQUEUE:
 *      - 发送挂起/恢复命令（atbm_suspend_resume()）
 *      - 重新入队数据包（atbm_queue_requeue()）
 *      - 处理组播缓冲状态
 *      - 返回
 * 
 * 4. **从队列获取数据包**:
 *    - 调用 atbm_queue_get_skb() 从队列获取 skb 和 txpriv
 * 
 * 5. **处理速率状态**:
 *    - 如果 arg->NumOfTxRate > 0:
 *      - 调用 atbm_tx_rate_status() 更新速率状态
 * 
 * 6. **处理发送状态**:
 *    - 如果发送失败（arg->status != 0）:
 *      - 打印错误信息
 *    - 如果发送成功:
 *      - 更新统计信息
 * 
 * 7. **释放数据包**:
 *    - 调用 atbm_skb_dtor() 释放 skb 并通知 mac80211 层
 * 
 * 8. **通知 STA 缓冲状态**:
 *    - 如果 txpriv->tid 有效，调用 ieee80211_sta_set_buffered() 通知 STA 缓冲状态
 * 
 * **线程上下文**:
 * - 调用上下文: USB 中断上下文或 SDIO 后台线程上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，包含硬件私有数据
 * @param arg 指向 wsm_tx_confirm 结构体的指针，包含发送确认信息
 *            - arg->packetID: 包 ID（用于查找队列和数据包）
 *            - arg->if_id: 接口 ID
 *            - arg->link_id: 链路 ID
 *            - arg->status: 发送状态（0 表示成功）
 *            - arg->ackFailures: ACK 失败次数
 *            - arg->NumOfTxRate: 速率表数量
 *            - arg->RateTable: 速率表数据指针
 *            - arg->flags: 发送标志
 * 
 * @note 此函数由硬件发送确认中断或回调触发
 * @note 重传请求（REQUEUE）用于处理 STA 睡眠场景
 * @note 速率状态更新用于速率控制算法
 * 
 * @see atbm_queue_get_skb() - 从队列获取数据包函数
 * @see atbm_tx_rate_status() - 速率状态更新函数
 * @see atbm_skb_dtor() - SKB 析构函数
 * @see atbm_suspend_resume() - 挂起/恢复函数
 * @see atbm_queue_requeue() - 重新入队函数
 */
#ifdef CONFIG_ATBM_GET_TP_RATE
static void atbm_tp_fb_note_tx_ack(struct sta_info *sta, u32 len)
{
	u32 now_j = (u32)jiffies;

	sta->tp_fb_tx_bytes_ok_total += len;
	if (!sta->tp_fb_boot_valid) {
		sta->tp_fb_boot_valid = 1;
		sta->tp_fb_boot_bytes = sta->tp_fb_tx_bytes_ok_total;
		sta->tp_fb_boot_jiffies = now_j;
	} else if (sta->tp_fb_last_ack_jiffies &&
		   time_after(now_j, sta->tp_fb_last_ack_jiffies + HZ)) {
		sta->tp_fb_boot_bytes = sta->tp_fb_tx_bytes_ok_total;
		sta->tp_fb_boot_jiffies = now_j;
		sta->tp_fb_inited = 0;
	}
	sta->tp_fb_last_ack_jiffies = now_j;

	if (!sta->tp_fb_sample_valid) {
		sta->tp_fb_sample_valid = 1;
		sta->tp_fb_sample_bytes = sta->tp_fb_tx_bytes_ok_total;
		sta->tp_fb_sample_jiffies = now_j;
	} else {
		u32 sample_ms = jiffies_to_msecs(now_j - sta->tp_fb_sample_jiffies);

		if (sample_ms >= 300) {
			u64 delta = sta->tp_fb_tx_bytes_ok_total - sta->tp_fb_sample_bytes;

			sta->tp_fb_sample_kbps = (u32)div_u64(delta * 8, sample_ms);
			sta->tp_fb_sample_bytes = sta->tp_fb_tx_bytes_ok_total;
			sta->tp_fb_sample_jiffies = now_j;
		}
	}
}
#endif

void atbm_tx_confirm_cb(struct atbm_common *hw_priv,
			  struct wsm_tx_confirm *arg)
{
	u8 queue_id = atbm_queue_get_queue_id(arg->packetID);
	struct atbm_queue *queue = &hw_priv->tx_queue[queue_id];
	struct sk_buff *skb;
	const struct atbm_txpriv *txpriv;
	struct atbm_vif *priv;
	int tx_count;
	u8 ht_flags;

	txrx_printk( "[TX] TX confirm: %d, %d.\n",
		arg->status, arg->ackFailures);
	if(queue_id >= 4){
		atbm_printk_tx("atbm_tx_confirm_cb %d\n",queue_id);
	}
	if(WARN_ON(!queue)){
		atbm_printk_err("atbm_tx_confirm_cb queue %p\n",queue);
		return;
	}

	priv = ABwifi_hwpriv_to_vifpriv(hw_priv, arg->if_id);
	if (unlikely(!priv)){
		atbm_printk_err("[confirm]:arg_if_id %d\n",arg->if_id);
		return;
	}
	if (unlikely(priv->mode == NL80211_IFTYPE_UNSPECIFIED)) {
		/* STA is stopped. */
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		return;
	}

	if (WARN_ON(queue_id >= 4)) {
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		return;
	}
	
	if (arg->status)
		txrx_printk( "TX failed: %d.\n",
				arg->status);

#ifdef CONFIG_SUPPORT_LMC_REQUEUE
	if ((arg->status == WSM_REQUEUE) &&
	    (arg->flags & WSM_TX_STATUS_REQUEUE)) {
		/* "Requeue" means "implicit suspend" */
		struct wsm_suspend_resume suspend = {
			.link_id = arg->link_id,
			.stop = 1,
			.multicast = !arg->link_id,
			.if_id = arg->if_id,
		};
		atbm_suspend_resume(priv, &suspend);
		atbm_printk_warn("Requeue for link_id %d (try %d)."
			" STAs asleep: 0x%.8X\n",
			arg->link_id,
			atbm_queue_get_generation(arg->packetID) + 1,
			priv->sta_asleep_mask);
		atbm_printk_debug("<WARNING> %s 111\n",__func__);
		WARN_ON(atbm_queue_requeue(queue,
				arg->packetID, true));
		spin_lock_bh(&priv->ps_state_lock);
		if (!arg->link_id) {
			priv->buffered_multicasts = true;
			if (priv->sta_asleep_mask) {
				atbm_hw_priv_queue_work(hw_priv,
					&priv->multicast_start_work);
			}
		}
		spin_unlock_bh(&priv->ps_state_lock);
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	} else
#endif
	if (!WARN_ON(atbm_queue_get_skb(
			queue, arg->packetID, &skb, &txpriv))) {
		struct ieee80211_tx_info *tx = IEEE80211_SKB_CB(skb);
		tx_count = arg->ackFailures;
		ht_flags = 0;
		
		//if (priv->association_mode.greenfieldMode)
			//ht_flags |= IEEE80211_TX_RC_GREEN_FIELD;

		if (likely(!arg->status)) {
			struct ieee80211_sta *pubsta;

			tx->flags |= IEEE80211_TX_STAT_ACK;
			priv->cqm_tx_failure_count = 0;
			++tx_count;
			atbm_debug_txed(priv);
			pubsta = tx->control.sta;
#ifdef CONFIG_ATBM_GET_TP_RATE
			if (!pubsta && arg->link_id < ARRAY_SIZE(priv->linked_sta))
				pubsta = rcu_dereference(priv->linked_sta[arg->link_id]);
			if (pubsta)
				atbm_tp_fb_note_tx_ack(container_of(pubsta, struct sta_info, sta),
						       skb->len);
#endif /* CONFIG_ATBM_GET_TP_RATE */
			if (arg->flags & WSM_TX_STATUS_AGGREGATION) {
				/* Should report aggregation to mac80211:
				 * it can help  minstrel_ht  calc fit rate*/
				//tx->flags |= IEEE80211_TX_STAT_AMPDU;
				//tx->status.ampdu_len=hw_priv->wsm_txframe_num;
				//tx->status.ampdu_ack_len=(hw_priv->wsm_txframe_num-arg->ackFailures);
				atbm_debug_txed_agg(priv);
			}
		} else {
		}
		/*
		*rate status
		*/
		if(arg->flags & BIT(8)){
			atbm_tx_rate_status(priv,arg);
		}
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		atbm_queue_remove(queue, arg->packetID);
	}else{
		atbm_printk_err("[confirm]:<warning>\n");
		atbm_priv_vif_list_read_unlock(&priv->vif_lock);
	}
}

static void atbm_notify_buffered_tx(struct atbm_vif *priv,
			       struct sk_buff *skb, int link_id, int tid)
{
	u8 *buffered;
	u8 still_buffered = 0;
	struct ieee80211_tx_info *tx_info = IEEE80211_SKB_CB(skb);

	tx_info->control.sta = priv->linked_sta[link_id];
	
	if (link_id && tid < ATBM_APOLLO_MAX_TID) {
		buffered = priv->link_id_db[link_id - 1].buffered;

		spin_lock_bh(&priv->ps_state_lock);
		if (!WARN_ON(!buffered[tid]))
			still_buffered = --buffered[tid];
		spin_unlock_bh(&priv->ps_state_lock);

		if (!still_buffered && tid < ATBM_APOLLO_MAX_TID) {
			if (tx_info->control.sta)
				ieee80211_sta_set_buffered(tx_info->control.sta, tid, false);
		}
	}
}
/**
 * @brief SKB 析构函数
 * 
 * @details 释放发送完成的数据包，并通知 mac80211 层发送状态。
 *          此函数清理发送相关的状态信息，并调用 mac80211 层的发送状态函数。
 * 
 * **处理流程**:
 * 1. **获取 VIF 指针**:
 *    - 从 txpriv->if_id 获取 VIF 指针（__ABwifi_hwpriv_to_vifpriv()）
 * 
 * 2. **清理发送信息**:
 *    - 加锁 rcu_read_lock()
 *    - 清除 tx_info->control.sta = NULL
 * 
 * 3. **通知缓冲状态**:
 *    - 如果 priv 不为空，调用 atbm_notify_buffered_tx() 通知缓冲状态
 * 
 * 4. **通知 mac80211 层**:
 *    - 调用 atbm_ieee80211_tx_status() 通知 mac80211 层发送状态
 * 
 * 5. **解锁**:
 *    - 解锁 rcu_read_unlock()
 * 
 * **线程上下文**:
 * - 调用上下文: USB 中断上下文或 SDIO 后台线程上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，包含硬件私有数据
 * @param skb 指向要释放的网络数据包的指针
 * @param txpriv 指向 atbm_txpriv 结构体的指针，包含发送私有信息
 *               - txpriv->if_id: 接口 ID
 *               - txpriv->raw_link_id: 原始链路 ID
 *               - txpriv->tid: TID
 * 
 * @note 此函数由 atbm_tx_confirm_cb() 或 __atbm_tx() 的错误处理路径调用
 * @note 此函数会通知 mac80211 层发送状态，mac80211 层会释放 skb
 * 
 * @see atbm_tx_confirm_cb() - TX 确认回调函数
 * @see __atbm_tx() - 驱动层发送处理函数
 * @see atbm_ieee80211_tx_status() - mac80211 层发送状态函数
 * @see atbm_notify_buffered_tx() - 通知缓冲状态函数
 */
void atbm_skb_dtor(struct atbm_common *hw_priv,
		     struct sk_buff *skb,
		     const struct atbm_txpriv *txpriv)
{
	struct atbm_vif *priv =
		__ABwifi_hwpriv_to_vifpriv(hw_priv, txpriv->if_id);
	struct ieee80211_tx_info *tx_info = IEEE80211_SKB_CB(skb);
	
	rcu_read_lock();
	tx_info->control.sta = NULL;

	if(priv)
		atbm_notify_buffered_tx(priv, skb,txpriv->raw_link_id, txpriv->tid);
	atbm_ieee80211_tx_status(hw_priv->hw,skb);
	rcu_read_unlock();
}

/**
 * @brief 驱动层接收回调函数
 * 
 * @details 此函数是驱动层的接收回调，处理接收到的 802.11 帧，验证 VIF 状态和模式，
 *          处理加密包（硬件解密后的 IV/ICV 去除），并调用 mac80211 层接收函数。
 * 
 * **处理流程**:
 * 1. **验证 VIF 状态**: 检查 priv->mode 是否为 NL80211_IFTYPE_UNSPECIFIED（已停止）
 * 2. **根据 join_status 处理**:
 *    - ATBM_APOLLO_JOIN_STATUS_STA_LISTEN: 监听模式 → 设置 RX_FLAG_STA_LISTEN
 *    - ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR: 监控模式 → 调用 ieee80211_rx()
 *    - ATBM_APOLLO_JOIN_STATUS_PASSIVE: 被动模式（扫描）
 *    - 其他: 正常接收模式
 * 3. **接收状态处理**: 检查 arg->status（MIC 失败、无密钥等）
 * 4. **加密包处理（硬件解密）**: 如果硬件已解密且是组播密钥，去除 IV 和 ICV
 * 5. **调用 mac80211 层**: 调用 ieee80211_rx() 提交到 mac80211 层
 * 
 * **加密包 IV/ICV 去除（硬件解密）**:
 * - 处理条件: CONFIG_ATBM_SUPPORT_REKEY 宏定义启用
 * - 硬件已解密: WSM_RX_STATUS_ENCRYPTION(arg->flags)
 * - 是组播密钥: arg->flags & WSM_RX_STATUS_GROUP_KEY
 * - 解密成功: arg->status == 0
 * - IV/ICV 长度:
 *   - TKIP: iv_len = 8 字节, icv_len = 4 + 8 = 12 字节（包含 MIC）
 *   - CCMP (AES): iv_len = 8 字节, icv_len = 8 字节
 * 
 * **线程上下文**:
 * - 调用上下文: tasklet 或软中断上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **队列切换**:
 * - 无直接队列切换，数据通过 mac80211 层处理
 * 
 * @param priv 指向 atbm_vif 结构体的指针，包含虚拟接口信息
 * @param arg 指向 wsm_rx 结构体的指针，包含接收状态、信道、速率、RSSI、标志等
 * @param skb_p 指向 sk_buff 指针的指针，包含接收到的 802.11 帧数据
 * 
 * @note 此函数在 tasklet 或软中断上下文中被调用
 * @note 如果 VIF 状态异常或接收状态错误，会丢弃数据包
 * @note 硬件解密后的 IV/ICV 去除仅针对组播密钥且解密成功的情况
 * 
 * @see ieee80211_rx() - mac80211 层接收入口函数
 * @see atbm_rx_80211_mpdu_bh_cb() - 802.11 数据帧处理函数
 * @see atbm_rx_8023_framme_bh_cb() - 802.3 数据帧处理函数
 */
void atbm_rx_cb(struct atbm_vif *priv,
		  struct wsm_rx *arg,
		  struct sk_buff **skb_p)
{
#ifdef CONFIG_PM
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
#endif
	struct sk_buff *skb = *skb_p;
	struct ieee80211_rx_status *hdr = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *frame = (struct ieee80211_hdr *)skb->data;
	struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *)skb->data;
	char* da, * sa, * bssid;
#ifdef CONFIG_PM
	unsigned long grace_period;
#endif	
	if (unlikely(priv->mode == NL80211_IFTYPE_UNSPECIFIED)) {
		/* STA is stopped. */
		atbm_printk_err("priv->mode == NL80211_IFTYPE_UNSPECIFIED,seq(%x)\n",frame->seq_ctrl);
		goto drop;
	}
	atbm_debug_rxed(priv);
#ifdef CONFIG_IEEE80211_SPECIAL_FILTER
	if(unlikely(WSM_RX_STATUS_FILTER_FRAME&arg->flags)){
		*skb_p = ieee80211_special_queue_package(priv->vif,skb);
		return;
	}
#endif
	if(priv->vif->type == NL80211_IFTYPE_AP || priv->vif->type == NL80211_IFTYPE_P2P_GO){
		bssid = frame->addr1;
		sa = frame->addr2;
		da = frame->addr3;
	}else{
		da = frame->addr1;
		bssid = frame->addr2;
		sa = frame->addr3;
		
	}

	/*
	*process other frame
	*/
	switch(priv->join_status){
#ifdef CONFIG_ATBM_STA_LISTEN
		case ATBM_APOLLO_JOIN_STATUS_STA_LISTEN:
		atbm_printk_debug("listen mode\n");
		/*
		*receive listen
		*/
		hdr->flag |= RX_FLAG_STA_LISTEN;
		atbm_fallthrough;
#endif
	case ATBM_APOLLO_JOIN_STATUS_SIMPLE_MONITOR:
		atbm_printk_debug("monitor mode\n");
		/*
		*receive monitor
		*/
		atbm_ieee80211_rx(priv->hw, skb);
		*skb_p = NULL;
		return;
	case ATBM_APOLLO_JOIN_STATUS_PASSIVE:
//		atbm_printk_err("passive mode ,scan\n");
	case ATBM_APOLLO_JOIN_STATUS_MONITOR:
		atbm_printk_debug("p2p listen\n");
		atbm_fallthrough;		
		/*connnected mode*/
	case ATBM_APOLLO_JOIN_STATUS_AP:
	case ATBM_APOLLO_JOIN_STATUS_IBSS:
		if (unlikely(ieee80211_is_pspoll(frame->frame_control))){
			if (atbm_handle_pspoll(priv, skb))
			{
				goto drop;
			}
		}
		atbm_fallthrough;
	case ATBM_APOLLO_JOIN_STATUS_STA:
		if (unlikely(arg->status)) {
            struct sta_info *sta;

			char *da,*sa,*bssid;
 			//struct ieee80211_sub_if_data * sdata = vif_to_sdata(priv->vif);
 			if(priv->vif->type == NL80211_IFTYPE_AP || priv->vif->type == NL80211_IFTYPE_P2P_GO){
				bssid = frame->addr1;
				sa = frame->addr2;
				da = frame->addr3;
			}else{
				da = frame->addr1;
				bssid = frame->addr2;
				sa = frame->addr3;
			}
		
            sta = (struct sta_info *)sta_info_get_rx(vif_to_sdata(priv->vif), frame->addr2);
            if(sta){
					if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA_LISTEN)
                    	atbm_printk_limit("[%s Rx]:da:[%pM] sa:[%pM] bssid:[%pM],PTK[%p],FLAGS[%lx],skb->len[%d]\n",
                            vif_to_sdata(priv->vif)->name,da,sa,bssid,sta->ptk,sta->_flags,skb->len);
            }else {
					if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA_LISTEN)
                    	atbm_printk_limit("[%s RX]:[%pM] is not assoctiated with us\n",
                                    vif_to_sdata(priv->vif)->name,frame->addr2);
            }
			/*
			*PMF:
			*drop the frame which decrypted fail
			*/
			if(sta && test_sta_flag(sta, WLAN_STA_MFP)){
				if(atbm_ieee80211_is_robust_mgmt_frame(skb) == true){
					 atbm_printk_limit("[RX]:drop PMF\n");
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
					 atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_FAILED, "[RX]:drop PMF "ATBM_MACSTR"\n", ATBM_MAC2STR(frame->addr2));
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
					 goto drop;
				}
			}
           
            if (arg->status == WSM_STATUS_MICFAILURE) {
					if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA_LISTEN)
                   	 atbm_printk_limit( "[RX] MIC failure. ENCRYPTION [%d],da:[%pM] sa:[%pM] bssid:[%pM]\n",
                            WSM_RX_STATUS_ENCRYPTION(arg->flags),da,sa,bssid);
                    hdr->flag |= RX_FLAG_MMIC_ERROR;
            } else if (arg->status == WSM_STATUS_NO_KEY_FOUND) {
					if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA_LISTEN)
                    	atbm_printk_limit( "[RX] No key found.ENCRYPTION [%d]da:[%pM] sa:[%pM] bssid:[%pM]\n",
                                    WSM_RX_STATUS_ENCRYPTION(arg->flags),da,sa,bssid);
                            hdr->flag |= RX_FLAG_UNKOWN_STA_FRAME;
                    if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_AP){
                            goto drop;
                    }
            } else {
            	if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA_LISTEN)
                    atbm_printk_limit("[RX] Receive failure: %d.ENCRYPTION [%d]da:[%pM] sa:[%pM] bssid:[%pM],fc(%x)\n",
                            arg->status,WSM_RX_STATUS_ENCRYPTION(arg->flags),da,sa,bssid,mgmt->frame_control);
                    hdr->flag |= RX_FLAG_UNKOWN_STA_FRAME;
                    if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_AP){
                            goto drop;
                    }
            }
	 	}
#ifdef CHKSUM_HW_SUPPORT
		else {
			if (arg->flags & WSM_RX_STATUS_CHKSUM_ERROR){
				hdr->flag &=~RX_FLAG_HW_CHKSUM_ERROR;
				hdr->flag |= RX_FLAG_HW_CHKSUM_ERROR;
			}else{
				hdr->flag &=~RX_FLAG_HW_CHKSUM_ERROR;
			}
		}	
#endif
		if(WSM_RX_STATUS_ENCRYPTION(arg->flags)){
			if(ieee80211_has_protected(frame->frame_control))
				hdr->flag |= RX_FLAG_DECRYPTED;
			else {
				atbm_printk_limit("[RX]: open frame decrypted[%x]?\n",frame->frame_control);
			}
#ifdef CONFIG_ATBM_SUPPORT_REKEY
            if((arg->flags & WSM_RX_STATUS_GROUP_KEY) && (arg->status == 0)){
                size_t iv_len = 0, icv_len = 0;
                size_t hdrlen = ieee80211_hdrlen(frame->frame_control);

                switch (WSM_RX_STATUS_ENCRYPTION(arg->flags)) {
                case WSM_RX_STATUS_TKIP:
                    iv_len = 8 /* TKIP_IV_LEN */;
                    icv_len = 4 /* TKIP_ICV_LEN */
                        + 8 /*MICHAEL_MIC_LEN*/;
                    break;
                case WSM_RX_STATUS_AES:
                    iv_len = 8 /* CCMP_HDR_LEN */;
                    icv_len = 8 /* CCMP_MIC_LEN */;
                    break;
                default:
                    WARN_ON("Unknown encryption type");
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
                    atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_FAILED, "Unknown encryption type %d\n", WSM_RX_STATUS_ENCRYPTION(arg->flags));
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
                    goto drop;
                }

                if (skb->len < hdrlen + iv_len + icv_len) {
                    atbm_printk_warn("Mailformed SDU rx'ed.Size is lesser than crypto headers.\n");
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
                    atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_FAILED, "Mailformed SDU rx'ed.Size is lesser than crypto headers. %d %d %d %d\n", 
                        skb->len, hdrlen, iv_len, icv_len);
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
                    goto drop;
                }

                /* Remove IV, ICV and MIC */
                atbm_skb_trim(skb, skb->len - icv_len);
                memmove(skb->data + iv_len, skb->data, hdrlen);
                atbm_skb_pull(skb, iv_len);

                hdr->flag |= RX_FLAG_SKIP_KEY | RX_FLAG_DECRYPTED;
            }
#endif
		}else {
			if(ieee80211_has_protected(frame->frame_control)){
				atbm_printk_err("[RX]:fc[%x],da[%pM],sa[%pM],bssid[%pM] need sw decrypted?\n",mgmt->frame_control,da,sa,bssid);
				
	//			frame_hexdump("recv skb:", skb->data, skb->len);
				
			}
		}

		if (arg->status == WSM_STATUS_MICFAILURE) {
			hdr->flag |= RX_FLAG_IV_STRIPPED;
		}
#ifdef CONFIG_PM

		/* Stay awake for 1sec. after frame is received to give
		 * userspace chance to react and acquire appropriate
		 * wakelock. */
		if (ieee80211_is_auth(frame->frame_control))
			grace_period = 5 * HZ;
		else if (ieee80211_is_deauth(frame->frame_control))
			grace_period = 5 * HZ;
		else 
			grace_period = 0;
		if(grace_period != 0)
			atbm_pm_stay_awake(&hw_priv->pm_state, grace_period);
#endif

#ifdef CONFIG_ATBM_SUPPORT_P2P
#ifdef ATBM_P2P_CHANGE	
			atbm_parase_p2p_action_frame(priv,skb,false);
			atbm_parase_p2p_scan_resp(priv,skb);
#endif
#endif

		atbm_ieee80211_rx(priv->hw, skb);
		*skb_p = NULL;
		return;
	default:
		atbm_printk_err("mode err\n");
		goto drop;
	}
drop:
	/* TODO: update failure counters */
	return;
}

/* ******************************************************************** */
/* Security								*/

int atbm_alloc_key(struct atbm_common *hw_priv)
{
	int idx;

	idx = ffs(~hw_priv->key_map) - 1;
	if (idx < 0 || idx > WSM_KEY_MAX_INDEX)
		return -1;

	hw_priv->key_map |= BIT(idx);
	hw_priv->keys[idx].entryIndex = idx;
	return idx;
}

void atbm_free_key(struct atbm_common *hw_priv, int idx)
{
	if((hw_priv->key_map & BIT(idx))){
		memset(&hw_priv->keys[idx], 0, sizeof(hw_priv->keys[idx]));
		hw_priv->key_map &= ~BIT(idx);
	}
}

void atbm_free_keys(struct atbm_common *hw_priv)
{
	memset(&hw_priv->keys, 0, sizeof(hw_priv->keys));
	hw_priv->key_map = 0;
}
#ifdef CONFIG_ATBM_SUPPORT_IBSS
int atbm_upload_keys(struct atbm_vif *priv)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	int idx, ret = 0;

	for (idx = 0; idx <= WSM_KEY_MAX_IDX; ++idx)
		if (hw_priv->key_map & BIT(idx)) {
			ret = wsm_add_key(hw_priv, &hw_priv->keys[idx], priv->if_id);
			if (ret < 0)
				break;
		}
	return ret;
}
#endif
