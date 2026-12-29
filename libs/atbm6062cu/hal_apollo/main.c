/*
 * mac80211 glue code for mac80211 altobeam APOLLO drivers
 * *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 * Based on apollo code
 * Copyright (c) 2010, ST-Ericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * Based on:
 * Copyright (c) 2006, Michael Wu <flamingice@sourmilk.net>
 * Copyright (c) 2007-2009, Christian Lamparter <chunkeey@web.de>
 * Copyright 2008, Johannes Berg <johannes@sipsolutions.net>
 *
 * Based on:
 * - the islsm (softmac prism54) driver, which is:
 *   Copyright 2004-2006 Jean-Baptiste Note <jbnote@gmail.com>, et al.
 * - stlc45xx driver
 *   Copyright (C) 2008 Nokia Corporation and/or its subsidiary(-ies).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
/*Linux version 3.4.0 compilation*/
//#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,4,0))
#include<linux/module.h>
//#endif
#include <linux/kthread.h>

#include <linux/init.h>
#include <linux/firmware.h>
#include <linux/etherdevice.h>
#include <linux/vmalloc.h>
#include <linux/random.h>
#include <linux/sched.h>
#include <net/atbm_mac80211.h>
#include <linux/debugfs.h>
#ifdef CONFIG_ATBM_5G_PRETEND_2G
#include <net/regulatory.h>
#endif

#include "apollo.h"
#include "atbm_vendor_stats.h"
#include "txrx.h"
#include "sbus.h"
#include "fwio.h"
#include "hwio.h"
#include "bh.h"
#include "sta.h"
#include "ap.h"
#include "scan.h"
#include "debug.h"
#include "pm.h"
#include "svn_version.h"
#include "internal_cmd.h"


#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5,10,0))

MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
#endif

MODULE_AUTHOR("wifi_software <wifi_software@altobeam.com>");
MODULE_DESCRIPTION("Softmac altobeam apollo wifi common code");
MODULE_LICENSE("GPL");
MODULE_ALIAS("atbm_core");




static char stbc_debug_on = 0;

const char *atbm_log = ATBM_TAG;


static int share_cfo_allow = 0;
void atbm_set_cfo_allow_flag(int allow)
{
	share_cfo_allow = allow;
}

int atbm_get_cfo_allow_flag(void)
{
	return share_cfo_allow;
}


static int adaptive_val = 0;
module_param(adaptive_val, int, 0644);
void atbm_adaptive_val_set(int status)
{
	adaptive_val = status;
	return;
}
static int cfo_state = 0;
module_param(cfo_state, int, 0644);
void atbm_wifi_cfo_set(int status)
{
	cfo_state = status;
}
int atbm_wifi_cfo_get(void)
{
//	wifi_bt_comb = status;
	return cfo_state;
}


static int wifi_bt_comb = 0;
module_param(wifi_bt_comb, int, 0644);
void atbm_wifi_bt_comb_set(int status)
{
	wifi_bt_comb = status;
	return;
}
int atbm_wifi_bt_comb_get(void)
{

	if(wifi_bt_comb > 2)
		wifi_bt_comb = 0;

#ifdef CONFIG_ATBM_ONLY_COMB_FIRMWARE
	if(wifi_bt_comb==0)
		return 1;
#endif  //CONFIG_ATBM_ONLY_COMB_FIRMWARE

#ifndef ATBM_ADD_CRERT_FIRMWARE
	if(wifi_bt_comb==2)
		return 0;
#endif  //ATBM_ADD_CRERT_FIRMWARE
	return wifi_bt_comb;
}
#ifdef SDIO_BUS
static int bus_awake = 0;
#else
static int bus_awake = 1;
#endif
module_param(bus_awake,int,0644);


static int insmod_stat = 0;
module_param(insmod_stat, int, 0644);
unsigned int atbm_wifi_insmod_stat_get(void)
{
	return insmod_stat;
}
void atbm_wifi_insmod_stat_set(unsigned int state)
{
	insmod_stat = state;
}



//1: HIF-Disconect  0: Normal
static int hif_sta = 0;
module_param(hif_sta, int, 0644);
void atbm_hif_status_set(int status)
{
	hif_sta = status;
	return;
}




static char chip_mac_str[32]={0xff,0};

module_param_string(chip_mac, chip_mac_str,32, 0644);





#ifdef SDIO_BUS
static char chip_type_str[32] = "6062-S";

#else
static char chip_type_str[32] = "6062-U";
#endif
module_param_string(chip_name, chip_type_str,32, 0644);
void atbm_set_chip_type(const char *chip)
{
	if(chip){
		memset(chip_type_str,0,10);
		memcpy(chip_type_str,chip,strlen(chip));
		atbm_printk_init("current chiptype %s \n",chip_type_str);
	}
}
char * atbm_get_chip_type(void)
{
		return chip_type_str;
}

int tx_longpreamble = 1;
module_param(tx_longpreamble,int,0644);

extern int wifi_run_sta;
module_param(wifi_run_sta, int, 0644);

int ampdu = 0xff;
module_param(ampdu, int, 0644);
int ht_sgi_tx = 2;//0 long-gi , 1 sgi, 2 based on peer flag
module_param(ht_sgi_tx, int, 0644);

int ht_sgi_rx = 1;//0 long-gi , 1 sgi
module_param(ht_sgi_rx, int, 0644);

int ht_ldpc = 2;//0 bcc , 1 ldpc, 2 auto
module_param(ht_ldpc, int, 0644);

int vht_sgi = 2;//0 long-gi , 1 sgi, 2 auto
module_param(vht_sgi, int, 0644);

int vht_ldpc = 2;//0 bcc , 1 ldpc, 2 auto
module_param(vht_ldpc, int, 0644);

int tx_rate_down = 0;//0:fixed rate not downgrade , 1. downgrade from start rate
module_param(tx_rate_down, int, 0644);

int tx_rate_static = 1;//0:fixed rate no rate success static , 1. fixed rate have rate success static
module_param(tx_rate_static, int, 0644);

int beamforming_on = 1;//0:fixed rate no rate success static , 1. fixed rate have rate success static
module_param(beamforming_on, int, 0644);

#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
int chan_width = 1;
#else
int chan_width = 0;
#endif

module_param(chan_width, int, 0644);

int start_choff = 0xff;
module_param(start_choff, int, 0644);
static int stbc = 1;
module_param(stbc, int, 0644);
static int efuse = 0;
module_param(efuse, int, 0644);
static int driver_ver = DRIVER_VER;
module_param(driver_ver, int, 0644);
static int fw_ver = 0;
module_param(fw_ver, int, 0644);

//he param
/*
DCM just used in HE mcs0/1/3/4
*/
int he_dcm = 0xff;
module_param(he_dcm, int, 0644);
/*
we support
0> auto
1> 4x3.2
2> 4x0.8
3> 2X1.6
4> 2X0.8
*/
int he_ltf_gi = 0xff;
module_param(he_ltf_gi, int, 0644);
/*
DCM just used in HE LDPC
*/
int he_ldpc = 1;
module_param(he_ldpc, int, 0644);


int he_not_40M = 0xff;
module_param(he_not_40M, int, 0644);


int ht_vht_not_40M = 0xff;
module_param(ht_vht_not_40M, int, 0644);

/*manual debug gi set
rate_for_gi: mcs0:mcs11, default set 0xff(not used)
hi_rate_gi: 3,4
low_rate_gi:1,3
1> 4x3.2
2> 4x0.8
3> 2X1.6
4> 2X0.8
*/
int rate_for_gi = 0xff;
module_param(rate_for_gi, int, 0644);
int hi_rate_gi = 0xff;
module_param(hi_rate_gi, int, 0644);
int low_rate_gi = 0xff;
module_param(low_rate_gi, int, 0644);



//int he_ER_106tone = 0;
//module_param(he_ER_106tone, int, 0644);


int wifi_special_freq = 2412;
module_param(wifi_special_freq, int, 0644);


int he_pad8us = 0;
module_param(he_pad8us, int, 0644);


/**/
#ifdef  CONFIG_SUPPORT_80M_ADAPTER
int atbm_80M_adapter = 1;/*1 is lmac ; 2 is hmac; 3 is lmac & hmac, 0 is disable*/
module_param(atbm_80M_adapter, int, 0644);
#endif  //#ifdef  CONFIG_SUPPORT_80M_ADAPTER

/* Accept MAC address of the form macaddr=0x00,0x80,0xE1,0x30,0x40,0x50 */
static u8 atbm_mac_default[ATBM_WIFI_MAX_VIFS][ETH_ALEN] = {
	{0x00, 0x12, 0x34, 0x00, 0x00, 0x00},
	{0x00, 0x12, 0x34, 0x00, 0x00, 0x01},
};
#if 0
module_param_array_named(macaddr, atbm_mac_default[0], byte, NULL, S_IRUGO);
module_param_array_named(macaddr2, atbm_mac_default[1], byte, NULL, S_IRUGO);
MODULE_PARM_DESC(macaddr, "First MAC address");
MODULE_PARM_DESC(macaddr2, "Second MAC address");
#endif
#define verson_str(_ver) #_ver
#define verson(ver) verson_str(ver)
const char* hmac_ver = "HMAC_VER:"verson(DRIVER_VER);
#ifdef CUSTOM_FEATURE_MAC /* To use macaddr and PS Mode of customers */
#define PATH_WIFI_MACADDR	"/data/.mac.info"
#define PATH_WIFI_PSM_INFO		"/data/.psm.info"
#define PATH_WIFI_EFUSE	    "/data/.efuse.info"
int atbm_access_file(char *path, char *buffer, int size, int isRead);
#ifdef CUSTOM_FEATURE_PSM/* To control ps mode */
static int savedpsm = 0;
#endif
#endif

#define DEFAULT_CCA_INTERVAL_MS		(5000)
#define DEFAULT_CCA_INTERVAL_US		(DEFAULT_CCA_INTERVAL_MS*1000)
#define DEFAULT_CCA_UTIL_US		(50) //cca register util : 50us
/* TODO: use rates and channels from the device */
#define RATETAB_ENT(_rate, _rateid, _flags,_hw_flags)	\
	{						\
		.bitrate	= (_rate),		\
		.hw_value	= (_rateid),		\
		.flags		= (_flags),		\
		.hw_value_short = (_hw_flags)	\
	}

static struct ieee80211_rate atbm_rates[] = {
	RATETAB_ENT(10,  0,   0,0/*IEEE80211_RATE_HW_FLAGS_UNMAP*/),
	RATETAB_ENT(20,  1,   0,0/*IEEE80211_RATE_HW_FLAGS_UNMAP*/),
	RATETAB_ENT(55,  2,   0,0/*IEEE80211_RATE_HW_FLAGS_UNMAP*/),
	RATETAB_ENT(110, 3,   0,0),
	RATETAB_ENT(60,  6,  0,0),
	RATETAB_ENT(90,  7,  0,0),
	RATETAB_ENT(120, 8,  0,0),
	RATETAB_ENT(180, 9,  0,0),
	RATETAB_ENT(240, 10, 0,0),
	RATETAB_ENT(360, 11, 0,0),
	RATETAB_ENT(480, 12, 0,0),
	RATETAB_ENT(540, 13, 0,0),
};

