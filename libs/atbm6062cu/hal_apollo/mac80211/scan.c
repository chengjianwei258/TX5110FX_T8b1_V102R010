/*
 * Scanning implementation
 *
 * Copyright 2003, Jouni Malinen <jkmaline@cc.hut.fi>
 * Copyright 2004, Instant802 Networks, Inc.
 * Copyright 2005, Devicescape Software, Inc.
 * Copyright 2006-2007	Jiri Benc <jbenc@suse.cz>
 * Copyright 2007, Michael Wu <flamingice@sourmilk.net>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/if_arp.h>
#include <linux/rtnetlink.h>
#include <net/sch_generic.h>
#include <linux/slab.h>
#include <linux/export.h>
#include <net/atbm_mac80211.h>
#ifdef ATBM_CHANGE_AP_TIMESTAMP_TO_BOOTTIME
#include <linux/ktime.h>
#include <linux/hrtimer.h>
#endif
#include <linux/hash.h>
#include <linux/sched.h>

#include "ieee80211_i.h"
#include "driver-ops.h"
#include "mesh.h"
#ifdef ATBM_USE_FASTLINK
#include "../apollo.h"
void ieee80211_atbm_scan_cancel(struct ieee80211_hw *hw);
void __ieee80211_scan_cancel(struct ieee80211_local *local);
#endif
#define IEEE80211_PROBE_DELAY (HZ / 33)
#define IEEE80211_CHANNEL_TIME (HZ / 33)
#define IEEE80211_PASSIVE_CHANNEL_TIME (HZ / 8)
#define IEEE80211_SCAN_SPIT_TP_500K		500*1024
#define IEEE80211_SCAN_SPIT_TP_1M		1000*1024
#define IEEE80211_SCAN_SPIT_TP_5M		5000*1024
#define IEEE80211_SCAN_SPIT_TP_10M		10000*1024
#define IEEE80211_SCAN_SPIT_TP_20M		20000*1024
#define IEEE80211_SCAN_SPIT_TP_30M		30000*1024
#define IEEE80211_SCAN_SPIT_TP_40M		40000*1024

static int passive_scan = 1;
module_param(passive_scan, int, 0644);
static int passive_scan_alltime = 0;
module_param(passive_scan_alltime, int, 0644);

static  int ieee80211_scan_send_probe_req(struct ieee80211_local *local,
			      struct ieee80211_sub_if_data *sdata,
			      struct ieee80211_scan_req_wrap *req)
{
	struct sk_buff *skb = NULL;

	/*
	*receive other bss
	*/
	atbm_printk_debug("%s\n",__func__);
	
	if(sdata->vif.type != NL80211_IFTYPE_STATION){
		return -1;
	}

	if(!(req->flags & IEEE80211_SCAN_REQ_NEED_LISTEN)){
		sdata->req_filt_flags |= FIF_OTHER_BSS;
		sdata->flags |= IEEE80211_SDATA_ALLMULTI;
		ieee80211_configure_filter(sdata);
		atbm_printk_debug("%s:filter\n",__func__);
	} else {
#ifndef CONFIG_ATBM_STA_LISTEN
		return -1;
#else
		atbm_printk_debug("%s:listen\n",__func__);
		if(local->ops->sta_triger_listen)
			local->ops->sta_triger_listen(&local->hw,&sdata->vif,req->req->channels[0]);
		else 
			return -1;
#endif
	}
	skb = ieee80211_probereq_get(&local->hw, &sdata->vif, NULL, 0,
								req->req->ie, req->req->ie_len,
								req->flags & IEEE80211_SCAN_REQ_NEED_BSSID ? req->bssid:NULL);

	if(skb){
		struct ieee80211_tx_info *info;

		info = IEEE80211_SKB_CB(skb);

		info->flags |= IEEE80211_TX_INTFL_DONT_ENCRYPT;
		info->flags |= IEEE80211_TX_CTL_NO_ACK;
		info->band = req->req->channels[0]->band;
		info->control.vif = &sdata->vif;
		info->flags |= IEEE80211_TX_CTL_CLEAR_PS_FILT |
				IEEE80211_TX_CTL_ASSIGN_SEQ |
				IEEE80211_TX_CTL_FIRST_FRAGMENT;
		if(sdata->vif.p2p == true)
			info->flags |= IEEE80211_TX_CTL_NO_CCK_RATE;
		ieee80211_tx_skb(sdata, skb);
	}

	local->scan_idle_time = 300*req->req->n_channels > 10000 ? 10000 : 100*req->req->n_channels;
	
	ieee80211_scan_completed(&local->hw,0);

	return 0;
}

struct country_chan{
  	char *country;
  	u8 chan_2_4g;
	u8 *chan_5g;
};

u8 ALL_5G_chan[]={34,36,38,40,42,44,46,48,52,56,60,64,100,104,108,112,116,120,124,128,132,136,140,144,149,153,157,161,165,0};

/* Argentina (AR) - Indoor */
u8 AR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Armenia (AM) - All types */
u8 AM_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Australia (AU) - Indoor */
u8 AU_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Austria (AT) - Indoor */
u8 AT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Azerbaijan (AZ) - Indoor */
u8 AZ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Bahrain (BH) - Indoor */
u8 BH_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Belarus (BY) - Indoor */
u8 BY_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 132, 136, 140, 144, 0};
/* Belgium (BE) - Indoor */
u8 BE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Belize (BZ) - All types */
u8 BZ_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Bolivia (BO) - All types */
u8 BO_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Brazil (BR) - Indoor */
u8 BR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Brunei Darussalam (BN) - All types */
u8 BN_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Bulgaria (BG) - Indoor */
u8 BG_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Canada (CA) - Indoor */
u8 CA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Chile (CL) - Indoor */
u8 CL_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* China (CN) - Indoor */
u8 CN_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Colombia (CO) - Indoor */
u8 CO_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Costa Rica (CR) - Indoor (N/A) */
u8 CR_5G_chan[] = {0};
/* Croatia (HR) - Indoor */
u8 HR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Cyprus (CY) - Indoor */
u8 CY_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Czech Republic (CZ) - Indoor */
u8 CZ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Denmark (DK) - Indoor */
u8 DK_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Dominican Republic (DO) - Indoor */
u8 DO_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Ecuador (EC) - All types */
u8 EC_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Egypt (EG) - Indoor */
u8 EG_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* El Salvador (SV) - All types (N/A) */
u8 SV_5G_chan[] = {0};
/* Estonia (EE) - Indoor */
u8 EE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Finland (FI) - Indoor */
u8 FI_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* France (FR) - Indoor */
u8 FR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Georgia (GE) - Indoor */
u8 GE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Germany (DE) - Indoor */
u8 DE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Greece (GR) - Indoor */
u8 GR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Guatemala (GT) - Indoor */
u8 GT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Honduras (HN) - Indoor */
u8 HN_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Hong Kong (HK) - Indoor */
u8 HK_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Hungary (HU) - Indoor */
u8 HU_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Iceland (IS) - Indoor */
u8 IS_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* India (IN) - Indoor */
u8 IN_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Indonesia (ID) - Indoor */
u8 ID_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 0};
/* Iran (IR) - Indoor */
u8 IR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Iraq (IQ) - All types */
u8 IQ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Ireland (IE) - Indoor */
u8 IE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Israel (IL) - Indoor */
u8 IL_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Italy (IT) - Indoor */
u8 IT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Japan (JP) - Indoor */
u8 JP_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 0};
/* Jordan (JO) - Indoor */
u8 JO_5G_chan[] = {36, 40, 44, 48, 0};
/* Kazakhstan (KZ) - Indoor */
u8 KZ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Republic of Korea (KR) - Indoor */
u8 KR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Kuwait (KW) - Indoor */
u8 KW_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Latvia (LV) - Indoor */
u8 LV_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Lebanon (LB) - All types */
u8 LB_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Liechtenstein (LI) - Indoor */
u8 LI_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Lithuania (LT) - Indoor */
u8 LT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Luxembourg (LU) - Indoor */
u8 LU_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Macao (MO) - Indoor */
u8 MO_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* North Macedonia (MK) - Indoor */
u8 MK_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Malaysia (MY) - Indoor */
u8 MY_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 149, 153, 157, 161, 165, 0};
/* Malta (MT) - Indoor */
u8 MT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Mexico (MX) - Indoor */
u8 MX_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Monaco (MC) - Indoor */
u8 MC_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Morocco (MA) - Indoor */
u8 MA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Netherlands (NL) - Indoor */
u8 NL_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* New Zealand (NZ) - Indoor */
u8 NZ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Nigeria (NG) - All types */
u8 NG_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Democratic People's Republic of Korea (KP) - All types */
u8 KP_5G_chan[] = {149, 153, 157, 161, 0};
/* Norway (NO) - Indoor */
u8 NO_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Oman (OM) - Indoor */
u8 OM_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Pakistan (PK) - Indoor */
u8 PK_5G_chan[] = {149, 153, 157, 161, 0};
/* Panama (PA) - All types */
u8 PA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Peru (PE) - Indoor */
u8 PE_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Philippines (PH) - All types */
u8 PH_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Poland (PL) - Indoor */
u8 PL_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Portugal (PT) - Indoor */
u8 PT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Puerto Rico (PR) - All types */
u8 PR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};
/* Qatar (QA) - Indoor */
u8 QA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Romania (RO) - Indoor */
u8 RO_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Russia (RU) - Indoor */
u8 RU_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Saudi Arabia (SA) - Indoor */
u8 SA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Singapore (SG) - Indoor */
u8 SG_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Slovak Republic (SK) - Indoor */
u8 SK_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Slovenia (SI) - Indoor */
u8 SI_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* South Africa (ZA) - Indoor */
u8 ZA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Spain (ES) - Indoor */
u8 ES_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Sri Lanka (LK) - Indoor */
u8 LK_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Sweden (SE) - Indoor */
u8 SE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Switzerland (CH) - Indoor */
u8 CH_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Syria (SY) - All types (N/A) */
u8 SY_5G_chan[] = {0};
/* Taiwan, Province of China (TW) - All types */
u8 TW_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Thailand (TH) - Indoor */
u8 TH_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Trinidad and Tobago (TT) - All types */
u8 TT_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Tunisia (TN) - Indoor */
u8 TN_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 0};
/* Türkiye (TR) - Indoor */
u8 TR_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Ukraine (UA) - Indoor */
u8 UA_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* United Arab Emirates (AE) - Indoor */
u8 AE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* United Kingdom (GB) - Indoor */
u8 GB_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* United States (US) - Indoor */
u8 US_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Uruguay (UY) - Indoor */
u8 UY_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Uzbekistan (UZ) - All types */
u8 UZ_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Venezuela (VE) - All types */
u8 VE_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Vietnam (VN) - All types */
u8 VN_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165, 0};
/* Yemen (YE) - All types (N/A) */
u8 YE_5G_chan[] = {0};
/* Zimbabwe (ZW) - All types (N/A) */
u8 ZW_5G_chan[] = {0};
/* Serbia (RS) - Indoor */
u8 RS_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 0};
/* Kenya (KE) - Indoor */
u8 KE_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 0};
/* Cote d'Ivoire (CI) - All types (N/A) */
u8 CI_5G_chan[] = {0};
/* Bangladesh (BD) - Indoor */
u8 BD_5G_chan[] = {149, 153, 157, 161, 165, 0};
/* Maldives (MV) - All types */
u8 MV_5G_chan[] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165, 0};


// struct country_chan country_t[]={
//    {"CN",13,CN_5G_chan},
//    {"JP",14,JP_5G_chan},
//    {"US",11,US_5G_chan},
//    {"01",14,ALL_5G_chan},
//    {"00",14,ALL_5G_chan},
//    {NULL,0,NULL}
// };

/* 国家码映射表 */
struct country_chan country_t[]={
    {"AR", 13, AR_5G_chan},
    {"AM", 13, AM_5G_chan},
    {"AU", 13, AU_5G_chan},
    {"AT", 13, AT_5G_chan},
    {"AZ", 13, AZ_5G_chan},
    {"BH", 13, BH_5G_chan},
    {"BY", 13, BY_5G_chan},
    {"BE", 13, BE_5G_chan},
    {"BZ", 13, BZ_5G_chan},
    {"BO", 13, BO_5G_chan},
    {"BR", 13, BR_5G_chan},
    {"BN", 13, BN_5G_chan},
    {"BG", 13, BG_5G_chan},
    {"CA", 11, CA_5G_chan},
    {"CL", 13, CL_5G_chan},
    {"CN", 13, CN_5G_chan},
    {"CO", 11, CO_5G_chan},
    {"CR", 13, CR_5G_chan},
    {"HR", 13, HR_5G_chan},
    {"CY", 13, CY_5G_chan},
    {"CZ", 13, CZ_5G_chan},
    {"DK", 13, DK_5G_chan},
    {"DO", 11, DO_5G_chan},
    {"EC", 13, EC_5G_chan},
    {"EG", 13, EG_5G_chan},
    {"SV", 13, SV_5G_chan},
    {"EE", 13, EE_5G_chan},
    {"FI", 13, FI_5G_chan},
    {"FR", 13, FR_5G_chan},
    {"GE", 13, GE_5G_chan},
    {"DE", 13, DE_5G_chan},
    {"GR", 13, GR_5G_chan},
    {"GT", 11, GT_5G_chan},
    {"HN", 13, HN_5G_chan},
    {"HK", 13, HK_5G_chan},
    {"HU", 13, HU_5G_chan},
    {"IS", 13, IS_5G_chan},
    {"IN", 13, IN_5G_chan},
    {"ID", 13, ID_5G_chan},
    {"IR", 13, IR_5G_chan},
    {"IQ", 13, IQ_5G_chan},
    {"IE", 13, IE_5G_chan},
    {"IL", 13, IL_5G_chan},
    {"IT", 13, IT_5G_chan},
    {"JP", 14, JP_5G_chan},
    {"JO", 13, JO_5G_chan},
    {"KZ", 13, KZ_5G_chan},
    {"KR", 13, KR_5G_chan},
    {"KW", 13, KW_5G_chan},
    {"LV", 13, LV_5G_chan},
    {"LB", 13, LB_5G_chan},
    {"LI", 13, LI_5G_chan},
    {"LT", 13, LT_5G_chan},
    {"LU", 13, LU_5G_chan},
    {"MO", 13, MO_5G_chan},
    {"MK", 13, MK_5G_chan},
    {"MY", 13, MY_5G_chan},
    {"MT", 13, MT_5G_chan},
    {"MX", 11, MX_5G_chan},
    {"MC", 13, MC_5G_chan},
    {"MA", 13, MA_5G_chan},
    {"NL", 13, NL_5G_chan},
    {"NZ", 13, NZ_5G_chan},
    {"NG", 13, NG_5G_chan},
    {"KP", 13, KP_5G_chan},
    {"NO", 13, NO_5G_chan},
    {"OM", 13, OM_5G_chan},
    {"PK", 13, PK_5G_chan},
    {"PA", 11, PA_5G_chan},
    {"PE", 13, PE_5G_chan},
    {"PH", 13, PH_5G_chan},
    {"PL", 13, PL_5G_chan},
    {"PT", 13, PT_5G_chan},
    {"PR", 11, PR_5G_chan},
    {"QA", 13, QA_5G_chan},
    {"RO", 13, RO_5G_chan},
    {"RU", 13, RU_5G_chan},
    {"SA", 13, SA_5G_chan},
    {"SG", 13, SG_5G_chan},
    {"SK", 13, SK_5G_chan},
    {"SI", 13, SI_5G_chan},
    {"ZA", 13, ZA_5G_chan},
    {"ES", 13, ES_5G_chan},
    {"LK", 13, LK_5G_chan},
    {"SE", 13, SE_5G_chan},
    {"CH", 13, CH_5G_chan},
    {"SY", 13, SY_5G_chan},
    {"TW", 11, TW_5G_chan},
    {"TH", 13, TH_5G_chan},
    {"TT", 13, TT_5G_chan},
    {"TN", 13, TN_5G_chan},
    {"TR", 13, TR_5G_chan},
    {"UA", 13, UA_5G_chan},
    {"AE", 13, AE_5G_chan},
    {"GB", 13, GB_5G_chan},
    {"US", 11, US_5G_chan},
    {"UY", 13, UY_5G_chan},
    {"UZ", 11, UZ_5G_chan},
    {"VE", 13, VE_5G_chan},
    {"VN", 13, VN_5G_chan},
    {"YE", 13, YE_5G_chan},
    {"ZW", 13, ZW_5G_chan},
    {"RS", 13, RS_5G_chan},
    {"KE", 13, KE_5G_chan},
    {"CI", 13, CI_5G_chan},
    {"BD", 13, BD_5G_chan},
    {"MV", 13, MV_5G_chan},
	{"01",14,ALL_5G_chan},
    {"00",14,ALL_5G_chan},
    {NULL, 0, NULL}
};

static int country_chan_lookup(const char *country, u8 *chan_2_4g, u8 **chan_5g)
{
	int i;

	if (!country || !chan_2_4g || !chan_5g)
		return -EINVAL;

	*chan_2_4g = 0;
	*chan_5g = NULL;

	for (i = 0; country_t[i].country; i++) {
		if (memcmp(country, country_t[i].country, 2) == 0) {
			*chan_2_4g = country_t[i].chan_2_4g;
			*chan_5g = country_t[i].chan_5g;
			return 0;
		}
	}

	for (i = 0; country_t[i].country; i++) {
		if (memcmp("00", country_t[i].country, 2) == 0) {
			*chan_2_4g = country_t[i].chan_2_4g;
			*chan_5g = country_t[i].chan_5g;
			return 0;
		}
	}

	return -ENOENT;
}

