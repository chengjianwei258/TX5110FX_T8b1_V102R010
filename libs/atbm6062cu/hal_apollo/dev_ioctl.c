
/*
 * Mac80211 STA API for altobeam APOLLO drivers
 *
 * Copyright (c) 2016, altobeam
 *
 * Based on:
 * Copyright (c) 2010, stericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include <linux/module.h>
#include <linux/vmalloc.h>
#include <linux/sched.h>
#include <linux/firmware.h>
#include <linux/if_arp.h>
#include <linux/ipv6.h>
#include <linux/icmpv6.h>
#include <linux/cdev.h>
#include <linux/math64.h>

#include <net/ndisc.h>

#include "apollo.h"
#include "sta.h"
#include "ap.h"
#include "fwio.h"
#include "bh.h"
#include "debug.h"
#include "wsm.h"
#include "hwio.h"
//#ifdef CONFIG_ATBM_APOLLO_TESTMODE
#include "atbm_testmode.h"
#include <net/netlink.h>
//#endif /* CONFIG_ATBM_APOLLO_TESTMODE */

#include "net/atbm_mac80211.h"
#include "dbg_event.h"
#include "smartconfig.h"

#include "mac80211/ieee80211_i.h"
#include "mac80211/atbm_common.h"
#include "internal_cmd.h"

#include "mac80211/rc80211_hmac.h"

#ifdef CONFIG_ATBM_DEV_IOCTL
#include "dev_ioctl.h"

#define ATBM_DEV_IOCTL_DEBUG 1

#if ATBM_DEV_IOCTL_DEBUG
#define dev_printk(...) atbm_printk_always(__VA_ARGS__)
#else
#define dev_printk(...)
#endif

extern int g_EtfRxMode;
extern u16 g_ch_idle_ratio;

//extern int atbm_get_work_channel(struct ieee80211_sub_if_data *sdata);
//extern unsigned int atbm_wifi_status_get(void);
extern int atbm_change_iface_to_monitor(struct net_device *dev);
extern void ieee80211_connection_loss(struct ieee80211_vif *vif);
extern int ieee80211_set_channel(struct wiphy *wiphy,
                 struct net_device *netdev,
                 struct ieee80211_channel *chan,
                 enum nl80211_channel_type channel_type);
int __ieee80211_set_channel(struct wiphy *wiphy,
				 struct net_device *netdev,
				 struct ieee80211_channel *chan,
				 enum nl80211_channel_type channel_type);
extern int atbm_str2mac(char *dst_mac, char *src_str);
extern void atbm_set_freq(struct ieee80211_local *local);
extern void atbm_set_tx_power(struct atbm_common *hw_priv, int txpw);
extern u32 atbm_rand(void);
extern int wsm_start_tx_v2(struct atbm_common *hw_priv, struct ieee80211_vif *vif );
extern int wsm_start_tx(struct atbm_common *hw_priv, struct ieee80211_vif *vif);
extern int wsm_stop_tx(struct atbm_common *hw_priv);
extern u32 atbm_get_chip_version(struct atbm_common *hw_priv);
extern void atbm_set_special_oui(struct atbm_common *hw_priv, char *pdata, int len);
extern int atbm_DCXOCodeWrite(struct atbm_common *hw_priv,int data);
extern u8 atbm_DCXOCodeRead(struct atbm_common *hw_priv);
extern void atbm_internal_set_power_target(int power_target);
extern int atbm_internal_get_power_target();