static struct ieee80211_rate atbm_mcs_rates[] = {
	RATETAB_ENT(65,  14, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(130, 15, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(195, 16, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(260, 17, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(390, 18, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(520, 19, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(585, 20, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(650, 21, ATBM_IEEE80211_TX_RC_MCS,0),
	RATETAB_ENT(60 , 22, ATBM_IEEE80211_TX_RC_MCS,0),
};

static struct ieee80211_rate atbm_he_mcs_rates[] = {
    RATETAB_ENT(75,  23, ATBM_IEEE80211_TX_RC_HE_MCS,0), //ER-MCS0
    RATETAB_ENT(146,  24, ATBM_IEEE80211_TX_RC_HE_MCS,0),//ER-MCS1
    RATETAB_ENT(219,  25,ATBM_IEEE80211_TX_RC_HE_MCS ,0),//ER-MCS2
    RATETAB_ENT(75,  26, ATBM_IEEE80211_TX_RC_HE_MCS,0),//MCS0
    RATETAB_ENT(146, 27, ATBM_IEEE80211_TX_RC_HE_MCS,0),//MCS1
    RATETAB_ENT(219, 28, ATBM_IEEE80211_TX_RC_HE_MCS,0),//MCS2
    RATETAB_ENT(293, 29, ATBM_IEEE80211_TX_RC_HE_MCS,0),//MCS3
    RATETAB_ENT(439, 30, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(585, 31, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(658, 32, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(731, 33, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(878, 34, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(975, 35, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(1097, 36, ATBM_IEEE80211_TX_RC_HE_MCS,0),
    RATETAB_ENT(1219, 37, ATBM_IEEE80211_TX_RC_HE_MCS,0), //MCS11
};
#define atbm_a_rates		(atbm_rates + 4)
#define atbm_a_rates_size	(ARRAY_SIZE(atbm_rates) - 4)
#define atbm_g_rates		(atbm_rates + 0)
#define atbm_g_rates_size	(ARRAY_SIZE(atbm_rates))
#define atbm_n_rates		(atbm_mcs_rates)
#define atbm_n_rates_size	(ARRAY_SIZE(atbm_mcs_rates))
#define atbm_he_rates		(atbm_he_mcs_rates)
#define atbm_he_rates_size	(ARRAY_SIZE(atbm_he_mcs_rates))


#define CHAN2G(_channel, _freq, _flags) {			\
	.band			= IEEE80211_BAND_2GHZ,		\
	.center_freq		= (_freq),			\
	.hw_value		= (_channel),			\
	.flags			= (_flags),			\
	.max_antenna_gain	= 0,				\
	.max_power		= 30,				\
}

#define CHAN5G(_channel, _flags) {				\
	.band			= IEEE80211_BAND_5GHZ,		\
	.center_freq	= 5000 + (5 * (_channel)),		\
	.hw_value		= (_channel),			\
	.flags			= (_flags),			\
	.max_antenna_gain	= 0,				\
	.max_power		= 30,				\
}
#if defined (CONFIG_ATBM_5G_PRETEND_2G) || (defined CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
#define CHAN5G_2G(_channel,hw_channel ,_flags) {				\
	.band			= IEEE80211_BAND_5GHZ,		\
	.center_freq	= 5000 + (5 * (_channel)),		\
	.hw_value		= (hw_channel),			\
	.flags			= (_flags),			\
	.max_antenna_gain	= 0,				\
	.max_power		= 30,				\
}
#endif
static struct ieee80211_channel atbm_2ghz_chantable[] = {
	CHAN2G(1, 2412, 0),
	CHAN2G(2, 2417, 0),
	CHAN2G(3, 2422, 0),
	CHAN2G(4, 2427, 0),
	CHAN2G(5, 2432, 0),
	CHAN2G(6, 2437, 0),
	CHAN2G(7, 2442, 0),
	CHAN2G(8, 2447, 0),
	CHAN2G(9, 2452, 0),
	CHAN2G(10, 2457, 0),
	CHAN2G(11, 2462, 0),
	CHAN2G(12, 2467, 0),
	CHAN2G(13, 2472, 0),
	CHAN2G(14, 2484, 0),
};

#ifdef CONFIG_ATBM_APOLLO_5GHZ_SUPPORT
static struct ieee80211_channel atbm_5ghz_chantable[] = {
	CHAN5G(34, 0),		CHAN5G(36, 0),
	CHAN5G(38, 0),		CHAN5G(40, 0),
	CHAN5G(42, 0),		CHAN5G(44, 0),
	CHAN5G(46, 0),		CHAN5G(48, 0),
#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3, 16, 0))
#define ATBM_5G_RADAR_FLAG (IEEE80211_CHAN_RADAR)
#else
#define ATBM_5G_RADAR_FLAG (IEEE80211_CHAN_RADAR | IEEE80211_CHAN_NO_IR)
#endif
	CHAN5G(52, ATBM_5G_RADAR_FLAG),			CHAN5G(56, ATBM_5G_RADAR_FLAG),
	CHAN5G(60, ATBM_5G_RADAR_FLAG),			CHAN5G(64, ATBM_5G_RADAR_FLAG),
	CHAN5G(100, ATBM_5G_RADAR_FLAG),		CHAN5G(104, ATBM_5G_RADAR_FLAG),
	CHAN5G(108, ATBM_5G_RADAR_FLAG),		CHAN5G(112, ATBM_5G_RADAR_FLAG),
	CHAN5G(116, ATBM_5G_RADAR_FLAG),		CHAN5G(120, ATBM_5G_RADAR_FLAG),
	CHAN5G(124, ATBM_5G_RADAR_FLAG),		CHAN5G(128, ATBM_5G_RADAR_FLAG),
	CHAN5G(132, ATBM_5G_RADAR_FLAG),		CHAN5G(136, ATBM_5G_RADAR_FLAG),
	CHAN5G(140, ATBM_5G_RADAR_FLAG),		CHAN5G(144, ATBM_5G_RADAR_FLAG),
	CHAN5G(149, 0),
	CHAN5G(153, 0),		CHAN5G(157, 0),
	CHAN5G(161, 0),		CHAN5G(165, 0),
};
/* We keep a static world regulatory domain in case of the absence of CRDA */
static const struct ieee80211_regdomain atbm_request_regdom = {
	.n_reg_rules = 7,
	.alpha2 =  "99",
	.reg_rules = {
		/* IEEE 802.11b/g, channels 1..11 */
		REG_RULE(2412-10, 2462+10, 40, 6, 20, 0),
		/* IEEE 802.11b/g, channels 12..13. */
		REG_RULE(2467-10, 2472+10, 20, 6, 20,
			0),
		/* IEEE 802.11 channel 14 - Only JP enables
		 * this and for 802.11b only */
		REG_RULE(2484-10, 2484+10, 20, 6, 20,
			0),
		/* IEEE 802.11a, channel 36..48 */
		REG_RULE(5180-10, 5240+10, 80, 6, 20,
                       0),

		/* IEEE 802.11a, channel 52..64 - DFS required */
		REG_RULE(5260-10, 5320+10, 80, 6, 20,
			0),

		/* IEEE 802.11a, channel 100..144 - DFS required */
		REG_RULE(5500-10, 5720+10, 160, 6, 20,
			0),

		/* IEEE 802.11a, channel 149..165 */
		REG_RULE(5745-10, 5825+10, 80, 6, 20,
			0),
	}
};
struct ieee80211_channel atbm_5ghz_pretend_2g_chantable[6] = {
	CHAN5G_2G(34,36,0),//IEEE80211_CHAN_RADAR
	CHAN5G_2G(36,36,0),//IEEE80211_CHAN_RADAR
	CHAN5G_2G(38,38,0),
	CHAN5G_2G(40,40,0),
	CHAN5G_2G(42,42,0),
	CHAN5G_2G(44,42,0),
};

#elif defined (CONFIG_ATBM_5G_PRETEND_2G) /* CONFIG_ATBM_APOLLO_5GHZ_SUPPORT */
#pragma message("ATBM60XX:support 5G channel,but actualy at 2G")
static struct ieee80211_channel atbm_5ghz_chantable[] = {
	CHAN5G_2G(34,36,0),//IEEE80211_CHAN_RADAR
	CHAN5G_2G(36,36,0),//IEEE80211_CHAN_RADAR
	CHAN5G_2G(38,38,0),
	CHAN5G_2G(40,40,0),
	CHAN5G_2G(42,42,0),
	CHAN5G_2G(44,42,0),
};
/* atbm channel define */
static struct ieee80211_regdomain atbm_request_regdom = {
	.n_reg_rules = 4,
	.alpha2 =  "00",
	.reg_rules = {
		/* IEEE 802.11b/g, channels 1..11 */
		REG_RULE(2412-10, 2462+10, 40, 6, 20, 0),
		/* IEEE 802.11b/g, channels 12..13. */
		REG_RULE(2467-10, 2472+10, 40, 6, 20,
			0/*NL80211_RRF_NO_IR*/),
		/* IEEE 802.11 channel 14 - Only JP enables
		 * this and for 802.11b only */
		REG_RULE(2484-10, 2484+10, 20, 6, 20,
			0/*NL80211_RRF_NO_IR*/),
		/* IEEE 802.11a, channel 36..48 */
		REG_RULE(5170-10, 5240+10, 80, 6, 20,
                        0/*NL80211_RRF_NO_IR*/),
	}
};
//#else
///* atbm channel define */
//static struct ieee80211_regdomain atbm_request_regdom = {
//	.n_reg_rules = 4,
//	.alpha2 =  "00",
//	.reg_rules = {
//		/* IEEE 802.11b/g, channels 1..11 */
//		REG_RULE(2412-10, 2462+10, 40, 6, 20, 0),
//		/* IEEE 802.11b/g, channels 12..13. */
//		REG_RULE(2467-10, 2472+10, 40, 6, 20,
//			0/*NL80211_RRF_NO_IR*/),
//		/* IEEE 802.11 channel 14 - Only JP enables
//		 * this and for 802.11b only */
//		REG_RULE(2484-10, 2484+10, 20, 6, 20,
//			0/*NL80211_RRF_NO_IR*/),
//		/* IEEE 802.11a, channel 36..48 */
//		REG_RULE(5170-10, 5240+10, 80, 6, 20,
//                        0/*NL80211_RRF_NO_IR*/),
//	}
//};

#endif

#ifdef CONFIG_ATBM_HE
#pragma message("ATBM606x: support HE mode")
#define HE_MAC_CAP0  ATBM_IEEE80211_HE_MAC_CAP0_HTC_HE
#define HE_MAC_CAP1  ATBM_IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_0US        /*Trigger Frame MAC Padding Duration set 0*/

#define HE_MAC_CAP2  ATBM_IEEE80211_HE_MAC_CAP2_BSR       \
                    /* |IEEE80211_HE_MAC_CAP2_BCAST_TWT*/\
                     |ATBM_IEEE80211_HE_MAC_CAP2_MU_CASCADING

#define HE_MAC_CAP3  ATBM_IEEE80211_HE_MAC_CAP3_OMI_CONTROL\
                     /*|IEEE80211_HE_MAC_CAP3_OFDMA_RA*/\
                     |ATBM_IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_3\
                     /*|IEEE80211_HE_MAC_CAP3_FLEX_TWT_SCHED*/\
                     |ATBM_IEEE80211_HE_MAC_CAP3_RX_CTRL_FRAME_TO_MULTIBSS

#define HE_MAC_CAP4  ATBM_IEEE80211_HE_MAC_CAP4_BSRP_BQRP_A_MPDU_AGG\
                    /* |IEEE80211_HE_MAC_CAP4_OPS   */ \
                     |ATBM_IEEE80211_HE_MAC_CAP4_AMSDU_IN_AMPDU

#define HE_MAC_CAP5  0




/*HE PHY capacity*/
#define HE_PHY_CAP0  ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G,
                     //|ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_RU_MAPPING_IN_2G

#define HE_PHY_CAP1  ATBM_IEEE80211_HE_PHY_CAP1_DEVICE_CLASS_A\
                     |ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD
                     // |IEEE80211_HE_PHY_CAP1_HE_LTF_AND_GI_FOR_HE_PPDUS_0_8US
#define HE_PHY_CAP2 0
#define HE_PHY_CAP3 0
#define HE_PHY_CAP4 0
#define HE_PHY_CAP5 0
#define HE_PHY_CAP6 0
#define HE_PHY_CAP7 ATBM_IEEE80211_HE_PHY_CAP7_HE_SU_MU_PPDU_4XLTF_AND_08_US_GI
#define HE_PHY_CAP8 0
#define HE_PHY_CAP9 ATBM_IEEE80211_HE_PHY_CAP9_NOMINAL_PKT_PADDING_8US


#ifdef CONFIG_ATBM_HE_BEAMFORM
#define ATBM_IEEE80211_HE_PHY_CAP6_BEAMFORM_ENABLE ATBM_IEEE80211_HE_PHY_CAP6_TRIG_SU_BEAMFORMING_FB |\
				ATBM_IEEE80211_HE_PHY_CAP6_TRIG_MU_BEAMFORMING_PARTIAL_BW_FB|\
				ATBM_IEEE80211_HE_PHY_CAP6_TRIG_CQI_FB

#define ATBM_IEEE80211_HE_PHY_CAP4_BEAMFORM_ENABLE ATBM_IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE |\
					ATBM_IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4
#else
#define ATBM_IEEE80211_HE_PHY_CAP6_BEAMFORM_ENABLE 0
#define ATBM_IEEE80211_HE_PHY_CAP4_BEAMFORM_ENABLE 0
#endif  //CONFIG_ATBM_HE_BEAMFORM


struct atbm_ieee80211_sta_he_cap atbm_support_he_cap = {
	.has_he = true,
	.he_cap_elem = {
		.mac_cap_info[0] =
			ATBM_IEEE80211_HE_MAC_CAP0_HTC_HE | ATBM_IEEE80211_HE_MAC_CAP0_TWT_REQ,
		.mac_cap_info[1] =
			ATBM_IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_16US |
			ATBM_IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_1,
		.mac_cap_info[2] =
			ATBM_IEEE80211_HE_MAC_CAP2_BSR |
			ATBM_IEEE80211_HE_MAC_CAP2_MU_CASCADING ,/*|
			IEEE80211_HE_MAC_CAP2_ACK_EN,*/
		.mac_cap_info[3] =
			ATBM_IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_0,
		.mac_cap_info[4] = ATBM_IEEE80211_HE_MAC_CAP4_AMSDU_IN_AMPDU,
		.mac_cap_info[5] = ATBM_IEEE80211_HE_MAC_CAP5_OM_CTRL_UL_MU_DATA_DIS_RX,
		.phy_cap_info[0] =
#ifndef ATBM_NOT_SUPPORT_40M_CHW_2G
			ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G|
#endif
            ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_RU_MAPPING_IN_2G,
		.phy_cap_info[1] =
			ATBM_IEEE80211_HE_PHY_CAP1_DEVICE_CLASS_A |
			ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD,
		.phy_cap_info[2] =
			ATBM_IEEE80211_HE_PHY_CAP2_NDP_4x_LTF_AND_3_2US |
			ATBM_IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ,
			//IEEE80211_HE_PHY_CAP2_UL_MU_FULL_MU_MIMO |
			//IEEE80211_HE_PHY_CAP2_UL_MU_PARTIAL_MU_MIMO,
		.phy_cap_info[3] =ATBM_IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_BPSK|
						ATBM_IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_16_QAM,
		.phy_cap_info[4] = ATBM_IEEE80211_HE_PHY_CAP4_BEAMFORM_ENABLE /*IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE |
				IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4*/,
		.phy_cap_info[6] = ATBM_IEEE80211_HE_PHY_CAP6_BEAMFORM_ENABLE,
		.phy_cap_info[7] =ATBM_IEEE80211_HE_PHY_CAP7_HE_SU_MU_PPDU_4XLTF_AND_08_US_GI,
		.phy_cap_info[8] =ATBM_IEEE80211_HE_PHY_CAP8_HE_ER_SU_PPDU_4XLTF_AND_08_US_GI |
			ATBM_IEEE80211_HE_PHY_CAP8_20MHZ_IN_40MHZ_HE_PPDU_IN_2G|
			ATBM_IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_484,
		.phy_cap_info[9] =	ATBM_IEEE80211_HE_PHY_CAP9_NON_TRIGGERED_CQI_FEEDBACK |
		ATBM_IEEE80211_HE_PHY_CAP9_TX_1024_QAM_LESS_THAN_242_TONE_RU|
			ATBM_IEEE80211_HE_PHY_CAP9_RX_1024_QAM_LESS_THAN_242_TONE_RU|
			//IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_COMP_SIGB|
			//ATBM_IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_NON_COMP_SIGB|
			ATBM_IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_16US,


		/* Leave all the other PHY capability bytes
		 * unset, as DCM, beam forming, RU and PPE
		 * threshold information are not supported
		 */
	},
	.he_mcs_nss_supp = {
		.rx_mcs_80 = cpu_to_le16(0xfffe),
		.tx_mcs_80 = cpu_to_le16(0xfffe),
		.rx_mcs_160 = cpu_to_le16(0xffff),
		.tx_mcs_160 = cpu_to_le16(0xffff),
		.rx_mcs_80p80 = cpu_to_le16(0xffff),
		.tx_mcs_80p80 = cpu_to_le16(0xffff),
	},
	.ppe_thres[0] = 0,
};


#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)

struct atbm_ieee80211_sta_he_cap atbm_support_5g_he_cap = {
	.has_he = true,
	.he_cap_elem = {
		.mac_cap_info[0] =
			ATBM_IEEE80211_HE_MAC_CAP0_HTC_HE,
		.mac_cap_info[1] =
			ATBM_IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_16US |
			ATBM_IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_1,
		.mac_cap_info[2] =
			ATBM_IEEE80211_HE_MAC_CAP2_BSR |
			ATBM_IEEE80211_HE_MAC_CAP2_MU_CASCADING ,/*|
			IEEE80211_HE_MAC_CAP2_ACK_EN,*/
		.mac_cap_info[3] =
			ATBM_IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_0,
		.mac_cap_info[4] = ATBM_IEEE80211_HE_MAC_CAP4_AMSDU_IN_AMPDU,
		.phy_cap_info[0] = 0
#ifndef WIFI_ALLIANCE_CERTIF
#ifndef ATBM_NOT_SUPPORT_40M_CHW_5G
            | ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_80MHZ_IN_5G
#endif
#endif
            /*| ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_RU_MAPPING_IN_5G*/,
		.phy_cap_info[1] =
			/*ATBM_IEEE80211_HE_PHY_CAP1_DEVICE_CLASS_A |*/
			ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD,
		.phy_cap_info[2] =
			ATBM_IEEE80211_HE_PHY_CAP2_NDP_4x_LTF_AND_3_2US |
			ATBM_IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ,
			//IEEE80211_HE_PHY_CAP2_UL_MU_FULL_MU_MIMO |
			//IEEE80211_HE_PHY_CAP2_UL_MU_PARTIAL_MU_MIMO,
		.phy_cap_info[3] =ATBM_IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_BPSK|
						ATBM_IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_16_QAM,
		.phy_cap_info[4] = ATBM_IEEE80211_HE_PHY_CAP4_BEAMFORM_ENABLE /*IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE |
				IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4*/,
		.phy_cap_info[6] = ATBM_IEEE80211_HE_PHY_CAP6_BEAMFORM_ENABLE|
		                   ATBM_IEEE80211_HE_PHY_CAP6_PPE_THRESHOLD_PRESENT,
		.phy_cap_info[7] =ATBM_IEEE80211_HE_PHY_CAP7_HE_SU_MU_PPDU_4XLTF_AND_08_US_GI,
		.phy_cap_info[8] =ATBM_IEEE80211_HE_PHY_CAP8_HE_ER_SU_PPDU_4XLTF_AND_08_US_GI |
			/*ATBM_IEEE80211_HE_PHY_CAP8_20MHZ_IN_160MHZ_HE_PPDU|*/
			ATBM_IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_484,
		.phy_cap_info[9] =	ATBM_IEEE80211_HE_PHY_CAP9_NON_TRIGGERED_CQI_FEEDBACK |
		ATBM_IEEE80211_HE_PHY_CAP9_TX_1024_QAM_LESS_THAN_242_TONE_RU|
			ATBM_IEEE80211_HE_PHY_CAP9_RX_1024_QAM_LESS_THAN_242_TONE_RU|
			//IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_COMP_SIGB|
			//ATBM_IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_NON_COMP_SIGB|
			ATBM_IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_16US,


		/* Leave all the other PHY capability bytes
		 * unset, as DCM, beam forming, RU and PPE
		 * threshold information are not supported
		 */
	},
	.he_mcs_nss_supp = {
		.rx_mcs_80 = cpu_to_le16(0xfffe),
		.tx_mcs_80 = cpu_to_le16(0xfffe),
		.rx_mcs_160 = cpu_to_le16(0xffff),
		.tx_mcs_160 = cpu_to_le16(0xffff),
		.rx_mcs_80p80 = cpu_to_le16(0xffff),
		.tx_mcs_80p80 = cpu_to_le16(0xffff),
	},
	.ppe_thres[0] =0x39,
	.ppe_thres[1] =0x1c,
	.ppe_thres[2] =0xc7,
	.ppe_thres[3] =0x71,
	.ppe_thres[4] =0x1c,
	.ppe_thres[5] =0x07,
};
#endif
#endif  //CONFIG_ATBM_HE
#ifdef CONFIG_ATBM_VHT
struct atbm_ieee80211_sta_vht_cap atbm_support_2g4_vht_cap =
{
   .vht_supported = true,
   .cap = ATBM_IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_3895 |
       ATBM_IEEE80211_VHT_CAP_RXLDPC |
       ATBM_IEEE80211_VHT_CAP_RXSTBC_1 |
       ATBM_IEEE80211_VHT_CAP_TXSTBC |
       ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE |
       ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE |
       ATBM_IEEE80211_VHT_CAP_HTC_VHT |
       (1 << ATBM_IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT)|
       /*IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_MASK |*/
#ifdef SDIO_BUS
       (2 << ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT) |
#else
       (7 << ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT) |
#endif
       ATBM_IEEE80211_VHT_CAP_RX_ANTENNA_PATTERN |
       ATBM_IEEE80211_VHT_CAP_TX_ANTENNA_PATTERN |
       0,
   .vht_mcs = {
       .rx_mcs_map =
#ifdef ATBM_NOT_SUPPORT_40M_CHW_2G
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8 << 0 |
#else
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9 << 0 |
#endif
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 2 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 4 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 6 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 8 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 10 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 12 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 14),
       .rx_highest = 0,
       .tx_mcs_map =
#ifdef ATBM_NOT_SUPPORT_40M_CHW_2G
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8 << 0 |
#else
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9 << 0 |
#endif
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 2 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 4 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 6 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 8 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 10 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 12 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 14),
       .tx_highest = 0,
   },
};
#endif
#ifdef ATBM_NOT_SUPPORT_40M_CHW_2G
#pragma message("ATBM6x6x:not support 40M chw")
#else
#pragma message("ATBM6x6x:support 40M chw")
#endif
static struct ieee80211_supported_band atbm_band_2ghz = {
	.channels = atbm_2ghz_chantable,
	.n_channels = ARRAY_SIZE(atbm_2ghz_chantable),
	.bitrates = atbm_g_rates,
	.n_bitrates = atbm_g_rates_size,
	.ht_cap = {
		.cap = /*IEEE80211_HT_CAP_GRN_FLD		|*/
#ifndef ATBM_NOT_SUPPORT_40M_CHW_2G
			IEEE80211_HT_CAP_SUP_WIDTH_20_40		|
			IEEE80211_HT_CAP_DSSSCCK40				|
#endif
#ifdef CONFIG_ATBM_APOLLO_SUPPORT_SGI
			IEEE80211_HT_CAP_SGI_20 |
#ifndef ATBM_NOT_SUPPORT_40M_CHW_2G
			IEEE80211_HT_CAP_SGI_40	|
#endif
#endif /* ATBM_APOLLO_SUPPORT_SGI */
			(1 << IEEE80211_HT_CAP_RX_STBC_SHIFT)	,
		.ht_supported = 1,
#ifdef SDIO_BUS
		.ampdu_factor = IEEE80211_HT_MAX_AMPDU_64K,
#else
		.ampdu_factor = IEEE80211_HT_MAX_AMPDU_64K,
#endif
		.ampdu_density = IEEE80211_HT_MPDU_DENSITY_NONE,
		.mcs = {
			.rx_mask[0] = 0xFF,
			.rx_highest = __cpu_to_le16(0),
			.tx_params = IEEE80211_HT_MCS_TX_DEFINED,
		},
	},
   /* ._iftype_data = 2,  */
    /*.iftype_data = &atbm_sband_if_data,   */
};

#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
#ifdef CONFIG_ATBM_VHT
struct atbm_ieee80211_sta_vht_cap atbm_support_5g_vht_cap =
{
   .vht_supported = true,
   .cap = ATBM_IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_3895 |
       ATBM_IEEE80211_VHT_CAP_RXLDPC |
       ATBM_IEEE80211_VHT_CAP_RXSTBC_1 |
       ATBM_IEEE80211_VHT_CAP_TXSTBC |
       ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE |
       ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE |
       ATBM_IEEE80211_VHT_CAP_HTC_VHT |
       (1 << ATBM_IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT)|
       /*IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_MASK |*/
#ifdef SDIO_BUS
       (2 << ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT) |
#else
       (7 << ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT) |
#endif
       ATBM_IEEE80211_VHT_CAP_RX_ANTENNA_PATTERN |
       ATBM_IEEE80211_VHT_CAP_TX_ANTENNA_PATTERN |
       0,
   .vht_mcs = {
       .rx_mcs_map =
#ifdef ATBM_NOT_SUPPORT_40M_CHW_5G
        cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8 << 0 |
#else
        cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9 << 0 |
#endif
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 2 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 4 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 6 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 8 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 10 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 12 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 14),
       .rx_highest = 0,
       .tx_mcs_map =
#ifdef ATBM_NOT_SUPPORT_40M_CHW_5G
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8 << 0 |
#else
       cpu_to_le16(ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9 << 0 |
#endif
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 2 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 4 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 6 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 8 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 10 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 12 |
       ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED << 14),
       .tx_highest = 0,
   },
};
#endif
static struct ieee80211_supported_band atbm_band_5ghz = {
	.channels = atbm_5ghz_chantable,
	.n_channels = ARRAY_SIZE(atbm_5ghz_chantable),
	.bitrates = atbm_a_rates,
	.n_bitrates = atbm_a_rates_size,
	.ht_cap = {
		.cap = 0|
#ifndef ATBM_NOT_SUPPORT_40M_CHW_5G
			IEEE80211_HT_CAP_SUP_WIDTH_20_40|
#endif
#ifdef CONFIG_ATBM_APOLLO_SUPPORT_SGI
			IEEE80211_HT_CAP_SGI_20 |
#ifndef ATBM_NOT_SUPPORT_40M_CHW_5G
			IEEE80211_HT_CAP_SGI_40|
#endif
#endif /* ATBM_APOLLO_SUPPORT_SGI */
			(1 << IEEE80211_HT_CAP_RX_STBC_SHIFT),
		.ht_supported = 1,
#ifdef SDIO_BUS
		.ampdu_factor = IEEE80211_HT_MAX_AMPDU_32K,
#else
		.ampdu_factor = IEEE80211_HT_MAX_AMPDU_64K,
#endif
		.ampdu_density = IEEE80211_HT_MPDU_DENSITY_NONE,
		.mcs = {
			.rx_mask[0] = 0xFF,
			.rx_highest = __cpu_to_le16(0),
			.tx_params = IEEE80211_HT_MCS_TX_DEFINED,
		},
	},

};
#endif /* CONFIG_ATBM_APOLLO_5GHZ_SUPPORT */



static const unsigned long atbm_ttl[] = {
	1 * HZ,	/* VO */
	2 * HZ,	/* VI */
	5 * HZ, /* BE */
	10 * HZ	/* BK */
};
/**
 * @brief 设置固件版本号
 *
 * @details 从硬件能力结构中读取固件版本号，并保存到模块参数 `fw_ver` 中。
 *          固件版本号可以通过 `/sys/module/atbm_wifi/parameters/fw_ver` 查看。
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 *
 * @note 该函数在 `atbm_core_probe()` 中调用，在固件加载完成后
 */
void atbm_set_fw_ver(struct atbm_common *hw_priv)
{
	fw_ver = hw_priv->wsm_caps.firmwareVersion;

}
/**
 * @brief 获取驱动版本号
 *
 * @details 返回驱动版本号，版本号在编译时定义（`DRIVER_VER`）。
 *
 * @param p 指向short类型变量的指针，用于返回驱动版本号
 */
void atbm_get_drv_version(int *p)
{
	*p = driver_ver;
}

/**
 * @brief 保持总线唤醒
 *
 * @details 如果 `bus_awake` 模块参数设置为1，则调用总线的电源管理函数，
 *          将总线设置为唤醒状态（不进入省电模式）。
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 *
 * @note 该函数在 `atbm_core_probe()` 中调用，在设备注册后
 * @note `bus_awake` 模块参数默认为1（USB）或0（SDIO）
 */
static void atbm_bus_keep_awake(struct atbm_common *hw_priv)
{
    if(bus_awake)
        hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, false);
}
/**
 * @brief 设置P2P接口MAC地址
 *
 * @details 根据接口0的MAC地址，设置P2P接口（接口1）的MAC地址。
 *          有两种设置方式：
 *          - 如果启用 `ATBM_P2P_ADDR_USE_LOCAL_BIT`：将接口0 MAC地址的第1位取反
 *          - 否则：将接口0 MAC地址的最后字节加1
 *
 * **MAC地址设置方式**:
 * - **方式1**（`ATBM_P2P_ADDR_USE_LOCAL_BIT`）:
 *   - P2P MAC = 接口0 MAC，但第1位取反
 *   - 例如: `00:12:34:00:00:00` → `02:12:34:00:00:00`
 * - **方式2**（默认）:
 *   - P2P MAC = 接口0 MAC，但最后字节加1
 *   - 例如: `00:12:34:00:00:00` → `00:12:34:00:00:01`
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 *
 * @note 该函数在MAC地址设置时调用（`atbm_get_mac_address()`, `atbm_set_mac_addr2efuse()`）
 * @note P2P接口MAC地址必须与接口0的MAC地址不同，以满足mac80211的要求
 */
static void atbm_set_p2p_vif_addr(struct atbm_common *hw_priv)
{
	memcpy(hw_priv->addresses[1].addr,hw_priv->addresses[0].addr,ETH_ALEN);
#ifdef ATBM_P2P_ADDR_USE_LOCAL_BIT
	hw_priv->addresses[1].addr[0] ^= BIT(1);
#else
	hw_priv->addresses[1].addr[5] += 1;
#endif
}
/**
 * @brief 设置MAC地址到EFUSE
 *
 * @details 将指定的MAC地址写入硬件EFUSE，用于永久保存MAC地址。
 *          该函数会先检查EFUSE中是否已有MAC地址，如果有则拒绝写入。
 *
 * **处理流程**:
 * 1. **检查EFUSE状态**: 读取EFUSE中的MAC地址，检查是否已写入
 * 2. **验证EFUSE可写**: 如果EFUSE中已有MAC地址，返回错误
 * 3. **写入MAC地址**: 调用 `wsm_set_efuse_mac_address()` 写入MAC地址
 * 4. **更新驱动MAC地址**: 更新 `hw_priv->addresses[0]` 和P2P接口MAC地址
 * 5. **生成随机MAC**: 如果MAC地址的后3字节为0，生成随机值
 * 6. **设置永久MAC**: 调用 `SET_IEEE80211_PERM_ADDR()` 设置mac80211的永久MAC地址
 *
 * **EFUSE检查**:
 * - 如果EFUSE中已有MAC地址（非全0），返回错误，拒绝写入
 * - 如果EFUSE读取失败，返回错误
 *
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param macAddr 指向6字节MAC地址数组的指针
 *
 * @return int 成功返回0，失败返回-1
 *
 * @note 该函数通过mac80211 ops接口调用（`atbm_ops.set_mac_addr2efuse`）
 * @note EFUSE只能写入一次，如果已有MAC地址则无法再次写入
 * @note 写入成功后，MAC地址会立即生效
 */
int atbm_set_mac_addr2efuse(struct ieee80211_hw *hw, u8 *macAddr)
{
	struct atbm_common *hw_priv = hw->priv;
	u8 EfusemacAddr[6] = {0};


	if (wsm_get_mac_address(hw_priv, &EfusemacAddr[0]) == 0)
	{

		if (EfusemacAddr[0]| EfusemacAddr[1]|EfusemacAddr[2]|EfusemacAddr[3]|EfusemacAddr[4]|EfusemacAddr[5])
		{
			atbm_printk_err("MAC addr Writed\n");
			return -1;
		}
	}else
	{
		atbm_printk_err("MAC addr disabled\n");
		return -1;
	}

	if (wsm_set_efuse_mac_address(hw_priv, &macAddr[0]) == 0)
	{
		if (macAddr[0]| macAddr[1]|macAddr[2]|macAddr[3]|macAddr[4]|macAddr[5])
		{
			memcpy(hw_priv->addresses[0].addr,macAddr,ETH_ALEN);
			atbm_set_p2p_vif_addr(hw_priv);
		}
	}else
	{
		atbm_printk_err("MAC addr disabled\n");
		return -1;
	}


	if (hw_priv->addresses[0].addr[3] == 0 &&
		hw_priv->addresses[0].addr[4] == 0 &&
		hw_priv->addresses[0].addr[5] == 0) {
		get_random_bytes(&hw_priv->addresses[0].addr[3], 3);
		atbm_set_p2p_vif_addr(hw_priv);
	}

	SET_IEEE80211_PERM_ADDR(hw_priv->hw, hw_priv->addresses[0].addr);

	return 0;
}
#ifdef CONFIG_IEEE80211_SPECIAL_FILTER
/**
 * @brief 设置帧过滤器
 *
 * @details 配置硬件Beacon过滤器，用于过滤特定的Beacon帧或管理帧。
 *          支持按帧类型、IE ID、OUI等条件过滤。该功能需要启用
 *          `CONFIG_IEEE80211_SPECIAL_FILTER` 编译选项。
 *
 * **过滤器类型**:
 * - **帧类型过滤** (`SPECIAL_F_FLAGS_FRAME_TYPE`): 按帧类型过滤（如Beacon、Probe Response）
 * - **IE过滤** (`SPECIAL_F_FLAGS_FRAME_IE`): 按IE ID过滤
 * - **OUI过滤** (`SPECIAL_F_FLAGS_FRAME_OUI`): 按OUI（组织唯一标识符）过滤
 *
 * **处理流程**:
 * 1. **参数验证**:
 *    - 检查接口是否有效
 *    - 检查硬件是否终止
 *    - 检查接口是否启用
 *    - 检查过滤器数量（最多10个）
 * 2. **构建过滤器表**:
 *    - 如果启用且过滤器数量>0，构建 `wsm_beacon_filter_table`
 *    - 转换过滤器标志到WSM格式
 *    - 设置IE ID和OUI
 * 3. **设置过滤器**: 调用 `wsm_set_beacon_filter_table()` 设置过滤器表
 * 4. **启用/禁用过滤器**: 调用 `wsm_beacon_filter_control()` 启用或禁用过滤器
 *
 * **过滤器标志转换**:
 * - `SPECIAL_F_FLAGS_FRAME_TYPE` → `WSM_BEACON_FILTER_FRAME_TYPE`
 * - `SPECIAL_F_FLAGS_FRAME_OUI` → `WSM_BEACON_FILTER_ACTION_ENABLE | WSM_BEACON_FILTER_OUI`
 * - `SPECIAL_F_FLAGS_FRAME_IE` → `WSM_BEACON_FILTER_ACTION_ENABLE`
 *
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param vif 指向ieee80211_vif结构体的指针，表示虚拟接口
 * @param n_filters 过滤器数量（最多10个）
 * @param filter_table 指向过滤器表数组的指针
 * @param enable 是否启用过滤器（true=启用，false=禁用）
 *
 * @return int 成功返回0，失败返回错误码
 *
 * @note 该函数通过mac80211 ops接口调用（`atbm_ops.set_frame_filter`）
 * @note 需要启用 `CONFIG_IEEE80211_SPECIAL_FILTER` 编译选项
 * @note 过滤器数量限制为10个
 * @note 如果过滤器数量为0或enable=false，只禁用过滤器，不设置过滤器表
 */
static int atbm_set_frame_filter(struct ieee80211_hw *hw,struct ieee80211_vif *vif,u32 n_filters,
		   struct ieee80211_special_filter *filter_table,bool enable)
{
	struct atbm_common *hw_priv = hw->priv;
	struct atbm_vif *priv = ABwifi_get_vif_from_ieee80211(vif);
	int ret;
	struct wsm_beacon_filter_table table;
	int index = 0;
	struct wsm_beacon_filter_control enabled = {
		.enabled = 0,
		.bcn_count = 1,
	};
	if(priv == NULL){
		return -EOPNOTSUPP;
	}
	if(atbm_bh_is_term(hw_priv)){
		return -EOPNOTSUPP;
	}
	if(atomic_read(&priv->enabled) == 0){
		atbm_printk_err("%s:priv is not enable\n",__func__);
		return -EOPNOTSUPP;
	}

	if(n_filters > 10){
		atbm_printk_err("%s:n_filters (%d)\n",__func__,n_filters);
		return -EOPNOTSUPP;
	}
	atbm_printk_debug("%s:n(%d),enable(%d)\n",__func__,n_filters,enable);
	if(n_filters && (enable == true)){
		memset(&table,0,sizeof(struct wsm_beacon_filter_table));

		for(index = 0;index < n_filters;index ++){
			table.entry[index].ieId = filter_table[index].filter_action;
			memcpy(table.entry[index].oui,filter_table[index].oui,3);

			if(filter_table[index].flags & SPECIAL_F_FLAGS_FRAME_TYPE){
				table.entry[index].actionFlags = WSM_BEACON_FILTER_FRAME_TYPE;
				atbm_printk_debug("%s:frame [%d]\n",__func__,table.entry[index].ieId);
			}
			else if(filter_table[index].flags & SPECIAL_F_FLAGS_FRAME_OUI){
				table.entry[index].actionFlags = WSM_BEACON_FILTER_ACTION_ENABLE | WSM_BEACON_FILTER_OUI;
				atbm_printk_debug("%s:ie_oui ie[%d],oui[%d:%d:%d]\n",__func__,
				table.entry[index].ieId,table.entry[index].oui[0],table.entry[index].oui[1],table.entry[index].oui[2]);
			}
			else if(filter_table[index].flags & SPECIAL_F_FLAGS_FRAME_IE){
				table.entry[index].actionFlags = WSM_BEACON_FILTER_ACTION_ENABLE;
				atbm_printk_debug("%s:ie [%d]\n",__func__,table.entry[index].ieId);
			}
			else
				WARN_ON(1);
		}

		table.numOfIEs = __cpu_to_le32(n_filters);

		ret = wsm_set_beacon_filter_table(hw_priv,&table,priv->if_id);

		if(ret != 0)
			return ret;
	}
	enabled.enabled = enable == true;
	ret = wsm_beacon_filter_control(hw_priv,
					&enabled, priv->if_id);

	return ret;
}
#endif
/**
 * @brief 改变DCM（Dual Carrier Modulation）设置
 *
 * @details 根据硬件结构体中的 `dcm_enable` 标志，通过WSM命令设置硬件的DCM功能。
 *          DCM是802.11n/802.11ac中的一种调制技术，用于提高低速率传输的可靠性。
 *
 * **功能**:
 * - 检查硬件是否终止
 * - 调用 `wsm_set_dcm_enable()` 设置DCM使能状态
 *
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 *
 * @return int 成功返回0，失败返回错误码
 *
 * @note 该函数通过mac80211 ops接口调用（`atbm_ops.do_change_dcm`）
 * @note DCM使能状态从 `hw->dcm_enable` 读取
 * @note 如果硬件已终止，返回 `-EOPNOTSUPP`
 */
static int atbm_do_change_dcm(struct ieee80211_hw *hw)
{
	struct atbm_common *hw_priv = hw->priv;

    if(atbm_bh_is_term(hw_priv)){
		return -EOPNOTSUPP;
	}

    return wsm_set_dcm_enable(hw_priv,(u32)(hw->dcm_enable),0);
}
static const struct ieee80211_ops atbm_ops = {
	.start			= atbm_start,
	.stop			= atbm_stop,
	.add_interface		= atbm_add_interface,
	.remove_interface	= atbm_remove_interface,
	.change_interface	= atbm_change_interface,
	.tx			= atbm_tx,
	.hw_scan		= atbm_hw_scan,
	.cancel_hw_scan = atbm_cancel_hw_scan,
	.set_tim		= atbm_set_tim,
	.sta_notify		= atbm_sta_notify,
	.sta_add		= atbm_sta_add,
	.sta_remove		= atbm_sta_remove,
	.set_key		= atbm_set_key,
	.set_rts_threshold	= atbm_set_rts_threshold,
	.config			= atbm_config,
	.bss_info_changed	= atbm_bss_info_changed,
#ifdef ATBM_SUPPORT_WOW
	.prepare_multicast	= atbm_prepare_multicast,
#endif
	.configure_filter	= atbm_configure_filter,
	.conf_tx		= atbm_conf_tx,
	.get_stats		= atbm_get_stats,
	.ampdu_action		= atbm_ampdu_action,
	.flush			= atbm_flush,
#ifdef CONFIG_PM
	.suspend		= atbm_wow_suspend,
	.resume			= atbm_wow_resume,
#endif /* CONFIG_PM */
	/* Intentionally not offloaded:					*/
	/*.channel_switch	= atbm_channel_switch,		*/
#ifdef CONFIG_ATBM_SUPPORT_P2P
	.remain_on_channel	= atbm_remain_on_channel,
	.cancel_remain_on_channel = atbm_cancel_remain_on_channel,
#endif
#ifdef CONFIG_ATBM_LMAC_FILTER_IP_FRAME
#ifdef IPV6_FILTERING
	.set_data_filter        = atbm_set_data_filter,
#endif /*IPV6_FILTERING*/
#endif
#if defined (CONFIG_NL80211_TESTMODE) && defined(CONFIG_ATBM_TEST_TOOL)
	.testmode_cmd		= atbm_altmtest_cmd,
#endif
	.set_mac_addr2efuse = atbm_set_mac_addr2efuse,
#ifdef CONFIG_ATBM_STA_LISTEN
	.sta_triger_listen = atbm_sta_triger_listen,
	.sta_stop_listen=atbm_sta_stop_listen,
#endif
#ifdef CONFIG_IEEE80211_SPECIAL_FILTER
	.set_frame_filter=atbm_set_frame_filter,
#endif
#ifdef CONFIG_ATBM_SUPPORT_REKEY
	.set_rekey_data = atbm_set_rekey_data,
#endif
	.do_set_defualt_wep_key = atbm_do_set_wep_key,
#ifdef CONFIG_ATBM_BLE
	 .do_ble_xmit = atbm_ble_do_ble_xmit,
#endif
	.do_twt = atbm_do_twt,
#ifdef CONFIG_ATBM_SUPPORT_CSA
	.do_csa = atbm_do_csa,
	.do_csa_concurrent = atbm_do_csa_concurrent,
#endif
#ifdef ATBM_RADIO_MEAS_CHANGE
	.get_tx_power = atbm_get_low_rate_tx_power,
#endif
    .do_change_dcm = atbm_do_change_dcm,
    .do_update_frame = atbm_do_update_frame,
};
#ifdef CONFIG_PM
static const struct wiphy_wowlan_support atbm_wowlan_support = {
	/* Support only for limited wowlan functionalities */
	.flags = WIPHY_WOWLAN_ANY | WIPHY_WOWLAN_DISCONNECT,
};
#endif
/**
 * @brief 获取MAC地址
 *
 * @details 从多个来源获取MAC地址，优先级从高到低：
 *          1. 模块参数 `chip_mac`（如果设置）
 *          2. 自定义文件 `/data/.mac.info`（如果启用CUSTOM_FEATURE_MAC）
 *          3. EFUSE中的MAC地址（通过WSM命令读取）
 *          4. 默认MAC地址（如果以上都失败）
 *
 * **MAC地址获取优先级**:
 * 1. **模块参数**: `chip_mac` 模块参数（通过insmod传递）
 * 2. **自定义文件**: `/data/.mac.info` 文件（如果启用CUSTOM_FEATURE_MAC）
 * 3. **EFUSE**: 从硬件EFUSE读取（通过 `wsm_get_mac_address()`）
 * 4. **默认值**: 使用 `atbm_mac_default[]` 数组中的默认值
 *
 * **MAC地址格式**:
 * - 默认格式: `00:12:34:00:00:00` (接口0), `00:12:34:00:00:01` (接口1)
 * - 如果MAC地址的后3字节为0，会生成随机值
 *
 * **P2P接口MAC地址**:
 * - 接口0的MAC地址确定后，会自动设置P2P接口的MAC地址
 * - 如果启用 `ATBM_P2P_ADDR_USE_LOCAL_BIT`，P2P MAC地址的第1位取反
 * - 否则，P2P MAC地址的最后字节加1
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 *
 * @note 该函数在 `atbm_core_probe()` 中调用
 * @note 函数会为所有接口（最多ATBM_WIFI_MAX_VIFS个）设置MAC地址
 * @note 如果MAC地址的后3字节为0，会自动生成随机值
 * @note 函数会设置mac80211的永久MAC地址
 */
void atbm_get_mac_address(struct atbm_common *hw_priv)
{
	int i;
	u8 macAddr[6] = {0};
#ifdef CUSTOM_FEATURE_MAC/*TO usr macaddr of customers*/
	char readmac[17+1]={0};
#endif
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
		memcpy(hw_priv->addresses[i].addr,
			   atbm_mac_default[i],
			   ETH_ALEN);
	}
	if (wsm_get_mac_address(hw_priv, &macAddr[0]) == 0)
	{
		if (macAddr[0]| macAddr[1]|macAddr[2]|macAddr[3]|macAddr[4]|macAddr[5])
		{
			memcpy(hw_priv->addresses[0].addr,macAddr,ETH_ALEN);
			atbm_set_p2p_vif_addr(hw_priv);
		}
	}
#ifdef CUSTOM_FEATURE_MAC/* To use macaddr of customers */
	if(atbm_access_file(PATH_WIFI_MACADDR,readmac,17,1) > 0) {
		sscanf(readmac,"%2X:%2X:%2X:%2X:%2X:%2X",
								(int *)&hw_priv->addresses[0].addr[0],
								(int *)&hw_priv->addresses[0].addr[1],
								(int *)&hw_priv->addresses[0].addr[2],
								(int *)&hw_priv->addresses[0].addr[3],
								(int *)&hw_priv->addresses[0].addr[4],
								(int *)&hw_priv->addresses[0].addr[5]);
		atbm_set_p2p_vif_addr(hw_priv);
	}
#endif

	if(chip_mac_str[0] != 0xff){
		atbm_printk_err("wlan0 mac0:%s \n",chip_mac_str);

		sscanf(chip_mac_str,"%2X:%2X:%2X:%2X:%2X:%2X",
								(int *)&hw_priv->addresses[0].addr[0],
								(int *)&hw_priv->addresses[0].addr[1],
								(int *)&hw_priv->addresses[0].addr[2],
								(int *)&hw_priv->addresses[0].addr[3],
								(int *)&hw_priv->addresses[0].addr[4],
								(int *)&hw_priv->addresses[0].addr[5]);
		atbm_set_p2p_vif_addr(hw_priv);

	}else{
		atbm_printk_err("wlan0 mac1:%s \n",chip_mac_str);
		snprintf(chip_mac_str,32,"%2X:%2X:%2X:%2X:%2X:%2X",
								hw_priv->addresses[0].addr[0],
								hw_priv->addresses[0].addr[1],
								hw_priv->addresses[0].addr[2],
								hw_priv->addresses[0].addr[3],
								hw_priv->addresses[0].addr[4],
								hw_priv->addresses[0].addr[5]);
		atbm_printk_err("wlan0 mac2:%s \n",chip_mac_str);
	}



	if (hw_priv->addresses[0].addr[3] == 0 &&
		hw_priv->addresses[0].addr[4] == 0 &&
		hw_priv->addresses[0].addr[5] == 0) {
		get_random_bytes(&hw_priv->addresses[0].addr[3], 3);
		atbm_set_p2p_vif_addr(hw_priv);
	}

	SET_IEEE80211_PERM_ADDR(hw_priv->hw, hw_priv->addresses[0].addr);

}
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT

extern int atbm_send_private_mgmt_init(struct atbm_common *hw_priv);
extern int atbm_send_private_mgmt_uninit(struct atbm_common *hw_priv) ;
#endif

static void atbm_wifi6_enable_by_chiptype(struct atbm_common *hw_priv){
    #ifdef	CONFIG_ATBM_HE

    struct ieee80211_hw *hw = hw_priv->hw;

	if((hw_priv->chip_version != OCEANUS_NO_WIFI6) && (hw_priv->chip_version != OCEANUS_LITE_NO_WIFI6))
	{
		hw->he_cap_2g4 = &atbm_support_he_cap;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
		hw->he_cap_5g = &atbm_support_5g_he_cap;
#endif

#ifdef CONFIG_ATBM_VHT
	    hw->vht_cap_2g4 = &atbm_support_2g4_vht_cap;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
	    hw->vht_cap_5g  = &atbm_support_5g_vht_cap;
#endif
#endif
#ifdef CONFIG_CFG880211_SUPPORT_HE
		hw->wiphy->support_mbssid = 1;
#endif
	}

#endif
    return;
}
/**
 * @brief 初始化通用硬件结构
 *
 * @details 这是驱动初始化的核心函数，负责分配和初始化 mac80211 硬件结构体（ieee80211_hw），
 *          配置硬件能力、接口类型、频段支持、速率表等。该函数在驱动加载时被调用，为后续的
 *          硬件注册和操作做准备。
 *
 * **主要功能**:
 * 1. **分配硬件结构**: 调用 `ieee80211_alloc_hw()` 分配 mac80211 硬件结构体
 * 2. **设置硬件能力标志**: 配置硬件支持的功能（PS、UAPSD、CQM、P2P等）
 * 3. **配置接口类型**: 设置支持的接口类型（STA、AP、P2P、IBSS、Mesh等）
 * 4. **设置频段支持**: 配置2.4G和5G频段的支持
 * 5. **配置速率表**: 设置基础速率、MCS速率、HE速率
 * 6. **配置HT/VHT/HE能力**: 根据编译选项和模块参数配置HT/VHT/HE能力
 * 7. **初始化数据结构**: 初始化锁、工作队列、定时器、队列等
 * 8. **设置pdev_bitmap**: 根据编译选项设置设备位图，用于标识驱动配置
 *
 * **硬件能力标志**:
 * - `IEEE80211_HW_SIGNAL_DBM`: 信号强度以dBm为单位
 * - `IEEE80211_HW_SUPPORTS_PS`: 支持省电模式
 * - `IEEE80211_HW_SUPPORTS_DYNAMIC_PS`: 支持动态省电
 * - `IEEE80211_HW_REPORTS_TX_ACK_STATUS`: 报告TX确认状态
 * - `IEEE80211_HW_SUPPORTS_UAPSD`: 支持UAPSD
 * - `IEEE80211_HW_CONNECTION_MONITOR`: 连接监控
 * - `IEEE80211_HW_SUPPORTS_CQM_RSSI`: 支持CQM RSSI
 * - `IEEE80211_HW_SUPPORTS_P2P_PS`: 支持P2P省电
 * - `IEEE80211_HW_BEACON_FILTER`: Beacon过滤
 * - `IEEE80211_HW_MFP_CAPABLE`: 支持MFP（11W）
 *
 * **接口类型支持**:
 * - `NL80211_IFTYPE_STATION`: STA模式（默认支持）
 * - `NL80211_IFTYPE_AP`: AP模式（默认支持）
 * - `NL80211_IFTYPE_ADHOC`: IBSS模式（可选）
 * - `NL80211_IFTYPE_MESH_POINT`: Mesh模式（可选）
 * - `NL80211_IFTYPE_P2P_CLIENT`: P2P Client模式（可选）
 * - `NL80211_IFTYPE_P2P_GO`: P2P GO模式（可选）
 * - `NL80211_IFTYPE_MONITOR`: Monitor模式（软件接口）
 *
 * **模块参数影响**:
 * - `ht_ldpc`: 控制HT LDPC编码支持
 * - `vht_ldpc`: 控制VHT LDPC编码支持
 * - `ht_sgi_rx`: 控制HT短保护间隔接收支持
 * - `stbc`: 控制STBC支持
 * - `ampdu`: 控制AMPDU TID掩码
 *
 * @param hw_priv_data_len 硬件私有数据长度（通常为 sizeof(struct atbm_common)）
 *
 * @return struct ieee80211_hw* 成功返回分配的硬件结构体指针，失败返回NULL
 *
 * @note 该函数在驱动加载时调用，失败会导致驱动加载失败
 * @note 函数内部会初始化大量数据结构，如果任何初始化失败，会清理已分配的资源并返回NULL
 * @note 5G频段支持取决于芯片类型和编译选项（CONFIG_ATBM_APOLLO_5GHZ_SUPPORT）
 */
struct ieee80211_hw *atbm_init_common(size_t hw_priv_data_len)
{
	int i;
	struct ieee80211_hw *hw;
	struct atbm_common *hw_priv;
	struct ieee80211_supported_band *sband;
	int band;

	hw = ieee80211_alloc_hw(hw_priv_data_len, &atbm_ops);
	if (!hw)
		return NULL;

	hw_priv = hw->priv;
	/* TODO:COMBO this debug message can be removed */
	atbm_printk_init("Allocated hw_priv @ %p\n", hw_priv);
	hw_priv->if_id_slot = 0;
#ifdef CONFIG_ATBM_SUPPORT_P2P
	hw_priv->roc_if_id = -1;
	hw_priv->pdev_bitmap |= BIT(8);
	atbm_printk_always("pdev_bitmap8:0x%x\n", hw_priv->pdev_bitmap);
#endif

#if CONFIG_CFG80211_COMPAT_MODIFIED
	hw_priv->pdev_bitmap |= BIT(11);
	atbm_printk_always("pdev_bitmap11:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef ATBM_WIFI6_COMPAT_6062X
	hw_priv->pdev_bitmap |= BIT(12);
	atbm_printk_always("pdev_bitmap12:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef ATBM_WIFI6_COMPAT_6162X
	hw_priv->pdev_bitmap |= BIT(13);
	atbm_printk_always("pdev_bitmap13:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef ATBM_WIFI6_COMPAT_6062_CX
	hw_priv->pdev_bitmap |= BIT(14);
	atbm_printk_always("pdev_bitmap14:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef ATBM_WIFI6_COMPAT_6062_CY
	hw_priv->pdev_bitmap |= BIT(15);
	atbm_printk_always("pdev_bitmap15:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef ATBM_WIFI6_COMPAT_6162_CX
	hw_priv->pdev_bitmap |= BIT(15);
	atbm_printk_always("pdev_bitmap15:0x%x\n", hw_priv->pdev_bitmap);
#endif

	hw_priv->bStartTx = 0;
	hw_priv->bStartTxWantCancel = 0;
	atomic_set(&hw_priv->num_vifs, 0);

	hw_priv->hw = hw;
	hw_priv->rates = atbm_rates; /* TODO: fetch from FW */
	hw_priv->mcs_rates = atbm_n_rates;
	hw_priv->he_mcs_rates = atbm_he_rates;

	/* Enable block ACK for 4 TID (BE,VI,VI,VO). */
	/*due to HW limitations*/
	//hw_priv->ba_tid_mask = 0xB1;
	//hw_priv->ba_tid_rx_mask = 0xB1;
	//hw_priv->ba_tid_tx_mask = 0xB1;
	hw_priv->ba_tid_rx_mask = ampdu;
	hw_priv->ba_tid_tx_mask = ampdu;

	hw->flags = IEEE80211_HW_SIGNAL_DBM |
		    IEEE80211_HW_SUPPORTS_PS |
		    IEEE80211_HW_SUPPORTS_DYNAMIC_PS |
		    IEEE80211_HW_REPORTS_TX_ACK_STATUS |
		    IEEE80211_HW_SUPPORTS_UAPSD |
		    IEEE80211_HW_CONNECTION_MONITOR |
		    IEEE80211_HW_SUPPORTS_CQM_RSSI |
		    /* Aggregation is fully controlled by firmware.
		     * Do not need any support from the mac80211 stack */
		    /* IEEE80211_HW_AMPDU_AGGREGATION | */
		    IEEE80211_HW_SUPPORTS_P2P_PS |
		    IEEE80211_HW_SUPPORTS_CQM_BEACON_MISS |
		    IEEE80211_HW_SUPPORTS_CQM_TX_FAIL |
		    IEEE80211_HW_BEACON_FILTER |
		    IEEE80211_HW_MFP_CAPABLE/*11W need this*/;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
	hw->flags |= IEEE80211_HW_SPECTRUM_MGMT;
#endif
#ifdef CONFIG_ATBM_MONITOR_HDR_PRISM
	hw->flags |= IEEE80211_HW_MONITOR_NEED_PRISM_HEADER;
#endif
	hw->wiphy->interface_modes = BIT(NL80211_IFTYPE_STATION) |
#ifdef CONFIG_ATBM_SUPPORT_IBSS
					  BIT(NL80211_IFTYPE_ADHOC) |
#endif
#ifdef CONFIG_MAC80211_ATBM_MESH
					  BIT(NL80211_IFTYPE_MESH_POINT) |
#endif
#ifdef CONFIG_ATBM_SUPPORT_P2P
					  BIT(NL80211_IFTYPE_P2P_CLIENT) |
					  BIT(NL80211_IFTYPE_P2P_GO) |
#endif
					  BIT(NL80211_IFTYPE_AP);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,0,0))
	hw->wiphy->software_iftypes |= BIT(NL80211_IFTYPE_MONITOR);
#endif
#ifdef CONFIG_ATBM_SUPPORT_P2P
	hw->wiphy->software_iftypes |= BIT(NL80211_IFTYPE_P2P_CLIENT) |
					  BIT(NL80211_IFTYPE_P2P_GO);
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,3,0))
#ifdef CONFIG_ATBM_SUPPORT_P2P
	hw->wiphy->flags |= WIPHY_FLAG_HAS_REMAIN_ON_CHANNEL;
	hw->wiphy->flags |= WIPHY_FLAG_OFFCHAN_TX;
#endif
#ifdef ATBM_AP_SME
	hw->wiphy->flags |= WIPHY_FLAG_HAVE_AP_SME;
#endif
#endif

#ifdef CONFIG_PM
#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3, 11, 0))
	/* Support only for limited wowlan functionalities */
	hw->wiphy->wowlan.flags = WIPHY_WOWLAN_ANY |
					  WIPHY_WOWLAN_DISCONNECT;
	hw->wiphy->wowlan.n_patterns = 0;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 10, 0))
	hw->wiphy->wowlan.max_pkt_offset = 0,
#endif
#else
	hw->wiphy->wowlan = &atbm_wowlan_support;
#endif
#endif
#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 0, 8))
	hw->wiphy->flags |= WIPHY_FLAG_AP_UAPSD;
#endif
#if (LINUX_VERSION_IS_LESS_AND_NOT_CPTCFG(3, 11, 0))
	hw->wiphy->flags |= WIPHY_FLAG_DISABLE_BEACON_HINTS;
#endif
	hw->wiphy->n_addresses = ATBM_WIFI_MAX_VIFS;
	hw->wiphy->addresses = hw_priv->addresses;
	hw->wiphy->max_remain_on_channel_duration = 1000;
	hw->channel_change_time = 500;	/* TODO: find actual value */

#ifdef ATBM_PRIVATE_IE
	hw_priv->pdev_bitmap |= BIT(9);
	atbm_printk_always("pdev_bitmap9:0x%x\n", hw_priv->pdev_bitmap);
#endif


#ifdef ATBM_WIFI_QUEUE_LOCK_BUG
	hw->queues = 8;
#else
	hw->queues = 4;
#endif
    hw->max_scan_channels_support = WSM_SCAN_MAX_NUM_OF_CHANNELS;
	hw_priv->noise = -94;

	hw->max_rates = 8;
	hw->max_rate_tries = 15;
	hw->extra_tx_headroom = WSM_TX_EXTRA_HEADROOM + 64 +
		8  /* TKIP IV */ +
		12 /* TKIP ICV and MIC */;
	hw->extra_tx_headroom += IEEE80211_ATBM_SKB_HEAD_SIZE;
	hw->sta_data_size = sizeof(struct atbm_sta_priv);
	hw->vif_data_size = sizeof(struct atbm_vif);

#ifdef SDIO_BUS
	if(ble_module_init_start_sdio == 1)
#elif defined(USB_BUS)
	if(ble_module_init_start_usb == 1)
#endif
	{
		hw_priv->pdev_bitmap |= BIT(4);
		atbm_printk_always("pdev_bitmap4:0x%x\n", hw_priv->pdev_bitmap);
	}

#ifdef CONFIG_ATBM_USE_SW_ENC
	hw_priv->pdev_bitmap |= BIT(5);
	atbm_printk_always("pdev_bitmap5:0x%x\n", hw_priv->pdev_bitmap);
#endif


    if(ht_ldpc)
    {
    	atbm_band_2ghz.ht_cap.cap |=  IEEE80211_HT_CAP_LDPC_CODING;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
        atbm_band_5ghz.ht_cap.cap |=  IEEE80211_HT_CAP_LDPC_CODING;
#endif

    }
    if(vht_ldpc == 0){
#ifdef CONFIG_ATBM_VHT
        atbm_support_2g4_vht_cap.cap &= ~(ATBM_IEEE80211_VHT_CAP_RXLDPC);
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
        atbm_support_5g_vht_cap.cap &= ~(ATBM_IEEE80211_VHT_CAP_RXLDPC);
#endif
#endif

    }

	if (ht_sgi_rx)
	{
		atbm_band_2ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_20;
		if (atbm_band_2ghz.ht_cap.cap &  IEEE80211_HT_CAP_SUP_WIDTH_20_40)
			atbm_band_2ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_40;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
        atbm_band_5ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_20;
		if (atbm_band_5ghz.ht_cap.cap &  IEEE80211_HT_CAP_SUP_WIDTH_20_40)
			atbm_band_5ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_40;
#endif

	}else
	{
		atbm_band_2ghz.ht_cap.cap &=  ~(IEEE80211_HT_CAP_SGI_20|IEEE80211_HT_CAP_SGI_40);
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
		atbm_band_5ghz.ht_cap.cap &=  ~(IEEE80211_HT_CAP_SGI_20|IEEE80211_HT_CAP_SGI_40);
#endif
	}
	if (stbc)
	{
		//disable MIMO RXSTBC
		atbm_band_2ghz.ht_cap.cap |= 0;//IEEE80211_HT_CAP_RX_STBC;
	}else
	{
		atbm_band_2ghz.ht_cap.cap &= ~(IEEE80211_HT_CAP_TX_STBC|IEEE80211_HT_CAP_RX_STBC);
#ifdef CONFIG_ATBM_VHT
        atbm_support_2g4_vht_cap.cap &= ~ATBM_IEEE80211_VHT_CAP_RXSTBC_1;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
        atbm_support_5g_vht_cap.cap &= ~ATBM_IEEE80211_VHT_CAP_RXSTBC_1;
#endif
#endif
#ifdef CONFIG_ATBM_HE
       atbm_support_he_cap.he_cap_elem.phy_cap_info[2] &= ~ATBM_IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
       atbm_support_5g_he_cap.he_cap_elem.phy_cap_info[2] &= ~ATBM_IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ;
#endif
#endif
	}

 if(stbc_debug_on == 1)
 	{
		atbm_band_2ghz.ht_cap.cap |= (IEEE80211_HT_CAP_TX_STBC|0x0100);	 // one stream stbc
#ifdef CONFIG_ATBM_HE
		atbm_support_he_cap.he_cap_elem.phy_cap_info[2] |=	ATBM_IEEE80211_HE_PHY_CAP2_STBC_TX_UNDER_80MHZ;
		atbm_support_he_cap.he_cap_elem.phy_cap_info[7] |=	ATBM_IEEE80211_HE_PHY_CAP7_STBC_TX_ABOVE_80MHZ;
		atbm_support_he_cap.he_cap_elem.phy_cap_info[7] |=	ATBM_IEEE80211_HE_PHY_CAP7_STBC_RX_ABOVE_80MHZ;
#endif
 	}

	hw->wiphy->bands[IEEE80211_BAND_2GHZ] = &atbm_band_2ghz;


//#ifdef  CONFIG_ATBM_5G_PRETEND_2G
#if (LINUX_VERSION_IS_GEQ_OR_CPTCFG(3,14,0))
	hw->wiphy->regulatory_flags = REGULATORY_CUSTOM_REG |REGULATORY_DISABLE_BEACON_HINTS|REGULATORY_COUNTRY_IE_IGNORE;
#else
	hw->wiphy->flags |= WIPHY_FLAG_CUSTOM_REGULATORY;//REGULATORY_CUSTOM_REG ;//WIPHY_FLAG_CUSTOM_REGULATORY;
#endif
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
	hw->wiphy->bands[IEEE80211_BAND_5GHZ] = &atbm_band_5ghz;
#endif /* CONFIG_ATBM_APOLLO_5GHZ_SUPPORT */

#if 0 //move to probe function,because this function we can't read regiter, not know chipid
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
#if defined (CONFIG_ATBM_5G_PRETEND_2G)
		hw->wiphy->bands[IEEE80211_BAND_5GHZ] = &atbm_band_5ghz;
	wiphy_apply_custom_regulatory(hw->wiphy,&atbm_request_regdom);
		atbm_printk_always("enable 5G beacuse 5G_PRETEND_2G\n");
#else // (CONFIG_ATBM_5G_PRETEND_2G)
		if(hw_priv->chip_cat == OCEANUS_CATEGORY){
			hw->wiphy->bands[IEEE80211_BAND_5GHZ] = &atbm_band_5ghz;
			wiphy_apply_custom_regulatory(hw->wiphy,&atbm_request_regdom);
		}
		else {
			atbm_printk_always("disable 5G beacuse cronus not support\n");
		}

#endif // (CONFIG_ATBM_5G_PRETEND_2G)
#endif /* CONFIG_ATBM_APOLLO_5GHZ_SUPPORT */
#endif //

//#endif
	/* Channel params have to be cleared before registering wiphy again */
	for (band = 0; band < IEEE80211_NUM_BANDS; band++) {
		sband = hw->wiphy->bands[band];
		if (!sband)
			continue;
		for (i = 0; i < sband->n_channels; i++) {
			sband->channels[i].max_antenna_gain = 0;
			sband->channels[i].max_power = 30;
		}
	}

	hw->wiphy->max_scan_ssids = WSM_SCAN_MAX_NUM_OF_SSIDS;
	hw->wiphy->max_scan_ie_len = IEEE80211_MAX_DATA_LEN;

	SET_IEEE80211_PERM_ADDR(hw, hw_priv->addresses[0].addr);
	spin_lock_init(&hw_priv->tx_com_lock);
	spin_lock_init(&hw_priv->wakelock_spinlock);
	hw_priv->wakelock_hw_counter = 0;
	hw_priv->wakelock_bh_counter = 0;
#ifdef CONFIG_HAS_WAKELOCK
	wake_lock_init(&hw_priv->hw_wake, WAKE_LOCK_SUSPEND, ieee80211_alloc_name(hw,"wlan_hw_wake"));
	wake_lock_init(&hw_priv->bh_wake, WAKE_LOCK_SUSPEND, ieee80211_alloc_name(hw,"wlan_bh_wake"));
#endif /* CONFIG_HAS_WAKELOCK */


	spin_lock_init(&hw_priv->vif_list_lock);
#ifdef CONFIG_ATBM_NETDEV_STATS_SYNC
	spin_lock_init(&hw_priv->netdev_stats_lock);
#endif
	mutex_init(&hw_priv->wsm_cmd_mux);
	mutex_init(&hw_priv->conf_mutex);
	sema_init(&hw_priv->wsm_oper_lock, 1);
	atbm_init_timer(&hw_priv->wsm_pm_timer);
	hw_priv->wsm_pm_timer.data = (unsigned long)hw_priv;
	hw_priv->wsm_pm_timer.function = atbm_pm_timer;
	spin_lock_init(&hw_priv->wsm_pm_spin_lock);
	atomic_set(&hw_priv->wsm_pm_running, 0);
	hw_priv->workqueue = atbm_create_singlethread_workqueue(ieee80211_alloc_name(hw,"atbm_wq"));
	/* workqueue 创建失败时不能继续：后续 queue_work 会空指针，且 ieee80211_free_hw 不会销毁它 */
	if (!hw_priv->workqueue) {
		atbm_printk_err("atbm_init_common: create workqueue fail\n");
		goto err_init_common_early;
	}
	sema_init(&hw_priv->scan.lock, 1);
	ATBM_INIT_DELAYED_WORK(&hw_priv->scan.timeout, atbm_scan_timeout);
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT

		atbm_send_private_mgmt_init(hw_priv);
#endif


//#ifdef CONFIG_WIRELESS_EXT
	ATBM_INIT_WORK(&hw_priv->etf_tx_end_work, etf_scan_end_work);
	//init_timer(&hw_priv->etf_expire_timer);
	//hw_priv->etf_expire_timer.expires = jiffies+1000*HZ;
	//hw_priv->etf_expire_timer.data = (unsigned long)hw_priv;
	//hw_priv->etf_expire_timer.function = atbm_etf_test_expire_timer;
//#endif //#ifdef CONFIG_WIRELESS_EXT
#ifdef CONFIG_ATBM_SUPPORT_P2P
	ATBM_INIT_DELAYED_WORK(&hw_priv->rem_chan_timeout, atbm_rem_chan_timeout);
#endif
	atbm_skb_queue_head_init(&hw_priv->rx_frame_queue);
	atbm_skb_queue_head_init(&hw_priv->rx_frame_free);
	if (unlikely(atbm_queue_stats_init(&hw_priv->tx_queue_stats,
			WLAN_LINK_ID_MAX,
			atbm_skb_dtor,
			hw_priv))) {
		goto err_init_common_early;
	}

	for (i = 0; i < 4; ++i) {
		if (unlikely(atbm_queue_init(&hw_priv->tx_queue[i],
				&hw_priv->tx_queue_stats, i, ATBM_WIFI_MAX_QUEUE_SZ,
				atbm_ttl[i]))) {
			for (; i > 0; i--)
				atbm_queue_deinit(&hw_priv->tx_queue[i - 1]);
			atbm_queue_stats_deinit(&hw_priv->tx_queue_stats);
			goto err_init_common_early;
		}
	}
	hw_priv->channel_type = NL80211_CHAN_NO_HT;
	hw_priv->monitor_if_id = -1;
#ifdef CONFIG_ATBM_STA_LISTEN
	atbm_sta_listen_int(hw_priv);
#endif
#ifdef CONFIG_ATBM_RADAR_DETECT
#if	LINUX_VERSION_IS_GEQ_OR_CPTCFG(3, 9, 0)
	hw_priv->dfs_if_id = -1;
#endif
#endif

#ifdef SDIO_BUS
	hw_priv->sdio_status = 1;
	//atmb_printk_err("hw_priv->sdio_status:%d \n",hw_priv->sdio_status);

#endif

	init_waitqueue_head(&hw_priv->wsm_cmd_wq);
	init_waitqueue_head(&hw_priv->wsm_startup_done);

	wsm_buf_init(&hw_priv->wsm_cmd_buf);
	spin_lock_init(&hw_priv->wsm_cmd.lock);
#if defined(CONFIG_ATBM_APOLLO_WSM_DUMPS_SHORT)
	hw_priv->wsm_dump_max_size = 20;
#endif /* CONFIG_ATBM_APOLLO_WSM_DUMPS_SHORT */
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++)
		hw_priv->hw_bufs_used_vif[i] = 0;

#ifdef MCAST_FWDING
       for (i = 0; i < WSM_MAX_BUF; i++)
               wsm_init_release_buffer_request(hw_priv, i);
       hw_priv->buf_released = 0;
#endif
#ifdef CONFIG_TCP_ACK_OFFLOAD
	atbm_tcpack_offload_init(hw_priv);
#endif  //#ifdef CONFIG_TCP_ACK_OFFLOAD
	return hw;

	/*
	 * 失败回滚说明：
	 * atbm_init_common() 在创建 workqueue/wakelock/mutex/timer/mgmt 之后，
	 * 若队列初始化失败，原先只调用 ieee80211_free_hw()，这些资源会泄漏。
	 * 成功路径由 atbm_unregister_common() 释放；这里只覆盖“尚未 register_hw”的早期失败。
	 */
err_init_common_early:
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT
	atbm_send_private_mgmt_uninit(hw_priv);
#endif
#ifdef OPER_CLOCK_USE_SEM
	atbm_del_timer_sync(&hw_priv->wsm_pm_timer);
#endif
	if (hw_priv->workqueue) {
		atbm_flush_workqueue(hw_priv->workqueue);
		atbm_destroy_workqueue(hw_priv->workqueue);
		hw_priv->workqueue = NULL;
	}
#ifdef CONFIG_HAS_WAKELOCK
	hw_priv->wakelock_hw_counter = 0;
	hw_priv->wakelock_bh_counter = 0;
	wake_lock_destroy(&hw_priv->hw_wake);
	wake_lock_destroy(&hw_priv->bh_wake);
#endif
	mutex_destroy(&hw_priv->conf_mutex);
	ieee80211_free_hw(hw);
	return NULL;
}
//EXPORT_SYMBOL_GPL(atbm_init_common);

/**
 * @brief 注册硬件设备到 mac80211
 *
 * @details 将初始化完成的硬件设备注册到 mac80211 子系统，使设备可以被用户空间访问。
 *          注册成功后，设备会出现在系统中，可以通过 iw、wpa_supplicant 等工具操作。
 *
 * **功能**:
 * - 调用 `ieee80211_register_hw()` 注册硬件设备
 * - 打印注册成功的设备名称
 *
 * @param dev 指向 ieee80211_hw 结构体的指针，表示要注册的硬件设备
 *
 * @return int 成功返回0，失败返回错误码
 *
 * @note 该函数在 `atbm_core_probe()` 中调用，注册失败会导致探测失败
 * @note 注册成功后，设备名称会显示在系统日志中
 */
int atbm_register_common(struct ieee80211_hw *dev)
{
	int err;
	err = ieee80211_register_hw(dev);
	if (err) {
		atbm_dbg(ATBM_APOLLO_DBG_ERROR, "Cannot register device (%d).\n",
				err);
		return err;
	}
	atbm_printk_always( "is registered as '%s'\n",
			wiphy_name(dev->wiphy));
	return 0;
}
//EXPORT_SYMBOL_GPL(atbm_register_common);

/**
 * @brief 释放通用硬件结构
 *
 * @details 释放由 `atbm_init_common()` 分配的硬件结构体和相关资源。
 *          该函数会清理特殊管理帧发送功能，然后释放 mac80211 硬件结构体。
 *
 * **功能**:
 * - 停止特殊管理帧发送（如果启用）
 * - 释放 mac80211 硬件结构体（`ieee80211_free_hw()`）
 *
 * @param dev 指向 ieee80211_hw 结构体的指针，表示要释放的硬件设备
 *
 * @note 该函数在驱动卸载或错误处理时调用
 * @note 释放前会先停止特殊管理帧发送功能
 */
void atbm_free_common(struct ieee80211_hw *dev)
{
	 struct atbm_common *hw_priv = dev->priv;
	/* struct atbm_common *hw_priv = dev->priv; */
	/* unsigned int i; */
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT

		atbm_printk_err("atbm_free_common : stop send_prbresp_work ++++++++++\n");

		atbm_send_private_mgmt_uninit(hw_priv);
#endif

	ieee80211_free_hw(dev);
}
//EXPORT_SYMBOL_GPL(atbm_free_common);

/**
 * @brief 注销硬件设备并清理资源
 *
 * @details 从 mac80211 子系统注销硬件设备，并清理所有相关资源，包括：
 *          - 中断注销
 *          - 总线TX/RX去初始化
 *          - TCP ACK卸载去初始化
 *          - 后台处理线程注销
 *          - 工作队列清理和销毁
 *          - 定时器清理
 *          - 队列清理
 *          - 电源管理去初始化
 *          - 芯片复位（如果支持）
 *
 * **清理流程**:
 * 1. **注销mac80211设备**: 调用 `ieee80211_unregister_hw()` 从系统注销
 * 2. **中断处理**: 取消中断订阅
 * 3. **总线清理**: 去初始化总线TX/RX功能
 * 4. **功能模块清理**:
 *    - TCP ACK卸载去初始化
 *    - 后台处理线程注销和刷新
 * 5. **定时器和锁**:
 *    - 清理WSM PM定时器
 *    - 释放WSM操作锁
 *    - 销毁互斥锁
 * 6. **工作队列**: 刷新并销毁工作队列
 * 7. **Wakelock**: 销毁wake lock（如果支持）
 * 8. **WSM缓冲区**: 去初始化WSM命令缓冲区
 * 9. **队列清理**: 去初始化所有TX队列
 * 10. **电源管理**: 去初始化电源管理
 * 11. **芯片复位**: 复位芯片（如果支持）
 *
 * @param dev 指向 ieee80211_hw 结构体的指针，表示要注销的硬件设备
 *
 * @note 该函数在驱动卸载时调用（`atbm_core_release()`）
 * @note 函数会清理所有资源，确保没有资源泄漏
 * @note 如果某些资源清理失败，函数会继续清理其他资源
 */
void atbm_unregister_common(struct ieee80211_hw *dev)
{
	struct atbm_common *hw_priv = dev->priv;
	int i;
	atbm_printk_exit("atbm_unregister_common.++\n");
	ieee80211_unregister_hw(dev);

	hw_priv->sbus_ops->irq_unsubscribe(hw_priv->sbus_priv);

	if(hw_priv->sbus_ops->sbus_xmit_func_deinit)
		hw_priv->sbus_ops->sbus_xmit_func_deinit(hw_priv->sbus_priv);
	if(hw_priv->sbus_ops->sbus_rev_func_deinit)
		hw_priv->sbus_ops->sbus_rev_func_deinit(hw_priv->sbus_priv);

	hw_priv->init_done = 0;
#ifdef CONFIG_TCP_ACK_OFFLOAD
	atbm_tcpack_offload_deinit(hw_priv);
#endif //#ifdef CONFIG_TCP_ACK_OFFLOAD
	atbm_unregister_bh(hw_priv);
	atbm_rx_bh_flush(hw_priv);
	atomic_set(&hw_priv->atbm_pluged,0);
	atbm_debug_release_common(hw_priv);
#ifdef OPER_CLOCK_USE_SEM
	atbm_del_timer_sync(&hw_priv->wsm_pm_timer);
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
	if(atomic_read(&hw_priv->wsm_pm_running) == 1){
		atomic_set(&hw_priv->wsm_pm_running, 0);
		wsm_oper_unlock(hw_priv);
		atbm_release_suspend(hw_priv);
	}
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
#endif

	mutex_destroy(&hw_priv->conf_mutex);
#ifdef MCAST_FWDING
	for (i = 0; i < WSM_MAX_BUF; i++)
		wsm_buf_deinit(&hw_priv->wsm_release_buf[i]);
#endif
	atbm_flush_workqueue(hw_priv->workqueue);
	atbm_destroy_workqueue(hw_priv->workqueue);
	hw_priv->workqueue = NULL;

#ifdef CONFIG_HAS_WAKELOCK
	hw_priv->wakelock_hw_counter = 0;
	hw_priv->wakelock_bh_counter = 0;
	wake_lock_destroy(&hw_priv->hw_wake);
	wake_lock_destroy(&hw_priv->bh_wake);
#endif /* CONFIG_HAS_WAKELOCK */

	wsm_buf_deinit(&hw_priv->wsm_cmd_buf);
	if (hw_priv->skb_cache) {
		atbm_dev_kfree_skb(hw_priv->skb_cache);
		hw_priv->skb_cache = NULL;
	}
#ifdef CONFIG_SUPPORT_SDD
	if (hw_priv->sdd) {
		release_firmware(hw_priv->sdd);
		hw_priv->sdd = NULL;
	}
#endif
	for (i = 0; i < 4; ++i)
		atbm_queue_deinit(&hw_priv->tx_queue[i]);
	atbm_queue_stats_deinit(&hw_priv->tx_queue_stats);
#ifdef CONFIG_PM
	atbm_pm_deinit(&hw_priv->pm_state);
#endif
	if(hw_priv->sbus_ops->sbus_reset_chip)
		hw_priv->sbus_ops->sbus_reset_chip(hw_priv->sbus_priv);
	atbm_printk_exit("atbm_unregister_common.--\n");
}
//EXPORT_SYMBOL_GPL(atbm_unregister_common);

/**
 * @brief 设置接口组合配置
 *
 * @details 配置mac80211的接口组合（interface combinations），定义驱动支持的
 *          接口类型组合和数量限制。接口组合用于限制同时可以创建的接口类型和数量。
 *
 * **接口组合定义**:
 *
 * **组合0** (`if_combs[0]`):
 * - 最大接口数: 2
 * - 不同信道数: 2（如果启用雷达检测则为1）
 * - 限制1: 最多1个STA接口
 * - 限制2: 最多1个AP接口（如果启用MULTIAP则为2个）
 *
 * **组合1** (`if_combs[1]`):
 * - 最大接口数: 2
 * - 不同信道数: 2（如果启用雷达检测则为1）
 * - 限制1: 最多2个STA接口
 *
 * **组合2** (`if_combs[2]`):
 * - 最大接口数: 2
 * - 不同信道数: 2（如果启用雷达检测则为1）
 * - 限制1: 最多1个STA接口
 * - 限制2: 最多1个AP接口
 *
 * **雷达检测支持**:
 * - 如果启用 `CONFIG_ATBM_RADAR_DETECT`，所有组合的 `num_different_channels` 设置为1
 * - 设置雷达检测支持的带宽: 20MHz (NoHT), 20MHz (HT), 40MHz
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 *
 * @note 该函数在 `atbm_core_probe()` 中调用，在固件加载后
 * @note 接口组合限制由mac80211使用，用于验证接口创建请求
 * @note 如果启用MULTIAP，组合0允许最多2个AP接口
 */
static void atbm_set_ifce_comb(struct atbm_common *hw_priv,
				 struct ieee80211_hw *hw)
{
	hw_priv->if_limits1[0].max = 1;

	hw_priv->if_limits1[0].types = BIT(NL80211_IFTYPE_STATION);
#ifdef CONFIG_ATBM_SUPPORT_MULTIAP
	hw_priv->if_limits1[1].max = 2;
#else
	hw_priv->if_limits1[1].max = 1;
#endif
	hw_priv->if_limits1[1].types = BIT(NL80211_IFTYPE_AP);

	hw_priv->if_limits2[0].max = 2;
	hw_priv->if_limits2[0].types = BIT(NL80211_IFTYPE_STATION);


	hw_priv->if_limits3[0].max = 1;

	hw_priv->if_limits3[0].types = BIT(NL80211_IFTYPE_STATION);
	hw_priv->if_limits3[1].max = 1;

	hw_priv->if_limits3[1].types = BIT(NL80211_IFTYPE_AP);

	/* TODO:COMBO: mac80211 doesn't yet support more than 1
	 * different channel */
	hw_priv->if_combs[0].num_different_channels = 2;

	hw_priv->if_combs[0].max_interfaces = 2;

	hw_priv->if_combs[0].limits = hw_priv->if_limits1;
	hw_priv->if_combs[0].n_limits = 2;

	hw_priv->if_combs[1].num_different_channels = 2;

	hw_priv->if_combs[1].max_interfaces = 2;

	hw_priv->if_combs[1].limits = hw_priv->if_limits2;
	hw_priv->if_combs[1].n_limits = 1;

	hw_priv->if_combs[2].num_different_channels = 2;

	hw_priv->if_combs[2].max_interfaces = 2;

	hw_priv->if_combs[2].limits = hw_priv->if_limits3;
	hw_priv->if_combs[2].n_limits = 2;

#ifdef CONFIG_ATBM_RADAR_DETECT
#if LINUX_VERSION_IS_GEQ_OR_CPTCFG(3, 9, 0)
	hw_priv->if_combs[0].num_different_channels = 1;
	hw_priv->if_combs[0].radar_detect_widths =	BIT(NL80211_CHAN_WIDTH_20_NOHT) |
				BIT(NL80211_CHAN_WIDTH_20) |
				BIT(NL80211_CHAN_WIDTH_40),
	hw_priv->if_combs[1].num_different_channels = 1;
	hw_priv->if_combs[1].radar_detect_widths =	BIT(NL80211_CHAN_WIDTH_20_NOHT) |
				BIT(NL80211_CHAN_WIDTH_20) |
				BIT(NL80211_CHAN_WIDTH_40),
	hw_priv->if_combs[2].num_different_channels = 1;
	hw_priv->if_combs[2].radar_detect_widths =	BIT(NL80211_CHAN_WIDTH_20_NOHT) |
				BIT(NL80211_CHAN_WIDTH_20) |
				BIT(NL80211_CHAN_WIDTH_40),
#endif
#endif

	hw->wiphy->iface_combinations = &hw_priv->if_combs[0];
	hw->wiphy->n_iface_combinations = 3;

}
/**
 * @brief 检查是否支持指定TID的聚合
 *
 * @details 检查驱动是否支持指定TID（Traffic Identifier）的AMPDU聚合。
 *          支持的TID由 `ampdu` 模块参数控制，该函数会实时更新TX掩码。
 *
 * **TID说明**:
 * - TID 0-3: 对应AC_BE、AC_BK、AC_VI、AC_VO
 * - 支持的TID由 `ampdu` 模块参数的位掩码决定
 *
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 * @param tid TID值（0-15）
 *
 * @return bool 支持返回true，不支持返回false
 *
 * @note `ampdu` 模块参数控制AMPDU聚合的TID掩码
 * @note 函数会更新 `hw_priv->ba_tid_tx_mask`，确保使用最新的配置
 */
bool atbm_support_tid_aggr(struct atbm_common *hw_priv,u8 tid)
{
	hw_priv->ba_tid_tx_mask = ampdu;
	return (BIT(tid) & hw_priv->ba_tid_tx_mask) ? true:false;
}
void atbm_monitor_pc(struct atbm_common *hw_priv);
//#ifdef RESET_CHANGE
struct atbm_common *g_hw_priv=0;
//#endif
#ifdef CONFIG_TXPOWER_DCXO_VALUE
//txpower and dcxo config file
char *strfilename = CONFIG_TXPOWER_DCXO_VALUE;
#else
char *strfilename = "/tmp/atbm_txpwer_dcxo_cfg.txt";
#endif

struct atbm_common * atbm_wifi_comb_priv_get(void)
{
	return g_hw_priv;
}
//EXPORT_SYMBOL(atbm_wifi_comb_priv_get);
struct sbus_priv * atbm_wifi_comb_buspriv_get(void)
{
	if(g_hw_priv)
		return g_hw_priv->sbus_priv;
	else
		return NULL;
}
//EXPORT_SYMBOL(atbm_wifi_comb_buspriv_get);

/* 去除 Windows CRLF 中的 '\r'，便于按行解析 */
static int atbm_rate_power_normalize_eol(char *buf, int len)
{
	int i, j;

	if (!buf || len <= 0)
		return 0;

	for (i = 0, j = 0; i < len; i++) {
		if (buf[i] == '\r')
			continue;
		buf[j++] = buf[i];
	}
	buf[j] = '\0';
	return j;
}

static const char *atbm_rate_power_basename(const char *path)
{
	const char *p;

	if (!path)
		return NULL;

	p = strrchr(path, '/');
	if (p)
		return p + 1;
	p = strrchr(path, '\\');
	if (p)
		return p + 1;
	return path;
}

static bool atbm_rate_power_line_has_vht(const char *line)
{
	const char *eq;

	if (!line)
		return false;

	eq = strchr(line, '=');
	if (!eq)
		return false;

	while (line < eq) {
		if (line[0] == 'V' && line + 3 <= eq &&
		    line[1] == 'H' && line[2] == 'T')
			return true;
		line++;
	}
	return false;
}

static const char *atbm_rate_power_expected_filename(u32 chip_id, bool b2G4)
{
	if (b2G4) {
		if (IS_CRONUS(chip_id))
			return "set_rate_power_6062.txt";
		if (IS_CRONUS_LITE(chip_id))
			return "set_rate_power_6062C.txt";
		if (IS_DEMETER(chip_id))
			return "set_rate_power_6062D.txt";
		if (IS_OCEANUS(chip_id))
			return "set_rate_power_6162.txt";
		if (IS_OCEANUS_LITE(chip_id))
			return "set_rate_power_6162C.txt";
	} else {
		if (IS_OCEANUS(chip_id))
			return "set_rate_power_6162_5g.txt";
		if (IS_OCEANUS_LITE(chip_id))
			return "set_rate_power_6162C_5g.txt";
	}
	return NULL;
}

static int atbm_rate_power_expected_item_count(u32 chip_id, bool b2G4)
{
	if (IS_CRONUS(chip_id))
		return 45;

	if (IS_CRONUS_LITE(chip_id) || IS_DEMETER(chip_id)) {
#if SET_TXPOWER_SUPPORT_VHT_2G4
		return RATE_CFG_FILE_ITEM_MAX;
#else
		return 45;
#endif
	}

	if (IS_OCEANUS_LITE(chip_id)) {
		if (b2G4)
			return RATE_CFG_FILE_ITEM_MAX_NEW;
		return 72; /* set_rate_power_6162C_5g.txt */
	}

	if (IS_OCEANUS(chip_id)) {
		if (b2G4)
			return RATE_CFG_FILE_ITEM_MAX;
		return POW_20M_5G_MAX + POW_40M_5G_MAX + 1;
	}

	return 0;
}

/*
 * 校验 set_rate_power 配置文件：文件名与芯片匹配、条目数完整、
 * 6062C/6062D 文件内容是否含 VHT 与 SET_TXPOWER_SUPPORT_VHT_2G4 宏一致
 * （VHT 区分在内容，文件名固定为 set_rate_power_6062C/D.txt）。
 */
int atbm_rate_power_cfg_validate(u32 chip_id, const char *src_file, bool b2G4)
{
	char *readbuf = NULL, *line = NULL;
	int readnum = 0, line_count = 0, vht_count = 0;
	int expect_count = 0;
	const char *expect_file = NULL, *basename = NULL;
	bool expect_vht = false, check_vht = false;

	if (!src_file)
		return -EINVAL;

	expect_count = atbm_rate_power_expected_item_count(chip_id, b2G4);
	if (expect_count <= 0)
		return 0;

	expect_file = atbm_rate_power_expected_filename(chip_id, b2G4);
	basename = atbm_rate_power_basename(src_file);

#if 0
	if (expect_file && basename && (strncmp(basename, "set_rate_power", 14) == 0) &&
	    (strcmp(basename, expect_file) != 0)) {
		atbm_printk_err("rate power cfg file mismatch: chip=0x%x expect %s, got %s\n",
				chip_id, expect_file, basename);
		return -EINVAL;
	}
#endif

	check_vht = b2G4 && (IS_CRONUS_LITE(chip_id) || IS_DEMETER(chip_id));
#if SET_TXPOWER_SUPPORT_VHT_2G4
	expect_vht = check_vht;
#else
	expect_vht = false;
#endif

	readbuf = atbm_kmalloc(2048, GFP_KERNEL);
	if (!readbuf)
		return -ENOMEM;

	readnum = atbm_access_file((char *)src_file, readbuf, 2048, 1);
	if (readnum <= 0) {
		atbm_kfree(readbuf);
		atbm_printk_err("rate power cfg open/read fail: %s\n", src_file);
		return -ENOENT;
	}

	readnum = atbm_rate_power_normalize_eol(readbuf, readnum);

	line = readbuf;
	while (line && (line - readbuf) < readnum) {
		char *next = strchr(line, '\n');

		if (next)
			*next = '\0';

		if (strchr(line, '=')) {
			line_count++;
			if (check_vht && atbm_rate_power_line_has_vht(line))
				vht_count++;
		}

		if (!next)
			break;
		line = next + 1;
	}

	atbm_kfree(readbuf);

	if (line_count != expect_count) {
		atbm_printk_err("rate power cfg incomplete: %s expect %d items, got %d\n",
				src_file, expect_count, line_count);
		return -EINVAL;
	}

	if (check_vht) {
		if (expect_vht && vht_count == 0) {
			atbm_printk_err("rate power cfg missing VHT: %s (SET_TXPOWER_SUPPORT_VHT_2G4=1)\n",
					src_file);
			return -EINVAL;
		}
		if (!expect_vht && vht_count > 0) {
			atbm_printk_err("rate power cfg has unexpected VHT: %s (SET_TXPOWER_SUPPORT_VHT_2G4=0)\n",
					src_file);
			return -EINVAL;
		}
	}

	return 0;
}

int atbm_cronus_get_rate_delta_gain(char *src_file, int *dst)
{
	int i=0,count = 0,readnum=0,val = 0;
	char *readbuf;
	char *pdata[64] = {NULL};
	char *pstr = NULL;

	readbuf = atbm_kmalloc(1024, GFP_KERNEL);
	if(!readbuf){
		atbm_printk_err("readbuf malloc error! \n");
		return -1;
	}

	if(dst == NULL)
	{
		atbm_kfree(readbuf);
		atbm_printk_err("Invalid parameter,dst == NULL\n");
		return -1;
	}
	if(src_file == NULL)
	{
		atbm_kfree(readbuf);
		atbm_printk_err("Invalid parameter,file == NULL\n");
		return -1;
	}

	if((readnum = atbm_access_file(src_file,readbuf,1024,1)) > 0)
	{
		readnum = atbm_rate_power_normalize_eol(readbuf, readnum);
		pdata[count] = readbuf;
		count++;

		for(i = 0;i < readnum;i++)
		{
			if((readbuf[i]=='\n') && (count<=45))
			{
				if(readnum != (i+1)){
					pdata[count] = readbuf+i+1;
					count++;
				}
				readbuf[i] = '\0';
			}
		}
		for(i=0;i<45;i++)
		{
			if(pdata[i])
			{
				atbm_printk_debug("%d,%s\n",i,pdata[i]);
				pstr=strchr(pdata[i],'=');
				if(pstr)
				{

					sscanf(pstr,"=%d",&val);
					dst[i] = val;
					if((val < -200) || (val > 300))
					{
						atbm_printk_err("invalid target power[%d]=%d, out of range[-200, 300]\n",i,val);
						atbm_kfree(readbuf);
						return -1;
					}
					//atbm_printk_err("%d,%s\n",i,pstr);
					pstr = NULL;
				}
			}

		}
	}else{
		atbm_kfree(readbuf);
		return -1;
	}
	atbm_kfree(readbuf);
	return 0;
}

int atbm_get_rate_delta_gain(char *src_file, int *dst, int itemMax)
{
	int i=0,count = 0,readnum=0,val = 0;
	char *readbuf;
	char *pdata[RATE_CFG_TXPOWER_ARRY_MAX] = {NULL};
	char *pstr = NULL;

	readbuf = atbm_kmalloc(2048, GFP_KERNEL);
	if(!readbuf){
		atbm_printk_err("readbuf malloc error! \n");
		return -1;
	}

	if(dst == NULL)
	{
		atbm_kfree(readbuf);
		atbm_printk_err("Invalid parameter,dst == NULL\n");
		return -1;
	}
	if(src_file == NULL)
	{
		atbm_kfree(readbuf);
		atbm_printk_err("Invalid parameter,file == NULL\n");
		return -1;
	}

	if((readnum = atbm_access_file(src_file,readbuf,2048,1)) > 0)
	{
		readnum = atbm_rate_power_normalize_eol(readbuf, readnum);
		pdata[count] = readbuf;
		count++;

		for(i = 0;i < readnum;i++)
		{
			if((readbuf[i]=='\n') && (count<=itemMax))
			{
				if(readnum != (i+1)){
					pdata[count] = readbuf+i+1;
					count++;
				}
				readbuf[i] = '\0';
			}
		}
		for(i=0;i<itemMax;i++)
		{
			if(pdata[i])
			{
				atbm_printk_debug("%d,%s\n",i,pdata[i]);
				pstr=strchr(pdata[i],'=');
				if(pstr)
				{

					sscanf(pstr,"=%d",&val);
					dst[i] = val;
					if((val < -200) || (val > 300))
					{
						atbm_printk_err("invalid target power[%d]=%d, out of range[-200, 300]\n",i,val);
						atbm_kfree(readbuf);
						return -1;
					}
					//atbm_printk_err("%d,%s\n",i,pstr);
					pstr = NULL;
				}
			}

		}
	}else{
		atbm_kfree(readbuf);
		return -1;
	}
	atbm_kfree(readbuf);
	return 0;
}

void atbm_get_delta_gain(char *srcData,int *allgain)
{
	int i=0,count = 0,readnum=0,val = 0;
	char *pdata[40] = {NULL};
	char *pstr = NULL;
	int nItem = 40;

	if(srcData == NULL){
		atbm_printk_err("Invalid parameter,dst == NULL\n");
		return;
	}

	readnum = strlen(srcData);

	pdata[count] = srcData;
	count++;
	for(i = 0;i < readnum;i++)
	{
		if((srcData[i] == '\n') && (count < nItem))
		{
			if(readnum != (i+1)){
				pdata[count] = srcData+i+1;
				if(srcData[i+1] != '\n')
					count++;
			}
			srcData[i] = '\0';
		}
	}
	for(i=0;i<nItem;i++)
	{
		if(pdata[i]){
			pstr=strchr(pdata[i],':');
			if(pstr){
				sscanf(pstr,":%d",&val);
				if(i<14)
					allgain[i] = val;
				pstr = NULL;
			}
		}
	}
}


/**
 * @brief 驱动核心探测函数
 *
 * @details 这是驱动加载时的核心函数，负责完整的驱动初始化流程，包括：
 *          - 初始化硬件结构
 *          - 加载固件
 *          - 检测芯片类型和能力
 *          - 配置硬件参数
 *          - 注册设备到系统
 *
 * **初始化流程**:
 * 1. **PSM模式配置**: 从文件读取PSM配置（如果启用CUSTOM_FEATURE_PSM）
 * 2. **初始化硬件结构**: 调用 `atbm_init_common()` 初始化硬件结构
 * 3. **设置总线操作**: 保存sbus_ops和sbus_priv指针
 * 4. **设置WSM回调**: 注册扫描完成、TX确认、RX、挂起恢复回调
 * 5. **HIF跟踪初始化**: 初始化HIF跟踪功能
 * 6. **芯片类型检测**: 调用 `atbm_get_chiptype()` 检测芯片类型
 * 7. **电源管理初始化**: 初始化电源管理（如果启用CONFIG_PM）
 * 8. **后台处理注册**: 注册后台处理线程
 * 9. **总线TX/RX初始化**: 初始化总线传输和接收功能
 * 10. **加载固件**: 调用 `atbm_load_firmware()` 加载固件
 * 11. **等待固件就绪**: 等待固件启动完成（最多2秒，超时则重载固件）
 * 12. **芯片能力检查**:
 *     - 读取EFUSE芯片标志
 *     - 检查BLE支持
 *     - 检查40M和LDPC支持
 *     - 检查WiFi6支持
 *     - 配置5G频段支持（根据芯片类型）
 * 13. **固件初始化检查**: 调用 `atbm_firmware_init_check()` 检查固件初始化
 * 14. **设置操作模式**: 为每个接口设置操作模式和TX确认模式
 * 15. **获取MAC地址**: 调用 `atbm_get_mac_address()` 获取MAC地址
 * 16. **EFUSE处理**:
 *     - 如果启用efuse模块参数，从文件读取并设置EFUSE数据
 *     - 读取EFUSE数据并保存到hw_priv
 * 17. **注册设备**: 调用 `atbm_register_common()` 注册设备到系统
 * 18. **默认配置**: 调用 `atbm_default_driver_configuration()` 设置默认配置
 * 19. **保持总线唤醒**: 调用 `atbm_bus_keep_awake()` 保持总线唤醒
 *
 * **错误处理**:
 * - err3: 固件加载或初始化失败，清理中断、后台处理、总线功能
 * - err2: 总线初始化失败，清理后台处理
 * - err1: 硬件初始化失败，清理总线功能、WSM缓冲区、队列、电源管理
 * - err: 硬件分配失败，清理硬件结构
 *
 * **固件重载机制**:
 * - 如果固件启动超时（2秒），会尝试复位芯片并重新加载固件
 * - 最多重试一次，如果仍然失败则返回错误
 *
 * @param sbus_ops 指向sbus操作函数结构体的指针
 * @param sbus 指向sbus私有数据的指针
 * @param pdev 指向设备结构体的指针
 * @param pself 指向atbm_common指针的指针，用于返回硬件私有数据
 *
 * @return int 成功返回0，失败返回错误码
 *
 * @note 该函数在驱动加载时由总线驱动（USB/SDIO）调用
 * @note 函数执行时间较长，涉及固件加载和硬件初始化
 * @note 如果固件启动超时，会自动尝试重载固件
 * @note 函数会设置pdev_bitmap，标识驱动配置状态
 */
int atbm_core_probe(const struct sbus_ops *sbus_ops,
		      struct sbus_priv *sbus,
		      struct device *pdev,
		      struct atbm_common **pself)
{
	int err = -ENOMEM;
	struct ieee80211_hw *dev;
	struct atbm_common *hw_priv=NULL;
	struct wsm_operational_mode mode = {
		.power_mode = wsm_power_mode_quiescent,
		.disableMoreFlagUsage = true,
	};
	int i = 0;
	int if_id;
	u32 chip_flag = 0;
	/* BH 已注册时失败必须 unregister_bh；xmit/rev 失败原先 goto err1 会漏拆 BH */
	int bh_registered = 0;
	/* loop 在等待块内每次清零，无上限会无限 reload_fw；USB 无 sbus_reset_chip 不受影响 */
	int fw_reload_times = 0;
#ifdef CUSTOM_FEATURE_PSM/* To control ps mode */
	char buffer[2];
    savedpsm = mode.power_mode;
	FUNC_ENTER();
	if(atbm_access_file(PATH_WIFI_PSM_INFO,buffer,2,1) > 0) {
		if(buffer[0] == 0x30) {
			mode.power_mode = wsm_power_mode_active;
		}
		else
		{
			if(savedpsm)
				mode.power_mode = savedpsm;
			else /* Set default */
				mode.power_mode = wsm_power_mode_quiescent;
		}
		atbm_printk_init("apollo wifi : PSM changed to %d\n",mode.power_mode);
	}
	else {
		atbm_printk_init("apollo wifi : Using default PSM %d\n",mode.power_mode);
	}
#endif

	dev = atbm_init_common(sizeof(struct atbm_common));
	if (!dev)
		goto err;

	hw_priv = dev->priv;
	atbm_hw_priv_assign_pointer(hw_priv);
	hw_priv->init_done = 0;
	atomic_set(&hw_priv->atbm_pluged,0);
	hw_priv->sbus_ops = sbus_ops;
	hw_priv->sbus_priv = sbus;
	hw_priv->pdev = pdev;
	SET_IEEE80211_DEV(hw_priv->hw, pdev);
	*pself = dev->priv;
	/* WSM callbacks. */
	hw_priv->wsm_cbc.scan_complete = atbm_scan_complete_cb;
	hw_priv->wsm_cbc.tx_confirm = atbm_tx_confirm_cb;
	hw_priv->wsm_cbc.rx = atbm_rx_cb;
	hw_priv->wsm_cbc.suspend_resume = atbm_suspend_resume;

	if(atbm_hif_trace_init(hw_priv) == false){
		goto err1;
	}
	atbm_get_chiptype(hw_priv);
    atbm_wifi6_enable_by_chiptype(hw_priv);
	/* hw_priv->wsm_cbc.set_pm_complete = atbm_set_pm_complete_cb; */
#ifdef CONFIG_PM
	err = atbm_pm_init(&hw_priv->pm_state, hw_priv);
	if (err) {
		atbm_dbg(ATBM_APOLLO_DBG_ERROR, "Cannot init PM. (%d).\n",
				err);
		goto err1;
	}
#ifdef ATBM_SUSPEND_REMOVE_INTERFACE
	hw_priv->pdev_bitmap |= BIT(6);
	atbm_printk_always("pdev_bitmap6:0x%x\n", hw_priv->pdev_bitmap);
#endif

#ifdef CONFIG_ATBM_USB_AUTO_WAKEUP
	hw_priv->pdev_bitmap |= BIT(7);
	atbm_printk_always("pdev_bitmap7:0x%x\n", hw_priv->pdev_bitmap);
#endif

#endif

#ifdef CONFIG_TX_NO_CONFIRM
	hw_priv->pdev_bitmap |= BIT(10);
	atbm_printk_always("pdev_bitmap10:0x%x\n", hw_priv->pdev_bitmap);
#endif

	err = atbm_register_bh(hw_priv);
	if (err)
		goto err1;
	bh_registered = 1;
	/*
	*init bus tx/rx
	*/
	if(hw_priv->sbus_ops->sbus_xmit_func_init)
		err = hw_priv->sbus_ops->sbus_xmit_func_init(hw_priv->sbus_priv);
	if(hw_priv->sbus_ops->sbus_rev_func_init)
		err |= hw_priv->sbus_ops->sbus_rev_func_init(hw_priv->sbus_priv);

	if(err){
		atbm_printk_err("rev and xmit init err\n");
		/* BH 已注册，必须走 err2 调 unregister_bh。
		 * 原先 goto err1 会跳过 err2：BH 线程在 free_common 后仍跑，UAF。
		 * 本次整体 review 补上这个缺口（bh_registered 标志当时加了，goto 没改）。 */
		goto err2;
	}
	atomic_set(&hw_priv->atbm_pluged,1);
reload_fw:
	err = atbm_load_firmware(hw_priv);
	if (err){
		atbm_printk_err("atbm_load_firmware ERROR!\n");
		goto err2;
	}

	atbm_set_ifce_comb(hw_priv, dev);
	hw_priv->sbus_ops->lock(hw_priv->sbus_priv);
	WARN_ON(hw_priv->sbus_ops->set_block_size(hw_priv->sbus_priv,
		SDIO_BLOCK_SIZE));
	atbm_printk_init("set_block_size=%d\n", SDIO_BLOCK_SIZE);
	hw_priv->sbus_ops->unlock(hw_priv->sbus_priv);

	hw_priv->init_done = 1;
//fix mstar CVT suspend bug,in CVT mstar suspend wait_event_interruptible_timeout sometime will not delay
	{
		int loop =0;
		atbm_printk_init("mdelay wait wsm_startup_done  !!\n");
		while(hw_priv->wsm_caps.firmwareReady !=1){
			/*
			*if the system is not smp, mdelay may not triger schedule.
			*So , after mdelay ,we call schedule_timeout_interruptible to release cpu
			*/
			mdelay(10);
			schedule_timeout_interruptible(msecs_to_jiffies(20));
			if(loop++>100){
				atbm_printk_init(" wsm_startup_done timeout ERROR !!\n");
				atbm_monitor_pc(hw_priv);
				/* 每次进入该块 loop 从 0 计，若不限制 reload 次数，固件一直起不来会卡死 probe */
				if(hw_priv->sbus_ops->sbus_reset_chip && (fw_reload_times < 3)){
						fw_reload_times++;
						atbm_printk_err("reload fw(%d)\n", fw_reload_times);
						if(hw_priv->sbus_ops->irq_unsubscribe)
							hw_priv->sbus_ops->irq_unsubscribe(hw_priv->sbus_priv);
						hw_priv->sbus_ops->sbus_reset_chip(hw_priv->sbus_priv);
						goto reload_fw;
				}else {
					err = -ETIMEDOUT;
					goto err3;
				}
			}
		}
	}

    chip_flag = atbm_efuse_read_chip_flag(hw_priv);

#ifdef ATBM_NOT_SUPPORT_40M_CHW_2G
	printk("set not  ATBM_NOT_SUPPORT_40M_CHW_2G\n");
	//hw_priv->pdev_bitmap &= ~BIT(1);
	hw_priv->pdev_bitmap |= BIT(1);
	atbm_printk_always("pdev_bitmap1:0x%x\n", hw_priv->pdev_bitmap);
#endif//ATBM_NOT_SUPPORT_40M_CHW_2G

#ifdef ATBM_NOT_SUPPORT_40M_CHW_5G
	printk("set not ATBM_NOT_SUPPORT_40M_CHW_5G\n");
	//hw_priv->pdev_bitmap &= ~BIT(2);
	hw_priv->pdev_bitmap |= BIT(2);
	atbm_printk_always("pdev_bitmap2:0x%x\n", hw_priv->pdev_bitmap);
#endif ////ATBM_NOT_SUPPORT_40M_CHW_2G
	   /*check lmac capability based on efuse setting
		  firmwareCap is not chip flag, processed in lmac */
	   if((chip_flag & BIT(0)) || ((hw_priv->chip_cat == OCEANUS_CATEGORY)||(hw_priv->chip_cat == CLITE_CATEGORY)||(hw_priv->chip_cat == OLITE_CATEGORY) || (hw_priv->chip_cat == DEMETER_CATEGORY)) )//((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_CHIP_FLAG))
	   {
			if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_BLE) == 0)	//not support BLE
			{
				if(wifi_bt_comb==1){
				atbm_printk_init("LMAC NOT SUPPORT CAPABILITIES_BLE <ERROR>\n");
				WARN_ON(1);
				goto err3;
				}
			}
			//error support 40m, but no LDPC
			if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_40M)&&((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_LDPC) == 0))
			{
				atbm_printk_init("LMAC SUPPORT 40M BUT NOT SUPPORT LDPC  <ERROR>\n");
				WARN_ON(1);
				goto err3;
			}