void country_chan_printk_support(const char *country)
{
	int i = 0, len = 0;
	u8 chan_2_4g = 0;
	u8 *chan_5g = NULL;
	char buf[256];

	if (country_chan_lookup(country, &chan_2_4g, &chan_5g))
		return;

	if (chan_2_4g > 0)
		atbm_printk_always("2.4G channels[1-%d],\n", chan_2_4g);

	if (chan_5g && chan_5g[0]) {
		len = scnprintf(buf, sizeof(buf), "5G channels[");
		for (i = 0; chan_5g[i] != 0; i++) {
			if (i > 0)
				len += scnprintf(buf + len, sizeof(buf) - len, ",");
			len += scnprintf(buf + len, sizeof(buf) - len, "%d", chan_5g[i]);
			if (len >= (int)sizeof(buf) - 2)
				break;
		}
		scnprintf(buf + len, sizeof(buf) - len, "]\n");
		atbm_printk_always("%s", buf);
	} else {
		atbm_printk_always("5G channels[N/A]\n");
	}
}

int country_chan_format_support(const char *country, char *buf, int buflen)
{
	int len = 0;
	u8 chan_2_4g = 0;
	u8 *chan_5g = NULL;

	if (!country || !buf || buflen <= 0)
		return -EINVAL;

	if (country_chan_lookup(country, &chan_2_4g, &chan_5g))
		return -ENOENT;

	if (chan_2_4g > 0) {
		len = scnprintf(buf, buflen,
				"\ncurrent country_code is:%c%c,2.4G max channel[%d]\n",
				country[0], country[1], chan_2_4g);
	} else {
		len = scnprintf(buf, buflen,
				"\ncurrent country_code is:%c%c\n",
				country[0], country[1]);
	}

	return len;
}

/*
	return 
		0  : no limit
		>0 : limit
		<0 : limit,not allow scan
*/

static int ieee80211_check_country_limit_scan_chan(struct ieee80211_local *local,struct cfg80211_scan_request *req)
{


  	int country_chan = 0,freq,scan_chan,scan_n_chans;
 	u8 *country_5g_chan = NULL;
  	int i = 0,j = 0,k = 0,m = 0;
	void *pptr[64];

  	do{
	  	if(memcmp(local->country_code,country_t[i].country,2) == 0){
		  	country_chan = country_t[i].chan_2_4g;
			country_5g_chan = country_t[i].chan_5g;
			break;
	  	}
	  	i++;
  	}while(country_t[i].country);

	if((country_chan > 0) && (req != NULL)){
		atbm_printk_err("%s : scan_n_channals = %d ++++++++ \n",__func__,req->n_channels);

		scan_n_chans = req->n_channels;
		for(j = 0; j < req->n_channels ; j++){
			if(req->channels[j] == NULL){
				atbm_printk_err("%s : channals is NULL ! not allow scan\n",__func__);
				return -1;
			}
			freq = channel_center_freq(req->channels[j]);
			scan_chan = ieee80211_frequency_to_channel(freq);
		
			if(((scan_chan >= 1) && (scan_chan <= 14)) && (scan_chan <= country_chan)){
				pptr[k++] = req->channels[j];
			//	atbm_printk_err("%s :country[%c%c] support chan [%d] ++++++++ \n",__func__,
			//						local->country_code[0],local->country_code[1],scan_chan);
				continue;
			}else if(scan_chan > 14 && country_5g_chan){//5g channel
				for(m = 0;country_5g_chan[m] != 0; m++){
					if(scan_chan == country_5g_chan[m]){ // country arry found ,scan channel is support
						pptr[k++] = req->channels[j]; // remenber channels point
					//	atbm_printk_err("%s :country[%c%c] support chan [%d] ++++++++ \n",__func__,
					//				local->country_code[0],local->country_code[1],scan_chan);
						break;
					}
				}
				// arry last is 0 , not support chan
				if(country_5g_chan[m] == 0){
					atbm_printk_err("%s :country[%c%c] not support chan [%d] ++++++++ \n",__func__,
									local->country_code[0],local->country_code[1],scan_chan);
					scan_n_chans--;
				}
				
			}else{
				atbm_printk_err("%s :country[%c%c] not support chan [%d] ++++++++ \n",__func__,
									local->country_code[0],local->country_code[1],scan_chan);
				scan_n_chans--;
			}
		}
	
		if(scan_n_chans <= 0){
			atbm_printk_err("%s : not allow scan ! \n",__func__);
			return -1;
		}
		if(scan_n_chans < req->n_channels){
			
			for(j = 0; j < req->n_channels ; j++){
				req->channels[j] = NULL;
			}
			
			for(j = 0; j < scan_n_chans ; j++){
				req->channels[j] = pptr[j];
			}
			req->n_channels = scan_n_chans;	
		}
		atbm_printk_err("%s : scan_n_channals = %d --------- \n",__func__,req->n_channels);
	}

  	return country_chan;  

}

/**
 * @brief 扫描结果国家代码限制过滤函数
 * 
 * @details 此函数用于在扫描结果处理时，根据当前设置的国家代码过滤掉不符合国家代码限制的 BSS。
 *          函数支持两种输入方式：从接收到的 Beacon/Probe Response 帧中提取信道信息，或直接检查信道结构。
 *          过滤规则基于国家代码对应的 2.4G 和 5G 信道限制，确保只上报符合国家法规要求的网络。
 * 
 * **处理流程**:
 * 1. **查找国家代码对应的信道限制**:
 *    - 在 `country_t[]` 数组中查找当前国家代码（`local->country_code`）
 *    - 获取该国家支持的最大 2.4G 信道号（`country_chan`）
 *    - 获取该国家的 5G 信道数组指针（`country_5g_chan`）
 * 
 * 2. **处理方式 1: 从 skb 中提取信道信息**（`skb != NULL`）:
 *    - 获取接收状态和帧控制字段
 *    - 判断帧类型（Beacon 或 Probe Response）
 *    - 解析帧中的 IE（Information Elements）
 *    - 提取信道信息:
 *      - 优先从 DS Parameter Set IE 中提取信道号
 *      - 如果 DS Parameter Set 不存在，使用接收状态中的频率
 *    - 将频率转换为信道号
 *    - 根据信道号进行过滤检查
 * 
 * 3. **处理方式 2: 直接检查信道结构**（`channel != NULL`）:
 *    - 从信道结构中获取中心频率
 *    - 将频率转换为信道号
 *    - 根据信道号进行过滤检查
 * 
 * 4. **2.4G 信道过滤**（信道号 1-14）:
 *    - 如果信道号 > `country_chan`，返回 -1（过滤掉）
 *    - 如果信道号 ≤ `country_chan`，允许通过（返回 0）
 * 
 * 5. **5G 信道过滤**（信道号 > 14）:
 *    - 在 `country_5g_chan` 数组中查找该信道号
 *    - 如果找到，允许通过（返回 0）
 *    - 如果未找到（数组末尾为 0），返回 -1（过滤掉）
 * 
 * **过滤规则**:
 * - **2.4G 信道** (1-14):
 *   - 如果 `curr_chan > country_chan`，过滤掉（返回 -1）
 *   - 如果 `curr_chan ≤ country_chan`，允许通过（返回 0）
 * 
 * - **5G 信道** (>14):
 *   - 在 `country_5g_chan` 数组中查找
 *   - 如果找到，允许通过（返回 0）
 *   - 如果未找到，过滤掉（返回 -1）
 * 
 * **返回值**:
 * - `0`: 信道符合国家代码限制，允许上报该 BSS
 * - `-1`: 信道不符合国家代码限制，应过滤掉该 BSS
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 软中断上下文或扫描结果处理上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **关键点**:
 * 1. **帧类型检查**: 只处理 Beacon 和 Probe Response 帧，其他帧类型直接返回 0
 * 2. **信道信息提取**: 优先从 DS Parameter Set IE 提取，其次使用接收状态中的频率
 * 3. **5G 信道查找**: 使用线性查找，数组以 0 结尾
 * 4. **错误处理**: 不符合限制的 BSS 会被过滤掉，不会上报到用户空间
 * 
 * @param local 指向 ieee80211_local 结构体的指针，包含本地 WiFi 设备信息
 *              - local->country_code: 当前设置的国家代码（2 字节）
 * @param skb 指向接收到的网络数据包的指针（Beacon 或 Probe Response 帧）
 *            - 如果为 NULL，使用 channel 参数
 *            - 如果不为 NULL，从帧中提取信道信息
 * @param channel 指向 ieee80211_channel 结构体的指针（信道结构）
 *                - 如果为 NULL，使用 skb 参数
 *                - 如果不为 NULL，直接检查信道结构
 * 
 * @return int
 *         - 0: 信道符合国家代码限制，允许上报该 BSS
 *         - -1: 信道不符合国家代码限制，应过滤掉该 BSS
 * 
 * @note 此函数在扫描结果处理时被调用，用于过滤不符合国家代码限制的 BSS
 * @note 函数支持两种输入方式，可以灵活处理不同的调用场景
 * @note 只处理 Beacon 和 Probe Response 帧，其他帧类型直接返回 0（不过滤）
 * @note 5G 信道查找使用线性查找，数组以 0 结尾作为终止条件
 * @note 过滤掉的 BSS 不会上报到用户空间，确保符合国家法规要求
 * 
 * @see ieee80211_check_country_limit_scan_chan() - 扫描前信道过滤函数
 * @see atbm_set_country_code_on_driver() - 国家代码设置函数
 * @see country_t[] - 国家代码到信道限制的映射表
 */
static int ieee80211_country_scan_results_limit(struct ieee80211_local *local,
														struct sk_buff *skb,
														struct ieee80211_channel *channel)
{
	int freq;                    /* 频率（MHz） */
	int curr_chan;               /* 当前信道号 */
	int i = 0;                   /* 循环索引（用于查找国家代码） */
	int country_chan = 0;        /* 国家代码支持的最大 2.4G 信道号（11/13/14） */
	int fc;                      /* 帧控制字段（Frame Control） */
	int j = 0;                   /* 5G 信道数组查找索引 */
	u8 *country_5g_chan = NULL;  /* 国家代码对应的 5G 信道数组指针 */

	struct atbm_ieee80211_mgmt *mgmt;  /* 802.11 管理帧指针 */
	bool presp;                 /* 是否为 Probe Response 帧 */
	bool beacon = false;        /* 是否为 Beacon 帧 */
	size_t baselen;             /* 帧基础长度（固定部分，不包括 IE） */
	u8 *elements;               /* IE (Information Elements) 起始位置 */
	struct ieee802_atbm_11_elems elems;  /* 解析后的 IE 结构 */
	struct ieee80211_rx_status *rx_status = NULL;  /* 接收状态指针 */

	/* 1. 查找国家代码对应的信道限制 */
	/* 在 country_t[] 数组中查找当前国家代码（local->country_code），获取 2.4G 和 5G 信道限制 */
	/* country_t[] 数组定义在 hal_apollo/mac80211/scan.c:340，包含所有支持的国家代码 */
	do{
		/* 比较当前国家代码与数组中的国家代码（2 字节比较） */
		if(memcmp(local->country_code, country_t[i].country, 2) == 0){
			/* 找到匹配的国家代码，获取信道限制信息 */
			country_chan = country_t[i].chan_2_4g;      /* 获取最大 2.4G 信道号（11/13/14） */
			country_5g_chan = country_t[i].chan_5g;     /* 获取 5G 信道数组指针（如 US_5G_chan, CN_5G_chan 等） */
			break;  /* 找到匹配的国家代码，退出循环 */
		}
		i++;  /* 继续查找下一个国家代码 */
	}while(country_t[i].country);  /* 遍历直到数组末尾（country 为 NULL 表示数组结束） */
	
	/* 2. 处理方式 1: 从 skb 中提取信道信息（从接收到的 Beacon/Probe Response 帧中提取） */
	/* 如果设置了国家代码限制（country_chan > 0）且提供了 skb 指针 */
	if((country_chan > 0) && (skb != NULL)){
		/* 2.1 获取接收状态和帧指针 */
		rx_status = IEEE80211_SKB_RXCB(skb);  /* 从 skb 控制缓冲区获取接收状态（包含频率、频段等信息） */
		mgmt = (struct atbm_ieee80211_mgmt *) skb->data;  /* 获取 802.11 管理帧指针 */
		fc = mgmt->frame_control;  /* 获取帧控制字段（用于判断帧类型） */
		
		/* 2.2 判断帧类型（只处理 Beacon 和 Probe Response 帧） */
		presp = ieee80211_is_probe_resp(fc);  /* 检查是否为 Probe Response 帧 */
		if (presp) {
			/* Probe Response 帧处理 */
			/* ignore ProbeResp to foreign address */
			elements = mgmt->u.probe_resp.variable;  /* IE 起始位置（在 Probe Response 帧的 variable 字段） */
			baselen = offsetof(struct atbm_ieee80211_mgmt, u.probe_resp.variable);  /* 帧基础长度（固定部分） */
		} else {
			/* Beacon 帧处理 */
			beacon = ieee80211_is_beacon(fc);  /* 检查是否为 Beacon 帧 */
			baselen = offsetof(struct atbm_ieee80211_mgmt, u.beacon.variable);  /* 帧基础长度（固定部分） */
			elements = mgmt->u.beacon.variable;  /* IE 起始位置（在 Beacon 帧的 variable 字段） */
		}
		
		/* 2.3 帧类型验证 */
		/* 只处理 Beacon 和 Probe Response 帧，其他帧类型（如 Authentication、Association 等）直接返回 0（不过滤） */
		/* 原因：只有 Beacon 和 Probe Response 帧包含 BSS 信息（包括信道信息） */
		if (!presp && !beacon){
			return 0;  /* 不是 Beacon 或 Probe Response 帧，不进行过滤，允许通过 */
		}
		
		/* 2.4 解析帧中的 IE (Information Elements) */
		/* 解析帧中的可变部分（IE），提取 DS Parameter Set、SSID、Rates 等信息 */
		/* elements: IE 起始位置，skb->len - baselen: IE 总长度，false: 不解析未知 IE */
		ieee802_11_parse_elems(elements, skb->len - baselen, false, &elems, mgmt->bssid, NULL);
		
		/* 2.5 提取信道信息 */
		/* 优先从 DS Parameter Set IE 中提取信道号（最准确） */
		/* DS Parameter Set IE 包含当前 BSS 使用的信道号 */
		if (elems.ds_params && elems.ds_params_len == 1)
			/* DS Parameter Set IE 存在且长度为 1，包含信道号，转换为频率 */
			/* elems.ds_params[0]: 信道号，rx_status->band: 频段（2.4G 或 5G） */
			freq = ieee80211_channel_to_frequency(elems.ds_params[0],
							      rx_status->band);
		else
			/* 如果 DS Parameter Set IE 不存在或长度不正确，使用接收状态中的频率 */
			/* rx_status->freq: 接收帧时的频率（从硬件接收状态中获取） */
			freq = rx_status->freq;
		
		/* 2.6 将频率转换为信道号 */
		/* 根据频率和频段信息，将频率（MHz）转换为信道号 */
		curr_chan = ieee80211_frequency_to_channel(freq);
		
		/* 2.7 2.4G 信道过滤检查（信道号 1-14） */
		/* 如果信道号在 2.4G 范围内（1-14）且超过国家代码限制，过滤掉该 BSS */
		if(((curr_chan >= 1) && (curr_chan <= 14)) && (curr_chan > country_chan)){
			/* 信道号超过国家代码限制，打印错误日志并过滤掉 */
			atbm_printk_err("%s : current scan results channals = %d,limit channel=%d ++++++++ \n",
					__func__, curr_chan, country_chan);
			return -1;  /* 信道不符合限制，过滤掉该 BSS，不上报到用户空间 */
		}
		/* 2.8 5G 信道过滤检查（信道号 > 14） */
		/* 如果信道号在 5G 范围内（> 14）且国家代码有 5G 信道数组 */
		else if (curr_chan > 14 && country_5g_chan){
			/* 在 5G 信道数组中线性查找该信道号 */
			/* 注意：循环条件使用 country_5g_chan[j] != 0 作为终止条件（数组以 0 结尾） */
			for(j = 0;j < country_5g_chan[j];j++){
				if(curr_chan == country_5g_chan[j])
					break;  /* 找到匹配的信道号，退出循环 */
			}
			/* 如果循环结束且未找到匹配的信道号（country_5g_chan[j] == 0），说明该信道不在允许列表中 */
			if(country_5g_chan[j] == 0){
				/* 5G 信道不在国家代码允许列表中，打印错误日志并过滤掉 */
				atbm_printk_err("%s : current scan results channals = %d ++++++++ \n",
					__func__, curr_chan);
				return -1;  /* 5G 信道不在允许列表中，过滤掉该 BSS，不上报到用户空间 */
			}
		}
	
	/* 3. 处理方式 2: 直接检查信道结构（不通过 skb，直接检查信道结构） */
	/* 如果设置了国家代码限制（country_chan > 0）且提供了 channel 指针（skb 为 NULL） */
	}else if((country_chan > 0) && (channel != NULL)){
		/* 3.1 从信道结构中获取中心频率 */
		/* channel_center_freq(): 从 ieee80211_channel 结构中获取中心频率（MHz） */
		freq = channel_center_freq(channel);
		
		/* 3.2 将频率转换为信道号 */
		/* 根据频率信息，将频率（MHz）转换为信道号 */
		curr_chan = ieee80211_frequency_to_channel(freq);
		
		/* 3.3 2.4G 信道过滤检查（信道号 1-14） */
		/* 如果信道号在 2.4G 范围内（1-14）且超过国家代码限制，过滤掉该 BSS */
		if(((curr_chan >= 1) && (curr_chan <= 14)) && (curr_chan > country_chan)){
			/* 信道号超过国家代码限制，打印错误日志并过滤掉 */
			atbm_printk_err("%s : current scan results channals = %d,limit channel=%d ++++++++ \n",
					__func__, curr_chan, country_chan);
			return -1;  /* 信道不符合限制，过滤掉该 BSS，不上报到用户空间 */
		}
		/* 3.4 5G 信道过滤检查（信道号 > 14） */
		/* 如果信道号在 5G 范围内（> 14）且国家代码有 5G 信道数组 */
		else if (curr_chan > 14 && country_5g_chan){
			/* 在 5G 信道数组中线性查找该信道号 */
			/* 注意：循环条件使用 country_5g_chan[j] != 0 作为终止条件（数组以 0 结尾） */
			for(j = 0;j < country_5g_chan[j];j++){
				if(curr_chan == country_5g_chan[j])
					break;  /* 找到匹配的信道号，退出循环 */
			}
			/* 如果循环结束且未找到匹配的信道号（country_5g_chan[j] == 0），说明该信道不在允许列表中 */
			if(country_5g_chan[j] == 0){
				/* 5G 信道不在国家代码允许列表中，打印错误日志并过滤掉 */
				atbm_printk_err("%s : current scan results channals = %d ++++++++ \n",
					__func__, curr_chan);
				return -1;  /* 5G 信道不在允许列表中，过滤掉该 BSS，不上报到用户空间 */
			}
		}

	/* 4. 其他情况（未设置国家代码限制或参数无效） */
	/* 如果未设置国家代码限制（country_chan == 0）或两个参数都为 NULL */
	}else{
		/* 未设置国家代码限制，不进行过滤，允许所有 BSS 通过 */
		/* 这种情况通常发生在：国家代码未设置、国家代码为 "00"（默认）或 "01"（世界通用） */
		atbm_printk_debug("ieee80211_country_scan_results_limit:%d :country_chan = %d \n", __LINE__, country_chan);
	}
	
