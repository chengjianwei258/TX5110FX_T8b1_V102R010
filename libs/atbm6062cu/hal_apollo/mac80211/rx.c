/*
 * Copyright 2002-2005, Instant802 Networks, Inc.
 * Copyright 2005-2006, Devicescape Software, Inc.
 * Copyright 2006-2007	Jiri Benc <jbenc@suse.cz>
 * Copyright 2007-2010	Johannes Berg <johannes@sipsolutions.net>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/jiffies.h>
#include <linux/slab.h>
#include <linux/kernel.h>
#include <linux/skbuff.h>
#include <linux/if_arp.h>
#include <linux/icmp.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/rcupdate.h>
#include <linux/export.h>
#include <net/atbm_mac80211.h>
#include <net/ieee80211_radiotap.h>
#include <net/tcp.h>


#include "ieee80211_i.h"
#include "driver-ops.h"
#include "mesh.h"
#include "wep.h"
#include "wpa.h"
#include "tkip.h"
#include "wme.h"
#include "wapi.h"
#include "rate.h"
#include "twt.h"
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
#include "../wifi_log_snmp.h"
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */


static bool ieee80211_frame_eapol(u8 *data, int len);
/*
 * monitor mode reception
 *
 * This function cleans up the SKB, i.e. it removes all the stuff
 * only useful for monitoring.
 */
static struct sk_buff *remove_monitor_info(struct ieee80211_local *local,
					   struct sk_buff *skb)
{
	if (local->hw.flags & IEEE80211_HW_RX_INCLUDES_FCS) {
		if (likely(skb->len > FCS_LEN))
			__atbm_pskb_trim(skb, skb->len - FCS_LEN);
		else {
			/* driver bug */
			WARN_ON(1);
			atbm_dev_kfree_skb(skb);
			skb = NULL;
		}
	}

	return skb;
}

static inline int should_drop_frame(struct sk_buff *skb,
				    int present_fcs_len)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;

	if (status->flag & (RX_FLAG_FAILED_FCS_CRC | RX_FLAG_FAILED_PLCP_CRC))
		return 1;
	if (unlikely(skb->len < 16 + present_fcs_len))
		return 1;
	if (ieee80211_is_ctl(hdr->frame_control) &&
	    !ieee80211_is_pspoll(hdr->frame_control) &&
	    !ieee80211_is_back_req(hdr->frame_control))
		return 1;
	return 0;
}

static int
ieee80211_rx_radiotap_len(struct ieee80211_local *local,
			  struct ieee80211_rx_status *status)
{
	int len;

	/* always present fields */
	len = sizeof(struct ieee80211_radiotap_header) + 9;

	if (local->hw.flags & IEEE80211_HW_SIGNAL_DBM)
		len += 1;

	if (len & 1) /* padding for RX_FLAGS if necessary */
		len++;

	if (status->flag & RX_FLAG_HT) /* HT info */
		len += 3;

	return len;
}

/*
 * ieee80211_add_rx_radiotap_header - add radiotap header
 *
 * add a radiotap header containing all the fields which the hardware provided.
 */
static void
ieee80211_add_rx_radiotap_header(struct ieee80211_local *local,
				 struct sk_buff *skb,
				 struct ieee80211_rate *rate,
				 int rtap_len)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_radiotap_header *rthdr;
	unsigned char *pos;
	u16 rx_flags = 0;

	rthdr = (struct ieee80211_radiotap_header *)atbm_skb_push(skb, rtap_len);
	memset(rthdr, 0, rtap_len);

	/* radiotap header, set always present flags */
	rthdr->it_present =
		cpu_to_le32((1 << IEEE80211_RADIOTAP_FLAGS) |
			    (1 << IEEE80211_RADIOTAP_CHANNEL) |
			    (1 << IEEE80211_RADIOTAP_ANTENNA) |
			    (1 << IEEE80211_RADIOTAP_RX_FLAGS));
	rthdr->it_len = cpu_to_le16(rtap_len);

	pos = (unsigned char *)(rthdr+1);

	/* the order of the following fields is important */

	/* IEEE80211_RADIOTAP_FLAGS */
	if (local->hw.flags & IEEE80211_HW_RX_INCLUDES_FCS)
		*pos |= IEEE80211_RADIOTAP_F_FCS;
	if (status->flag & (RX_FLAG_FAILED_FCS_CRC | RX_FLAG_FAILED_PLCP_CRC))
		*pos |= IEEE80211_RADIOTAP_F_BADFCS;
	if (status->flag & RX_FLAG_SHORTPRE)
		*pos |= IEEE80211_RADIOTAP_F_SHORTPRE;
	pos++;

	/* IEEE80211_RADIOTAP_RATE */
	if (!rate || status->flag & RX_FLAG_HT) {
		/*
		 * Without rate information don't add it. If we have,
		 * MCS information is a separate field in radiotap,
		 * added below. The byte here is needed as padding
		 * for the channel though, so initialise it to 0.
		 */
		*pos = 0;
	} else {
		rthdr->it_present |= cpu_to_le32(1 << IEEE80211_RADIOTAP_RATE);
		*pos = rate->bitrate / 5;
	}
	pos++;

	/* IEEE80211_RADIOTAP_CHANNEL */
	put_unaligned_le16(status->freq, pos);
	pos += 2;
	if (status->band == IEEE80211_BAND_5GHZ)
		put_unaligned_le16(IEEE80211_CHAN_OFDM | IEEE80211_CHAN_5GHZ,
				   pos);
	else if (status->flag & RX_FLAG_HT)
		put_unaligned_le16(IEEE80211_CHAN_DYN | IEEE80211_CHAN_2GHZ,
				   pos);
	else if (rate && rate->flags & IEEE80211_RATE_ERP_G)
		put_unaligned_le16(IEEE80211_CHAN_OFDM | IEEE80211_CHAN_2GHZ,
				   pos);
	else if (rate)
		put_unaligned_le16(IEEE80211_CHAN_CCK | IEEE80211_CHAN_2GHZ,
				   pos);
	else
		put_unaligned_le16(IEEE80211_CHAN_2GHZ, pos);
	pos += 2;

	/* IEEE80211_RADIOTAP_DBM_ANTSIGNAL */
	if (local->hw.flags & IEEE80211_HW_SIGNAL_DBM) {
		*pos = status->signal;
		rthdr->it_present |=
			cpu_to_le32(1 << IEEE80211_RADIOTAP_DBM_ANTSIGNAL);
		pos++;
	}

	/* IEEE80211_RADIOTAP_LOCK_QUALITY is missing */

	/* IEEE80211_RADIOTAP_ANTENNA */
	*pos = status->antenna;
	pos++;

	/* IEEE80211_RADIOTAP_DB_ANTNOISE is not used */

	/* IEEE80211_RADIOTAP_RX_FLAGS */
	/* ensure 2 byte alignment for the 2 byte field as required */
	if ((pos - (u8 *)rthdr) & 1)
		pos++;
	if (status->flag & RX_FLAG_FAILED_PLCP_CRC)
		rx_flags |= IEEE80211_RADIOTAP_F_RX_BADPLCP;
	put_unaligned_le16(rx_flags, pos);
	pos += 2;

	if (status->flag & RX_FLAG_HT) {
		rthdr->it_present |= cpu_to_le32(1 << IEEE80211_RADIOTAP_MCS);
		*pos++ = IEEE80211_RADIOTAP_MCS_HAVE_MCS |
			 IEEE80211_RADIOTAP_MCS_HAVE_GI |
			 IEEE80211_RADIOTAP_MCS_HAVE_BW;
		*pos = 0;
		if (status->flag & RX_FLAG_SHORT_GI)
			*pos |= IEEE80211_RADIOTAP_MCS_SGI;
		if (status->flag & RX_FLAG_40MHZ)
			*pos |= IEEE80211_RADIOTAP_MCS_BW_40;
		pos++;
		*pos++ = status->rate_idx;
	}
}
#ifdef CONFIG_ATBM_MONITOR_HDR_PRISM
static bool ieee80211_add_rx_prism_header(struct ieee80211_sub_if_data *sdata,
				 struct sk_buff *skb,
				 struct ieee80211_rate *rate)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
	struct ieee80211_prism_header *prism_header;
	size_t hdr_len = ieee80211_hdrlen(hdr->frame_control);
	size_t data_size = skb->len - hdr_len;
	
	if (atbm_skb_headroom(skb) < sizeof(*prism_header) &&
	    atbm_pskb_expand_head(skb, sizeof(*prism_header), 0, GFP_ATOMIC))
		goto fail;
	prism_header = (void *)atbm_skb_push(skb, sizeof(*prism_header));
	memset(prism_header, 0, sizeof(*prism_header));	

	prism_header->msg_code = ieee80211_prism_sniffrm;
	prism_header->msg_len = sizeof(struct ieee80211_prism_header);
	memcpy(prism_header->dev_name,sdata->name,IFNAMSIZ);

	
	prism_header->hosttime.did = ieee80211_prism_sniffrm_hosttime;
	prism_header->hosttime.status = 0;
	prism_header->hosttime.len = 4;
	prism_header->hosttime.data = jiffies;

	
	prism_header->mactime.did = ieee80211_prism_sniffrm_mactime;
	prism_header->mactime.status = 0;
	prism_header->mactime.len = 0;
	prism_header->mactime.data = 0;

	
	prism_header->istx.did = ieee80211_prism_sniffrm_istx;
	prism_header->istx.status = 0;
	prism_header->istx.len = 0;
	prism_header->istx.data = 0;

	prism_header->channel.did = ieee80211_prism_sniffrm_channel;
	prism_header->channel.status = 0;
	prism_header->channel.len = 4;
	prism_header->channel.data = status->freq;

	
	prism_header->rssi.did = ieee80211_prism_sniffrm_rssi;
	prism_header->rssi.status = 0;
	prism_header->rssi.len = 4;
	prism_header->rssi.data = status->signal;

	prism_header->signal.did = ieee80211_prism_sniffrm_signal;
	prism_header->signal.status = 0;
	prism_header->signal.len = 4;
	prism_header->signal.data = 0;

	prism_header->noise.did = ieee80211_prism_sniffrm_noise;
	prism_header->noise.status = 0;
	prism_header->noise.len = 4;
	prism_header->noise.data = 0;

	prism_header->rate.did = ieee80211_prism_sniffrm_rate;
	prism_header->rate.status = 0;
	prism_header->rate.len = 4;
	prism_header->rate.data = 0;

	prism_header->frmlen.did = ieee80211_prism_sniffrm_frmlen;
	prism_header->frmlen.status = 0;
	prism_header->frmlen.len = 4;
	prism_header->frmlen.data = data_size;

	return true;
fail:
	return false;
}
#endif
/*
 * This function copies a received frame to all monitor interfaces and
 * returns a cleaned-up SKB that no longer includes the FCS nor the
 * radiotap header the driver might have added.
 */
static struct sk_buff *
ieee80211_rx_monitor(struct ieee80211_local *local, struct sk_buff *origskb,
		     struct ieee80211_rate *rate)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(origskb);
	struct ieee80211_sub_if_data *sdata;
	int needed_headroom = 0;
	struct sk_buff *skb;
	struct net_device *prev_dev = NULL;
	int present_fcs_len = 0;

	/*
	 * First, we may need to make a copy of the skb because
	 *  (1) we need to modify it for radiotap (if not present), and
	 *  (2) the other RX handlers will modify the skb we got.
	 *
	 * We don't need to, of course, if we aren't going to return
	 * the SKB because it has a bad FCS/PLCP checksum.
	 */
	if (local->hw.flags & IEEE80211_HW_RX_INCLUDES_FCS)
		present_fcs_len = FCS_LEN;

	/* make sure hdr->frame_control is on the linear part */
	if (!atbm_pskb_may_pull(origskb, 2)) {
		atbm_dev_kfree_skb(origskb);
		return NULL;
	}

	if (!local->monitors) {
		if (should_drop_frame(origskb, present_fcs_len)) {
			atbm_dev_kfree_skb(origskb);
			return NULL;
		}

		return remove_monitor_info(local, origskb);
	}

	if (should_drop_frame(origskb, present_fcs_len)) {
		/* only need to expand headroom if necessary */
		skb = origskb;
		origskb = NULL;
	} else {
		/*
		 * Need to make a copy and possibly remove radiotap header
		 * and FCS from the original.
		 */
		skb = atbm_skb_copy(origskb,GFP_ATOMIC);

		origskb = remove_monitor_info(local, origskb);

		if (!skb)
			return origskb;
	}
#if 0
	{
		
		u8 *frame_type = NULL;
		struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
		
		if(ieee80211_is_data(hdr->frame_control))
			frame_type = "data";
		else if(ieee80211_is_mgmt(hdr->frame_control))
			frame_type = "mgmt";
		else if(ieee80211_is_ctl(hdr->frame_control))
			frame_type = "ctl";
		else 
			frame_type = "NULL";
		if(memcmp(frame_type,"mgmt",4))
			printk( "[monitor]:RX:name[%s],fc[%x],addr1[%pM]\n",frame_type,hdr->frame_control,hdr->addr1);
	}
#endif	
	/*
	*only support one monitor
	*/
	list_for_each_entry_rcu(sdata, &local->interfaces, list) {
		if (sdata->vif.type != NL80211_IFTYPE_MONITOR)
			continue;

		if (WARN_ON_ONCE(sdata->u.mntr_flags & MONITOR_FLAG_COOK_FRAMES))
			continue;

		if (!ieee80211_sdata_running(sdata))
			continue;
		
		prev_dev = sdata->dev;
		sdata->dev->stats.rx_packets++;
		sdata->dev->stats.rx_bytes += skb->len;
		break;
	}

	if (prev_dev) {
		skb->dev = prev_dev;
#ifdef CONFIG_ATBM_MONITOR_HDR_PRISM
		if(prev_dev->type == ARPHRD_IEEE80211_PRISM){
			if(ieee80211_add_rx_prism_header(IEEE80211_DEV_TO_SUB_IF(prev_dev),skb,rate) == false){
				atbm_dev_kfree_skb(skb);
				return origskb;
			}	
		}else 
#endif
		{
			WARN_ON(prev_dev->type != ARPHRD_IEEE80211_RADIOTAP);
			status = IEEE80211_SKB_RXCB(skb);
			needed_headroom = ieee80211_rx_radiotap_len(local, status);

			if (atbm_skb_headroom(skb) < needed_headroom &&
			    atbm_pskb_expand_head(skb, needed_headroom, 0, GFP_ATOMIC)) {
				atbm_dev_kfree_skb(skb);
				return origskb;
			}
			ieee80211_add_rx_radiotap_header(local, skb, rate, needed_headroom);
		}

		skb_reset_mac_header(skb);
		skb->ip_summed = CHECKSUM_UNNECESSARY;
		skb->pkt_type = PACKET_OTHERHOST;
		skb->protocol = htons(ETH_P_802_2);
		atbm_netif_receive_skb(skb);
		
		if(origskb){
			atbm_dev_kfree_skb(origskb);
			origskb = NULL;
		}
	} else {
		atbm_dev_kfree_skb(skb);
	}
	return origskb;
}
static void ieee80211_parse_qos(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	int tid, seqno_idx, security_idx;

	/* does the frame have a qos control field? */
	if (ieee80211_is_data_qos(hdr->frame_control)) {
		u8 *qc = ieee80211_get_qos_ctl(hdr);
		/* frame has qos control */
		tid = *qc & IEEE80211_QOS_CTL_TID_MASK;
		
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 1, 0))
		if (*qc & IEEE80211_QOS_CONTROL_A_MSDU_PRESENT)
#else
		if (*qc & IEEE80211_QOS_CTL_A_MSDU_PRESENT)
#endif
			status->rx_flags |= IEEE80211_RX_AMSDU;

		seqno_idx = tid;
		security_idx = tid;
	} else {
		/*
		 * IEEE 802.11-2007, 7.1.3.4.1 ("Sequence Number field"):
		 *
		 *	Sequence numbers for management frames, QoS data
		 *	frames with a broadcast/multicast address in the
		 *	Address 1 field, and all non-QoS data frames sent
		 *	by QoS STAs are assigned using an additional single
		 *	modulo-4096 counter, [...]
		 *
		 * We also use that counter for non-QoS STAs.
		 */
		seqno_idx = NUM_RX_DATA_QUEUES;
		security_idx = 0;
		if (ieee80211_is_mgmt(hdr->frame_control))
			security_idx = NUM_RX_DATA_QUEUES;
		tid = 0;
	}

	rx->seqno_idx = seqno_idx;
	rx->security_idx = security_idx;
	/* Set skb->priority to 1d tag if highest order bit of TID is not set.
	 * For now, set skb->priority to 0 for other cases. */
	rx->skb->priority = (tid > 7) ? 0 : tid;
}

/**
 * DOC: Packet alignment
 *
 * Drivers always need to pass packets that are aligned to two-byte boundaries
 * to the stack.
 *
 * Additionally, should, if possible, align the payload data in a way that
 * guarantees that the contained IP header is aligned to a four-byte
 * boundary. In the case of regular frames, this simply means aligning the
 * payload to a four-byte boundary (because either the IP header is directly
 * contained, or IV/RFC1042 headers that have a length divisible by four are
 * in front of it).  If the payload data is not properly aligned and the
 * architecture doesn't support efficient unaligned operations, mac80211
 * will align the data.
 *
 * With A-MSDU frames, however, the payload data address must yield two modulo
 * four because there are 14-byte 802.3 headers within the A-MSDU frames that
 * push the IP header further back to a multiple of four again. Thankfully, the
 * specs were sane enough this time around to require padding each A-MSDU
 * subframe to a length that is a multiple of four.
 *
 * Padding like Atheros hardware adds which is between the 802.11 header and
 * the payload is not supported, the driver is required to move the 802.11
 * header to be directly in front of the payload in that case.
 */
static void ieee80211_verify_alignment(struct ieee80211_rx_data *rx)
{
#ifdef CONFIG_MAC80211_ATBM_VERBOSE_DEBUG
	WARN_ONCE((unsigned long)rx->skb->data & 1,
		  "unaligned packet at 0x%p\n", rx->skb->data);
#endif
}


/* rx handlers */

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_passive_scan(struct ieee80211_rx_data *rx)
{
	struct ieee80211_local *local = rx->local;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	struct sk_buff *skb = rx->skb;

	if (likely(!(status->rx_flags & IEEE80211_RX_IN_SCAN)
#ifdef CONFIG_ATBM_SUPPORT_SCHED_SCAN
		&& !local->sched_scanning
#endif
		))
		return RX_CONTINUE;

	if (test_bit(SCAN_HW_SCANNING, &local->scanning)
#ifdef CONFIG_ATBM_SUPPORT_SCHED_SCAN
	    || local->sched_scanning
#endif
	    ){
	    ieee80211_scan_policy_rx(rx->sdata,skb);
	    if(test_bit(SCAN_INTERNAL_SCANNING, &local->scanning))
			return ieee80211_scan_rx_internal(rx->sdata, skb);
		else if(test_bit(SCAN_CFG80211_SCANNING, &local->scanning)){
			return ieee80211_scan_rx(rx->sdata, skb);
		}else {
			atbm_printk_debug("scaning end,so drop\n");
		}
	}

	/* scanning finished during invoking of handlers */
	I802_DEBUG_INC(local->rx_handlers_drop_passive_scan);
	return RX_DROP_UNUSABLE;
}


static int ieee80211_is_unicast_robust_mgmt_frame(struct sk_buff *skb)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *) skb->data;

	if (skb->len < 24 || is_multicast_ether_addr(hdr->addr1))
		return 0;
	return atbm_ieee80211_is_robust_mgmt_frame(skb);
}


static int ieee80211_is_multicast_robust_mgmt_frame(struct sk_buff *skb)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *) skb->data;

	if (skb->len < 24 || !is_multicast_ether_addr(hdr->addr1))
		return 0;
	return atbm_ieee80211_is_robust_mgmt_frame(skb);
}


/* Get the BIP key index from MMIE; return -1 if this is not a BIP frame */
static int ieee80211_get_mmie_keyidx(struct sk_buff *skb)
{
	struct atbm_ieee80211_mgmt *hdr = (struct atbm_ieee80211_mgmt *) skb->data;
	struct ieee80211_mmie *mmie;

	if (skb->len < 24 + sizeof(*mmie) ||
	    !is_multicast_ether_addr(hdr->da))
		return -1;
	if (!atbm_ieee80211_is_robust_mgmt_frame(skb))
		return -1; /* not a robust management frame */

	mmie = (struct ieee80211_mmie *)
		(skb->data + skb->len - sizeof(*mmie));
	if (mmie->element_id != ATBM_WLAN_EID_MMIE ||
	    mmie->length != sizeof(*mmie) - 2)
		return -1;

	return le16_to_cpu(mmie->key_id);
}

#ifdef CONFIG_MAC80211_ATBM_MESH
static ieee80211_rx_result
ieee80211_rx_mesh_check(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	char *dev_addr = rx->sdata->vif.addr;

	if (ieee80211_is_data(hdr->frame_control)) {
		if (is_multicast_ether_addr(hdr->addr1)) {
			if (ieee80211_has_tods(hdr->frame_control) ||
				!ieee80211_has_fromds(hdr->frame_control))
				return RX_DROP_MONITOR;
			if (memcmp(hdr->addr3, dev_addr, ETH_ALEN) == 0)
				return RX_DROP_MONITOR;
		} else {
			if (!ieee80211_has_a4(hdr->frame_control))
				return RX_DROP_MONITOR;
			if (memcmp(hdr->addr4, dev_addr, ETH_ALEN) == 0)
				return RX_DROP_MONITOR;
		}
	}

	/* If there is not an established peer link and this is not a peer link
	 * establisment frame, beacon or probe, drop the frame.
	 */

	if (!rx->sta || sta_plink_state(rx->sta) != NL80211_PLINK_ESTAB) {
		struct atbm_ieee80211_mgmt *mgmt;

		if (!ieee80211_is_mgmt(hdr->frame_control))
			return RX_DROP_MONITOR;

		if (ieee80211_is_action(hdr->frame_control)) {
			u8 category;
			mgmt = (struct atbm_ieee80211_mgmt *)hdr;
			category = mgmt->u.action.category;
			if (category != ATBM_WLAN_CATEGORY_MESH_ACTION &&
				category != ATBM_WLAN_CATEGORY_SELF_PROTECTED)
				return RX_DROP_MONITOR;
			return RX_CONTINUE;
		}

		if (ieee80211_is_probe_req(hdr->frame_control) ||
		    ieee80211_is_probe_resp(hdr->frame_control) ||
		    ieee80211_is_beacon(hdr->frame_control) ||
		    ieee80211_is_auth(hdr->frame_control))
			return RX_CONTINUE;

		return RX_DROP_MONITOR;

	}

	return RX_CONTINUE;
}
#endif
#define SEQ_MODULO 0x1000
#define SEQ_MASK   0xfff

static inline int seq_less(u16 sq1, u16 sq2)
{
	return ((sq1 - sq2) & SEQ_MASK) > (SEQ_MODULO >> 1);
}

static inline u16 seq_inc(u16 sq)
{
	return (sq + 1) & SEQ_MASK;
}

static inline u16 seq_sub(u16 sq1, u16 sq2)
{
	return (sq1 - sq2) & SEQ_MASK;
}


static void ieee80211_release_reorder_frame(struct ieee80211_hw *hw,
					    struct tid_ampdu_rx *tid_agg_rx,
					    int index,struct sk_buff_head *frames)
{
	struct sk_buff *skb = tid_agg_rx->reorder_buf[index];
	struct ieee80211_rx_status *status;

	lockdep_assert_held(&tid_agg_rx->reorder_lock);

	if (!skb)
		goto no_frame;

	/* release the frame from the reorder ring buffer */
	tid_agg_rx->stored_mpdu_num--;
	tid_agg_rx->reorder_buf[index] = NULL;
	status = IEEE80211_SKB_RXCB(skb);
	status->rx_flags |= IEEE80211_RX_DEFERRED_RELEASE;
	__atbm_skb_queue_tail(frames, skb);

no_frame:
	tid_agg_rx->head_seq_num = seq_inc(tid_agg_rx->head_seq_num);
}