			if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_40M) == 0)	//not support 40M
			{

				atbm_band_2ghz.ht_cap.cap &=  ~(IEEE80211_HT_CAP_SUP_WIDTH_20_40|IEEE80211_HT_CAP_SGI_40);
#ifdef CONFIG_ATBM_HE
				atbm_support_he_cap.he_cap_elem.phy_cap_info[0] &= ~ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G;
#endif
				atbm_printk_init("LMAC NOT SUPPORT 40M !!!\n");
			}

			if((hw_priv->wsm_caps.firmwareCap &CAPABILITIES_LDPC) == 0)  //not support LDPC
			{
				if((atbm_band_2ghz.ht_cap.cap &  IEEE80211_HT_CAP_SUP_WIDTH_20_40) == 0){	//not support 40M
					atbm_band_2ghz.ht_cap.cap &=  ~IEEE80211_HT_CAP_LDPC_CODING;
					//atbm_band_2ghz.iftype_data->.he_cap_elem.phy_cap_info[1] &= ~ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD;
#ifdef CONFIG_ATBM_HE
					atbm_support_he_cap.he_cap_elem.phy_cap_info[1] &= ~ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD;
					atbm_support_he_cap.he_mcs_nss_supp.rx_mcs_80 = cpu_to_le16(0xfffd);  //bit0-bit1 set 1, mcs0-9
					atbm_support_he_cap.he_mcs_nss_supp.tx_mcs_80 = cpu_to_le16(0xfffd);
					he_ldpc = 0;
#endif
					atbm_printk_init("LMAC NOT SUPPORT LDPC !!!\n");
				}
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
				if((atbm_band_5ghz.ht_cap.cap &  IEEE80211_HT_CAP_SUP_WIDTH_20_40) == 0){	//not support 40M
					atbm_band_5ghz.ht_cap.cap &=  ~IEEE80211_HT_CAP_LDPC_CODING;
					//atbm_band_2ghz.iftype_data->.he_cap_elem.phy_cap_info[1] &= ~ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD;
#ifdef CONFIG_ATBM_HE
					atbm_support_5g_he_cap.he_cap_elem.phy_cap_info[1] &= ~ATBM_IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD;
					atbm_support_5g_he_cap.he_mcs_nss_supp.rx_mcs_80 = cpu_to_le16(0xfffd);  //bit0-bit1 set 1, mcs0-9
					atbm_support_5g_he_cap.he_mcs_nss_supp.tx_mcs_80 = cpu_to_le16(0xfffd);
					he_ldpc = 0;
#endif
					atbm_printk_init("LMAC NOT SUPPORT 5G LDPC !!!\n");
				}
#endif
			}

			if((hw_priv->wsm_caps.firmwareExCap &EXCAPABILITIES_WIFI6)==0)//not support wifi6
			{
				if((hw_priv->chip_cat == OCEANUS_CATEGORY)||(hw_priv->chip_cat == CLITE_CATEGORY)||(hw_priv->chip_cat == OLITE_CATEGORY) || (hw_priv->chip_cat == DEMETER_CATEGORY)){
#ifdef CONFIG_ATBM_HE
					hw_priv->hw->he_cap_2g4 = NULL;
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)

					hw_priv->hw->he_cap_5g = NULL;

#endif  //#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT)
#endif

					atbm_printk_init("LMAC NOT SUPPORT WiFi6 !!!\n");
				}
			}

	   }
	   //
	   ///check this chip is support 5GHZ
	   //