	/* 5. 信道符合国家代码限制，允许上报该 BSS */
	/* 如果执行到这里，说明信道检查通过，允许该 BSS 上报到用户空间 */
	return 0;
}
		  
static  int ieee80211_drv_hw_scan(struct ieee80211_local *local,
			      struct ieee80211_sub_if_data *sdata,
			      struct ieee80211_scan_req_wrap *req)
{
	int ret = 0;
	
	if(req->flags & IEEE80211_SCAN_REQ_ONLY_PROB){
		ret = ieee80211_scan_send_probe_req(local,sdata,req);
	}else{
		ret = drv_hw_scan(local,sdata,req);
	}

	return ret;
}
static void ieee80211_scan_try_split(struct ieee80211_local *local)
{
	struct cfg80211_scan_request *req = local->scan_req;
	struct ieee80211_sub_if_data *sdata;
	unsigned long total_rx_tp = 0;
	unsigned long total_tx_tp = 0;
	unsigned long total_tp = 0;
	bool	should_split = false;
	
	rcu_read_lock();
	list_for_each_entry_rcu(sdata, &local->interfaces, list)
		if(ieee80211_sdata_running(sdata)){
			total_rx_tp += sdata->traffic.current_rx_tp;
			total_tx_tp += sdata->traffic.current_tx_tp;
			if ((sdata->vif.type == NL80211_IFTYPE_AP)||(sdata->vif.type == NL80211_IFTYPE_P2P_GO)){
//				should_split = true;
			}
		}
	rcu_read_unlock();

	total_tp = max(total_rx_tp,total_tx_tp);
	WARN_ON(local->scan_n_channels > req->n_channels);
	atbm_printk_debug("%s:tp(%ld)(%d)\n",__func__,total_tp,req->n_channels);
	if(total_tp <= IEEE80211_SCAN_SPIT_TP_500K){
		local->scan_idle_time = 0;
		local->scan_channel_space = req->n_channels-local->scan_n_channels;
	}else if(total_tp <= IEEE80211_SCAN_SPIT_TP_1M){
		local->scan_idle_time = 100;
		local->scan_channel_space = 10;
	}else if(total_tp <= IEEE80211_SCAN_SPIT_TP_5M){
		local->scan_idle_time = 100;
		local->scan_channel_space = 6;
	}else if(total_tp <= IEEE80211_SCAN_SPIT_TP_10M){
		local->scan_idle_time = 200;
		local->scan_channel_space = 2;
	}else if(total_tp <= IEEE80211_SCAN_SPIT_TP_20M){
		local->scan_idle_time = 350;
		local->scan_channel_space = 2;
	}else if(total_tp <= IEEE80211_SCAN_SPIT_TP_30M){
		local->scan_idle_time = 400;
		local->scan_channel_space = 1;
	}else {
		local->scan_idle_time = 450;
		local->scan_channel_space = 1;
	}

	if(local->scan_channel_space >= req->n_channels-local->scan_n_channels){
		local->scan_idle_time = 0;
		local->scan_channel_space = req->n_channels-local->scan_n_channels;
	}

	if((should_split == true) && (local->scan_channel_space > 1)){
		local->scan_channel_space = 1;
		local->scan_idle_time     = 80;
	}
	local->scan_idle_time = 0;
    if(local->scan_channel_space > local->hw.max_scan_channels_support){
        local->scan_channel_space = local->hw.max_scan_channels_support;
    }
	atbm_printk_debug("%s:space(%d),idle(%ld)\n",__func__,local->scan_channel_space,local->scan_idle_time);
}
struct ieee80211_bss *
ieee80211_rx_bss_get(struct ieee80211_local *local, u8 *bssid, int freq,
		     u8 *ssid, u8 ssid_len)
{
	struct cfg80211_bss *cbss;

	cbss = ieee80211_atbm_get_bss(local->hw.wiphy,
				ieee80211_get_channel(local->hw.wiphy, freq),
				bssid, ssid, ssid_len, 0, 0);
	if (!cbss)
		return NULL;
	return (void *)cbss->priv;
}
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
static void ieee80211_rx_bss_free(struct cfg80211_bss *cbss)
{
	struct ieee80211_bss *bss = (void *)cbss->priv;

	atbm_kfree(bss_mesh_id(bss));
	atbm_kfree(bss_mesh_cfg(bss));
}
#endif
void ieee80211_rx_bss_put(struct ieee80211_local *local,
			  struct ieee80211_bss *bss)
{
	if (!bss)
		return;
	ieee80211_atbm_put_bss(local->hw.wiphy,container_of((void *)bss, struct cfg80211_bss, priv));
}

static bool is_uapsd_supported(struct ieee802_atbm_11_elems *elems)
{
	u8 qos_info;

	if (elems->wmm_info && elems->wmm_info_len == 7
	    && elems->wmm_info[5] == 1)
		qos_info = elems->wmm_info[6];
	else if (elems->wmm_param && elems->wmm_param_len == 24
		 && elems->wmm_param[5] == 1)
		qos_info = elems->wmm_param[6];
	else
		/* no valid wmm information or parameter element found */
		return false;

	return qos_info & IEEE80211_WMM_IE_AP_QOSINFO_UAPSD;
}
static void ieee80211_internal_bss_info_update(struct ieee80211_local *local,
			struct ieee80211_bss *bss,
			struct ieee802_atbm_11_elems *elems,
			struct ieee80211_channel *channel,
			bool beacon,bool notransmit,u8 *transmitbssid)
{
	int clen, srlen;
	/* save the ERP value so that it is available at association time */
	if (elems->erp_info && elems->erp_info_len >= 1) {
		bss->erp_value = elems->erp_info[0];
		bss->has_erp_value = 1;
	}

	if (elems->tim) {
		struct ieee80211_tim_ie *tim_ie =
			(struct ieee80211_tim_ie *)elems->tim;
		bss->dtim_period = tim_ie->dtim_period;
	}

	/* If the beacon had no TIM IE, or it was invalid, use 1 */
	if (beacon && !bss->dtim_period)
		bss->dtim_period = 1;

	/* replace old supported rates if we get new values */
	srlen = 0;
	if (elems->supp_rates) {
		clen = IEEE80211_MAX_SUPP_RATES;
		if (clen > elems->supp_rates_len)
			clen = elems->supp_rates_len;
		memcpy(bss->supp_rates, elems->supp_rates, clen);
		srlen += clen;
	}
	if (elems->ext_supp_rates) {
		clen = IEEE80211_MAX_SUPP_RATES - srlen;
		if (clen > elems->ext_supp_rates_len)
			clen = elems->ext_supp_rates_len;
		memcpy(bss->supp_rates + srlen, elems->ext_supp_rates, clen);
		srlen += clen;
	}
	if (srlen)
		bss->supp_rates_len = srlen;
	if(elems->ssid && elems->ssid_len)
		memcpy(bss->ssid,elems->ssid,min(elems->ssid_len, IEEE80211_MAX_SSID_LEN));
	bss->wmm_used = elems->wmm_param || elems->wmm_info || elems->ht_cap_elem;
	bss->uapsd_supported = is_uapsd_supported(elems);
#ifdef SIGMSTAR_SCAN_FEATURE
	bss->noise_floor	 = local->noise_floor[(channel_hw_value(channel)-1)%13];//-92;
	if(bss->noise_floor > -80)
		bss->noise_floor = -80;
#endif  //#ifdef SIGMSTAR_SCAN_FEATURE
	if (!beacon)
		bss->last_probe_resp = jiffies;
	bss->nontransmit = notransmit;
	bss->he_used = elems->he_cap && elems->he_cap_len;
    bss->vht_used = !!elems->vht_cap_elem;
//    atbm_printk_err("%s:bssid[%s][%d][%d][%p][%p]\n",__func__,bss->ssid,bss->he_used,bss->vht_used,elems->he_cap,elems->vht_cap_elem);
	if(transmitbssid)
		memcpy(bss->transbssid,transmitbssid,6);
	bss->band = channel->band;
}
struct ieee80211_bss *
ieee80211_bss_info_update(struct ieee80211_local *local,
			  struct ieee80211_rx_status *rx_status,
			  struct atbm_ieee80211_mgmt *mgmt,
			  size_t len,
			  struct ieee802_atbm_11_elems *elems,
			  struct ieee80211_channel *channel,
			  bool beacon,bool notransmit,u8 *transmitbssid)
{
#ifdef ATBM_CHANGE_AP_TIMESTAMP_TO_BOOTTIME
	/*
	*Fix android 7.0 bug!!!!!
	*In the framework,when it starts to scan,it will record a starttime(signed 64 bit boottime) which will be used at can end.
	*after scan end,the framework will process probe response/beacon, and compare tsf in the probe response/beacon
	*with the scan starttime, and the tsf must be greater than the scan starttime. so here change the tsf
	*to the max signed inter value(0x7fffffffffffffff).
	*/
	#define ATBM_BOOT_TIME 0x7fffffffffffffffLL//((u64)(ktime_to_ns(ktime_get_boottime())>>10))
#endif
	
	struct cfg80211_bss *cbss;
	struct ieee80211_bss *bss;
#ifdef CONFIG_CFG880211_SUPPORT_HE
	struct cfg80211_bss *notransmit_cbss;
	struct ieee80211_bss *notransmit_bss;
#endif
	s32 signal = 0;

	if (local->hw.flags & IEEE80211_HW_SIGNAL_DBM)
		signal = rx_status->signal * 100;
	else if (local->hw.flags & IEEE80211_HW_SIGNAL_UNSPEC)
		signal = (rx_status->signal * 100) / local->hw.max_signal;
#ifdef ATBM_CHANGE_AP_TIMESTAMP_TO_BOOTTIME
	{
		__le16 fc = mgmt->frame_control;
		if(ieee80211_is_probe_resp(fc)){
			mgmt->u.probe_resp.timestamp = cpu_to_le64(ATBM_BOOT_TIME);
		}
		else if(ieee80211_is_beacon(fc)){
			mgmt->u.beacon.timestamp = cpu_to_le64(ATBM_BOOT_TIME);
		}else{
			WARN_ON(1);
		}
	}
	#undef ATBM_BOOT_TIME
#endif
	
	if(ieee80211_country_scan_results_limit(local,NULL,channel) < 0)
		return NULL;

	cbss = cfg80211_inform_bss_frame(local->hw.wiphy, channel,
					 (struct ieee80211_mgmt*)mgmt, len, signal, GFP_ATOMIC);

	if (!cbss)
		return NULL;

#if 0
	struct atbm_common *hw_priv=local->hw.priv;
	if(hw_priv->scan.req &&  hw_priv->scan.req->n_ssids > 0 && !hw_priv->scan.req->ssids[0].ssid_len){
			if(memcmp(elems->ssid,hw_priv->scan.req->ssids[0].ssid,hw_priv->scan.req->ssids[0].ssid_len) == 0){
			ieee80211_atbm_scan_cancel(&local->hw);
			atbm_printk_err("scan channel[%d] ssid=%s ssid_update = %s\n",channel_center_freq(channel),hw_priv->scan.req->ssids[0].ssid,elems->ssid);
			}
	}
#endif
#if ((LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))&&(!CONFIG_CPTCFG_CFG80211))
	cbss->free_priv = ieee80211_rx_bss_free;
#endif
	bss = (void *)cbss->priv;
	ieee80211_internal_bss_info_update(local,bss,elems,channel,beacon,notransmit,transmitbssid);	
#ifdef CONFIG_CFG880211_SUPPORT_HE
	list_for_each_entry(notransmit_cbss, &cbss->nontrans_list, nontrans_list) {
		notransmit_bss = (void *)notransmit_cbss->priv;
		ieee80211_internal_bss_info_update(local, notransmit_bss, elems,
						channel, beacon,true,transmitbssid);
	}
#endif
#ifdef ATBM_RADIO_MEAS_CHANGE
	if(bss){
		bss->rsni = 2 * (rx_status->snr + 10);
		atbm_printk_debug("[KVR-RRM-SCAN] bssid=%pM ch=%d snr=%d rsni=%u\n",
				  mgmt->bssid, channel->hw_value,
				  rx_status->snr, bss->rsni);
	}
#endif
	return bss;
}
#ifndef CONFIG_CFG880211_SUPPORT_HE
bool ieee80211_is_element_inherited(const struct atbm_element *elem,
				   const struct atbm_element *non_inherit_elem)
{
	u8 id_len, ext_id_len, i, loop_len, id;
	const u8 *list;

	if (elem->id == ATBM_WLAN_EID_MULTIPLE_BSSID)
		return false;

	if (!non_inherit_elem || non_inherit_elem->datalen < 2)
		return true;

	/*
	 * non inheritance element format is:
	 * ext ID (56) | IDs list len | list | extension IDs list len | list
	 * Both lists are optional. Both lengths are mandatory.
	 * This means valid length is:
	 * elem_len = 1 (extension ID) + 2 (list len fields) + list lengths
	 */
	id_len = non_inherit_elem->data[1];
	if (non_inherit_elem->datalen < 3 + id_len)
		return true;

	ext_id_len = non_inherit_elem->data[2 + id_len];
	if (non_inherit_elem->datalen < 3 + id_len + ext_id_len)
		return true;

	if (elem->id == ATBM_WLAN_EID_EXTENSION) {
		if (!ext_id_len)
			return true;
		loop_len = ext_id_len;
		list = &non_inherit_elem->data[3 + id_len];
		id = elem->data[0];
	} else {
		if (!id_len)
			return true;
		loop_len = id_len;
		list = &non_inherit_elem->data[2];
		id = elem->id;
	}

	for (i = 0; i < loop_len; i++) {
		if (list[i] == id)
			return false;
	}

	return true;
}

static size_t ieee80211_gen_new_ie(const u8 *ie, size_t ielen,
				  const u8 *subelement, size_t subie_len,
				  u8 *new_ie)
{
	u8 *pos, *tmp;
	const u8 *tmp_old, *tmp_new;
	const struct atbm_element *non_inherit_elem;
	u8 *sub_copy;

	
	sub_copy = atbm_kmalloc(subie_len,GFP_KERNEL);
	if (!sub_copy)
		return 0;

	memcpy(sub_copy,subelement,subie_len);
	
	pos = &new_ie[0];

	/* set new ssid */
	tmp_new = atbm_ieee80211_find_ie(ATBM_WLAN_EID_SSID, sub_copy, subie_len);
	if (tmp_new) {
		memcpy(pos, tmp_new, tmp_new[1] + 2);
		pos += (tmp_new[1] + 2);
	}

	/* get non inheritance list if exists */
	non_inherit_elem =
		ieee80211_find_ext_elem(ATBM_WLAN_EID_EXT_NON_INHERITANCE,
				       sub_copy, subie_len);

	/* go through IEs in ie (skip SSID) and subelement,
	 * merge them into new_ie
	 */
	tmp_old = atbm_ieee80211_find_ie(ATBM_WLAN_EID_SSID, ie, ielen);
	tmp_old = (tmp_old) ? tmp_old + tmp_old[1] + 2 : ie;

	while (tmp_old + tmp_old[1] + 2 - ie <= ielen) {
		if (tmp_old[0] == 0) {
			tmp_old++;
			continue;
		}

		if (tmp_old[0] == ATBM_WLAN_EID_EXTENSION)
			tmp = (u8 *)ieee80211_find_ext_elem(tmp_old[2], sub_copy,
							 subie_len);
		else
			tmp = (u8 *)atbm_ieee80211_find_ie(tmp_old[0], sub_copy,
						     subie_len);

		if (!tmp) {
			const struct atbm_element *old_elem = (void *)tmp_old;

			/* ie in old ie but not in subelement */
			if (ieee80211_is_element_inherited(old_elem,
							  non_inherit_elem)) {
				memcpy(pos, tmp_old, tmp_old[1] + 2);
				pos += tmp_old[1] + 2;
			}
		} else {
			/* ie in transmitting ie also in subelement,
			 * copy from subelement and flag the ie in subelement
			 * as copied (by setting eid field to WLAN_EID_SSID,
			 * which is skipped anyway).
			 * For vendor ie, compare OUI + type + subType to
			 * determine if they are the same ie.
			 */
			if (tmp_old[0] == ATBM_WLAN_EID_VENDOR_SPECIFIC) {
				if (!memcmp(tmp_old + 2, tmp + 2, 5)) {
					/* same vendor ie, copy from
					 * subelement
					 */
					memcpy(pos, tmp, tmp[1] + 2);
					pos += tmp[1] + 2;
					tmp[0] = ATBM_WLAN_EID_SSID;
				} else {
					memcpy(pos, tmp_old, tmp_old[1] + 2);
					pos += tmp_old[1] + 2;
				}
			} else {
				/* copy ie from subelement into new ie */
				memcpy(pos, tmp, tmp[1] + 2);
				pos += tmp[1] + 2;
				tmp[0] = ATBM_WLAN_EID_SSID;
			}
		}

		if (tmp_old + tmp_old[1] + 2 - ie == ielen)
			break;

		tmp_old += tmp_old[1] + 2;
	}

	/* go through subelement again to check if there is any ie not
	 * copied to new ie, skip ssid, capability, bssid-index ie
	 */
	tmp_new = sub_copy;
	while (tmp_new + tmp_new[1] + 2 - sub_copy <= subie_len) {
		if (!(tmp_new[0] == ATBM_WLAN_EID_NON_TX_BSSID_CAP ||
		      tmp_new[0] == ATBM_WLAN_EID_SSID)) {
			memcpy(pos, tmp_new, tmp_new[1] + 2);
			pos += tmp_new[1] + 2;
		}
		if (tmp_new + tmp_new[1] + 2 - sub_copy == subie_len)
			break;
		tmp_new += tmp_new[1] + 2;
	}

	atbm_kfree(sub_copy);
	return pos - new_ie;
}