static void ieee80211_release_reorder_frames(struct ieee80211_hw *hw,
					     struct tid_ampdu_rx *tid_agg_rx,
					     u16 head_seq_num,struct sk_buff_head *frames)
{
	int index;

	lockdep_assert_held(&tid_agg_rx->reorder_lock);

	while (seq_less(tid_agg_rx->head_seq_num, head_seq_num)) {
		index = seq_sub(tid_agg_rx->head_seq_num, tid_agg_rx->ssn) %
							tid_agg_rx->buf_size;
		ieee80211_release_reorder_frame(hw, tid_agg_rx, index,frames);
	}
}

/*
 * Timeout (in jiffies) for skb's that are waiting in the RX reorder buffer. If
 * the skb was added to the buffer longer than this time ago, the earlier
 * frames that have not yet been received are assumed to be lost and the skb
 * can be released for processing. This may also release other skb's from the
 * reorder buffer if there are no additional gaps between the frames.
 *
 * Callers must hold tid_agg_rx->reorder_lock.
 */
static int HT_RX_REORDER_BUF_TIMEOUT = (HZ / 10);
static int Sta_shortTcp_RxCnt = 0;
static void ieee80211_sta_reorder_release(struct ieee80211_hw *hw,
					  struct tid_ampdu_rx *tid_agg_rx,struct sk_buff_head *frames)
{
	int index, j;

	lockdep_assert_held(&tid_agg_rx->reorder_lock);

	/* release the buffer until next missing frame */
	index = seq_sub(tid_agg_rx->head_seq_num, tid_agg_rx->ssn) %
						tid_agg_rx->buf_size;
	if (!tid_agg_rx->reorder_buf[index] &&
	    tid_agg_rx->stored_mpdu_num) {
		/*
		 * No buffers ready to be released, but check whether any
		 * frames in the reorder buffer have timed out.
		 */
		int skipped = 1;
		for (j = (index + 1) % tid_agg_rx->buf_size; j != index;
		     j = (j + 1) % tid_agg_rx->buf_size) {
			if (!tid_agg_rx->reorder_buf[j]) {
				skipped++;
				continue;
			}
			if (skipped &&
			    !time_after(jiffies, tid_agg_rx->reorder_time[j] +
					HT_RX_REORDER_BUF_TIMEOUT))
				goto set_release_timer;

#ifdef CONFIG_MAC80211_ATBM_HT_DEBUG
			if (net_ratelimit())
				wiphy_debug(hw->wiphy,
					    "release an RX reorder frame due to timeout on earlier frames\n");
#endif
			if(skipped){
				printk("release an RX reorder frame due to timeout sn %x\n",tid_agg_rx->head_seq_num);
			}
			ieee80211_release_reorder_frame(hw, tid_agg_rx, j,frames);

			/*
			 * Increment the head seq# also for the skipped slots.
			 */
			tid_agg_rx->head_seq_num =
				(tid_agg_rx->head_seq_num + skipped) & SEQ_MASK;
			skipped = 0;
		}
	} else while (tid_agg_rx->reorder_buf[index]) {
		ieee80211_release_reorder_frame(hw, tid_agg_rx, index,frames);
		index =	seq_sub(tid_agg_rx->head_seq_num, tid_agg_rx->ssn) %
							tid_agg_rx->buf_size;
	}

	if (tid_agg_rx->stored_mpdu_num) {
		j = index = seq_sub(tid_agg_rx->head_seq_num,
				    tid_agg_rx->ssn) % tid_agg_rx->buf_size;

		for (; j != (index - 1) % tid_agg_rx->buf_size;
		     j = (j + 1) % tid_agg_rx->buf_size) {
			if (tid_agg_rx->reorder_buf[j])
				break;
		}

 set_release_timer:

		atbm_mod_timer(&tid_agg_rx->reorder_timer,
			  tid_agg_rx->reorder_time[j] + 1 +
			  HT_RX_REORDER_BUF_TIMEOUT);
	} else {
		atbm_del_timer(&tid_agg_rx->reorder_timer);
	}
}

/*
 * As this function belongs to the RX path it must be under
 * rcu_read_lock protection. It returns false if the frame
 * can be processed immediately, true if it was consumed.
 */
static bool ieee80211_sta_manage_reorder_buf(struct ieee80211_hw *hw,
					     struct tid_ampdu_rx *tid_agg_rx,
					     struct sk_buff *skb,struct sk_buff_head *frames,u16 sc)
{
	u16 mpdu_seq_num = (sc & IEEE80211_SCTL_SEQ) >> 4;
	u16 head_seq_num, buf_size;
	int index;
	bool ret = true;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);

	if(skb->len < 150){
		Sta_shortTcp_RxCnt++;
		if(Sta_shortTcp_RxCnt > 50){
			Sta_shortTcp_RxCnt = 50;
			HT_RX_REORDER_BUF_TIMEOUT = HZ/4;
		}
	}
	else {
		if(Sta_shortTcp_RxCnt >= 20)
			Sta_shortTcp_RxCnt -= 20;
		if (Sta_shortTcp_RxCnt < 20)
		{
			Sta_shortTcp_RxCnt = 0;
			HT_RX_REORDER_BUF_TIMEOUT = HZ/2;
		}
	}
	spin_lock(&tid_agg_rx->reorder_lock);

	buf_size = tid_agg_rx->buf_size;
	head_seq_num = tid_agg_rx->head_seq_num;

	/* frame with out of date sequence number */
	if (seq_less(mpdu_seq_num, head_seq_num)) {
		if(!(status->flag & RX_FLAG_QOS_DUP)){
			ret = false;
		}else {
			atbm_dev_kfree_skb(skb);
		}
		goto out;
	}

	/*
	 * If frame the sequence number exceeds our buffering window
	 * size release some previous frames to make room for this one.
	 */
	if (!seq_less(mpdu_seq_num, head_seq_num + buf_size)) {
		head_seq_num = seq_inc(seq_sub(mpdu_seq_num, buf_size));
		/* release stored frames up to new head to stack */
		ieee80211_release_reorder_frames(hw, tid_agg_rx, head_seq_num,frames);
	}

	/* Now the new frame is always in the range of the reordering buffer */

	index = seq_sub(mpdu_seq_num, tid_agg_rx->ssn) % tid_agg_rx->buf_size;

	/* check if we already stored this frame */
	if (tid_agg_rx->reorder_buf[index]) {
		atbm_dev_kfree_skb(skb);

		goto out;
	}

	/*
	 * If the current MPDU is in the right order and nothing else
	 * is stored we can process it directly, no need to buffer it.
	 * If it is first but there's something stored, we may be able
	 * to release frames after this one.
	 */
	if (mpdu_seq_num == tid_agg_rx->head_seq_num &&
	    tid_agg_rx->stored_mpdu_num == 0) {
		tid_agg_rx->head_seq_num = seq_inc(tid_agg_rx->head_seq_num);
		ret = false;
		goto out;
	}
	/* put the frame in the reordering buffer */
	tid_agg_rx->reorder_buf[index] = skb;
	tid_agg_rx->reorder_time[index] = jiffies;
	tid_agg_rx->stored_mpdu_num++;
	ieee80211_sta_reorder_release(hw, tid_agg_rx,frames);

 out:
	spin_unlock(&tid_agg_rx->reorder_lock);
	return ret;
}
#ifdef  SEQ_CHECK
#define SN_CK_NUM 64
struct sn_check {
  u16 sn[SN_CK_NUM];
  u32 rx_cnt;
  u32 b_start;
};
static struct sn_check g_sn[8];
void atbm_chek_sn_loss(u8 id,u16 sn)
{
	int sn_now_id = sn & (SN_CK_NUM-1);
	id = id&7;
	if(g_sn[id].b_start != 0x1244){
		memset(&g_sn[id],0,sizeof(struct sn_check));
		printk("sn_loss++init%d\n",id);		
		g_sn[id].b_start = 0x1244;
	}

	if(((((g_sn[id].sn[sn_now_id]+SN_CK_NUM))&4095) != sn)
		&&(g_sn[id].sn[sn_now_id] != sn)){
		
		if(g_sn[id].rx_cnt > SN_CK_NUM){
			printk("rxlost[%d] %d\n",id,(sn-SN_CK_NUM)&4095);		
		}
	}
	g_sn[id].sn[sn_now_id]  = sn;
	g_sn[id].rx_cnt++;
}
#endif
/*
 * Reorder MPDUs from A-MPDUs, keeping them on a buffer. Returns
 * true if the MPDU was buffered, false if it should be processed.
 */
static void ieee80211_rx_reorder_ampdu(struct ieee80211_rx_data *rx,struct sk_buff_head *frames)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_local *local = rx->local;
	struct ieee80211_hw *hw = &local->hw;
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *) skb->data;
	struct sta_info *sta = rx->sta;
	struct tid_ampdu_rx *tid_agg_rx;
	u16 sc;
	int tid;

	if (!ieee80211_is_data_qos(hdr->frame_control) || is_multicast_ether_addr(hdr->addr1)){
		//printk("seq %d fc %x %x\n",hdr->seq_ctrl>>4,hdr->frame_control,is_multicast_ether_addr(hdr->addr1));
		goto dont_reorder;
	}
#ifdef  SEQ_CHECK
	atbm_chek_sn_loss(0,hdr->seq_ctrl>>4);
#endif
	/*
	 * filter the QoS data rx stream according to
	 * STA/TID and check if this STA/TID is on aggregation
	 */

	if (!sta)
		goto dont_reorder;

	tid = *ieee80211_get_qos_ctl(hdr) & IEEE80211_QOS_CTL_TID_MASK;

	tid_agg_rx = rcu_dereference(sta->ampdu_mlme.tid_rx[tid]);
	if (!tid_agg_rx){
		//printk("seq %d tid %x \n",hdr->seq_ctrl>>4,tid);
		goto dont_reorder;
	}
	/* qos null data frames are excluded */
	if (unlikely(hdr->frame_control & cpu_to_le16(IEEE80211_STYPE_NULLFUNC)))
	{
		///printk("NULLFUNC seq %d  \n",hdr->seq_ctrl>>4);
		goto dont_reorder;
	}
	/* new, potentially un-ordered, ampdu frame - process it */

	/* reset session timer */
	if (tid_agg_rx->timeout)
		atbm_mod_timer(&tid_agg_rx->session_timer,
			  TU_TO_EXP_TIME(tid_agg_rx->timeout));

	/* if this mpdu is fragmented - terminate rx aggregation session */
	sc = le16_to_cpu(hdr->seq_ctrl);
	if (sc & IEEE80211_SCTL_FRAG) {
		skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;
		atbm_skb_queue_tail(&rx->sdata->skb_queue, skb);
		ieee80211_queue_work(&local->hw, &rx->sdata->work);
		return;
	}
	/*
	 * No locking needed -- we will only ever process one
	 * RX packet at a time, and thus own tid_agg_rx. All
	 * other code manipulating it needs to (and does) make
	 * sure that we cannot get to it any more before doing
	 * anything with it.
	 */
	if (ieee80211_sta_manage_reorder_buf(hw, tid_agg_rx, skb,frames,le16_to_cpu(hdr->seq_ctrl)))
		return;

 dont_reorder:
	__atbm_skb_queue_tail(frames, skb);
}

static bool ieee80211_frame_eapol(u8 *data, int len)
{
	__le16 fc;
	bool status = false;

#define ETH_TYPE_OFFSET 30

	fc = ((struct ieee80211_hdr *)data)->frame_control;
	if ((ieee80211_is_data(fc)) && (len > 34)) {
		u8 eapol_index = ETH_TYPE_OFFSET;
		u16 ethertype;

		if (ieee80211_is_data_qos(fc))
			eapol_index = ETH_TYPE_OFFSET + 2;

		ethertype = ((data[eapol_index] << 8) |
				(data[eapol_index + 1]));
		if (ethertype == ETH_P_PAE)
			status = true;
	}
	return status;
}
static void ieee80211_rx_h_qos_seq(struct ieee80211_rx_data *rx,u16 qos_seq)
{
	u16 mpdu_seq_num = (qos_seq & IEEE80211_SCTL_SEQ) >> 4;
	u8  index = mpdu_seq_num % 64;
	struct sta_info *sta = rx->sta;
	
	if(sta->qos_seq_buff[rx->seqno_idx][index] ==  qos_seq){
		struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
		/*
		*maybe amsdu
		*/
		status->flag |= RX_FLAG_QOS_DUP;
	}else {
		/*
		*store seq
		*/
		sta->qos_seq_buff[rx->seqno_idx][index] = qos_seq;
	}
}
static ieee80211_rx_result debug_noinline
ieee80211_rx_h_check(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);

	/* Drop duplicate 802.11 retransmissions (IEEE 802.11 Chap. 9.2.9) */
	if (rx->sta && !is_multicast_ether_addr(hdr->addr1)) {
		if (unlikely(ieee80211_has_retry(hdr->frame_control) &&
			     rx->sta->last_seq_ctrl[rx->seqno_idx] ==
			     hdr->seq_ctrl)) {
			if((le16_to_cpu(rx->sta->last_frame_ctrl[rx->seqno_idx]) & IEEE80211_FCTL_STYPE) == 
				(le16_to_cpu(hdr->frame_control) & IEEE80211_FCTL_STYPE)){
				if (status->rx_flags & IEEE80211_RX_RA_MATCH) {
					rx->local->dot11FrameDuplicateCount++;
					rx->sta->num_duplicates++;
				}
				return RX_DROP_UNUSABLE;
			}else {
				atbm_printk_err("%s:fc last [%x] ,fc current[%x]\n",__func__,
					rx->sta->last_frame_ctrl[rx->seqno_idx],hdr->frame_control);
				rx->sta->last_seq_ctrl[rx->seqno_idx] = hdr->seq_ctrl;
				rx->sta->last_frame_ctrl[rx->seqno_idx] = hdr->frame_control;
			}
		} else {
			rx->sta->last_seq_ctrl[rx->seqno_idx] = hdr->seq_ctrl;
			rx->sta->last_frame_ctrl[rx->seqno_idx] = hdr->frame_control;
		}
		ieee80211_rx_h_qos_seq(rx,le16_to_cpu(hdr->seq_ctrl));
	}

	if (unlikely(rx->skb->len < 16)) {
		I802_DEBUG_INC(rx->local->rx_handlers_drop_short);
		return RX_DROP_MONITOR;
	}

	/* Drop disallowed frame classes based on STA auth/assoc state;
	 * IEEE 802.11, Chap 5.5.
	 *
	 * mac80211 filters only based on association state, i.e. it drops
	 * Class 3 frames from not associated stations. hostapd sends
	 * deauth/disassoc frames when needed. In addition, hostapd is
	 * responsible for filtering on both auth and assoc states.
	 */
#ifdef CONFIG_MAC80211_ATBM_MESH
	if (ieee80211_vif_is_mesh(&rx->sdata->vif))
		return ieee80211_rx_mesh_check(rx);
#endif	
	if((status->flag & RX_FLAG_UNKOWN_STA_FRAME)&&(rx->sdata->vif.type == NL80211_IFTYPE_AP)){
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 3, 0))
		if(rx->sdata->vif.type == NL80211_IFTYPE_AP){
	    	if(cfg80211_rx_spurious_frame(rx->sdata->dev,hdr->addr2,GFP_ATOMIC)==true)
				return RX_DROP_UNUSABLE;
		}
#endif
		return RX_DROP_MONITOR;
	}		
	if (unlikely((ieee80211_is_data(hdr->frame_control) ||
		      ieee80211_is_pspoll(hdr->frame_control))
		    && rx->sdata->vif.type != NL80211_IFTYPE_ADHOC
		    && rx->sdata->vif.type != NL80211_IFTYPE_WDS
		    && (!rx->sta || !test_sta_flag(rx->sta, WLAN_STA_ASSOC)))) {
		if (rx->sta && rx->sta->dummy &&
		    ieee80211_is_data_present(hdr->frame_control)) {
			u16 ethertype;
			u8 *payload;

			payload = rx->skb->data +
				ieee80211_hdrlen(hdr->frame_control);
			ethertype = (payload[6] << 8) | payload[7];
			if (cpu_to_be16(ethertype) ==
			    rx->sdata->control_port_protocol)
				return RX_CONTINUE;
		}
		if (!ieee80211_frame_eapol(rx->skb->data, rx->skb->len)){
			//if(rx->sta)
			//	printk(KERN_ERR "%s:[%s]:sta[%pM] not assoc\n",__func__,rx->sdata->name,hdr->addr2);
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 3, 0))
			if(rx->sdata->vif.type == NL80211_IFTYPE_AP){
		    	if(cfg80211_rx_spurious_frame(rx->sdata->dev,hdr->addr2,GFP_ATOMIC)==true)
					return RX_DROP_UNUSABLE;
			}
#endif
			return RX_DROP_MONITOR;
		}
	}

	return RX_CONTINUE;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_decrypt(struct ieee80211_rx_data *rx)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
	int keyidx;
	int hdrlen;
	ieee80211_rx_result result = RX_DROP_UNUSABLE;
	struct ieee80211_key *sta_ptk = NULL;
	int mmie_keyidx = -1;
	__le16 fc;

	/*
	 * Key selection 101
	 *
	 * There are four types of keys:
	 *  - GTK (group keys)
	 *  - IGTK (group keys for management frames)
	 *  - PTK (pairwise keys)
	 *  - STK (station-to-station pairwise keys)
	 *
	 * When selecting a key, we have to distinguish between multicast
	 * (including broadcast) and unicast frames, the latter can only
	 * use PTKs and STKs while the former always use GTKs and IGTKs.
	 * Unless, of course, actual WEP keys ("pre-RSNA") are used, then
	 * unicast frames can also use key indices like GTKs. Hence, if we
	 * don't have a PTK/STK we check the key index for a WEP key.
	 *
	 * Note that in a regular BSS, multicast frames are sent by the
	 * AP only, associated stations unicast the frame to the AP first
	 * which then multicasts it on their behalf.
	 *
	 * There is also a slight problem in IBSS mode: GTKs are negotiated
	 * with each station, that is something we don't currently handle.
	 * The spec seems to expect that one negotiates the same key with
	 * every station but there's no such requirement; VLANs could be
	 * possible.
	 */

	/*
	 * No point in finding a key and decrypting if the frame is neither
	 * addressed to us nor a multicast frame.
	 */
	if (!(status->rx_flags & IEEE80211_RX_RA_MATCH))
		return RX_CONTINUE;

	/* start without a key */
	rx->key = NULL;
	
	if(status->flag & RX_FLAG_SKIP_KEY){
		return RX_CONTINUE;
	}
	if (rx->sta)
		sta_ptk = rcu_dereference(rx->sta->ptk);

	fc = hdr->frame_control;

	if (!ieee80211_has_protected(fc))
		mmie_keyidx = ieee80211_get_mmie_keyidx(rx->skb);

	if (!is_multicast_ether_addr(hdr->addr1) && sta_ptk) {
		rx->key = sta_ptk;
		if ((status->flag & RX_FLAG_DECRYPTED) &&
		    (status->flag & RX_FLAG_IV_STRIPPED))
			return RX_CONTINUE;
		/* Skip decryption if the frame is not protected. */
		if (!ieee80211_has_protected(fc))
			return RX_CONTINUE;
	} else if (mmie_keyidx >= 0) {
		/* Broadcast/multicast robust management frame / BIP */
		if ((status->flag & RX_FLAG_DECRYPTED) &&
		    (status->flag & RX_FLAG_IV_STRIPPED))
			return RX_CONTINUE;

		if (mmie_keyidx < NUM_DEFAULT_KEYS ||
		    mmie_keyidx >= NUM_DEFAULT_KEYS + NUM_DEFAULT_MGMT_KEYS) {
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
			atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "unexpected BIP keyidx\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
			return RX_DROP_MONITOR; /* unexpected BIP keyidx */
		}
		if (rx->sta)
			rx->key = rcu_dereference(rx->sta->gtk[mmie_keyidx]);
		if (!rx->key)
			rx->key = rcu_dereference(rx->sdata->keys[mmie_keyidx]);
	} else if (!ieee80211_has_protected(fc)) {
		/*
		 * The frame was not protected, so skip decryption. However, we
		 * need to set rx->key if there is a key that could have been
		 * used so that the frame may be dropped if encryption would
		 * have been expected.
		 */
		struct ieee80211_key *key = NULL;
		struct ieee80211_sub_if_data *sdata = rx->sdata;
		int i;

		if (ieee80211_is_mgmt(fc) &&
		    is_multicast_ether_addr(hdr->addr1) &&
		    (key = rcu_dereference(rx->sdata->default_mgmt_key)))
			rx->key = key;
		else {
			if (rx->sta) {
				for (i = 0; i < NUM_DEFAULT_KEYS; i++) {
					key = rcu_dereference(rx->sta->gtk[i]);
					if (key)
						break;
				}
			}
			if (!key) {
				for (i = 0; i < NUM_DEFAULT_KEYS; i++) {
					key = rcu_dereference(sdata->keys[i]);
					if (key)
						break;
				}
			}
			if (key)
				rx->key = key;
		}
		return RX_CONTINUE;
	} else {
		u8 keyid;
		/*
		 * The device doesn't give us the IV so we won't be
		 * able to look up the key. That's ok though, we
		 * don't need to decrypt the frame, we just won't
		 * be able to keep statistics accurate.
		 * Except for key threshold notifications, should
		 * we somehow allow the driver to tell us which key
		 * the hardware used if this flag is set?
		 */
		if ((status->flag & RX_FLAG_DECRYPTED) &&
		    (status->flag & RX_FLAG_IV_STRIPPED))
			return RX_CONTINUE;

		hdrlen = ieee80211_hdrlen(fc);

		if (rx->skb->len < 8 + hdrlen) {
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
			atbm_wifi_log_event_record(ATBM_LOG_EVENT_ERR_SKB_LEN, "err skb len %d, hdrlen %d\n", rx->skb->len, hdrlen);
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
			return RX_DROP_UNUSABLE; /* TODO: count this? */
		}

		/*
		 * no need to call ieee80211_wep_get_keyidx,
		 * it verifies a bunch of things we've done already
		 */
		skb_copy_bits(rx->skb, hdrlen + 3, &keyid, 1);
		keyidx = keyid >> 6;

		/* check per-station GTK first, if multicast packet */
		if (is_multicast_ether_addr(hdr->addr1) && rx->sta)
			rx->key = rcu_dereference(rx->sta->gtk[keyidx]);

		/* if not found, try default key */
		if (!rx->key) {
			struct ieee80211_sub_if_data *sdata = rx->sdata;
			rx->key = rcu_dereference(rx->sdata->keys[keyidx]);

			/*
			 * RSNA-protected unicast frames should always be
			 * sent with pairwise or station-to-station keys,
			 * but for WEP we allow using a key index as well.
			 */
			if (rx->key &&
			    rx->key->conf.cipher != WLAN_CIPHER_SUITE_WEP40 &&
			    rx->key->conf.cipher != WLAN_CIPHER_SUITE_WEP104 &&
			    !is_multicast_ether_addr(hdr->addr1) &&
			    /*adhoc wpa-none may used key index ,add by wp for adhoc,may need check*/
			    (sdata->vif.type != NL80211_IFTYPE_ADHOC)){
				rx->key = NULL;
			}
		}
	}

	if (rx->key) {
		if (unlikely(rx->key->flags & KEY_FLAG_TAINTED))
			return RX_DROP_MONITOR;

		rx->key->tx_rx_count++;
		/* TODO: add threshold stuff again */
	} else {
		return RX_DROP_MONITOR;
	}

	if (atbm_skb_linearize(rx->skb))
		return RX_DROP_UNUSABLE;
	/* the hdr variable is invalid now! */

	switch (rx->key->conf.cipher) {
	case WLAN_CIPHER_SUITE_WEP40:
	case WLAN_CIPHER_SUITE_WEP104:
#ifdef CONFIG_ATBM_USE_SW_ENC
		/* Check for weak IVs if possible */
		if (rx->sta && ieee80211_is_data(fc) &&
		    (!(status->flag & RX_FLAG_IV_STRIPPED) ||
		     !(status->flag & RX_FLAG_DECRYPTED)) &&
		    ieee80211_wep_is_weak_iv(rx->skb, rx->key))
			rx->sta->wep_weak_iv_count++;
#endif
		result = ieee80211_crypto_wep_decrypt(rx);
		break;
	case WLAN_CIPHER_SUITE_TKIP:
		result = ieee80211_crypto_tkip_decrypt(rx);
		break;
	case WLAN_CIPHER_SUITE_CCMP:
		result = ieee80211_crypto_ccmp_decrypt(rx);
		break;
	case WLAN_CIPHER_SUITE_AES_CMAC:
		result = ieee80211_crypto_aes_cmac_decrypt(rx);
		break;
#ifdef CONFIG_WAPI_SUPPORT
	case WLAN_CIPHER_SUITE_SMS4:
		result = ieee80211_crypto_wapi_decrypt(rx);
		break;
#endif
	default:
		/*
		 * We can reach here only with HW-only algorithms
		 * but why didn't it decrypt the frame?!
		 */
		return RX_DROP_UNUSABLE;
	}
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
	if (result != RX_CONTINUE)
		atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "cipher[%d] decryption failed\n", rx->key->conf.cipher);
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
	/* either the frame has been decrypted or will be dropped */
	status->flag |= RX_FLAG_DECRYPTED;

	return result;
}
static void ap_sta_ps_start(struct sta_info *sta)
{
	struct ieee80211_sub_if_data *sdata = sta->sdata;
	struct ieee80211_local *local = sdata->local;

	atomic_inc(&sdata->bss->num_sta_ps);
	set_sta_flag(sta, WLAN_STA_PS_STA);
//	#pragma message("sta ps recalc tim")
//	sta_info_recalc_tim(sta);
	if (!(local->hw.flags & IEEE80211_HW_AP_LINK_PS))
		drv_sta_notify(local, sdata, STA_NOTIFY_SLEEP, &sta->sta);
#ifdef CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG
	atbm_printk_debug( "%s: STA %pM aid %d enters power save mode\n",
	       sdata->name, sta->sta.addr, sta->sta.aid);
#endif /* CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG */
}