static int atbm_dev_ioctl_sta_get_status(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_sta_get_rssi(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_txpower(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_txrate(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_all_txPower(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_efuse_mac(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_efuse_dcxo(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_efuse_deltagain(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_ap_info(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_sta_info(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_sta_info_new(struct net_device *dev, struct altm_wext_msg *msg);

static int atbm_dev_set_sta_scan(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_freq(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_special_oui(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_sta_dis(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_iftype(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_adaptive(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_txpwr_dcxo(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_atbm_get_work_channel(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_best_channel_scan(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_best_channel_scan2(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_best_channel_scan3(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_best_channel_scan_optional(struct net_device *dev, struct altm_wext_msg *msg);

static int atbm_dev_set_power_target(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_power_target(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_dcxo(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_dcxo(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_rssi(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_rx_statistics(struct net_device *dev, struct altm_wext_msg *msg);

int atbm_dev_get_ap_list(struct net_device *dev, struct altm_wext_msg *msg);
int atbm_dev_get_tp_rate(struct net_device *dev, struct altm_wext_msg *msg);
extern void etf_param_init(struct atbm_common *hw_priv);
int atbm_dev_etf_test(struct net_device *dev, struct altm_wext_msg *msg);
int atbm_dev_etf_get_result(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_stop_tx(struct net_device *dev, struct altm_wext_msg *msg);

static int atbm_dev_start_tx(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_stop_rx(struct net_device *dev, struct altm_wext_msg *msg);

static int atbm_dev_start_rx(struct net_device *dev, struct altm_wext_msg *msg);

#ifdef CONFIG_IEEE80211_SPECIAL_FILTER

static int atbm_dev_set_special_filter(struct net_device *dev, struct altm_wext_msg *msg);
#endif
static int atbm_dev_set_country_code(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_driver_version(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_efuse(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_snr(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_noise_level(struct net_device *dev, struct altm_wext_msg *msg);
static int  atbm_dev_set_cail_auto_ppm(struct net_device *dev, struct altm_wext_msg *msg);

static int atbm_dev_get_vendor_special_ie(struct net_device *dev, struct altm_wext_msg *msg);

#ifdef CONFIG_ATBM_STA_LISTEN
extern int ieee80211_set_sta_channel(struct ieee80211_sub_if_data *sdata,int channel);
static int atbm_dev_set_sta_listen_channel(struct net_device *dev, struct altm_wext_msg *msg);
#endif
extern 	u32 atbm_get_chip_crystal_type(struct atbm_common *hw_priv);
static int atbm_dev_get_cail_ppm_results(struct net_device *dev, struct altm_wext_msg *msg);
#if 0
static int atbm_dev_set_efuse_dcxo(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_efuse_deltagain(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_efuse_mac(struct net_device *dev, struct altm_wext_msg *msg);
#endif
static int atbm_dev_set_efuse_gain_compensation_value(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_etf_rx_results(struct net_device *dev, struct altm_wext_msg *msg);
#ifdef CONFIG_ATBM_SUPPORT_AP_CONFIG

static int atbm_dev_set_fix_scan_channel(struct net_device *dev, struct altm_wext_msg *msg);
#endif

#ifdef CONFIG_JUAN_MISC

static int atbm_dev_set_ap_tim_control(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_ap_tim_control(struct net_device *dev, struct altm_wext_msg *msg);

#endif
extern char * atbm_get_chip_type(void);
static int atbm_dev_get_chip_name(struct net_device *dev, struct altm_wext_msg *msg);
#ifdef TP_TWO_ANT_FUNC

static int atbm_dev_set_ant_control(struct net_device *dev, struct altm_wext_msg *msg);
#endif
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT

static int atbm_dev_set_private_mgmt_frame(struct net_device *dev, struct altm_wext_msg *msg);
#endif
static int atbm_dev_send_special_probe_req(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_tx_pkt_status(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_beacon_loss_cnt(struct net_device *dev, struct altm_wext_msg *msg);
#ifdef ATBM_USE_FASTLINK
static int atbm_dev_reset_fastlink(struct net_device *dev, struct altm_wext_msg *msg);
#endif
static int atbm_dev_set_ampdu(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_single_scan_time(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_cca_threshold(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_cca_threshold(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_rts_threshold(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_rts_threshold(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_txpower_table(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_set_temp_dcxo_table(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_temprature(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_ioctl_set_txpower_single(struct net_device *dev, struct altm_wext_msg *msg);
#if 0 /* 九安限制扫描先关掉，见 06fbf275 */
static int atbm_dev_set_scan_channel_limit(struct net_device *dev, struct altm_wext_msg *msg);
#endif
static int atbm_dev_get_ideal_tp(struct net_device *dev, struct altm_wext_msg *msg);
#ifdef CONFIG_ATBM_SUPPORT_CSI
static int atbm_dev_set_csi_start(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_rx_csi(struct net_device *dev, struct altm_wext_msg *msg);
#endif
#ifdef SUPPORT_FW_RUNTIME_TYPE_SWITCH
static int atbm_dev_set_fw_runtime_type(struct net_device *dev, struct altm_wext_msg *msg);
static int atbm_dev_get_fw_runtime_type(struct net_device *dev, struct altm_wext_msg *msg);
#endif

extern u8 ETF_bStartTx;
extern u8 ETF_bStartRx;
extern char ch_and_type[20];
extern int tx_rate;
extern u8 ucWriteEfuseFlag;
extern u32 chipversion;
extern struct rxstatus_signed gRxs_s;
extern struct etf_test_config etf_config;


dev_ioctl_cmd_t dev_cmd[]={
	{ATBM_DEV_IO_GET_STA_STATUS,atbm_dev_ioctl_sta_get_status,
				"ATBM_DEV_IO_GET_STA_STATUS:sta mode get connect status"},
	{ATBM_DEV_IO_GET_STA_RSSI,atbm_dev_ioctl_sta_get_rssi,
				"ATBM_DEV_IO_GET_STA_RSSI:sta mode get rssi"},
	{ATBM_DEV_IO_GET_AP_INFO,atbm_dev_get_ap_info,
				"ATBM_DEV_IO_GET_AP_INFO : sta mode get connect ap information "},
	{ATBM_DEV_IO_GET_STA_INFO,atbm_dev_get_sta_info,
				"ATBM_DEV_IO_GET_STA_INFO:ap mode get connect sta information"},
	{ATBM_DEV_IO_SET_STA_SCAN,atbm_dev_set_sta_scan,
				"ATBM_DEV_IO_SET_STA_SCAN:sta mode , Scan private data,You can specify channel and mac address scanning"},
	{ATBM_DEV_IO_SET_FREQ,atbm_dev_set_freq,
				"ATBM_DEV_IO_SET_FREQ:any mode,Change the frequency corresponding to a channel"},
	{ATBM_DEV_IO_SET_SPECIAL_OUI,atbm_dev_set_special_oui,
				"ATBM_DEV_IO_SET_SPECIAL_OUI:Insert private data into the Management frame"},
	{ATBM_DEV_IO_SET_STA_DIS,atbm_dev_set_sta_dis,
				"ATBM_DEV_IO_SET_STA_DIS:sta mode , disconnect form"},
	{ATBM_DEV_IO_SET_IF_TYPE,atbm_dev_set_iftype,
				"ATBM_DEV_IO_SET_IF_TYPE:The manager mode is switched to the monitor mode"},
	{ATBM_DEV_IO_SET_ADAPTIVE,atbm_dev_set_adaptive,
				"ATBM_DEV_IO_SET_ADAPTIVE:Set the adaptive mode"},
	{ATBM_DEV_IO_SET_TXPWR_DCXO,atbm_dev_set_txpwr_dcxo,
				"ATBM_DEV_IO_SET_TXPWR_DCXO:set efuse deltagain & dcxo"},
	{ATBM_DEV_IO_SET_TXPWR,atbm_dev_ioctl_set_txpower,
				"ATBM_DEV_IO_SET_TXPWR:add tx power with 0,3,15,63"},
	{ATBM_DEV_IO_GET_WORK_CHANNEL,atbm_dev_atbm_get_work_channel,
				"ATBM_DEV_IO_GET_WORK_CHANNEL:Gets the current working channel"},
	{ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN,atbm_dev_set_best_channel_scan,
				"ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN:Channels can be restricted for scanning to determine the best channel "},
	{ATBM_DEV_IO_GET_AP_LIST,atbm_dev_get_ap_list,
				"ATBM_DEV_IO_GET_AP_LIST:sta mode to scan"},
	{ATBM_DEV_IO_GET_TP_RATE,atbm_dev_get_tp_rate,
				"ATBM_DEV_IO_GET_TP_RATE:Gets the throughput of the current link"},
//	{ATBM_DEV_IO_ETF_TEST,atbm_dev_etf_test,"ATBM_DEV_IO_ETF_TEST"},
//	{ATBM_DEV_IO_ETF_GET_RESULT,atbm_dev_etf_get_result,"ATBM_DEV_IO_ETF_GET_RESULT"},
	{ATBM_DEV_IO_ETF_START_TX,atbm_dev_start_tx,"ATBM_DEV_IO_ETF_START_TX"},
	{ATBM_DEV_IO_ETF_STOP_TX,atbm_dev_stop_tx,"ATBM_DEV_IO_ETF_STOP_TX"},
	{ATBM_DEV_IO_ETF_START_RX,atbm_dev_start_rx,"ATBM_DEV_IO_ETF_START_RX"},
	{ATBM_DEV_IO_ETF_STOP_RX,atbm_dev_stop_rx,"ATBM_DEV_IO_ETF_STOP_RX"},
	{ATBM_DEV_IO_GET_ETF_START_RX_RESULTS,atbm_dev_get_etf_rx_results,"ATBM_DEV_IO_GET_ETF_START_RX_RESULTS"},

	{ATBM_DEV_IO_FIX_TX_RATE,atbm_dev_ioctl_set_txrate,"ATBM_DEV_IO_FIX_TX_RATE"},
//	{ATBM_DEV_IO_MAX_TX_RATE,atbm_dev_ioctl_set_txrate,"ATBM_DEV_IO_MAX_TX_RATE"},
//	{ATBM_DEV_IO_TX_RATE_FREE,atbm_dev_ioctl_set_txrate,"ATBM_DEV_IO_TX_RATE_FREE"},
	{ATBM_DEV_IO_SET_EFUSE_MAC,atbm_dev_ioctl_set_efuse_mac,"ATBM_DEV_IO_SET_EFUSE_MAC"},
	{ATBM_DEV_IO_SET_EFUSE_DCXO,atbm_dev_ioctl_set_efuse_dcxo,"ATBM_DEV_IO_SET_EFUSE_DCXO"},
	{ATBM_DEV_IO_SET_EFUSE_DELTAGAIN,atbm_dev_ioctl_set_efuse_deltagain,"ATBM_DEV_IO_SET_EFUSE_DELTAGAIN"},
//	{ATBM_DEV_IO_MIN_TX_RATE,atbm_dev_ioctl_set_txrate,"ATBM_DEV_IO_MIN_TX_RATE"},
	{ATBM_DEV_IO_SET_RATE_ALL_POWER,atbm_dev_ioctl_set_all_txPower,"ATBM_DEV_IO_SET_RATE_POWER"},
#ifdef CONFIG_IEEE80211_SPECIAL_FILTER

	{ATBM_DEV_IO_SET_SPECIAL_FILTER,atbm_dev_set_special_filter,"ATBM_DEV_IO_SET_SPECIAL_FILTER"},
#endif
//#ifdef CONFIG_CPTCFG_CFG80211_COUNTRY_CODE

	{ATBM_DEV_IO_SET_COUNTRY_CODE,atbm_dev_set_country_code,"ATBM_DEV_IO_SET_COUNTRY_CODE"},
//#endif
	{ATBM_DEV_IO_GET_DRIVER_VERSION,atbm_dev_get_driver_version,"ATBM_DEV_IO_GET_DRIVER_VERSION"},
	{ATBM_DEV_IO_GET_EFUSE,atbm_dev_get_efuse,"ATBM_DEV_IO_GET_EFUSE"},

//	{ATBM_DEV_IO_SET_UPERR_PROCESS_PID,,},
#ifdef CONFIG_ATBM_SUPPORT_AP_CONFIG

	{ATBM_DEV_IO_SET_FIX_SCAN_CHANNEL,atbm_dev_set_fix_scan_channel,"ATBM_DEV_IO_SET_FIX_SCAN_CHANNEL"},
#endif
	{ATBM_DEV_IO_SET_AUTO_CALI_PPM,atbm_dev_set_cail_auto_ppm,"ATBM_DEV_IO_SET_AUTO_CALI_PPM"},
	{ATBM_DEV_IO_GET_CALI_REAULTS,atbm_dev_get_cail_ppm_results,"ATBM_DEV_IO_GET_CALI_REAULTS"},
	{ATBM_DEV_IO_SET_EFUSE_GAIN_COMPENSATION_VALUE,atbm_dev_set_efuse_gain_compensation_value,"ATBM_DEV_IO_SET_EFUSE_GAIN_COMPENSATION_VALUE"},
	{ATBM_DEV_IO_GET_VENDOR_SPECIAL_IE,atbm_dev_get_vendor_special_ie,"ATBM_DEV_IO_GET_VENDOR_SPECIAL_IE"},
#ifdef CONFIG_ATBM_STA_LISTEN

	{ATBM_DEV_IO_SET_STA_LISTEN_CHANNEL,atbm_dev_set_sta_listen_channel,"ATBM_DEV_IO_SET_STA_LISTEN_CHANNEL"},
#endif
#ifdef CONFIG_JUAN_MISC

	{ATBM_DEV_IO_SET_AP_TIM_CONTROL,atbm_dev_set_ap_tim_control,"ATBM_DEV_IO_SET_AP_TIM_CONTROL"},
	{ATBM_DEV_IO_GET_AP_TIM_CONTROL,atbm_dev_get_ap_tim_control,"ATBM_DEV_IO_GET_AP_TIM_CONTROL"},
#endif	
	{ATBM_DEV_IO_GET_CHIP_NAME,atbm_dev_get_chip_name,"ATBM_DEV_IO_GET_CHIP_NAME"},
#ifdef TP_TWO_ANT_FUNC

	{ATBM_DEV_IO_SET_ANT_CONTROL,atbm_dev_set_ant_control,"ATBM_DEV_IO_SET_ANT_CONTROL"},
#endif
#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT
	
	{ATBM_DEV_IO_SET_SEND_PRIVE_MGMT,atbm_dev_set_private_mgmt_frame,"ATBM_DEV_IO_SET_SEND_PRIVE_MGMT = 47"},
#endif	
	{ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN2,atbm_dev_set_best_channel_scan2,"best channel scan,static other channel same ssid"},
	{ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN3,atbm_dev_set_best_channel_scan3,"best channel scan without conn ap"},
	{ATBM_DEV_IO_SEND_PROBE_REQ,atbm_dev_send_special_probe_req,"ATBM_DEV_IO_SEND_PROBE_REQ = 53"},
	{ATBM_DEV_IO_GET_TX_PKT_STATUS,atbm_dev_get_tx_pkt_status,"get tx packet num and tx fail packet num!"},
	{ATBM_DEV_IO_SET_BEACON_LOSS_CNT,atbm_dev_set_beacon_loss_cnt,"sta mode set beacon loss conter "},
#ifdef ATBM_USE_FASTLINK
	{ATBM_DEV_IO_RESET_FASTLINK,atbm_dev_reset_fastlink,"ATBM_DEV_IO_RESET_FASTLINK"},
#endif
	{ATBM_DEV_IO_SET_AMPDU,atbm_dev_set_ampdu,"ATBM_DEV_IO_SET_AMPDU"},
	{ATBM_DEV_IO_SET_SINGLE_SCAN_TIME,atbm_dev_set_single_scan_time,"ATBM_DEV_IO_SET_SINGLE_SCAN_TIME"},
	{ATBM_DEV_IO_GET_NOISE_LEVEL,atbm_dev_get_noise_level,"ATBM_DEV_IO_GET_NOISE_LEVEL"},
	{ATBM_DEV_IO_GET_SNR,atbm_dev_get_snr,"ATBM_DEV_IO_GET_SNR"},
	{ATBM_DEV_IO_GET_CCA_THRESHOLD,atbm_dev_get_cca_threshold,"ATBM_DEV_IO_GET_CCA_THRESHOLD = 61"},
	{ATBM_DEV_IO_SET_CCA_THRESHOLD,atbm_dev_set_cca_threshold,"ATBM_DEV_IO_SET_CCA_THRESHOLD = 62"},
	{ATBM_DEV_IO_GET_RTS_THRESHOLD,atbm_dev_get_rts_threshold,"ATBM_DEV_IO_GET_RTS_THRESHOLD = 63"},
	{ATBM_DEV_IO_SET_RTS_THRESHOLD,atbm_dev_set_rts_threshold,"ATBM_DEV_IO_SET_RTS_THRESHOLD = 64"},
//	{ATBM_DEV_IO_GET_AP_INFO_NEW,atbm_dev_get_ap_info,
//				"ATBM_DEV_IO_GET_AP_INFO = 64 : sta mode get connect ap information "},
	{ATBM_DEV_IO_GET_STA_INFO_NEW,atbm_dev_get_sta_info_new,
				"ATBM_DEV_IO_GET_STA_INFO = 49:ap mode get connect sta information"},
	{ATBM_DEV_IO_GET_TX_POWER_TABLE,atbm_dev_get_txpower_table,"ATBM_DEV_IO_GET_TX_POWER_TABLE = 65"},
	{ATBM_DEV_IO_SET_TEMP_DCXO_TABLE,atbm_dev_set_temp_dcxo_table,"ATBM_DEV_IO_SET_TEMP_DCXO_TABLE = 66 "},
	{ATBM_DEV_IO_GET_CHIP_TEMPATURE,atbm_dev_get_temprature,"ATBM_DEV_IO_GET_CHIP_TEMPATURE = 67"},
	{ATBM_DEV_IO_SET_TXPWR_SINGLE,atbm_dev_ioctl_set_txpower_single,"ATBM_DEV_IO_SET_TXPWR_SINGLE = 68"},
	{ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN_OPTIONAL,atbm_dev_set_best_channel_scan_optional,"ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN_OPTIONAL = 69"},
#if 0 /* 九安限制扫描先关掉：只写不读，限制不生效 */
	{ATBM_DEV_IO_SET_SCAN_CHANNEL_LIMIT,atbm_dev_set_scan_channel_limit,"ATBM_DEV_IO_SET_SCAN_CHANNEL_LIMIT = 70"},
#endif
	{ATBM_DEV_IO_ETF_SET_POWER_TARGET,atbm_dev_set_power_target,"ATBM_DEV_IO_ETF_SET_POWER_TARGET = 71"},
	{ATBM_DEV_IO_ETF_GET_POWER_TARGET,atbm_dev_get_power_target,"ATBM_DEV_IO_ETF_GET_POWER_TARGET = 72"},
	{ATBM_DEV_IO_ETF_SET_DCXO,atbm_dev_set_dcxo,"ATBM_DEV_IO_ETF_SET_DCXO = 73"},
	{ATBM_DEV_IO_ETF_GET_DCXO,atbm_dev_get_dcxo,"ATBM_DEV_IO_ETF_GET_DCXO = 74"},
	{ATBM_DEV_IO_ETF_GET_RSSI,atbm_dev_get_rssi,"ATBM_DEV_IO_ETF_GET_RSSI = 75"},
	{ATBM_DEV_IO_ETF_GET_RX_STATISTICS,atbm_dev_get_rx_statistics,"ATBM_DEV_IO_ETF_GET_RX_STATISTICS = 76"},
	{ATBM_DEV_IO_GET_IDEAL_TP,atbm_dev_get_ideal_tp,"ATBM_DEV_IO_GET_IDEAL_TP = 77"},
#ifdef CONFIG_ATBM_SUPPORT_CSI
	{ATBM_DEV_IO_SET_CSI_START,atbm_dev_set_csi_start,"ATBM_DEV_IO_SET_CSI_START = 78"},
	{ATBM_DEV_IO_GET_CSI,atbm_dev_get_rx_csi,"ATBM_DEV_IO_GET_CSI = 79"},
#endif
#ifdef SUPPORT_FW_RUNTIME_TYPE_SWITCH
	{ATBM_DEV_IO_SET_FW_RUNTIME_TYPE,atbm_dev_set_fw_runtime_type,"ATBM_DEV_IO_SET_FW_RUNTIME_TYPE = 80"},
	{ATBM_DEV_IO_GET_FW_RUNTIME_TYPE,atbm_dev_get_fw_runtime_type,"ATBM_DEV_IO_GET_FW_RUNTIME_TYPE = 81"},
#endif
	{-1,NULL,NULL},

};




#if 0 /* 九安限制扫描先关掉，功能有bug，也不确定是否有用户使用，见 06fbf275 */
int atbm_dev_set_scan_channel_limit(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;

 	struct atbm_scan_chan_limit ch_ilmit;

	int *ptr = NULL;

	/* 2.4G 按 u8 取 externData[0/1]；5G 从 &externData[2] 当 int* 取，未对齐。
	 * 写入 local 后扫描路径不读，限制实际不生效。 */
	ch_ilmit.channel_2_4G_start = msg->externData[0];
	ch_ilmit.channel_2_4G_end = msg->externData[1];
	ptr = (int *)&msg->externData[2];
	ch_ilmit.channel_5G_start = ptr[0];
	ch_ilmit.channel_5G_end = ptr[1];

	if(ieee80211_set_scan_channel_limit(local,&ch_ilmit) < 0){
		atbm_printk_err("%s : set channel fail!\n",__func__);
		return -1;
	}
	return 0;	
}
#endif

#ifdef CONFIG_IEEE80211_SEND_SPECIAL_MGMT

enum atbm_private_mgmt{
	ATBM_PRIVATE_PROBE_RESP = 1,
	ATBM_PRIVATE_ACTION		= 2,
};
extern int ieee80211_send_action_mgmt_queue(struct atbm_common *hw_priv,char *buff,bool start);
extern int ieee80211_send_probe_resp_mgmt_queue(struct atbm_common *hw_priv,char *buff,bool start);

static int atbm_dev_set_private_mgmt_frame(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;
	int subtype = msg->value;
	int start_send = msg->externData[0];
	int work_chan;
	
	

	switch(subtype){
		case ATBM_PRIVATE_PROBE_RESP:{
				if (!ieee80211_sdata_running(sdata)){
					atbm_printk_err("atbm_dev_set_private_mgmt_frame:net interface not runing! \n");
					return  -EINVAL;

				}
				if(sdata->vif.type != NL80211_IFTYPE_AP){
					atbm_printk_err("atbm_dev_set_private_mgmt_frame , not ap mode! \n");
					return false;
				}
				if(start_send == 0){
					//hw_priv->start_send_prbresp = false;
					ieee80211_send_probe_resp_mgmt_queue(hw_priv,NULL,0);
				}else{
					struct atbm_vendor_cfg_ie private_ie;
					struct atbm_ap_vendor_cfg_ie ap_vendor_cfg_ie;
					char* ptr = NULL;//, * str = NULL;
					memset(&ap_vendor_cfg_ie,0,sizeof(struct atbm_ap_vendor_cfg_ie));
					memset(&private_ie,0,sizeof(struct atbm_vendor_cfg_ie));
					private_ie.ie_id = 221;
					private_ie.OUI[0] = (ATBM_6441_PRIVATE_OUI >> 24) & 0xFF;
					private_ie.OUI[1] = (ATBM_6441_PRIVATE_OUI >> 16) & 0xFF;
					private_ie.OUI[2] = (ATBM_6441_PRIVATE_OUI >> 8) & 0xFF;
					private_ie.OUI[3] = ATBM_6441_PRIVATE_OUI & 0xFF;
					ptr = strchr(&msg->externData[1],',');
					
					//sscanf(&msg->externData[1],"%s,%s",private_ie.ssid,private_ie.password);
					private_ie.ssid_len = ptr - &msg->externData[1];
					memcpy(private_ie.ssid,&msg->externData[1],private_ie.ssid_len);
					//private_ie.ssid_len = strlen(private_ie.ssid);
					//
					private_ie.password_len = strlen(ptr+1);
					memcpy(private_ie.password,ptr+1,private_ie.password_len);
					
					private_ie.ie_len = sizeof(struct atbm_vendor_cfg_ie) - 2;

					atbm_printk_err("sdata:%p,ssid=%s , ssid_len = %d,psk=%s,psk_len=%d \n",sdata,
							private_ie.ssid,private_ie.ssid_len,private_ie.password,private_ie.password_len);
					
					

					memcpy(&ap_vendor_cfg_ie.private_ie , &private_ie,sizeof(struct atbm_vendor_cfg_ie)); 
					
					ap_vendor_cfg_ie.ap_sdata = sdata;
					ieee80211_send_probe_resp_mgmt_queue(hw_priv,(char *)&ap_vendor_cfg_ie,1);

					
				
				}
		
			}break;
		case ATBM_PRIVATE_ACTION:{
				if (!ieee80211_sdata_running(sdata)){
					atbm_printk_err("atbm_ioctl_send_action:net interface not runing! \n");

					return  -EINVAL;

				}
				if(sdata->vif.type != NL80211_IFTYPE_AP){
					work_chan = atbm_get_work_channel(sdata,1);
					if(!work_chan){
						atbm_printk_err("atbm_ioctl_send_action: work chan = 0! \n");
						return -1;
					}
					atbm_printk_err("atbm_ioctl_send_action:sdata->vif.type = %d %s\n",sdata->vif.type,sdata->vif.type == NL80211_IFTYPE_STATION?"STATION":"OTHER");
				}

				if(start_send == 0){
					ieee80211_send_action_mgmt_queue(hw_priv,NULL,0);
				}else{
					struct atbm_customer_action customer_action_ie; 
					memset(&customer_action_ie,0,sizeof(struct atbm_customer_action));
					customer_action_ie.sdata = sdata;
					customer_action_ie.action = msg->externData[1];
					ieee80211_send_action_mgmt_queue(hw_priv,(char *)&customer_action_ie,1);					
				}
			}break;
		default:{
			atbm_printk_err("atbm_dev_set_private_mgmt_frame:value = %d \n",msg->value);

		}break;
		



	}


	return 0;
}

#endif

/**
 * @brief 获取 STA 模式的连接状态
 *
 * @details 该函数用于获取 STA 模式下的 WiFi 连接状态（已关联/未关联）。
 *          通过调用 `atbm_get_sta_wifi_connect_status()` 获取连接状态，
 *          并将结果复制到用户空间缓冲区。
 *
 * **处理流程**:
 * 1. 从网络设备获取子接口数据结构（`sdata`）
 * 2. 调用 `atbm_get_sta_wifi_connect_status()` 获取连接状态
 * 3. 将连接状态（4字节整数）复制到 `msg->externData` 缓冲区
 * 4. 打印连接状态日志（用于调试）
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区
 *
 * @return int 始终返回0（成功）
 *
 * **返回值说明**:
 * - `msg->externData[0-3]`: 连接状态（4字节整数）
 *   - 非0: 已关联（ASSOC SUCCESS）
 *   - 0: 未关联（NOT CONNECT）
 *
 * @note 该函数适用于 STA 模式
 * @note 连接状态通过 `atbm_get_sta_wifi_connect_status()` 获取
 * @note 返回的状态值会复制到 `msg->externData` 的前4个字节
 *
 * @see atbm_get_sta_wifi_connect_status() - 获取 STA 连接状态的内部函数
 */
static int atbm_dev_ioctl_sta_get_status(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	int conn_state = atbm_get_sta_wifi_connect_status(sdata);
	memcpy(msg->externData, &conn_state, 4);
	atbm_printk_err("%s : %s \n",__func__,conn_state?"ASSOC SUCCESS":"NOT CONNECT");
	return 0;
}

/**
 * @brief 获取 STA 模式的 RSSI（接收信号强度指示）
 *
 * @details 该函数用于获取 STA 模式下当前关联 AP 的 RSSI 值。
 *          通过遍历本地 STA 列表，找到与当前接口匹配的 STA 信息，
 *          从 EWMA（指数加权移动平均）统计中读取平均信号强度。
 *
 * **处理流程**:
 * 1. 从网络设备获取子接口和本地数据结构
 * 2. 使用 RCU 读锁保护，遍历本地 STA 列表
 * 3. 查找接口类型为 STA 且匹配当前接口的 STA 信息
 * 4. 从 STA 的 EWMA 统计中读取平均信号强度（`avg_signal`）
 * 5. 将信号强度转换为 RSSI（取负值，单位：dBm）
 * 6. 将 RSSI 值（4字节整数）复制到 `msg->externData` 缓冲区
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区
 *
 * @return int 始终返回0（成功）
 *
 * **返回值说明**:
 * - `msg->externData[0-3]`: RSSI 值（4字节有符号整数，单位：dBm）
 *   - 范围：通常为 -100 到 0 dBm
 *   - 值越大表示信号越强（例如：-50 dBm 比 -80 dBm 强）
 *
 * @note 该函数适用于 STA 模式
 * @note 使用 RCU 读锁保护 STA 列表遍历，确保线程安全
 * @note RSSI 值从 EWMA 统计中获取，反映的是平均信号强度
 * @note 如果未找到匹配的 STA，RSSI 值为 0
 *
 * @see atbm_ewma_read() - 读取 EWMA 统计值
 * @see struct sta_info - STA 信息结构体
 */
static int atbm_dev_ioctl_sta_get_rssi(struct net_device *dev, struct altm_wext_msg *msg)
{
	
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
	struct sta_info *sta = NULL;
    int rssi = 0;
	
    rcu_read_lock();
    list_for_each_entry_rcu(sta, &local->sta_list, list) {					
        if (sta->sdata->vif.type == NL80211_IFTYPE_STATION && sta->sdata == sdata){	
            rssi = (s8) -atbm_ewma_read(&sta->avg_signal);
            memcpy(msg->externData, &rssi, 4);
            break;
        }
    }
    rcu_read_unlock();
	atbm_printk_err("%s : rssi = %d \n",__func__,rssi);
	return 0;
}
/**
 * @brief 设置发送功率
 *
 * @details 该函数用于设置 WiFi 设备的发送功率。通过 WSM（Wireless System Management）
 *          接口设置功率索引，然后调用硬件层函数应用功率设置。
 *
 * **处理流程**:
 * 1. 从网络设备获取硬件私有数据结构
 * 2. 从 `msg->externData[0]` 读取功率索引（4字节整数）
 * 3. 调用 `atbm_internal_wsm_txpwr()` 通过 WSM 接口设置功率
 * 4. 如果 WSM 设置成功，调用 `atbm_set_tx_power()` 应用功率设置
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->externData[0-3]`: 功率索引（4字节整数）
 *
 * @return int 成功返回0，失败返回-EINVAL
 *         - 0: 功率设置成功
 *         - -EINVAL: WSM 接口设置失败
 *
 * **功率索引说明**:
 * - 功率索引通常表示相对于最大功率的偏移量
 * - 具体含义取决于硬件实现和芯片类型
 * - 索引值越大，发送功率越高
 *
 * @note 该函数适用于所有接口类型（STA/AP）
 * @note 功率设置通过 WSM MIB 接口和硬件层函数共同完成
 * @note 如果 WSM 设置失败，不会调用硬件层函数
 *
 * @see atbm_internal_wsm_txpwr() - WSM 功率设置接口
 * @see atbm_set_tx_power() - 硬件层功率设置函数
 */
static int atbm_dev_ioctl_set_txpower(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);

	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;

    struct atbm_common *hw_priv = priv->hw_priv;
	struct ieee80211_internal_wsm_txpwr txpwr;
	int ret = 0;
	memcpy(&txpwr.txpwr_indx, &msg->externData[0], sizeof(int)); 
	if(atbm_internal_wsm_txpwr(hw_priv,&txpwr) == false){
		ret = -EINVAL;
	}else{
		atbm_set_tx_power(hw_priv,txpwr.txpwr_indx);
	}

	return 0;
}

extern void atbm_oceanus_set_tx_power(int functionIndex, int wifi_mode, int ofdm_mode, int bw, int rateIndex, int rateMax, int power);
extern void atbm_cronus_set_tx_power(int functionIndex, int wifi_mode, int ofdm_mode, int bw, int rateIndex, int rateMax, int power);
static int atbm_dev_ioctl_set_txpower_single(struct net_device *dev, struct altm_wext_msg *msg)
{
	atbm_wifi_tx_power_info txpwr_single;
	int ret = 0;
	int wifi_mode = 0;
	int ofdm_mode = 0;
	int rateMin = 0;
	int rateMax = 0;
	int bw = 0;
	memcpy(&txpwr_single, &msg->externData[0], sizeof(txpwr_single)); 
	
	txpwr_single.power = txpwr_single.power * 4;
	
	switch(txpwr_single.mode){
	case 0://DSSS
		wifi_mode = ATBM_WIFI_MODE_DSSS;
		rateMin = 0;
		rateMax = 3;
		break;
	case 1://LM
		wifi_mode  = ATBM_WIFI_MODE_OFDM;
		ofdm_mode = ATBM_WIFI_OFDM_MD_LM;
		rateMin = 0;
		rateMax = 7;
		break;
	case 2://MM
		wifi_mode  = ATBM_WIFI_MODE_OFDM;
		ofdm_mode = ATBM_WIFI_OFDM_MD_MM;
		rateMin = 0;
		rateMax = 7;
		break;
	case 3://HE-SU
		wifi_mode  = ATBM_WIFI_MODE_OFDM;
		ofdm_mode = ATBM_WIFI_OFDM_MD_HE_SU;
		rateMin = 0;
		rateMax = 11;
		break;
	case 4://VHT
		wifi_mode  = ATBM_WIFI_MODE_OFDM;
		ofdm_mode = ATBM_WIFI_OFDM_MD_VHT;
		rateMin = 0;
		rateMax = 9;//power表中20M/40M都有mcs9的寄存器
		break;
	default:
		break;
	}

	if((txpwr_single.mode < 0) || (txpwr_single.mode > 4)){
		atbm_printk_err("Invalid mode index\n");
		ret = -EINVAL;
		return ret;
	}

	if((txpwr_single.rate < rateMin) || (txpwr_single.rate > rateMax)){
		atbm_printk_err("Invalid rate index\n");
		ret = -EINVAL;
		return ret;
	}

	bw = bw?1:0;
	atbm_printk_err("power:%d\n", txpwr_single.power);

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		atbm_cronus_set_tx_power(txpwr_single.function_index, wifi_mode, ofdm_mode, bw, txpwr_single.rate, rateMax, txpwr_single.power);
	else
		atbm_oceanus_set_tx_power(txpwr_single.function_index, wifi_mode, ofdm_mode, bw, txpwr_single.rate, rateMax, txpwr_single.power);

	return ret;
}

/**
 * @brief 设置固定发送速率
 *
 * @details 该函数用于设置 WiFi 设备的固定发送速率，禁用动态速率控制。
 *          将用户传入的速率值转换为内部速率索引，并保存到全局变量 `tx_rate` 中。
 *
 * **处理流程**:
 * 1. 从网络设备获取硬件私有数据结构
 * 2. 从 `msg->value` 读取速率值
 * 3. 调用 `atbm_internal_rate_to_rateidx()` 将速率值转换为内部速率索引
 * 4. 如果转换成功（`rate_idx >= 0`），将速率索引保存到全局变量 `tx_rate`
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->value`: 速率值（具体格式取决于实现）
 *
 * @return int 始终返回0
 *
 * **速率值说明**:
 * - 速率值通过 `atbm_internal_rate_to_rateidx()` 转换为内部速率索引
 * - 如果转换失败（`rate_idx < 0`），不会更新 `tx_rate`
 * - 设置固定速率后，速率控制算法将使用该固定速率，不再动态调整
 *
 * @note 该函数适用于所有接口类型（STA/AP）
 * @note 速率值会被转换为内部速率索引格式
 * @note 全局变量 `tx_rate` 用于存储当前设置的固定速率索引
 * @note 如果速率值无效，不会更新 `tx_rate`，但函数仍返回成功
 *
 * @see atbm_internal_rate_to_rateidx() - 速率值转索引函数
 * @see tx_rate - 全局固定速率索引变量
 */
static int atbm_dev_ioctl_set_txrate(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);

	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;

    struct atbm_common *hw_priv = priv->hw_priv;
	int ret = 0;
	int rate_idx;
	
	atbm_printk_err("atbm_dev_ioctl_set_txrate:rate = %d \n",msg->value);
	rate_idx = atbm_internal_rate_to_rateidx(hw_priv,msg->value);
	if(rate_idx >= 0)
		tx_rate = rate_idx;

	return ret;
}

static int atbm_dev_ioctl_set_all_txPower(struct net_device *dev, struct altm_wext_msg *msg)
{

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);

	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;

    struct atbm_common *hw_priv = priv->hw_priv;
	int ret = 0;
	
	struct ieee80211_internal_rate_power_req power_req;

	memset(&power_req,0,sizeof(struct ieee80211_internal_rate_power_req));

	power_req.rate_index = msg->externData[0];
	power_req.power		 = msg->externData[1];

	if(atbm_internal_wsm_set_rate_power(hw_priv,&power_req) < 0){
		ret = -EINVAL;
	}else {
		ret = 0;
	}

	return 0;
}

static int atbm_dev_ioctl_set_efuse_mac(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;
	int ret = 0;
	u8 prv_mac[ETH_ALEN];
	
	memcpy(prv_mac,hw_priv->efuse.mac,ETH_ALEN);
	memcpy(hw_priv->efuse.mac,msg->externData,ETH_ALEN);

	if(atbm_save_efuse(hw_priv,&hw_priv->efuse) != 0){
		memcpy(hw_priv->efuse.mac,prv_mac,ETH_ALEN);
		ret = -EINVAL;
	}

	return ret;
}

static int atbm_dev_ioctl_set_efuse_dcxo(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;
	int ret = 0;
	u8 prv_dcxo = hw_priv->efuse.dcxo_trim;

	hw_priv->efuse.dcxo_trim = msg->externData[0];
	
	if(atbm_save_efuse(hw_priv,&hw_priv->efuse) != 0){
		hw_priv->efuse.dcxo_trim = prv_dcxo;
		ret = -EINVAL;
	}
	
	return ret;
}

static int atbm_dev_ioctl_set_efuse_deltagain(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;
	int ret = 0;
	
	u8 prv_deltagain1 = hw_priv->efuse.delta_gain1;
	u8 prv_deltagain2 = hw_priv->efuse.delta_gain2;
	u8 prv_deltagain3 = hw_priv->efuse.delta_gain3;

	hw_priv->efuse.delta_gain1 = msg->externData[0];
	hw_priv->efuse.delta_gain2 = msg->externData[1];
	hw_priv->efuse.delta_gain3 = msg->externData[2];

	if(atbm_save_efuse(hw_priv,&hw_priv->efuse) != 0){
		hw_priv->efuse.delta_gain1 = prv_deltagain1;
		hw_priv->efuse.delta_gain2 = prv_deltagain2;
		hw_priv->efuse.delta_gain3 = prv_deltagain3;
		ret = -EINVAL;
	}

	return ret;
}



/**
 * @brief 获取 AP 模式下的关联 STA 信息
 *
 * @details 该函数用于获取 AP 模式下所有已关联 STA 的信息，包括 RSSI、数据包统计、
 *          重传计数、接收速率等。信息通过用户空间缓冲区指针返回。
 *
 * **处理流程**:
 * 1. 分配 `atbm_wifi_ap_info` 结构体数组（最多 `WSM_MAX_NUM_LINK_AP` 个）
 * 2. 使用 RCU 读锁保护，遍历本地 STA 列表
 * 3. 查找接口类型为 AP 的 STA 信息
 * 4. 对每个匹配的 STA，提取以下信息：
 *    - RSSI（接收信号强度）
 *    - 接收/发送数据包计数
 *    - 发送重传计数
 *    - 最后接收速率索引
 *    - MAC 地址
 *    - 关联 STA 总数
 * 5. 从 `msg->externData[0]` 读取用户空间缓冲区指针
 * 6. 将 STA 信息数组复制到用户空间
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区指针
 *            - `msg->externData[0-3]`: 用户空间缓冲区指针（4字节指针）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENOMEM: 内存分配失败
 *         - -1: 复制到用户空间失败
 *
 * **返回数据结构** (`atbm_wifi_ap_info`):
 * - `wext_rssi`: RSSI 值（单位：dBm）
 * - `rx_packets`: 接收数据包计数
 * - `tx_packets`: 发送数据包计数
 * - `tx_retry_count`: 发送重传计数
 * - `last_rx_rate_idx`: 最后接收速率索引
 * - `wext_mac`: STA MAC 地址（6字节）
 * - `sta_cnt`: 关联 STA 总数
 *
 * @note 该函数适用于 AP 模式
 * @note 使用 RCU 读锁保护 STA 列表遍历，确保线程安全
 * @note 最多返回 `WSM_MAX_NUM_LINK_AP` 个 STA 的信息
 * @note 如果 STA 列表为空，返回空数组
 *
 * @see struct sta_info - STA 信息结构体
 * @see atbm_wifi_ap_info - AP 信息结构体定义
 */
static int atbm_dev_get_ap_info(struct net_device *dev, struct altm_wext_msg *msg)
{
    int i = 0;
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
    struct atbm_vif *priv =  (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;	
    struct sta_info *sta = NULL;
    atbm_wifi_ap_info *p_info;
    
    char *pdata = NULL;

    dev_printk("%s\n", __func__);
    
    if(msg == NULL){
        return -1;
    }
    if(!(p_info = (atbm_wifi_ap_info *)atbm_kzalloc(WSM_MAX_NUM_LINK_AP*sizeof(atbm_wifi_ap_info), GFP_KERNEL))){
        return -ENOMEM;
    }

    dev_printk("@@@ sta cnt %d\n", hw_priv->connected_sta_cnt);
    
    rcu_read_lock();
        
    list_for_each_entry_rcu(sta, &local->sta_list, list) {

        if(sta != NULL){
            if (sta->sdata->vif.type == NL80211_IFTYPE_AP){
                p_info[i].wext_rssi = (s8) -atbm_ewma_read(&sta->avg_signal);
                p_info[i].rx_packets = sta->rx_packets;
                p_info[i].tx_packets = sta->tx_packets;
                p_info[i].tx_retry_count = sta->tx_retry_count;
                p_info[i].last_rx_rate_idx = sta->last_rx_rate_idx;
                
               // memcpy(p_info[i].wext_mac, sta->sdata->vif.addr, ETH_ALEN);
				memcpy(p_info[i].wext_mac, sta->sta.addr, ETH_ALEN);
                p_info[i].sta_cnt = hw_priv->connected_sta_cnt;
            
                dev_printk("%d: MAC "DEV_MACSTR"\n", i, DEV_MAC2STR(p_info[i].wext_mac));
                dev_printk("    RSSI %d\n", p_info[i].wext_rssi);
                dev_printk("    RX Pkts %ld\n", p_info[i].rx_packets);
                dev_printk("    TX Pkts %ld\n", p_info[i].tx_packets);
                dev_printk("    TX Retry %ld\n", p_info[i].tx_retry_count);
                
                ++i;
            }else{
                msg->value = (s8) -atbm_ewma_read(&sta->avg_signal);
                atbm_printk_wext("# rssi %d\n", msg->value);
                break;
            }
        }

    }

    rcu_read_unlock();

    memcpy(&pdata, &msg->externData[0], 4);

    if(pdata != NULL){
        if (copy_to_user(pdata, p_info, WSM_MAX_NUM_LINK_AP*sizeof(atbm_wifi_ap_info))){
            ret = -1;
        }
    }
    
    if(p_info != NULL)
        atbm_kfree(p_info);
    
    return ret;
}

/**
 * @brief 获取 STA 模式下的连接信息（版本1）
 *
 * @details 该函数用于获取 STA 模式下当前关联 AP 的信息，包括 SSID、BSSID、RSSI、
 *          数据包统计、信道空闲率等。信息直接复制到 `msg->externData` 缓冲区。
 *
 * **处理流程**:
 * 1. 检查接口类型和连接状态（必须是 STA 模式且已关联）
 * 2. 分配 `atbm_wifi_sta_info` 结构体
 * 3. 使用 RCU 读锁保护，遍历本地 STA 列表
 * 4. 查找接口类型为 STA 的 STA 信息
 * 5. 从关联的 BSS（`ifmgd->associated`）提取 SSID
 * 6. 提取以下信息：
 *    - SSID 和 SSID 长度
 *    - BSSID（AP MAC 地址）
 *    - RSSI（接收信号强度）
 *    - RSSI_DATA（数据帧 RSSI）
 *    - 接收/发送字节计数（从 `sdata->traffic` 获取）
 *    - 信道空闲率（`g_ch_idle_ratio`）
 * 7. 将信息结构体复制到 `msg->externData` 缓冲区
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区
 *            - `msg->externData`: 返回缓冲区（`sizeof(atbm_wifi_sta_info)` 字节）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -1: 参数无效、接口类型错误或未关联
 *         - -ENOMEM: 内存分配失败
 *
 * **返回数据结构** (`atbm_wifi_sta_info`):
 * - `ssid`: SSID 字符串（最多32字节）
 * - `ssid_len`: SSID 长度
 * - `bssid`: AP BSSID（6字节 MAC 地址）
 * - `rssi`: RSSI 值（单位：dBm）
 * - `rssi_data`: 数据帧 RSSI 值（单位：dBm）
 * - `rx_packets`: 接收字节计数
 * - `tx_packets`: 发送字节计数
 * - `channel_idle`: 信道空闲率（0-100）
 *
 * @note 该函数适用于 STA 模式
 * @note 必须已关联 AP 才能获取信息
 * @note 使用 RCU 读锁保护 STA 列表遍历，确保线程安全
 * @note 数据包统计从 `sdata->traffic` 获取，表示字节计数而非包计数
 *
 * @see atbm_dev_get_sta_info_new() - 新版本 STA 信息获取函数（包含更多统计信息）
 * @see struct sta_info - STA 信息结构体
 * @see atbm_wifi_sta_info - STA 信息结构体定义
 */
static int atbm_dev_get_sta_info(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    //struct ieee80211_bss_conf *p_bss_conf = &sdata->vif.bss_conf;
    struct ieee80211_local *local = sdata->local;
    struct atbm_vif *priv =  (struct atbm_vif *)sdata->vif.drv_priv;
    //struct atbm_common *hw_priv = priv->hw_priv;	
    struct sta_info *sta = NULL;
    atbm_wifi_sta_info *p_info;

    dev_printk("%s\n", __func__);

    if(msg == NULL){
        return -1;
    }

    if (priv->mode != NL80211_IFTYPE_STATION){
        return -1;
    }

    if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA){
        return -1;
    }
    
    if(!(p_info = (atbm_wifi_sta_info *)atbm_kzalloc(sizeof(atbm_wifi_sta_info), GFP_KERNEL))){
        return -ENOMEM;
    }

    rcu_read_lock();
    list_for_each_entry_rcu(sta, &local->sta_list, list) {

        if(sta != NULL){
            if (sta->sdata->vif.type == NL80211_IFTYPE_STATION){	
                //packets num
                struct ieee80211_if_managed *ifmgd = &sdata->u.mgd;
                struct cfg80211_bss *cbss;

                cbss = ifmgd->associated;

                if(cbss){
                    const char *ssid = NULL;

                    ssid = ieee80211_bss_get_ie(cbss, ATBM_WLAN_EID_SSID);

                    if(ssid){						
                        memcpy(p_info->ssid, &ssid[2], ssid[1]);
                        p_info->ssid_len = ssid[1];
                    }
                }
                memcpy(p_info->bssid, sta->sta.addr, ETH_ALEN);
                p_info->rssi = (s8) -atbm_ewma_read(&sta->avg_signal);
                p_info->rssi_data = (s8) -atbm_ewma_read(&sta->avg_signal_data);
                p_info->rx_packets = sdata->traffic.last_rx_bytes;//sta->rx_packets;
                p_info->tx_packets = sdata->traffic.last_tx_bytes;//sta->tx_packets;
                p_info->channel_idle = g_ch_idle_ratio;
                break;
            }
        }

    }
    rcu_read_unlock();

    dev_printk("    SSID %s\n", p_info->ssid);
    dev_printk("    BSSID "DEV_MACSTR"\n", DEV_MAC2STR(p_info->bssid));
    dev_printk("    RSSI %d, RSSI_DATA %d\n", p_info->rssi, p_info->rssi_data);
    dev_printk("    RX Pkts %ld\n", p_info->rx_packets);
    dev_printk("    TX Pkts %ld\n", p_info->tx_packets);
    dev_printk("    channel_idle %d\n", p_info->channel_idle);

    memcpy((u8*)msg->externData, p_info, sizeof(atbm_wifi_sta_info));

    if(p_info != NULL)
        atbm_kfree(p_info);

    return ret;
}

static int atbm_dev_get_sta_info_new(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    //struct ieee80211_bss_conf *p_bss_conf = &sdata->vif.bss_conf;
    struct ieee80211_local *local = sdata->local;
    struct atbm_vif *priv =  (struct atbm_vif *)sdata->vif.drv_priv;
 //   struct atbm_common *hw_priv = priv->hw_priv;	
    struct sta_info *sta = NULL;
    atbm_wifi_sta_info_new *p_info;
	struct TX_RX_Statistics_S txrx_stat;
	char mac_addr[6] = {0};
	unsigned long tx_total_pkt = 0;
	unsigned long tx_fail_pkt = 0;


	
	memset(&txrx_stat,0,sizeof(struct TX_RX_Statistics_S));
    dev_printk("%s\n", __func__);

    if(msg == NULL){
        return -1;
    }

    if (priv->mode != NL80211_IFTYPE_STATION){
        return -1;
    }

    if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_STA){
        return -1;
    }
    
	if (!(p_info = (atbm_wifi_sta_info_new*)atbm_kzalloc(sizeof(atbm_wifi_sta_info_new), GFP_KERNEL))) {
        return -ENOMEM;
    }

    rcu_read_lock();
    list_for_each_entry_rcu(sta, &local->sta_list, list) {

        if(sta != NULL){
            if (sta->sdata->vif.type == NL80211_IFTYPE_STATION){	
                //packets num
                struct ieee80211_if_managed *ifmgd = &sdata->u.mgd;
                struct cfg80211_bss *cbss;

                cbss = ifmgd->associated;

                if(cbss){
                    const char *ssid = NULL;

                    ssid = ieee80211_bss_get_ie(cbss, ATBM_WLAN_EID_SSID);

                    if(ssid){						
                        memcpy(p_info->ssid, &ssid[2], ssid[1]);
                        p_info->ssid_len = ssid[1];
                    }

					ret = hmac_get_txrx_status_wh(sta, &txrx_stat);
					atbm_internal_get_tx_pkt_status(sdata,mac_addr,&tx_total_pkt,&tx_fail_pkt);
                }
                memcpy(p_info->bssid, sta->sta.addr, ETH_ALEN);
                p_info->rssi = (s8) -atbm_ewma_read(&sta->avg_signal);
                p_info->rx_packets = txrx_stat.received_num;
                p_info->tx_packets = tx_total_pkt;//txrx_stat.transmit_total_cnt;
				p_info->tx_suc_count = tx_fail_pkt;//txrx_stat.sum_success_cnt;
				p_info->rx_avg_rate =  txrx_stat.rx_rate_avg;
				p_info->tx_main_rate = atbm_internal_ioctl_get_tx_rate(sdata,NULL);
                p_info->channel_idle = g_ch_idle_ratio;
                break;
            }
        }

    }
    rcu_read_unlock();

    dev_printk("    SSID %s\n", p_info->ssid);
    dev_printk("    BSSID "DEV_MACSTR"\n", DEV_MAC2STR(p_info->bssid));
    dev_printk("    RSSI %d\n", p_info->rssi);
    dev_printk("    RX Pkts %ld\n", p_info->rx_packets);
    dev_printk("    TX Pkts %ld\n", p_info->tx_packets);
    dev_printk("    channel_idle %d\n", p_info->channel_idle);
	

    memcpy(msg->externData, p_info, sizeof(atbm_wifi_sta_info_new));
	
    if(p_info != NULL)
        atbm_kfree(p_info);
	
    return ret;
}



static bool atbm_dev_handle_scan_sta(struct ieee80211_hw *hw,struct atbm_internal_scan_results_req *req,
											   struct ieee80211_internal_scan_sta *sta)
{
	Wifi_Recv_Info_t *info     = (Wifi_Recv_Info_t *)req->priv;
	Wifi_Recv_Info_t *pos_info = NULL;
	
	if(req->n_stas >= MAC_FILTER_NUM){
		return false;
	}

	if((sta->ie == NULL) || (sta->ie_len == 0)){
		return true;
	}
	pos_info = info+req->n_stas;
	req->n_stas ++;
	pos_info->channel = sta->channel;
	pos_info->Rssi = sta->signal;
	memcpy(pos_info->Bssid,sta->bssid,6);
	if(sta->ssid_len && sta->ssid)
		memcpy(pos_info->Ssid,sta->ssid,sta->ssid_len);
	if(sta->ie&&sta->ie_len)
		memcpy(pos_info->User_data,sta->ie,sta->ie_len);
	return true;
}
static int atbm_scan_result_filter_single_ch(u8 * recv_info,int channel)
{
	Wifi_Recv_Info_t *recv = NULL;
	//Wifi_Recv_Info_t recv_bak[MAC_FILTER_NUM];
	Wifi_Recv_Info_t *recv_bak = NULL;
	int i = 0,j = 0;
	if(!recv_info){
		atbm_printk_err("scan_result_filter_channel recv_info NULL \n");
		return -1;
	}
	recv_bak = atbm_kmalloc(sizeof(Wifi_Recv_Info_t) * MAC_FILTER_NUM , GFP_KERNEL);
	if(!recv_bak){
		atbm_printk_err("scan_result_filter_channel recv_bak NULL \n");
		return -1;
	}
	memset(recv_bak,0,sizeof(Wifi_Recv_Info_t)*MAC_FILTER_NUM);
	recv = (Wifi_Recv_Info_t *)recv_info;
	
	for(i = 0;i < MAC_FILTER_NUM;i++){
		if(recv[i].channel == channel){
			memcpy(&recv_bak[j],&recv[i],sizeof(Wifi_Recv_Info_t));
			j++;
		}
	}
	memcpy(recv_info,recv_bak,sizeof(Wifi_Recv_Info_t)*MAC_FILTER_NUM);
	if(recv_bak)
		atbm_kfree(recv_bak);
	return 0;
}

/**
 * @brief STA 模式下的私有扫描功能
 *
 * @details 该函数用于在 STA 模式下执行私有扫描，可以指定扫描信道和 MAC 地址过滤。
 *          扫描结果通过用户空间缓冲区指针返回，包含扫描到的 AP 信息。
 *
 * **处理流程**:
 * 1. 检查接口是否运行和接口类型（必须是 STA 模式）
 * 2. 分配扫描结果缓冲区（`Wifi_Recv_Info_t` 数组，最多 `MAC_FILTER_NUM` 个）
 * 3. 从 `msg->externData[0]` 读取扫描信道（2字节）
 * 4. 从 `msg->externData[2]` 读取 MAC 地址列表（最多 `MAC_FILTER_NUM` 个，每个6字节）
 * 5. 如果指定了扫描信道，构建扫描信道列表（重复3次）
 * 6. 如果指定了 MAC 地址（非全0），构建 MAC 过滤列表
 * 7. 调用 `atbm_internal_cmd_scan_triger()` 触发扫描
 * 8. 调用 `ieee80211_scan_internal_req_results()` 获取扫描结果
 * 9. 如果只扫描单个信道，过滤结果（只保留指定信道的结果）
 * 10. 从 `msg->externData[2+ETH_ALEN*MAC_FILTER_NUM]` 读取用户空间缓冲区指针
 * 11. 将扫描结果复制到用户空间
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->externData[0-1]`: 扫描信道（2字节，0表示扫描所有信道）
 *            - `msg->externData[2+6*i]`: MAC 地址列表（最多 `MAC_FILTER_NUM` 个，每个6字节）
 *            - `msg->externData[2+ETH_ALEN*MAC_FILTER_NUM]`: 用户空间结果缓冲区指针
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENETDOWN: 接口未运行
 *         - -EOPNOTSUPP: 接口类型不支持或扫描失败
 *         - -ENOMEM: 内存分配失败
 *         - -EINVAL: 复制到用户空间失败
 *
 * **扫描结果格式** (`Wifi_Recv_Info_t`):
 * - `channel`: 信道号
 * - `Rssi`: RSSI 值（单位：dBm）
 * - `Bssid`: BSSID（6字节 MAC 地址）
 * - `Ssid`: SSID 字符串
 * - `User_data`: 用户数据（IE 信息）
 *
 * @note 该函数适用于 STA 模式
 * @note 如果指定了扫描信道，扫描结果会被过滤（只保留指定信道的结果）
 * @note 如果指定了 MAC 地址，只扫描匹配这些 MAC 地址的 AP
 * @note 扫描结果最多返回 `MAC_FILTER_NUM` 个 AP 信息
 *
 * @see atbm_internal_cmd_scan_triger() - 触发内部扫描函数
 * @see ieee80211_scan_internal_req_results() - 获取扫描结果函数
 * @see Wifi_Recv_Info_t - 扫描结果结构体定义
 */
static int atbm_dev_set_sta_scan(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	char zero_mac[ETH_ALEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	unsigned short channel;
	int ret = 0;
	struct ieee80211_internal_scan_request internal_scan;
	struct atbm_internal_scan_results_req req;
	//Wifi_Recv_Info_t *recv_data = NULL;
	u8 *user_pos = NULL;
	u8 *recv_info = NULL;
	u8 scan_ch = 0,scan_ch_list[3];
	
	memset(&internal_scan,0,sizeof(struct ieee80211_internal_scan_request));
	
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}

	if(sdata->vif.type != NL80211_IFTYPE_STATION){
		ret = -EOPNOTSUPP;
		goto exit;  
    }
	recv_info = atbm_kzalloc(sizeof(Wifi_Recv_Info_t)*MAC_FILTER_NUM, GFP_KERNEL);

	if(recv_info == NULL){
		ret =  -ENOMEM;
		goto exit;
	}
	
	memcpy(&channel, &msg->externData[0], sizeof(channel));
	scan_ch = (u8)channel;
	
	if(memcmp(&msg->externData[2], zero_mac, ETH_ALEN) != 0){
		u8* mac = &msg->externData[2];
		u8 index = 0;
	
        internal_scan.macs = atbm_kzalloc(sizeof(struct ieee80211_internal_mac)*MAC_FILTER_NUM, GFP_KERNEL);
		
		if(internal_scan.macs == NULL){
			ret = -ENOMEM;
			goto exit;
		}

		for(index = 0;index<MAC_FILTER_NUM;index++){
			memcpy(internal_scan.macs[index].mac,&mac[6*index],6);
		}
		internal_scan.n_macs = MAC_FILTER_NUM;
    }
	if(scan_ch != 0){

		scan_ch_list[0] = scan_ch_list[1] = scan_ch_list[2] = scan_ch;
		internal_scan.channels = scan_ch_list;
		internal_scan.n_channels = 3;
		
	}else {
		internal_scan.channels = NULL;
		internal_scan.n_channels = 0;
	}
	

	if(atbm_internal_cmd_scan_triger(sdata,&internal_scan) == false){
		ret =  -EOPNOTSUPP;
		goto exit;
    }

	memcpy(&user_pos, &msg->externData[2+ETH_ALEN*MAC_FILTER_NUM], sizeof(void*));

	req.flush = true;
	req.n_stas = 0;
	req.priv = recv_info;
	req.result_handle = atbm_dev_handle_scan_sta;

	ieee80211_scan_internal_req_results(sdata->local,&req);
	
	if(internal_scan.n_channels == 1)
		atbm_scan_result_filter_single_ch(recv_info,scan_ch);
	
	if(copy_to_user(user_pos, recv_info, MAC_FILTER_NUM*sizeof(Wifi_Recv_Info_t)) != 0){
		ret = -EINVAL;
	}
exit:

	if(internal_scan.macs)
		atbm_kfree(internal_scan.macs);
	if(recv_info){
		atbm_kfree(recv_info);
	}
	return ret;
}
static int atbm_dev_set_freq(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_internal_set_freq_req req;
	int ret = 0;
	unsigned short channel = 0;
	int freq;
	
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}

	memcpy(&channel, &msg->externData[0], sizeof(unsigned short));
	memcpy(&freq, &msg->externData[2], sizeof(int));

	req.channel_num = channel;
	req.freq = freq;
	req.set = true;

	if(atbm_internal_freq_set(&sdata->local->hw,&req)==false){
		ret =  -EINVAL;
	}

	if(ret == 0)
		atbm_set_freq(sdata->local);
exit:
	return ret;
}
static int atbm_dev_set_special_oui(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	//struct ieee80211_local *local = sdata->local;
	//struct ieee80211_sub_if_data *sdata_update;

	int ret = 0;
	char *special = NULL;
	int len = 0;
	bool res=true,clear_flag = 0;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}

	len =strlen(msg->externData);
	atbm_printk_err("atbm_dev_set_special_oui:data len=%d \n",len);
	if(len == 0){
		clear_flag = 1;
	}else if((len<0)||(len>255)){
		ret = -EINVAL;
		goto exit;
	}
	if(clear_flag == 1){
		 special = NULL;
		 atbm_set_special_oui(priv->hw_priv, "NULL", strlen("NULL"));
	}else{
		special = atbm_kzalloc(len, GFP_KERNEL);

		if(special == NULL){
			ret = -EINVAL;
			goto exit;
		}
		memcpy(special,msg->externData, len);
	    atbm_set_special_oui(priv->hw_priv, msg->externData, len);

	}

	res = true;
	if(sdata->vif.type == NL80211_IFTYPE_STATION){
		res = ieee80211_ap_update_special_probe_request(sdata,special,len);
	}else if((sdata->vif.type == NL80211_IFTYPE_AP)&&
	         (rtnl_dereference(sdata->u.ap.beacon))){
	    res = ieee80211_ap_update_special_beacon(sdata,special,len);
		if(res == true){
			res = ieee80211_ap_update_special_probe_response(sdata,special,len);
		}
	}
	if(res == false){
		ret = -EOPNOTSUPP;
		goto exit;
	}

	
exit:
	if(special)
		atbm_kfree(special);
	return ret;
}

static int atbm_dev_send_special_probe_req(struct net_device *dev, struct altm_wext_msg *msg){

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	int ret = 0, i = 0;
	char *special = NULL;
	int len = 0;
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}
	len = msg->value;
	special = atbm_kzalloc(len, GFP_KERNEL);
	if(special == NULL){
			ret = -EINVAL;
			goto exit;
	}
	memcpy(special,msg->externData, len);

	if(len > 255){
		ret = -EINVAL;
		goto exit;
	}

    if(local->listen_started || sdata->vif.bss_conf.assoc){
        for (i = 0; i < 6; i++) {
            if (msg->ssid[0] == '\0'){
                ieee80211_send_probe_req(sdata,NULL,NULL,0,special,len,-1,true,false);
            }else{
                ieee80211_send_probe_req(sdata,NULL,msg->ssid,strlen(msg->ssid),special,len,-1,true,false);
            }
        }
    }
exit:
	if(special)
		atbm_kfree(special);
	return ret;

}


static int atbm_dev_get_tx_pkt_status(struct net_device *dev, struct altm_wext_msg *msg)
{
	unsigned long tx_pkt_status[2] = {0};
	char mac_buff[6]={0};
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);

	if (sdata->vif.type == NL80211_IFTYPE_AP){
		memcpy(mac_buff,msg->externData,6);
		sscanf(msg->externData, "%02x:%02x:%02x:%02x:%02x:%02x", (int*)&mac_buff[0], (int*)&mac_buff[1], (int*)&mac_buff[2]
			, (int*)&mac_buff[3], (int*)&mac_buff[4], (int*)&mac_buff[5]);
		atbm_printk_err("sta mac[%pM]\n",mac_buff);
	}
	
	if(atbm_internal_get_tx_pkt_status(sdata,mac_buff,&tx_pkt_status[0],&tx_pkt_status[1]) < 0){
		atbm_printk_err("%s ,get tx pkt status err!!\n",__func__);
		return -1;
	}
	if (sdata->vif.type == NL80211_IFTYPE_AP)
		atbm_printk_err("[AP MODE] sta_mac:%pM , tx_pkt=%ld,tx_fail_pkt=%ld \n",mac_buff,tx_pkt_status[0],tx_pkt_status[1]);
	else
		atbm_printk_err("[STA MODE] tx_pkt=%ld,tx_fail_pkt=%ld \n",tx_pkt_status[0],tx_pkt_status[1]);

	memcpy(msg->externData,tx_pkt_status,sizeof(tx_pkt_status));
	return 0;
}

static int atbm_dev_set_beacon_loss_cnt(struct net_device *dev, struct altm_wext_msg *msg)
{

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
   // struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	
	int conter = msg->value;
	if(conter < 0 || conter > 255){
		atbm_printk_err("%s() conter(%d) not in range(0,255)\n",__func__,conter);
		return -EINVAL;
	}
	if(atbm_internal_wsm_set_beacon_loss_cnt(sdata,conter) < 0){
		atbm_printk_err("%s() set becon loss data err!!\n",__func__);
		return -EINVAL;
	}
	return 0;
}

#ifdef ATBM_USE_FASTLINK
static int atbm_dev_reset_fastlink(struct net_device *dev, struct altm_wext_msg *msg){

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	sdata->fastlink_enable = msg->value;
	return 0;

}
#endif

static int atbm_dev_set_ampdu(struct net_device *dev, struct altm_wext_msg *msg)
{

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
   // struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	
	int ampdu_value = msg->value;
	
	if(atbm_internal_wsm_set_ampdu(sdata,ampdu_value) < 0){
		atbm_printk_err("%s() atbm dev set ampdu err!!\n",__func__);
		return -EINVAL;
	}
	return 0;
}

static int atbm_dev_set_single_scan_time(struct net_device *dev, struct altm_wext_msg *msg)
{

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	
	int scan_value = msg->value;
	if(scan_value <= 35 || scan_value > 255){
		atbm_printk_err("%s() scan_value(%d) not in range(36,255)\n",__func__,scan_value);
		return -EINVAL;
	}
	
	hw_priv->single_channel_scan_reduce_time = scan_value;
	return 0;
}
static int atbm_dev_get_temprature(struct net_device *dev, struct altm_wext_msg *msg)
{

	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	struct Tjroom_temperature_t tjroom_temp;
	int ret = 0;
	
	memset(&tjroom_temp, 0, sizeof(tjroom_temp));

	if((ret = wsm_get_Tjroom_temperature(hw_priv, &tjroom_temp, sizeof(tjroom_temp))) == 0)
	{
		atbm_printk_always("chip temp:%d\n", tjroom_temp.stempC);
	}
	else
	{
		atbm_printk_err("get Tjroom  failed\n");
		ret = -1;
	}

	msg->value = tjroom_temp.stempC;
	return ret;
}

static int atbm_dev_get_cca_threshold(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	int ret = 0;
	int cca_threshold;
	ret = wsm_get_cca_threshold(hw_priv,&cca_threshold,sizeof(int));
	atbm_printk_err("cca threshold = %d \n",cca_threshold);
	msg->value = cca_threshold;
	return ret;
}
static int atbm_dev_set_cca_threshold(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	char cmd_buf[64]={0};
	int cca = msg->value;
	int cmd_len = 0,ret = 0;

	if((cca < -85) || (cca > -60)){
		atbm_printk_err("atbm_dev_set_cca_threshold: cca range : [-85,-60] \n");
		return -1;
	}
	cmd_len = snprintf(cmd_buf,64,"cca 1 %d",cca);
	atbm_printk_err("cmd_buf:%s , cmd_len=%d \n",cmd_buf,cmd_len);
	
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD,cmd_buf,cmd_len, priv->if_id);

	return ret;
}

static int atbm_dev_get_rts_threshold(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	int ret = 0;
	int value_array[2];
	ret = wsm_get_rts_threshold(hw_priv,(void *)value_array,sizeof(int)*2);
	atbm_printk_err("rts threshold = %d \n",value_array[0]);
	msg->value = value_array[0];
	return ret;
}
static int atbm_dev_set_rts_threshold(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;

	int ret = 0;
	int rts_th = 0;
	
	rts_th = msg->value;
	atbm_printk_err("atbm_dev_set_rts_threshold:%d \n",rts_th);
	ret = (wsm_write_mib(hw_priv, WSM_MIB_ID_DOT11_RTS_THRESHOLD,&rts_th, sizeof(rts_th), priv->if_id));


	return ret;
}
/*
	iwpriv wlan0 common get_txpower
*/
static int atbm_dev_get_txpower_table(struct net_device *dev, struct altm_wext_msg *msg)
{
	
//	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
//	struct ieee80211_local *local = sdata->local;
//	struct ieee80211_hw *hw = &local->hw;
	//struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	//struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	//char *txpower_table = NULL;
	int ret = 0;
	//int i = 0;
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		ret = atbm_cronus_internal_cmd_get_txpower_value(NULL,msg->externData);
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		ret = atbm_oceanus_lite_internal_cmd_get_txpower_value(NULL,msg->externData);
	else
		ret = atbm_internal_cmd_get_txpower_value(NULL,msg->externData);
	if(ret > 0){
/*		
		printk("txpower_table:ret = %d",ret);
		for(i = 0; i < ret;i++)
			printk("%d ",msg->externData[i]);
		printk("\n");
*/		
	}else
		atbm_printk_err("%s ret = %d\n",__func__,ret);
	
	return 0;

}
static int atbm_dev_set_temp_dcxo_table(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_hw *hw = &local->hw;
	struct atbm_common *hw_priv = (struct atbm_common *) hw->priv;
	//struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	struct atbm_temp_dcxo_table temp_dcxo_table;
	int ret = 0 ;
	memset(&temp_dcxo_table, 0, sizeof(temp_dcxo_table));
	
	atbm_read_temp_dcxo_table(hw_priv, &temp_dcxo_table);

	ret = wsm_set_temp_dcxo_table(hw_priv, &temp_dcxo_table, 0);
	if(ret != 0)
		atbm_printk_err("set temp and dcxo table failed,ret:%d\n", ret);

	return 0;
}


static int atbm_dev_set_sta_dis(struct net_device *dev, struct altm_wext_msg *msg)
{
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    
    dev_printk("%s\n", __func__);

    ieee80211_connection_loss(priv->vif);
    return 0;
}

static int atbm_dev_set_iftype(struct net_device *dev, struct altm_wext_msg *msg)
{
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_internal_iftype_req req;
    
    dev_printk("%s\n", __func__);

	req.if_type = (enum ieee80211_internal_iftype)msg->externData[0];
	req.channel = msg->externData[1];

	if(atbm_internal_cmd_req_iftype(sdata,&req) == false)
		return -1;

	return 0;
}
/*
msg.type:
	1 filter_frame 

	2 filter_ie 
	
	3 filter clean

	4 filter show

msg.value:
	filter_frame : 80 or 40
	filter_ie	 : ie

msg.externData:	
	filter_ie	 : oui1 oui2 pui3
*/
#ifdef CONFIG_IEEE80211_SPECIAL_FILTER

enum SPECIAL_FILTER_TYPE{
	FILTER_FRAME = 1,
	FILTER_IE	 = 2,
	FILTER_CLEAR = 3,
	FILTER_SHOW	 = 4,
};
static int atbm_dev_set_special_filter(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_special_filter filter;
	struct ieee80211_special_filter_table *tables = NULL;
	char *results = NULL;
	int copy_len = 0;
	int total_len = 0,i = 0;
	int ret = -1;
	
	memset(&filter,0,sizeof(struct ieee80211_special_filter));
	switch(msg->value){
		case FILTER_FRAME:{
			filter.filter_action = (msg->externData[0]/10*16) + (msg->externData[0]%10) ;
			filter.flags = SPECIAL_F_FLAGS_FRAME_TYPE;
			atbm_printk_err("%s:action(%x)\n",__func__,filter.filter_action);
			ret = ieee80211_special_filter_register(sdata,&filter);
		}break;
		case FILTER_IE:{
			filter.filter_action = msg->externData[0];
			filter.flags = SPECIAL_F_FLAGS_FRAME_IE;
			
			if(msg->externData[1] > 0 ||
			   msg->externData[2] > 0 ||
			   msg->externData[3] > 0){
				filter.oui[0] = msg->externData[1];
				filter.oui[1] = msg->externData[2];
				filter.oui[2] = msg->externData[3];
				filter.flags |= SPECIAL_F_FLAGS_FRAME_OUI;
			}
			atbm_printk_err("%s:ie[%d],oui[%d:%d:%d]\n",__func__,filter.filter_action,
											filter.oui[0],filter.oui[1],filter.oui[2]);
			ret = ieee80211_special_filter_register(sdata,&filter);
		}break;
		case FILTER_CLEAR:{
			ret = ieee80211_special_filter_clear(sdata);
		}break;
		case FILTER_SHOW:{
			results = atbm_kzalloc(255,GFP_KERNEL);
	
			if(results == NULL){
				ret = -ENOMEM;
				atbm_printk_err("FILTER_SHOW :results malloc err! \n ");
				goto exit;
			}
			tables = atbm_kzalloc(sizeof(struct ieee80211_special_filter_table),GFP_KERNEL);
	
			if(tables == NULL){
				ret = -ENOMEM;
				atbm_printk_err("FILTER_SHOW :tables malloc err! \n ");
				goto exit;
			}
			ret = ieee80211_special_filter_request(sdata,tables);

			copy_len = scnprintf(results+total_len,255-total_len,"filter table --->\n");
			total_len += copy_len;
			
			for(i = 0;i < tables->n_filters;i++){

				if((tables->table[i].flags & IEEE80211_SPECIAL_FILTER_MASK) == SPECIAL_F_FLAGS_FRAME_TYPE)
					copy_len = scnprintf(results+total_len,255-total_len,"filter[%d]: frame [%x]\n",i,tables->table[i].filter_action);
				else if((tables->table[i].flags & IEEE80211_SPECIAL_FILTER_MASK) == SPECIAL_F_FLAGS_FRAME_IE)
					copy_len = scnprintf(results+total_len,255-total_len,"filter[%d]: ie[%d]\n",i,tables->table[i].filter_action);
				else if((tables->table[i].flags & IEEE80211_SPECIAL_FILTER_MASK) == (SPECIAL_F_FLAGS_FRAME_IE | SPECIAL_F_FLAGS_FRAME_OUI)){
					copy_len = scnprintf(results+total_len,255-total_len,"filter[%d]: ie[%d] oui[%d:%d:%d]\n",i,tables->table[i].filter_action,
						tables->table[i].oui[0],tables->table[i].oui[1],tables->table[i].oui[2]);
				}else {
					copy_len = scnprintf(results+total_len,255-total_len,"filter[%d]: unkown\n",i);
				}
				if(copy_len > 0){
					total_len+=copy_len;
					memcpy(msg->externData,results,total_len);
				}
			}
		}break;
		default:{
			atbm_printk_err("msg->value[%d] data err! \n",msg->value);
			ret = -ENOMEM;
		}break;
	}
exit:
	if(results)
		atbm_kfree(results);
	if(tables)
		atbm_kfree(tables);

	if(ret > 0)
		ret = 0;
	else
		ret = -1;
	return ret;
	
	
}
#endif
extern void atbm_adaptive_val_set(int status);

static int atbm_dev_set_adaptive(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;

    int adaptive;
    char cmd[32];

    dev_printk("%s\n", __func__);

    /*
    0: disable
    1: enable
    */
    //adaptive = msg->value;
    memcpy(&adaptive, msg->externData, sizeof(int));

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "set_adaptive %d ", adaptive);
    
    dev_printk("atbm: %s\n", cmd);
	atbm_adaptive_val_set(adaptive);
    ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, strlen(cmd), priv->if_id);
    if(ret < 0){
		atbm_adaptive_val_set(0);
    }
	
    return ret;

}
static int atbm_dev_set_txpwr_dcxo(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;
	struct efuse_headr reg_efuse;
    int txpwr_L, txpwr_M, txpwr_H;
	int deltagain_5g[10] = {0};
    int dcxo;
	int i = 0;
	u32 deltagainMax = 31;
    //char cmd[32];

    dev_printk("%s\n", __func__);

	if(IS_OCEANUS(atbm_hw_priv_chip_id()))
		deltagainMax = 63;
    
    memcpy(&txpwr_L, &msg->externData[0], 4);/*detla gain & txpwr*/
    if(txpwr_L > deltagainMax || txpwr_L < 0){
        atbm_printk_err("error, txpwr_L %d\n", txpwr_L);
        return -1;
    }
    
    memcpy(&txpwr_M, &msg->externData[4], 4);/*detla gain & txpwr*/
    if(txpwr_M > deltagainMax || txpwr_M < 0){
        atbm_printk_err("error, txpwr_M %d\n", txpwr_M);
        return -1;
    }	

    memcpy(&txpwr_H, &msg->externData[8], 4);/*detla gain & txpwr*/
    if(txpwr_H > deltagainMax || txpwr_H < 0){
        atbm_printk_err("error, txpwr_H %d\n", txpwr_H);
        return -1;
    }

	memcpy(&dcxo, &msg->externData[12], 4);
    if(dcxo > 127 || dcxo < 0){
        atbm_printk_err("error, dcxo %d\n", dcxo);
        return -1;
    }

	if(IS_OCEANUS(atbm_hw_priv_chip_id()))
    {
    	for(i=0;i<10;i++)
    	{
			memcpy(&deltagain_5g[i], &msg->externData[16+i*4], 4);/*detla gain & txpwr*/
		    if(deltagain_5g[i] > deltagainMax || deltagain_5g[i] < 0){
		        atbm_printk_err("error, deltagain_5g[%d] %d\n", i, deltagain_5g[i]);
		        return -1;
		    }
		}
	}   
    
    memset(&reg_efuse, 0, sizeof(struct efuse_headr));
   // sprintf(cmd, "set_txpwr_and_dcxo,%d,%d,%d,%d ", txpwr_L, txpwr_M, txpwr_H, dcxo);
    
  //  dev_printk("atbm: %s\n", cmd);
 //   ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, strlen(cmd), priv->if_id);
 //   if(ret < 0){
  //  }
	reg_efuse.delta_gain1 = txpwr_L;
    reg_efuse.delta_gain2 = txpwr_M;
	reg_efuse.delta_gain3 = txpwr_H;
	reg_efuse.delta_gain1_5g = deltagain_5g[0];
	reg_efuse.delta_gain2_5g = deltagain_5g[1];
	reg_efuse.delta_gain3_5g = deltagain_5g[2];
	reg_efuse.delta_gain4_5g = deltagain_5g[3];
	reg_efuse.delta_gain5_5g = deltagain_5g[4];
	reg_efuse.delta_gain6_5g = deltagain_5g[5];
	reg_efuse.delta_gain7_5g = deltagain_5g[6];
	reg_efuse.delta_gain8_5g = deltagain_5g[7];
	reg_efuse.delta_gain9_5g = deltagain_5g[8];
	reg_efuse.delta_gain10_5g = deltagain_5g[9];
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		atbm_cronus_set_reg_deltagain(&reg_efuse);
	else
		atbm_set_reg_deltagain(&reg_efuse);
    atbm_DCXOCodeWrite(hw_priv,dcxo);
	
    return ret;

}

int atbm_dev_set_txpwr(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = priv->hw_priv;

    int txpwr_indx = 0;
   // int txpwr = 0;
   // char cmd[32];

    dev_printk("%s\n", __func__);
    
   // memcpy(&txpwr_indx, &msg->externData[0], sizeof(int));
    txpwr_indx = msg->externData[0];

	if(txpwr_indx > 127){
		txpwr_indx = txpwr_indx - 256;
		
	}

	if(txpwr_indx > 16 || txpwr_indx< -16){
		 dev_printk("txpwr_indx = %d , super range\n",txpwr_indx);
		 return -1;
	}

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		ret = atbm_cronus_set_txpower_mode(hw_priv, txpwr_indx);
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		ret = atbm_oceanus_lite_set_txpower_mode(hw_priv, txpwr_indx);
	else
		ret = atbm_set_txpower_mode(hw_priv, txpwr_indx);

    return ret;

}
static int atbm_dev_atbm_get_work_channel(struct net_device *dev, struct altm_wext_msg *msg)
{
	unsigned short channel = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    //struct ieee80211_local *local = sdata->local;
	//struct ieee80211_channel_state *chan_state = NULL;
	//struct ieee80211_sub_if_data *sdata_update;

	channel = atbm_get_work_channel(sdata,0);
	atbm_printk_err("current work channel is [%d] \n",channel);
    //msg->value = hw_priv->channel->hw_value;
    memcpy(&msg->externData[0], &channel, sizeof(unsigned short));
    
    return 0;
}



//#if defined(TP_BEST_CHANNEL_ADD_FUNC)	

static int atbm_dev_set_best_channel_scan2(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
//	struct ieee80211_internal_channel_auto_select_req req;
	struct ieee80211_internal_channel_auto_select_results *results = NULL;
	u8 *user_pos = NULL;
	Best_Channel_Scan_Result2 *scan_result;
	u8 start_channel,end_channel;

	scan_result=atbm_kmalloc(sizeof(Best_Channel_Scan_Result2),GFP_KERNEL);
	if(!scan_result){
		ret = -ENETDOWN;
		goto exit;		
	}
	memset(scan_result,0,sizeof(Best_Channel_Scan_Result2));

	results = atbm_kmalloc(sizeof(struct ieee80211_internal_channel_auto_select_results),GFP_KERNEL);
	if(!results){
		ret = -ENETDOWN;
		goto exit;		
	}
	memset(results,0,sizeof(struct ieee80211_internal_channel_auto_select_results));
	results->version = 0;//use version 0

	/*
		start_channel
		end_channel
		2.4G & 5G
		if support 5G but not confine channel, default return 1~14 channel value , suggest_ch range 1~14
		
	*/

	memcpy(&user_pos, &msg->externData[0], sizeof(void*));
	start_channel = msg->externData[4];
	end_channel = msg->externData[5];
	atbm_printk_err("user_pos=%p \n",&user_pos);
	memcpy(results->ap_ssid,&(msg->externData[6]),32);
	results->best_channel_flag = 2;
	atbm_printk_err("define  TP_BEST_CHANNEL_ADD_FUNC AP_ssid[%s]!\n",results->ap_ssid);

	//Determine channel validity
	if(atbm_dev_best_channel_scan_end_process(sdata,start_channel,end_channel,results,(Best_Channel_Scan_Result *)scan_result) < 0){
		atbm_printk_err("atbm_dev_set_best_channel_scan_param_detail err!! \n");
		ret = -1;
		goto exit;
	}

	if(atbm_internal_channel_auto_select_results(sdata,results,scan_result->chan, scan_result->support_chan_num) == false){
		ret = -EINVAL;
		goto exit;
	}

	scan_result->suggest_ch = results->susgest_channel;
	memcpy(scan_result->apInfo,results->apInfo,sizeof(results->apInfo));
	if(copy_to_user(user_pos, scan_result, sizeof(Best_Channel_Scan_Result2)) != 0){
		ret = -EINVAL;
	}

	atbm_printk_err("auto_select channel %d\n",scan_result->suggest_ch);
exit:
	if(scan_result)
		atbm_kfree(scan_result);
	if(results)
		atbm_kfree(results);
	return ret;
}
//#elif defined(CONFIG_ANKER_MISC)
static int atbm_dev_set_best_channel_scan3(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_internal_channel_auto_select_results *results = NULL;
	u8 *user_pos = NULL;
	Best_Channel_Scan_Result3 scan_result;
	u8 start_channel,end_channel;
	struct sta_info* sta = NULL;

	
	memset(&scan_result,0,sizeof(Best_Channel_Scan_Result3));
	results = atbm_kmalloc(sizeof(struct ieee80211_internal_channel_auto_select_results),GFP_KERNEL);
	if(!results){
		ret = -ENETDOWN;
		goto exit;		
	}
	memset(results,0,sizeof(struct ieee80211_internal_channel_auto_select_results));
	results->version = 0;//use version 0

	/*
		start_channel
		end_channel
		2.4G & 5G
		if support 5G but not confine channel, default return 1~14 channel value , suggest_ch range 1~14
		
	*/
	memcpy(&user_pos, &msg->externData[0], sizeof(void*));
	start_channel = msg->externData[4];
	end_channel = msg->externData[5];
	atbm_printk_err("user_pos=%p \n",&user_pos);
	results->best_channel_flag = 3;
/*
	get sta conn ap
*/
	 rcu_read_lock();
    list_for_each_entry_rcu(sta, &local->sta_list, list) {

        if(sta != NULL){
            if (sta->sdata->vif.type == NL80211_IFTYPE_STATION){	
                //packets num
                struct ieee80211_if_managed *ifmgd = &sdata->u.mgd;
                struct cfg80211_bss *cbss;

                cbss = ifmgd->associated;

                if(cbss){
                    
					memcpy(results->conn_ap_mac,cbss->bssid,6);
                  	break;
                }  
            }
        }

    }
    rcu_read_unlock();
	//Determine channel validity
	if(atbm_dev_best_channel_scan_end_process(sdata,start_channel,end_channel,results,(Best_Channel_Scan_Result *)(&scan_result)) < 0){
			atbm_printk_err("atbm_dev_set_best_channel_scan_param_detail err!! \n");
			ret = -1;
			goto exit;
	}

	if(atbm_internal_channel_auto_select_results2(sdata,results,scan_result.chan,scan_result.support_chan_num) == false){
			ret = -EINVAL;
			goto exit;
	}

	scan_result.suggest_ch[0] = results->susgest_3_channel[0];
	scan_result.suggest_ch[1] = results->susgest_3_channel[1];
	scan_result.suggest_ch[2] = results->susgest_3_channel[2];

	if(copy_to_user(user_pos, &scan_result, sizeof(scan_result)) != 0){
		ret = -EINVAL;
	}

//	atbm_printk_err("auto_select channel %d\n",scan_result.suggest_ch);
exit:
	if(results)
		atbm_kfree(results);
	return ret;
}

//#else
/**
 * @brief 最佳信道扫描（版本1，基础版本）
 *
 * @details 该函数用于在指定信道范围内执行扫描，评估各信道质量，返回1个推荐的最佳信道。
 *          这是最佳信道扫描的基础版本，不支持指定 SSID，不返回 AP 信息。
 *
 * **处理流程**:
 * 1. 分配内部扫描结果结构体（`ieee80211_internal_channel_auto_select_results`）
 * 2. 从 `msg->externData[0]` 和 `msg->externData[1]` 读取起始和结束信道
 * 3. 设置扫描标志（`best_channel_flag = 1`，表示版本1）
 * 4. 调用 `atbm_dev_best_channel_scan_end_process()` 处理连续信道范围扫描
 * 5. 调用 `atbm_internal_channel_auto_select_results()` 分析扫描结果并选择最佳信道
 * 6. 将推荐信道和扫描结果复制到 `msg->externData` 缓冲区
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区
 *            - `msg->externData[0]`: 起始信道（1字节）
 *            - `msg->externData[1]`: 结束信道（1字节）
 *            - **返回**: `msg->externData`: `Best_Channel_Scan_Result` 结构体
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENETDOWN: 内存分配失败
 *         - -1: 信道范围无效或扫描失败
 *         - -EINVAL: 信道选择失败
 *
 * **返回数据结构** (`Best_Channel_Scan_Result`):
 * - `suggest_ch`: 推荐的最佳信道（1个）
 * - `support_chan_num`: 支持的信道数量
 * - `chan[]`: 支持的信道列表（包含信道号和标志）
 *
 * @note 该函数扫描连续的信道范围（`start_channel` 到 `end_channel`）
 * @note 支持跨频段扫描（2.4G 和 5G）
 * @note 版本1不支持指定 SSID，不返回 AP 信息
 * @note 返回单个推荐信道
 *
 * @see atbm_dev_set_best_channel_scan2() - 版本2（支持指定SSID，返回AP信息）
 * @see atbm_dev_set_best_channel_scan3() - 版本3（返回3个推荐信道）
 * @see atbm_dev_best_channel_scan_end_process() - 连续信道范围扫描处理函数
 * @see atbm_internal_channel_auto_select_results() - 信道选择结果分析函数
 */
static int atbm_dev_set_best_channel_scan(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	///	struct ieee80211_internal_channel_auto_select_req req;
	struct ieee80211_internal_channel_auto_select_results *results = NULL;
	Best_Channel_Scan_Result scan_result;
	u8 start_channel,end_channel;

	atbm_printk_err("scan_result len =  %ld\n",sizeof(scan_result));
	memset(&scan_result,0,sizeof(Best_Channel_Scan_Result));
	results = atbm_kmalloc(sizeof(struct ieee80211_internal_channel_auto_select_results),GFP_KERNEL);
	if(!results){
		ret = -ENETDOWN;
		goto exit;		
	}
	memset(results,0,sizeof(struct ieee80211_internal_channel_auto_select_results));
	results->version = 0;//use version 0

	/*
		start_channel
		end_channel
		2.4G & 5G
		if support 5G but not confine channel, default return 1~14 channel value , suggest_ch range 1~14
		
	*/
	start_channel = msg->externData[0];
	end_channel = msg->externData[1];
	results->best_channel_flag = 1;
	//Determine channel validity
	if(atbm_dev_best_channel_scan_end_process(sdata,start_channel,end_channel,results,&scan_result) < 0){
		atbm_printk_err("atbm_dev_set_best_channel_scan_param_detail err!! \n");
		ret = -1;
		goto exit;
	}
	
	if(atbm_internal_channel_auto_select_results(sdata,results,scan_result.chan, scan_result.support_chan_num) == false){
		ret = -EINVAL;
		goto exit;
	}
	scan_result.suggest_ch = results->susgest_channel;

	memcpy(msg->externData, &scan_result, sizeof(scan_result));

	atbm_printk_err("auto_select channel %d\n",scan_result.suggest_ch);
exit:
	if(results)
		atbm_kfree(results);
	return ret;
}

static int atbm_dev_set_best_channel_scan_optional(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	///	struct ieee80211_internal_channel_auto_select_req req;
	struct ieee80211_internal_channel_auto_select_results *results = NULL;
	Best_Channel_Scan_Result scan_result;
	u8 channel_list[10] = {0},channel_quantity = 0;
	int i = 0;

	atbm_printk_err("scan_result len =  %ld\n",sizeof(scan_result));
	memset(&scan_result,0,sizeof(Best_Channel_Scan_Result));
	results = atbm_kmalloc(sizeof(struct ieee80211_internal_channel_auto_select_results),GFP_KERNEL);
	if(!results){
		ret = -ENETDOWN;
		goto exit;		
	}
	memset(results,0,sizeof(struct ieee80211_internal_channel_auto_select_results));
	results->version = 0;//use version 0

	/*
		start_channel
		end_channel
		2.4G & 5G
		if support 5G but not confine channel, default return 1~14 channel value , suggest_ch range 1~14
		
	*/
	/* 客户传入要求（ioctl ATBM_DEV_IO_SET_BEST_CHANNEL_SCAN_OPTIONAL）：
	 * externData[0..9] 填要扫的信道号。必须按 2.4G→5G、信道号升序，中间不要插 0。
	 * 后面匹配按硬件枚举顺序对 channel_list[result_id]，乱序如 11,6,1 会失败。 */
	for(i=0;i<10;i++){
		if(msg->externData[i] != 0){
			channel_list[i] = msg->externData[i];
			channel_quantity++;
		}
	}
	results->best_channel_flag = 1;
	//Determine channel validity
	if(atbm_dev_best_channel_scan_optional_process(sdata,channel_list,channel_quantity,results,&scan_result) < 0){
		atbm_printk_err("atbm_dev_set_best_channel_scan_param_detail err!! \n");
		ret = -1;
		goto exit;
	}
	
	if(atbm_internal_channel_auto_select_results(sdata,results,scan_result.chan, scan_result.support_chan_num) == false){
		ret = -EINVAL;
		goto exit;
	}
	scan_result.suggest_ch = results->susgest_channel;

	memcpy(msg->externData, &scan_result, sizeof(scan_result));

	atbm_printk_err("auto_select channel %d\n",scan_result.suggest_ch);
exit:
	if(results)
		atbm_kfree(results);
	return ret;
}

//#endif
static bool atbm_dev_handle_ap_list(struct ieee80211_hw *hw,struct atbm_internal_scan_results_req *req,
											   struct ieee80211_internal_scan_sta *sta)
{
	BEST_CHANNEL_INFO *info     = (BEST_CHANNEL_INFO *)req->priv;
	BEST_CHANNEL_INFO *pos_info = NULL;
	
	if(req->n_stas >= CHANNEL_NUM*AP_SCAN_NUM_MAX){
		return false;
	}

//	if(sta->channel > 14){
//		return false;
//	}
	
	pos_info = info+req->n_stas;
	req->n_stas ++;
	pos_info->enc_type = (u8)sta->enc_type;
	pos_info->channel = sta->channel;
	pos_info->enc_type_name = sta->ieee80211_enc_type_name;
	pos_info->rssi = sta->signal;	
	memcpy(pos_info->mac_addr,sta->bssid,6);
	if(sta->ssid_len && sta->ssid){
		memcpy(pos_info->ssid,sta->ssid,sta->ssid_len);
	//	atbm_printk_err("ssid:[%s]ssid_len:[%d] ",pos_info->ssid,sta->ssid_len);
	//	for(j=0;j<sta->ssid_len;j++)
		//	atbm_printk_err("%02x",pos_info->ssid[j]);
	//	atbm_printk_err("\n");
	}
	pos_info->flag = 2;

	return true;
}

/**
 * @brief 获取扫描到的 AP 列表
 *
 * @details 该函数用于在 STA 模式下执行扫描并获取扫描到的 AP 列表。
 *          可以指定扫描的信道列表，扫描结果包含每个 AP 的信道、RSSI、MAC 地址、
 *          SSID、加密类型等信息。
 *
 * **处理流程**:
 * 1. 检查接口是否运行和接口类型（必须是 STA 模式）
 * 2. 分配扫描结果缓冲区（`BEST_CHANNEL_INFO` 数组，最多 `CHANNEL_NUM*AP_SCAN_NUM_MAX` 个）
 * 3. 从 `msg->value` 读取要扫描的信道数量（1-14）
 * 4. 如果指定了信道数量，从 `msg->externData[100+i]` 读取信道列表
 * 5. 构建扫描请求，设置要扫描的信道
 * 6. 调用 `atbm_internal_cmd_scan_triger()` 触发扫描
 * 7. 调用 `ieee80211_scan_internal_req_results()` 获取扫描结果
 * 8. 从 `msg->externData[0]` 读取用户空间缓冲区指针
 * 9. 将扫描结果复制到用户空间
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->value`: 要扫描的信道数量（1-14，0表示扫描所有信道）
 *            - `msg->externData[0-3]`: 用户空间结果缓冲区指针（4字节指针）
 *            - `msg->externData[100+i]`: 信道列表（每个信道1字节）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENETDOWN: 接口未运行
 *         - -EOPNOTSUPP: 接口类型不支持或扫描失败
 *         - -ENOMEM: 内存分配失败
 *         - -EINVAL: 复制到用户空间失败
 *
 * **扫描结果格式** (`BEST_CHANNEL_INFO`):
 * - `channel`: 信道号
 * - `rssi`: RSSI 值（单位：dBm）
 * - `mac_addr`: BSSID（6字节 MAC 地址）
 * - `ssid`: SSID 字符串
 * - `enc_type`: 加密类型
 * - `enc_type_name`: 加密类型名称
 * - `flag`: 标志位
 *
 * @note 该函数适用于 STA 模式
 * @note 如果指定了信道数量，只扫描这些信道；否则扫描所有支持的信道
 * @note 扫描结果最多返回 `CHANNEL_NUM*AP_SCAN_NUM_MAX` 个 AP 信息
 * @note 每个信道最多返回 `AP_SCAN_NUM_MAX` 个 AP 信息
 *
 * @see atbm_internal_cmd_scan_triger() - 触发内部扫描函数
 * @see ieee80211_scan_internal_req_results() - 获取扫描结果函数
 * @see BEST_CHANNEL_INFO - AP 信息结构体定义
 */
int atbm_dev_get_ap_list(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	int ret = 0;
	struct ieee80211_internal_scan_request internal_scan;
	struct atbm_internal_scan_results_req req;
	u8 *user_pos = NULL;
	u8 *recv_info = NULL;
	int i = 0;
	int chan_cnt = 0;
	u8* channel = NULL;

	memset(&internal_scan,0,sizeof(struct ieee80211_internal_scan_request));
	
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}

	if(sdata->vif.type != NL80211_IFTYPE_STATION){
		ret = -EOPNOTSUPP;
		goto exit;  
    }
	recv_info = atbm_kzalloc(sizeof(BEST_CHANNEL_INFO)*CHANNEL_NUM*AP_SCAN_NUM_MAX, GFP_KERNEL);
	if(recv_info == NULL){
		ret =  -ENOMEM;
		goto exit;
	}
	chan_cnt = msg->value;
	atbm_printk_err("scan channel cnt = %d \n",chan_cnt);
	if(chan_cnt >= 1 &&  chan_cnt <= 14){
		channel = atbm_kzalloc(sizeof(u8) * chan_cnt, GFP_KERNEL);
		if(channel == NULL){
			ret =  -ENOMEM;
			goto exit;
		}
		atbm_printk_err("scan channel : ");
		for(i = 0; i <chan_cnt;i++){
			/*
				D����a����?����?D?�̨� ��???�����?��y?YD����a��D��???��?????2?��?
				msg->value = 8;
				msg->externDate[100] = 2
				msg->externDate[101] = 2
				msg->externDate[102] = 3
				msg->externDate[103] = 3
				msg->externDate[104] = 12
				msg->externDate[105] = 12
				msg->externDate[106] = 13
				msg->externDate[107] = 13
		*/
			//if( (msg->externData[100 + i] >=1) && ( msg->externData[100 + i]<=14)){
				channel[i] = msg->externData[100 + i]; 
				atbm_printk_err(" %d ",channel[i]);
			//}
		}
		atbm_printk_err("\n");
		internal_scan.n_channels = chan_cnt;
		internal_scan.channels = channel;
		
	}
	if(atbm_internal_cmd_scan_triger(sdata,&internal_scan) == false){
		ret =  -EOPNOTSUPP;
		goto exit;
    }

	memcpy(&user_pos, &msg->externData[0], sizeof(void*));

	req.flush = true;
	req.n_stas = 0;
	req.priv = recv_info;
	req.result_handle = atbm_dev_handle_ap_list;

	ieee80211_scan_internal_req_results(sdata->local,&req);

	if(copy_to_user(user_pos, recv_info, sizeof(BEST_CHANNEL_INFO)*CHANNEL_NUM*AP_SCAN_NUM_MAX) != 0){
		ret = -EINVAL;
	}
exit:

	if(internal_scan.macs)
		atbm_kfree(internal_scan.macs);
	if(recv_info){
		atbm_kfree(recv_info);
	}
	if(channel)
		atbm_kfree(channel);
	return ret;
}



//this function is unuseful
/**
 * @brief 获取当前链路的吞吐量速率
 *
 * @details 该函数用于获取当前链路的吞吐量速率（单位：kbps）。
 *          在 STA 模式下获取与关联 AP 的吞吐量，在 AP 模式下获取与指定 STA 的吞吐量。
 *          吞吐量从速率控制模块的统计信息中获取。
 *
 * **处理流程**:
 * 1. 检查连接状态（STA 模式必须已关联）
 * 2. **STA 模式**:
 *    - 查找当前关联的 STA 信息
 *    - 从速率控制私有数据（`rate_ctrl_priv`）获取吞吐量
 * 3. **AP 模式**:
 *    - 从 `msg->externData` 解析 MAC 地址字符串（格式：`xx:xx:xx:xx:xx:xx`）
 *    - 根据 MAC 地址查找对应的 STA 信息
 *    - 从速率控制私有数据获取吞吐量
 * 4. 将吞吐量值除以2（单位转换）并复制到 `msg->externData[0]`
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数和返回缓冲区
 *            - **STA 模式**: 无输入参数
 *            - **AP 模式**: `msg->externData`: MAC 地址字符串（格式：`xx:xx:xx:xx:xx:xx`）
 *            - **返回**: `msg->externData[0-3]`: 吞吐量值（4字节无符号整数，单位：kbps）
 *
 * @return int 成功返回0，失败返回-1
 *         - 0: 成功
 *         - -1: 未连接（STA 模式）或未找到 STA（AP 模式）或速率信息不可用
 *
 * **返回值说明**:
 * - 吞吐量值从 `rate_info->est_sumtp_cur_cycle` 获取，表示当前周期的估计吞吐量
 * - 返回值除以2后以 kbps 为单位
 * - 如果未找到 STA 或速率信息不可用，返回值为 0
 *
 * @note STA 模式必须已关联 AP 才能获取吞吐量
 * @note AP 模式需要指定 STA 的 MAC 地址
 * @note 吞吐量值从速率控制模块的统计信息中获取，反映的是当前周期的估计值
 * @note 如果速率控制信息不可用（`rate_info == NULL`），返回 0
 *
 * @see struct sta_info - STA 信息结构体
 * @see RATE_CONTROL_RATE - 速率控制速率信息结构体
 * @see atbm_str2mac() - MAC 地址字符串转十六进制函数
 */
u32 atbm_sta_get_tp_rate_kbps(struct sta_info *stainfo, struct net_device *dev)
{
	RATE_CONTROL_RATE *rate_info;
	u32 hmac_rate = 0;

	if (!stainfo)
		return 0;

	rate_info = (RATE_CONTROL_RATE *)stainfo->rate_ctrl_priv;
	if (rate_info) {
		hmac_rate = rate_info->est_sumtp_cur_cycle;
		if (!hmac_rate)
			hmac_rate = rate_info->average_throughput;
		if (!hmac_rate)
			hmac_rate = rate_info->tx_real_eval_rates;
		if (hmac_rate) {
			atbm_printk_err("[tp_dbg] hmac sta=%pM est=%u avg=%u eval=%u use=%u\n",
				stainfo->sta.addr,
				rate_info->est_sumtp_cur_cycle,
				rate_info->average_throughput,
				rate_info->tx_real_eval_rates,
				hmac_rate);
			return hmac_rate;
		}
	}

#ifdef CONFIG_ATBM_GET_TP_RATE
	{
	struct rtnl_link_stats64 temp_stats;
	const struct rtnl_link_stats64 *stats = NULL;
	u32 now_jiffies;
	u32 delta_ms;
	u32 last_kbps;
	u64 total_bytes;
	u64 delta_bytes;
	u64 dev_tx_bytes = 0;

	now_jiffies = (u32)jiffies;
	total_bytes = READ_ONCE(stainfo->tp_fb_tx_bytes_ok_total);
	{
		u64 sta_tx_bytes = (u64)READ_ONCE(stainfo->tx_bytes);
		if (sta_tx_bytes > total_bytes)
			total_bytes = sta_tx_bytes;
	}
	if (dev) {
		stats = dev_get_stats(dev, &temp_stats);
		if (stats)
			dev_tx_bytes = stats->tx_bytes;
		if (dev_tx_bytes > total_bytes)
			total_bytes = dev_tx_bytes;
	}
	last_kbps = READ_ONCE(stainfo->tp_fb_last_kbps);
	if (READ_ONCE(stainfo->tp_fb_sample_valid) && READ_ONCE(stainfo->tp_fb_sample_kbps)) {
		u32 sample_age_ms = jiffies_to_msecs(now_jiffies - READ_ONCE(stainfo->tp_fb_sample_jiffies));
		if (sample_age_ms <= 5000) {
			last_kbps = READ_ONCE(stainfo->tp_fb_sample_kbps);
			WRITE_ONCE(stainfo->tp_fb_last_kbps, last_kbps);
			WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
			WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
			WRITE_ONCE(stainfo->tp_fb_inited, 1);
			atbm_printk_err("[tp_dbg] fb_sample sta=%pM sample_kbps=%u sample_age_ms=%u\n",
				stainfo->sta.addr, last_kbps, sample_age_ms);
			return last_kbps;
		}
	}

	/*
	 * If we already have an initialized baseline but TX side has started
	 * a newer boot window (after idle rebase), switch to the new window.
	 */
	if (READ_ONCE(stainfo->tp_fb_inited) &&
	    READ_ONCE(stainfo->tp_fb_boot_valid) &&
	    time_after(READ_ONCE(stainfo->tp_fb_boot_jiffies),
		       READ_ONCE(stainfo->tp_fb_last_jiffies))) {
		u32 boot_delta_ms = jiffies_to_msecs(now_jiffies - READ_ONCE(stainfo->tp_fb_boot_jiffies));
		u64 boot_bytes = READ_ONCE(stainfo->tp_fb_boot_bytes);

		if ((boot_delta_ms >= 200) && (total_bytes >= boot_bytes)) {
			delta_bytes = total_bytes - boot_bytes;
			last_kbps = (u32)div_u64(delta_bytes * 8, boot_delta_ms);
			if (READ_ONCE(stainfo->tp_fb_last_kbps))
				last_kbps = (READ_ONCE(stainfo->tp_fb_last_kbps) * 3 + last_kbps) / 4;
			WRITE_ONCE(stainfo->tp_fb_last_kbps, last_kbps);
			WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
			WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
			atbm_printk_err("[tp_dbg] fb_rebase_calc sta=%pM total=%llu dev_tx=%llu delta_ms=%u kbps=%u\n",
				stainfo->sta.addr,
				(unsigned long long)total_bytes,
				(unsigned long long)dev_tx_bytes,
				boot_delta_ms, last_kbps);
			return last_kbps;
		}
	}

	if (!READ_ONCE(stainfo->tp_fb_inited)) {
		WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
		WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
		WRITE_ONCE(stainfo->tp_fb_inited, 1);
		atbm_printk_err("[tp_dbg] fb_init sta=%pM total=%llu dev_tx=%llu\n",
			stainfo->sta.addr, (unsigned long long)total_bytes, (unsigned long long)dev_tx_bytes);
		return last_kbps;
	}

	delta_ms = jiffies_to_msecs(now_jiffies - READ_ONCE(stainfo->tp_fb_last_jiffies));
	if (delta_ms < 200) {
		return last_kbps;
	}

	if (total_bytes < READ_ONCE(stainfo->tp_fb_tx_bytes_ok_last)) {
		WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
		WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
		return last_kbps;
	}

	delta_bytes = total_bytes - READ_ONCE(stainfo->tp_fb_tx_bytes_ok_last);
	if (!delta_bytes) {
		WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
		atbm_printk_err("[tp_dbg] fb_no_delta sta=%pM delta_ms=%u keep_kbps=%u\n",
			stainfo->sta.addr, delta_ms, last_kbps);
		return last_kbps;
	}
	if (delta_ms > 2000) {
		/*
		 * Long query gap usually mixes test traffic + idle time.
		 * Reset baseline and keep last known good rate to avoid
		 * both dilution and over-estimation.
		 */
		WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
		WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
		atbm_printk_err("[tp_dbg] fb_window_reset sta=%pM delta_ms=%u keep_kbps=%u\n",
			stainfo->sta.addr, delta_ms, last_kbps);
		return last_kbps;
	}
	last_kbps = (u32)div_u64(delta_bytes * 8, delta_ms);
	if (READ_ONCE(stainfo->tp_fb_last_kbps))
		last_kbps = (READ_ONCE(stainfo->tp_fb_last_kbps) * 3 + last_kbps) / 4;

	WRITE_ONCE(stainfo->tp_fb_tx_bytes_ok_last, total_bytes);
	WRITE_ONCE(stainfo->tp_fb_last_jiffies, now_jiffies);
	WRITE_ONCE(stainfo->tp_fb_last_kbps, last_kbps);
	atbm_printk_err("[tp_dbg] fb_calc sta=%pM total=%llu dev_tx=%llu delta_bytes=%llu delta_ms=%u kbps=%u\n",
		stainfo->sta.addr,
		(unsigned long long)total_bytes,
		(unsigned long long)dev_tx_bytes,
		(unsigned long long)delta_bytes,
		delta_ms, last_kbps);

	return last_kbps;
	}
#else
	(void)dev;
#endif /* CONFIG_ATBM_GET_TP_RATE */

	return 0;
}

int atbm_dev_get_tp_rate(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    char mac_addr[6];
    int sta_id = 0;
    u32 rate_val = 0;
//	unsigned char support_40M_symbol = 0;
    struct sta_info* stainfo = NULL;
	
//	unsigned char maxrate_id = 0;
//	unsigned char dcm_used = 0;
//	static unsigned char last_rate_id = 0;
    
	atbm_printk_err("*********************get_tp_rate********************\n");
    dev_printk("%s sdata->vif.type = %d NL80211_IFTYPE_STATION = %d \n", __func__,sdata->vif.type,NL80211_IFTYPE_STATION);

	if((atbm_get_sta_wifi_connect_status(sdata) == 0) && (sdata->vif.type == NL80211_IFTYPE_STATION)){
		atbm_printk_err("Not connected yet\n");
		return -1;
	}


    //ap mode
    //ap mode
	if (sdata->vif.type == NL80211_IFTYPE_AP) {
		struct ieee80211_sta* sta;
		//clear mac addr buffer
        memset(mac_addr, 0, 6);
        
        //convert mac string to mac hex format
        atbm_str2mac(mac_addr, msg->externData);
        
		//according to mac hex, find out sta link id
		rcu_read_lock();
		sta = ieee80211_find_sta(&sdata->vif, mac_addr);
		if (sta){
			sta_id = sta->aid;
			stainfo = container_of(sta, struct sta_info, sta);
		}
		rcu_read_unlock();
        atbm_printk_err("mac:%pM,sta_id %d,sta_info:%p\n", mac_addr,sta_id,stainfo);
//        wsm_write_mib(hw_priv, WSM_MIB_ID_GET_RATE, &sta_id, 1, priv->if_id);
    }
	else
	{
		rcu_read_lock();
		stainfo = sta_info_get(sdata, priv->bssid);
		rcu_read_unlock();
    }

	if(stainfo != NULL) {
		rate_val = atbm_sta_get_tp_rate_kbps(stainfo, dev);
	} else {
		atbm_printk_err("stainfo == NULL \n");
	}

	if (sdata->vif.type == NL80211_IFTYPE_AP)
		atbm_printk_err("%pM,rate: %u kbps\n",mac_addr,rate_val);
	else
		atbm_printk_err("rate: %u kbps\n",rate_val);

	atbm_printk_err("*************************rate:%d*******************************",rate_val);
    memcpy(&msg->externData[0], &rate_val, sizeof(unsigned int));

    return ret;
}
//extern void etf_param_init(struct atbm_common *hw_priv);
int atbm_dev_etf_test(struct net_device *dev, struct altm_wext_msg *msg)
{
    int i =0 ;
	u8 chipid = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);

    etf_param_init(hw_priv);
	chipid = atbm_get_chip_version(hw_priv);

	ucWriteEfuseFlag = msg->value;
	atbm_printk_always("ucWriteEfuseFlag:%d\n", ucWriteEfuseFlag);

    etf_config.freq_ppm = 7000;
    etf_config.rssifilter = -100;
    etf_config.txevm = 400;
    etf_config.txevmthreshold = 400;
	if(chipid == 0x24)//athenaB(6022)
	{
		etf_config.rxevm = 400;
    	etf_config.rxevmthreshold = 400;
	}
	else if(chipid == 0x49)//AresB(6032)
	{
		etf_config.rxevm = 25;
    	etf_config.rxevmthreshold = 25;
	}
    etf_config.cableloss = 30*4;
    etf_config.featureid = atbm_rand();

	atbm_printk_always("featureid:%d\n", etf_config.featureid);
	atbm_printk_always("Freq:%d,txEvm:%d,rxEvm:%d,txevmthreshold:%d,rxevmthreshold:%d,Txpwrmax:%d,Txpwrmin:%d,Rxpwrmax:%d,Rxpwrmin:%d,rssifilter:%d,cableloss:%d,default_dcxo:%d\n",
		etf_config.freq_ppm,etf_config.txevm,etf_config.rxevm,etf_config.txevmthreshold,etf_config.rxevmthreshold,
		etf_config.txpwrmax,etf_config.txpwrmin,etf_config.rxpwrmax,
		etf_config.rxpwrmin,etf_config.rssifilter,etf_config.cableloss,etf_config.default_dcxo);

    hw_priv->etf_channel = 7;
    hw_priv->etf_channel_type = 0;
    hw_priv->etf_rate = 21;
    hw_priv->etf_len = 1000; 
    hw_priv->etf_greedfiled = 0;

    atbm_for_each_vif(hw_priv,priv,i){
        if((priv != NULL))
        {
            atbm_printk_wext("device ioctl etf test\n");
            down(&hw_priv->scan.lock);
            mutex_lock(&hw_priv->conf_mutex);
            //ETF_bStartTx = 1;
            wsm_start_tx_v2(hw_priv, priv->vif);
            
            mutex_unlock(&hw_priv->conf_mutex);
            break;
        }
    }

    return 0;
}

int atbm_dev_etf_get_result(struct net_device *dev, struct altm_wext_msg *msg)
{
    int ret = 0;
    u8 chipid = 0;
    char *buff = NULL;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	
	chipid = atbm_get_chip_version(hw_priv);

	if(!(buff = (char *)atbm_kzalloc(256, GFP_KERNEL))){
        return -ENOMEM;
    }
    memset(buff, 0, 256);

    sprintf(buff, "%dcfo:%d,txevm:%d,rxevm:%d,dcxo:%d,txrssi:%d,rxrssi:%d,result:%d (0:OK; -1:FreqOffset Error; -2:efuse hard error;"
        " -3:efuse no written; -4:efuse anaysis failed; -5:efuse full; -6:efuse version change; -7:rx null)",
	chipid,
	gRxs_s.Cfo,
    gRxs_s.txevm,
    gRxs_s.evm,
    gRxs_s.dcxo,
    gRxs_s.TxRSSI,
    gRxs_s.RxRSSI,
    gRxs_s.result
    );

	if(&msg->externData[0] != NULL)
	{
		memcpy(&msg->externData[0], buff, strlen(buff));
	}
	else
	{
		atbm_printk_always("error:msg->externData[0] is null\n");
	}
    

	if(buff)
		atbm_kfree(buff);

    
    return ret;
}
/*

channel = msg->externData[0];
band_value = msg->externData[1~2];
len = msg->externData[3~4];
is_40M = msg->externData[5];
greedfiled = msg->externData[6];

*/
static int atbm_dev_stop_tx(struct net_device *dev, struct altm_wext_msg *msg);


/**
 * @brief 启动 ETF（Engineering Test Firmware）TX 测试
 *
 * @details 该函数用于启动 ETF TX 测试模式，用于工程测试和校准。
 *          如果已有 TX 或 RX 测试在运行，会先停止 TX 测试。从用户空间读取
 *          TX 参数（信道、模式、速率、带宽等），并启动测试。
 *
 * **处理流程**:
 * 1. 检查是否已有 TX 或 RX 测试在运行
 *    - 如果 TX 测试在运行，先停止 TX 测试，等待 500ms
 *    - 如果 RX 测试在运行，返回错误（需要先停止 RX）
 * 2. 检查参数是否有效（`msg->externData` 长度不为0）
 * 3. 从 `msg->externData` 读取 TX 参数（`atbm_etf_tx_param` 结构体）
 * 4. 调用 `atbm_internal_start_tx()` 启动 TX 测试
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->externData`: TX 参数结构体（`atbm_etf_tx_param`）
 *              - `channel`: 信道号
 *              - `mode`: 模式（DSSS/OFDM等）
 *              - `rate_id`: 速率索引
 *              - `bw`: 带宽（20MHz/40MHz）
 *              - `chOff`: 信道偏移
 *              - `ldpc`: LDPC 标志
 *              - `pktlen`: 数据包长度
 *              - `precom`: 前导码类型
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - 其他: `atbm_internal_start_tx()` 返回的错误码
 *
 * **TX 参数说明**:
 * - `channel`: 测试信道（1-14 或 5G 信道）
 * - `mode`: WiFi 模式（0=DSSS, 1=OFDM LM, 2=OFDM MM, 3=HE-SU, 4=VHT）
 * - `rate_id`: 速率索引（取决于模式）
 * - `bw`: 带宽（0=20MHz, 1=40MHz）
 * - `pktlen`: 数据包长度（字节）
 *
 * @note 该函数用于 ETF 测试模式，不适用于正常 WiFi 操作
 * @note 如果已有 RX 测试在运行，必须先停止 RX 才能启动 TX
 * @note TX 测试启动后，会持续发送测试数据包，直到调用 `atbm_dev_stop_tx()` 停止
 * @note 全局变量 `ETF_bStartTx` 用于标记 TX 测试状态
 *
 * @see atbm_dev_stop_tx() - 停止 TX 测试函数
 * @see atbm_internal_start_tx() - 内部启动 TX 函数
 * @see start_tx_param_t - TX 参数结构体定义
 */
static int atbm_dev_start_tx(struct net_device *dev, struct altm_wext_msg *msg)
{
//	int i = 0;
	int ret = 0;
//	u8 ucDbgPrintOpenFlag = 1;
//	int channel = 0;
//	u32 rate = 0;
//	u32 is_40M = 0;
//	int band_value = 0;
//	int greedfiled = 0;
//	u8 ucDbgPrintOpenFlag = 1;
//	short *len_p;
//	char *extra = NULL;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
//	struct atbm_vif *vif;
	start_tx_param_t tx_param;
//	atbm_etf_tx_param * dev_tx_param = NULL;
	if(ETF_bStartTx || ETF_bStartRx){
		
		if(ETF_bStartTx){
			atbm_dev_stop_tx(dev,NULL);
			msleep(500);
		}else{
			atbm_printk_err("Error! already start_tx, please stop_rx first!\n");
			return 0;
		}
		
	}
	if(strlen(msg->externData) == 0)
	{
		atbm_printk_err("Invalid parameters\n");
		return 0;
	}

	memset(&tx_param,0,sizeof(start_tx_param_t));
	//dev_tx_param = (atbm_etf_tx_param *)msg.externData;

	

	
	memcpy(&tx_param,msg->externData,sizeof(atbm_etf_tx_param));

	atbm_printk_err("%s:channel[%d],mode[%d],rateIdx[%d],bw[%d],chOff[%d],ldpc[%d],packetLen[%d],precom[%d]\n",sdata->name,
		tx_param.channel,tx_param.mode,tx_param.rate_id,tx_param.bw,
		tx_param.chOff,tx_param.ldpc,tx_param.pktlen,tx_param.precom);
	ret = atbm_internal_start_tx(hw_priv,&tx_param);	
	if(ret < 0){
		goto exit;
	}
	
	
exit:
	return ret;
}

/**
 * @brief 停止 ETF TX 测试
 *
 * @details 该函数用于停止正在运行的 ETF TX 测试。检查 TX 测试状态，
 *          如果未启动则返回错误，否则调用内部函数停止 TX 测试。
 *
 * **处理流程**:
 * 1. 检查 TX 测试是否已启动（`ETF_bStartTx`）
 *    - 如果未启动，返回错误
 * 2. 调用 `atbm_internal_stop_tx()` 停止 TX 测试
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针（此函数不使用）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功停止 TX 测试
 *         - -EINVAL: TX 测试未启动
 *         - 其他: `atbm_internal_stop_tx()` 返回的错误码
 *
 * @note 该函数用于 ETF 测试模式，不适用于正常 WiFi 操作
 * @note 必须先启动 TX 测试（`atbm_dev_start_tx()`）才能停止
 * @note 停止 TX 测试后，`ETF_bStartTx` 标志会被清除
 *
 * @see atbm_dev_start_tx() - 启动 TX 测试函数
 * @see atbm_internal_stop_tx() - 内部停止 TX 函数
 */
static int atbm_dev_stop_tx(struct net_device *dev, struct altm_wext_msg *msg)
{
//	int i = 0;
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
//	struct atbm_vif *vif;

	if(0 == ETF_bStartTx){
		atbm_printk_err("please start start_rx first,then stop_tx\n");
		return -EINVAL;
	}
	

	ret = atbm_internal_stop_tx(hw_priv);

	return ret;
}
/*
channel ----- msg->externData[0]
is_40M ------ msg->externData[1]

*/
static int atbm_dev_stop_rx(struct net_device *dev, struct altm_wext_msg *msg);

/**
 * @brief 启动 ETF RX 测试
 *
 * @details 该函数用于启动 ETF RX 测试模式，用于工程测试和校准。
 *          如果已有 TX 或 RX 测试在运行，会先停止 RX 测试。从用户空间读取
 *          RX 参数（信道、带宽等），并启动测试。
 *
 * **处理流程**:
 * 1. 检查是否已有 TX 或 RX 测试在运行
 *    - 如果 RX 测试在运行，先停止 RX 测试，等待 500ms
 *    - 如果 TX 测试在运行，返回错误（需要先停止 TX）
 * 2. 检查参数是否有效（`msg->externData` 长度不为0）
 * 3. 从 `msg->externData` 读取 RX 参数（`start_rx_param_t` 结构体）
 * 4. 调用 `atbm_internal_start_rx()` 启动 RX 测试
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含命令参数
 *            - `msg->externData`: RX 参数结构体（`start_rx_param_t`）
 *              - `channel`: 信道号
 *              - `is_40M`: 是否40MHz带宽（0=20MHz, 1=40MHz）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - 其他: `atbm_internal_start_rx()` 返回的错误码
 *
 * **RX 参数说明**:
 * - `channel`: 测试信道（1-14 或 5G 信道）
 * - `is_40M`: 带宽标志（0=20MHz, 1=40MHz）
 *
 * @note 该函数用于 ETF 测试模式，不适用于正常 WiFi 操作
 * @note 如果已有 TX 测试在运行，必须先停止 TX 才能启动 RX
 * @note RX 测试启动后，会持续接收测试数据包，直到调用 `atbm_dev_stop_rx()` 停止
 * @note 全局变量 `ETF_bStartRx` 用于标记 RX 测试状态
 *
 * @see atbm_dev_stop_rx() - 停止 RX 测试函数
 * @see atbm_internal_start_rx() - 内部启动 RX 函数
 * @see start_rx_param_t - RX 参数结构体定义
 */
static int atbm_dev_start_rx(struct net_device *dev, struct altm_wext_msg *msg)
{
//	int i = 0;
	int ret = 0;
//	char cmd[20] = "monitor 1 ";
//	u8 ucDbgPrintOpenFlag = 1;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
//	struct atbm_vif *vif;
	//int channel,is_40M;
	start_rx_param_t rx_param;
	if(ETF_bStartTx || ETF_bStartRx){
		if(ETF_bStartRx){
			atbm_printk_err("start rx : %s ,stop now and change chan[%d],is_40M[%d]\n",ch_and_type,msg->externData[0],msg->externData[1]);
			atbm_dev_stop_rx(dev,NULL);
			msleep(500);
		}else{
			atbm_printk_err("Error! already ETF_bStartRx, please stop_tx first!\n");
			return 0;
		}
	}

	if(strlen(msg->externData) == 0)
	{
		atbm_printk_err("Invalid parameters\n");
		return 0;
	}
	memset(&rx_param,0,sizeof(start_rx_param_t));

	memcpy(&rx_param,msg->externData,sizeof(start_rx_param_t));
	ret = atbm_internal_start_rx(hw_priv,&rx_param);
	return ret;
}


/**
 * @brief 停止 ETF RX 测试并获取测试结果
 *
 * @details 该函数用于停止正在运行的 ETF RX 测试，并获取测试结果统计信息。
 *          检查 RX 测试状态，如果未启动则返回错误，否则调用内部函数停止 RX 测试
 *          并获取接收统计（成功/错误包数等）。
 *
 * **处理流程**:
 * 1. 检查 RX 测试是否已启动（`ETF_bStartRx`）和信道信息是否有效
 *    - 如果未启动或信道信息无效，返回错误
 * 2. 调用 `atbm_internal_stop_rx()` 停止 RX 测试并获取结果
 * 3. 将测试结果复制到 `msg->externData` 缓冲区
 *
 * @param dev 网络设备结构体指针
 * @param msg 指向 `altm_wext_msg` 结构体的指针，包含返回缓冲区
 *            - **返回**: `msg->externData`: `get_result_rx_data` 结构体
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功停止 RX 测试
 *         - -EINVAL: RX 测试未启动或信道信息无效
 *         - 其他: `atbm_internal_stop_rx()` 返回的错误码
 *
 * **返回数据结构** (`get_result_rx_data`):
 * - `rxSuccess`: 成功接收的数据包数量
 * - `rxError`: 接收错误的数据包数量（FCS错误、PLCP错误等）
 *
 * @note 该函数用于 ETF 测试模式，不适用于正常 WiFi 操作
 * @note 必须先启动 RX 测试（`atbm_dev_start_rx()`）才能停止
 * @note 停止 RX 测试后，`ETF_bStartRx` 标志会被清除
 * @note 测试结果包含成功和错误的接收包统计
 *
 * @see atbm_dev_start_rx() - 启动 RX 测试函数
 * @see atbm_internal_stop_rx() - 内部停止 RX 函数
 * @see get_result_rx_data - RX 测试结果结构体定义
 */
static int atbm_dev_stop_rx(struct net_device *dev, struct altm_wext_msg *msg)
{
	//int i = 0;
	int ret = 0;
//	char cmd[20] = "monitor 0 ";
//	u8 ucDbgPrintOpenFlag = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
//	struct atbm_vif *vif;
	get_result_rx_data rx_data;
	
	if((0 == ETF_bStartRx) || (NULL == ch_and_type)){
		atbm_printk_err("please start start_rx first,then stop_rx\n");
		return -EINVAL;
	}
	memset(&rx_data,0,sizeof(get_result_rx_data));
	ret = atbm_internal_stop_rx(hw_priv,&rx_data);

	{
		//atbm_printk_egrr("copy_to_user err! ");
		//return -EINVAL;
		atbm_printk_always("rxSuc:%d,Err:%d\n", rx_data.rxSuccess, rx_data.rxError);
	}
	memcpy(msg->externData,&rx_data,sizeof(get_result_rx_data));
	return ret;
}

static int atbm_dev_get_etf_rx_results(struct net_device *dev, struct altm_wext_msg *msg)
{


	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct rx_results{
		u32  rxSuccess;
		u32 FcsErr;
		u32 PlcpErr;
		int rssi;
		};
	struct rx_results rx_results_t;
	memset(&rx_results_t,0,sizeof(rx_results_t));
	ret = atbm_internal_get_start_rx_results(hw_priv,&rx_results_t.rxSuccess,&rx_results_t.FcsErr,&rx_results_t.rssi);
	if(ret < 0){
		atbm_printk_wext("%s:atbm_internal_get_start_rx_results err\n",__func__);
		goto exit;
	}
	
	memcpy(msg->externData,&rx_results_t,sizeof(struct rx_results));
	
exit:
	return ret;
}
#ifdef CONFIG_ATBM_SUPPORT_AP_CONFIG

static int atbm_dev_set_fix_scan_channel(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_internal_ap_conf conf_req,*conf_req_temp = NULL;
	int ret = 0;

	
	conf_req_temp = (struct ieee80211_internal_ap_conf *)msg->externData;


	memset(&conf_req,0,sizeof(struct ieee80211_internal_ap_conf));
	conf_req.channel = conf_req_temp->channel;
	atbm_printk_err("atbm_dev_set_fix_scan_channel : set fix scan channel =%d ! \n",conf_req.channel);
	if(conf_req.channel < 0 || conf_req.channel > 14){
			conf_req.channel = 0;
			atbm_printk_err("atbm_dev_set_fix_scan_channel : clear fix scan channel  ! \n");
	}
	
	if(atbm_internal_update_ap_conf(sdata,&conf_req,conf_req.channel == 0?true:false) == false)
		ret = -1;
	

	return ret;

}

#endif

static int atbm_dev_set_country_code(struct net_device *dev, struct altm_wext_msg *msg)
{
#ifdef  CONFIG_ATBM_5G_PRETEND_2G
	atbm_printk_err("this mode not support! \n");

	return 0;
#else
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	unsigned char country_code[3] = {0};
	int ret = 0;
	
	if(!ieee80211_sdata_running(sdata)){
		ret = -ENETDOWN;
		goto exit;
	}
	memcpy(country_code,&msg->externData[0],2);
	atbm_printk_err("atbm_dev_set_country_code:country_code = %c%c---------------\n",country_code[0],country_code[1]);

		

	if(atbm_set_country_code_on_driver(local,country_code) < 0){
		ret = -EINVAL;
		goto exit;
	}

	
	ret = 0;
exit:
	return ret;
#endif	
}


static int atbm_dev_get_driver_version(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	int *p;
	p = (int *)&msg->externData[0];
	atbm_get_drv_version(p);
	p = (int *)&msg->externData[4];
	*p = (int)atbm_get_fw_version(hw_priv);

	return 0;
}
static int atbm_dev_get_efuse(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct efuse_headr efuse_data;
	int ret = -1;
	


	if ((ret = wsm_get_efuse_data(hw_priv, &efuse_data, sizeof(efuse_data))) == 0){	
		atbm_printk_init("Get efuse data is [%d,%d,%d,%d,%d,%d,%d,%d,%02x:%02x:%02x:%02x:%02x:%02x]\n",
				efuse_data.version,efuse_data.dcxo_trim,efuse_data.delta_gain1,efuse_data.delta_gain2,efuse_data.delta_gain3,
				efuse_data.Tj_room,efuse_data.topref_ctrl_bias_res_trim,efuse_data.PowerSupplySel,efuse_data.mac[0],efuse_data.mac[1],
				efuse_data.mac[2],efuse_data.mac[3],efuse_data.mac[4],efuse_data.mac[5]);
		memcpy(&hw_priv->efuse, &efuse_data, sizeof(struct efuse_headr));
	}
	else{
		atbm_printk_err("read efuse failed\n");
		return -1;
	}

	memcpy(msg->externData,&efuse_data,sizeof(struct efuse_headr));

	return 0;
}

#define N_BIT_TO_SIGNED_32BIT(v,n)	(s32)(((v) & BIT(n-1))?((v)|0xffffffff<<n):(v))
#define SIGNED_32BIT_TO_N_BIT(g,n) (g &= (BIT(n)-1))

static int atbm_dev_get_noise_level(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	//struct RX_QA_STATUS_S noise_level;
	char initial_gain = 0;
	int noise_level_dBm = 0;
	//iwpriv wlan0 fwcmd agc,1  ==>AgcStop
	//memset(&noise_level,0,sizeof(noise_level));
	char *AgcStop = "agc 1";
	char *AgcStart = "agc 0";
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD,AgcStop,6, 0);
	if(ret < 0){
		atbm_printk_err("atbm_ioctl_get_noise_level:AgcStop err! \n");
		return -1;
	}
	msleep(100);
	//ret = wsm_get_noise_level(hw_priv,&noise_level,sizeof(struct RX_QA_STATUS_S));
	
	//if(noise_level.noise_level_dBm > 127)
		//noise_level.noise_level_dBm -= 256;
	initial_gain = HW_READ_REG_BIT(0xAC804A0, 6, 0);
	initial_gain = N_BIT_TO_SIGNED_32BIT(initial_gain, 7);

	noise_level_dBm = HW_READ_REG_BIT(0xAC80CD8, 29, 20);
	noise_level_dBm = N_BIT_TO_SIGNED_32BIT(noise_level_dBm, 10);
	
	if(initial_gain == 60)
		msg->value = noise_level_dBm>>2;
	else
		msg->value = 0;
	
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD,AgcStart,6, 0);
	if(ret < 0){
		atbm_printk_err("atbm_ioctl_get_noise_level:AgcStart err! \n");
		return -1;
	}
	return 0;
}

static int atbm_dev_get_snr(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;

	int snr_val = 0;
	//unsigned short snr = 0;
	
	ret = wsm_get_snr(hw_priv,&snr_val,sizeof(int));

	msg->value = snr_val;
	return 0;

}

static int atbm_dev_get_ideal_tp(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;

	wsm_tx_tp_info_t tx_tp_info = {0};

	ret = wsm_get_tx_tp_info(hw_priv,&tx_tp_info,sizeof(tx_tp_info));

	msg->value = tx_tp_info.ideal_tp;
	atbm_printk_always("lmac get ideal_tp = %d\n",tx_tp_info.ideal_tp);
	return ret;
}

#ifdef CONFIG_ATBM_SUPPORT_CSI
static int atbm_dev_set_csi_start(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	u8 start = msg->value ? 1 : 0;

	ret = wsm_set_csi_start(hw_priv, start);

	msg->value = ret;
	atbm_printk_always("lmac %s csi report, ret = %d\n", start ? "start" : "stop", ret);
	return ret;
}

static int atbm_dev_get_rx_csi(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	struct atbm_csi_info *csi = NULL;
	bool sta_rcu_locked = false;
	int ret = 0;

	if (sdata->vif.type == NL80211_IFTYPE_AP) {
		struct ieee80211_sta *sta;
		u8 mac_addr[ETH_ALEN];

		memcpy(mac_addr, msg->externData, ETH_ALEN);
		rcu_read_lock();
		sta_rcu_locked = true;
		sta = ieee80211_find_sta(&sdata->vif, mac_addr);
		if (sta)
			csi = &((struct atbm_sta_priv *)&sta->drv_priv)->csi;
		if (!csi) {
			atbm_printk_err("csi: sta[%pM] not found\n", mac_addr);
			ret = -ENOENT;
			goto out;
		}
	} else {
		csi = &priv->csi;
	}

	spin_lock_bh(&csi->lock);
	if (!csi->valid) {
		spin_unlock_bh(&csi->lock);
		atbm_printk_always("no csi data, please start csi report first\n");
		ret = -ENODATA;
		goto out;
	}
	memset(msg->externData, 0, sizeof(msg->externData));
	/* externData[300] is large enough for 64 * sizeof(u32) == 256 bytes */
	memcpy(msg->externData, csi->csi_data, sizeof(csi->csi_data));
	spin_unlock_bh(&csi->lock);
	atbm_printk_always("lmac get rx_csi done\n");

out:
	if (sta_rcu_locked)
		rcu_read_unlock();
	msg->value = ret;
	return ret;
}
#endif /* CONFIG_ATBM_SUPPORT_CSI */

static int  atbm_dev_set_cail_auto_ppm(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	
	atbm_open_auto_cfo(hw_priv,msg->value);
	
	return 0;
}

static int atbm_dev_get_vendor_special_ie(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct atbm_vendor_cfg_ie * private_ie = NULL;

	private_ie = atbm_internal_get_6441_vendor_ie();
	if(private_ie){
		memcpy(msg->externData,private_ie,sizeof(struct atbm_vendor_cfg_ie));
	}

	return 0;
}
#ifdef CONFIG_ATBM_STA_LISTEN
//extern int ieee80211_set_sta_channel(struct ieee80211_sub_if_data *sdata,int channel);
static int atbm_dev_set_sta_listen_channel(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
//	struct ieee80211_local *local = sdata->local;
//	struct atbm_common *hw_priv=local->hw.priv;
	int channel = 0,ret = 0;
	

	channel = msg->value;
	if(channel < 0 || channel > 14){
		atbm_printk_err("atbm_dev_set_sta_listen_channel , channel = %d err\n",channel);
		return -1;
	}
	atbm_printk_err("listen ++++++++++++++++++++++++++ \n");
	ret = ieee80211_set_sta_channel(sdata,channel);
	atbm_printk_err("listen --------------------------,ret = %d \n",ret);
	
	return 0;
}
#endif
#ifdef CONFIG_JUAN_MISC

static int atbm_dev_set_ap_tim_control(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct TIM_Parameters tim_val;
	int BitControl = 0;
	int ret = 0;
	if(!ieee80211_sdata_running(sdata) && (sdata->vif.type != NL80211_IFTYPE_AP)){
		atbm_printk_err("atbm_dev_set_ap_tim_control : not ap mode! \n");
		return -ENETDOWN;
	}
	tim_val.tim_user_control_ena = msg->externData[0];
	BitControl = (msg->value & 0x1);
	msg->value = msg->value >> 8;
	if(BitControl)
		msg->value |= 1;
	else
		msg->value &= (~(1<<0));
	
	tim_val.tim_val = msg->value;

	atbm_printk_err("tim_control=%x , Bitmap control:0x%02x , Partial Virtual Bitmap:0x%x ! \n",
				tim_val.tim_user_control_ena,BitControl,tim_val.tim_val);
	
	ret = wsm_set_tim(hw_priv,&tim_val,sizeof(struct TIM_Parameters));
	
	return ret;
	
}

static int atbm_dev_get_ap_tim_control(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct TIM_Parameters tim_val;
	int ret;
	if(!ieee80211_sdata_running(sdata) && (sdata->vif.type != NL80211_IFTYPE_AP)){
		atbm_printk_err("atbm_dev_get_ap_tim_control : not ap mode! \n");
		return -ENETDOWN;
	}

	ret = wsm_get_tim(hw_priv,&tim_val,sizeof(struct TIM_Parameters));
	msg->externData[0] = tim_val.tim_user_control_ena;
	msg->value = tim_val.tim_val;
	atbm_printk_err("beacon tim :%s ,tim_control=%x , Bitmap control:0x%02x , Partial Virtual Bitmap:0x%x ! \n",
		tim_val.tim_user_control_ena==0?"auto control tim":"customer control tim",
		tim_val.tim_user_control_ena,tim_val.tim_val & 0xff,tim_val.tim_val>>8);

	return ret;
}

#endif
static int atbm_dev_get_chip_name(struct net_device *dev, struct altm_wext_msg *msg)
{
//	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	//struct ieee80211_local *local = sdata->local;
	//struct atbm_common *hw_priv=local->hw.priv;
	char *chip_name = atbm_get_chip_type();
	memset(msg->externData,0,sizeof(msg->externData));
	memcpy(msg->externData ,chip_name,strlen(chip_name));
	atbm_printk_err("atbm_dev_get_chip_name : %s \n",chip_name);
	return 0;
}


#ifdef TP_TWO_ANT_FUNC

#define ATBM_ANT_RSSI_BUFF_CNT 10
typedef struct atbm_two_ant_rssi{
	char atbm_rssi_buff[ATBM_ANT_RSSI_BUFF_CNT];
	char full_flag;
	int rssi_cnt;
	struct atbm_timer_list ant_timer;
	struct ieee80211_sub_if_data *sdata;
}atbm_two_ant_rssi_t;


int atbm_ant_timer_func(unsigned long arg)
{
	atbm_two_ant_rssi_t *atbm_ant_rssi = (atbm_two_ant_rssi_t *)arg;
	struct ieee80211_local *local = atbm_ant_rssi->sdata->local;
	struct sta_info *sta = NULL;
    char rssi = 0;
    rcu_read_lock();
    list_for_each_entry_rcu(sta, &local->sta_list, list) {					
        if (sta->sdata->vif.type == NL80211_IFTYPE_STATION){	
            atbm_ant_rssi->atbm_rssi_buff[atbm_ant_rssi->rssi_cnt] = (s8)-atbm_ewma_read(&sta->avg_signal);
            break;
        }
    }
	atbm_printk_err("atbm_ant_timer_func: atbm_rssi_buff[%d]=%d \n",
		atbm_ant_rssi->rssi_cnt,atbm_ant_rssi->atbm_rssi_buff[atbm_ant_rssi->rssi_cnt]);

	 if(atbm_ant_rssi->rssi_cnt++ == ATBM_ANT_RSSI_BUFF_CNT){
			atbm_ant_rssi->rssi_cnt = 0;
			atbm_ant_rssi->full_flag = 1;
	 }
    rcu_read_unlock();
	atbm_mod_timer(&atbm_ant_rssi->ant_timer, jiffies + 1*HZ/10);
	return 0;
}


void atbm_ant_timer_control(atbm_two_ant_rssi_t *atbm_ant_rssi,int start)
{
	
	if(start == 1){
		if(!atbm_ant_rssi->ant_timer.function){
			atbm_init_timer(&atbm_ant_rssi->ant_timer);	
			
			atbm_ant_rssi->ant_timer.data = (unsigned long)atbm_ant_rssi;
			atbm_ant_rssi->ant_timer.function = atbm_ant_timer_func;
			atbm_ant_rssi->ant_timer.expires = jiffies + 1*HZ/10;
			atbm_ant_rssi->rssi_cnt = 0;
			atbm_ant_rssi->full_flag = 0;
			memset(atbm_ant_rssi->atbm_rssi_buff,0,ATBM_ANT_RSSI_BUFF_CNT);
			atbm_add_timer(&atbm_ant_rssi->ant_timer);
		}else{
			atbm_printk_err("atbm_ant_timer_control timer is runing! not again set \n");
		}
	}else{
		if(atbm_ant_rssi->ant_timer.function){
			atbm_del_timer(&atbm_ant_rssi->ant_timer);	
			atbm_ant_rssi->ant_timer.function = NULL;
			atbm_ant_rssi->ant_timer.data = 0;
			atbm_ant_rssi->ant_timer.expires = 0;
			atbm_ant_rssi->sdata = NULL;
			
		}else{
			atbm_printk_err("atbm_ant_timer_control timer is not running! not del timer \n");
		}
	}	
}




static int atbm_dev_set_ant_control(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct ieee80211_internal_scan_request internal_scan;
	static atbm_two_ant_rssi_t atbm_ant_rssi;
	u8 start_control;
	u8 trigger_probe;
	u8 scan_ch_list[3];
	u8 j =  0;
	int avg_rssi = 0;
	start_control = msg->externData[0];
	trigger_probe = msg->externData[1];
	
	if(atbm_get_sta_wifi_connect_status(sdata) == 0){
		atbm_printk_err("STA not connect AP! \n");
		return -1;
	}
	if(trigger_probe == 1){
		memset(&internal_scan,0,sizeof(struct ieee80211_internal_scan_request));	
		
		scan_ch_list[0] = scan_ch_list[1] = scan_ch_list[2] = atbm_get_work_channel(sdata,0);
		internal_scan.channels = scan_ch_list;
		internal_scan.n_channels = 3;
		if(atbm_internal_cmd_scan_triger(sdata,&internal_scan) == false){
			atbm_printk_err("atbm_dev_set_ant_control scan fail! \n");
	    }
	}
	atbm_ant_rssi.sdata = sdata;
	atbm_ant_timer_control(&atbm_ant_rssi,start_control);
	if(start_control == 0){
		if(atbm_ant_rssi.full_flag == 1){
			atbm_ant_rssi.rssi_cnt = ATBM_ANT_RSSI_BUFF_CNT;
		}
		
		for(j = 0 ; j < atbm_ant_rssi.rssi_cnt ; j++){
			avg_rssi += atbm_ant_rssi.atbm_rssi_buff[j];
		}
		
		avg_rssi = avg_rssi/atbm_ant_rssi.rssi_cnt;
		if(avg_rssi > 128)
			avg_rssi -= 256;
		atbm_printk_err("avg_rssi =  %d \n",avg_rssi);
		msg->value = avg_rssi;
		memset(atbm_ant_rssi.atbm_rssi_buff,0,ATBM_ANT_RSSI_BUFF_CNT);
	}
	return 0;
}

#endif


/*
	crystal_type : 
		2 ?a12?��?�쨬?
		?????��?��?a?������?�쨬?

	??��D?������?�쨬?dcxo2?��DD���?12?��?�쨬?ppm2?����dcxo????
	
*/	
//extern 	u32 atbm_get_chip_crystal_type(struct atbm_common *hw_priv);
static int atbm_dev_get_cail_ppm_results(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	u8 dcxo = 0;
	u8 crystal_type = 0;
	struct cfo_ppm_t cfo_val = {0};
	
	crystal_type = atbm_get_chip_crystal_type(hw_priv);
	
	//dcxo = atbm_DCXOCodeRead(hw_priv);

	wsm_get_cfo_ppm_correction_value(hw_priv,&cfo_val,sizeof(struct cfo_ppm_t));
	dcxo = cfo_val.dcxo;
	
	if(crystal_type==2)
		atbm_printk_always("crystal_type=2,%s ,mean_cfo:%d ppm,comppen_cfo:%d ppm,cfo_ppm_has_init_flag:%d\n", "share crystal",cfo_val.rx_cfo,
		cfo_val.tx_cfo,cfo_val.cfo_ppm_has_init_flag);
	else
		atbm_printk_always("crystal_type=%d,%s,dcxo:%d ,mean_cfo:%d ppm,cfo_ppm_has_init_flag:%d\n", crystal_type,"independent crystal", dcxo,cfo_val.rx_cfo,cfo_val.cfo_ppm_has_init_flag);

	msg->externData[0] = crystal_type;
	msg->externData[1] = dcxo;	
	msg->externData[2] = cfo_val.rx_cfo;
	msg->externData[3] = cfo_val.tx_cfo;
	msg->externData[4] = cfo_val.cfo_ppm_has_init_flag;
	
	return  0;
}
#if 0
static int atbm_dev_set_efuse_dcxo(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct efuse_headr efuse_data;
	int ret = 0;
	int write_rom;

	memcpy(&efuse_data,&hw_priv->efuse,sizeof(struct efuse_headr));		
	efuse_data.dcxo_trim = msg->externData[0];
	write_rom = msg->value;
	
	atbm_DCXOCodeWrite(hw_priv,efuse_data.dcxo_trim);
	
	if(write_rom){
		if(atbm_save_efuse(hw_priv,&efuse_data) != 0){
			
			ret = -EINVAL;
		}else{
			hw_priv->efuse.dcxo_trim = efuse_data.dcxo_trim;
			memcpy(msg->externData,&hw_priv->efuse,sizeof(struct efuse_headr));
			ret = 0;
		}
	}
	
	return ret;
}

static int atbm_dev_set_efuse_deltagain(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct efuse_headr efuse_data;
	int ret;
//	struct cfg_txpower_t configured_txpower;
	int write_rom;
	char writebuf[128] = "";

	memcpy(&efuse_data,&hw_priv->efuse,sizeof(struct efuse_headr));
	efuse_data.delta_gain1 = msg->externData[0];
	efuse_data.delta_gain2 = msg->externData[1];
	efuse_data.delta_gain3 = msg->externData[2];
	
	write_rom = msg->value;
		
	memset(writebuf, 0, sizeof(writebuf));
	sprintf(writebuf, "set_txpwr_and_dcxo,%d,%d,%d,%d ", efuse_data.delta_gain1,efuse_data.delta_gain2,
														 efuse_data.delta_gain1,efuse_data.dcxo_trim);
	
	atbm_printk_init("cmd: %s\n", writebuf);
	ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, writebuf, strlen(writebuf), 0);
	if(ret < 0){
		atbm_printk_err("%s: write mib failed(%d). \n",__func__, ret);
		return -EINVAL;
	}
	
	if(write_rom == 1){
		if(atbm_save_efuse(hw_priv,&efuse_data) != 0){
			atbm_printk_err("%s: atbm_save_efuse failed(%d). \n",__func__, ret);
			ret = -EINVAL;
		}else{
			hw_priv->efuse.delta_gain1 = efuse_data.delta_gain1;
			hw_priv->efuse.delta_gain2 = efuse_data.delta_gain2;
			hw_priv->efuse.delta_gain3 = efuse_data.delta_gain3;
			memcpy(msg->externData,&hw_priv->efuse,sizeof(struct efuse_headr));
			ret = 0;
		}
	}
	return ret;
}
static int atbm_dev_set_efuse_mac(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct efuse_headr efuse_data;
	int ret;

	/*
		Make sure the data is consistent with EFUSE
		Values in other sections are not modified
	*/
	if ((ret = wsm_get_efuse_data(hw_priv, &efuse_data, sizeof(efuse_data))) == 0){ 
			atbm_printk_init("Get efuse data is [%d,%d,%d,%d,%d,%d,%d,%d,%02x:%02x:%02x:%02x:%02x:%02x]\n",
					efuse_data.version,efuse_data.dcxo_trim,efuse_data.delta_gain1,efuse_data.delta_gain2,efuse_data.delta_gain3,
					efuse_data.Tj_room,efuse_data.topref_ctrl_bias_res_trim,efuse_data.PowerSupplySel,efuse_data.mac[0],efuse_data.mac[1],
					efuse_data.mac[2],efuse_data.mac[3],efuse_data.mac[4],efuse_data.mac[5]);
		}
		else{
			atbm_printk_err("ATBM_DEV_IO_SET_EFUSE_MAC : read efuse failed\n");
			return -1;
		}
		
		
		memcpy(efuse_data.mac,msg->externData,ETH_ALEN);

		if(atbm_save_efuse(hw_priv,&efuse_data) != 0){
		
			ret = -EINVAL;
		}else{
			memcpy(hw_priv->efuse.mac,efuse_data.mac,ETH_ALEN);
			memcpy(msg->externData,&hw_priv->efuse,sizeof(struct efuse_headr));
			ret = 0;
		}
	return ret;
}
#endif
/*
hw_priv->efuse ?????o??��?��??�???????????��1???????????????��??efuse??????efuse����???o??����??��????��?�C��

*/
static int atbm_dev_set_efuse_gain_compensation_value(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct efuse_headr efuse_data,reg_efuse;
	int compensation_val = 0,ret,write_rom;
	char writebuf[128] = "";

//	struct cfg_txpower_t configured_txpower,configured_txpower_temp;
	int prv_deltagain;
	int delta_gain[3],deal_gain[3];
	int gain_for = 0;
//	static int read_flag = 0;
	/*
		Get efuse deltAgain of the register
	*/
	memset(&efuse_data,0,sizeof(struct efuse_headr));
//	memset(&configured_txpower_temp,0,sizeof(configured_txpower_temp));
//	memset(&configured_txpower,0,sizeof(configured_txpower));
	compensation_val = msg->externData[0];


	atbm_get_reg_deltagain(&reg_efuse);
	

	if(memcmp(&efuse_data,&reg_efuse,sizeof(struct efuse_headr)) != 0){
		atbm_printk_err("gain1:%d gain2:%d gain3:%d \n",
					reg_efuse.delta_gain1,
					reg_efuse.delta_gain2,
					reg_efuse.delta_gain3);
		delta_gain[0] = reg_efuse.delta_gain1;//hw_priv->efuse.delta_gain1;
		delta_gain[1] = reg_efuse.delta_gain2;//hw_priv->efuse.delta_gain2;
		delta_gain[2] = reg_efuse.delta_gain3;//hw_priv->efuse.delta_gain3;

		delta_gain[0] > 127?delta_gain[0]-=256:delta_gain[0];
		delta_gain[1] > 127?delta_gain[1]-=256:delta_gain[0];
		delta_gain[2] > 127?delta_gain[2]-=256:delta_gain[0];
		
		delta_gain[0] < 0?delta_gain[0]+=32:delta_gain[0];
		delta_gain[1] < 0?delta_gain[1]+=32:delta_gain[1];
		delta_gain[2] < 0?delta_gain[2]+=32:delta_gain[2];
		
		atbm_printk_err("gain1:%d gain2:%d gain3:%d \n",
					delta_gain[0],
					delta_gain[1],
					delta_gain[2]);
	}
	else{
		
		if ((ret = wsm_get_efuse_data(hw_priv, &efuse_data, sizeof(efuse_data))) == 0){	
			atbm_printk_init("Get efuse data is [%d,%d,%d,%d,%d,%d,%d,%d,%02x:%02x:%02x:%02x:%02x:%02x]\n",
					efuse_data.version,efuse_data.dcxo_trim,efuse_data.delta_gain1,efuse_data.delta_gain2,efuse_data.delta_gain3,
					efuse_data.Tj_room,efuse_data.topref_ctrl_bias_res_trim,efuse_data.PowerSupplySel,efuse_data.mac[0],efuse_data.mac[1],
					efuse_data.mac[2],efuse_data.mac[3],efuse_data.mac[4],efuse_data.mac[5]);

		}else{
			atbm_printk_err("wsm_get_efuse_data failed\n");
			return -1;
		}
		delta_gain[0] = efuse_data.delta_gain1;
		delta_gain[1] = efuse_data.delta_gain2;
		delta_gain[2] = efuse_data.delta_gain3;
		if(compensation_val == 0){
			atbm_printk_err("compensation_val == 0, not change! \n");
			return 0;
		}
	}	


	
	
	if(compensation_val > 128)
		compensation_val -= 256;
	atbm_printk_err("compensation_val = %d\n",compensation_val);

	for(gain_for = 0;gain_for<3;gain_for++)	{
		prv_deltagain = delta_gain[gain_for];
		if(prv_deltagain < 16){//?y��y
			
			if(compensation_val >= 0){// gain add
				prv_deltagain = prv_deltagain + compensation_val;
				if(prv_deltagain > 128)
					prv_deltagain -= 256;
			
				if(prv_deltagain > 15){
					prv_deltagain = 15;
				}
				
			}else{//gain sub
				prv_deltagain = prv_deltagain + compensation_val;
				
				if(prv_deltagain > 128)
					prv_deltagain -= 256;
				
				if(prv_deltagain < 0){
					prv_deltagain += 32;
					if(prv_deltagain < 17)
						prv_deltagain = 17;
				}
				
			}

		}else if(prv_deltagain >= 16){//?o��y
		
			if(compensation_val >= 0){// gain add
				prv_deltagain += compensation_val;
				if(prv_deltagain > 128)
					prv_deltagain -= 256;
		
				if(prv_deltagain >= 32){
					prv_deltagain = (prv_deltagain - 32);
					prv_deltagain > 15?prv_deltagain=15:prv_deltagain;
				}
				
			}else{//gain sub
				prv_deltagain += compensation_val;
				if(prv_deltagain > 128)
					prv_deltagain -= 256;
				if(prv_deltagain < 17){
					prv_deltagain = 17;
					
				}
				
			}

		}
		if(prv_deltagain > 128)
				prv_deltagain -= 256;
		deal_gain[gain_for] = prv_deltagain;

		atbm_printk_err(" prv_deltagain = %d ,gain[%d] = %d compensation_val = %d\n",
								prv_deltagain,gain_for,deal_gain[gain_for],compensation_val);
	}

	write_rom = msg->value;
		
//	memset(writebuf, 0, sizeof(writebuf));

//	sprintf(writebuf, "set_txpwr_and_dcxo,%d,%d,%d,%d ", 
//		deal_gain[0],deal_gain[1], deal_gain[2],hw_priv->efuse.dcxo_trim
//	);
	reg_efuse.delta_gain1 = deal_gain[0];
	reg_efuse.delta_gain2 = deal_gain[1];
	reg_efuse.delta_gain3 = deal_gain[2];
	
	atbm_printk_init("cmd: %s\n", writebuf);
	atbm_set_reg_deltagain(&reg_efuse);
	
	//ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, writebuf, strlen(writebuf), 0);
	//if(ret < 0){
	//	atbm_printk_err("%s: write mib failed(%d). \n",__func__, ret);
	//	return -EINVAL;
	//}
	
	if(write_rom == 1){
		delta_gain[0] = hw_priv->efuse.delta_gain1;
		delta_gain[1] = hw_priv->efuse.delta_gain2;
		delta_gain[2] = hw_priv->efuse.delta_gain3;
		hw_priv->efuse.delta_gain1 = deal_gain[0];
		hw_priv->efuse.delta_gain2 = deal_gain[1];
		hw_priv->efuse.delta_gain3 = deal_gain[2];	
		if((ret = atbm_save_efuse(hw_priv,&hw_priv->efuse)) != 0){
			atbm_printk_err("%s: atbm_save_efuse failed(%d). \n",__func__, ret);
			hw_priv->efuse.delta_gain1 = delta_gain[0];
			hw_priv->efuse.delta_gain2 = delta_gain[1];
			hw_priv->efuse.delta_gain3 = delta_gain[2];
			ret = -EINVAL;
		}

		atbm_printk_init("dcxo:%d,gain1:%d,gain2:%d,gain3:%d,[%02x:%02x:%02x:%02x:%02x:%02x]\n",
					hw_priv->efuse.dcxo_trim,hw_priv->efuse.delta_gain1,hw_priv->efuse.delta_gain2,hw_priv->efuse.delta_gain3,
					hw_priv->efuse.mac[0],hw_priv->efuse.mac[1],hw_priv->efuse.mac[2],hw_priv->efuse.mac[3],
					hw_priv->efuse.mac[4],hw_priv->efuse.mac[5]);
	}
	
	return ret;
}

static int atbm_dev_set_power_target(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	int power_target_x4 = 0;

	if(ETF_bStartTx == 0){
		atbm_printk_err("start tx first!\n");
		return -1;
	}

	if(strlen(msg->externData) == 0)
	{
		atbm_printk_err("Invalid parameters\n");
		return 0;
	}

	memcpy(&power_target_x4,msg->externData,sizeof(power_target_x4));

	atbm_internal_set_power_target(power_target_x4);

	return ret;
}

static int atbm_dev_get_power_target(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
	struct sta_info *sta = NULL;
	int power_target_x4 = 0;

	if(ETF_bStartTx == 0){
		atbm_printk_err("start tx first!\n");
		return -1;
	}
	
	power_target_x4 = atbm_internal_get_power_target();
    memcpy(msg->externData, &power_target_x4, sizeof(power_target_x4));

	atbm_printk_err("%s : power_target_x4 = 0x%x \n",__func__,power_target_x4);
	return 0;
}

static int atbm_dev_set_dcxo(struct net_device *dev, struct altm_wext_msg *msg)
{
	int ret = 0;
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	int dcxo = 0;

	if(strlen(msg->externData) == 0)
	{
		atbm_printk_err("Invalid parameters\n");
		return 0;
	}

	memcpy(&dcxo,msg->externData,sizeof(dcxo));
	atbm_DCXOCodeWrite(hw_priv,dcxo);

	return ret;
}

static int atbm_dev_get_dcxo(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	int dcxo = 0;
	
	dcxo = atbm_DCXOCodeRead(hw_priv);
    memcpy(msg->externData, &dcxo, sizeof(dcxo));

	atbm_printk_err("%s : dcxo = 0x%x \n",__func__,dcxo);
	return 0;
}

#ifdef SUPPORT_FW_RUNTIME_TYPE_SWITCH
static int atbm_dev_set_fw_runtime_type(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv = local->hw.priv;
	u32 type = (u32)msg->value;
	int ret;

	if (type != WSM_FW_RUNTIME_TYPE_NVR_IPC &&
	    type != WSM_FW_RUNTIME_TYPE_IPC) {
		atbm_printk_err("%s: invalid type %u\n", __func__, type);
		return -EINVAL;
	}

	ret = wsm_set_fw_runtime_type(hw_priv, type, -1);
	if (ret)
		atbm_printk_err("%s: set type %u failed(%d)\n", __func__, type, ret);
	else
		atbm_printk_err("%s: set type %u ok\n", __func__, type);

	return ret;
}

static int atbm_dev_get_fw_runtime_type(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv = local->hw.priv;
	u32 type = 0;
	int ret;

	ret = wsm_get_fw_runtime_type(hw_priv, &type, -1);
	if (ret) {
		atbm_printk_err("%s: get type failed(%d)\n", __func__, ret);
		return ret;
	}

	msg->value = (int)type;
	atbm_printk_err("%s: type = %u\n", __func__, type);
	return 0;
}
#endif

static int atbm_dev_get_rssi(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	int rssidB = 0;
	u32 rssi_reg = 0;
	struct rx_signal_info rx_info = {0};
	
	if(IS_CRONUS(hw_priv->chip_id))
		rssidB =  HW_READ_REG_BIT(0xAC80CD8,9,2);
	else
	{
		//oceanus/oceanuslite/cronuslite/demeter
		rssi_reg =  HW_READ_REG_BIT(0x0AC80C30, 18, 9);
		rssidB = ((rssi_reg & 0x3ff)/4-256);
	}

	rx_info.rssi_X1 = rssidB;

    memcpy(msg->externData, &rx_info, sizeof(rx_info));

	atbm_printk_err("%s : rssidB = 0x%x \n",__func__,rssidB);
	return 0;
}

static int atbm_dev_get_rx_statistics(struct net_device *dev, struct altm_wext_msg *msg)
{
	struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	get_result_rx_data rx_data = {0};
	u32 rxTotal = 0;
	u32 rxSuccess = 0;
	u32 rxError = 0;

	if(g_EtfRxMode == 0)
	{
		//ofdm
		rxTotal = HW_READ_REG(0x0ACD002C);
		rxError = HW_READ_REG(0x0ACD0024);
	}
	else if(g_EtfRxMode == 1)
	{
		//dsss
		rxTotal = HW_READ_REG(0x0ACD012C);
		rxError = HW_READ_REG(0x0ACD0130);
	}
	else
	{
		rxTotal = HW_READ_REG(0x0ACD002C) + HW_READ_REG(0x0ACD012C);
		rxError = HW_READ_REG(0x0ACD0024) + HW_READ_REG(0x0ACD0130);
	}

	rxSuccess = rxTotal - rxError;
	
	rx_data.rxError = rxError;
	rx_data.rxSuccess = rxSuccess;
	
	atbm_printk_always(",rxTotal:%d,rxSuc:%d,Err:%d\n", rxTotal, rxSuccess,  rxError);
	
    memcpy(msg->externData, &rx_data, sizeof(rx_data));

	return 0;
}

/**
 * @brief 设备 ioctl 命令分发入口函数
 *
 * @details 该函数是设备 ioctl 接口的主要入口点，负责解析用户空间传入的命令消息，
 *          并根据命令类型分发到相应的处理函数。支持两种消息格式：
 *          1. Netlink 格式（vendcmd_nl80211 == 0）：从 Netlink 属性中提取消息
 *          2. 直接格式（vendcmd_nl80211 != 0）：直接使用传入的数据指针
 *
 * **处理流程**:
 * 1. 检查接口是否启用（`priv->enabled`）
 * 2. 检查硬件私有数据是否有效（`hw_priv`）
 * 3. 根据 `vendcmd_nl80211` 标志解析消息格式
 * 4. 在命令表中查找匹配的命令类型
 * 5. 调用对应的处理函数执行命令
 * 6. 如果命令未找到，打印所有支持的命令列表
 *
 * @param dev 网络设备结构体指针
 * @param data 用户空间传入的数据指针（可能是 Netlink 消息或直接消息）
 * @param len 数据长度
 *
 * @return int 成功返回0，失败返回-1
 *         - 0: 命令执行成功
 *         - -1: 接口未启用、硬件数据无效、消息解析失败或命令未找到
 *
 * @note 该函数是线程安全的，通过检查 `priv->enabled` 确保接口已启用
 * @note 命令表定义在 `dev_cmd[]` 数组中，包含所有支持的 ioctl 命令
 * @note 如果命令未找到，会打印所有支持的命令列表，便于调试
 *
 * @see dev_cmd[] - 命令表数组
 * @see struct altm_wext_msg - 消息结构体定义
 */
int atbm_wext_cmd(struct net_device *dev, void *data, int len)
{
    int ret = 0;
    struct ieee80211_sub_if_data *sdata = IEEE80211_DEV_TO_SUB_IF(dev);
    struct ieee80211_local *local = sdata->local;
    struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
    struct ieee80211_hw *hw = &local->hw;

    struct atbm_common *hw_priv = priv->hw_priv;
    struct altm_wext_msg *msg = NULL;
	dev_ioctl_cmd_t *cmd_t = dev_cmd;
	int i = 0,found = 0;
    if(atomic_read(&priv->enabled)==0){
        atbm_printk_err("atbm_wext_cmd() priv is disabled\n");
        ret = -1;
        goto __Exit__;
    }

    if(hw_priv == NULL){
        atbm_printk_err("error, netdev NULL\n");
        ret = -1;
        goto __Exit__;
    }

    if(hw->vendcmd_nl80211 == 0)
    {
        struct nlattr *data_p = nla_find(data, len, ATBM_TM_MSG_DATA);
        if (!data_p){
            ret = -1;
            goto __Exit__;
        }
        msg = (struct altm_wext_msg *)nla_data(data_p);
    }
    else
        msg = (struct altm_wext_msg *)data;
        
    dev_printk("cmd type: %d\n", msg->type);


	for(i = 0;cmd_t[i].msg_type != -1;i++){
		if(msg->type == cmd_t[i].msg_type){
			found = 1;
			break;
		}
	}
	if(found){
		ret = cmd_t[i].func(dev, msg);
	}else{
		atbm_printk_err("cmd not found!\n");
		for(i = 0;cmd_t[i].msg_type != -1;i++)
			atbm_printk_err("supporrt cmd[%d] , %s \n",i,cmd_t[i].uage);
	}

__Exit__:
    return ret;
}



#endif