static const struct atbm_element
*ieee80211_get_profile_continuation(const u8 *ie, size_t ielen,
				   const struct atbm_element *mbssid_elem,
				   const struct atbm_element *sub_elem)
{
	const u8 *mbssid_end = mbssid_elem->data + mbssid_elem->datalen;
	const struct atbm_element *next_mbssid;
	const struct atbm_element *next_sub;

	next_mbssid = ieee80211_find_elem(ATBM_WLAN_EID_MULTIPLE_BSSID,
					 mbssid_end,
					 ielen - (mbssid_end - ie));

	/*
	 * If it is not the last subelement in current MBSSID IE or there isn't
	 * a next MBSSID IE - profile is complete.
	*/
	if ((sub_elem->data + sub_elem->datalen < mbssid_end - 1) ||
	    !next_mbssid)
		return NULL;

	/* For any length error, just return NULL */

	if (next_mbssid->datalen < 4)
		return NULL;

	next_sub = (void *)&next_mbssid->data[1];

	if (next_mbssid->data + next_mbssid->datalen <
	    next_sub->data + next_sub->datalen)
		return NULL;

	if (next_sub->id != 0 || next_sub->datalen < 2)
		return NULL;

	/*
	 * Check if the first element in the next sub element is a start
	 * of a new profile
	 */
	return next_sub->data[0] == ATBM_WLAN_EID_NON_TX_BSSID_CAP ?
	       NULL : next_mbssid;
}

size_t ieee80211_merge_profile(const u8 *ie, size_t ielen,
			      const struct atbm_element *mbssid_elem,
			      const struct atbm_element *sub_elem,
			      u8 *merged_ie, size_t max_copy_len)
{
	size_t copied_len = sub_elem->datalen;
	const struct atbm_element *next_mbssid;

	if (sub_elem->datalen > max_copy_len)
		return 0;

	memcpy(merged_ie, sub_elem->data, sub_elem->datalen);

	while ((next_mbssid = ieee80211_get_profile_continuation(ie, ielen,
								mbssid_elem,
								sub_elem))) {
		const struct atbm_element *next_sub = (void *)&next_mbssid->data[1];

		if (copied_len + next_sub->datalen > max_copy_len)
			break;
		memcpy(merged_ie + copied_len, next_sub->data,
		       next_sub->datalen);
		copied_len += next_sub->datalen;
	}

	return copied_len;
}

static inline void ieee80211_gen_new_bssid(const u8 *bssid, u8 max_bssid,
					  u8 mbssid_index, u8 *new_bssid)
{
	u64 bssid_u64 = atbm_ether_addr_to_u64(bssid);
	u64 mask = GENMASK_ULL(max_bssid - 1, 0);
	u64 new_bssid_u64;

	new_bssid_u64 = bssid_u64 & ~mask;

	new_bssid_u64 |= ((bssid_u64 & mask) + mbssid_index) & mask;

	atbm_u64_to_ether_addr(new_bssid_u64, new_bssid);
}

static void ieee80211_parse_mbssid_data(struct ieee80211_local *local,
			struct ieee80211_rx_status *rx_status,
			struct atbm_ieee80211_mgmt *mgmt,
			size_t len,
			struct ieee802_atbm_11_elems *elems,
			struct ieee80211_channel *channel,
			bool beacon)
{
	const u8 *mbssid_index_ie;
	const struct atbm_element *elem, *sub;
	size_t new_ie_len;
	u8 new_bssid[ETH_ALEN];
	u8 *new_ie=NULL, *profile=NULL;
	u64 seen_indices = 0;
	u16 capability;
	const u8 *ie;
	size_t ielen;
	struct atbm_ieee80211_mgmt *clone_mgmt=NULL;
	struct ieee80211_bss *bss;
	
	ie = mgmt->u.beacon.variable;
	ielen = len - ((u8 *) mgmt->u.beacon.variable - (u8 *) mgmt);

	new_ie = atbm_kmalloc(2304, GFP_KERNEL);
	if (!new_ie){
		atbm_printk_err("new_ie err\n");
		return;
	}
	profile = atbm_kmalloc(ielen, GFP_KERNEL);
	if (!profile){
		atbm_printk_err("profile err\n");
		goto out;
	}
	clone_mgmt = atbm_kmalloc(len,GFP_KERNEL);

	if(!clone_mgmt){
		atbm_printk_err("clone_mgmt err\n");
		goto out;
	}
	memcpy(clone_mgmt,mgmt,len);
	
	atbm_for_each_element_id(elem, ATBM_WLAN_EID_MULTIPLE_BSSID, ie, ielen) {
		if (elem->datalen < 4)
			continue;
		atbm_for_each_element(sub, elem->data + 1, elem->datalen - 1) {
			u8 profile_len;

			if (sub->id != 0 || sub->datalen < 4) {
				/* not a valid BSS profile */
				continue;
			}

			if (sub->data[0] != ATBM_WLAN_EID_NON_TX_BSSID_CAP ||
			    sub->data[1] != 2) {
				/* The first element within the Nontransmitted
				 * BSSID Profile is not the Nontransmitted
				 * BSSID Capability element.
				 */
				continue;
			}

			memset(profile, 0, ielen);
			profile_len = ieee80211_merge_profile(ie, ielen,
							     elem,
							     sub,
							     profile,
							     ielen);

			/* found a Nontransmitted BSSID Profile */
			mbssid_index_ie = atbm_ieee80211_find_ie
				(ATBM_WLAN_EID_MULTI_BSSID_IDX,
				 profile, profile_len);
			
			if (!mbssid_index_ie || mbssid_index_ie[1] < 1 ||
			    mbssid_index_ie[2] == 0 ||
			    mbssid_index_ie[2] > 46) {
				/* No valid Multiple BSSID-Index element */
				continue;
			}

			seen_indices |= BIT_ULL(mbssid_index_ie[2]);

			ieee80211_gen_new_bssid(mgmt->bssid,
					       elem->data[0],
					       mbssid_index_ie[2],
					       new_bssid);
			
			memset(new_ie, 0, 2304);
			
			new_ie_len = ieee80211_gen_new_ie(ie, ielen,
							 profile,
							 profile_len, new_ie);
			if (!new_ie_len)
				continue;

			capability = get_unaligned_le16(profile + 2);
			memcpy(clone_mgmt->bssid,new_bssid,ETH_ALEN);
			memcpy(clone_mgmt->sa,new_bssid,ETH_ALEN);
			mgmt->u.beacon.capab_info = capability;
			if(new_ie_len > ielen){
				atbm_printk_err("new_ie_len (%zu),ielen(%zu)\n",new_ie_len,ielen);
				new_ie_len = ielen;
			}
			
			memcpy(clone_mgmt->u.beacon.variable,new_ie,new_ie_len);
			
			bss = ieee80211_bss_info_update(local,rx_status,clone_mgmt,
											new_ie_len + ((u8 *) mgmt->u.beacon.variable - (u8 *) mgmt),
											elems,channel,beacon,true,mgmt->bssid);
			if (!bss){
				atbm_printk_err("bss err\n");
				break;
			}
			bss->max_bssid_indicator = elem->data[0];
			bss->bssid_index = mbssid_index_ie[2];
			
			ieee80211_rx_bss_put(local, bss);
		}
	}
out:
	atbm_kfree(new_ie);
	atbm_kfree(profile);
	atbm_kfree(clone_mgmt);
}
#endif
struct ieee80211_bss *ieee80211_multibss_info_update(struct ieee80211_local *local,
			struct ieee80211_rx_status *rx_status,
			struct atbm_ieee80211_mgmt *mgmt,
			size_t len,
			struct ieee802_atbm_11_elems *elems,
			struct ieee80211_channel *channel,
			bool beacon)
{
	struct ieee80211_bss *transbss = NULL;	
	transbss = ieee80211_bss_info_update(local,rx_status,mgmt,len,elems,channel,beacon,false,mgmt->bssid);

	if(transbss == NULL)
		goto exit;
#ifndef CONFIG_CFG880211_SUPPORT_HE
	/*
	*check support multi bssid
	*/
//	atbm_printk_err("multibssid[%p][%d],he_cap[%p][%d]\n",elems->multibssid,elems->multibssid_len,elems->he_cap,elems->he_cap_len);
	if((elems->multibssid == NULL) || (elems->multibssid_len == 0)){
		goto exit;
	}
	/*
	*chech support he cap
	*/
	if((elems->he_cap == NULL) || (elems->he_cap_len == 0)){
		goto exit;
	}
	ieee80211_parse_mbssid_data(local,rx_status,mgmt,len,elems,channel,beacon);
#endif	
exit:
	return transbss;
}

bool  ieee80211_scan_internal_req_results(struct ieee80211_local *local,struct atbm_internal_scan_results_req *req)
{
	struct hlist_head *hlist;
	struct hlist_node *node;
	struct hlist_node *node_temp;
	struct atbm_internal_scan_sta_node *sta_node;
	struct ieee80211_internal_scan_sta sta;
	int hash_index = 0;
	bool ret = true;

	spin_lock_bh(&local->internal_scan_list_lock);
	for(hash_index = 0;hash_index<ATBM_COMMON_HASHENTRIES;hash_index++){
		hlist = &local->internal_scan_list[hash_index];
		hlist_for_each_safe(node,node_temp,hlist){
			
			sta_node = hlist_entry(node,struct atbm_internal_scan_sta_node,hnode);
			
			if(req->flush == true){
				local->internal_scan_n_results--;
				hlist_del(&sta_node->hnode);
			}
			
			memcpy(&sta,&sta_node->sta,sizeof(struct ieee80211_internal_scan_sta));
			spin_unlock_bh(&local->internal_scan_list_lock);
			if(ret == true){
				if(req->result_handle)
					ret = req->result_handle(&local->hw,req,&sta);
			}
			spin_lock_bh(&local->internal_scan_list_lock);
			
			if(req->flush == true){
				if(sta_node->sta.ie){
					atbm_kfree(sta_node->sta.ie);
					sta_node->sta.ie = NULL;
					sta_node->sta.ie_len = 0;
				}
				atbm_kfree(sta_node);
			}
		}
	}
	spin_unlock_bh(&local->internal_scan_list_lock);

	return ret;
}
static void  ieee80211_scan_internal_list_flush(struct ieee80211_local *local)
{
	struct hlist_head *hlist;
	struct hlist_node *node;
	struct hlist_node *node_temp;
	struct atbm_internal_scan_sta_node *sta_node;
	int hash_index = 0;

	spin_lock_bh(&local->internal_scan_list_lock);
	for(hash_index = 0;hash_index<ATBM_COMMON_HASHENTRIES;hash_index++){
		hlist = &local->internal_scan_list[hash_index];
		hlist_for_each_safe(node,node_temp,hlist){
			sta_node = hlist_entry(node,struct atbm_internal_scan_sta_node,hnode);
			local->internal_scan_n_results--;
			hlist_del(&sta_node->hnode);
			if(sta_node->sta.ie){
				atbm_kfree(sta_node->sta.ie);
				sta_node->sta.ie = NULL;
				sta_node->sta.ie_len = 0;
			}
			atbm_kfree(sta_node);
		}
	}
	spin_unlock_bh(&local->internal_scan_list_lock);
}

void ieee80211_scan_internal_deinit(struct ieee80211_local *local)
{
	u8 *ie = NULL;
	
	ieee80211_scan_internal_list_flush(local);

	mutex_lock(&local->mtx);
	
	ie = rcu_dereference(local->internal_scan_ie);
	rcu_assign_pointer(local->internal_scan_ie,NULL);
	local->internal_scan_ie_len = 0;
	synchronize_rcu();

	if(ie)
		atbm_kfree(ie);
	mutex_unlock(&local->mtx);
}

void ieee80211_scan_internal_int(struct ieee80211_local *local)
{
	/*****internal scan init **********/
	spin_lock_init(&local->internal_scan_list_lock);
	init_waitqueue_head(&local->internal_scan_wq);
	atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__IDLE);
	spin_lock_bh(&local->internal_scan_list_lock);
	atbm_common_hash_list_init(local->internal_scan_list,ATBM_COMMON_HASHENTRIES);
	spin_unlock_bh(&local->internal_scan_list_lock);
}
static void ieee80211_scan_rx_internal_update(struct ieee80211_local *local,
															 struct ieee80211_internal_scan_result *result)
{
	int hash_index = 0;
	struct hlist_head *hlist;
	struct hlist_node *node;
	struct atbm_internal_scan_sta_node *sta_node;
	struct atbm_internal_scan_sta_node *sta_node_target = NULL;
	
	atbm_printk_debug("%s:ssid[%s],mac[%pM],channel[%d],signal[%d],beacon[%d]\n",__func__,result->sta.ssid,result->sta.bssid,result->sta.channel,result->sta.signal,result->sta.beacon);
	spin_lock_bh(&local->internal_scan_list_lock);
	/*
	*find target sta from hash list
	*/
	if(result->sta.ssid_len)
		hash_index = atbm_hash_index(result->sta.ssid,result->sta.ssid_len,ATBM_COMMON_HASHBITS);
	else
		hash_index = 0;

	hlist = &local->internal_scan_list[hash_index];

	hlist_for_each(node,hlist){
		sta_node = hlist_entry(node,struct atbm_internal_scan_sta_node,hnode);
		if ((result->sta.ssid_len == sta_node->sta.ssid_len)&&(!memcmp(result->sta.bssid,sta_node->sta.bssid,6))){
			/*
			*hidden ssid
			*/
			if((result->sta.ssid_len == 0) || (!memcmp(sta_node->sta.ssid,result->sta.ssid,sta_node->sta.ssid_len)))
				sta_node_target = sta_node;
			break;
		}
	}
	/*
	*insert new sta to hash list
	*/
	if(sta_node_target == NULL){
		sta_node_target = atbm_kzalloc(sizeof(struct atbm_internal_scan_sta_node),GFP_ATOMIC);

		if(sta_node_target == NULL){
			spin_unlock_bh(&local->internal_scan_list_lock);
			return;
		}
		local->internal_scan_n_results++;
		hlist_add_head(&sta_node_target->hnode,hlist);
	}else {
		
		if((result->sta.ie_len != sta_node_target->sta.ie_len)){
			if((result->sta.ie_len == 0)){

				/*
						recv null special ie,not fresh
				*/

				atbm_printk_debug("%s:ie(%s)\n",__func__,sta_node_target->sta.ie);
				spin_unlock_bh(&local->internal_scan_list_lock);
				return;	
			}
		}	
		
		/*
		* only save the new special ie so need free old special ie
		*/
		
		if(sta_node_target->sta.ie){
			atbm_kfree(sta_node_target->sta.ie);
			sta_node_target->sta.ie = NULL;
			sta_node_target->sta.ie_len = 0;
		}

	
			
		
	}
	/*
	*update sta infor
	*/
	BUG_ON(sta_node_target == NULL);
	memcpy(&sta_node_target->sta,&result->sta,sizeof(struct ieee80211_internal_scan_sta));
	sta_node_target->sta.ssid_len = result->sta.ssid_len;
	if(result->sta.ssid_len)
		memcpy(sta_node_target->sta.ssid,result->sta.ssid,result->sta.ssid_len);
	if(sta_node_target->sta.ie)
		atbm_printk_debug("%s:ie(%s)\n",__func__,sta_node_target->sta.ie);
	spin_unlock_bh(&local->internal_scan_list_lock);

}
bool ieee80211_scan_rx_internal_default(struct ieee80211_sub_if_data *sdata,
													   struct ieee80211_internal_scan_result *result,bool finish)
{
	struct ieee80211_local *local = sdata->local;

	if(finish == false){
		ieee80211_scan_rx_internal_update(local,result);
	}else {
	}

	return true;
}
void ieee80211_scan_cca_notify(struct ieee80211_hw *hw,struct ieee80211_internal_scan_notity *notify)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_scan_req_wrap *req_wrap = &local->scan_req_wrap;
	struct cfg80211_scan_request *req = req_wrap->req;
	u8 index;
	u8 len = notify->cca.val_len;
	u8* cca_val = notify->cca.val;
	u8* radar_exist = notify->radar.val;