static void ap_sta_ps_end(struct sta_info *sta)
{
	struct ieee80211_sub_if_data *sdata = sta->sdata;

	atomic_dec(&sdata->bss->num_sta_ps);

#ifdef CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG
	atbm_printk_debug( "%s: STA %pM aid %d exits power save mode\n",
	       sdata->name, sta->sta.addr, sta->sta.aid);
#endif /* CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG */

	if (test_sta_flag(sta, WLAN_STA_PS_DRIVER)) {
#ifdef CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG
		atbm_printk_debug( "%s: STA %pM aid %d driver-ps-blocked\n",
		       sdata->name, sta->sta.addr, sta->sta.aid);
#endif /* CONFIG_MAC80211_ATBM_VERBOSE_PS_DEBUG */
		return;
	}

	ieee80211_sta_ps_deliver_wakeup(sta);
}

int ieee80211_sta_ps_transition(struct ieee80211_sta *sta, bool start)
{
	struct sta_info *sta_inf = container_of(sta, struct sta_info, sta);
	bool in_ps;
#if 0
	WARN_ON(!(sta_inf->local->hw.flags & IEEE80211_HW_AP_LINK_PS));
#endif

	/* Don't let the same PS state be set twice */
	in_ps = test_sta_flag(sta_inf, WLAN_STA_PS_STA);
	if ((start && in_ps) || (!start && !in_ps))
		return -EINVAL;

	if (start)
		ap_sta_ps_start(sta_inf);
	else
		ap_sta_ps_end(sta_inf);

	return 0;
}
//EXPORT_SYMBOL(ieee80211_sta_ps_transition);

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_uapsd_and_pspoll(struct ieee80211_rx_data *rx)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct ieee80211_hdr *hdr = (void *)rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	int tid, ac;

	if (!rx->sta || !(status->rx_flags & IEEE80211_RX_RA_MATCH))
		return RX_CONTINUE;

	if (sdata->vif.type != NL80211_IFTYPE_AP &&
	    sdata->vif.type != NL80211_IFTYPE_AP_VLAN)
		return RX_CONTINUE;

	/*
	 * The device handles station powersave, so don't do anything about
	 * uAPSD and PS-Poll frames (the latter shouldn't even come up from
	 * it to mac80211 since they're handled.)
	 */
	if (sdata->local->hw.flags & IEEE80211_HW_AP_LINK_PS)
		return RX_CONTINUE;

	/*
	 * Don't do anything if the station isn't already asleep. In
	 * the uAPSD case, the station will probably be marked asleep,
	 * in the PS-Poll case the station must be confused ...
	 */
	if (!test_sta_flag(rx->sta, WLAN_STA_PS_STA))
		return RX_CONTINUE;

	if (unlikely(ieee80211_is_pspoll(hdr->frame_control))) {
		if (!test_sta_flag(rx->sta, WLAN_STA_SP)) {
			if (!test_sta_flag(rx->sta, WLAN_STA_PS_DRIVER))
				ieee80211_sta_ps_deliver_poll_response(rx->sta);
			else
				set_sta_flag(rx->sta, WLAN_STA_PSPOLL);
		}

		/* Free PS Poll skb here instead of returning RX_DROP that would
		 * count as an dropped frame. */
		atbm_dev_kfree_skb(rx->skb);

		return RX_QUEUED;
	} else if (!ieee80211_has_morefrags(hdr->frame_control) &&
		   !(status->rx_flags & IEEE80211_RX_DEFERRED_RELEASE) &&
		   ieee80211_has_pm(hdr->frame_control) &&
		   (ieee80211_is_data_qos(hdr->frame_control) ||
		    ieee80211_is_qos_nullfunc(hdr->frame_control))) {
		tid = *ieee80211_get_qos_ctl(hdr) & IEEE80211_QOS_CTL_TID_MASK;
		ac = ieee802_1d_to_ac[tid & 7];

		/*
		 * If this AC is not trigger-enabled do nothing.
		 *
		 * NB: This could/should check a separate bitmap of trigger-
		 * enabled queues, but for now we only implement uAPSD w/o
		 * TSPEC changes to the ACs, so they're always the same.
		 */
		if (!(rx->sta->sta.uapsd_queues & BIT(ac)))
			return RX_CONTINUE;

		/* if we are in a service period, do nothing */
		if (test_sta_flag(rx->sta, WLAN_STA_SP))
			return RX_CONTINUE;

		if (!test_sta_flag(rx->sta, WLAN_STA_PS_DRIVER))
			ieee80211_sta_ps_deliver_uapsd(rx->sta);
		else
			set_sta_flag(rx->sta, WLAN_STA_UAPSD);
	}

	return RX_CONTINUE;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_sta_process(struct ieee80211_rx_data *rx)
{
	struct sta_info *sta = rx->sta;
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
	int cur_signal = 0;

	if (!sta)
		return RX_CONTINUE;
#ifdef CONFIG_ATBM_SUPPORT_IBSS
	/*
	 * Update last_rx only for IBSS packets which are for the current
	 * BSSID to avoid keeping the current IBSS network alive in cases
	 * where other STAs start using different BSSID.
	 */
	if (rx->sdata->vif.type == NL80211_IFTYPE_ADHOC) {
		u8 *bssid = ieee80211_get_bssid(hdr, rx->skb->len,
						NL80211_IFTYPE_ADHOC);
		if (atbm_compare_ether_addr(bssid, rx->sdata->u.ibss.bssid) == 0) {
			sta->last_rx = jiffies;
			if (ieee80211_is_data(hdr->frame_control)) {
				sta->last_rx_rate_idx = status->rate_idx;
				sta->last_rx_rate_flag = status->flag;
			}
		}
	} else 
#endif
	if (!is_multicast_ether_addr(hdr->addr1)) {
		/*
		 * Mesh beacons will update last_rx when if they are found to
		 * match the current local configuration when processed.
		 */
		sta->last_rx = jiffies;
		if (ieee80211_is_data(hdr->frame_control)) {
			sta->last_rx_rate_idx = status->rate_idx;
			sta->last_rx_rate_flag = status->flag;
		}
	}

	//atbm_printk_always("ieee80211_rx_h_sta_process-jiff-%ld, s_signal-%d\n", sta->last_rx, status->signal);


	if (!(status->rx_flags & IEEE80211_RX_RA_MATCH))
		return RX_CONTINUE;
	sta->rx_fragments++;
	sta->rx_bytes += rx->skb->len;
	sta->last_signal = status->signal;
	
	if(rx->sdata->vif.type != NL80211_IFTYPE_STATION){
		atbm_ewma_add(&sta->avg_signal, -status->signal);
 	}else{
	 	if(ieee80211_is_beacon(hdr->frame_control)){
			atbm_ewma_add(&sta->avg_signal, -status->signal);
		}else if(ieee80211_is_data(hdr->frame_control)){
			atbm_ewma_add(&sta->avg_signal_data, -status->signal);
		}
 	}
	//atbm_ewma_add(&sta->avg_signal, -status->signal);

	cur_signal = status->signal;
	if(cur_signal >= 2)
		cur_signal = 2;

	if (!ieee80211_is_data(hdr->frame_control)){
		cur_signal -= 3;
	}

	if (ieee80211_is_data(hdr->frame_control)) {
		rate_control_rx_status(rx->local,rx->local->hw.wiphy->bands[status->band],sta,skb);	
    }
	
	sta->last_signal2 = (s8)-atbm_ewma_read(&sta->avg_signal);//cur_signal;
//	if(status->flag & RX_FLAG_HT || status->rate_idx >= 4){
	atbm_ewma_add(&sta->avg_signal2, -sta->last_signal2);
//	}
	/*
	 * Change STA power saving mode only at the end of a frame
	 * exchange sequence.
	 */
	if (!(sta->local->hw.flags & IEEE80211_HW_AP_LINK_PS) &&
	    !ieee80211_has_morefrags(hdr->frame_control) &&
	    !(status->rx_flags & IEEE80211_RX_DEFERRED_RELEASE) &&
	    (rx->sdata->vif.type == NL80211_IFTYPE_AP ||
	     rx->sdata->vif.type == NL80211_IFTYPE_AP_VLAN)
	     #ifdef ATBM_AP_SME
	     && test_sta_flag(sta, WLAN_STA_PS_STA)
	     #endif
		 ) {
		if (test_sta_flag(sta, WLAN_STA_PS_STA)) {
			/*
			 * Ignore doze->wake transitions that are
			 * indicated by non-data frames, the standard
			 * is unclear here, but for example going to
			 * PS mode and then scanning would cause a
			 * doze->wake transition for the probe request,
			 * and that is clearly undesirable.
			 */
			if (ieee80211_is_data(hdr->frame_control) &&
			    !ieee80211_has_pm(hdr->frame_control))
				ap_sta_ps_end(sta);
		} else {
			if (ieee80211_has_pm(hdr->frame_control))
				ap_sta_ps_start(sta);
		}
	}

	/*
	 * Drop (qos-)data::nullfunc frames silently, since they
	 * are used only to control station power saving mode.
	 */
	if (ieee80211_is_nullfunc(hdr->frame_control) ||
	    ieee80211_is_qos_nullfunc(hdr->frame_control)) {
		I802_DEBUG_INC(rx->local->rx_handlers_drop_nullfunc);

		/*
		 * If we receive a 4-addr nullfunc frame from a STA
		 * that was not moved to a 4-addr STA vlan yet, drop
		 * the frame to the monitor interface, to make sure
		 * that hostapd sees it
		 */
		if (ieee80211_has_a4(hdr->frame_control) &&
		    (rx->sdata->vif.type == NL80211_IFTYPE_AP ||
		     (rx->sdata->vif.type == NL80211_IFTYPE_AP_VLAN &&
		      !rx->sdata->u.vlan.sta)))
			return RX_DROP_MONITOR;
		/*
		 * Update counter and free packet here to avoid
		 * counting this as a dropped packed.
		 */
		sta->rx_packets++;
		atbm_dev_kfree_skb(rx->skb);
		return RX_QUEUED;
	}

	return RX_CONTINUE;
} /* ieee80211_rx_h_sta_process */

static inline struct ieee80211_fragment_entry *
ieee80211_reassemble_add(struct ieee80211_sub_if_data *sdata,
			 unsigned int frag, unsigned int seq, int rx_queue,
			 struct sk_buff **skb)
{
	struct ieee80211_fragment_entry *entry;
//	int idx;

//	idx = sdata->fragment_next;
	entry = &sdata->fragments[sdata->fragment_next++];
	if (sdata->fragment_next >= IEEE80211_FRAGMENT_MAX)
		sdata->fragment_next = 0;

	if (!atbm_skb_queue_empty(&entry->skb_list)) {
#ifdef CONFIG_MAC80211_ATBM_VERBOSE_DEBUG
		struct ieee80211_hdr *hdr =
			(struct ieee80211_hdr *) entry->skb_list.next->data;
		atbm_printk_debug( "%s: RX reassembly removed oldest "
		       "fragment entry (idx=%d age=%lu seq=%d last_frag=%d "
		       "addr1=%pM addr2=%pM\n",
		       sdata->name, idx,
		       jiffies - entry->first_frag_time, entry->seq,
		       entry->last_frag, hdr->addr1, hdr->addr2);
#endif
		__atbm_skb_queue_purge(&entry->skb_list);
	}

	__atbm_skb_queue_tail(&entry->skb_list, *skb); /* no need for locking */
	*skb = NULL;
	entry->first_frag_time = jiffies;
	entry->seq = seq;
	entry->rx_queue = rx_queue;
	entry->last_frag = frag;
	entry->ccmp = 0;
	entry->extra_len = 0;
	entry->first_key = NULL;

	return entry;
}

static inline struct ieee80211_fragment_entry *
ieee80211_reassemble_find(struct ieee80211_sub_if_data *sdata,
			  unsigned int frag, unsigned int seq,
			  int rx_queue, struct ieee80211_hdr *hdr)
{
	struct ieee80211_fragment_entry *entry;
	int i, idx;

	idx = sdata->fragment_next;
	for (i = 0; i < IEEE80211_FRAGMENT_MAX; i++) {
		struct ieee80211_hdr *f_hdr;

		idx--;
		if (idx < 0)
			idx = IEEE80211_FRAGMENT_MAX - 1;

		entry = &sdata->fragments[idx];
		if (atbm_skb_queue_empty(&entry->skb_list) || entry->seq != seq ||
		    entry->rx_queue != rx_queue ||
		    entry->last_frag + 1 != frag)
			continue;

		f_hdr = (struct ieee80211_hdr *)entry->skb_list.next->data;

		/*
		 * Check ftype and addresses are equal, else check next fragment
		 */
		if (((hdr->frame_control ^ f_hdr->frame_control) &
		     cpu_to_le16(IEEE80211_FCTL_FTYPE)) ||
		    atbm_compare_ether_addr(hdr->addr1, f_hdr->addr1) != 0 ||
		    atbm_compare_ether_addr(hdr->addr2, f_hdr->addr2) != 0)
			continue;

		if (time_after(jiffies, entry->first_frag_time + 2 * HZ)) {
			__atbm_skb_queue_purge(&entry->skb_list);
			continue;
		}
		return entry;
	}

	return NULL;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_defragment(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr;
	u16 sc;
	__le16 fc;
	unsigned int frag, seq;
	struct ieee80211_fragment_entry *entry;
	struct sk_buff *skb;
	struct ieee80211_rx_status *status;

	hdr = (struct ieee80211_hdr *)rx->skb->data;
	fc = hdr->frame_control;
	sc = le16_to_cpu(hdr->seq_ctrl);
	frag = sc & IEEE80211_SCTL_FRAG;

	if (likely((!ieee80211_has_morefrags(fc) && frag == 0) ||
		   (rx->skb)->len < 24 ||
		   is_multicast_ether_addr(hdr->addr1))) {
		/* not fragmented */
		goto out;
	}
	I802_DEBUG_INC(rx->local->rx_handlers_fragments);

	if (atbm_skb_linearize(rx->skb))
		return RX_DROP_UNUSABLE;

	/*
	 *  skb_linearize() might change the skb->data and
	 *  previously cached variables (in this case, hdr) need to
	 *  be refreshed with the new data.
	 */
	hdr = (struct ieee80211_hdr *)rx->skb->data;
	seq = (sc & IEEE80211_SCTL_SEQ) >> 4;

	if (frag == 0) {
		/* This is the first fragment of a new frame. */
		entry = ieee80211_reassemble_add(rx->sdata, frag, seq,
						 rx->seqno_idx, &(rx->skb));
		if (rx->key && rx->key->conf.cipher == WLAN_CIPHER_SUITE_CCMP &&
		    ieee80211_has_protected(fc)) {
			int queue = rx->security_idx;
			/* Store CCMP PN so that we can verify that the next
			 * fragment has a sequential PN value. */
			entry->ccmp = 1;
			memcpy(entry->last_pn,
			       rx->key->u.ccmp.rx_pn[queue],
			       CCMP_PN_LEN);
			entry->first_key = rx->key;
		}
		return RX_QUEUED;
	}

	/* This is a fragment for a frame that should already be pending in
	 * fragment cache. Add this fragment to the end of the pending entry.
	 */
	entry = ieee80211_reassemble_find(rx->sdata, frag, seq,
					  rx->seqno_idx, hdr);
	if (!entry) {
		I802_DEBUG_INC(rx->local->rx_handlers_drop_defrag);
		return RX_DROP_MONITOR;
	}

	/* Verify that MPDUs within one MSDU have sequential PN values.
	 * (IEEE 802.11i, 8.3.3.4.5) */
	if (entry->ccmp) {
		int i;
		u8 pn[CCMP_PN_LEN], *rpn;
		int queue;
		if (!rx->key || rx->key->conf.cipher != WLAN_CIPHER_SUITE_CCMP || !ieee80211_has_protected(fc)){
			atbm_printk_err("%s:rx new frag enc err\n",__func__);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
			atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "rx new frag enc err\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
			return RX_DROP_UNUSABLE;
		}
		/*
		*fragment must be enc with only one key.
		*/
		atbm_printk_debug("%s:first_key(%p),key(%p)\n",__func__,entry->first_key,rx->key);
		
		if((entry->first_key != rx->key) || 
		   (memcmp(entry->first_key->conf.key,rx->key->conf.key,entry->first_key->conf.keylen))){
		   __atbm_skb_queue_purge(&entry->skb_list);
		   atbm_printk_err("%s:key change\n",__func__);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		   atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "key change\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		   return RX_DROP_UNUSABLE;
		}
		memcpy(pn, entry->last_pn, CCMP_PN_LEN);
		for (i = CCMP_PN_LEN - 1; i >= 0; i--) {
			pn[i]++;
			if (pn[i])
				break;
		}
		queue = rx->security_idx;
		rpn = rx->key->u.ccmp.rx_pn[queue];
		if (memcmp(pn, rpn, CCMP_PN_LEN)){
			atbm_printk_err("pn[%pM],rpn(%pM)\n",pn,rpn);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
			atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "pn not match\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
			return RX_DROP_UNUSABLE;
		}
		memcpy(entry->last_pn, pn, CCMP_PN_LEN);
	}else if(entry->first_key != rx->key){
		atbm_printk_err("%s:entry->first_key != rx->key \n",__func__);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "entry->first_key != rx->key\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		__atbm_skb_queue_purge(&entry->skb_list);
		return RX_DROP_UNUSABLE;
	}else if(entry->first_key && rx->key && 
		     (memcmp(entry->first_key->conf.key,rx->key->conf.key,entry->first_key->conf.keylen))){
		atbm_printk_err("%s:rx->key has update\n",__func__);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "rx->key has update\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		__atbm_skb_queue_purge(&entry->skb_list);
		return RX_DROP_UNUSABLE;
	}else if(entry->first_key && !ieee80211_has_protected(fc)){
		atbm_printk_err("%s:new frag not enc\n",__func__);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_ERR_DECRYPT, "new frag not enc\n");
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		__atbm_skb_queue_purge(&entry->skb_list);
		return RX_DROP_UNUSABLE;
	}

	atbm_skb_pull(rx->skb, ieee80211_hdrlen(fc));
	__atbm_skb_queue_tail(&entry->skb_list, rx->skb);
	entry->last_frag = frag;
	entry->extra_len += rx->skb->len;
	if (ieee80211_has_morefrags(fc)) {
		rx->skb = NULL;
		return RX_QUEUED;
	}

	rx->skb = __atbm_skb_dequeue(&entry->skb_list);
	if (atbm_skb_tailroom(rx->skb) < entry->extra_len) {
		I802_DEBUG_INC(rx->local->rx_expand_skb_head2);
		if (unlikely(atbm_pskb_expand_head(rx->skb, 0, entry->extra_len,
					      GFP_ATOMIC))) {
			atbm_printk_err("%s:tailroom(%d),extra_len(%d)\n",__func__,atbm_skb_tailroom(rx->skb),entry->extra_len);
			I802_DEBUG_INC(rx->local->rx_handlers_drop_defrag);
			__atbm_skb_queue_purge(&entry->skb_list);
			return RX_DROP_UNUSABLE;
		}
	}
	while ((skb = __atbm_skb_dequeue(&entry->skb_list))) {
		memcpy(atbm_skb_put(rx->skb, skb->len), skb->data, skb->len);
		atbm_dev_kfree_skb(skb);
	}

	/* Complete frame has been reassembled - process it now */
	status = IEEE80211_SKB_RXCB(rx->skb);
	status->rx_flags |= IEEE80211_RX_FRAGMENTED;

 out:
	if (rx->sta)
		rx->sta->rx_packets++;
	if (is_multicast_ether_addr(hdr->addr1))
		rx->local->dot11MulticastReceivedFrameCount++;
	return RX_CONTINUE;
}

static int
ieee80211_802_1x_port_control(struct ieee80211_rx_data *rx)
{
	if (unlikely(!rx->sta ||
	    !test_sta_flag(rx->sta, WLAN_STA_AUTHORIZED)))
		return -EACCES;

	return 0;
}

static int
ieee80211_drop_unencrypted(struct ieee80211_rx_data *rx, __le16 fc)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);

	/*
	 * Pass through unencrypted frames if the hardware has
	 * decrypted them already.
	 */
	if (status->flag & RX_FLAG_DECRYPTED)
		return 0;

	/* Drop unencrypted frames if key is set. */
	if (unlikely(!ieee80211_has_protected(fc) &&
		     !ieee80211_is_nullfunc(fc) &&
		     ieee80211_is_data(fc) &&
		     (rx->key || rx->sdata->drop_unencrypted)))
		return -EACCES;

	return 0;
}

static int
ieee80211_drop_unencrypted_mgmt(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	__le16 fc = hdr->frame_control;

	/*
	 * Pass through unencrypted frames if the hardware has
	 * decrypted them already.
	 */
	if (status->flag & RX_FLAG_DECRYPTED)
		return 0;

	if (rx->sta && test_sta_flag(rx->sta, WLAN_STA_MFP)) {
		if (unlikely(!ieee80211_has_protected(fc) &&
			     ieee80211_is_unicast_robust_mgmt_frame(rx->skb) &&
			     rx->key)) {
			#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,11,0))
			if (ieee80211_is_deauth(fc))
				cfg80211_send_unprot_deauth(rx->sdata->dev,
							    rx->skb->data,
							    rx->skb->len);
			else if (ieee80211_is_disassoc(fc))
				cfg80211_send_unprot_disassoc(rx->sdata->dev,
							      rx->skb->data,
							      rx->skb->len);
			#else
			if (ieee80211_is_deauth(fc) ||
			    ieee80211_is_disassoc(fc))
				cfg80211_rx_unprot_mlme_mgmt(rx->sdata->dev,
							     rx->skb->data,
							     rx->skb->len);
			#endif
			return -EACCES;
		}
		/* BIP does not use Protected field, so need to check MMIE */
		if (unlikely(ieee80211_is_multicast_robust_mgmt_frame(rx->skb) &&
			     ieee80211_get_mmie_keyidx(rx->skb) < 0)) {
			#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,11,0))
			if (ieee80211_is_deauth(fc))
				cfg80211_send_unprot_deauth(rx->sdata->dev,
							    rx->skb->data,
							    rx->skb->len);
			else if (ieee80211_is_disassoc(fc))
				cfg80211_send_unprot_disassoc(rx->sdata->dev,
							      rx->skb->data,
							      rx->skb->len);
			#else
			if (ieee80211_is_deauth(fc) ||
			    ieee80211_is_disassoc(fc))
				cfg80211_rx_unprot_mlme_mgmt(rx->sdata->dev,
							     rx->skb->data,
							     rx->skb->len);

			#endif
			return -EACCES;
		}
		/*
		 * When using MFP, Action frames are not allowed prior to
		 * having configured keys.
		 */
		if (unlikely(ieee80211_is_action(fc) && !rx->key &&
				atbm_ieee80211_is_robust_mgmt_frame( rx->skb)
			))
			return -EACCES;
	}

	return 0;
}