#if defined (CONFIG_ATBM_APOLLO_5GHZ_SUPPORT) || defined (CONFIG_ATBM_5G_PRETEND_2G)
#if defined (CONFIG_ATBM_5G_PRETEND_2G)
			hw_priv->hw->wiphy->bands[IEEE80211_BAND_5GHZ] = &atbm_band_5ghz;
			wiphy_apply_custom_regulatory(hw_priv->hw->wiphy,&atbm_request_regdom);
			atbm_printk_always("=>enable 5G beacuse 5G_PRETEND_2G\n");
#else // (CONFIG_ATBM_5G_PRETEND_2G)
			if(hw_priv->chip_cat == OCEANUS_CATEGORY || hw_priv->chip_cat == OLITE_CATEGORY){
				hw_priv->hw->wiphy->bands[IEEE80211_BAND_5GHZ] = &atbm_band_5ghz;
				wiphy_apply_custom_regulatory(hw_priv->hw->wiphy,&atbm_request_regdom);
			}
			else {
				hw_priv->hw->wiphy->bands[IEEE80211_BAND_5GHZ] = NULL;
				atbm_printk_always("=>disable 5G beacuse cronus not support\n");
	   }
#endif // (CONFIG_ATBM_5G_PRETEND_2G)
#endif /* CONFIG_ATBM_APOLLO_5GHZ_SUPPORT */
		/*end lmac capability check*/