#ifdef CONFIG_ATBM_SUPPORT_ACS
	s8* noise = notify->noise.val;
#endif
	/*
	*cca only can run in internal scan mode
	*/
	atbm_printk_debug("%s\n",__func__);
#ifndef CONFIG_ATBM_SUPPORT_ACS
	WARN_ON(test_bit(SCAN_INTERNAL_SCANNING, &local->scanning) == 0);
#endif
	WARN_ON((req_wrap->flags & IEEE80211_SCAN_REQ_CCA) == 0);

	if(req == NULL){
		WARN_ON(1);
		return;
	}

	if(len > IEEE80211_ATBM_MAX_SCAN_CHANNEL_INDEX){
		WARN_ON(1);
		return;
	}

#ifdef CONFIG_ATBM_SUPPORT_ACS
	/*
	 * bug修复说明（对应 doc/develop分支问题Review.md 2026-01~02 第5条）：
	 * commit 49cbbdc6（2026-02-05，新增ACS功能支持）里 acs_survey_info->count
	 * 只在下面的循环里自增，从没有清零过。本函数每次完整扫描完成都会被
	 * 调用一次，代表一次全新的 CCA/ACS 快照；如果不清零，多次扫描的
	 * count 会一直叠加，且如果新一轮扫描的信道数比上一轮少，freq[]/
	 * time_busy[]/noise[]/channels[] 里旧信道的数据会残留，被
	 * ieee80211_update_survey_info() 当成"仍然有效"的条目返回给上层，
	 * 造成 ACS 结果新旧数据混杂。这里在填充前先把整个 acs_survey_info
	 * 清零，保证每次都是当次扫描的干净快照。
	 */
	if (local->acs_survey_info)
		memset(local->acs_survey_info, 0, sizeof(*local->acs_survey_info));
#endif

	for(index = 0;index<req->n_channels;index++){
		/*
		 * bug修复说明：cca_val/radar_exist/noise 分别指向
		 * wsm_scan_complete_indication() 里 arg.busy_ratio/
		 * arg.radar_exist/arg.noise_dbm，这三个数组的真实大小都是
		 * len（等于 sizeof(arg.busy_ratio)==14），不是
		 * IEEE80211_ATBM_MAX_SCAN_CHANNEL_INDEX。原来的判断是
		 * `index>len`，当 len==14 时 index==14 仍会被判为"未越界"，
		 * 从而读到 cca_val[14]/radar_exist[14]/noise[14]，越过数组
		 * 尾部 1 个字节，读到相邻栈内存。改成 `index>=len` 修复该
		 * off-by-one 越界读。
		 */
		if(index>=len){
			WARN_ON(1);
			break;
		}
		req_wrap->cca_val[channel_hw_value(req->channels[index])-1] = cca_val[index];
		req_wrap->radar_exist[channel_hw_value(req->channels[index])-1] = radar_exist[index];
		atbm_printk_debug("Chan[%d] radar[%d]\n", channel_hw_value(req->channels[index]), radar_exist[index]);
#ifdef CONFIG_ATBM_SUPPORT_ACS
		if (local->acs_survey_info) {
			/*
			 * bug修复说明：这里原来是先对 time_busy[index] 做
			 * `|= BIT(...)` 标记"该字段已填充"，但紧接着下一行又把
			 * time_busy[index] 整体赋值成 cca_val[index]，把刚设的
			 * 标志位直接覆盖掉，等于这行 `|=` 是死代码，而结构体里
			 * 真正用来记录"哪些字段已填充"的 filled[] 数组反而没人写。
			 * 改成写到 filled[index] 里，语义上和 struct
			 * ieee80211_acs_survey 里 filled[]/time_busy[] 两个
			 * 字段的分工保持一致。
			 */
#if LINUX_VERSION_IS_GEQ_OR_CPTCFG(3,5,0)			
			local->acs_survey_info->filled[index] |= BIT(NL80211_SURVEY_INFO_TIME_BUSY);
#else
			local->acs_survey_info->filled[index] |= BIT(NL80211_SURVEY_INFO_CHANNEL_TIME_BUSY);

#endif
			local->acs_survey_info->freq[index] = req->channels[index]->center_freq;
			local->acs_survey_info->time_busy[index] = cca_val[index];
			local->acs_survey_info->noise[index] = noise[index];
			memcpy(&local->acs_survey_info->channels[index], req->channels[index], sizeof(struct ieee80211_channel));
			local->acs_survey_info->count++;
			atbm_printk_debug("idx[%d]:freq(%d) busy(%d) freq(%d), noise(%d)\n", index, local->acs_survey_info->freq[index], local->acs_survey_info->time_busy[index],
				local->acs_survey_info->channels[index].center_freq, local->acs_survey_info->noise[index]);
		}
#endif /* CONFIG_ATBM_SUPPORT_ACS */
	}
}
void ieee80211_scan_cca_val_put(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_scan_req_wrap *req_wrap = &local->scan_req_wrap;

	memset(req_wrap->cca_val,0,IEEE80211_ATBM_MAX_SCAN_CHANNEL_INDEX);
}

u8* ieee80211_scan_cca_val_get(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_scan_req_wrap *req_wrap = &local->scan_req_wrap;


	return req_wrap->cca_val;
}

void ieee80211_scan_radar_detected_put(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_scan_req_wrap *req_wrap = &local->scan_req_wrap;

	memset(req_wrap->radar_exist,0,IEEE80211_ATBM_MAX_SCAN_CHANNEL_INDEX);
}

u8* ieee80211_scan_radar_detected_get(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_scan_req_wrap *req_wrap = &local->scan_req_wrap;


	return req_wrap->radar_exist;
}

/*
#define ATBM_RSN_CIPHER_SUITE_NONE 					0x000fac00
#define ATBM_RSN_CIPHER_SUITE_WEP40					0x000fac01
#define ATBM_RSN_CIPHER_SUITE_TKIP 					0x000fac02
#define ATBM_RSN_CIPHER_SUITE_CCMP 					0x000fac04
#define ATBM_RSN_CIPHER_SUITE_WEP104 				0x000fac05
#define ATBM_RSN_CIPHER_SUITE_AES_128_CMAC 			0x000fac06
#define ATBM_RSN_CIPHER_SUITE_NO_GROUP_ADDRESSED 	0x000fac07
#define ATBM_RSN_CIPHER_SUITE_GCMP 					0x000fac08

struct atbm_wpa_ie_data {
	int proto;
	int pairwise_cipher; 
	int group_cipher;
	int key_mgmt;
	int wpa_capabilities;
	int rsn_capabilities;
	size_t num_pmkid;
	const u8 *pmkid;
	int mgmt_group_cipher;
};


*/
#define RSN_SELECTOR_GET(s) ATBM_WPA_GET_BE32((const u8 *)s) 

static int get_selector_to_bitfield(const u8 *s)
{
	
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_NONE)
		return ATBM_WPA_CIPHER_NONE;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_WEP40)
		return ATBM_WPA_CIPHER_WEP40;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_TKIP)
		return ATBM_WPA_CIPHER_TKIP;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_CCMP)
		return ATBM_WPA_CIPHER_CCMP;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_WEP104)
		return ATBM_WPA_CIPHER_WEP104;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_AES_128_CMAC)
		return ATBM_WPA_CIPHER_AES_128_CMAC;
	if (ATBM_WPA_GET_BE32(s) == ATBM_RSN_CIPHER_SUITE_GCMP)
		return ATBM_WPA_CIPHER_GCMP;
	return 0;
}

static int get_rsn_key_mgmt_to_bitfield(const u8 *s)
{
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_UNSPEC_802_1X)
		return ATBM_WPA_KEY_MGMT_IEEE8021X;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_PSK_OVER_802_1X)
		return ATBM_WPA_KEY_MGMT_PSK;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_FT_802_1X)
		return ATBM_WPA_KEY_MGMT_FT_IEEE8021X;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_FT_PSK)
		return ATBM_WPA_KEY_MGMT_FT_PSK;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_802_1X_SHA256)
		return ATBM_WPA_KEY_MGMT_IEEE8021X_SHA256;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_PSK_SHA256)
		return ATBM_WPA_KEY_MGMT_PSK_SHA256;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_SAE)
		return ATBM_WPA_KEY_MGMT_SAE;
	if (RSN_SELECTOR_GET(s) == ATBM_RSN_AUTH_KEY_MGMT_FT_SAE)
		return ATBM_WPA_KEY_MGMT_FT_SAE;
	return 0;

}

int get_ap_encryption_algorithm(char *ie,int ie_len, u32 *encry_info,enum ieee80211_enc_type enc_type)
{
	char *pos = NULL;
	int encry_type_count = 0,alg_i = 0;
	int left = 0;
	int encry_flag = 0;
	int rsn_authkey_mgmt = 0;
	int rsn_pairkey_mgmt = 0;

	switch(enc_type){
		case IEEE80211_ENC_OPEN:{
			encry_flag |= 1;
			}break;
		case IEEE80211_ENC_WPA:{
			/*get WPA encryption algorithm */
				//pos = ie;
				
				if(ie == NULL || ie_len <= 0){
					atbm_printk_scan("get_ap_encryption_algorithm : parameters err! %s,ie_len(%d) \n",ie == NULL?"ie is null":"",ie_len);
					return -1;
				}
				/* jump Version */
				pos = ie + 6;
				left = ie_len - 6;
				if(left >= 4){
					/*jump Multicast cipher OUI*/
					pos += 4;
					left -= 4;
				}else{
					atbm_printk_err("get_ap_encryption_algorithm : ie too short \n");
					break;
				}
				if(left >= 2){
				/* Number of Unicasts: */
					encry_type_count = ATBM_WPA_GET_LE16(pos);
					pos += 2;
					left -= 2;
					if ((encry_type_count == 0) || (left < encry_type_count * 4)) {
						atbm_printk_err("%s: ie count botch (pairwise), "
							   "count %u left %u", __func__, encry_type_count, left);
						break;
					}
					
					for(alg_i = 0;alg_i < encry_type_count ; alg_i++){
						if(left < 0){
							atbm_printk_err("%s ,out of range IEEE80211_ENC_WPA\n",__func__);
							break;
						}
						encry_flag |= get_selector_to_bitfield(pos);
						pos += 4;
						left -= 4;
					}
				}else{
					atbm_printk_err("get_ap_encryption_algorithm : ie too short \n");
				}
			}break;
		case IEEE80211_ENC_WPA2:{
			/*get WPA2 encryption algorithm */
			
			if(ie == NULL || ie_len <= 0){
				atbm_printk_scan("get_ap_encryption_algorithm IEEE80211_ENC_WPA2: parameters err! %s,ie_len(%d) \n",ie == NULL?"ie is null":"",ie_len);
				return -1;
			}
				/* jump Version */
				pos = ie + 2;
				left = ie_len - 2;
				if(left >= 4){
				/*jump	Group Cipher OUI / Group Cipher Type*/
					pos +=  4;
					left -=  4;
				}else{
					atbm_printk_err("get_ap_encryption_algorithm IEEE80211_ENC_WPA2 : ie too short \n");
					break;
				}

				if(left >= 2){
					/*Pairwise Cipher Count*/
					encry_type_count = ATBM_WPA_GET_LE16(pos);
					atbm_printk_debug("pair key = %d \n",encry_type_count);
					pos += 2;
					left -= 2;
					for(alg_i = 0;alg_i < encry_type_count ; alg_i++ ){
						if(left < 4){
							atbm_printk_err("%s IEEE80211_ENC_WPA2,out of range IEEE80211_ENC_WPA2\n",__func__);
							//return -1;
							break;
						}
						
						rsn_pairkey_mgmt |= get_selector_to_bitfield(pos);
						pos += 4;
						left -= 4;
					}
					encry_type_count = ATBM_WPA_GET_LE16(pos);
					atbm_printk_debug("pair key = %d \n",encry_type_count);
					pos += 2;
					left -= 2;
					for(alg_i = 0;alg_i < encry_type_count ; alg_i++ ){
						if(left < 4){
							atbm_printk_err("%s IEEE80211_ENC_WPA2,out of range IEEE80211_ENC_WPA2\n",__func__);
							//return -1;
							break;
						}
						
						rsn_authkey_mgmt |= get_rsn_key_mgmt_to_bitfield(pos);
						pos += 4;
						left -= 4;
					}
					encry_flag = (rsn_pairkey_mgmt | (rsn_authkey_mgmt<<16));
					atbm_printk_debug("encry_flag= %x \n",encry_flag);
				}
				

			}break;
		case IEEE80211_ENC_WEP:{
				encry_flag |= (1<<1);
				encry_flag |= (1<<2);
			}break;
		default:
			break;
	}


	*encry_info |= encry_flag ;
	return 0;
}

static ieee80211_rx_result 
ieee80211_scan_rx_internal_sta_info(struct ieee80211_sub_if_data *sdata, struct sk_buff *skb)
{
	struct ieee80211_rx_status *rx_status = IEEE80211_SKB_RXCB(skb);
	struct atbm_ieee80211_mgmt *mgmt;
	u8 *elements;
	size_t baselen;
	int freq;
	__le16 fc;
	bool presp, beacon = false;
	struct ieee802_atbm_11_elems elems;
	bool (*func)(struct ieee80211_sub_if_data *sdata,void *fs_data,struct ieee80211_internal_scan_result *result,bool finish);
	void *scan_data;
	ieee80211_rx_result handle = RX_QUEUED;
	struct ieee80211_internal_scan_result scan_info;
	
	rcu_read_lock();
	
	memset(&scan_info,0,sizeof(struct ieee80211_internal_scan_result));
	func = rcu_dereference(sdata->local->internal_scan.req.result_handle);
	scan_data = rcu_dereference(sdata->local->internal_scan.req.priv);
	
	if (skb->len < 2){
		handle = RX_DROP_UNUSABLE;
		goto err;
	}

	mgmt = (struct atbm_ieee80211_mgmt *) skb->data;
	fc = mgmt->frame_control;

	if (ieee80211_is_ctl(fc)){
		handle = RX_CONTINUE;
		goto err;
	}
	if (skb->len < 24){
		handle = RX_CONTINUE;
		goto err;
	}

	presp = ieee80211_is_probe_resp(fc);
	if (presp) {
		/* ignore ProbeResp to foreign address */
		if (memcmp(mgmt->da, sdata->vif.addr, ETH_ALEN)){
			handle = RX_DROP_MONITOR;
			goto err;
		}

		presp = true;
		elements = mgmt->u.probe_resp.variable;
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.probe_resp.variable);
	} else {
		beacon = ieee80211_is_beacon(fc);
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.beacon.variable);
		elements = mgmt->u.beacon.variable;
	}
	if (!presp && !beacon){
		handle = RX_CONTINUE;
		goto err;
	}
	if (baselen > skb->len){
		handle = RX_DROP_MONITOR;
		goto err;
	}
	if(sdata->local->internal_scan.req.n_macs){
		struct ieee80211_internal_mac *sta_mac;
		struct hlist_head *hlist;
		struct hlist_node *node;
		u8 hash_index = 0;
		bool found = false;

		hash_index = atbm_hash_index(mgmt->bssid,6,IEEE80211_INTERNAL_SCAN_HASHBITS);
		hlist = &sdata->local->internal_scan.mac_hash_list[hash_index];

		hlist_for_each(node,hlist){
			sta_mac = hlist_entry(node,struct ieee80211_internal_mac,hnode);
			if (!memcmp(sta_mac->mac, mgmt->bssid, 6)){
				found = true;
				break;
			}
		}
		if(found == false){
			atbm_printk_debug("%s,mac[%pM] not in list\n",__func__,mgmt->bssid);
			handle = RX_DROP_MONITOR;
			goto err;
		}
	}
	ieee802_11_parse_elems(elements, skb->len - baselen, false, &elems, mgmt->bssid, NULL);

	if (elems.ds_params && elems.ds_params_len == 1)
		freq = ieee80211_channel_to_frequency(elems.ds_params[0],
						      rx_status->band);
	else
		freq = rx_status->freq;
	scan_info.sta.beacon = beacon;
	if(elems.rsn && elems.rsn_len && elems.wpa && elems.wpa_len){
		scan_info.sta.enc_type = IEEE80211_ENC_WPA_WPA2;
		/*get WPA2 encryption algorithm */
		get_ap_encryption_algorithm(elems.rsn,elems.rsn_len,&elems.encry_info,IEEE80211_ENC_WPA2);
		/*get WPA encryption algorithm */
		get_ap_encryption_algorithm(elems.wpa,elems.wpa_len,&elems.encry_info,IEEE80211_ENC_WPA);
		
	}else if(elems.rsn && elems.rsn_len){
		scan_info.sta.enc_type = IEEE80211_ENC_WPA2;
		get_ap_encryption_algorithm(elems.rsn,elems.rsn_len,&elems.encry_info,IEEE80211_ENC_WPA2);
	}else if(elems.wpa && elems.wpa_len){
		scan_info.sta.enc_type = IEEE80211_ENC_WPA;
		get_ap_encryption_algorithm(elems.wpa,elems.wpa_len,&elems.encry_info,IEEE80211_ENC_WPA);
	}else if(((presp == true) && (mgmt->u.probe_resp.capab_info & ATBM_WLAN_CAPABILITY_PRIVACY)) ||
		    ((beacon == true)&& (mgmt->u.beacon.capab_info & ATBM_WLAN_CAPABILITY_PRIVACY))){
		scan_info.sta.enc_type = IEEE80211_ENC_WEP;
		get_ap_encryption_algorithm(elems.wpa,elems.wpa_len,&elems.encry_info,IEEE80211_ENC_WEP);
	}else {
		scan_info.sta.enc_type = IEEE80211_ENC_OPEN;
		get_ap_encryption_algorithm(elems.wpa,elems.wpa_len,&elems.encry_info,IEEE80211_ENC_OPEN);
	}
	
	scan_info.sta.ieee80211_enc_type_name = elems.encry_info;
	
	memcpy(scan_info.sta.bssid,mgmt->bssid,ETH_ALEN);
	scan_info.sta.ssid_len = elems.ssid_len;
	if(scan_info.sta.ssid_len > IEEE80211_MAX_SSID_LEN)
		scan_info.sta.ssid_len = IEEE80211_MAX_SSID_LEN;
	if(elems.ssid_len>0)
		memcpy(scan_info.sta.ssid,elems.ssid,elems.ssid_len > IEEE80211_MAX_SSID_LEN ? IEEE80211_MAX_SSID_LEN : elems.ssid_len);

	if(ieee80211_get_channel(sdata->local->hw.wiphy,freq))
		scan_info.sta.channel = channel_hw_value(ieee80211_get_channel(sdata->local->hw.wiphy,freq));
	else{
		atbm_printk_err("%s %d  freq = %d channel_ptr = NULL\n",__func__,__LINE__,freq);
		handle = RX_DROP_MONITOR;
		goto err;
	}
	scan_info.sta.signal = rx_status->signal;

	if(elems.atbm_special_len && elems.atbm_special){
		scan_info.sta.ie = atbm_kzalloc(elems.atbm_special_len,GFP_ATOMIC);

		if(scan_info.sta.ie == NULL){
			handle = RX_DROP_MONITOR;
			goto err;
		}
		memcpy(scan_info.sta.ie,elems.atbm_special,elems.atbm_special_len);
		scan_info.sta.ie_len = elems.atbm_special_len;
	}
	if(sdata->local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_CCA){
		struct ieee80211_channel *channel = ieee80211_get_channel(sdata->local->hw.wiphy,freq);

		if(channel == NULL){
			handle = RX_DROP_MONITOR;
			if(scan_info.sta.ie)
				atbm_kfree(scan_info.sta.ie);
			goto err;
		}	

		if(channel_in_cca(channel) == false){
			handle = RX_DROP_MONITOR;
			if(scan_info.sta.ie)
				atbm_kfree(scan_info.sta.ie);
			goto err;
		}
		scan_info.sta.cca = true;
	}
	if(func){
		if(func(sdata->local->scan_sdata,scan_data,&scan_info,false) == false){
			handle = RX_DROP_MONITOR;
			if(scan_info.sta.ie)
				atbm_kfree(scan_info.sta.ie);
			goto err;
		}
	}else if(sdata->local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_RESULTS_HANDLE){
			ieee80211_scan_rx_internal_default(sdata->local->scan_sdata,&scan_info,false);
	}else {
		if(scan_info.sta.ie)
			atbm_kfree(scan_info.sta.ie);
	}
	atbm_dev_kfree_skb(skb);