static int
__ieee80211_data_to_8023(struct ieee80211_rx_data *rx, bool *port_control)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	bool check_port_control = false;
	struct ethhdr *ehdr;
	int ret;

	*port_control = false;
	if (ieee80211_has_a4(hdr->frame_control) &&
	    sdata->vif.type == NL80211_IFTYPE_AP_VLAN && !sdata->u.vlan.sta)
		return -1;

	if (sdata->vif.type == NL80211_IFTYPE_STATION &&
	    !!sdata->u.mgd.use_4addr != !!ieee80211_has_a4(hdr->frame_control)) {

		if (!sdata->u.mgd.use_4addr)
			return -1;
		else
			check_port_control = true;
	}

	if (is_multicast_ether_addr(hdr->addr1) &&
	    sdata->vif.type == NL80211_IFTYPE_AP_VLAN && sdata->u.vlan.sta)
		return -1;

	ret = ieee80211_data_to_8023(rx->skb, sdata->vif.addr, sdata->vif.type);
	if (ret < 0)
		return ret;

	ehdr = (struct ethhdr *) rx->skb->data;
	if (ehdr->h_proto == rx->sdata->control_port_protocol)
		*port_control = true;
	else if (check_port_control)
		return -1;

	return 0;
}

/*
 * requires that rx->skb is a frame with ethernet header
 */
static bool ieee80211_frame_allowed(struct ieee80211_rx_data *rx, __le16 fc)
{
	static const u8 pae_group_addr[ETH_ALEN] __aligned(2)
		= { 0x01, 0x80, 0xC2, 0x00, 0x00, 0x03 };
	struct ethhdr *ehdr = (struct ethhdr *) rx->skb->data;

	/*
	 * Allow EAPOL frames to us/the PAE group address regardless
	 * of whether the frame was encrypted or not.
	 */
	if (ehdr->h_proto == rx->sdata->control_port_protocol &&
	    (atbm_compare_ether_addr(ehdr->h_dest, rx->sdata->vif.addr) == 0 ||
	     atbm_compare_ether_addr(ehdr->h_dest, pae_group_addr) == 0))
		return true;

	if (ieee80211_802_1x_port_control(rx) ||
	    ieee80211_drop_unencrypted(rx, fc))
		return false;

	return true;
}

/* ******************************************************************** */
#include <linux/udp.h>
#include <net/ip.h>
/* D	HCP port*/
#define IS_BOOTP_PORT(src_port,des_port) ((((src_port) == 67)&&((des_port) == 68)) || \
										   (((src_port) == 68)&&((des_port) == 67)))

int ieee80211_is_dhcp_frame(struct sk_buff *skb)
{
	const struct iphdr *ip; 
	struct ethhdr *ehdr = (struct ethhdr *) skb->data;

	ip =(struct iphdr *)((u8*)ehdr +sizeof(struct ethhdr));
	if (ehdr->h_proto ==htons(ETH_P_IP))	{
		if (IPPROTO_UDP==ip->protocol) {
			struct udphdr *udph=(struct udphdr *)((u8*)ip+(ip->ihl<<2));
			if(IS_BOOTP_PORT(ntohs(udph->source),ntohs(udph->dest)))	{
				return 1;
			}
		}
	}
	return 0;
}
static bool ieee80211_deliver_special_pae(struct ieee80211_sub_if_data* sdata, struct sk_buff* skb)
{
	if (sdata->vif.type != NL80211_IFTYPE_STATION) {
		return false;
	}

	if(skb->protocol != cpu_to_be16(ETH_P_PAE)){
		return false;
		
	}

	skb->cb[0] = IEEE80211_IF_FRAME_TYPE_PAE;
	atbm_skb_queue_tail(&sdata->skb_deliver, skb);
	ieee80211_queue_work(&sdata->local->hw, &sdata->work);
	return true;
}
static bool ieee80211_deliver_special_dhcp(struct ieee80211_sub_if_data* sdata, struct sk_buff* skb)
{
	struct iphdr* iph;
	struct udphdr* udph;
	
	if(ieee80211_dhcp_running(sdata) == false){
		return false;
	}
	
	if (skb->protocol != htons(ETH_P_IP)) {
		return false;
	}

	iph = (struct iphdr*)skb->data;
	
	if (iph->protocol != IPPROTO_UDP)
		return false;

	udph = (struct udphdr*)((u8*)iph + (iph->ihl) * 4);
	
	if (!IS_BOOTP_PORT(ntohs(udph->source), ntohs(udph->dest)))
		return false;
	skb->cb[0] = IEEE80211_IF_FRAME_TYPE_DHCP;
	atbm_skb_queue_tail(&sdata->skb_deliver, skb);
	ieee80211_queue_work(&sdata->local->hw, &sdata->work);
	
	return true;
}
#ifdef  CONFIG_SUPPORT_MIAP_BUG

void atbm_checkif_delba_err_init(struct ieee80211_sub_if_data* sdata)
{
	sdata->b_use_fix_tid = 0;
	sdata->fix_tid = 0;	
	sdata->fix_tid_change_cnt = 0;
	sdata->last_fix_tid_time = jiffies;

}
/*
小米AP RVR 测试会进入一种很奇怪的状态,
重传包乱序时 AP 已经收到，但是不转发
redmine 10321，
目前做法是重新建立ADDBA 连接，或者换一个TID 去触发新的ADDBA 都能使吞吐变好，
*/
extern int ampdu;
int g_test_change = 0;
int g_havetxfailsn = 0;
unsigned long g_havetxfailsn_time = 0;
void atbm_checkif_delba_err(struct ieee80211_sub_if_data* sdata,struct sta_info *sta, struct sk_buff* skb)
{
	u8 * buf = skb->data;	
	int ip_hdr_len;
	int tcp_hdr_len;
	u8 len;
	struct ethhdr *ethhdr;
	struct atbm_iphdr *iphdr;
	struct atbm_tcphdr *tcphdr;
	bool isTcpSAck = 0;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	u32 ack_seq,rseq;

	if(sdata == NULL){
		return ;
	}
	if(sdata->vif.type != NL80211_IFTYPE_STATION){
		return ;
	}
	//非QUALCOMM_AP 时不考虑
	if((sdata->flags & IEEE80211_SDATA_QUALCOMM_AP)==0){
		return ;
	}
	//支持ampdu功能才继续检查
	if(!sta_support_aggr(sta)){
		//printk("%s %d\n",__func__,__LINE__);
		return ;
	}
	if(!(ampdu)){
		return ;
	}
	//如果有failsn 那么一段实际内不看tcpack 状态	
	if(g_havetxfailsn){
		//printk("%s %d last_signal2 %d\n",__func__,__LINE__,sta->last_signal2);
		//1 秒钟之内不看ack状态，因为肯定会出现sack
		if (!time_after(jiffies, g_havetxfailsn_time + 1*HZ)){
			//printk("%s %d\n",__func__,__LINE__);
			return ;
		}
		//printk("%s %d\n",__func__,__LINE__);
		g_havetxfailsn = 0;
	}
	//如果信号强度太弱时不考虑
	if(sta->last_signal2 < -70){
		//printk("%s %d last_signal2 %d\n",__func__,__LINE__,sta->last_signal2);
		return ;
	}
	//如果不是vht 与 HE 速率时也不考虑
	if((status->flag & (RX_FLAG_HE|RX_FLAG_VHT|RX_FLAG_HT))==0){
		//printk("%s %d,flag=%x\n",__func__,__LINE__,status->flag);
		return ;
	}
	if((sdata->traffic.current_tx_tp_half1 < (10*1000*1000/5)/*2M*/)
		||(sdata->traffic.current_tx_tp_half2 < (10*1000*1000/5)/*2M*/)
		||(sdata->traffic.current_tx_tp_half3 < (10*1000*1000/5)/*2M*/)
		||(sdata->traffic.current_tx_tp_half4 < (10*1000*1000/5)/*2M*/)
		||(sdata->traffic.current_tx_tp_half5 < (10*1000*1000/5)/*2M*/)
		||(sdata->traffic.current_tx_tp < (18*1000*1000)/*18M*/)
		||(sdata->traffic.current_tx_tp > 45*1000*1000/*45M*/)){
	/*	printk("%s %d,current_tx_tp=%d,half %d %d %d %d %d\n",__func__,__LINE__,sdata->traffic.current_tx_tp
			,sdata->traffic.current_tx_tp_half1
			,sdata->traffic.current_tx_tp_half2
			,sdata->traffic.current_tx_tp_half3
			,sdata->traffic.current_tx_tp_half4
			,sdata->traffic.current_tx_tp_half5);*/
		return ;
	}
	//长度太长时肯定不是tcpack
	if ((skb->len) > TCPACKOFFLOAD_MAX_ACK_LEN){
		//printk("%s %d len %d\n",__func__,__LINE__,cpu_to_le16(skb->len));
		return;
	}
	//如果已经切换tid，那么5秒钟之内不再切换
	if((sdata->b_use_fix_tid) && (!time_after(jiffies,  sdata->last_fix_tid_time + 5*HZ))){
	//	printk("%s %d\n",__func__,__LINE__);
		return ;
	}
	
	//解析tcp/ip头，只有tcp/ip包ack包才考虑
	ethhdr = (struct ethhdr *)buf;
	if (ethhdr->h_proto != htons(ETH_P_IP)){
		//printk("%s %d\n",__func__,__LINE__);
		return ;
	}
	
	iphdr = (struct atbm_iphdr *)(ethhdr + 1);
	if ((iphdr->version != 4) || (iphdr->protocol != IPPROTO_TCP)){
		//printk("%s %d\n",__func__,__LINE__);
		return ;
	}
	
	ip_hdr_len = iphdr->ihl * 4;
	tcphdr = (struct atbm_tcphdr*)((u8*)(iphdr)+ip_hdr_len);
	tcp_hdr_len = tcphdr->doff *4;
	//if not tcp ack drop
	if (!tcphdr->ack){
		//printk("%s %d\n",__func__,__LINE__);
		return ;
	}
	//test code，need remove later
	if(g_test_change==1){
		g_test_change = 0;			
		printk("checkif_delba_err test g_test_change\n");
		goto __start_fix_tid;
	}
	//只有带option SACK的ack 才考虑
	if (tcp_hdr_len < 32){	
		//if(tcp_hdr_len != 20)
		//printk("%s %d tcp_hdr_len %d\n",__func__,__LINE__,tcp_hdr_len);
		return ;
	}
	//获取tcp option 字段指针;
	buf = (u8 *)tcphdr + 20;
	//解析ack
	tcp_hdr_len =tcp_hdr_len-20;//option len 
	while(tcp_hdr_len > 0){
		if(buf[0] == 1)/*Kind is NOP*/
		{
			buf++;
			tcp_hdr_len--;
		}
		else if(buf[0] == 5){/*Kind is SACK*/
			//printk("checkif_delba_err SACK\n");
			len = buf[1];
			if((len) > tcp_hdr_len){
				//len error
				return ;
			}
			if(len >= 10){
				ack_seq = ntohl(tcphdr->ack_seq);
				rseq = *(u32 *)&buf[6];
				rseq = ntohl(rseq);
				//if ack seq == SACK SRE,just drop
				if((((s32)((s32)(ack_seq)-(s32)(rseq))) >= 0)){
					printk("checkif_delba_err ack seq >= SACK SRE %d,%d drop\n",ack_seq,rseq);	
					return;
				}
__start_fix_tid:
				//OK
				isTcpSAck = 1;
				//if first check，set tid to 1
				if(sdata->b_use_fix_tid == 0){
					sdata->b_use_fix_tid = 1;
					sdata->fix_tid = 1;
				}
				else {
					//change tid
					sdata->fix_tid++;
					if(sdata->fix_tid > 7){
						sdata->fix_tid=7;
						//
						sdata->last_fix_tid_time = jiffies;
						printk("checkif_delba_err fix_tid:%d\n", sdata->fix_tid);
						return;
					}
				}
				sdata->last_fix_tid_time = jiffies;
				printk("checkif_delba_err fix_tid:%d\n", sdata->fix_tid);			
				printk("current_tx_tp=%d,half %d %d %d %d %d\n",sdata->traffic.current_tx_tp
																			,sdata->traffic.current_tx_tp_half1
																			,sdata->traffic.current_tx_tp_half2
																			,sdata->traffic.current_tx_tp_half3
																			,sdata->traffic.current_tx_tp_half4
																			,sdata->traffic.current_tx_tp_half5);
			#if 0
				//删除另一个tid，这样建立和删除不是同一个tid 可以减少时间
				struct tid_ampdu_tx * tid_tx = rcu_dereference_protected_tid_tx(sta, sdata->fix_tid);
				if (tid_tx && test_bit(HT_AGG_STATE_OPERATIONAL, &tid_tx->state)) {	
				
					 /*
					* reinit the addba limit
					*/
					spin_lock_bh(&sta->lock);
					ratelimit_state_init(&sta->ampdu_mlme.trylimit[sdata->fix_tid],5*HZ,HT_AGG_TX_BURST);
					spin_unlock_bh(&sta->lock);
					printk("ratelimit_state_init fix_tid:%d\n", sdata->fix_tid);	
					//if have addba, need delba first					
					ieee80211_stop_tx_ba_session(&sta->sta, sdata->fix_tid);
				}
			#endif //0
				return ;
			}
			return ;			
		}
		else {//other
			//printk("checkif_delba_ buf[0] %x\n",buf[0]);
			len = buf[1];
			if((len) > tcp_hdr_len){
				//len error
				return ;
			}
			if(len==0)
				return;
			buf += (len);
			tcp_hdr_len -= (len);
		}
	}		
	
	return ;
}
#endif  //CONFIG_SUPPORT_MIAP_BUG
#ifdef CONFIG_ATBM_SUPPORT_GRO
/*
*only support ipv4 tcp
*/
/**
 * @brief GRO 数据包检测和处理函数
 * 
 * @details 此函数用于检测接收到的数据包是否符合 GRO (Generic Receive Offload) 处理条件。
 *          仅支持 IPv4 TCP 数据包，会对数据包进行多层验证（协议类型、头部完整性、校验和等），
 *          验证通过后将数据包加入 GRO 队列，由 NAPI 机制进行批量处理和聚合。
 * 
 * **处理流程**:
 * 1. **NAPI 状态检查**:
 *    - 检查接口是否已启用 NAPI（`SDATA_STATE_NAPI` 标志）
 *    - 如果未启用，直接退出（不进行 GRO 处理）
 * 
 * 2. **协议类型检查**:
 *    - 检查 `skb->protocol` 是否为 `ETH_P_IP`（IPv4 协议）
 *    - 如果不是 IPv4 包，直接退出
 * 
 * 3. **IP 头部基本检查**:
 *    - 检查 skb 是否有足够空间容纳 IP 头部（`atbm_pskb_may_pull()`）
 *    - 提取 IP 头部指针
 *    - 检查 IP 协议类型是否为 TCP（`IPPROTO_TCP`）
 *    - 检查 IP 版本是否为 4（`iph->version == 4`）
 *    - 检查 IP 头部长度是否合法（`iph->ihl >= 5`，最小 20 字节）
 *    - 检查接收长度是否大于等于 IP 头部长度
 * 
 * 4. **IP 头部完整性检查**:
 *    - 计算 IP 头部长度: `iphdr_len = iph->ihl * 4`
 *    - 检查 skb 是否有足够空间容纳完整 IP 头部
 *    - 验证 IP 校验和（`ip_fast_csum()`）
 *    - 检查接收长度是否大于等于 IP 总长度（`iph->tot_len`）
 * 
 * 5. **TCP 头部基本检查**:
 *    - 检查 skb 是否有足够空间容纳 TCP 头部（`sizeof(struct atbm_tcphdr) + iphdr_len`）
 *    - 提取 TCP 头部指针: `th = (struct atbm_tcphdr *)(skb->data + iph->ihl*4)`
 *    - 检查接收长度是否大于等于 IP 头部长度 + TCP 头部最小长度
 *    - 检查 TCP 头部长度是否合法（`th->doff >= sizeof(struct atbm_tcphdr) / 4`，最小 5 个 32 位字）
 * 
 * 6. **TCP 头部完整性检查**:
 *    - 检查 skb 是否有足够空间容纳完整 TCP 头部（`th->doff * 4 + iphdr_len`）
 *    - TCP 头部长度 = `th->doff * 4`（以字节为单位）
 * 
 * 7. **TCP 校验和验证**:
 *    - 计算 TCP 校验和: `tcp_v4_check(tot_len - iph->ihl*4, iph->saddr, iph->daddr, ...)`
 *    - TCP 数据长度 = `tot_len - iph->ihl*4`（IP 总长度 - IP 头部长度）
 *    - 如果校验和错误，打印错误日志并退出
 *    - 如果校验和正确，设置 `skb->ip_summed = CHECKSUM_UNNECESSARY`（表示硬件已校验或校验通过）
 * 
 * 8. **GRO 队列处理**（加锁保护）:
 *    - 加锁: `spin_lock_irqsave(&sdata->napi_rx_list.lock, flags)`
 *    - **纯 ACK 包优化**:
 *      - 如果 TCP 包是纯 ACK（`th->ack` 为真）且数据长度为 TCP 头部长度
 *        （`tot_len - iph->ihl * 4 == th->doff * 4`）且队列为空:
 *        - 跳过 GRO 处理，直接返回（纯 ACK 包不需要 GRO 聚合）
 *    - **加入 GRO 队列**:
 *      - 调用 `__ieee80211_sdata_napi_sched()` 将数据包加入 GRO 队列
 *      - 设置返回值 `ret = true`（表示数据包已被 GRO 处理）
 *    - 解锁: `spin_unlock_irqrestore(&sdata->napi_rx_list.lock, flags)`
 * 
 * **返回值**:
 * - `true`: 数据包已加入 GRO 队列，由 GRO 机制处理（调用者不应再处理此 skb）
 * - `false`: 数据包不符合 GRO 条件或处理失败，调用者应继续正常处理
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或网络协议栈上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **关键检查点**:
 * 1. NAPI 状态: 必须已启用 NAPI
 * 2. 协议类型: 必须是 IPv4 TCP
 * 3. IP 头部: 版本、长度、校验和必须正确
 * 4. TCP 头部: 长度、校验和必须正确
 * 5. 数据完整性: skb 必须有足够空间容纳所有头部
 * 
 * **优化策略**:
 * - **纯 ACK 包跳过**: 纯 TCP ACK 包（无数据载荷）且队列为空时，跳过 GRO 处理
 *   - 原因: 纯 ACK 包通常很小，不需要 GRO 聚合，直接处理可以减少延迟
 * 
 * **错误处理**:
 * - 任何检查失败都会跳转到 `exit` 标签，返回 `false`
 * - 校验和错误会打印错误日志，但不影响其他数据包的处理
 * 
 * @param sdata 指向 ieee80211_sub_if_data 结构体的指针，包含接口信息
 * @param skb 指向接收到的网络数据包的指针
 * 
 * @return bool
 *         - true: 数据包已加入 GRO 队列，由 GRO 机制处理
 *         - false: 数据包不符合 GRO 条件或处理失败，应继续正常处理
 * 
 * @note 此函数仅支持 IPv4 TCP 数据包，其他协议的数据包会直接返回 false
 * @note 函数会进行严格的协议验证和校验和检查，确保数据包完整性
 * @note 纯 ACK 包优化可以减少不必要的 GRO 处理开销
 * @note 队列操作在自旋锁保护下进行，确保线程安全
 * 
 * @see __ieee80211_sdata_napi_sched() - GRO 队列调度函数
 * @see ieee80211_rx_napi_poll() - NAPI poll 函数，处理 GRO 队列
 * @see ieee80211_deliver_special() - 特殊数据包处理分发函数
 */