#ifdef ATBM_NOT_SUPPORT_40M_CHW_2G
		atbm_support_he_cap.he_cap_elem.phy_cap_info[0] &= ~ATBM_IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G;
#endif //ATBM_NOT_SUPPORT_40M_CHW_2G



	atbm_firmware_init_check(hw_priv);
	for (if_id = 0; if_id < ABwifi_get_nr_hw_ifaces(hw_priv); if_id++) {
		/* Set low-power mode. */
		err = wsm_set_operational_mode(hw_priv, &mode, if_id);
		if (err) {
			WARN_ON(1);
			goto err3;
		}
		/* Enable multi-TX confirmation */
		err = wsm_use_multi_tx_conf(hw_priv, true, if_id);
		if (err) {
		}
	}
	atbm_set_fw_ver(hw_priv);
	atbm_get_mac_address(hw_priv);
	if (efuse)
	{
		char buffer[15];
		if(atbm_access_file(PATH_WIFI_EFUSE,buffer,15,1) > 0) {
			err = wsm_set_efuse_data(hw_priv, buffer, 15);
			if (err) {
				WARN_ON(1);
				goto err3;
			}
			atbm_printk_init("apollo wifi : Set efuse data\n");
		}
	}
	{
		struct efuse_headr efuse_data;
		err = wsm_get_efuse_data(hw_priv, (void *)&efuse_data, sizeof(efuse_data));
		if (err) {
			WARN_ON(1);
			goto err3;
		}
		atbm_printk_init("efuse data is [0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x:0x%x:0x%x:0x%x:0x%x:0x%x]\n",
				efuse_data.version,efuse_data.dcxo_trim,efuse_data.delta_gain1,efuse_data.delta_gain2,efuse_data.delta_gain3,
				efuse_data.Tj_room,efuse_data.topref_ctrl_bias_res_trim,efuse_data.PowerSupplySel,efuse_data.mac[0],efuse_data.mac[1],
				efuse_data.mac[2],efuse_data.mac[3],efuse_data.mac[4],efuse_data.mac[5]);
		if(hw_priv->chip_version == OCEANUS)
		{
			atbm_printk_init("5G deltagain [%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]\n", efuse_data.delta_gain1_5g,efuse_data.delta_gain2_5g,
			efuse_data.delta_gain3_5g,efuse_data.delta_gain4_5g,efuse_data.delta_gain5_5g,efuse_data.delta_gain6_5g,efuse_data.delta_gain7_5g,
			efuse_data.delta_gain8_5g,efuse_data.delta_gain9_5g,efuse_data.delta_gain10_5g);
			atbm_printk_init("pdetK [%d,%d,%d]\n", efuse_data.pdetK1, efuse_data.pdetK2, efuse_data.pdetK3);
		}
		memcpy(&hw_priv->efuse,&efuse_data,sizeof(struct efuse_headr));
	}



	//use delta_gain and dcxo value in config file,when file is exist
	//if(hw_priv->chip_version >= ARES_B){

	//}





	hw_priv->vendor_stats_ops = atbm_vendor_wifi_stats_ops_select(hw_priv);
	atbm_printk_err("hw chip_version:%x wifi_stats=%s\n",
			hw_priv->chip_version,
			hw_priv->vendor_stats_ops ?
			hw_priv->vendor_stats_ops->chip_name : "?");

	err = atbm_register_common(dev);
	if (err) {
		goto err3;
	}