err:
	rcu_read_unlock();
	return handle;	
}

static ieee80211_rx_result 
ieee80211_scan_rx_internal_skb(struct ieee80211_sub_if_data *sdata, struct sk_buff *skb)
{
	struct atbm_ieee80211_mgmt *mgmt;
	ieee80211_rx_result handle = RX_QUEUED;
	bool (*func)(struct ieee80211_sub_if_data *sdata,void *fs_data,struct ieee80211_internal_scan_result *result,bool finish);
	void *scan_data;
	struct ieee80211_internal_scan_result scan_info;
	__le16 fc;
	
	rcu_read_lock();
	
	memset(&scan_info,0,sizeof(struct ieee80211_internal_scan_result));
	func = rcu_dereference(sdata->local->internal_scan.req.result_handle);
	scan_data = rcu_dereference(sdata->local->internal_scan.req.priv);
	
	if (skb->len < 2){
		handle = RX_DROP_UNUSABLE;
		goto err;
	}

	if(func==NULL){
		handle = RX_DROP_UNUSABLE;
		goto err;
	}

	mgmt = (struct atbm_ieee80211_mgmt *) skb->data;
	fc = mgmt->frame_control;

	if (ieee80211_is_ctl(fc)){
		handle = RX_CONTINUE;
		goto err;
	}
	if (skb->len < 24){
		handle = RX_CONTINUE;
		goto err;
	}

	if((!ieee80211_is_probe_resp(fc))&&(!ieee80211_is_beacon(fc))){
		handle = RX_CONTINUE;
		goto err;
	}

	if(sdata != sdata->local->scan_sdata){
		handle = RX_CONTINUE;
		goto err;
	}
	scan_info.sta.skb = skb;
	
	if(func(sdata->local->scan_sdata,scan_data,&scan_info,false) == false){
		handle = RX_CONTINUE;
		goto err;
	}	
err:
	atbm_printk_debug("%s:handle(%zu)\n",__func__,(size_t)handle);
	rcu_read_unlock();
	return handle;	
}
ieee80211_rx_result
ieee80211_scan_rx_internal(struct ieee80211_sub_if_data *sdata, struct sk_buff *skb)
{
	ieee80211_rx_result handle = RX_QUEUED;

	
	if(ieee80211_country_scan_results_limit(sdata->local,skb,NULL) < 0)
		return handle;
	if(sdata->local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_UPDATE_BSS){
		handle = ieee80211_scan_rx(sdata,skb);
	}else if(sdata->local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_RESULTS_SKB){	
		atbm_printk_debug("%s receive skb\n",__func__);
		handle = ieee80211_scan_rx_internal_skb(sdata,skb);
	}else{		
		atbm_printk_debug("%s receive stainfo\n",__func__);
		handle = ieee80211_scan_rx_internal_sta_info(sdata,skb);
	}
	return handle;	
}
ieee80211_rx_result
ieee80211_scan_rx(struct ieee80211_sub_if_data *sdata, struct sk_buff *skb)
{
	struct atbm_ieee80211_mgmt *mgmt;
	size_t baselen;
	__le16 fc;
	bool presp, beacon = false;
	
	if (skb->len < 2)
		return RX_DROP_UNUSABLE;

	mgmt = (struct atbm_ieee80211_mgmt *) skb->data;
	fc = mgmt->frame_control;

	if (ieee80211_is_ctl(fc))
		return RX_CONTINUE;

	if (skb->len < 24)
		return RX_CONTINUE;

	if(sdata->local->scan_sdata != sdata){
		return RX_CONTINUE;
	}
	presp = ieee80211_is_probe_resp(fc);
	if (presp) {
		/* ignore ProbeResp to foreign address */
		if (memcmp(mgmt->da, sdata->vif.addr, ETH_ALEN))
			return RX_DROP_MONITOR;

		presp = true;
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.probe_resp.variable);
	} else {
		beacon = ieee80211_is_beacon(fc);
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.beacon.variable);
	}
	if (!presp && !beacon)
		return RX_CONTINUE;

	if (baselen > skb->len)
		return RX_DROP_MONITOR;
    atbm_skb_queue_tail(&sdata->local->scan_rx,skb);

	return RX_QUEUED;
}
static u16  ieee80211_scan_oper_channel(struct ieee80211_local *local)
{
	u16  oper_channel = 0;
	struct ieee80211_channel_state *chan_state = ieee80211_get_channel_state(local, local->scan_sdata);

	switch (ieee80211_get_channel_mode(local, NULL)) {
	case CHAN_MODE_HOPPING:
	case CHAN_MODE_FIXED:
		oper_channel = channel_hw_value(chan_state->conf.channel);
		atbm_printk_debug("%s:current op channel[%d]\n",__func__,oper_channel);
		break;
	case CHAN_MODE_UNDEFINED:
		oper_channel = 0;
		break;
	}
	/*
	*p2p do not use that function
	*/
	if(local->scan_sdata->vif.p2p == true){
		oper_channel = 0;
	}
	/*
	*cca do not use that function
	*/
	if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_CCA){
		oper_channel = 0;
	}
	/*
	*nl80211 scan do not use that function
	*/
	if(test_bit(SCAN_CFG80211_SCANNING, &local->scanning)){
		oper_channel = 0;
	}

	if(oper_channel&&local->scan_sdata && !local->scan_sdata->u.mgd.associated){
#ifndef CONFIG_ATBM_STA_LISTEN
		oper_channel = 0;	
#else
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_NEED_LISTEN;
#endif
	}
	return oper_channel;
}
/* return false if no more work */
static bool ieee80211_prep_hw_scan(struct ieee80211_local *local)
{
	struct cfg80211_scan_request *req = local->scan_req;
	enum ieee80211_band band = IEEE80211_BAND_2GHZ;
	int i, ielen, n_chans,no_ir;
	u16  oper_channel = 0;
	struct ieee80211_scan_policy *policy;
	struct ieee80211_scan_policy_requset request;
	enum scan_policy_results results = SCAN_POLICY_RESULTS_OK;
	
	memset(&request,0,sizeof(struct ieee80211_scan_policy_requset));
	
	do {
		if(list_empty(&local->scan_policy)){
			atbm_printk_err("stop scan:policy empty \n");
			return false;
		}
		
		policy = list_first_entry(&local->scan_policy, struct ieee80211_scan_policy, list);

		request.sdata  = local->scan_sdata;
		request.action = SCAN_POLICY_ACTION_PREPARE_CHANNEL;
		request.policy = policy;
		/*
		*updata policy after cpu sync
		*/
		synchronize_rcu();
		
		local->policy = policy;
		ieee80211_scan_try_split(local);		
		oper_channel = ieee80211_scan_oper_channel(local);
		band = policy->band;
		n_chans = 0;
		no_ir = 0;
		i = local->scan_channel_idx;
	    atbm_printk_err("%s:scan index[%d][%d][%d],op_ch[%d],band[%d]\n",__func__,i,req->n_channels,channel_hw_value(req->channels[0]), oper_channel, band);
		for (; i < req->n_channels; i++) {
			/*
			*check band;
			*/
			if(req->channels[i]->band != band){
				continue;
			}
			
			if(n_chans && (oper_channel == channel_hw_value(req->channels[i]))){
				goto start_scan;
			}

			request.priv = req->channels[i];
			results = policy->func ? policy->func(&request) : SCAN_POLICY_RESULTS_OK;

			if(results == SCAN_POLICY_RESULTS_SKIP){
				continue;
			}
			
			if(n_chans == 0){
				no_ir = channel_is_no_ir(req->channels[i]);
			}else if(no_ir != channel_is_no_ir(req->channels[i])){
				atbm_printk_err("(%s):channel(%d)\n",__func__, channel_hw_value(req->channels[i]));
				goto start_scan;
			}

			local->hw_scan_req->channels[n_chans] = req->channels[i];
			n_chans++;
			local->scan_n_channels ++;
			local->scan_channel_idx = i+1;

			if(oper_channel == channel_hw_value(req->channels[i])){
				atbm_printk_debug("%s:only send probe\n",__func__);
				local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_ONLY_PROB;
				BUG_ON(n_chans != 1);
				goto start_scan;
			}
			
			if(n_chans >= local->scan_channel_space){
				goto start_scan;
			}
		}
		
		list_del(&policy->list);
		local->scan_channel_idx = 0;
		local->scan_n_channels  = 0;
	} while (!n_chans);
	
start_scan:
	
	local->hw_scan_req->n_channels = n_chans;
	atbm_printk_err("%s:n_chans(%d),space(%d),index(%d),scaned(%d)\n",__func__,n_chans,
		local->scan_channel_space,local->scan_channel_idx,local->scan_n_channels);
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 1, 0))
	ielen = ieee80211_build_preq_ies(local->scan_sdata, (u8 *)local->hw_scan_req->ie,
					 req->ie, req->ie_len, band,
					 req->rates[band], 0);
#else
	ielen = ieee80211_build_preq_ies(local->scan_sdata, (u8 *)local->hw_scan_req->ie,
					 req->ie, req->ie_len, band,
					 (u32)(~0), 0);

#endif
	local->hw_scan_req->ie_len = ielen;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 1, 0))
	local->hw_scan_req->no_cck = req->no_cck;
#endif
	
	return true;
}
#ifdef CONFIG_ATBM_SUPPORT_P2P
void ieee80211_run_pending_scan(struct ieee80211_local *local)
{
	lockdep_assert_held(&local->mtx);
	if ( local->scanning)
	{
		atbm_printk_scan("%s:scanning,so cannot active pennding scan\n",__func__);
		WARN_ON(1);
		return;
	}

	
	if(local->pending_scan_req&&local->pending_scan_sdata){
		BUG_ON(local->scan_req);
		local->scan_req = local->pending_scan_req;
		local->scan_sdata = local->pending_scan_sdata;
		local->pending_scan_req = NULL;
		local->pending_scan_sdata = NULL;
		ieee880211_start_pending_scan(local);
	}
}

#endif
static void ieee80211_internal_scan_completed(struct ieee80211_hw *hw,bool aborted)
{	
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_internal_scan_request *req = &local->internal_scan.req;
	u8 index = 0;
	bool (*func)(struct ieee80211_sub_if_data *sdata,void *fs_data,struct ieee80211_internal_scan_result *result,bool finish);
	void *scan_data;

	lockdep_assert_held(&local->mtx);
	
	func = rcu_dereference(local->internal_scan.req.result_handle);
	scan_data = rcu_dereference(local->internal_scan.req.priv);

	rcu_assign_pointer(local->internal_scan.req.result_handle,NULL);
	rcu_assign_pointer(local->internal_scan.req.priv,NULL);
	local->scanning = 0;
	synchronize_rcu();

	for(index = 0;index<req->n_macs;index++){
		hlist_del(&req->macs[index].hnode);
	}
	if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_CCA){
		for(index = 0;index<local->scan_req->n_channels;index++){
			channel_clear_cca(local->scan_req->channels[index]);
		}
	}
	req->channels = NULL;
	req->n_channels = 0;
	req->ies = NULL;
	req->ie_len = 0;
	req->macs = NULL;
	req->n_macs = 0;
	req->ssids = NULL;
	req->n_ssids = 0;
	req->req_flags = 0;
	
	if(func)
		func(local->scan_sdata,scan_data,NULL,true);
	else if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_RESULTS_HANDLE){
		WARN_ON(atomic_read(&local->internal_scan_status) != IEEE80211_INTERNAL_SCAN_STATUS__WAIT);
		if(aborted == true)
			atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__ABORT);
		else 
			atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__FINISHED);

		wake_up(&local->internal_scan_wq);
	}else {
		WARN_ON(1);
	}
	synchronize_rcu();
	atbm_kfree(local->scan_req);
}
static void __ieee80211_scan_notify_bss(struct ieee80211_local *local)
{
	struct sk_buff *skb;
	struct ieee802_atbm_11_elems elems;
	struct ieee80211_rx_status *rx_status;
	struct ieee80211_sub_if_data *sdata = local->scan_sdata;
	struct ieee80211_channel *channel;
	struct atbm_ieee80211_mgmt *mgmt;
	int freq;
	struct ieee80211_bss *bss;
	u8 *elements;
	size_t baselen;
	
	while ((skb = atbm_skb_dequeue(&local->scan_rx))){

		if(sdata == NULL){
			goto next;
		}
		mgmt = (struct atbm_ieee80211_mgmt *)skb->data;
		rx_status = IEEE80211_SKB_RXCB(skb);
		memset(&elems,0,sizeof(struct ieee802_atbm_11_elems));
		
		if (ieee80211_is_probe_resp(mgmt->frame_control)) {
			elements = mgmt->u.probe_resp.variable;
			baselen = offsetof(struct atbm_ieee80211_mgmt, u.probe_resp.variable);
		} else {
			baselen = offsetof(struct atbm_ieee80211_mgmt, u.beacon.variable);
			elements = mgmt->u.beacon.variable;
		}

        ieee802_11_parse_elems(elements, skb->len - baselen, false, &elems, mgmt->bssid, NULL);

		if (elems.ds_params && elems.ds_params_len == 1)
			freq = ieee80211_channel_to_frequency(elems.ds_params[0],
								  rx_status->band);
		else
			freq = rx_status->freq;

		channel = ieee80211_get_channel(sdata->local->hw.wiphy, freq);

		if (!channel || channel->flags & IEEE80211_CHAN_DISABLED)
			return;

		bss = ieee80211_multibss_info_update(sdata->local, rx_status,
						mgmt, skb->len, &elems,
						channel,ieee80211_is_beacon(mgmt->frame_control));
		if (bss)
			ieee80211_rx_bss_put(sdata->local, bss);
		
#ifdef CONFIG_ATBM_SLOW_DOWN_SIGNAL
		{
			struct cfg80211_bss *tmp_cbss;
			const u8 *ssidie;
			
			ssidie = cfg80211_find_ie(WLAN_EID_SSID,elements,baselen);
			tmp_cbss = ieee80211_atbm_get_bss(sdata->local->hw.wiphy,channel,mgmt->bssid,ssidie+2,ssidie[1],0,0);
			if(tmp_cbss)
			{
				//atbm_printk_always("mgmt->bssid =%pM,ori = %d,before = %d \n",mgmt->bssid,tmp_cbss->signal/100,rx_status->signal);
				if((tmp_cbss->signal/100 - rx_status->signal)> 10){
					rx_status->signal = tmp_cbss->signal/100 - (tmp_cbss->signal/100 - rx_status->signal)/4;
					//atbm_printk_always("mgmt->bssid =%pM,after = %d \n",mgmt->bssid,rx_status->signal);
				}
				ieee80211_atbm_put_bss(sdata->local->hw.wiphy,tmp_cbss);
			}
		}
#endif
next:
		atbm_dev_kfree_skb(skb);
	}
}
static void __ieee80211_scan_completed(struct ieee80211_hw *hw, bool aborted,
				       bool was_hw_scan)
{
	struct ieee80211_local *local = hw_to_local(hw);

	lockdep_assert_held(&local->mtx);

	/*
	 * It's ok to abort a not-yet-running scan (that
	 * we have one at all will be verified by checking
	 * local->scan_req next), but not to complete it
	 * successfully.
	 */
	if (WARN_ON(!local->scanning && !aborted))
		aborted = true;

	if (WARN_ON(!local->scan_req))
		return;
	/*
	*disable filter
	*/
	if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_ONLY_PROB){
		local->scan_sdata->req_filt_flags &= ~(FIF_OTHER_BSS);
		local->scan_sdata->flags &= ~(IEEE80211_SDATA_ALLMULTI);
		local->scan_req_wrap.flags &= ~IEEE80211_SCAN_REQ_ONLY_PROB;
		if(!(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_NEED_LISTEN))
			ieee80211_configure_filter(local->scan_sdata);
		else {
#ifdef CONFIG_ATBM_STA_LISTEN
			local->scan_req_wrap.flags &= ~IEEE80211_SCAN_REQ_NEED_LISTEN;
			local->ops->sta_stop_listen(&local->hw,&local->scan_sdata->vif);
			atbm_printk_debug("%s:exit listen\n",__func__);
#endif
		}
	}
	if (was_hw_scan && !aborted && ieee80211_prep_hw_scan(local)) {
		int rc = ieee80211_drv_hw_scan(local, local->scan_sdata, &local->scan_req_wrap);
		if (rc == 0){
			atbm_printk_scan( "%s:%d\n",__func__,__LINE__);
			return;
		}
	}
    __ieee80211_scan_notify_bss(local);
	atbm_kfree(local->hw_scan_req);
	local->hw_scan_req = NULL;	
	local->scan_req_wrap.req = NULL;
	if (local->scan_req != local->int_scan_req){
		if(test_bit(SCAN_INTERNAL_SCANNING, &local->scanning)){
			ieee80211_internal_scan_completed(hw,aborted);
		}else 
			atbm_notify_scan_done(local,local->scan_req, aborted);
	}
	local->scan_req_wrap.flags = 0;
	local->scan_req = NULL;
	local->scan_sdata = NULL;

	local->scanning = 0;
	local->scan_channel = NULL;
	local->scan_channel_space = 0;
	local->scan_channel_idx = 0;
	local->scan_channel_space = 0;
	local->scan_n_channels = 0;
	ieee80211_hw_config(local, IEEE80211_CONF_CHANGE_CHANNEL);

	ieee80211_recalc_idle(local);

	ieee80211_mlme_notify_scan_completed(local);