static bool ieee80211_deliver_special_napi(struct ieee80211_sub_if_data* sdata, struct sk_buff* skb)
{
	struct atbm_iphdr* iph;        /* IP 头部指针 */
	struct atbm_tcphdr *th;        /* TCP 头部指针 */
	int receive_len = skb->len;    /* 接收到的数据包总长度 */
	int tot_len;                   /* IP 总长度（从 IP 头部提取） */
	int iphdr_len;                 /* IP 头部长度（字节） */
	unsigned long flags;           /* 中断标志（用于自旋锁） */
    bool ret = false;              /* 返回值（是否已加入 GRO 队列） */

	/* 1. NAPI 状态检查 */
	/* 检查接口是否已启用 NAPI，如果未启用则退出（不进行 GRO 处理） */
	if(test_bit(SDATA_STATE_NAPI, &sdata->state) == 0){
        goto exit;  /* NAPI 未启用，退出 */
	}

	/* 2. 协议类型检查 */
	/* 检查是否为 IPv4 协议，如果不是则退出 */
	if (skb->protocol != htons(ETH_P_IP)) {
        goto exit;  /* 不是 IPv4 包，退出 */
	}
	
	/* 3. IP 头部基本检查 */
	/* 检查 skb 是否有足够空间容纳 IP 头部（最小 20 字节） */
	if (!atbm_pskb_may_pull(skb, sizeof(struct atbm_iphdr))){
		atbm_printk_err("napi ip raw header not enough\n");
        goto exit;  /* IP 头部空间不足，退出 */
	}
	
	/* 提取 IP 头部指针 */
	iph = (struct atbm_iphdr*)skb->data;

	/* 检查 IP 协议类型是否为 TCP */
	if(iph->protocol != IPPROTO_TCP){
        goto exit;  /* 不是 TCP 包，退出 */
	}

	/* 检查 IP 版本和头部长度 */
	/* IP 版本必须为 4，IP 头部长度必须 >= 5（最小 20 字节） */
	if (iph->ihl < 5 || iph->version != 4)
        goto exit;  /* IP 版本或头部长度不合法，退出 */

	/* 检查接收长度是否大于等于 IP 头部长度 */
	if (receive_len < iph->ihl*4)
        goto exit;  /* 接收长度不足，退出 */
	
	/* 计算 IP 头部长度（字节） */
	iphdr_len = iph->ihl*4;
	
	/* 检查 skb 是否有足够空间容纳完整 IP 头部 */
	if (!atbm_pskb_may_pull(skb, iphdr_len)){
		atbm_printk_err("napi ip header not enough\n");
        goto exit;  /* IP 头部空间不足，退出 */
	}
	
	/* 4. IP 校验和验证 */
	/* 验证 IP 头部校验和，如果校验和错误则退出 */
	if (unlikely(ip_fast_csum((u8 *)iph, iph->ihl))){
		atbm_printk_err("napi ip csum err\n");
        goto exit;  /* IP 校验和错误，退出 */
	}
	
	/* 检查接收长度是否大于等于 IP 总长度 */
	/* IP 总长度包括 IP 头部和数据部分 */
	if (receive_len < ntohs(iph->tot_len)) {
		atbm_printk_err("napi ip len err\n");
        goto exit;  /* 接收长度小于 IP 总长度，退出 */
	}
	
	/* 5. TCP 头部基本检查 */
	/* 检查 skb 是否有足够空间容纳 TCP 头部（最小 20 字节）+ IP 头部 */
	if (!atbm_pskb_may_pull(skb, sizeof(struct atbm_tcphdr) + iphdr_len)){
		atbm_printk_err("napi tcp hdr err\n");
        goto exit;  /* TCP 头部空间不足，退出 */
	}
	
	/* 提取 IP 总长度和 TCP 头部指针 */
	tot_len = ntohs(iph->tot_len);  /* IP 总长度（网络字节序转主机字节序） */
	th = (struct atbm_tcphdr *)(skb->data + iph->ihl*4);  /* TCP 头部在 IP 头部之后 */

	/* 检查接收长度是否大于等于 IP 头部长度 + TCP 头部最小长度 */
	if(receive_len < iphdr_len + sizeof(struct atbm_tcphdr)){
		atbm_printk_err("napi tcp len err\n");
        goto exit;  /* 接收长度不足，退出 */
	}

	/* 检查 TCP 头部长度是否合法 */
	/* TCP 头部长度字段（doff）以 32 位字为单位，最小为 5（20 字节） */
	if (th->doff < sizeof(struct atbm_tcphdr) / 4){
        goto exit;  /* TCP 头部长度不合法，退出 */
	}
	
	/* 6. TCP 头部完整性检查 */
	/* 检查 skb 是否有足够空间容纳完整 TCP 头部（包括选项）+ IP 头部 */
	/* TCP 头部长度 = th->doff * 4（字节） */
	if (!atbm_pskb_may_pull(skb, th->doff * 4 + iphdr_len)){
        goto exit;  /* TCP 头部空间不足，退出 */
	}
	
	/* 7. TCP 校验和验证 */
	/* 计算并验证 TCP 校验和 */
	/* TCP 数据长度 = IP 总长度 - IP 头部长度 */
	/* 校验和计算包括: TCP 伪头部（源 IP、目标 IP、协议、TCP 长度）+ TCP 头部 + TCP 数据 */
	if(tcp_v4_check(tot_len - iph->ihl*4, iph->saddr, iph->daddr,
				  skb_checksum(skb,iphdr_len,tot_len - iphdr_len,0))){
		/* TCP 校验和错误，打印错误日志 */
		atbm_printk_err("napi tcp checksum err(%d)(%d)(%d)(%d)\n",skb->len,iph->ihl,tot_len,th->doff);
		/* 校验和错误，退出（不加入 GRO 队列） */
	}else{
		/* TCP 校验和正确，设置校验和标志 */
		/* CHECKSUM_UNNECESSARY 表示硬件已校验或校验通过，上层不需要再校验 */
		skb->ip_summed = CHECKSUM_UNNECESSARY;
	}
	
	/* 8. GRO 队列处理（加锁保护） */
	/* 加锁：保护 GRO 队列操作的原子性 */
	spin_lock_irqsave(&sdata->napi_rx_list.lock,flags);
	
	/* 纯 ACK 包优化 */
	/* 如果 TCP 包是纯 ACK（th->ack 为真）且数据长度为 TCP 头部长度（无数据载荷）
	 * 且 GRO 队列为空，则跳过 GRO 处理，直接返回
	 * 原因：纯 ACK 包通常很小，不需要 GRO 聚合，直接处理可以减少延迟
	 */
    if(th->ack && (tot_len - iph->ihl * 4 == th->doff * 4) && atbm_skb_queue_empty(&sdata->napi_rx_list)){
            /* 纯 ACK 包且队列为空，跳过 GRO 处理 */
            //atbm_printk_debug("Skipnapi\n");
    }else{
        /* 将数据包加入 GRO 队列，由 NAPI 机制进行批量处理和聚合 */
        __ieee80211_sdata_napi_sched(sdata,skb);
        ret = true;  /* 设置返回值为 true，表示数据包已加入 GRO 队列 */
    }
	
	/* 解锁 */
	spin_unlock_irqrestore(&sdata->napi_rx_list.lock,flags);
	
exit:
	/* 返回处理结果 */
	return ret;  /* true: 已加入 GRO 队列；false: 不符合条件或处理失败 */
}
#endif
static bool ieee80211_deliver_special(struct ieee80211_sub_if_data* sdata, struct sk_buff* skb)
{
	bool res;
	#define CALL_RXSPECAL(rxh)			\
	do {				\
		res = rxh(sdata,skb);		\
		if (res == true)	\
			goto handle;  \
	} while (0)	
	CALL_RXSPECAL(ieee80211_deliver_special_pae);
	CALL_RXSPECAL(ieee80211_deliver_special_dhcp);
#ifdef CONFIG_ATBM_SUPPORT_GRO
	CALL_RXSPECAL(ieee80211_deliver_special_napi);
#endif
	return false;
handle:	
	return true;
}
#if 0
static void ieee80211_deliver_dump_icmp(struct ieee80211_rx_data *rx)
{
	struct iphdr* iph;
	struct sk_buff *skb = rx->skb;
	int receive_len = skb->len;
	struct icmphdr *icmph;
	
	if (skb->protocol != htons(ETH_P_IP)) {
		return;
	}

	iph = (struct iphdr*)skb->data;
	
	if (iph->protocol != IPPROTO_ICMP)
		return;

	if (iph->ihl < 5 || iph->version != 4)
		return ;

	if (receive_len < iph->ihl*4)
		return ;

	if (receive_len < ntohs(iph->tot_len)) {
		atbm_printk_err("icmp ip len err\n");
		return ;
	}

	icmph = (struct icmphdr *)(skb->data + iph->ihl*4);

	if(receive_len < iph->ihl*4 + sizeof(struct icmphdr)){
		atbm_printk_err("icmp len err\n");
		return;
	}
	if(icmph->type == ICMP_ECHOREPLY){
		atbm_printk_err("ICMP_ECHOREPLY[%d][%d][%d][%x]\n",ntohs(icmph->un.echo.id),
			ntohs(icmph->un.echo.sequence),rx->seqno_idx,rx->seq);
	}else if(icmph->type == ICMP_ECHO){
		atbm_printk_err("ICMP_ECHO[%d][%d][%d][%x]\n",ntohs(icmph->un.echo.id),
			ntohs(icmph->un.echo.sequence),rx->seqno_idx,rx->seq);
	}
}
#endif
/*
 * requires that rx->skb is a frame with ethernet header
 */
static void
ieee80211_deliver_skb(struct ieee80211_rx_data *rx)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct net_device *dev = sdata->dev;
	struct sk_buff *skb, *xmit_skb;
//	struct sk_buff  *deliver_skb=NULL;
	struct ethhdr *ehdr = (struct ethhdr *) rx->skb->data;
	struct sta_info *dsta;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);

	skb = rx->skb;

#ifdef  CONFIG_SUPPORT_MIAP_BUG
	atbm_checkif_delba_err(sdata, rx->sta, skb);
#endif  //#ifdef  CONFIG_SUPPORT_MIAP_BUG

	xmit_skb = NULL;
#ifdef CONFIG_MAC80211_BRIDGE	
	{	
		if(ieee80211_brigde_change_rxhdr(sdata, skb)<0){
			atbm_printk_err("ieee80211_deliver_skb drop frame ,[%s]\n",sdata->name);
			atbm_dev_kfree_skb(skb);
			return;
		}
	}
#endif	// CONFIG_MAC80211_BRIDGE

	if ((sdata->vif.type == NL80211_IFTYPE_AP ||
	     sdata->vif.type == NL80211_IFTYPE_AP_VLAN) &&
	    !(sdata->flags & IEEE80211_SDATA_DONT_BRIDGE_PACKETS) &&
	    (status->rx_flags & IEEE80211_RX_RA_MATCH) &&
	    (sdata->vif.type != NL80211_IFTYPE_AP_VLAN || !sdata->u.vlan.sta)) {
		if (is_multicast_ether_addr(ehdr->h_dest)) {
			/*
			 * send multicast frames both to higher layers in
			 * local net stack and back to the wireless medium
			 */
			xmit_skb = atbm_skb_copy(skb, GFP_ATOMIC);
			if (!xmit_skb && net_ratelimit())
				atbm_printk_err( "%s: failed to clone "
				       "multicast frame\n", dev->name);
		} else {
			dsta = sta_info_get(sdata, skb->data);
			if (dsta) {
				/*
				 * The destination station is associated to
				 * this AP (in this VLAN), so send the frame
				 * directly to it and do not pass it to local
				 * net stack.
				 */
				xmit_skb = skb;
				skb = NULL;
			}
		}
	}
	if (skb) {
		int align __maybe_unused;

#if !defined(CONFIG_HAVE_EFFICIENT_UNALIGNED_ACCESS) || defined(CONFIG_ATBM_ALIGNED_ACCESS)
		/*
		 * 'align' will only take the values 0 or 2 here
		 * since all frames are required to be aligned
		 * to 2-byte boundaries when being passed to
		 * mac80211. That also explains the __skb_push()
		 * below.
		 */
		align = ((unsigned long)(skb->data + sizeof(struct ethhdr))) & (L1_CACHE_BYTES - 1);
		if (align) {
			if (WARN_ON(atbm_skb_headroom(skb) < (L1_CACHE_BYTES - 1))) {
				atbm_dev_kfree_skb(skb);
				skb = NULL;
			} else {
				u8 *data = skb->data;
				size_t len = skb_headlen(skb);
				skb->data -= align;
				memmove(skb->data, data, len);
				atbm_skb_set_tail_pointer(skb, len);
			}
		}
#endif

		if (skb) {
			/* deliver to local stack */
			skb->protocol = eth_type_trans(skb, dev);
#ifdef CHKSUM_HW_SUPPORT
			if ((dev->features & NETIF_F_RXCSUM) &&(!(status->flag &RX_FLAG_HW_CHKSUM_ERROR))){
				skb->ip_summed=CHECKSUM_UNNECESSARY;
			}else{
				skb->ip_summed=CHECKSUM_NONE;
			}
#endif
			memset(skb->cb, 0, sizeof(skb->cb));
#ifdef  SEQ_CHECK
			if(rx->wifiseq_set ){
				static u16 last_testseq = 0;
				if( rx->wifiseq != ((last_testseq+1)&4095)){
					printk("reorder[%d]\n",rx->wifiseq );
				}
				last_testseq=rx->wifiseq;
				atbm_chek_sn_loss(3,rx->wifiseq );
			}
#endif
			if(ieee80211_deliver_special(sdata,skb) == false){
				atbm_netif_rx(skb);
			}
		}
	}

	if (xmit_skb) {
		/* send to wireless media */
		xmit_skb->protocol = htons(ETH_P_802_3);
		skb_reset_network_header(xmit_skb);
		skb_reset_mac_header(xmit_skb);
		atbm_dev_queue_xmit(xmit_skb);
	}
}

/**
 * @brief AMSDU 解聚合处理函数
 * 
 * @details 此函数检测并处理接收到的 AMSDU（Aggregated MAC Service Data Unit）帧，
 *          将其拆分为多个独立的 MSDU（MAC Service Data Unit），并逐个交付给上层网络栈。
 *          AMSDU 是 802.11n 引入的帧聚合技术，允许将多个 MSDU 聚合在一个 MPDU 中传输。
 * 
 * **处理流程**:
 * 1. **前置检查**:
 *    - 验证是否为数据帧（`ieee80211_is_data(fc)`）
 *    - 验证是否包含数据载荷（`ieee80211_is_data_present(fc)`）
 *    - 验证接收状态中是否包含 AMSDU 标志（`IEEE80211_RX_AMSDU`）
 * 2. **合法性验证**:
 *    - 检查 4 地址模式与接口类型兼容性（AP_VLAN 场景）
 *    - 检查组播地址与接口类型兼容性（AP_VLAN 和 STA 4 地址模式）
 *    - 验证加密算法兼容性（不支持 WEP/TKIP，仅支持 CCMP/AES）
 * 3. **提取地址信息**: 从 802.11 头部提取目标地址（DA）和源地址（SA）
 * 4. **线性化 skb**: 调用 `atbm_skb_linearize()` 确保数据在连续内存中
 * 5. **拆分 AMSDU**: 调用 `atbm_amsdu_to_8023s()` 将 AMSDU 拆分为多个 802.3 帧
 * 6. **逐个处理**: 遍历拆分后的帧列表，验证并交付给上层
 *    - 调用 `ieee80211_frame_allowed()` 验证帧是否允许接收
 *    - 验证第一个帧的地址信息（非 AP 模式）
 *    - 更新统计信息（`rx_packets`, `rx_bytes`）
 *    - 调用 `ieee80211_deliver_skb()` 交付给上层网络栈
 * 
 * **AMSDU 格式**:
 * ```
 * [802.11 MAC Header]
 * [MSDU 1: DA(6) + SA(6) + Length(2) + LLC/SNAP(6) + Payload + Padding]
 * [MSDU 2: DA(6) + SA(6) + Length(2) + LLC/SNAP(6) + Payload + Padding]
 * ...
 * ```
 * 
 * **合法性要求**:
 * - 必须是数据帧（`ieee80211_is_data(fc)`）
 * - 必须包含数据载荷（`ieee80211_is_data_present(fc)`）
 * - 接收状态必须包含 `IEEE80211_RX_AMSDU` 标志
 * - 不支持 WEP/TKIP 加密（仅支持 CCMP/AES）
 * - 4 地址模式必须与接口类型兼容
 * - 组播地址必须与接口类型兼容
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 接收处理链（软中断上下文）
 * - 无线程切换: 在当前上下文完成所有处理
 * 
 * **返回值**:
 * - `RX_CONTINUE`: 不是 AMSDU 帧或检查未通过，继续处理链
 * - `RX_DROP_MONITOR`: 数据载荷不存在，丢弃并监控
 * - `RX_DROP_UNUSABLE`: 合法性检查失败，丢弃帧
 * - `RX_QUEUED`: AMSDU 已成功拆分并交付给上层
 * 
 * @param rx 指向 ieee80211_rx_data 结构体的指针，包含接收上下文信息
 *           - rx->skb: 指向接收到的网络数据包的指针（包含 AMSDU 帧）
 *           - rx->sdata: 指向接口数据的指针
 *           - rx->key: 指向密钥的指针（如果存在）
 *           - rx->local: 指向本地 mac80211 结构的指针
 * 
 * @return ieee80211_rx_result
 *         - RX_CONTINUE: 不是 AMSDU 帧或检查未通过，继续处理链
 *         - RX_DROP_MONITOR: 数据载荷不存在，丢弃并监控
 *         - RX_DROP_UNUSABLE: 合法性检查失败，丢弃帧
 *         - RX_QUEUED: AMSDU 已成功拆分并交付给上层
 * 
 * @note 此函数是 mac80211 接收处理链的一部分，由 `ieee80211_rx_handlers()` 调用
 * @note AMSDU 标志在 `ieee80211_rx_h_parse_qos()` 中设置（QoS Control 字段的 A-MSDU Present 位）
 * @note 拆分后的帧通过 `ieee80211_deliver_skb()` 交付给上层网络栈
 * @note 第一个帧的地址验证用于检测 AMSDU 格式错误
 * 
 * @see atbm_amsdu_to_8023s() - AMSDU 拆分函数
 * @see ieee80211_frame_allowed() - 帧接收允许检查函数
 * @see ieee80211_deliver_skb() - 交付数据包给上层网络栈
 * @see doc/RX流程说明.md - RX 接收流程详细说明文档
 */
static ieee80211_rx_result debug_noinline
ieee80211_rx_h_amsdu(struct ieee80211_rx_data *rx)
{
	struct net_device *dev = rx->sdata->dev;
	struct sk_buff *skb = rx->skb;
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
	__le16 fc = hdr->frame_control;
	struct sk_buff_head frame_list;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	u8 da[6];  /* 目标地址（Destination Address）*/
	u8 sa[6];  /* 源地址（Source Address）*/
	u8 llc[6]={0xaa,0xaa,0x03,0,0,0};  /* LLC/SNAP 头部（用于地址验证）*/
	
	bool first = true;  /* 标记是否为第一个 MSDU 帧 */

	/* 前置检查：验证是否为数据帧 */
	if (unlikely(!ieee80211_is_data(fc)))
		return RX_CONTINUE;

	/* 前置检查：验证是否包含数据载荷 */
	if (unlikely(!ieee80211_is_data_present(fc)))
		return RX_DROP_MONITOR;

	/* 前置检查：验证接收状态中是否包含 AMSDU 标志 */
	if (!(status->rx_flags & IEEE80211_RX_AMSDU))
		return RX_CONTINUE;

	/* 合法性验证：检查 4 地址模式与接口类型兼容性 */
	if (ieee80211_has_a4(hdr->frame_control) &&
	    rx->sdata->vif.type == NL80211_IFTYPE_AP_VLAN &&
	    !rx->sdata->u.vlan.sta)
		return RX_DROP_UNUSABLE;

	/* 合法性验证：检查组播地址与接口类型兼容性 */
	if (is_multicast_ether_addr(hdr->addr1) &&
	    ((rx->sdata->vif.type == NL80211_IFTYPE_AP_VLAN &&
	      rx->sdata->u.vlan.sta) ||
	     (rx->sdata->vif.type == NL80211_IFTYPE_STATION &&
	      rx->sdata->u.mgd.use_4addr)))
		return RX_DROP_UNUSABLE;
	
	/* 合法性验证：检查加密算法兼容性（AMSDU 不支持 WEP/TKIP） */
	if (rx->key) {
		/*
		 * We should not receive A-MSDUs on pre-HT connections,
		 * and HT connections cannot use old ciphers. Thus drop
		 * them, as in those cases we couldn't even have SPP
		 * A-MSDUs or such.
		 */
		switch (rx->key->conf.cipher) {
		case WLAN_CIPHER_SUITE_WEP40:
		case WLAN_CIPHER_SUITE_WEP104:
		case WLAN_CIPHER_SUITE_TKIP:
			return RX_DROP_UNUSABLE;
		default:
			break;
		}
	}
	
	/* 提取 802.11 头部中的目标地址和源地址，用于后续验证 */
	memcpy(da, ieee80211_get_DA(hdr), ETH_ALEN);
	memcpy(sa, ieee80211_get_SA(hdr), ETH_ALEN);
	
	/* 设置网络设备指针 */
	skb->dev = dev;
	
	/* 初始化拆分后的帧列表 */
	__atbm_skb_queue_head_init(&frame_list);

	/* 线性化 skb：确保数据在连续内存中（AMSDU 拆分需要） */
	if (atbm_skb_linearize(skb))
		return RX_DROP_UNUSABLE;
	
	/* 拆分 AMSDU：将 AMSDU 拆分为多个独立的 802.3 帧 */
	atbm_amsdu_to_8023s(skb, &frame_list, dev->dev_addr,
				 rx->sdata->vif.type,
				 rx->local->hw.extra_tx_headroom);
	
	/* 遍历拆分后的帧列表，逐个处理并交付给上层 */
	while (!atbm_skb_queue_empty(&frame_list)) {
		struct ethhdr *ehdr;
		
		/* 从队列中取出一个 MSDU 帧 */
		rx->skb = __atbm_skb_dequeue(&frame_list);
		ehdr = (struct ethhdr *) rx->skb->data;
		
		/* 验证帧是否允许接收（地址过滤、端口控制等） */
		if (!ieee80211_frame_allowed(rx, fc)) {
			atbm_dev_kfree_skb(rx->skb);
			first = false;
			continue;
		}

		/* 验证第一个帧的地址信息（非 AP 模式，用于检测 AMSDU 格式错误） */
		if((first== true) && 
		   rx->sdata->vif.type != NL80211_IFTYPE_AP &&
		   (memcmp(ehdr->h_dest,da,6) || /*memcmp(ehdr->h_source,sa,6) ||*/ memcmp(llc,da,6) == 0)){
		   atbm_printk_err("%s:amsdu first frame err\n",__func__);
		   atbm_dev_kfree_skb(rx->skb);
		   __atbm_skb_queue_purge(&frame_list);
		   atbm_printk_err("%s:amsdu first frame err2\n",__func__);
		   break;
		}
		
		/* 更新接收统计信息 */
		dev->stats.rx_packets++;
		dev->stats.rx_bytes += rx->skb->len;
		first = false;
		
		/* 交付数据包给上层网络栈 */
		atbm_printk_debug("%s:amsdu deliver skb\n",__func__);
		ieee80211_deliver_skb(rx);
	}

	/* 返回 RX_QUEUED 表示所有帧已成功交付给上层 */
	return RX_QUEUED;
}

#ifdef CONFIG_MAC80211_ATBM_MESH
static ieee80211_rx_result
ieee80211_rx_h_mesh_fwding(struct ieee80211_rx_data *rx)
{
	struct ieee80211_hdr *hdr;
	struct ieee80211s_hdr *mesh_hdr;
	unsigned int hdrlen;
	struct sk_buff *skb = rx->skb, *fwd_skb;
	struct ieee80211_local *local = rx->local;
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);

	hdr = (struct ieee80211_hdr *) skb->data;
	hdrlen = ieee80211_hdrlen(hdr->frame_control);
	mesh_hdr = (struct ieee80211s_hdr *) (skb->data + hdrlen);

	/* frame is in RMC, don't forward */
	if (ieee80211_is_data(hdr->frame_control) &&
	    is_multicast_ether_addr(hdr->addr1) &&
	    mesh_rmc_check(hdr->addr3, mesh_hdr, rx->sdata))
		return RX_DROP_MONITOR;

	if (!ieee80211_is_data(hdr->frame_control))
		return RX_CONTINUE;

	if (!mesh_hdr->ttl)
		/* illegal frame */
		return RX_DROP_MONITOR;

	if (ieee80211_queue_stopped(&local->hw, skb_get_queue_mapping(skb))) {
		IEEE80211_IFSTA_MESH_CTR_INC(&sdata->u.mesh,
						dropped_frames_congestion);
		return RX_DROP_MONITOR;
	}

	if (mesh_hdr->flags & MESH_FLAGS_AE) {
		struct mesh_path *mppath;
		char *proxied_addr;
		char *mpp_addr;

		if (is_multicast_ether_addr(hdr->addr1)) {
			mpp_addr = hdr->addr3;
			proxied_addr = mesh_hdr->eaddr1;
		} else {
			mpp_addr = hdr->addr4;
			proxied_addr = mesh_hdr->eaddr2;
		}

		rcu_read_lock();
		mppath = mpp_path_lookup(proxied_addr, sdata);
		if (!mppath) {
			mpp_path_add(proxied_addr, mpp_addr, sdata);
		} else {
			spin_lock_bh(&mppath->state_lock);
			if (atbm_compare_ether_addr(mppath->mpp, mpp_addr) != 0)
				memcpy(mppath->mpp, mpp_addr, ETH_ALEN);
			spin_unlock_bh(&mppath->state_lock);
		}
		rcu_read_unlock();
	}

	/* Frame has reached destination.  Don't forward */
	if (!is_multicast_ether_addr(hdr->addr1) &&
	    atbm_compare_ether_addr(sdata->vif.addr, hdr->addr3) == 0)
		return RX_CONTINUE;

	mesh_hdr->ttl--;

	if (status->rx_flags & IEEE80211_RX_RA_MATCH) {
		if (!mesh_hdr->ttl)
			IEEE80211_IFSTA_MESH_CTR_INC(&rx->sdata->u.mesh,
						     dropped_frames_ttl);
		else {
			struct ieee80211_hdr *fwd_hdr;
			struct ieee80211_tx_info *info;

			fwd_skb = atbm_skb_copy(skb, GFP_ATOMIC);

			if (!fwd_skb && net_ratelimit())
				atbm_printk_err( "%s: failed to clone mesh frame\n",
						   sdata->name);
			if (!fwd_skb)
				goto out;

			fwd_hdr =  (struct ieee80211_hdr *) fwd_skb->data;
			memcpy(fwd_hdr->addr2, sdata->vif.addr, ETH_ALEN);
			info = IEEE80211_SKB_CB(fwd_skb);
			memset(info, 0, sizeof(*info));
			info->flags |= IEEE80211_TX_INTFL_NEED_TXPROCESSING;
			info->control.vif = &rx->sdata->vif;
			if (is_multicast_ether_addr(fwd_hdr->addr1)) {
				IEEE80211_IFSTA_MESH_CTR_INC(&sdata->u.mesh,
								fwded_mcast);
				atbm_skb_set_queue_mapping(fwd_skb,
					ieee80211_select_queue(sdata, fwd_skb));
				ieee80211_set_qos_hdr(sdata, fwd_skb);
			} else {
				int err;
				/*
				 * Save TA to addr1 to send TA a path error if a
				 * suitable next hop is not found
				 */
				memcpy(fwd_hdr->addr1, fwd_hdr->addr2,
						ETH_ALEN);
				err = mesh_nexthop_lookup(fwd_skb, sdata);
				/* Failed to immediately resolve next hop:
				 * fwded frame was dropped or will be added
				 * later to the pending skb queue.  */
				if (err)
					return RX_DROP_MONITOR;

				IEEE80211_IFSTA_MESH_CTR_INC(&sdata->u.mesh,
								fwded_unicast);
			}
			IEEE80211_IFSTA_MESH_CTR_INC(&sdata->u.mesh,
						     fwded_frames);
			ieee80211_add_pending_skb(local, fwd_skb);
		}
	}

 out:
	if (is_multicast_ether_addr(hdr->addr1) ||
	    sdata->dev->flags & IFF_PROMISC)
		return RX_CONTINUE;
	else
		return RX_DROP_MONITOR;
}
#endif