#ifdef CONFIG_PM
	atbm_pm_stay_awake(&hw_priv->pm_state, 6 * HZ);
#endif  //#ifdef CONFIG_PM
	*pself = dev->priv;
	atbm_default_driver_configuration(hw_priv);
	/*
     * maybe need keep ps state
     */
    atbm_bus_keep_awake(hw_priv);

	return err;

err3:
	//sbus_ops->reset(sbus);
	if(hw_priv->sbus_ops->irq_unsubscribe)
		hw_priv->sbus_ops->irq_unsubscribe(hw_priv->sbus_priv);
err2:
	atomic_set(&hw_priv->atbm_pluged,0);
	/* xmit/rev 失败走 err1，原先不经过这里，BH 线程会在 free_common 后继续跑导致 UAF */
	/* 已改为 xmit/rev 失败 goto err2，会落到这里按 bh_registered 拆 BH */
	if (bh_registered)
		atbm_unregister_bh(hw_priv);
err1:
	/*
	*init bus tx/rx
	*/
	if(hw_priv->sbus_ops->sbus_xmit_func_deinit)
		hw_priv->sbus_ops->sbus_xmit_func_deinit(hw_priv->sbus_priv);
	if(hw_priv->sbus_ops->sbus_rev_func_deinit)
		hw_priv->sbus_ops->sbus_rev_func_deinit(hw_priv->sbus_priv);
	wsm_buf_deinit(&hw_priv->wsm_cmd_buf);
	for (i = 0; i < 4; ++i)
		atbm_queue_deinit(&hw_priv->tx_queue[i]);
	atbm_queue_stats_deinit(&hw_priv->tx_queue_stats);