#ifdef CONFIG_ATBM_SUPPORT_IBSS
	ieee80211_ibss_notify_scan_completed(local);
#endif
#ifndef CONFIG_MAC80211_ATBM_MESH
	ieee80211_mesh_notify_scan_completed(local);
#endif
#ifdef CONFIG_ATBM_SUPPORT_P2P
	ieee80211_start_next_roc(local);
#endif
#ifdef CONFIG_ATBM_SUPPORT_CSA
	ieee80211_chan_start_pending_csa(local);
#endif
	ieee80211_queue_work(&local->hw, &local->work_work);
    atbm_printk_scan("%s:completed\n",__func__);
}
#ifdef ATBM_USE_FASTLINK
void ieee80211_atbm_scan_cancel(struct ieee80211_hw *hw)
{
   struct ieee80211_local *local = hw_to_local(hw);

  

   set_bit(SCAN_CANCEL, &local->scanning);

   ieee80211_queue_delayed_work(&local->hw, &local->scan_work,0);
}
#endif
void ieee80211_scan_completed(struct ieee80211_hw *hw, bool aborted)
{
	struct ieee80211_local *local = hw_to_local(hw);

	trace_api_scan_completed(local, aborted);

	set_bit(SCAN_COMPLETED, &local->scanning);
	if (aborted)
		set_bit(SCAN_ABORTED, &local->scanning);
	ieee80211_queue_delayed_work(&local->hw, &local->scan_work, msecs_to_jiffies(local->scan_idle_time));
}
//EXPORT_SYMBOL(ieee80211_scan_completed);

int __ieee80211_start_scan(struct ieee80211_sub_if_data *sdata,
				  struct cfg80211_scan_request *req)
{
	struct ieee80211_local *local = sdata->local;
	int rc;

	lockdep_assert_held(&local->mtx);

	if (local->scan_req){
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		return -EBUSY;
	}
	if(ieee80211_check_country_limit_scan_chan(local,req) < 0){
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		return -EBUSY;
	}

#ifdef CONFIG_ATBM_SUPPORT_P2P
	if (!list_empty(&local->roc_list)){
		/*
		*android 5.0 we can not return err, because the p2p function can not 
		*reset the p2p station mechine.
		*/

		if((local->pending_scan_req != NULL ) || (local->pending_scan_sdata != NULL))
		{
			atbm_printk_scan("%s:only can pending one scan request\n",__func__);
			return -EBUSY;
		}
		else
		{
			local->pending_scan_req = req;
			local->pending_scan_sdata = sdata;
			atbm_printk_scan( "%s:%d: offch runing ,so delay scanning\n",__func__,__LINE__);
		}
		return 0;
	}
#endif
#ifdef CONFIG_ATBM_SUPPORT_CSA
	if (ieee80211_csa_busy(local)){
		local->scan_req = req;
		local->scan_sdata = sdata;
		local->pending_scan_start_time = jiffies;
		atbm_printk_scan("%s(%s):csa running,pend scan\n",__func__,sdata->name);
		return 0;
	}
#endif
	if (ieee80211_work_busy(local)) {
		/* wait for the work to finish/time out */
		local->scan_req = req;
		local->scan_sdata = sdata;
		local->pending_scan_start_time = jiffies;
		atbm_printk_scan("%s(%s):work_list is not empty,pend scan\n",__func__,sdata->name);
		return 0;
	}
	memset(&local->scan_info,0,sizeof(struct cfg80211_scan_info));
	if (local->ops->hw_scan) {
		u8 *ies;

		local->hw_scan_req = atbm_kmalloc(
				sizeof(*local->hw_scan_req) +
				req->n_channels * sizeof(req->channels[0]) +
				2 + IEEE80211_MAX_SSID_LEN + local->scan_ies_len +
				req->ie_len, GFP_KERNEL);
		if (!local->hw_scan_req)
			return -ENOMEM;
		local->hw_scan_ies_bufsize = local->scan_ies_len + req->ie_len;

		local->hw_scan_req->ssids = req->ssids;
		local->hw_scan_req->n_ssids = req->n_ssids;
		ies = (u8 *)local->hw_scan_req +
			sizeof(*local->hw_scan_req) +
			req->n_channels * sizeof(req->channels[0]);
		local->hw_scan_req->ie = ies;

		local->hw_scan_band = 0;

		/*
		 * After allocating local->hw_scan_req, we must
		 * go through until ieee80211_prep_hw_scan(), so
		 * anything that might be changed here and leave
		 * this function early must not go after this
		 * allocation.
		 */
	}

	local->scan_req = req;
	local->scan_sdata = sdata;
	local->scan_n_channels = 0;
	local->scan_channel_idx = 0;
	local->scan_channel_space = req->n_channels;
	local->scan_idle_time = 0;
	
	if (local->ops->hw_scan)
		__set_bit(SCAN_HW_SCANNING, &local->scanning);
	else
		__set_bit(SCAN_SW_SCANNING, &local->scanning);
	/*
	*cfg80211 triger scan
	*/
	__set_bit(SCAN_CFG80211_SCANNING, &local->scanning);
	
	ieee80211_recalc_idle(local);
	
#ifdef CONFIG_ATBM_SUPPORT_ACS
	if (sdata->vif.type == NL80211_IFTYPE_AP || sdata->vif.type == NL80211_IFTYPE_AP_VLAN) {
		local->scan_req_wrap.flags = IEEE80211_SCAN_REQ_NEED_LISTEN | IEEE80211_SCAN_REQ_CCA;
	} else
#endif
		local->scan_req_wrap.flags = 0;
	
	if (ieee80211_scan_policy_prepare(sdata) == true) {
		WARN_ON(!ieee80211_prep_hw_scan(local));
		if(sdata->last_scan_ie_len < local->hw_scan_req->ie_len){
			if(sdata->last_scan_ie){
				atbm_kfree(sdata->last_scan_ie);
				sdata->last_scan_ie = NULL;
			}
			sdata->last_scan_ie = atbm_kmalloc(local->hw_scan_req->ie_len,GFP_KERNEL);
			WARN_ON(sdata->last_scan_ie == NULL);
		}
		if(sdata->last_scan_ie&&local->hw_scan_req->ie){
			memcpy(sdata->last_scan_ie,local->hw_scan_req->ie,local->hw_scan_req->ie_len);
			sdata->last_scan_ie_len = local->hw_scan_req->ie_len;
		}
		local->scan_req_wrap.req = local->hw_scan_req;
		rc = ieee80211_drv_hw_scan(local, sdata, &local->scan_req_wrap);
	} else {
		atbm_printk_err("[%s] prepare scan policy err\n",sdata->name);
		rc = -1;
	}
	if (rc) {
		atbm_kfree(local->hw_scan_req);
		local->hw_scan_req = NULL;
		local->scanning = 0;

		ieee80211_recalc_idle(local);

		local->scan_req = NULL;
		local->scan_sdata = NULL;
	}

	return rc;
}
void ieee80211_scan_work(struct atbm_work_struct *work)
{
	struct ieee80211_local *local =
		container_of(work, struct ieee80211_local, scan_work.work);
	struct ieee80211_sub_if_data *sdata;
	bool aborted, hw_scan;

	mutex_lock(&local->mtx);

	sdata = local->scan_sdata;

	if (test_and_clear_bit(SCAN_COMPLETED, &local->scanning)) {
		aborted = test_and_clear_bit(SCAN_ABORTED, &local->scanning);
		goto out_complete;
	}
#ifdef ATBM_USE_FASTLINK
	if (test_and_clear_bit(SCAN_CANCEL, &local->scanning)) {
		__ieee80211_scan_cancel(local);
		atbm_printk_err("ieee80211_scan_work:SCAN_CANSEL \n");
		mutex_unlock(&local->mtx);
		return;
	}
#endif
	if (!sdata || !local->scan_req)
		goto out;

	if (local->scan_req && !local->scanning) {
		struct cfg80211_scan_request *req = local->scan_req;
		int rc;

		local->scan_req = NULL;
		local->scan_sdata = NULL;
		atbm_printk_scan( "%s:[%s] start pending scan\n",__func__,sdata->name);
		rc = __ieee80211_start_scan(sdata, req);
		if (rc) {
			/* need to complete scan in cfg80211 */
			local->scan_req = req;
			aborted = true;
			goto out_complete;
		} else
			goto out;
	}
	if(test_bit(SCAN_HW_SCANNING,&local->scanning)){
		atbm_printk_scan( "%s:[%s]: hw scan running\n",__func__,sdata->name);
		goto out;
	}
	/*
	 * Avoid re-scheduling when the sdata is going away.
	 */
	if (!ieee80211_sdata_running(sdata)) {
		aborted = true;
		goto out_complete;
	}
	
	goto out;

out_complete:
	hw_scan = test_bit(SCAN_HW_SCANNING, &local->scanning);
	__ieee80211_scan_completed(&local->hw, aborted, hw_scan);
out:
	mutex_unlock(&local->mtx);
}

int ieee80211_request_scan(struct ieee80211_sub_if_data *sdata,
			   struct cfg80211_scan_request *req)
{
	int res;

	mutex_lock(&sdata->local->mtx);
	res = __ieee80211_start_scan(sdata, req);
	mutex_unlock(&sdata->local->mtx);

	return res;
}
void ieee880211_start_pending_scan(struct ieee80211_local *local)
{
	struct cfg80211_scan_request *scan_req = local->scan_req;
	struct ieee80211_sub_if_data *scan_sdata = local->scan_sdata;
	
	if(scan_req == NULL || scan_sdata == NULL){
		return ;
	}

	if(local->scanning){
		atbm_printk_err("[scan runing,start pending?]\n");
		return;
	}
	
	local->scan_req   = NULL;
	local->scan_sdata = NULL;
	
	if(ieee80211_sdata_running(scan_sdata) == 0){
		goto done;
	}
	
	if(__ieee80211_start_scan(scan_sdata,scan_req)){
		goto done;
	}

	return;
done:
	atbm_printk_err("[%s]: force scan done\n",__func__);
	atbm_notify_scan_done(local,scan_req, false);
	local->scanning = 0;
	local->scan_req = NULL;
	local->scan_sdata = NULL;
	return;
}
bool ieee80211_internal_scan_triger(struct ieee80211_sub_if_data *sdata,struct cfg80211_scan_request *req)
{
	struct ieee80211_local *local = sdata->local;
	int rc;
	u8 *ies;
	int i = 0;
	//int ret = 0;
	
	if(ieee80211_check_country_limit_scan_chan(local,req) < 0){
		atbm_printk_err("%s  %d\n",__func__,__LINE__);
		return false;
	}
	
	lockdep_assert_held(&local->mtx);

	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__CCA){
		
		atbm_printk_err("%s:hw.conf.flags(%x)\n",__func__,local->hw.conf.flags);
		if(!!(local->hw.conf.flags & IEEE80211_CONF_IDLE) == 0){
			atbm_printk_err("now running sta or ap,not idle, maybe have some queue! \n");
		//	return false;
		}
	}else {
		if((!!(local->hw.conf.flags & IEEE80211_CONF_IDLE) == 0) && req->n_channels > 2){
			atbm_printk_debug("%s:running split scan\n",__func__);
			local->internal_scan.req.req_flags |= IEEE80211_INTERNAL_SCAN_FLAGS__SCAN_SPLIT;
		}
	}
	ieee80211_scan_internal_list_flush(local);
	memset(&local->scan_info,0,sizeof(struct cfg80211_scan_info));
	local->hw_scan_req = atbm_kmalloc(
			sizeof(*local->hw_scan_req) +
			req->n_channels * sizeof(req->channels[0]) +
			2 + IEEE80211_MAX_SSID_LEN + local->scan_ies_len +
			req->ie_len, GFP_KERNEL);
	if (!local->hw_scan_req)
		return false;

	local->hw_scan_req->ssids = req->ssids;
	local->hw_scan_req->n_ssids = req->n_ssids;
	ies = (u8 *)local->hw_scan_req +
		sizeof(*local->hw_scan_req) +
		req->n_channels * sizeof(req->channels[0]);
	local->hw_scan_req->ie = ies;

	local->hw_scan_band = 0;

	/*
	 * After allocating local->hw_scan_req, we must
	 * go through until ieee80211_prep_hw_scan(), so
	 * anything that might be changed here and leave
	 * this function early must not go after this
	 * allocation.
	 */

	local->scan_req = req;
	local->scan_sdata = sdata;
	local->scan_n_channels = 0;
	local->scan_channel_idx = 0;
	local->scan_channel_space = req->n_channels;
	local->scan_idle_time = 0;
	
	__set_bit(SCAN_HW_SCANNING, &local->scanning);
	__set_bit(SCAN_INTERNAL_SCANNING, &local->scanning);
	atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__IDLE);
	ieee80211_recalc_idle(local);
	
	memset(&local->scan_req_wrap,0,sizeof(struct ieee80211_scan_req_wrap));

	local->scan_req_wrap.flags = IEEE80211_SCAN_REQ_INTERNAL;
	
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__CCA){
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_CCA;

		for(i = 0;i<req->n_channels;i++){
			channel_mask_cca(req->channels[i]);
		}
	}
	if(!local->internal_scan.req.result_handle)
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_RESULTS_HANDLE;
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__UPDATE_BSS){
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_UPDATE_BSS;
	}
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__PASSAVI_SCAN)
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_PASSIVE_SCAN;
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__NEED_SKB)
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_RESULTS_SKB;
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__SCAN_SPLIT){
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_SPILT;
	}

	//if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__RADAR_DETECT){
	//	local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_RADAR_DETECT;
	//}	
	if(local->internal_scan.req.req_flags & IEEE80211_INTERNAL_SCAN_FLAGS__NEED_BSSID){
		local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_NEED_BSSID;
		memcpy(local->scan_req_wrap.bssid,local->internal_scan.req.bssid,6);
	}
	local->scan_req_wrap.req = local->hw_scan_req;
	if(ieee80211_scan_policy_prepare(sdata) == true){
		if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_RADAR_DETECT){
			memset(sdata->scan_policy[IEEE80211_SCAN_POLICY_5G_IR].channel_unmap, 0xff,
				sizeof(sdata->scan_policy[IEEE80211_SCAN_POLICY_5G_IR].channel_unmap));
			atbm_printk_err("Skip second scan req for radar detect\n");
		}
		WARN_ON(!ieee80211_prep_hw_scan(local));
		rc = 0;
	}else {
		rc = -1;
	}
	if(rc == 0){
		rc = ieee80211_drv_hw_scan(local, sdata, &local->scan_req_wrap);
	}

	if (rc) {
		atbm_kfree(local->hw_scan_req);
		local->hw_scan_req = NULL;
		local->scanning = 0;

		ieee80211_recalc_idle(local);
		for(i = 0;i<req->n_channels;i++){
			channel_clear_cca(req->channels[i]);
		}
		local->scan_req = NULL;
		local->scan_sdata = NULL;
		memset(&local->scan_req_wrap,0,sizeof(struct ieee80211_scan_req_wrap));
	}else{
		if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_RESULTS_HANDLE){
			atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__WAIT);
		}else {
			atomic_set(&local->internal_scan_status,IEEE80211_INTERNAL_SCAN_STATUS__FINISHED);
		}
	}

	return rc == 0?true:false;
}
#ifdef CONFIG_ATBM_SUPPORT_IBSS
int ieee80211_request_internal_scan(struct ieee80211_sub_if_data *sdata,
				    const u8 *ssid, u8 ssid_len,
				    struct ieee80211_channel *chan)
{
	struct ieee80211_local *local = sdata->local;
	int ret = -EBUSY;
	enum ieee80211_band band;