static ieee80211_rx_result debug_noinline
ieee80211_rx_h_data(struct ieee80211_rx_data *rx)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct net_device *dev = sdata->dev;
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)rx->skb->data;
	__le16 fc = hdr->frame_control;
	bool port_control;
	int err;
#ifdef  SEQ_CHECK
	u16 seq = hdr->seq_ctrl>>4;
	bool unicast = 0;
#endif
	if (unlikely(!ieee80211_is_data(hdr->frame_control)))
		return RX_CONTINUE;

	if (unlikely(!ieee80211_is_data_present(hdr->frame_control)))
		return RX_DROP_MONITOR;
#ifdef  SEQ_CHECK
	//printk("rx_h_data++ %x  %x\n",hdr->frame_control,hdr->addr1[0]);
	if(/*ieee80211_is_data_qos(hdr->frame_control) && */!is_multicast_ether_addr(hdr->addr1)){
		//printk("rx_h_data2 \n");
		unicast =1;
		atbm_chek_sn_loss(1,seq);
	}
#endif
	/*
	 * Allow the cooked monitor interface of an AP to see 4-addr frames so
	 * that a 4-addr station can be detected and moved into a separate VLAN
	 */
	if (ieee80211_has_a4(hdr->frame_control) &&
	    sdata->vif.type == NL80211_IFTYPE_AP)
		return RX_DROP_MONITOR;

	err = __ieee80211_data_to_8023(rx, &port_control);
	if (unlikely(err))
		return RX_DROP_UNUSABLE;

	if (!ieee80211_frame_allowed(rx, fc))
		return RX_DROP_MONITOR;

	if (rx->sdata->vif.type == NL80211_IFTYPE_AP_VLAN &&
	    unlikely(port_control) && sdata->bss) {
		sdata = container_of(sdata->bss, struct ieee80211_sub_if_data,
				     u.ap);
		dev = sdata->dev;
		rx->sdata = sdata;
	}

#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
	atbm_wifi_log_data_rx_record(rx->skb);
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
	rx->skb->dev = dev;

	dev->stats.rx_packets++;
	dev->stats.rx_bytes += rx->skb->len;
#ifdef  SEQ_CHECK
      if(unicast){
		//printk("rx_h_data2 \n");
		atbm_chek_sn_loss(2,seq);
		rx->wifiseq = seq;		
		rx->wifiseq_set = 1;

	}
#endif
	ieee80211_deliver_skb(rx);

	return RX_QUEUED;
}
#ifdef CONFIG_ATBM_PROCESS_CTRL
static ieee80211_rx_result debug_noinline
ieee80211_rx_h_ctrl(struct ieee80211_rx_data *rx)
{
	struct ieee80211_local *local = rx->local;
	struct ieee80211_hw *hw = &local->hw;
	struct sk_buff *skb = rx->skb;
	struct ieee80211_bar *bar = (struct ieee80211_bar *)skb->data;
	struct tid_ampdu_rx *tid_agg_rx;
	u16 start_seq_num;
	u16 tid;

	if (likely(!ieee80211_is_ctl(bar->frame_control)))
		return RX_CONTINUE;

	if (ieee80211_is_back_req(bar->frame_control)) {
		struct {
			__le16 control, start_seq_num;
		} __packed bar_data;

		if (!rx->sta)
			return RX_DROP_MONITOR;

		if (skb_copy_bits(skb, offsetof(struct ieee80211_bar, control),
				  &bar_data, sizeof(bar_data)))
			return RX_DROP_MONITOR;

		tid = le16_to_cpu(bar_data.control) >> 12;

		tid_agg_rx = rcu_dereference(rx->sta->ampdu_mlme.tid_rx[tid]);
		if (!tid_agg_rx)
			return RX_DROP_MONITOR;

		start_seq_num = le16_to_cpu(bar_data.start_seq_num) >> 4;

		/* reset session timer */
		if (tid_agg_rx->timeout)
			atbm_mod_timer(&tid_agg_rx->session_timer,
				  TU_TO_EXP_TIME(tid_agg_rx->timeout));

		spin_lock(&tid_agg_rx->reorder_lock);
		/* release stored frames up to start of BAR */
		ieee80211_release_reorder_frames(hw, tid_agg_rx, start_seq_num);
		spin_unlock(&tid_agg_rx->reorder_lock);

		atbm_kfree_skb(skb);
		return RX_QUEUED;
	}

	/*
	 * After this point, we only want management frames,
	 * so we can drop all remaining control frames to
	 * cooked monitor interfaces.
	 */
	return RX_DROP_MONITOR;
}
#endif
#ifdef CONFIG_ATBM_SA_QUERY
static void ieee80211_process_sa_query_req(struct ieee80211_sub_if_data *sdata,
					   struct atbm_ieee80211_mgmt *mgmt,
					   size_t len)
{
	struct ieee80211_local *local = sdata->local;
	struct sk_buff *skb;
	struct atbm_ieee80211_mgmt *resp;

	if (atbm_compare_ether_addr(mgmt->da, sdata->vif.addr) != 0) {
		/* Not to own unicast address */
		return;
	}

	if (atbm_compare_ether_addr(mgmt->sa, sdata->u.mgd.bssid) != 0 ||
	    atbm_compare_ether_addr(mgmt->bssid, sdata->u.mgd.bssid) != 0) {
		/* Not from the current AP or not associated yet. */
		return;
	}

	if (len < 24 + 1 + sizeof(resp->u.action.u.sa_query)) {
		/* Too short SA Query request frame */
		return;
	}

	skb = atbm_dev_alloc_skb(sizeof(*resp) + local->hw.extra_tx_headroom);
	if (skb == NULL)
		return;

	atbm_skb_reserve(skb, local->hw.extra_tx_headroom);
	resp = (struct atbm_ieee80211_mgmt *) atbm_skb_put(skb, 24);
	memset(resp, 0, 24);
	memcpy(resp->da, mgmt->sa, ETH_ALEN);
	memcpy(resp->sa, sdata->vif.addr, ETH_ALEN);
	memcpy(resp->bssid, sdata->u.mgd.bssid, ETH_ALEN);
	resp->frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT |
					  IEEE80211_STYPE_ACTION);
	atbm_skb_put(skb, 1 + sizeof(resp->u.action.u.sa_query));
	resp->u.action.category = ATBM_WLAN_CATEGORY_SA_QUERY;
	resp->u.action.u.sa_query.action = WLAN_ACTION_SA_QUERY_RESPONSE;
	memcpy(resp->u.action.u.sa_query.trans_id,
	       mgmt->u.action.u.sa_query.trans_id,
	       WLAN_SA_QUERY_TR_ID_LEN);

	ieee80211_tx_skb(sdata, skb);
}
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,3,0))

static void ieee80211_rx_report_ap_beacon(struct ieee80211_rx_data *rx)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,4,0))
	int sig = 0;
	if (rx->local->hw.flags & IEEE80211_HW_SIGNAL_DBM)
			sig = status->signal;
	#endif
	#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,4,0))
	cfg80211_report_obss_beacon(rx->local->hw.wiphy,
					    rx->skb->data, rx->skb->len,
					    status->freq, GFP_ATOMIC);
	#elif(LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0))
	cfg80211_report_obss_beacon(rx->local->hw.wiphy,
					    rx->skb->data, rx->skb->len,
					    status->freq, sig, GFP_ATOMIC);
	#else
	cfg80211_report_obss_beacon(rx->local->hw.wiphy,
					    rx->skb->data, rx->skb->len,
					    status->freq, sig);
	#endif
}

#endif
static ieee80211_rx_result debug_noinline
ieee80211_rx_h_mgmt_check(struct ieee80211_rx_data *rx)
{
	struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *) rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	ieee80211_rx_result rxs;

	if (rx->skb->len < 24)
		return RX_DROP_MONITOR;
	
	if (!ieee80211_is_mgmt(mgmt->frame_control))
		return RX_DROP_MONITOR;
	/*
	 * From here on, look only at management frames.
	 * Data and control frames are already handled,
	 * and unknown (reserved) frames are useless.
	 */
	if ((status->rx_flags & IEEE80211_RX_ERP_BEACON)
		&&(sdata->vif.type==NL80211_IFTYPE_AP)) {
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,3,0))
		rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;
		atbm_skb_queue_tail(&sdata->skb_queue, rx->skb);
		ieee80211_queue_work(&rx->local->hw, &sdata->work);
		return RX_QUEUED;
#else
		ieee80211_rx_report_ap_beacon(rx);
		return RX_DROP_UNUSABLE;
#endif
	}
	
	if(status->rx_flags & IEEE80211_RX_SPECIAL_PROBE_REQ){
		rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;
		atbm_skb_queue_tail(&sdata->skb_queue, rx->skb);
		ieee80211_queue_work(&rx->local->hw, &sdata->work);
		return RX_QUEUED;
	}
	
	if (!(status->rx_flags & IEEE80211_RX_RA_MATCH))
		return RX_DROP_MONITOR;

	if (ieee80211_drop_unencrypted_mgmt(rx))
		return RX_DROP_UNUSABLE;

	rxs = ieee80211_work_rx_mgmt(rx->sdata, rx->skb);
        if (rxs != RX_CONTINUE)
                return rxs;

	return RX_CONTINUE;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_action(struct ieee80211_rx_data *rx)
{
	struct ieee80211_local *local = rx->local;
	struct ieee80211_sub_if_data *sdata = rx->sdata;
#ifdef CONFIG_ATBM_SPECTRUM_MGMT
	struct ieee80211_channel_state *chan_state = ieee80211_get_channel_state(local, sdata);
#endif
	struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *) rx->skb->data;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	int len = rx->skb->len;

	if (!ieee80211_is_action(mgmt->frame_control))
		return RX_CONTINUE;

	/* drop too small frames */
	if (len < ATBM_IEEE80211_MIN_ACTION_SIZE)
		return RX_DROP_UNUSABLE;

	if (!rx->sta && mgmt->u.action.category != ATBM_WLAN_CATEGORY_PUBLIC)
		return RX_DROP_UNUSABLE;

	if (!(status->rx_flags & IEEE80211_RX_RA_MATCH))
		return RX_DROP_UNUSABLE;

	rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;

	switch (mgmt->u.action.category) {
	case ATBM_WLAN_CATEGORY_HT:
		if(!rx->sta->sta.ht_cap.ht_supported){
			return RX_DROP_UNUSABLE;
		}
        
		/*
		*Notify Channel Width frame format(8.5.12.2),handled there.
		*
		*this action frame sended when ap want to change its receive channel width.
		*
		*receive this frame , we do not send cmd to lmac to change the channel type.
		*
		*if ap only receive 20M,tx_20M_lock will be set,then frame send by 20M.stop cca check.
		*if ap can receive 40,then we will handle send 40M or 20M.
		*
		*recieve this frame , we also start chantype_change_work,and set channel_chaging.
		*/
		if(rx->sta && WLAN_HT_ACTION_NOTIFY_CHANWIDTH == mgmt->u.action.u.ht_smps.action){
			atbm_printk_always("[RX]:CHANWIDTH,sendch(%d)\n",mgmt->u.action.u.notify_chan_width.chan_width); 
			if(mgmt->u.action.u.notify_chan_width.chan_width){
				clear_sta_flag(rx->sta,WLAN_STA_40M_CH_SEND_20M);
			}else{
				set_sta_flag(rx->sta,WLAN_STA_40M_CH_SEND_20M);
			}
			return RX_DROP_UNUSABLE;
		}
		break;
	case ATBM_WLAN_CATEGORY_PUBLIC:
		if (sdata->vif.type != NL80211_IFTYPE_STATION)
			break;
		if(ATBM_WLAN_PUB_ACTION_EX_CHL_SW_ANNOUNCE != mgmt->u.action.u.ext_chan_switch.action_code)
			break;
		if (memcmp(mgmt->bssid, sdata->u.mgd.bssid, ETH_ALEN))
			break;

		goto queue;
#ifdef CONFIG_ATBM_SUPPORT_P2P
	case ATBM_WLAN_CATEGORY_VENDOR_SPECIFIC:
		return RX_CONTINUE;
#endif /* CONFIG_ATBM_SUPPORT_P2P */
	case ATBM_WLAN_CATEGORY_BACK:
		/*
		 * The aggregation code is not prepared to handle
		 * anything but STA/AP due to the BSSID handling;
		 * IBSS could work in the code but isn't supported
		 * by drivers or the standard.
		 */
		if (sdata->vif.type != NL80211_IFTYPE_STATION &&
		    sdata->vif.type != NL80211_IFTYPE_AP_VLAN &&
		    sdata->vif.type != NL80211_IFTYPE_AP)
			break;

		/* verify action_code is present */
		if (len < ATBM_IEEE80211_MIN_ACTION_SIZE + 1)
			break;

		switch (mgmt->u.action.u.addba_req.action_code) {
		case WLAN_ACTION_ADDBA_REQ:
			if (len < (IEEE80211_MIN_ACTION_SIZE +
				   sizeof(mgmt->u.action.u.addba_req)))
				goto invalid;
			break;
		case WLAN_ACTION_ADDBA_RESP:
			if (len < (IEEE80211_MIN_ACTION_SIZE +
				   sizeof(mgmt->u.action.u.addba_resp)))
				goto invalid;
			break;
		case WLAN_ACTION_DELBA:
			if (len < (IEEE80211_MIN_ACTION_SIZE +
				   sizeof(mgmt->u.action.u.delba)))
				goto invalid;
			break;
		default:
			goto invalid;
		}
        rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_ACTION;
		goto queue;
	case ATBM_WLAN_CATEGORY_S1G:
		switch (mgmt->u.action.u.s1g.action_code) {
		case ATBM_WLAN_S1G_TWT_TEARDOWN:
			if (ieee80211_process_rx_twt_action(rx)){
                rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_ACTION;
				goto queue;
            }
			break;
		default:
			break;
		}
		break;
#ifdef CONFIG_ATBM_SPECTRUM_MGMT
	case ATBM_WLAN_CATEGORY_SPECTRUM_MGMT:
		if (chan_state->conf.channel->band != IEEE80211_BAND_5GHZ)
			break;

		if (sdata->vif.type != NL80211_IFTYPE_STATION)
			break;

		/* verify action_code is present */
		if (len < ATBM_IEEE80211_MIN_ACTION_SIZE + 1)
			break;

		switch (mgmt->u.action.u.measurement.action_code) {
		case WLAN_ACTION_SPCT_MSR_REQ:
			if (len < (ATBM_IEEE80211_MIN_ACTION_SIZE +
				   sizeof(mgmt->u.action.u.measurement)))
				break;
//			ieee80211_process_measurement_req(sdata, mgmt, len);
			goto queue;
		case WLAN_ACTION_SPCT_CHL_SWITCH:
			if (len < (ATBM_IEEE80211_MIN_ACTION_SIZE +
				   sizeof(mgmt->u.action.u.chan_switch)))
				break;

			if (sdata->vif.type != NL80211_IFTYPE_STATION)
				break;

			if (memcmp(mgmt->bssid, sdata->u.mgd.bssid, ETH_ALEN))
				break;

			goto queue;
		}
		break;
#endif
#ifdef CONFIG_ATBM_SA_QUERY
	case ATBM_WLAN_CATEGORY_SA_QUERY:
		if (len < (ATBM_IEEE80211_MIN_ACTION_SIZE +
			   sizeof(mgmt->u.action.u.sa_query)))
			break;

		switch (mgmt->u.action.u.sa_query.action) {
		case WLAN_ACTION_SA_QUERY_REQUEST:
			if (sdata->vif.type != NL80211_IFTYPE_STATION)
				break;
			ieee80211_process_sa_query_req(sdata, mgmt, len);
			goto handled;
		}
		break;
#endif
#ifdef WLAN_CAPABILITY_RADIO_MEASURE

	case ATBM_WLAN_CATEGORY_RADIO_MEASUREMENT:
#ifdef ATBM_RADIO_MEAS_CHANGE
		/* verify action_code is present before dereferencing the union */
		if (len < ATBM_IEEE80211_MIN_ACTION_SIZE + 1)
			break;
		atbm_printk_always("[KVR-RRM] [KVR-NR] if=%s sa=%pM bssid=%pM action=%u len=%d\n",
				   sdata->name, mgmt->sa, mgmt->bssid,
				   mgmt->u.action.u.measurement.action_code, len);
		if(mgmt->u.action.u.measurement.action_code == WLAN_ACTION_SPCT_TPC_REQ){
			rx->sta->req_signal = status->signal;
			rx->sta->req_snr = status->snr;
			atbm_printk_always("[KVR-RRM-MEAS-RX] TPC_REQ cache signal=%d snr=%d\n",
					   rx->sta->req_signal, rx->sta->req_snr);
		}
#endif
	if(local->ext_wfa_test_flag == 1){

	}
		break;

#endif
	case ATBM_WLAN_CATEGORY_WNM:
	{
		struct atbm_common *hw_priv = local->hw.priv;

		if(!IS_SUPPORT_5G(hw_priv->chip_id))
		{
			u8 *p_category = (u8 *)&mgmt->u.action.category;
			u8 action_code = *(p_category + 1);		
			if (action_code == 7) {
				u8 *pos = p_category + 2 + 5;
				u8 *end = ((u8 *)rx->skb->data) + rx->skb->len;
				bool has_24g_candidate = false;
				bool has_5g_candidate = false;
				bool has_candidate_list = false;

				while (pos + 2 <= end) {
					u8 id = pos[0];
					u8 ie_len = pos[1];

					if (pos + 2 + ie_len > end) {
						break;
					}

					if (id == 52 && ie_len >= 12) {
						u8 channel = pos[13];

						has_candidate_list = true;
						if (channel <= 14) {
							has_24g_candidate = true;
							break;
						} else {
							has_5g_candidate = true;
						}
					}
					pos += (2 + ie_len);
				}

				if (has_candidate_list && has_5g_candidate && !has_24g_candidate) {
					if (!is_multicast_ether_addr(mgmt->da) && !(mgmt->u.action.category & 0x80)) {
						struct sk_buff *nskb = atbm_skb_copy_expand(rx->skb, local->hw.extra_tx_headroom, 0, GFP_ATOMIC);
						if (nskb) {
							struct atbm_ieee80211_mgmt *nmgmt = (void *)nskb->data;

							nmgmt->u.action.category |= 0x80;
							memcpy(nmgmt->da, nmgmt->sa, ETH_ALEN);
							memcpy(nmgmt->sa, rx->sdata->vif.addr, ETH_ALEN);
							memset(nskb->cb, 0, sizeof(nskb->cb));
							ieee80211_tx_skb(rx->sdata, nskb);
						}
					}
					atbm_dev_kfree_skb(rx->skb);
					return RX_QUEUED;
				}
			}
		}
	}
		break;
#ifdef CONFIG_MAC80211_ATBM_MESH
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 1, 0))
	case ATBM_WLAN_CATEGORY_SELF_PROTECTED:
		switch (mgmt->u.action.u.self_prot.action_code) {
		case WLAN_SP_MESH_PEERING_OPEN:
		case WLAN_SP_MESH_PEERING_CLOSE:
		case WLAN_SP_MESH_PEERING_CONFIRM:
			if (!ieee80211_vif_is_mesh(&sdata->vif))
				goto invalid;
			if (sdata->u.mesh.security != IEEE80211_MESH_SEC_NONE)
				/* userspace handles this frame */
				break;
			goto queue;
		case WLAN_SP_MGK_INFORM:
		case WLAN_SP_MGK_ACK:
			if (!ieee80211_vif_is_mesh(&sdata->vif))
				goto invalid;
			break;
		}
		break;
#endif
	case ATBM_WLAN_CATEGORY_MESH_ACTION:
		if (!ieee80211_vif_is_mesh(&sdata->vif))
			break;
		if (mesh_action_is_path_sel(mgmt) &&
		  (!mesh_path_sel_is_hwmp(sdata)))
			break;
		goto queue;
#else
	default:
		goto handled;
#endif
	}

	return RX_CONTINUE;

 invalid:
	status->rx_flags |= IEEE80211_RX_MALFORMED_ACTION_FRM;
	/* will return in the next handlers */
	return RX_CONTINUE;

 handled:
	if (rx->sta)
		rx->sta->rx_packets++;
	atbm_dev_kfree_skb(rx->skb);
	return RX_QUEUED;

 queue:
	atbm_skb_queue_tail(&sdata->skb_queue, rx->skb);
	ieee80211_queue_work(&local->hw, &sdata->work);
	if (rx->sta)
		rx->sta->rx_packets++;
	return RX_QUEUED;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_userspace_mgmt(struct ieee80211_rx_data *rx)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);

	/* skip known-bad action frames and return them in the next handler */
	if (status->rx_flags & IEEE80211_RX_MALFORMED_ACTION_FRM)
		return RX_CONTINUE;

	if(ieee80211_is_assoc_req(((struct atbm_ieee80211_mgmt *)rx->skb->data)->frame_control)){
		u8 atbm_event[]={221,9,0xF1,0xF2,0xF3,0xF4,0x21,0x22,0x23,0x24,0x25};
		int rxmgm_len  = rx->skb->len;
		//int rxmgm_buf = rx->skb->data;
		u8* rxmgm_buf = atbm_kmalloc(rxmgm_len+sizeof(atbm_event), GFP_ATOMIC);

		memcpy(rxmgm_buf,rx->skb->data,rxmgm_len);
		memcpy(&rxmgm_buf[rxmgm_len],atbm_event,sizeof(atbm_event));
		rxmgm_len += sizeof(atbm_event);
		/*
		 * Getting here means the kernel doesn't know how to handle
		 * it, but maybe userspace does ... include returned frames
		 * so userspace can register for those to know whether ones
		 * it transmitted were processed or returned.
		 */
#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,4,0))
		if (cfg80211_rx_mgmt(rx->sdata->dev, status->freq,
				     rxmgm_buf, rxmgm_len,
				     GFP_ATOMIC)) 
#elif (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,6,0)) 
		if (cfg80211_rx_mgmt(rx->sdata->dev, status->freq,
				     -90,rxmgm_buf,rxmgm_len,
				     GFP_ATOMIC)) 
#elif  (LINUX_VERSION_IS_LESS_OR_CPTCFG(3,11,0))
		if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
				     -90,rxmgm_buf, rxmgm_len,
				     GFP_ATOMIC))
//#elif  (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,25))
#elif  (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,00))
		if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
				     -90,rxmgm_buf, rxmgm_len,0,
				     GFP_ATOMIC))
#else
		if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
				     -90,rxmgm_buf, rxmgm_len,0))
#endif
		{
			if (rx->sta)
				rx->sta->rx_packets++;
			atbm_dev_kfree_skb(rx->skb);
			atbm_kfree(rxmgm_buf);
			return RX_QUEUED;
		}
		atbm_kfree(rxmgm_buf);
		return RX_CONTINUE;
		
	}
#ifdef CONFIG_ATBM_SUPPORT_P2P
#ifdef ATBM_P2P_CHANGE
	ieee80211_parase_p2p_action_frame(rx->sdata,rx->skb,false);
#endif
#endif
	/*
	 * Getting here means the kernel doesn't know how to handle
	 * it, but maybe userspace does ... include returned frames
	 * so userspace can register for those to know whether ones
	 * it transmitted were processed or returned.
	 */
#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,4,0)) 
	if (cfg80211_rx_mgmt(rx->sdata->dev, status->freq,
			     rx->skb->data, rx->skb->len,
			     GFP_ATOMIC)) 
#elif (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3,6,0))
	if (cfg80211_rx_mgmt(rx->sdata->dev, status->freq,
			     -90,rx->skb->data, rx->skb->len,
			     GFP_ATOMIC)) 
#elif  (LINUX_VERSION_IS_LESS_OR_CPTCFG(3,11,0))
	if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
			     -90,rx->skb->data, rx->skb->len,
			     GFP_ATOMIC))
//#elif  (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,25))
#elif  (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,00))
	if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
			     -90,rx->skb->data, rx->skb->len,0,
			     GFP_ATOMIC))
#else
	if (cfg80211_rx_mgmt(&rx->sdata->wdev, status->freq,
			     -90,rx->skb->data, rx->skb->len,0))