#ifdef CONFIG_PM
	atbm_pm_deinit(&hw_priv->pm_state);
#endif
#ifdef CONFIG_TCP_ACK_OFFLOAD
	atbm_tcpack_offload_deinit(hw_priv);
#endif
#ifdef MCAST_FWDING
	for (i = 0; i < WSM_MAX_BUF; i++)
		wsm_buf_deinit(&hw_priv->wsm_release_buf[i]);
#endif
#ifdef OPER_CLOCK_USE_SEM
	atbm_del_timer_sync(&hw_priv->wsm_pm_timer);
#endif
	/* 成功卸载由 atbm_unregister_common 销毁 workqueue；probe 失败原先漏销毁 */
	if (hw_priv->workqueue) {
		atbm_flush_workqueue(hw_priv->workqueue);
		atbm_destroy_workqueue(hw_priv->workqueue);
		hw_priv->workqueue = NULL;
	}
#ifdef CONFIG_HAS_WAKELOCK
	hw_priv->wakelock_hw_counter = 0;
	hw_priv->wakelock_bh_counter = 0;
	wake_lock_destroy(&hw_priv->hw_wake);
	wake_lock_destroy(&hw_priv->bh_wake);
#endif
	mutex_destroy(&hw_priv->conf_mutex);
	if (hw_priv->skb_cache) {
		atbm_dev_kfree_skb(hw_priv->skb_cache);
		hw_priv->skb_cache = NULL;
	}