	mutex_lock(&local->mtx);

	/* busy scanning */
	if (local->scan_req)
		goto unlock;

	/* fill internal scan request */
	if (!chan) {
		int i, nchan = 0;

		for (band = 0; band < IEEE80211_NUM_BANDS; band++) {
			if (!local->hw.wiphy->bands[band])
				continue;
			for (i = 0;
			     i < local->hw.wiphy->bands[band]->n_channels;
			     i++) {
				local->int_scan_req->channels[nchan] =
				    &local->hw.wiphy->bands[band]->channels[i];
				nchan++;
			}
		}

		local->int_scan_req->n_channels = nchan;
	} else {
		local->int_scan_req->channels[0] = chan;
		local->int_scan_req->n_channels = 1;
	}

	local->int_scan_req->ssids = &local->scan_ssid;
	local->int_scan_req->n_ssids = 1;
	memcpy(local->int_scan_req->ssids[0].ssid, ssid, IEEE80211_MAX_SSID_LEN);
	local->int_scan_req->ssids[0].ssid_len = ssid_len;

	ret = __ieee80211_start_scan(sdata, sdata->local->int_scan_req);
 unlock:
	mutex_unlock(&local->mtx);
	return ret;
}
#endif
/*
 * Only call this function when a scan can't be queued -- under RTNL.
 */
void __ieee80211_scan_cancel(struct ieee80211_local *local)
{
	if (!local->scan_req)
		goto out;

	if (test_bit(SCAN_HW_SCANNING, &local->scanning)) {
#ifndef CONFIG_ATBM_ETF_OLD
		if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_ETF){
			local->scan_req_wrap.flags |= IEEE80211_SCAN_REQ_ETF_STOP;
		}else
#endif
		if (local->ops->cancel_hw_scan){
			drv_cancel_hw_scan(local, local->scan_sdata);
		}
	}

	/*
	 * If the work is currently running, it must be blocked on
	 * the mutex, but we'll set scan_sdata = NULL and it'll
	 * simply exit once it acquires the mutex.
	 */
	atbm_cancel_delayed_work(&local->scan_work);
	/* and clean up */
	__ieee80211_scan_completed(&local->hw, true, test_bit(SCAN_HW_SCANNING, &local->scanning)?true:false);

out:
	return;

}
void ieee80211_scan_cancel(struct ieee80211_local *local)
{
	/*
	 * We are canceling software scan, or deferred scan that was not
	 * yet really started (see __ieee80211_start_scan ).
	 *
	 * Regarding hardware scan:
	 * - we can not call  __ieee80211_scan_completed() as when
	 *   SCAN_HW_SCANNING bit is set this function change
	 *   local->hw_scan_req to operate on 5G band, what race with
	 *   driver which can use local->hw_scan_req
	 *
	 * - we can not cancel scan_work since driver can schedule it
	 *   by ieee80211_scan_completed(..., true) to finish scan
	 *
	 * Hence we only call the cancel_hw_scan() callback, but the low-level
	 * driver is still responsible for calling ieee80211_scan_completed()
	 * after the scan was completed/aborted.
	 */

	mutex_lock(&local->mtx);
	__ieee80211_scan_cancel(local);
	mutex_unlock(&local->mtx);
}

#ifdef CONFIG_ATBM_SUPPORT_SCHED_SCAN
int ieee80211_request_sched_scan_start(struct ieee80211_sub_if_data *sdata,
				       struct cfg80211_sched_scan_request *req)
{
	struct ieee80211_local *local = sdata->local;
	int ret, i;

	mutex_lock(&sdata->local->mtx);

	if (local->sched_scanning) {
		ret = -EBUSY;
		goto out;
	}

	if (!local->ops->sched_scan_start) {
		ret = -ENOTSUPP;
		goto out;
	}

	for (i = 0; i < IEEE80211_NUM_BANDS; i++) {
#ifdef CONFIG_ATBM_SUPPORT_SCHED_SCAN
#ifdef ROAM_OFFLOAD
		if (!local->hw.wiphy->bands[i])
			continue;
#endif /*ROAM_OFFLOAD*/
#endif
		local->sched_scan_ies.ie[i] = atbm_kzalloc(2 +
						      IEEE80211_MAX_SSID_LEN +
						      local->scan_ies_len +
						      req->ie_len,
						      GFP_KERNEL);
		if (!local->sched_scan_ies.ie[i]) {
			ret = -ENOMEM;
			goto out_free;
		}

		local->sched_scan_ies.len[i] =
			ieee80211_build_preq_ies(sdata,
						 local->sched_scan_ies.ie[i],
						 req->ie, req->ie_len, i,
						 (u32) -1, 0);
	}

	ret = drv_sched_scan_start(local, sdata, req,
				   &local->sched_scan_ies);
	if (ret == 0) {
		local->sched_scanning = true;
		goto out;
	}

out_free:
	while (i > 0)
		atbm_kfree(local->sched_scan_ies.ie[--i]);
out:
	mutex_unlock(&sdata->local->mtx);
	return ret;
}

int ieee80211_request_sched_scan_stop(struct ieee80211_sub_if_data *sdata)
{
	struct ieee80211_local *local = sdata->local;
	int ret = 0, i;

	mutex_lock(&sdata->local->mtx);

	if (!local->ops->sched_scan_stop) {
		ret = -ENOTSUPP;
		goto out;
	}

	if (local->sched_scanning) {
		for (i = 0; i < IEEE80211_NUM_BANDS; i++)
			atbm_kfree(local->sched_scan_ies.ie[i]);

		drv_sched_scan_stop(local, sdata);
		local->sched_scanning = false;
	}
out:
	mutex_unlock(&sdata->local->mtx);

	return ret;
}

void ieee80211_sched_scan_results(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);
#ifdef ROAM_OFFLOAD
	if(local->sched_scanning)
	{
		local->sched_scanning = false;
		return;
	}
#endif /*ROAM_OFFLOAD*/

	trace_api_sched_scan_results(local);

	cfg80211_sched_scan_results(hw->wiphy);
}
//EXPORT_SYMBOL(ieee80211_sched_scan_results);

void ieee80211_sched_scan_stopped_work(struct atbm_work_struct *work)
{
	struct ieee80211_local *local =
		container_of(work, struct ieee80211_local,
			     sched_scan_stopped_work);
	int i;

	mutex_lock(&local->mtx);

	if (!local->sched_scanning) {
		mutex_unlock(&local->mtx);
		return;
	}

	for (i = 0; i < IEEE80211_NUM_BANDS; i++)
		atbm_kfree(local->sched_scan_ies.ie[i]);

	local->sched_scanning = false;

	mutex_unlock(&local->mtx);

	cfg80211_sched_scan_stopped(local->hw.wiphy);
}

void ieee80211_sched_scan_stopped(struct ieee80211_hw *hw)
{
	struct ieee80211_local *local = hw_to_local(hw);

	trace_api_sched_scan_stopped(local);

	ieee80211_queue_work(&local->hw, &local->sched_scan_stopped_work);
}
#endif

static enum scan_policy_results ieee80211_scan_policy_user(struct ieee80211_scan_policy_requset *request)
{
	enum scan_policy_results results = SCAN_POLICY_RESULTS_SKIP;
	struct ieee80211_scan_policy *policy = request->policy;
	struct ieee80211_sub_if_data *sdata = request->sdata;
	
	switch(request->action){
	case SCAN_POLICY_ACTION_INIT:{
		struct ieee80211_internal_ap_conf *conf = NULL;
		memset(policy->channel_unmap,0,sizeof(policy->channel_unmap));
		rcu_read_lock();
		conf = rcu_dereference(sdata->internal_ap_conf);
		while(conf){
			struct ieee80211_channel *ap_channel = ieee8011_chnum_to_channel(&sdata->local->hw,conf->channel);

			if(ap_channel == NULL){
				results =  SCAN_POLICY_RESULTS_SKIP;
				break;
			}
			memset(policy->channel_unmap,0xFF,sizeof(policy->channel_unmap));
			clear_bit(conf->channel,policy->channel_unmap);
			if(conf->channel <= 14){
				policy->band = IEEE80211_BAND_2GHZ;
			}else {
				policy->band = IEEE80211_BAND_5GHZ;
			}
			atbm_printk_debug("%s: use ap channel[%d]\n",__func__,conf->channel);
			results = SCAN_POLICY_RESULTS_FINISHED;
			break;
		}
		rcu_read_unlock();
		//results = SCAN_POLICY_RESULTS_SKIP;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_CHANNEL:{
		struct ieee80211_channel *channel = request->priv;

		if(channel->band != policy->band){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if(test_bit(channel_hw_value(channel),policy->channel_unmap)){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		results = SCAN_POLICY_RESULTS_FINISHED;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_RX:
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}

	return  results;
}
static enum scan_policy_results ieee80211_scan_policy_2G(struct ieee80211_scan_policy_requset *request)
{
	enum scan_policy_results results = SCAN_POLICY_RESULTS_OK;
	struct ieee80211_scan_policy *policy = request->policy;
	
	switch(request->action){
	case SCAN_POLICY_ACTION_INIT:{
		memset(policy->channel_unmap,0x00,sizeof(policy->channel_unmap));
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_CHANNEL:{
		struct ieee80211_channel *channel = request->priv;

		if(channel->band != policy->band){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if(test_bit(channel_hw_value(channel),policy->channel_unmap)){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_RX:
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}

	return  results;
}
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
static enum scan_policy_results ieee80211_scan_policy_5G_no_ir(struct ieee80211_scan_policy_requset *request)
{
	enum scan_policy_results results = SCAN_POLICY_RESULTS_OK;
	struct ieee80211_scan_policy *policy = request->policy;
	
	switch(request->action){
	case SCAN_POLICY_ACTION_INIT:{
		memset(policy->channel_unmap,0,sizeof(policy->channel_unmap));
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_CHANNEL:{
		struct ieee80211_channel *channel = request->priv;

		if(channel->band != policy->band){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if(test_bit(channel_hw_value(channel),policy->channel_unmap)){
			atbm_printk_err("5G_no_ir channel(%d) skip\n",channel_hw_value(channel));
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if((channel_in_radar(channel) == true) && (passive_scan == 1)){
			channel_mask_no_ir(channel);
		}else {
			channel_clear_no_ir(channel);
		}
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_RX:{
		struct ieee80211_channel *channel = request->priv;
#ifdef CONFIG_ATBM_RADAR_DETECT
		if (!(channel->flags & (IEEE80211_CHAN_NO_IR|IEEE80211_CHAN_RADAR))) {
			channel_clear_no_ir(channel);
		}
#else
        if(passive_scan_alltime == 0){
            channel_clear_no_ir(channel);
        }
#endif
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	}

	return  results;
}
#endif
#if  defined (CONFIG_ATBM_5G_PRETEND_2G) || defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
static enum scan_policy_results ieee80211_scan_policy_5G_ir(struct ieee80211_scan_policy_requset *request)
{
	enum scan_policy_results results = SCAN_POLICY_RESULTS_OK;
	struct ieee80211_scan_policy *policy = request->policy;
	
	switch(request->action){
	case SCAN_POLICY_ACTION_INIT:{
		memset(policy->channel_unmap,0,sizeof(policy->channel_unmap));
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_CHANNEL:{
		struct ieee80211_channel *channel = request->priv;

		if(channel->band != policy->band){
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if(test_bit(channel_hw_value(channel),policy->channel_unmap)){
			atbm_printk_scan("5G_ir channel(%d) skip\n",channel_hw_value(channel));
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		if(channel_is_no_ir(channel) ||  (channel_in_radar(channel) == false)){
			atbm_printk_scan("5G_ir channel(%d) no_ir %d flags %d, skip no ir\n",channel_hw_value(channel), (channel->hw_value&IEEE80211_CHANNLE_NO_IR), (channel->flags & IEEE80211_CHAN_RADAR));
			results = SCAN_POLICY_RESULTS_SKIP;
			break;
		}
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	case SCAN_POLICY_ACTION_PREPARE_RX:{
		struct ieee80211_channel *channel = request->priv;
#ifdef CONFIG_ATBM_RADAR_DETECT
		if (!(channel->flags & (IEEE80211_CHAN_NO_IR|IEEE80211_CHAN_RADAR))) {
			channel_clear_no_ir(channel);
		}
#else
		channel_clear_no_ir(channel);
#endif
		results = SCAN_POLICY_RESULTS_OK;
		break;
	}
	}

	return  results;
}
#endif
bool ieee80211_scan_policy_prepare(struct ieee80211_sub_if_data *sdata)
{
	struct ieee80211_local *local = sdata->local;
	u8 index = 0;
	struct ieee80211_scan_policy *policy;
	struct ieee80211_scan_policy_requset request;
	enum scan_policy_results results;
	
	INIT_LIST_HEAD(&local->scan_policy);
	memset(&request,0,sizeof(struct ieee80211_scan_policy_requset));

    ieee80211_ht_cap_adjust_by_customer(&local->hw,sdata);

	request.action = SCAN_POLICY_ACTION_INIT;
	request.sdata  = sdata;
	for(index = 0; index < IEEE80211_SCAN_POLICY_MAX ; index++){
		policy = &sdata->scan_policy[index];
		request.policy = policy;
		results = policy->func ? policy->func(&request) : SCAN_POLICY_RESULTS_SKIP;
		
		switch(results){
		case SCAN_POLICY_RESULTS_OK:
			list_add_tail(&policy->list,&local->scan_policy);
			break;
		case SCAN_POLICY_RESULTS_SKIP:
			break;
		case SCAN_POLICY_RESULTS_FINISHED:
			list_add_tail(&policy->list,&local->scan_policy);
			index = IEEE80211_SCAN_POLICY_MAX;
			break;
		}
	}

	return list_empty(&local->scan_policy) ? false : true;
}
void ieee80211_scan_policy_init(struct ieee80211_sub_if_data *sdata)
{
	u8 index = 0;
	struct ieee80211_scan_policy *policy;
	
	for(index = 0; index < IEEE80211_SCAN_POLICY_MAX; index++){
		
		policy = &sdata->scan_policy[index];
		memset(policy,0,sizeof(struct ieee80211_scan_policy));
		
		
		switch(index){
		case IEEE80211_SCAN_POLICY_USER_CHANNEL:
			policy->func   = ieee80211_scan_policy_user;
			break;
		case IEEE80211_SCAN_POLICY_2_4G:
			policy->band   = IEEE80211_BAND_2GHZ;
			policy->func   = ieee80211_scan_policy_2G;
			break;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
		case IEEE80211_SCAN_POLICY_5G_NO_IR:
			policy->band   = IEEE80211_BAND_5GHZ;
			policy->func   = ieee80211_scan_policy_5G_no_ir;
			break;
#endif
#if  defined (CONFIG_ATBM_5G_PRETEND_2G) || defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
		case IEEE80211_SCAN_POLICY_5G_IR:
			policy->band   = IEEE80211_BAND_5GHZ;
			policy->func   = ieee80211_scan_policy_5G_ir;
			break;
#endif
		default:
			break;
			
		}
	}
}
void ieee80211_scan_policy_rx(struct ieee80211_sub_if_data *sdata, struct sk_buff *skb)
{
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_scan_policy *policy = local->policy;
	struct atbm_ieee80211_mgmt *mgmt;
	struct ieee80211_rx_status *rx_status = IEEE80211_SKB_RXCB(skb);
	u8 *elements;
	struct ieee80211_channel *channel;
	size_t baselen;
	int freq;
	__le16 fc;
	bool presp, beacon = false;
	struct ieee802_atbm_11_elems elems;
	struct ieee80211_scan_policy_requset request;
	
	if(policy == NULL || policy->func == NULL){
		return;
	}
	
	if (skb->len < 2)
		return;

	mgmt = (struct atbm_ieee80211_mgmt *) skb->data;
	fc = mgmt->frame_control;

	if (ieee80211_is_ctl(fc))
		return;

	if (skb->len < 24)
		return;
	
	if(sdata->local->scan_sdata != sdata){
		return;
	}
	presp = ieee80211_is_probe_resp(fc);
	if (presp) {
		/* ignore ProbeResp to foreign address */
		if (memcmp(mgmt->da, sdata->vif.addr, ETH_ALEN))
			return ;

		presp = true;
		elements = mgmt->u.probe_resp.variable;
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.probe_resp.variable);
	} else {
		beacon = ieee80211_is_beacon(fc);
		baselen = offsetof(struct atbm_ieee80211_mgmt, u.beacon.variable);
		elements = mgmt->u.beacon.variable;
	}
	if (!presp && !beacon)
		return ;

	if (baselen > skb->len)
		return ;

	ieee802_11_parse_elems(elements, skb->len - baselen, false, &elems, mgmt->bssid, NULL);

	if (elems.ds_params && elems.ds_params_len == 1)
		freq = ieee80211_channel_to_frequency(elems.ds_params[0],
						      rx_status->band);
	else
		freq = rx_status->freq;

	channel = ieee80211_get_channel(sdata->local->hw.wiphy, freq);

	if(channel == NULL){
		return;
	}

	memset(&request,0,sizeof(struct ieee80211_scan_policy_requset));

	request.action = SCAN_POLICY_ACTION_PREPARE_RX;
	request.policy = policy;
	request.sdata  = local->scan_sdata;
	request.priv   = channel;
	BUG_ON(policy->func == NULL);
	policy->func(&request);
}
//EXPORT_SYMBOL(ieee80211_sched_scan_stopped);