#endif
	{
		if (rx->sta)
			rx->sta->rx_packets++;
		atbm_dev_kfree_skb(rx->skb);
		return RX_QUEUED;
	}


	return RX_CONTINUE;
}
int ieee80211_send_mgmt_to_wpa_supplicant(struct ieee80211_sub_if_data *sdata,
											  struct sk_buff *skb)
{
	struct ieee80211_rx_data rx;
	
	memset(&rx,0,sizeof(struct ieee80211_rx_data));
	rx.sdata = sdata;
	rx.skb = skb;
	rx.local = sdata->local;
	rx.seqno_idx  = NUM_RX_DATA_QUEUES;
	rx.security_idx = NUM_RX_DATA_QUEUES;

	if(ieee80211_rx_h_userspace_mgmt(&rx) == RX_QUEUED){
		return 0;
	}
	
  	return -1;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_action_return(struct ieee80211_rx_data *rx)
{
	struct ieee80211_local *local = rx->local;
	struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *) rx->skb->data;
	struct sk_buff *nskb;
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);

	if (!ieee80211_is_action(mgmt->frame_control))
		return RX_CONTINUE;

	/*
	 * For AP mode, hostapd is responsible for handling any action
	 * frames that we didn't handle, including returning unknown
	 * ones. For all other modes we will return them to the sender,
	 * setting the 0x80 bit in the action category, as required by
	 * 802.11-2007 7.3.1.11.
	 * Newer versions of hostapd shall also use the management frame
	 * registration mechanisms, but older ones still use cooked
	 * monitor interfaces so push all frames there.
	 */
	if (!(status->rx_flags & IEEE80211_RX_MALFORMED_ACTION_FRM) &&
	    (sdata->vif.type == NL80211_IFTYPE_AP ||
	     sdata->vif.type == NL80211_IFTYPE_AP_VLAN))
		return RX_DROP_MONITOR;
	
	if (is_multicast_ether_addr(mgmt->da)){
		atbm_printk_debug("[%s]: drop multicast action\n",sdata->name);
		return RX_DROP_UNUSABLE;
	}
	/* do not return rejected action frames */
	if (mgmt->u.action.category & 0x80)
		return RX_DROP_UNUSABLE;

	nskb = atbm_skb_copy_expand(rx->skb, local->hw.extra_tx_headroom, 0,
			       GFP_ATOMIC);
	if (nskb) {
		struct atbm_ieee80211_mgmt *nmgmt = (void *)nskb->data;

		nmgmt->u.action.category |= 0x80;
		memcpy(nmgmt->da, nmgmt->sa, ETH_ALEN);
		memcpy(nmgmt->sa, rx->sdata->vif.addr, ETH_ALEN);

		memset(nskb->cb, 0, sizeof(nskb->cb));

		ieee80211_tx_skb(rx->sdata, nskb);
	}
	atbm_dev_kfree_skb(rx->skb);
	return RX_QUEUED;
}

static ieee80211_rx_result debug_noinline
ieee80211_rx_h_mgmt(struct ieee80211_rx_data *rx)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct atbm_ieee80211_mgmt *mgmt = (void *)rx->skb->data;
	__le16 stype;
	
	stype = mgmt->frame_control & cpu_to_le16(IEEE80211_FCTL_STYPE);

#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
	if (ieee80211_is_mgmt(stype)) {
		u16 status_code = 0;
		u16 reason_code = 0;
		if (ieee80211_is_auth(stype)) {
			status_code = mgmt->u.auth.status_code;
		} else if (ieee80211_is_deauth(stype) ||
					ieee80211_is_disassoc(stype)) {
			reason_code = mgmt->u.deauth.reason_code;
		} else if (ieee80211_is_assoc_resp(stype) ||
					ieee80211_is_reassoc_resp(stype)) {
			status_code = mgmt->u.assoc_resp.status_code;
		}

		atbm_wifi_log_mgmt_record(sdata->vif.type, ieee80211_get_DA(mgmt), stype, FRAME_ACTION_RECV, status_code, reason_code);
	}
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */

#ifdef ATBM_AP_SME
	if((sdata->vif.type == NL80211_IFTYPE_AP) || (sdata->vif.type == NL80211_IFTYPE_P2P_GO))
	{
		atbm_printk_ap("%s:sdata(%x),type(%d)\n",__func__,(int)sdata,sdata->vif.type);
		if (ieee80211_ap_sme_rx_mgmt(sdata,rx->skb))
			return RX_DROP_MONITOR;

		return RX_QUEUED;
	}
#endif
	if (!ieee80211_vif_is_mesh(&sdata->vif) 
	    && sdata->vif.type != NL80211_IFTYPE_ADHOC
	    && sdata->vif.type != NL80211_IFTYPE_STATION)
		return RX_DROP_MONITOR;

	switch (stype) {
	case cpu_to_le16(IEEE80211_STYPE_AUTH):
	case cpu_to_le16(IEEE80211_STYPE_BEACON):
	case cpu_to_le16(IEEE80211_STYPE_PROBE_RESP):
		/* process for all: mesh, mlme, ibss */
		break;
	case cpu_to_le16(IEEE80211_STYPE_DEAUTH):
		if (is_multicast_ether_addr(mgmt->da) &&
		    !is_broadcast_ether_addr(mgmt->da))
			return RX_DROP_MONITOR;

		/* process only for station */
		if (sdata->vif.type != NL80211_IFTYPE_STATION &&
            sdata->vif.type != NL80211_IFTYPE_ADHOC)
			return RX_DROP_MONITOR;
		break;
    case cpu_to_le16(IEEE80211_STYPE_ASSOC_RESP):
    case cpu_to_le16(IEEE80211_STYPE_REASSOC_RESP):
    case cpu_to_le16(IEEE80211_STYPE_DISASSOC):

        if (is_multicast_ether_addr(mgmt->da) &&
		    !is_broadcast_ether_addr(mgmt->da))
			return RX_DROP_MONITOR;

        if(sdata->vif.type != NL80211_IFTYPE_STATION)
            return RX_DROP_MONITOR;

        break;
	case cpu_to_le16(IEEE80211_STYPE_PROBE_REQ):
		/* process only for ibss */
		if (sdata->vif.type != NL80211_IFTYPE_ADHOC)
			return RX_DROP_MONITOR;
		break;
	default:
		return RX_DROP_MONITOR;
	}
	/* queue up frame and kick off work to process it */
	rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;
	atbm_skb_queue_tail(&sdata->skb_queue, rx->skb);
	ieee80211_queue_work(&rx->local->hw, &sdata->work);
	if (rx->sta)
		rx->sta->rx_packets++;

	return RX_QUEUED;
}

/* TODO: use IEEE80211_RX_FRAGMENTED */
static bool ieee8211_cook_rtap_hdr(struct ieee80211_rx_data *rx,struct ieee80211_rate *rate)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rtap_hdr {
		struct ieee80211_radiotap_header hdr;
		u8 flags;
		u8 rate_or_pad;
		__le16 chan_freq;
		__le16 chan_flags;
	} __packed *rthdr;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	
	if (atbm_skb_headroom(skb) < sizeof(*rthdr) &&
	    atbm_pskb_expand_head(skb, sizeof(*rthdr), 0, GFP_ATOMIC))
		goto fail;

	rthdr = (void *)atbm_skb_push(skb, sizeof(*rthdr));
	memset(rthdr, 0, sizeof(*rthdr));
	rthdr->hdr.it_len = cpu_to_le16(sizeof(*rthdr));
	rthdr->hdr.it_present =
		cpu_to_le32((1 << IEEE80211_RADIOTAP_FLAGS) |
				(1 << IEEE80211_RADIOTAP_CHANNEL));

	if (rate) {
		rthdr->rate_or_pad = rate->bitrate / 5;
		rthdr->hdr.it_present |=
			cpu_to_le32(1 << IEEE80211_RADIOTAP_RATE);
	}
	rthdr->chan_freq = cpu_to_le16(status->freq);

	if (status->band == IEEE80211_BAND_5GHZ)
		rthdr->chan_flags = cpu_to_le16(IEEE80211_CHAN_OFDM |
						IEEE80211_CHAN_5GHZ);
	else
		rthdr->chan_flags = cpu_to_le16(IEEE80211_CHAN_DYN |
						IEEE80211_CHAN_2GHZ);
		
	return true;
fail:
	return false;
}
#ifdef CONFIG_ATBM_MONITOR_HDR_PRISM
static bool ieee8211_cook_prism_hdr(struct ieee80211_rx_data *rx,struct ieee80211_rate *rate)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
	struct ieee80211_prism_header *prism_header;
	size_t hdr_len = ieee80211_hdrlen(hdr->frame_control);
	size_t data_size = skb->len - hdr_len;
	
	if (atbm_skb_headroom(skb) < sizeof(*prism_header) &&
	    atbm_pskb_expand_head(skb, sizeof(*prism_header), 0, GFP_ATOMIC))
		goto fail;
	prism_header = (void *)atbm_skb_push(skb, sizeof(*prism_header));
	memset(prism_header, 0, sizeof(*prism_header));	

	prism_header->msg_code = ieee80211_prism_sniffrm;
	prism_header->msg_len = sizeof(struct ieee80211_prism_header);
	memcpy(prism_header->dev_name,rx->sdata->name,IFNAMSIZ);

	
	prism_header->hosttime.did = ieee80211_prism_sniffrm_hosttime;
	prism_header->hosttime.status = 0;
	prism_header->hosttime.len = 4;
	prism_header->hosttime.data = jiffies;

	
	prism_header->mactime.did = ieee80211_prism_sniffrm_mactime;
	prism_header->mactime.status = 0;
	prism_header->mactime.len = 0;
	prism_header->mactime.data = 0;

	
	prism_header->istx.did = ieee80211_prism_sniffrm_istx;
	prism_header->istx.status = 0;
	prism_header->istx.len = 0;
	prism_header->istx.data = 0;

	prism_header->channel.did = ieee80211_prism_sniffrm_channel;
	prism_header->channel.status = 0;
	prism_header->channel.len = 4;
	prism_header->channel.data = status->freq;

	
	prism_header->rssi.did = ieee80211_prism_sniffrm_rssi;
	prism_header->rssi.status = 0;
	prism_header->rssi.len = 4;
	prism_header->rssi.data = status->signal;

	prism_header->signal.did = ieee80211_prism_sniffrm_signal;
	prism_header->signal.status = 0;
	prism_header->signal.len = 4;
	prism_header->signal.data = 0;

	prism_header->noise.did = ieee80211_prism_sniffrm_noise;
	prism_header->noise.status = 0;
	prism_header->noise.len = 4;
	prism_header->noise.data = 0;

	prism_header->rate.did = ieee80211_prism_sniffrm_rate;
	prism_header->rate.status = 0;
	prism_header->rate.len = 4;
	prism_header->rate.data = 0;

	prism_header->frmlen.did = ieee80211_prism_sniffrm_frmlen;
	prism_header->frmlen.status = 0;
	prism_header->frmlen.len = 4;
	prism_header->frmlen.data = data_size;

	return true;
fail:
	return false;
}
#endif
static void ieee80211_rx_cooked_monitor(struct ieee80211_rx_data *rx,
					struct ieee80211_rate *rate)
{
	struct ieee80211_sub_if_data *sdata;
	struct ieee80211_local *local = rx->local;
	struct sk_buff *skb = rx->skb;
	struct net_device *prev_dev = NULL;
	bool ret = true;
	/*
	 * If cooked monitor has been processed already, then
	 * don't do it again. If not, set the flag.
	 */
	if (rx->flags & IEEE80211_RX_CMNTR)
		goto out_free_skb;
	rx->flags |= IEEE80211_RX_CMNTR;
	
	list_for_each_entry_rcu(sdata, &local->interfaces, list) {
		if (!ieee80211_sdata_running(sdata))
			continue;

		if (sdata->vif.type != NL80211_IFTYPE_MONITOR ||
		    !(sdata->u.mntr_flags & MONITOR_FLAG_COOK_FRAMES))
			continue;
		
#ifdef CONFIG_ATBM_SUPPORT_MULTIAP			
		if(strstr(sdata->name,rx->sdata->name) == NULL)
			continue;
#endif
		prev_dev = sdata->dev;
		sdata->dev->stats.rx_packets++;
		sdata->dev->stats.rx_bytes += skb->len;
		break;
	}

	if (prev_dev) {
#ifdef CONFIG_ATBM_MONITOR_HDR_PRISM
		if(prev_dev->type == ARPHRD_IEEE80211_PRISM){
			ret = ieee8211_cook_prism_hdr(rx,rate);
		}else 
#endif
		{
			WARN_ON(prev_dev->type != ARPHRD_IEEE80211_RADIOTAP);
			ret = ieee8211_cook_rtap_hdr(rx,rate);
		}
		if(ret == false){
			goto out_free_skb;
		}
		
		atbm_skb_set_mac_header(skb, 0);
		skb->ip_summed = CHECKSUM_UNNECESSARY;
		skb->pkt_type = PACKET_OTHERHOST;
		skb->protocol = htons(ETH_P_802_2);
		skb->dev = prev_dev;
//		atbm_netif_receive_skb(skb);
		atbm_netif_rx(skb);
		return;
	}
 out_free_skb:
	atbm_dev_kfree_skb(skb);
}
bool ieee80211_rx_sta_cook_deauthen(struct sta_info *sta)
{
	struct ieee80211_sub_if_data *sdata = sta->sdata;
	struct ieee80211_local *local = sta->local;
	struct ieee80211_rx_data rx;
	struct atbm_ieee80211_mgmt *deauth;
	struct ieee80211_rx_status *status;
	
	if(sdata->local != local){
		return false;
	}
	memset(&rx,0,sizeof(rx));

	rx.sdata = sdata;
	rx.local = local;
	rx.flags = 0;
	rx.skb = atbm_alloc_skb(local->hw.extra_tx_headroom+
							sizeof(struct atbm_ieee80211_mgmt) + 64, GFP_ATOMIC);
	if(rx.skb == NULL){
		return false;
	}
	atbm_skb_reserve(rx.skb,local->hw.extra_tx_headroom);
	atbm_printk_mgmt( "%s:[%pM]\n",__func__,sta->sta.addr);
	deauth = (struct atbm_ieee80211_mgmt *)atbm_skb_put(rx.skb, sizeof(struct atbm_ieee80211_mgmt));
    deauth->duration = 0;
    memcpy(deauth->da, sdata->vif.addr, ETH_ALEN);
    memcpy(deauth->sa, sta->sta.addr,ETH_ALEN);
    memcpy(deauth->bssid,  sdata->vif.addr, ETH_ALEN);
	deauth->frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT |
                                        IEEE80211_STYPE_DEAUTH |
                                        IEEE80211_FCTL_TODS);
    deauth->u.deauth.reason_code = WLAN_REASON_DEAUTH_LEAVING;
    deauth->seq_ctrl = 0;

	status = IEEE80211_SKB_RXCB(rx.skb);
	status->band = IEEE80211_BAND_2GHZ;

	ieee80211_rx_cooked_monitor(&rx,NULL);

	return true;
}
void ieee80211_rx_sendto_monitor(struct ieee80211_sub_if_data *sdata,struct sk_buff *skb)
{
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_rx_data rx;
	struct ieee80211_rate *rate = NULL;
	struct ieee80211_supported_band *sband;
	struct ieee80211_rx_status *status;
	
	rx.sdata = sdata;
	rx.local = local;
	rx.flags = 0;
	rx.skb   = skb;
	status = IEEE80211_SKB_RXCB(skb);

	sband = local->hw.wiphy->bands[status->band];
	if (!(status->flag & RX_FLAG_HT))
		rate = &sband->bitrates[status->rate_idx];

	ieee80211_rx_cooked_monitor(&rx, rate);
}
static void ieee80211_rx_handlers_result(struct ieee80211_rx_data *rx,
					 ieee80211_rx_result res)
{
	switch (res) {
	case RX_DROP_MONITOR:
		I802_DEBUG_INC(rx->sdata->local->rx_handlers_drop);
		if (rx->sta)
			rx->sta->rx_dropped++;
		/* fall through */
	case RX_CONTINUE: {
		struct ieee80211_rate *rate = NULL;
		struct ieee80211_supported_band *sband;
		struct ieee80211_rx_status *status;

#ifdef CONFIG_ATBM_HE_AP
		if((rx->sdata->vif.type != NL80211_IFTYPE_AP) && 
		   (rx->sdata->vif.type != NL80211_IFTYPE_P2P_GO)){
		    atbm_dev_kfree_skb(rx->skb);
			break;
		}
		if(ieee80211_he_ap_rx_mgmt(rx) == RX_QUEUED){
			break;
		}
#endif
		status = IEEE80211_SKB_RXCB((rx->skb));

		sband = rx->local->hw.wiphy->bands[status->band];
		if (!(status->flag & RX_FLAG_HT))
			rate = &sband->bitrates[status->rate_idx];
		ieee80211_rx_cooked_monitor(rx, rate);
		break;
		}
	case RX_DROP_UNUSABLE:
		I802_DEBUG_INC(rx->sdata->local->rx_handlers_drop);
		if (rx->sta)
			rx->sta->rx_dropped++;
		atbm_dev_kfree_skb(rx->skb);
		break;
	case RX_QUEUED:
		I802_DEBUG_INC(rx->sdata->local->rx_handlers_queued);
		break;
	}
}
static void ieee80211_rx_h_8023_sta_process(struct ieee80211_rx_data *rx)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct sta_info *sta = rx->sta;
	int tid, ac;
	int cur_signal = 0;

	//atbm_printk_always("ieee80211_rx_h_8023_sta_process-%d\n",  status->signal);
	sta->rx_fragments++;
	sta->rx_bytes += rx->skb->len;
	sta->last_signal = status->signal;
	atbm_ewma_add(&sta->avg_signal, -status->signal);

	cur_signal = status->signal;
	if(cur_signal >= 2)
		cur_signal = 2;	
	sta->last_signal2 = cur_signal;
	atbm_ewma_add(&sta->avg_signal2, -sta->last_signal2);
	sta->last_rx = jiffies;
	rate_control_rx_status(rx->local,rx->local->hw.wiphy->bands[status->band],sta,skb);
	
	if (sdata->vif.type != NL80211_IFTYPE_AP &&
	    sdata->vif.type != NL80211_IFTYPE_AP_VLAN)
		return;
	/*
	 * Change STA power saving mode only at the end of a frame
	 * exchange sequence.
	 */
	if (test_sta_flag(sta, WLAN_STA_PS_STA)) {
		/*
		 * Ignore doze->wake transitions that are
		 * indicated by non-data frames, the standard
		 * is unclear here, but for example going to
		 * PS mode and then scanning would cause a
		 * doze->wake transition for the probe request,
		 * and that is clearly undesirable.
		 */
		if (ieee80211_is_data(status->frame_ctrl) &&
		    !ieee80211_has_pm(status->frame_ctrl))
			ap_sta_ps_end(sta);
	} else {
		if (ieee80211_has_pm(status->frame_ctrl))
			ap_sta_ps_start(sta);
	}
	
	/*
	 * Don't do anything if the station isn't already asleep. In
	 * the uAPSD case, the station will probably be marked asleep,
	 * in the PS-Poll case the station must be confused ...
	 */
	if (!test_sta_flag(rx->sta, WLAN_STA_PS_STA))
		return;
	
	if (ieee80211_has_pm(status->frame_ctrl)) {
		tid = status->qos_ctrl & IEEE80211_QOS_CTL_TID_MASK;
		ac = ieee802_1d_to_ac[tid & 7];

		/*
		 * If this AC is not trigger-enabled do nothing.
		 *
		 * NB: This could/should check a separate bitmap of trigger-
		 * enabled queues, but for now we only implement uAPSD w/o
		 * TSPEC changes to the ACs, so they're always the same.
		 */
		if (!(rx->sta->sta.uapsd_queues & BIT(ac)))
			return ;

		/* if we are in a service period, do nothing */
		if (test_sta_flag(rx->sta, WLAN_STA_SP))
			return ;

		if (!test_sta_flag(rx->sta, WLAN_STA_PS_DRIVER))
			ieee80211_sta_ps_deliver_uapsd(rx->sta);
		else
			set_sta_flag(rx->sta, WLAN_STA_UAPSD);
	}

	return;
}
static ieee80211_rx_result debug_noinline ieee80211_rx_h_8023_key(struct ieee80211_rx_data *rx)
{
	struct ieee80211_key* key;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);
	
	key = rcu_dereference(rx->sta->ptk);

	if(key == NULL){
		key = rcu_dereference(rx->sdata->default_unicast_key);
	}

	rx->key = key;

	if(ieee80211_frame_allowed(rx,cpu_to_le16(status->frame_ctrl)) == false){
		atbm_printk_err("[%pM] ecn err\n",rx->sta->sta.addr);
#ifdef CONFIG_ATBM_FUNC_RESTORE_KEY_LOG
		atbm_wifi_log_event_record(ATBM_LOG_EVENT_RX_H_8023, ATBM_MACSTR" ecn err\n", ATBM_MAC2STR(rx->sta->sta.addr));
#endif /* CONFIG_ATBM_FUNC_RESTORE_KEY_LOG */
		return RX_DROP_MONITOR;
	}

	return RX_CONTINUE;
}
static ieee80211_rx_result debug_noinline ieee80211_rx_h_8023(struct ieee80211_rx_data *rx)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);

	if(status->flag & RX_FLAG_8023){
		struct net_device *dev = rx->sdata->dev;
		BUG_ON(rx->sta == NULL);
		ieee80211_rx_h_8023_sta_process(rx);
		
		if(ieee80211_rx_h_8023_key(rx) != RX_CONTINUE){
			return RX_DROP_MONITOR;
		}
		
		dev->stats.rx_packets++;
		dev->stats.rx_bytes += skb->len;
		skb->dev = dev;
		ieee80211_deliver_skb(rx);
		return RX_QUEUED;
	}

	return RX_CONTINUE;	
}
static void ieee80211_rx_handlers(struct ieee80211_rx_data *rx,struct sk_buff_head *frames)
{
	ieee80211_rx_result res = RX_DROP_MONITOR;
	struct sk_buff *skb;
	
#define CALL_RXH(rxh)			\
	do {				\
		res = rxh(rx);		\
		if (res != RX_CONTINUE)	\
			goto rxh_next;  \
	} while (0);
		
	while ((skb = __atbm_skb_dequeue(frames))) {
		/*
		 * all the other fields are valid across frames
		 * that belong to an aMPDU since they are on the
		 * same TID from the same station
		 */
		rx->skb = skb;
		CALL_RXH(ieee80211_rx_h_8023);
		CALL_RXH(ieee80211_rx_h_decrypt)
		CALL_RXH(ieee80211_rx_h_uapsd_and_pspoll)
		CALL_RXH(ieee80211_rx_h_sta_process)
		CALL_RXH(ieee80211_rx_h_defragment)
		CALL_RXH(ieee80211_rx_h_michael_mic_verify)
		/* must be after MMIC verify so header is counted in MPDU mic */
#ifdef CONFIG_MAC80211_ATBM_MESH
		if (ieee80211_vif_is_mesh(&rx->sdata->vif))
			CALL_RXH(ieee80211_rx_h_mesh_fwding);
#endif
		CALL_RXH(ieee80211_rx_h_amsdu)
		CALL_RXH(ieee80211_rx_h_data)
#ifdef CONFIG_ATBM_PROCESS_CTRL
		CALL_RXH(ieee80211_rx_h_ctrl)
#endif
		CALL_RXH(ieee80211_rx_h_mgmt_check)
		CALL_RXH(ieee80211_rx_h_action)
		CALL_RXH(ieee80211_rx_h_userspace_mgmt)
		CALL_RXH(ieee80211_rx_h_action_return)
		CALL_RXH(ieee80211_rx_h_mgmt)
rxh_next:
		ieee80211_rx_handlers_result(rx, res);
#undef CALL_RXH
	}	
}
/* rx handlers */
#ifdef CONFIG_ATBM_STA_LISTEN
static ieee80211_rx_result debug_noinline
ieee80211_rx_h_listen(struct ieee80211_rx_data *rx)
{
	struct ieee80211_local *local = rx->local;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(rx->skb);

	if(local->listen_started && (rx->sdata == local->listen_sdata) && (status->flag & RX_FLAG_STA_LISTEN)){
		/* queue up frame and kick off work to process it */
		rx->skb->pkt_type = IEEE80211_SDATA_QUEUE_TYPE_FRAME;
		atbm_skb_queue_tail(&rx->sdata->skb_queue, rx->skb);
		ieee80211_queue_work(&rx->local->hw, &rx->sdata->work);
		return RX_QUEUED;
	}
	return RX_CONTINUE;
}
#endif
static void ieee80211_invoke_rx_handlers(struct ieee80211_rx_data *rx)
{
	ieee80211_rx_result res = RX_DROP_MONITOR;
	struct sk_buff_head reorder_release;
	
	__atbm_skb_queue_head_init(&reorder_release);
#define CALL_RXH(rxh)			\
	do {				\
		res = rxh(rx);		\
		if (res != RX_CONTINUE)	\
			goto rxh_next;  \
	} while (0)
#ifdef CONFIG_ATBM_STA_LISTEN
	CALL_RXH(ieee80211_rx_h_listen);
#endif
	CALL_RXH(ieee80211_rx_h_passive_scan);
	CALL_RXH(ieee80211_rx_h_check);
	
	spin_lock_bh(&rx->local->rx_path_lock);
	ieee80211_rx_reorder_ampdu(rx,&reorder_release);
	ieee80211_rx_handlers(rx,&reorder_release);
	spin_unlock_bh(&rx->local->rx_path_lock);
	return;

 rxh_next:
	ieee80211_rx_handlers_result(rx, res);

#undef CALL_RXH
}