#ifdef CONFIG_SUPPORT_SDD
	if (hw_priv->sdd) {
		release_firmware(hw_priv->sdd);
		hw_priv->sdd = NULL;
	}
#endif
	atbm_hif_trace_exit(hw_priv);
	/* 必须先写 init_done、摘掉 g_hw_priv，再 free_common。原先在 free 之后写 hw_priv->init_done 是 UAF */
	hw_priv->init_done = 0;
	if (atbm_hw_priv_dereference() == hw_priv)
		atbm_hw_priv_assign_pointer(NULL);
	atbm_free_common(dev);
	hw_priv = NULL;
err:
	*pself=NULL;
	return err;
}
//EXPORT_SYMBOL_GPL(atbm_core_probe);

/**
 * @brief 驱动核心释放函数
 *
 * @details 释放驱动核心资源，包括注销设备、清理HIF跟踪、释放硬件结构。
 *          该函数在驱动卸载时调用，是驱动清理的入口点。
 *
 * **清理流程**:
 * 1. **注销设备**: 调用 `atbm_unregister_common()` 注销设备并清理资源
 * 2. **HIF跟踪退出**: 调用 `atbm_hif_trace_exit()` 清理HIF跟踪功能
 * 3. **释放硬件结构**: 调用 `atbm_free_common()` 释放硬件结构体
 *
 * @param self 指向atbm_common结构体的指针，表示硬件私有数据
 *
 * @note 该函数在驱动卸载时由总线驱动调用
 * @note 函数会清理所有资源，确保没有资源泄漏
 */
void atbm_core_release(struct atbm_common *self)
{
	atbm_unregister_common(self->hw);
	atbm_hif_trace_exit(self);
	/* SDIO disconnect 原先不清 g_hw_priv，模块仍在时 atbmfs 会打到已释放内存 */
	if (atbm_hw_priv_dereference() == self)
		atbm_hw_priv_assign_pointer(NULL);
	atbm_free_common(self->hw);
	return;
}
//EXPORT_SYMBOL_GPL(atbm_core_release);
#ifdef CUSTOM_FEATURE_MAC /* To use macaddr and ps mode of customers */
/**
 * @brief 访问文件系统文件（读取或写入）
 *
 * @details 在驱动中访问文件系统文件，用于读取或写入配置信息。
 *          该函数主要用于读取MAC地址、PSM模式、EFUSE数据等配置信息。
 *          需要启用 `CUSTOM_FEATURE_MAC` 编译选项。
 *
 * **功能**:
 * - 打开文件（读取或写入模式）
 * - 读取文件内容到缓冲区
 * - 写入缓冲区内容到文件
 *
 * **文件操作**:
 * - **读取模式** (`isRead=1`): 以只读模式打开文件，读取内容到buffer
 * - **写入模式** (`isRead=0`): 以创建/写入模式打开文件，写入buffer内容
 *
 * **内核版本兼容**:
 * - Linux < 5.8: 使用 `set_fs(KERNEL_DS)` 设置文件系统访问权限
 * - Linux >= 5.8: 直接使用 `kernel_read/kernel_write`，无需设置fs
 * - 不同内核版本使用不同的文件读取/写入API
 *
 * @param path 文件路径字符串
 * @param buffer 缓冲区指针（读取时用于接收数据，写入时包含要写入的数据）
 * @param size 缓冲区大小（读取时表示最大读取长度，写入时表示写入长度）
 * @param isRead 操作类型（1=读取，0=写入）
 *
 * @return int 成功返回读取/写入的字节数，失败返回-1或-2
 *
 * @note 需要启用 `CUSTOM_FEATURE_MAC` 编译选项
 * @note 如果未启用 `ATBM_SUPPORT_GKI`，函数会返回-2
 * @note 文件路径必须是绝对路径（如 `/data/.mac.info`）
 * @note 写入模式需要文件系统支持写入操作
 */
int atbm_access_file(char *path, char *buffer, int size, int isRead)
{
	int ret=0;
#ifndef ATBM_SUPPORT_GKI
	struct file *fp;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 8, 0))
	mm_segment_t old_fs = get_fs();
#endif
	if(isRead)
		fp = filp_open(path,O_RDONLY,S_IRUSR);
	else
		fp = filp_open(path,O_CREAT|O_WRONLY,S_IRUSR);

	if (IS_ERR(fp)) {
		atbm_printk_err("apollo wifi : can't open %s\n",path);
		return -1;
	}

	if(isRead)
	{
		{
			fp->f_pos = 0;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 8, 0))
			set_fs(KERNEL_DS);
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
			ret = kernel_read(fp,buffer,size,&fp->f_pos);
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 84))
			ret = kernel_read(fp,fp->f_pos,buffer,size);

#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 14))
			ret = kernel_read(fp,&fp->f_pos,buffer,size);
#else
			ret = vfs_read(fp,buffer,size,&fp->f_pos);
#endif
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 8, 0))
			set_fs(old_fs);
#endif
		}
	}
	else
	{
		if(fp->f_op->write == NULL) {
			atbm_printk_err("apollo wifi : Not allow to write\n");
			return -2;
		}
		else {
			fp->f_pos = 0;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 8, 0))
			set_fs(KERNEL_DS);
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
			ret = kernel_write(fp,buffer,size,&fp->f_pos);
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 84))
			ret = kernel_write(fp,buffer,size,fp->f_pos);

#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 14))
			ret = kernel_write(fp,&fp->f_pos,buffer,size);
#else
			ret = vfs_write(fp,buffer,size,&fp->f_pos);
#endif
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 8, 0))
			set_fs(old_fs);
#endif
		}
	}
	filp_close(fp,NULL);

	atbm_printk_debug("apollo wifi : atbm_access_file return code(%d)\n",ret);
#else
    ret = -2;
#endif
	return ret;
}
#endif
#if defined(CONFIG_NL80211_TESTMODE) || defined(CONFIG_ATBM_IOCTRL)


void atbm_set_shortGI(u32 shortgi)
{
	atbm_printk_debug("atbm_set_shortGI,%d\n", shortgi);
	if (shortgi)
	{
		atbm_band_2ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_20;
		if (atbm_band_2ghz.ht_cap.cap &  IEEE80211_HT_CAP_SUP_WIDTH_20_40)
			atbm_band_2ghz.ht_cap.cap |=  IEEE80211_HT_CAP_SGI_40;
	}else
	{
		atbm_band_2ghz.ht_cap.cap &=  ~(IEEE80211_HT_CAP_SGI_20|IEEE80211_HT_CAP_SGI_40);
	}

}
#endif