/*
 * This function makes calls into the RX path, therefore
 * it has to be invoked under RCU read lock.
 */
void ieee80211_release_reorder_timeout(struct sta_info *sta, int tid)
{
	struct ieee80211_rx_data rx = {
		.sta = sta,
		.sdata = sta->sdata,
		.local = sta->local,
		/* This is OK -- must be QoS data frame */
		.security_idx = tid,
		.seqno_idx = tid,
		.flags = 0,
	};
	struct tid_ampdu_rx *tid_agg_rx;
	struct sk_buff_head frames;
	
	tid_agg_rx = rcu_dereference(sta->ampdu_mlme.tid_rx[tid]);
	if (!tid_agg_rx)
		return;
	spin_lock_bh(&rx.local->rx_path_lock);
	__atbm_skb_queue_head_init(&frames);
	spin_lock(&tid_agg_rx->reorder_lock);
	ieee80211_sta_reorder_release(&sta->local->hw, tid_agg_rx,&frames);
	spin_unlock(&tid_agg_rx->reorder_lock);

	ieee80211_rx_handlers(&rx,&frames);
	spin_unlock_bh(&rx.local->rx_path_lock);
}

/* main receive path */

static int prepare_for_handlers(struct ieee80211_rx_data *rx,
				struct ieee80211_hdr *hdr)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct sk_buff *skb = rx->skb;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	u8 *bssid = ieee80211_get_bssid(hdr, skb->len, sdata->vif.type);
	int multicast = is_multicast_ether_addr(hdr->addr1);
	switch (sdata->vif.type) {
	case NL80211_IFTYPE_STATION:
		if (!bssid && !sdata->u.mgd.use_4addr)
			return 0;
		if (!multicast &&
		    atbm_compare_ether_addr(sdata->vif.addr, hdr->addr1) != 0) {
			if (!(sdata->dev->flags & IFF_PROMISC) ||
			    sdata->u.mgd.use_4addr)
				return 0;
			status->rx_flags &= ~IEEE80211_RX_RA_MATCH;
		}
		break;
#ifdef CONFIG_ATBM_SUPPORT_IBSS
	case NL80211_IFTYPE_ADHOC:
		if (!bssid)
			return 0;
		if (ieee80211_is_beacon(hdr->frame_control)) {
			return 1;
		}
		else if (!ieee80211_bssid_match(bssid, sdata->u.ibss.bssid)) {
			if (!(status->rx_flags & IEEE80211_RX_IN_SCAN))
				return 0;
			status->rx_flags &= ~IEEE80211_RX_RA_MATCH;
		} else if (!multicast &&
			   atbm_compare_ether_addr(sdata->vif.addr,
					      hdr->addr1) != 0) {
			if (!(sdata->dev->flags & IFF_PROMISC))
				return 0;
			status->rx_flags &= ~IEEE80211_RX_RA_MATCH;
		} else if (!rx->sta) {
			int rate_idx;
			if (status->flag & RX_FLAG_HT)
				rate_idx = 0; /* TODO: HT rates */
			else
				rate_idx = status->rate_idx;
			rx->sta = ieee80211_ibss_add_sta(sdata, bssid,
					hdr->addr2, BIT(rate_idx), GFP_ATOMIC);
		}
		break;
#endif
#ifdef CONFIG_MAC80211_ATBM_MESH
	case NL80211_IFTYPE_MESH_POINT:
		if (!multicast &&
		    atbm_compare_ether_addr(sdata->vif.addr,
				       hdr->addr1) != 0) {
			if (!(sdata->dev->flags & IFF_PROMISC))
				return 0;

			status->rx_flags &= ~IEEE80211_RX_RA_MATCH;
		}
		break;
#endif
	case NL80211_IFTYPE_AP_VLAN:
	case NL80211_IFTYPE_AP:
		if (!bssid) {
			if (atbm_compare_ether_addr(sdata->vif.addr,
					       hdr->addr1))
				return 0;
		} else if (!ieee80211_bssid_match(bssid,
					sdata->vif.addr)) {
			if (ieee80211_is_beacon(hdr->frame_control))
				status->rx_flags |= IEEE80211_RX_ERP_BEACON;
			else if (!(status->rx_flags & IEEE80211_RX_IN_SCAN) &&
					ieee80211_is_public_action(hdr, skb->len))
				return 1;
			else if (ieee80211_is_probe_req(hdr->frame_control)){
				struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *)hdr;
				if(atbm_ieee80211_find_ie(ATBM_WLAN_EID_PRIVATE,mgmt->u.probe_req.variable,
					                   skb->len-offsetof(struct atbm_ieee80211_mgmt, u.probe_req.variable))){
					status->rx_flags |= IEEE80211_RX_SPECIAL_PROBE_REQ;
					return 1;
				}
			}
			if (!(status->rx_flags & IEEE80211_RX_IN_SCAN) &&
					!ieee80211_is_beacon(hdr->frame_control))
				return 0;
			status->rx_flags &= ~IEEE80211_RX_RA_MATCH;
		}else if(ieee80211_is_probe_req(hdr->frame_control)){
			struct atbm_ieee80211_mgmt *mgmt = (struct atbm_ieee80211_mgmt *)hdr;
			if(atbm_ieee80211_find_ie(ATBM_WLAN_EID_PRIVATE,mgmt->u.probe_req.variable,
				                   skb->len-offsetof(struct atbm_ieee80211_mgmt, u.probe_req.variable))){
				status->rx_flags |= IEEE80211_RX_SPECIAL_PROBE_REQ;
				return 1;
			}
		}
		break;
#ifdef CONFIG_ATBM_SUPPORT_WDS
	case NL80211_IFTYPE_WDS:
		if (bssid || !ieee80211_is_data(hdr->frame_control))
			return 0;
		if (atbm_compare_ether_addr(sdata->u.wds.remote_addr, hdr->addr2))
			return 0;
		break;
#endif
	default:
		/* should never get here */
		WARN_ON(1);
		break;
	}

	return 1;
}

/*
 * This function returns whether or not the SKB
 * was destined for RX processing or not, which,
 * if consume is true, is equivalent to whether
 * or not the skb was consumed.
 */
static bool ieee80211_prepare_and_rx_handle(struct ieee80211_rx_data *rx,
					    struct sk_buff *skb, bool consume)
{
	struct ieee80211_sub_if_data *sdata = rx->sdata;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_hdr *hdr = (void *)skb->data;
	int prepares;

	rx->skb = skb;
	status->rx_flags |= IEEE80211_RX_RA_MATCH;
	prepares = prepare_for_handlers(rx, hdr);

	if (!prepares)
	{
		return false;
	}

	if (!consume) {
		skb = atbm_skb_copy(skb, GFP_ATOMIC);
		if (!skb) {
			if (net_ratelimit())
				atbm_printk_debug("failed to copy skb for %s\n",
					sdata->name);
			return true;
		}

		rx->skb = skb;
	}

	ieee80211_invoke_rx_handlers(rx);
	return true;
}

/*
 * This is the actual Rx frames handler. as it blongs to Rx path it must
 * be called with rcu_read_lock protection.
 */
static void __ieee80211_rx_handle_packet(struct ieee80211_hw *hw,
					 struct sk_buff *skb)
{
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_sub_if_data *sdata;
	struct ieee80211_hdr *hdr;
	__le16 fc;
	struct ieee80211_rx_data rx;
	struct ieee80211_sub_if_data *prev;
	struct sta_info *sta, *tmp, *prev_sta;
	

	fc = ((struct ieee80211_hdr *)skb->data)->frame_control;
	memset(&rx, 0, sizeof(rx));
	rx.skb = skb;
	rx.local = local;

	if (ieee80211_is_data(fc) || ieee80211_is_mgmt(fc))
		local->dot11ReceivedFragmentCount++;

	if (unlikely(test_bit(SCAN_HW_SCANNING, &local->scanning) ||
		     test_bit(SCAN_OFF_CHANNEL, &local->scanning)))
		status->rx_flags |= IEEE80211_RX_IN_SCAN;

			 
	hdr = (struct ieee80211_hdr *)skb->data;
	ieee80211_parse_qos(&rx);
	ieee80211_verify_alignment(&rx);

	if (ieee80211_is_data(fc)) {
		prev_sta = NULL;

		for_each_sta_info_rx(local, hdr->addr2, sta, tmp) {
			if (!prev_sta) {
				prev_sta = sta;
				continue;
			}

			rx.sta = prev_sta;
			rx.sdata = prev_sta->sdata;
			ieee80211_prepare_and_rx_handle(&rx, skb, false);

			prev_sta = sta;
		}

		if (prev_sta) {
			rx.sta = prev_sta;
			rx.sdata = prev_sta->sdata;

			if (ieee80211_prepare_and_rx_handle(&rx, skb, true))
				return;
			goto out;
		}
	}

	prev = NULL;

	list_for_each_entry_rcu(sdata, &local->interfaces, list) {
		if (!ieee80211_sdata_running(sdata))
			continue;

		if (sdata->vif.type == NL80211_IFTYPE_MONITOR ||
		    sdata->vif.type == NL80211_IFTYPE_AP_VLAN)
			continue;

		/*
		 * frame is destined for this interface, but if it's
		 * not also for the previous one we handle that after
		 * the loop to avoid copying the SKB once too much
		 */

		if (!prev) {
			prev = sdata;
			continue;
		}

		rx.sta = sta_info_get_bss_rx(prev, hdr->addr2);
		rx.sdata = prev;
		ieee80211_prepare_and_rx_handle(&rx, skb, false);

		prev = sdata;
	}

	if (prev) {
		rx.sta = sta_info_get_bss_rx(prev, hdr->addr2);
		rx.sdata = prev;

		if (ieee80211_prepare_and_rx_handle(&rx, skb, true))
			return;
	}

 out:
	atbm_dev_kfree_skb(skb);
}

/*
 * This is the receive path handler. It is called by a low level driver when an
 * 802.11 MPDU is received from the hardware.
 */
void ieee80211_rx(struct ieee80211_hw *hw, struct sk_buff *skb)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_rate *rate = NULL;
	struct ieee80211_supported_band *sband;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);

	WARN_ON_ONCE(softirq_count() == 0);

	if (WARN_ON(status->band < 0 ||
		    status->band >= IEEE80211_NUM_BANDS))
		goto drop;

	sband = local->hw.wiphy->bands[status->band];
	if (WARN_ON(!sband))
		goto drop;

	/*
	 * If we're suspending, it is possible although not too likely
	 * that we'd be receiving frames after having already partially
	 * quiesced the stack. We can't process such frames then since
	 * that might, for example, cause stations to be added or other
	 * driver callbacks be invoked.
	 */
	if (unlikely(local->quiescing || local->suspended))
		goto drop;

	/*
	 * The same happens when we're not even started,
	 * but that's worth a warning.
	 */
	if (WARN_ON(!local->started))
		goto drop;

	if((status->flag & RX_FLAG_MCS_MASK) == 0){
		if (WARN_ON(status->rate_idx < 0 ||
			    status->rate_idx >= sband->n_bitrates))
			goto drop;
		rate = &sband->bitrates[status->rate_idx];
	}

	status->rx_flags = 0;

	/*
	 * key references and virtual interfaces are protected using RCU
	 * and this requires that we are in a read-side RCU section during
	 * receive processing
	 */
	rcu_read_lock();

	/*
	 * Frames with failed FCS/PLCP checksum are not returned,
	 * all other frames are returned without radiotap header
	 * if it was previously present.
	 * Also, frames with less than 16 bytes are dropped.
	 */
	skb = ieee80211_rx_monitor(local, skb, rate);
	if (!skb) {
		rcu_read_unlock();
		return;
	}
	__ieee80211_rx_handle_packet(hw, skb);

	rcu_read_unlock();

	return;
 drop:
	atbm_kfree_skb(skb);
}
static void ieee80211_rx_8023_reorder_ampdu(struct ieee80211_rx_data *rx,struct sk_buff_head *frames)
{
	struct sk_buff *skb = rx->skb;
	struct ieee80211_local *local = rx->local;
	struct ieee80211_hw *hw = &local->hw;
	struct sta_info *sta = rx->sta;
	struct tid_ampdu_rx *tid_agg_rx;
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);
	int tid;

	tid = status->qos_ctrl & IEEE80211_QOS_CTL_TID_MASK;

	tid_agg_rx = rcu_dereference(sta->ampdu_mlme.tid_rx[tid]);
	if (!tid_agg_rx){
		//printk("seq %d tid %x \n",hdr->seq_ctrl>>4,tid);
		if(status->flag & RX_FLAG_QOS_DUP){
			//atbm_printk_err("8023dup[%x]\n",status->seq_ctrl);
			atbm_dev_kfree_skb(skb);
			return;
		}
		goto dont_reorder;
	}

	/* reset session timer */
	if (tid_agg_rx->timeout)
		atbm_mod_timer(&tid_agg_rx->session_timer,
			  TU_TO_EXP_TIME(tid_agg_rx->timeout));

	if (ieee80211_sta_manage_reorder_buf(hw, tid_agg_rx, skb,frames,status->seq_ctrl))
		return;
	
dont_reorder:
	__atbm_skb_queue_tail(frames, skb);

}
/**
 * @brief 802.3 帧接收入口函数
 * 
 * @details 此函数处理硬件已转换为 802.3 格式的数据帧（如果硬件支持 `CAPABILITIES_80211_TO_8023`）。
 *          802.3 帧是硬件已经完成 802.11 到 802.3 格式转换的帧，不需要软件层再次转换。
 *          此函数是 802.3 帧接收的主要入口点，负责初始化接收上下文、处理 QoS 序列号、
 *          进行 AMPDU 重排序，并调用接收处理链处理帧。
 * 
 * **处理流程**:
 * 1. **初始化接收数据结构**:
 *    - 获取 `ieee80211_local` 结构体
 *    - 初始化 `ieee80211_rx_data` 结构体（清零）
 *    - 初始化重排序释放队列（`reorder_release`）
 *    - 设置 `skb->pkt_type = 0`（清除数据包类型标志）
 * 2. **提取 TID（Traffic Identifier）**:
 *    - 从接收状态的 QoS Control 字段提取 TID（`status->qos_ctrl & IEEE80211_QOS_CTL_TID_MASK`）
 *    - TID 用于标识数据流的优先级和重排序会话
 * 3. **填充接收上下文**:
 *    - 设置 `rx.skb`、`rx.local`、`rx.sta`、`rx.sdata`
 *    - 设置 `rx.security_idx` 和 `rx.seqno_idx` 为 TID（用于密钥查找和序列号管理）
 *    - 设置 `status->rx_flags |= IEEE80211_RX_RA_MATCH`（表示接收地址匹配）
 *    - 设置 `skb->priority`（TID > 7 时设为 0，否则设为 TID）
 * 4. **QoS 序列号处理**:
 *    - 调用 `ieee80211_rx_h_qos_seq()` 处理 QoS 序列号
 *    - 检测重复帧（`RX_FLAG_QOS_DUP`）
 *    - 更新 STA 的序列号缓冲区
 * 5. **AMPDU 重排序**:
 *    - 调用 `ieee80211_rx_8023_reorder_ampdu()` 进行 AMPDU 重排序
 *    - 如果存在 BA（Block Ack）会话，将帧存入重排序缓冲区
 *    - 如果不存在 BA 会话或重排序完成，将帧加入 `reorder_release` 队列
 * 6. **接收处理链**:
 *    - 调用 `ieee80211_rx_handlers()` 处理帧列表
 *    - 执行接收处理链中的各个处理函数（解密、格式转换、交付等）
 * 
 * **802.3 帧特点**:
 * - 硬件已完成 802.11 到 802.3 格式转换
 * - 帧格式为标准的 Ethernet 帧（14 字节头部 + 载荷）
 * - 不需要软件层进行格式转换
 * - 支持 AMPDU 重排序（如果启用 BA 会话）
 * 
 * **AMPDU 重排序说明**:
 * - **重排序目的**: 确保 MPDU 按序列号顺序交付给上层
 * - **重排序缓冲区**: 每个 TID 维护一个重排序缓冲区（`tid_ampdu_rx`）
 * - **超时处理**: 如果帧超时未到达，会释放缓冲区中的帧
 * - **重复检测**: 检测并丢弃重复的帧（`RX_FLAG_QOS_DUP`）
 * - **会话管理**: 如果存在 BA 会话，重置会话定时器
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 接收处理流程（软中断上下文或 tasklet 上下文）
 * - 无线程切换: 在当前上下文完成所有处理
 * 
 * @param hw 指向 ieee80211_hw 结构体的指针，表示硬件设备
 * 
 * @param pubsta 指向 ieee80211_sta 结构体的指针，表示发送此帧的 STA
 *              - 如果为 NULL，表示无法确定发送 STA（通常不会发生）
 *              - 通过 `container_of()` 转换为 `struct sta_info`
 * 
 * @param skb 指向接收到的网络数据包的指针（802.3 格式）
 *           - 输入: 包含 802.3 格式的数据帧
 *           - 接收状态信息存储在 `IEEE80211_SKB_RXCB(skb)` 中
 *           - 如果处理失败，skb 会被释放
 * 
 * @return void
 *         - 无返回值
 *         - 如果处理成功，帧会通过 `ieee80211_rx_handlers()` 交付给上层
 *         - 如果处理失败，帧会被丢弃
 * 
 * @note 此函数由 `wsm_receive_indication_8023_frame()` 调用，处理硬件已转换的 802.3 帧
 * @note 802.3 帧的接收状态信息（包括 TID、序列号、信号强度等）已由硬件填充在 `ieee80211_rx_status` 中
 * @note 如果硬件不支持 `CAPABILITIES_80211_TO_8023`，不会调用此函数
 * @note 重排序后的帧通过 `ieee80211_rx_handlers()` 处理，最终交付给上层网络栈
 * 
 * @see wsm_receive_indication_8023_frame() - WSM 802.3 帧接收处理函数
 * @see ieee80211_rx_h_qos_seq() - QoS 序列号处理函数
 * @see ieee80211_rx_8023_reorder_ampdu() - AMPDU 重排序函数
 * @see ieee80211_rx_handlers() - 接收处理链函数
 * @see doc/RX流程说明.md - RX 接收流程详细说明文档
 */
void ieee80211_rx_8023(struct ieee80211_hw *hw,struct ieee80211_sta *pubsta,struct sk_buff *skb)
{
	struct ieee80211_local *local = hw_to_local(hw);  /* 获取 mac80211 本地结构体 */
	struct ieee80211_rx_data rx;  /* 接收数据结构体 */
	struct sk_buff_head reorder_release;  /* 重排序释放队列（存储重排序后可以释放的帧） */
	struct ieee80211_rx_status *status = IEEE80211_SKB_RXCB(skb);  /* 接收状态信息 */
	u8 tid;  /* Traffic Identifier（流量标识符，0-15） */
	
	/* 步骤 1: 初始化接收数据结构 */
	skb->pkt_type = 0;  /* 清除数据包类型标志 */
	memset(&rx,0,sizeof(struct ieee80211_rx_data));  /* 清零接收数据结构体 */

	/* 步骤 2: 提取 TID（从 QoS Control 字段） */
	tid = status->qos_ctrl & IEEE80211_QOS_CTL_TID_MASK;
	
	/* 步骤 3: 填充接收上下文 */
	rx.skb = skb;  /* 设置接收数据包指针 */
	rx.local = local;  /* 设置本地结构体指针 */
	rx.sta = container_of(pubsta,struct sta_info,sta);  /* 将 ieee80211_sta 转换为 sta_info */
	rx.sdata = rx.sta->sdata;  /* 设置接口数据指针 */
	rx.security_idx = rx.seqno_idx = tid;  /* 设置安全索引和序列号索引为 TID */
	status->rx_flags |= IEEE80211_RX_RA_MATCH;  /* 设置接收地址匹配标志 */
	skb->priority = tid > 7 ? 0:tid;  /* 设置数据包优先级（TID > 7 时设为 0，否则设为 TID） */
	
	/* 初始化重排序释放队列 */
	__atbm_skb_queue_head_init(&reorder_release);
	
	/* 步骤 4: QoS 序列号处理（检测重复帧、更新序列号缓冲区） */
	ieee80211_rx_h_qos_seq(&rx,status->seq_ctrl);
	
	/* 步骤 5: AMPDU 重排序（如果存在 BA 会话，将帧存入重排序缓冲区） */
	ieee80211_rx_8023_reorder_ampdu(&rx,&reorder_release);
	
	/* 步骤 6: 接收处理链（处理重排序后的帧列表） */
	ieee80211_rx_handlers(&rx,&reorder_release);
}
/* This is a version of the rx handler that can be called from hard irq
 * context. Post the skb on the queue and schedule the tasklet */
void ieee80211_rx_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb)
{
	struct ieee80211_local *local = hw_to_local(hw);
	unsigned long flags; 
	bool tasklet_running;
	
	BUILD_BUG_ON(sizeof(struct ieee80211_rx_status) > sizeof(skb->cb));
	
	skb->pkt_type = IEEE80211_RX_MSG;
	spin_lock_irqsave(&local->skb_queue.lock,flags);
	__atbm_skb_queue_tail(&local->skb_queue, skb);
	tasklet_running = local->tasklet_running;
	spin_unlock_irqrestore(&local->skb_queue.lock,flags);

	if(tasklet_running == false)
		tasklet_schedule(&local->tasklet);
}
#ifdef CONFIG_ATBM_SUPPORT_GRO
int ieee80211_rx_napi_poll(struct napi_struct *napi,int budget)
{
	
	struct ieee80211_sub_if_data *sdata = container_of(napi,struct ieee80211_sub_if_data,napi_rx);
	int quota = budget;
	int done;
	struct sk_buff *skb;
	struct sk_buff_head gro_list;
	unsigned long flags;

	__atbm_skb_queue_head_init(&gro_list);

	spin_lock_irqsave(&sdata->napi_rx_list.lock,flags);
	
restart:	
	atbm_skb_queue_splice_tail_init(&sdata->napi_rx_list, &gro_list);
	
	spin_unlock_irqrestore(&sdata->napi_rx_list.lock,flags);
	
	atbm_printk_once("napi schedule\n");
	
	while(quota && (skb = __atbm_skb_dequeue(&gro_list))){
		quota -- ;
		atbm_napi_gro_receive(napi,skb);
	}
	
	spin_lock_irqsave(&sdata->napi_rx_list.lock,flags);
	
	atbm_skb_queue_splice_init(&gro_list,&sdata->napi_rx_list);
	
	if(quota && (!atbm_skb_queue_empty(&sdata->napi_rx_list))){
		goto restart;
	}
	
	spin_unlock_irqrestore(&sdata->napi_rx_list.lock,flags);

	done = budget - quota;
	
	if(done < budget){
		napi_complete(napi);
	}

	if(done < 65)
		sdata->napi_trace[done] ++;
	
	return done;
}
#endif

//EXPORT_SYMBOL(ieee80211_rx_irqsafe);
