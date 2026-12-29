#include <linux/module.h>
#include <linux/kobject.h>
#include <linux/kthread.h>
#include <linux/dcache.h>
#include <linux/netdevice.h>
#include <linux/rtnetlink.h>
#include <linux/poll.h>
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
#include "internal_cmd.h"
#include "svn_version.h"
#include "mac80211/rc80211_hmac.h"
#include "dev_ioctl.h"
#include "country_code.h"
#ifdef CONFIG_ATBM_COUNTRY_MCS_POWER_LUT
#include "country_mcs_power.h"
#endif

int ieee80211_set_channel(struct wiphy *wiphy,
				 struct net_device *netdev,
				 struct ieee80211_channel *chan,
				 enum nl80211_channel_type channel_type);
char *atbm_get_temp_dcxo_table_pathfile(struct atbm_common *hw_priv);
char *atbm_get_temp_duty_user_table_pathfile(struct atbm_common *hw_priv);
char *atbm_get_channel_max_power_pathfile(struct atbm_common *hw_priv);
char *atbm_get_channel_max_power_table_pathfile(struct atbm_common *hw_priv);

extern int wsm_start_tx_v2(struct atbm_common *hw_priv, struct ieee80211_vif *vif );
extern int atbm_set_channel_max_power(struct atbm_common *hw_priv, int flag);
extern void atbm_wifi_cfo_set(int status);
extern void atbm_wifi_insmod_stat_set(unsigned int state);
extern int ampdu;
extern void ieee80211_sta_tear_down_tx_BA_sessions(struct sta_info *sta, bool tx);
#ifdef CUSTOM_FEATURE_MAC /* To use macaddr and ps mode of customers */
int atbm_access_file(char *path, char *buffer, int size, int isRead);
#endif
extern void atbm_set_chip_type(const char *chip);
int atbm_set_txpwr_by_atbm_txpwer_dcxo_cfg_file(struct atbm_common *hw_priv, char *pathfile, int useFlag);
extern int atbm_set_tx_deltagain_usrdelta_by_atbm_cfg_file(struct atbm_common *hw_priv);
unsigned int HW_READ_REG(unsigned int addr);
void HW_WRITE_REG(unsigned int addr, unsigned int data);
void atbm_wlan_get_freq_value(int chan_number, u32 *centrefreq);
extern void atbm_set_cfo_allow_flag(int allow);
extern int atbm_get_cfo_allow_flag(void);
extern int atbm_access_file(char *path, char *buffer, int size, int isRead);
#define ATBM_WEXT_PROCESS_PARAMS(_start_pos,_length,_val,_process,_err_code,_exit_lable,_status)		\
do{													\
	char const *pos_next = NULL;					\
	pos_next = memchr(_start_pos,ATBM_SPACE,_length);	\
	if(pos_next == NULL) pos_next = memchr(_start_pos,ATBM_TAIL,_length);	\
	if(_process(_start_pos,pos_next - _start_pos,&_val) == _err_code){	\
		atbm_printk_err("%s:line(%d) err\n",__func__,__LINE__);			\
		_status = -EINVAL;											\
		goto _exit_lable;												\
	}															\
	pos_next++;													\
	_length -= (pos_next-_start_pos);										\
	_start_pos = pos_next;												\
}while(0)


//void HW_WRITE_REG_BIT(u32 addr,u8 endBit,u8 startBit,u32 data )
//void ATBMPhyRegBitsSet(unsigned int  u32address, unsigned int u32Value,unsigned char bitLen, unsigned char bitOffset)
#define ATBMPhyRegBitsSet(addr, data, bitLen, bitOffset)   (HW_WRITE_REG_BIT((addr),  (bitOffset) + (bitLen) - 1, (bitOffset), (data)))
//uint32 HW_READ_REG_BIT(uint32 addr,int endbit,int startbit)
//UINT32 HW_READ_BIT(uint32 addr,int startbit,int endbit)
#define HW_READ_BIT(addr, startbit, endbit)		(HW_READ_REG_BIT((addr), (endbit), (startbit)))
#define ATBMPhyRegI2CWrite(addr, data)			(HW_WRITE_REG((addr), (data)))
//void HW_WRITE_REG_BIT(u32 addr,u8 endBit,u8 startBit,u32 data )
//void HW_WRITE_BIT(uint32 addr,uint32 data,int startbit,int endbit)
#define HW_WRITE_BIT(addr, data, startbit, endbit)   (HW_WRITE_REG_BIT((addr), (endbit), (startbit), (data)))

extern struct atbm_common *g_hw_priv;
//extern Power_LUT_bit Power_LUT_force_Addr[];
//extern Power_LUT_bit Power_LUT_Basic_Addr[];
//extern void  __PHY_RF_TX_Cal_Force_Set(u8 PowerIndex, Power_LUT_bit *pforcetable, Power_LUT_bit *pMemoryGainTable);


#define ATBM_WSM_ADAPTIVE		"set_adaptive"ATBM_SPACE_STR
#define ATBM_WSM_TXPWR_DCXO		"set_txpwr_and_dcxo"ATBM_SPACE_STR
#define ATBM_WSM_TXPWR			"set_txpower"ATBM_SPACE_STR
#define ATBM_WSM_SET_FREQ		"set_freq"ATBM_SPACE_STR"%d"ATBM_SPACE_STR"%d"
#define ATBM_WSM_FIX_RATE		"lmac_rate"ATBM_SPACE_STR"%d"
#define ATBM_WSM_TOP_RATE		"lmac_max_rate"ATBM_SPACE_STR"%d"
#define ATBM_WSM_MIN_RATE		"lmac_min_rate"ATBM_SPACE_STR"%d"
#define ATBM_WSM_SET_RATE_POWER	"set_spec_rate_txpower_mode"ATBM_SPACE_STR"%d"ATBM_SPACE_STR"%d"

#ifdef CONFIG_ATBM_MONITOR_SPECIAL_MAC
#define ATBM_WSM_MONITOR_MAC	"set_sta_monitor"ATBM_SPACE_STR"%d"ATBM_SPACE_STR"%d"ATBM_SPACE_STR"%x,%x,%x,%x,%x,%x"
#endif
#define ATBM_WSM_CMD_LEN		1680
const char *chip_6038  = "6038";
const char *chip_6032  = "6032";
const char *chip_6032i = "6032i";
const char *chip_101B  = "101B";


//#define	KXCOMTECH_OUTERPA_SW	1
int rate_txpower_cfg[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
int rate_txpower_cfg_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};

const s8 MCS_LUT_20M_Cronus[CRONUS_OFDM_INDEX_MAX] = {
#ifdef KXCOMTECH_OUTERPA_SW
							0xD0,//1M/2M/
							0xD0,//5.5M/11M/
							0xD8, //6M/MCS0 /
							0xD8, //9M/
							0xD8, //12M/MCS1/
							0xD8, //18M/MCS2/
							0xD8, //24M/MCS3/
							0xD8, //36M/MCS4/
							0xD8, //48M/MCS5/
							0xD8, //54M/MCS6/
							0xD8,  //MCS7/
							0xD8,//SU/ER_SU242 MCS0
							0xD8,//SU/ER_SU242 MCS1
							0xD8,//SU/ER_SU242 MCS2
							0xD8,//SU MCS3
							0xD8,//SU MCS4
							0xD8,//SU MCS5
							0xD8,//SU MCS6
							0xD8,//SU MCS7
							0xD8,//SU MCS8
							0xD8,//SU MCS9
							0xD8,//SU MCS10
							0xD8,//SU MCS11

#else
							0x48,//1M/2M/
							0x48,//5.5M/11M/
							0x44, //6M/MCS0 /
							0x44, //9M/
							0x40, //12M/MCS1/
							0x40, //18M/MCS2/
							0x3C, //24M/MCS3/
							0x3C, //36M/MCS4/
							0x3C, //48M/MCS5/
							0x3C, //54M/MCS6/
							0x38,  //MCS7/
							0x44,//SU/ER_SU242 MCS0
							0x44,//SU/ER_SU242 MCS1
							0x40,//SU/ER_SU242 MCS2
							0x40,//SU MCS3
							0x3C,//SU MCS4
							0x3C,//SU MCS5
							0x3C,//SU MCS6
							0x38,//SU MCS7
							0x38,//SU MCS8
							0x38,//SU MCS9
							0x34,//SU MCS10
							0x34,//SU MCS11
#endif
						};
 s8 MCS_LUT_20M_Modify_Cronus[CRONUS_OFDM_INDEX_MAX] = {
 #ifdef KXCOMTECH_OUTERPA_SW
							0xD0,//1M/2M/
							0xD0,//5.5M/11M/
							0xD8, //6M/MCS0 /
							0xD8, //9M/
							0xD8, //12M/MCS1/
							0xD8, //18M/MCS2/
							0xD8, //24M/MCS3/
							0xD8, //36M/MCS4/
							0xD8, //48M/MCS5/
							0xD8, //54M/MCS6/
							0xD8,  //MCS7/
							0xD8,//SU/ER_SU242 MCS0
							0xD8,//SU/ER_SU242 MCS1
							0xD8,//SU/ER_SU242 MCS2
							0xD8,//SU MCS3
							0xD8,//SU MCS4
							0xD8,//SU MCS5
							0xD8,//SU MCS6
							0xD8,//SU MCS7
							0xD8,//SU MCS8
							0xD8,//SU MCS9
							0xD8,//SU MCS10
							0xD8,//SU MCS11

#else
							0x48,//1M/2M/
							0x48,//5.5M/11M/
							0x44, //6M/MCS0 /
							0x44, //9M/
							0x40, //12M/MCS1/
							0x40, //18M/MCS2/
							0x3C, //24M/MCS3/
							0x3C, //36M/MCS4/
							0x3C, //48M/MCS5/
							0x3C, //54M/MCS6/
							0x38,  //MCS7/
							0x44,//SU/ER_SU242 MCS0
							0x44,//SU/ER_SU242 MCS1
							0x40,//SU/ER_SU242 MCS2
							0x40,//SU MCS3
							0x3C,//SU MCS4
							0x3C,//SU MCS5
							0x3C,//SU MCS6
							0x38,//SU MCS7
							0x38,//SU MCS8
							0x38,//SU MCS9
							0x34,//SU MCS10
							0x34,//SU MCS11
#endif
						};

s8 MCS_LUT_20M_delta_mode_Cronus[CRONUS_OFDM_INDEX_MAX] = {
							0x0,//1M/2M/
							0x0,//5.5M/11M/
							0x0, //6M/MCS0 /
							0x0, //9M/
							0x0, //12M/MCS1/
							0x0, //18M/MCS2/
							0x0, //24M/MCS3/
							0x0, //36M/MCS4/
							0x0, //48M/MCS5/
							0x0, //54M/MCS6/
							0x0,  //MCS7/
							0x0,//SU/ER_SU242 MCS0
							0x0,//SU/ER_SU242 MCS1
							0x0,//SU/ER_SU242 MCS2
							0x0,//SU MCS3
							0x0,//SU MCS4
							0x0,//SU MCS5
							0x0,//SU MCS6
							0x0,//SU MCS7
							0x0,//SU MCS8
							0x0,//SU MCS9
							0x0,//SU MCS10
							0x0,//SU MCS11
						};

s8 MCS_LUT_20M_delta_bw_Cronus[CRONUS_OFDM_INDEX_MAX] = {
							0x0,//1M/2M/
							0x0,//5.5M/11M/
							0x0, //6M/MCS0 /
							0x0, //9M/
							0x0, //12M/MCS1/
							0x0, //18M/MCS2/
							0x0, //24M/MCS3/
							0x0, //36M/MCS4/
							0x0, //48M/MCS5/
							0x0, //54M/MCS6/
							0x0,  //MCS7/
							0x0,//SU/ER_SU242 MCS0
							0x0,//SU/ER_SU242 MCS1
							0x0,//SU/ER_SU242 MCS2
							0x0,//SU MCS3
							0x0,//SU MCS4
							0x0,//SU MCS5
							0x0,//SU MCS6
							0x0,//SU MCS7
							0x0,//SU MCS8
							0x0,//SU MCS9
							0x0,//SU MCS10
							0x0,//SU MCS11
						};


const s8 MCS_LUT_40M_Cronus[CRONUS_OFDM_INDEX_MAX] = {
#ifdef KXCOMTECH_OUTERPA_SW
							0xD0,//1M/2M/
							0xD0,//5.5M/11M/
							0xD8, //6M/MCS0 /
							0xD8, //9M/
							0xD8, //12M/MCS1/
							0xD8, //18M/MCS2/
							0xD8, //24M/MCS3/
							0xD8, //36M/MCS4/
							0xD8, //48M/MCS5/
							0xD8, //54M/MCS6/
							0xD8,  //MCS7/
							0xD8,//SU/ER_SU242 MCS0
							0xD8,//SU/ER_SU242 MCS1
							0xD8,//SU/ER_SU242 MCS2
							0xD8,//SU MCS3
							0xD8,//SU MCS4
							0xD8,//SU MCS5
							0xD8,//SU MCS6
							0xD8,//SU MCS7
							0xD8,//SU MCS8
							0xD8,//SU MCS9
							0xD8,//SU MCS10
							0xD8,//SU MCS11

#else

							0x48, //1M/2M/
							0x48, //5.5M/11M/
							0x44, //6M/MCS0 /
							0x44, //9M/
							0x40, //12M/MCS1/
							0x40, //18M/MCS2/
							0x3C, //24M/MCS3/
							0x3C, //36M/MCS4/
							0x3C, //48M/MCS5/
							0x3C, //54M/MCS6/
							0x38,  //MCS7/
							0x44,//SU MCS0
							0x44,//SU MCS1
							0x40,//SU MCS2
							0x40,//SU MCS3
							0x3C,//SU MCS4
							0x3C,//SU MCS5
							0x3C,//SU MCS6
							0x38,//SU MCS7
							0x38,//SU MCS8
							0x38,//SU MCS9
							0x34,//SU MCS10
							0x34,//SU MCS11
#endif
						};
s8 MCS_LUT_40M_Modify_Cronus[CRONUS_OFDM_INDEX_MAX] = {
#ifdef KXCOMTECH_OUTERPA_SW
							0xD0,//1M/2M/
							0xD0,//5.5M/11M/
							0xD8, //6M/MCS0 /
							0xD8, //9M/
							0xD8, //12M/MCS1/
							0xD8, //18M/MCS2/
							0xD8, //24M/MCS3/
							0xD8, //36M/MCS4/
							0xD8, //48M/MCS5/
							0xD8, //54M/MCS6/
							0xD8,  //MCS7/
							0xD8,//SU/ER_SU242 MCS0
							0xD8,//SU/ER_SU242 MCS1
							0xD8,//SU/ER_SU242 MCS2
							0xD8,//SU MCS3
							0xD8,//SU MCS4
							0xD8,//SU MCS5
							0xD8,//SU MCS6
							0xD8,//SU MCS7
							0xD8,//SU MCS8
							0xD8,//SU MCS9
							0xD8,//SU MCS10
							0xD8,//SU MCS11

#else
							0x48,//1M/2M/
							0x48,//5.5M/11M/
							0x44, //6M/MCS0 /
							0x44, //9M/
							0x40, //12M/MCS1/
							0x40, //18M/MCS2/
							0x3C, //24M/MCS3/
							0x3C, //36M/MCS4/
							0x3C, //48M/MCS5/
							0x3C, //54M/MCS6/
							0x38,  //MCS7/
							0x44,//SU/ER_SU242 MCS0
							0x44,//SU/ER_SU242 MCS1
							0x40,//SU/ER_SU242 MCS2
							0x40,//SU MCS3
							0x3C,//SU MCS4
							0x3C,//SU MCS5
							0x3C,//SU MCS6
							0x38,//SU MCS7
							0x38,//SU MCS8
							0x38,//SU MCS9
							0x34,//SU MCS10
							0x34,//SU MCS11
#endif
						};

s8 MCS_LUT_40M_delta_mode_Cronus[CRONUS_OFDM_INDEX_MAX] = {
							0x0,//1M/2M/
							0x0,//5.5M/11M/
							0x0, //6M/MCS0 /
							0x0, //9M/
							0x0, //12M/MCS1/
							0x0, //18M/MCS2/
							0x0, //24M/MCS3/
							0x0, //36M/MCS4/
							0x0, //48M/MCS5/
							0x0, //54M/MCS6/
							0x0,  //MCS7/
							0x0,//SU/ER_SU242 MCS0
							0x0,//SU/ER_SU242 MCS1
							0x0,//SU/ER_SU242 MCS2
							0x0,//SU MCS3
							0x0,//SU MCS4
							0x0,//SU MCS5
							0x0,//SU MCS6
							0x0,//SU MCS7
							0x0,//SU MCS8
							0x0,//SU MCS9
							0x0,//SU MCS10
							0x0,//SU MCS11
						};

s8 MCS_LUT_40M_delta_bw_Cronus[CRONUS_OFDM_INDEX_MAX] = {
							0x0,//1M/2M/
							0x0,//5.5M/11M/
							0x0, //6M/MCS0 /
							0x0, //9M/
							0x0, //12M/MCS1/
							0x0, //18M/MCS2/
							0x0, //24M/MCS3/
							0x0, //36M/MCS4/
							0x0, //48M/MCS5/
							0x0, //54M/MCS6/
							0x0,  //MCS7/
							0x0,//SU/ER_SU242 MCS0
							0x0,//SU/ER_SU242 MCS1
							0x0,//SU/ER_SU242 MCS2
							0x0,//SU MCS3
							0x0,//SU MCS4
							0x0,//SU MCS5
							0x0,//SU MCS6
							0x0,//SU MCS7
							0x0,//SU MCS8
							0x0,//SU MCS9
							0x0,//SU MCS10
							0x0,//SU MCS11
						};


const char *rate_name_Cronus[CRONUS_OFDM_INDEX_MAX] = {
"1M/2M",
"5.5M/11M",
"6M/MCS0",
"9M",
"12M/MCS1",
"18M/MCS2",
"24M/MCS3",
"36M/MCS4",
"48M/MCS5",
"54M/MCS6",
"MCS7",
"SU MCS0",
"SU MCS1",
"SU MCS2",
"SU MCS3",
"SU MCS4",
"SU MCS5",
"SU MCS6",
"SU MCS7",
"SU MCS8",
"SU MCS9",
"SU MCS10",
"SU MCS11",
};

#ifdef KXCOMTECH_OUTERPA_SW
//#define RFIP_MCS_LUT_BASE_ADDR	(0xACBE000)
s8 MCS_LUT_20M[OFDM_20M_INDEX_MAX] = {
0x0,
};
#else

#if MIFI_LOWPOWER
s8 MCS_LUT_20M[OFDM_20M_INDEX_MAX] = {
0x28,//1M/2M/
0x28,//5.5M/11M/
0x28, //6M/MCS0 /MCS32
0x28, //9M/
0x28, //12M/MCS1/
0x28, //18M/MCS2/
0x28, //24M/MCS3/
0x28, //36M/MCS4/
0x28, //48M/MCS5/
0x28, //54M/MCS6/
0x28,  //MCS7/
0x28,//VHT MCS0
0x28,//VHT MCS1
0x28,//VHT MCS2
0x28,//VHT MCS3
0x28,//VHT MCS4
0x28,//VHT MCS5
0x28,//VHT MCS6
0x28,//VHT MCS7
0x28,//VHT MCS8
0x28,//VHT MCS9
0x28,//SU/ER_SU242 MCS0
0x28,//SU/ER_SU242 MCS1
0x28,//SU/ER_SU242 MCS2
0x28,//SU MCS3
0x28,//SU MCS4
0x28,//SU MCS5
0x28,//SU MCS6
0x28,//SU MCS7
0x28,//SU MCS8
0x28,//SU MCS9
0x28,//SU MCS10
0x28,//SU MCS11
};

#else
//#define RFIP_MCS_LUT_BASE_ADDR	(0xACBE000)
s8 MCS_LUT_20M[OFDM_20M_INDEX_MAX] = {
0x54,//1M/2M/
0x54,//5.5M/11M/
0x54, //6M/MCS0 /MCS32
0x50, //9M/
0x4C, //12M/MCS1/
0x4C, //18M/MCS2/
0x4C, //24M/MCS3/
0x4C, //36M/MCS4/
0x4C, //48M/MCS5/
0x48, //54M/MCS6/
0x48,  //MCS7/
0x54,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x48,//VHT MCS7
0x44,//VHT MCS8
0x40,//VHT MCS9
0x54,//SU/ER_SU242 MCS0
0x4C,//SU/ER_SU242 MCS1
0x4C,//SU/ER_SU242 MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x48,//SU MCS7
0x44,//SU MCS8
0x40,//SU MCS9
0x40,//SU MCS10
0x40,//SU MCS11
};
#endif //MIFI_LOWPOWER
#endif //KXCOMTECH_OUTERPA_SW

s8 MCS_LUT_20M_delta_mode[OFDM_20M_INDEX_MAX] = {
0x0,//1M/2M
0x0,//5.5M/11M
0x0,//6M	MCS0/MCS32
0x0,//9M	——
0x0,//12M	MCS1
0x0,//18M	MCS2
0x0,//24M	MCS3
0x0,//36M	MCS4
0x0,//48M	MCS5
0x0,//54M	MCS6
0x0,//MCS7
0x0,//VHT_MCS0
0x0,//VHT_MCS1
0x0,//VHT_MCS2
0x0,//VHT_MCS3
0x0,//VHT_MCS4
0x0,//VHT_MCS5
0x0,//VHT_MCS6
0x0,//VHT_MCS7
0x0,//VHT_MCS8
0x0,//VHT_MCS9
0x0,//HE-SU_MCS0	MCS0
0x0,//HE-SU_MCS1	MCS1
0x0,//HE-SU_MCS2	MCS2
0x0,//HE-SU_MCS3
0x0,//HE-SU_MCS4
0x0,//HE-SU_MCS5
0x0,//HE-SU_MCS6
0x0,//HE-SU_MCS7
0x0,//HE-SU_MCS8
0x0,//HE-SU_MCS9
0x0,//HE-SU_MCS10
0x0,//HE-SU_MCS11
};

s8 MCS_LUT_20M_delta_bw[OFDM_20M_INDEX_MAX] = {
0x0,//1M/2M
0x0,//5.5M/11M
0x0,//6M	MCS0/MCS32
0x0,//9M	——
0x0,//12M	MCS1
0x0,//18M	MCS2
0x0,//24M	MCS3
0x0,//36M	MCS4
0x0,//48M	MCS5
0x0,//54M	MCS6
0x0,//MCS7
0x0,//VHT_MCS0
0x0,//VHT_MCS1
0x0,//VHT_MCS2
0x0,//VHT_MCS3
0x0,//VHT_MCS4
0x0,//VHT_MCS5
0x0,//VHT_MCS6
0x0,//VHT_MCS7
0x0,//VHT_MCS8
0x0,//VHT_MCS9
0x0,//HE-SU_MCS0	MCS0
0x0,//HE-SU_MCS1	MCS1
0x0,//HE-SU_MCS2	MCS2
0x0,//HE-SU_MCS3
0x0,//HE-SU_MCS4
0x0,//HE-SU_MCS5
0x0,//HE-SU_MCS6
0x0,//HE-SU_MCS7
0x0,//HE-SU_MCS8
0x0,//HE-SU_MCS9
0x0,//HE-SU_MCS10
0x0,//HE-SU_MCS11
};

s8 MCS_LUT_20M_delta_mode_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x0,//1M/2M/
0x0,//5.5M/11M/
0x0, //6M
0x0, //9M/
0x0, //12M
0x0, //18M
0x0, //24M
0x0, //36M
0x0, //48M
0x0, //54M
0x0,  //MCS0/MCS32
0x0,  //MCS1/
0x0,  //MCS2/
0x0,  //MCS3/
0x0,  //MCS4/
0x0,  //MCS5/
0x0,  //MCS6/
0x0,  //MCS7/
0x0,//VHT MCS0
0x0,//VHT MCS1
0x0,//VHT MCS2
0x0,//VHT MCS3
0x0,//VHT MCS4
0x0,//VHT MCS5
0x0,//VHT MCS6
0x0,//VHT MCS7
0x0,//VHT MCS8
0x0,//VHT MCS9
0x0,//SU MCS0
0x0,//SU MCS1
0x0,//SU MCS2
0x0,//SU MCS3
0x0,//SU MCS4
0x0,//SU MCS5
0x0,//SU MCS6
0x0,//SU MCS7
0x0,//SU MCS8
0x0,//SU MCS9
0x0,//SU MCS10
0x0,//SU MCS11
0x0,//ER_SU242 MCS0
0x0,//ER_SU242 MCS1
0x0,//ER_SU242 MCS2
};

s8 MCS_LUT_20M_delta_bw_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x0,//1M/2M/
0x0,//5.5M/11M/
0x0, //6M
0x0, //9M/
0x0, //12M
0x0, //18M
0x0, //24M
0x0, //36M
0x0, //48M
0x0, //54M
0x0,  //MCS0/MCS32
0x0,  //MCS1/
0x0,  //MCS2/
0x0,  //MCS3/
0x0,  //MCS4/
0x0,  //MCS5/
0x0,  //MCS6/
0x0,  //MCS7/
0x0,//VHT MCS0
0x0,//VHT MCS1
0x0,//VHT MCS2
0x0,//VHT MCS3
0x0,//VHT MCS4
0x0,//VHT MCS5
0x0,//VHT MCS6
0x0,//VHT MCS7
0x0,//VHT MCS8
0x0,//VHT MCS9
0x0,//SU MCS0
0x0,//SU MCS1
0x0,//SU MCS2
0x0,//SU MCS3
0x0,//SU MCS4
0x0,//SU MCS5
0x0,//SU MCS6
0x0,//SU MCS7
0x0,//SU MCS8
0x0,//SU MCS9
0x0,//SU MCS10
0x0,//SU MCS11
0x0,//ER_SU242 MCS0
0x0,//ER_SU242 MCS1
0x0,//ER_SU242 MCS2
};


#ifdef KXCOMTECH_OUTERPA_SW

#else

#if MIFI_LOWPOWER
s8 MCS_LUT_40M[OFDM_40M_INDEX_MAX] = {
0x28, //6M/MCS0 /MCS32
0x28, //9M/
0x28, //12M/MCS1/
0x28, //18M/MCS2/
0x28, //24M/MCS3/
0x28, //36M/MCS4/
0x28, //48M/MCS5/
0x28, //54M/MCS6/
0x28,  //MCS7/
0x28,//VHT MCS0
0x28,//VHT MCS1
0x28,//VHT MCS2
0x28,//VHT MCS3
0x28,//VHT MCS4
0x28,//VHT MCS5
0x28,//VHT MCS6
0x28,//VHT MCS7
0x28,//VHT MCS8
0x28,//VHT MCS9
0x28,//SU/ER_SU242 MCS0
0x28,//SU/ER_SU242 MCS1
0x28,//SU/ER_SU242 MCS2
0x28,//SU MCS3
0x28,//SU MCS4
0x28,//SU MCS5
0x28,//SU MCS6
0x28,//SU MCS7
0x28,//SU MCS8
0x28,//SU MCS9
0x28,//SU MCS10
0x28,//SU MCS11
};

#else
#if OCEANUS_DCDC_1V6

s8 MCS_LUT_40M[OFDM_40M_INDEX_MAX] = {
0x50, //6M/MCS0 /MCS32
0x50, //9M/
0x4C, //12M/MCS1/
0x4C, //18M/MCS2/
0x4C, //24M/MCS3/
0x4C, //36M/MCS4/
0x4C, //48M/MCS5/
0x48, //54M/MCS6/
0x44,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x44,//VHT MCS7
0x44,//VHT MCS8
0x3C,//VHT MCS9
0x50,//SU/ER_SU242 MCS0
0x4C,//SU/ER_SU242 MCS1
0x4C,//SU/ER_SU242 MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x44,//SU MCS7
0x44,//SU MCS8
0x3C,//SU MCS9
0x3C,//SU MCS10
0x3C,//SU MCS11
};
#else

s8 MCS_LUT_40M[OFDM_40M_INDEX_MAX] = {
0x50, //6M/MCS0 /MCS32
0x50, //9M/
0x4C, //12M/MCS1/
0x4C, //18M/MCS2/
0x4C, //24M/MCS3/
0x4C, //36M/MCS4/
0x4C, //48M/MCS5/
0x48, //54M/MCS6/
0x44,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x44,//VHT MCS7
0x44,//VHT MCS8
0x3C,//VHT MCS9
0x50,//SU/ER_SU242 MCS0
0x4C,//SU/ER_SU242 MCS1
0x4C,//SU/ER_SU242 MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x44,//SU MCS7
0x44,//SU MCS8
0x3C,//SU MCS9
0x3C,//SU MCS10
0x3C,//SU MCS11
};
#endif //OCEANUS_DCDC_1V6

#endif //MIFI_LOWPOWER

#endif //KXCOMTECH_OUTERPA_SW


s8 MCS_LUT_40M_delta_mode[OFDM_40M_INDEX_MAX] = {
0x0,//6M	MCS0/MCS32
0x0,//9M	——
0x0,//12M	MCS1
0x0,//18M	MCS2
0x0,//24M	MCS3
0x0,//36M	MCS4
0x0,//48M	MCS5
0x0,//54M	MCS6
0x0,//MCS7
0x0,//VHT_MCS0
0x0,//VHT_MCS1
0x0,//VHT_MCS2
0x0,//VHT_MCS3
0x0,//VHT_MCS4
0x0,//VHT_MCS5
0x0,//VHT_MCS6
0x0,//VHT_MCS7
0x0,//VHT_MCS8
0x0,//VHT_MCS9
0x0,//HE-SU_MCS0	MCS0
0x0,//HE-SU_MCS1	MCS1
0x0,//HE-SU_MCS2	MCS2
0x0,//HE-SU_MCS3
0x0,//HE-SU_MCS4
0x0,//HE-SU_MCS5
0x0,//HE-SU_MCS6
0x0,//HE-SU_MCS7
0x0,//HE-SU_MCS8
0x0,//HE-SU_MCS9
0x0,//HE-SU_MCS10
0x0,//HE-SU_MCS11
};

s8 MCS_LUT_40M_delta_bw[OFDM_40M_INDEX_MAX] = {
0x0,//6M	MCS0/MCS32
0x0,//9M	——
0x0,//12M	MCS1
0x0,//18M	MCS2
0x0,//24M	MCS3
0x0,//36M	MCS4
0x0,//48M	MCS5
0x0,//54M	MCS6
0x0,//MCS7
0x0,//VHT_MCS0
0x0,//VHT_MCS1
0x0,//VHT_MCS2
0x0,//VHT_MCS3
0x0,//VHT_MCS4
0x0,//VHT_MCS5
0x0,//VHT_MCS6
0x0,//VHT_MCS7
0x0,//VHT_MCS8
0x0,//VHT_MCS9
0x0,//HE-SU_MCS0	MCS0
0x0,//HE-SU_MCS1	MCS1
0x0,//HE-SU_MCS2	MCS2
0x0,//HE-SU_MCS3
0x0,//HE-SU_MCS4
0x0,//HE-SU_MCS5
0x0,//HE-SU_MCS6
0x0,//HE-SU_MCS7
0x0,//HE-SU_MCS8
0x0,//HE-SU_MCS9
0x0,//HE-SU_MCS10
0x0,//HE-SU_MCS11
};

s8 MCS_LUT_40M_delta_mode_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x0, //6M
0x0, //9M/
0x0, //12M
0x0, //18M
0x0, //24M
0x0, //36M
0x0, //48M
0x0, //54M
0x0,  //MCS0/MCS32
0x0,  //MCS1/
0x0,  //MCS2/
0x0,  //MCS3/
0x0,  //MCS4/
0x0,  //MCS5/
0x0,  //MCS6/
0x0,  //MCS7/
0x0,//VHT MCS0
0x0,//VHT MCS1
0x0,//VHT MCS2
0x0,//VHT MCS3
0x0,//VHT MCS4
0x0,//VHT MCS5
0x0,//VHT MCS6
0x0,//VHT MCS7
0x0,//VHT MCS8
0x0,//VHT MCS9
0x0,//SU MCS0
0x0,//SU MCS1
0x0,//SU MCS2
0x0,//SU MCS3
0x0,//SU MCS4
0x0,//SU MCS5
0x0,//SU MCS6
0x0,//SU MCS7
0x0,//SU MCS8
0x0,//SU MCS9
0x0,//SU MCS10
0x0,//SU MCS11
0x0,//ER_SU242 MCS0
0x0,//ER_SU242 MCS1
0x0,//ER_SU242 MCS2
};

s8 MCS_LUT_40M_delta_bw_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x0, //6M
0x0, //9M/
0x0, //12M
0x0, //18M
0x0, //24M
0x0, //36M
0x0, //48M
0x0, //54M
0x0,  //MCS0/MCS32
0x0,  //MCS1/
0x0,  //MCS2/
0x0,  //MCS3/
0x0,  //MCS4/
0x0,  //MCS5/
0x0,  //MCS6/
0x0,  //MCS7/
0x0,//VHT MCS0
0x0,//VHT MCS1
0x0,//VHT MCS2
0x0,//VHT MCS3
0x0,//VHT MCS4
0x0,//VHT MCS5
0x0,//VHT MCS6
0x0,//VHT MCS7
0x0,//VHT MCS8
0x0,//VHT MCS9
0x0,//SU MCS0
0x0,//SU MCS1
0x0,//SU MCS2
0x0,//SU MCS3
0x0,//SU MCS4
0x0,//SU MCS5
0x0,//SU MCS6
0x0,//SU MCS7
0x0,//SU MCS8
0x0,//SU MCS9
0x0,//SU MCS10
0x0,//SU MCS11
0x0,//ER_SU242 MCS0
0x0,//ER_SU242 MCS1
0x0,//ER_SU242 MCS2
};


#if OCEANUS_5G_ALL_RATE_USE_20UL
#if OCEANUS_DCDC_1V6
s8 MCS_LUT_20UL_OFDM_5G[OFDM_20M_INDEX_MAX] = {
0x00,//reserve
0x00,//reserve
0x50, //6M/MCS0 /MCS32
0x4C, //9M/
0x4C, //12M/MCS1/
0x48, //18M/MCS2/
0x48, //24M/MCS3/
0x44, //36M/MCS4/
0x42, //48M/MCS5/
0x3E, //54M/MCS6/
0x3C,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x48,//VHT MCS2
0x48,//VHT MCS3
0x44,//VHT MCS4
0x42,//VHT MCS5
0x3E,//VHT MCS6
0x3C,//VHT MCS7
0x38,//VHT MCS8
0x34,//VHT MCS9
0x50,//SU/ER_SU242 MCS0
0x4C,//SU/ER_SU242 MCS1
0x48,//SU/ER_SU242 MCS2
0x48,//SU MCS3
0x44,//SU MCS4
0x42,//SU MCS5
0x3E,//SU MCS6
0x3C,//SU MCS7
0x38,//SU MCS8
0x34,//SU MCS9
0x34,//SU MCS10
0x34,//SU MCS11
};

#else
s8 MCS_LUT_20UL_OFDM_5G[OFDM_20M_INDEX_MAX] = {
0x00,//reserve
0x00,//reserve
0x50, //6M/MCS0 /MCS32
0x4C, //9M/
0x4C, //12M/MCS1/
0x48, //18M/MCS2/
0x48, //24M/MCS3/
0x44, //36M/MCS4/
0x44, //48M/MCS5/
0x3E, //54M/MCS6/
0x3C,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x48,//VHT MCS2
0x48,//VHT MCS3
0x44,//VHT MCS4
0x44,//VHT MCS5
0x3E,//VHT MCS6
0x3C,//VHT MCS7
0x38,//VHT MCS8
0x34,//VHT MCS9
0x50,//SU/ER_SU242 MCS0
0x4C,//SU/ER_SU242 MCS1
0x48,//SU/ER_SU242 MCS2
0x48,//SU MCS3
0x44,//SU MCS4
0x44,//SU MCS5
0x3E,//SU MCS6
0x3C,//SU MCS7
0x38,//SU MCS8
0x34,//SU MCS9
0x34,//SU MCS10
0x34,//SU MCS11
};

#endif //OCEANUS_DCDC_1V6
#else
s8 MCS_LUT_20UL_OFDM_5G[OFDM_20M_INDEX_MAX] = {
0x00,//reserve
0x00,//reserve
0x4C, //6M/MCS0 /MCS32
0x44, //9M/
0x44, //12M/MCS1/
0x40, //18M/MCS2/
0x40, //24M/MCS3/
0x44, //36M/MCS4/
0x44, //48M/MCS5/
0x3E, //54M/MCS6/
0x3C,  //MCS7/
0x4C,//VHT MCS0
0x44,//VHT MCS1
0x40,//VHT MCS2
0x40,//VHT MCS3
0x44,//VHT MCS4
0x44,//VHT MCS5
0x3E,//VHT MCS6
0x3C,//VHT MCS7
0x38,//VHT MCS8
0x34,//VHT MCS9
0x4C,//SU/ER_SU242 MCS0
0x44,//SU/ER_SU242 MCS1
0x40,//SU/ER_SU242 MCS2
0x40,//SU MCS3
0x44,//SU MCS4
0x44,//SU MCS5
0x3E,//SU MCS6
0x3C,//SU MCS7
0x38,//SU MCS8
0x34,//SU MCS9
0x34,//SU MCS10
0x34,//SU MCS11
};

#endif //OCEANUS_5G_ALL_RATE_USE_20UL


s8 MCS_LUT_40M_OFDM_5G[OFDM_40M_INDEX_MAX] = {
0x4C, //6M/MCS0 /MCS32
0x44, //9M/
0x44, //12M/MCS1/
0x40, //18M/MCS2/
0x40, //24M/MCS3/
0x3C, //36M/MCS4/
0x3C, //48M/MCS5/
0x36, //54M/MCS6/
0x32,  //MCS7/
0x4C,//VHT MCS0
0x44,//VHT MCS1
0x40,//VHT MCS2
0x40,//VHT MCS3
0x3C,//VHT MCS4
0x3C,//VHT MCS5
0x36,//VHT MCS6
0x32,//VHT MCS7
0x2A,//VHT MCS8
0x1C,//VHT MCS9
0x4C,//SU/ER_SU242 MCS0
0x44,//SU/ER_SU242 MCS1
0x40,//SU/ER_SU242 MCS2
0x40,//SU MCS3
0x3C,//SU MCS4
0x3C,//SU MCS5
0x36,//SU MCS6
0x32,//SU MCS7
0x2A,//SU MCS8
0x1C,//SU MCS9
0x20,//SU MCS10
0x20,//SU MCS11
};

//---------------Oceanus lite -------------
#if MIFI_LOWPOWER
s8 MCS_LUT_20M_OFDM_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x28,//1M/2M/
0x28,//5.5M/11M/
0x28, //6M
0x28, //9M/
0x28, //12M
0x28, //18M
0x28, //24M
0x28, //36M
0x28, //48M
0x28, //54M
0x28,  //MCS0/MCS32
0x28,  //MCS1/
0x28,  //MCS2/
0x28,  //MCS3/
0x28,  //MCS4/
0x28,  //MCS5/
0x28,  //MCS6/
0x28,  //MCS7/
0x28,//VHT MCS0
0x28,//VHT MCS1
0x28,//VHT MCS2
0x28,//VHT MCS3
0x28,//VHT MCS4
0x28,//VHT MCS5
0x28,//VHT MCS6
0x28,//VHT MCS7
0x28,//VHT MCS8
0x28,//VHT MCS9
0x28,//SU MCS0
0x28,//SU MCS1
0x28,//SU MCS2
0x28,//SU MCS3
0x28,//SU MCS4
0x28,//SU MCS5
0x28,//SU MCS6
0x28,//SU MCS7
0x28,//SU MCS8
0x28,//SU MCS9
0x28,//SU MCS10
0x28,//SU MCS11
0x28,//ER_SU242 MCS0
0x28,//ER_SU242 MCS1
0x28,//ER_SU242 MCS2
};

s8 MCS_LUT_40M_OFDM_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x28, //6M
0x28, //9M/
0x28, //12M
0x28, //18M
0x28, //24M
0x28, //36M
0x28, //48M
0x28, //54M
0x28,  //MCS0/MCS32
0x28,  //MCS1/
0x28,  //MCS2/
0x28,  //MCS3/
0x28,  //MCS4/
0x28,  //MCS5/
0x28,  //MCS6/
0x28,  //MCS7/
0x28,//VHT MCS0
0x28,//VHT MCS1
0x28,//VHT MCS2
0x28,//VHT MCS3
0x28,//VHT MCS4
0x28,//VHT MCS5
0x28,//VHT MCS6
0x28,//VHT MCS7
0x28,//VHT MCS8
0x28,//VHT MCS9
0x28,//SU MCS0
0x28,//SU MCS1
0x28,//SU MCS2
0x28,//SU MCS3
0x28,//SU MCS4
0x28,//SU MCS5
0x28,//SU MCS6
0x28,//SU MCS7
0x28,//SU MCS8
0x28,//SU MCS9
0x28,//SU MCS10
0x28,//SU MCS11
0x28,//ER_SU242 MCS0
0x28,//ER_SU242 MCS1
0x28,//ER_SU242 MCS2
};

#else

s8 MCS_LUT_20M_OFDM_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x54,//1M/2M/
0x54,//5.5M/11M/
0x54, //6M
0x50, //9M/
0x4C, //12M
0x4C, //18M
0x4C, //24M
0x4C, //36M
0x4C, //48M
0x48, //54M
0x54,  //MCS0/MCS32
0x4C,  //MCS1/
0x4C,  //MCS2/
0x4C,  //MCS3/
0x4C,  //MCS4/
0x4C,  //MCS5/
0x48,  //MCS6/
0x48,  //MCS7/
0x54,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x48,//VHT MCS7
0x44,//VHT MCS8
0x40,//VHT MCS9
0x54,//SU MCS0
0x4C,//SU MCS1
0x4C,//SU MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x48,//SU MCS7
0x44,//SU MCS8
0x40,//SU MCS9
0x40,//SU MCS10
0x40,//SU MCS11
0x54,//ER_SU242 MCS0
0x4C,//ER_SU242 MCS1
0x4C,//ER_SU242 MCS2
};

#if OCEANUS_DCDC_1V6

s8 MCS_LUT_40M_OFDM_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x50, //6M
0x50, //9M/
0x4C, //12M
0x4C, //18M
0x4C, //24M
0x4C, //36M
0x4C, //48M
0x48, //54M
0x50,  //MCS0/MCS32
0x4C,  //MCS1/
0x4C,  //MCS2/
0x4C,  //MCS3/
0x4C,  //MCS4/
0x4C,  //MCS5/
0x44,  //MCS6/
0x44,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x44,//VHT MCS7
0x40,//VHT MCS8
0x3C,//VHT MCS9
0x50,//SU MCS0
0x4C,//SU MCS1
0x4C,//SU MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x44,//SU MCS7
0x40,//SU MCS8
0x3C,//SU MCS9
0x3C,//SU MCS10
0x3C,//SU MCS11
0x50,//ER_SU242 MCS0
0x4C,//ER_SU242 MCS1
0x4C,//ER_SU242 MCS2
};

#else

s8 MCS_LUT_40M_OFDM_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x50, //6M
0x50, //9M/
0x4C, //12M
0x4C, //18M
0x4C, //24M
0x4C, //36M
0x4C, //48M
0x48, //54M
0x50,  //MCS0/MCS32
0x4C,  //MCS1/
0x4C,  //MCS2/
0x4C,  //MCS3/
0x4C,  //MCS4/
0x4C,  //MCS5/
0x44,  //MCS6/
0x44,  //MCS7/
0x50,//VHT MCS0
0x4C,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x4C,//VHT MCS4
0x4C,//VHT MCS5
0x48,//VHT MCS6
0x44,//VHT MCS7
0x40,//VHT MCS8
0x3C,//VHT MCS9
0x50,//SU MCS0
0x4C,//SU MCS1
0x4C,//SU MCS2
0x4C,//SU MCS3
0x4C,//SU MCS4
0x4C,//SU MCS5
0x48,//SU MCS6
0x44,//SU MCS7
0x40,//SU MCS8
0x3C,//SU MCS9
0x3C,//SU MCS10
0x3C,//SU MCS11
0x50,//ER_SU242 MCS0
0x4C,//ER_SU242 MCS1
0x4C,//ER_SU242 MCS2
};

#endif //#if OCEANUS_DCDC_1V6

#endif //#if MIFI_LOWPOWER


//20U/L for iwpriv
#if OCEANUS_DCDC_1V6

s8 MCS_LUT_20UL_OFDM_5G_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x00,//reserve
0x00,//reserve
0x54, //6M
0x50, //9M/
0x50, //12M
0x4C, //18M
0x4C, //24M
0x48, //36M
0x48, //48M
0x44, //54M
0x54,  //MCS0/MCS32
0x50,  //MCS1/
0x4C,  //MCS2/
0x4C,  //MCS3/
0x48,  //MCS4/
0x48,  //MCS5/
0x44,  //MCS6/
0x44,  //MCS7/
0x54,//VHT MCS0
0x50,//VHT MCS1
0x4C,//VHT MCS2
0x4C,//VHT MCS3
0x48,//VHT MCS4
0x48,//VHT MCS5
0x44,//VHT MCS6
0x44,//VHT MCS7
0x3C,//VHT MCS8
0x3C,//VHT MCS9
0x54,//SU MCS0
0x50,//SU MCS1
0x4C,//SU MCS2
0x4C,//SU MCS3
0x48,//SU MCS4
0x48,//SU MCS5
0x44,//SU MCS6
0x44,//SU MCS7
0x3C,//SU MCS8
0x3C,//SU MCS9
0x38,//SU MCS10
0x38,//SU MCS11
0x54,//ER_SU242 MCS0
0x50,//ER_SU242 MCS1
0x4C,//ER_SU242 MCS2
};

#else

s8 MCS_LUT_20UL_OFDM_5G_NEW[OFDM_20M_INDEX_MAX_NEW] = {
0x00,//reserve
0x00,//reserve
0x50, //6M
0x4C, //9M/
0x48, //12M
0x48, //18M
0x48, //24M
0x48, //36M
0x48, //48M
0x44, //54M
0x50,  //MCS0/MCS32
0x48,  //MCS1/
0x48,  //MCS2/
0x48,  //MCS3/
0x48,  //MCS4/
0x48,  //MCS5/
0x44,  //MCS6/
0x40,  //MCS7/
0x50,//VHT MCS0
0x48,//VHT MCS1
0x48,//VHT MCS2
0x48,//VHT MCS3
0x48,//VHT MCS4
0x48,//VHT MCS5
0x44,//VHT MCS6
0x40,//VHT MCS7
0x38,//VHT MCS8
0x34,//VHT MCS9
0x50,//SU MCS0
0x48,//SU MCS1
0x48,//SU MCS2
0x48,//SU MCS3
0x48,//SU MCS4
0x48,//SU MCS5
0x44,//SU MCS6
0x40,//SU MCS7
0x38,//SU MCS8
0x34,//SU MCS9
0x34,//SU MCS10
0x34,//SU MCS11
0x50,//ER_SU242 MCS0
0x48,//ER_SU242 MCS1
0x48,//ER_SU242 MCS2
};

#endif //OCEANUS_DCDC_1V6

s8 MCS_LUT_40M_OFDM_5G_NEW[OFDM_40M_INDEX_MAX_NEW] = {
0x4C, //6M
0x4C, //9M/
0x48, //12M
0x48, //18M
0x48, //24M
0x48, //36M
0x48, //48M
0x44, //54M
0x4C,  //MCS0/MCS32
0x48,  //MCS1/
0x48,  //MCS2/
0x48,  //MCS3/
0x48,  //MCS4/
0x48,  //MCS5/
0x44,  //MCS6/
0x3C,  //MCS7/
0x4C,//VHT MCS0
0x48,//VHT MCS1
0x48,//VHT MCS2
0x48,//VHT MCS3
0x48,//VHT MCS4
0x48,//VHT MCS5
0x44,//VHT MCS6
0x3C,//VHT MCS7
0x38,//VHT MCS8
0x34,//VHT MCS9
0x4C,//SU MCS0
0x48,//SU MCS1
0x48,//SU MCS2
0x48,//SU MCS3
0x48,//SU MCS4
0x48,//SU MCS5
0x44,//SU MCS6
0x3C,//SU MCS7
0x38,//SU MCS8
0x34,//SU MCS9
0x34,//SU MCS10
0x34,//SU MCS11
0x4C,//ER_SU242 MCS0
0x48,//ER_SU242 MCS1
0x48,//ER_SU242 MCS2
};


//----------------------------


const char *rate_name[OFDM_20M_INDEX_MAX] = {
"1M/2M",
"5.5M/11M",
"6M/MCS0/MCS32",
"9M",
"12M/MCS1",
"18M/MCS2",
"24M/MCS3",
"36M/MCS4",
"48M/MCS5",
"54M/MCS6",
"MCS7",
"VHT_MCS0",
"VHT_MCS1",
"VHT_MCS2",
"VHT_MCS3",
"VHT_MCS4",
"VHT_MCS5",
"VHT_MCS6",
"VHT_MCS7",
"VHT_MCS8",
"VHT_MCS9",
"HE-SU_MCS0/ER_SU242_MCS0",
"HE-SU_MCS1/ER_SU242_MCS1",
"HE-SU_MCS2/ER_SU242_MCS2",
"HE-SU_MCS3",
"HE-SU_MCS4",
"HE-SU_MCS5",
"HE-SU_MCS6",
"HE-SU_MCS7",
"HE-SU_MCS8",
"HE-SU_MCS9",
"HE-SU_MCS10",
"HE-SU_MCS11",
};

const char *rate_name_NEW[OFDM_20M_INDEX_MAX_NEW] = {
"1M/2M",
"5.5M/11M",
"6M",
"9M",
"12M",
"18M",
"24M",
"36M",
"48M",
"54M",
"MCS0",
"MCS1",
"MCS2",
"MCS3",
"MCS4",
"MCS5",
"MCS6",
"MCS7",
"VHT_MCS0",
"VHT_MCS1",
"VHT_MCS2",
"VHT_MCS3",
"VHT_MCS4",
"VHT_MCS5",
"VHT_MCS6",
"VHT_MCS7",
"VHT_MCS8",
"VHT_MCS9",
"HE-SU_MCS0",
"HE-SU_MCS1",
"HE-SU_MCS2",
"HE-SU_MCS3",
"HE-SU_MCS4",
"HE-SU_MCS5",
"HE-SU_MCS6",
"HE-SU_MCS7",
"HE-SU_MCS8",
"HE-SU_MCS9",
"HE-SU_MCS10",
"HE-SU_MCS11",
"ER_SU242_MCS0",
"ER_SU242_MCS1",
"ER_SU242_MCS2",
};


#define RX_STATUS_OFMD_MPDU_ADDR		(0xACD0124)
#define RX_STATUS_OFMD_PSDU_TOTAL_ADDR	(0xACD002C)
#define RX_STATUS_OFMD_PSDU_ERROR_ADDR	(0xACD0024)
#define RX_STATUS_DSSS_PSDU_TOTAL_ADDR	(0xACD012C)
#define RX_STATUS_DSSS_PSDU_ERROR_ADDR	(0xACD0130)

u16 Rf_Channel_Table[]=
{
	2412 ,//ch1
	2417 ,//ch2
	2422 ,//ch3
	2427 ,//ch4
	2432 ,//ch5
	2437 ,//ch6
	2442 ,//ch7
	2447 ,//ch8
	2452 ,//ch9
	2457 ,//ch10
	2462 ,//ch11
	2467 ,//ch12
	2472 ,//ch13
	2484  //ch14
};

u16 force_digital_gain_table[] = {
	0x23 ,//-5.00
	0x25 ,//-4.75
	0x26 ,//-4.50
	0x27 ,//-4.25
	0x28 ,//-4.00
	0x29 ,//-3.75
	0x2a ,//-3.50
	0x2c ,//-3.25
	0x2d ,//-3.00
	0x2e ,//-2.75
	0x2f ,//-2.50
	0x31 ,//-2.25
	0x32 ,//-2.00
	0x34 ,//-1.75
	0x35 ,//-1.50
	0x37 ,//-1.25
	0x39 ,//-1.00
	0x3a ,//-0.75
	0x3c ,//-0.50
	0x3e ,//-0.25
	0x40 ,//0.00
	0x41 ,//0.25
	0x43 ,//0.50
	0x45 ,//0.75
	0x47 ,//1.00
	0x49 ,//1.25
	0x4c ,//1.50
	0x4e ,//1.75
	0x50 ,//2.00
	0x52 ,//2.25
	0x55 ,//2.50
	0x57 ,//2.75
	0x5a ,//3.00
	0x5d ,//3.25
	0x5f ,//3.50
	0x62 ,//3.75
	0x65 ,//4.00
	0x68 ,//4.25
	0x6b ,//4.50
	0x6e ,//4.75
	0x71 ,//5.00
	0x75 ,//5.25
	0x78 ,//5.50
	0x7c ,//5.75
	0x7f ,//6.00
	0x83 ,//6.25
	0x87 ,//6.50
	0x8b ,//6.75
	0x8f ,//7.00
	0x93 ,//7.25
	0x97 ,//7.50
	0x9c ,//7.75
	0xa0 ,//8.00
	0xa5 ,//8.25
	0xaa ,//8.50
	0xaf ,//8.75
	0xb4 ,//9.00
	0xb9 ,//9.25
	0xbf ,//9.50
	0xc4 ,//9.75
	0xca ,//10.00
	0xd0 ,//10.25
	0xd6 ,//10.50
	0xdc ,//10.75
	0xe3 ,//11.00
	0xe9 ,//11.25
	0xf0 ,//11.50
	0xf7 ,//11.75
	0xfe ,//12.00
	0x106,//12.25
	0x10d,//12.50
	0x115,//12.75
	0x11d,//13.00
	0x126,//13.25
	0x12e,//13.50
	0x137,//13.75
	0x140,//14.00
	0x14a,//14.25
	0x153,//14.50
	0x15d,//14.75
	0x167,//15.00
	0x172,//15.25
	0x17d,//15.50
	0x188,//15.75
	0x193,//16.00
	0x19f,//16.25
	0x1ab,//16.50
	0x1b8,//16.75
	0x1c5,//17.00
	0x1d2,//17.25
	0x1df,//17.50
	0x1ed,//17.75
};


typedef struct
{
    unsigned int Addr;
    unsigned int Val;
    unsigned int Msb;
    unsigned int Lsb;
}RegSetting_t;
static RegSetting_t NTPCOMPRegsBW40M[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA2000, 0xA6, 7, 0},
    {0x0ACA2004, 0xA6, 7, 0},
    {0x0ACA2008, 0x9A, 7, 0},
    {0x0ACA200C, 0x78, 7, 0},
    {0x0ACA2010, 0x65, 7, 0},
    {0x0ACA2014, 0x59, 7, 0},
    {0x0ACA2018, 0x53, 7, 0},
    {0x0ACA201C, 0x4F, 7, 0},
    {0x0ACA2020, 0x4E, 7, 0},
    {0x0ACA2024, 0x4D, 7, 0},
    {0x0ACA2028, 0x4D, 7, 0},
    {0x0ACA202C, 0x4C, 7, 0},
    {0x0ACA2030, 0x4A, 7, 0},
    {0x0ACA2034, 0x48, 7, 0},
    {0x0ACA2038, 0x45, 7, 0},
    {0x0ACA203C, 0x43, 7, 0},
    {0x0ACA2040, 0x41, 7, 0},
    {0x0ACA2044, 0x40, 7, 0},
    {0x0ACA2048, 0x3F, 7, 0},
    {0x0ACA204C, 0x3E, 7, 0},
    {0x0ACA2050, 0x3D, 7, 0},
    {0x0ACA2054, 0x3C, 7, 0},
    {0x0ACA2058, 0x3B, 7, 0},
    {0x0ACA205C, 0x39, 7, 0},
    {0x0ACA2060, 0x38, 7, 0},
    {0x0ACA2064, 0x37, 7, 0},
    {0x0ACA2068, 0x35, 7, 0},
    {0x0ACA206C, 0x35, 7, 0},
    {0x0ACA2070, 0x34, 7, 0},
    {0x0ACA2074, 0x34, 7, 0},
    {0x0ACA2078, 0x34, 7, 0},
    {0x0ACA207C, 0x33, 7, 0},
    {0x0ACA2080, 0x32, 7, 0},
    {0x0ACA2084, 0x31, 7, 0},
    {0x0ACA2088, 0x31, 7, 0},
    {0x0ACA208C, 0x30, 7, 0},
    {0x0ACA2090, 0x30, 7, 0},
    {0x0ACA2094, 0x30, 7, 0},
    {0x0ACA2098, 0x30, 7, 0},
    {0x0ACA209C, 0x30, 7, 0},
    {0x0ACA20A0, 0x2F, 7, 0},
    {0x0ACA20A4, 0x2F, 7, 0},
    {0x0ACA20A8, 0x2F, 7, 0},
    {0x0ACA20AC, 0x2F, 7, 0},
    {0x0ACA20B0, 0x2F, 7, 0},
    {0x0ACA20B4, 0x2F, 7, 0},
    {0x0ACA20B8, 0x2F, 7, 0},
    {0x0ACA20BC, 0x2F, 7, 0},
    {0x0ACA20C0, 0x30, 7, 0},
    {0x0ACA20C4, 0x30, 7, 0},
    {0x0ACA20C8, 0x30, 7, 0},
    {0x0ACA20CC, 0x30, 7, 0},
    {0x0ACA20D0, 0x30, 7, 0},
    {0x0ACA20D4, 0x30, 7, 0},
    {0x0ACA20D8, 0x31, 7, 0},
    {0x0ACA20DC, 0x31, 7, 0},
    {0x0ACA20E0, 0x31, 7, 0},
    {0x0ACA20E4, 0x32, 7, 0},
    {0x0ACA20E8, 0x32, 7, 0},
    {0x0ACA20EC, 0x32, 7, 0},
    {0x0ACA20F0, 0x32, 7, 0},
    {0x0ACA20F4, 0x32, 7, 0},
    {0x0ACA20F8, 0x32, 7, 0},
    {0x0ACA20FC, 0x32, 7, 0},
    {0x0ACA2100, 0x32, 7, 0},
    {0x0ACA2104, 0x32, 7, 0},
    {0x0ACA2108, 0x32, 7, 0},
    {0x0ACA210C, 0x32, 7, 0},
    {0x0ACA2110, 0x32, 7, 0},
    {0x0ACA2114, 0x32, 7, 0},
    {0x0ACA2118, 0x31, 7, 0},
    {0x0ACA211C, 0x31, 7, 0},
    {0x0ACA2120, 0x31, 7, 0},
    {0x0ACA2124, 0x30, 7, 0},
    {0x0ACA2128, 0x30, 7, 0},
    {0x0ACA212C, 0x30, 7, 0},
    {0x0ACA2130, 0x30, 7, 0},
    {0x0ACA2134, 0x30, 7, 0},
    {0x0ACA2138, 0x30, 7, 0},
    {0x0ACA213C, 0x2F, 7, 0},
    {0x0ACA2140, 0x2F, 7, 0},
    {0x0ACA2144, 0x2F, 7, 0},
    {0x0ACA2148, 0x2F, 7, 0},
    {0x0ACA214C, 0x2F, 7, 0},
    {0x0ACA2150, 0x2F, 7, 0},
    {0x0ACA2154, 0x2F, 7, 0},
    {0x0ACA2158, 0x2F, 7, 0},
    {0x0ACA215C, 0x30, 7, 0},
    {0x0ACA2160, 0x30, 7, 0},
    {0x0ACA2164, 0x30, 7, 0},
    {0x0ACA2168, 0x30, 7, 0},
    {0x0ACA216C, 0x30, 7, 0},
    {0x0ACA2170, 0x31, 7, 0},
    {0x0ACA2174, 0x31, 7, 0},
    {0x0ACA2178, 0x32, 7, 0},
    {0x0ACA217C, 0x33, 7, 0},
    {0x0ACA2180, 0x34, 7, 0},
    {0x0ACA2184, 0x34, 7, 0},
    {0x0ACA2188, 0x34, 7, 0},
    {0x0ACA218C, 0x35, 7, 0},
    {0x0ACA2190, 0x35, 7, 0},
    {0x0ACA2194, 0x37, 7, 0},
    {0x0ACA2198, 0x38, 7, 0},
    {0x0ACA219C, 0x39, 7, 0},
    {0x0ACA21A0, 0x3B, 7, 0},
    {0x0ACA21A4, 0x3C, 7, 0},
    {0x0ACA21A8, 0x3D, 7, 0},
    {0x0ACA21AC, 0x3E, 7, 0},
    {0x0ACA21B0, 0x3F, 7, 0},
    {0x0ACA21B4, 0x40, 7, 0},
    {0x0ACA21B8, 0x41, 7, 0},
    {0x0ACA21BC, 0x43, 7, 0},
    {0x0ACA21C0, 0x45, 7, 0},
    {0x0ACA21C4, 0x48, 7, 0},
    {0x0ACA21C8, 0x4A, 7, 0},
    {0x0ACA21CC, 0x4C, 7, 0},
    {0x0ACA21D0, 0x4D, 7, 0},
    {0x0ACA21D4, 0x4D, 7, 0},
    {0x0ACA21D8, 0x4E, 7, 0},
    {0x0ACA21DC, 0x4F, 7, 0},
    {0x0ACA21E0, 0x53, 7, 0},
    {0x0ACA21E4, 0x59, 7, 0},
    {0x0ACA21E8, 0x65, 7, 0},
    {0x0ACA21EC, 0x78, 7, 0},
    {0x0ACA21F0, 0x9A, 7, 0},
    {0x0ACA21F4, 0xA6, 7, 0},
    {0x0ACA21F8, 0xA6, 7, 0},
};

#define NTP_COMP_REG_BW40_NUM sizeof(NTPCOMPRegsBW40M)/sizeof(NTPCOMPRegsBW40M[0])

static RegSetting_t NTPCOMPRegsBW20M[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

   	{0x0ACA21FC, 0x96, 7, 0},
    {0x0ACA2200, 0x93, 7, 0},
    {0x0ACA2204, 0x94, 7, 0},
    {0x0ACA2208, 0x8D, 7, 0},
    {0x0ACA220C, 0x8F, 7, 0},
    {0x0ACA2210, 0x8C, 7, 0},
    {0x0ACA2214, 0x87, 7, 0},
    {0x0ACA2218, 0x89, 7, 0},
    {0x0ACA221C, 0x86, 7, 0},
    {0x0ACA2220, 0x81, 7, 0},
    {0x0ACA2224, 0x87, 7, 0},
    {0x0ACA2228, 0x80, 7, 0},
    {0x0ACA222C, 0x7F, 7, 0},
    {0x0ACA2230, 0x82, 7, 0},
    {0x0ACA2234, 0x82, 7, 0},
    {0x0ACA2238, 0x7F, 7, 0},
    {0x0ACA223C, 0x7E, 7, 0},
    {0x0ACA2240, 0x81, 7, 0},
    {0x0ACA2244, 0x7D, 7, 0},
    {0x0ACA2248, 0x7E, 7, 0},
    {0x0ACA224C, 0x7F, 7, 0},
    {0x0ACA2250, 0x7E, 7, 0},
    {0x0ACA2254, 0x82, 7, 0},
    {0x0ACA2258, 0x81, 7, 0},
    {0x0ACA225C, 0x81, 7, 0},
    {0x0ACA2260, 0x7F, 7, 0},
    {0x0ACA2264, 0x7F, 7, 0},
    {0x0ACA2268, 0x81, 7, 0},
    {0x0ACA226C, 0x83, 7, 0},
    {0x0ACA2270, 0x82, 7, 0},
    {0x0ACA2274, 0x7D, 7, 0},
    {0x0ACA2278, 0x81, 7, 0},
    {0x0ACA227C, 0x85, 7, 0},
    {0x0ACA2280, 0x80, 7, 0},
    {0x0ACA2284, 0x84, 7, 0},
    {0x0ACA2288, 0x82, 7, 0},
    {0x0ACA228C, 0x81, 7, 0},
    {0x0ACA2290, 0x7E, 7, 0},
    {0x0ACA2294, 0x82, 7, 0},
    {0x0ACA2298, 0x7F, 7, 0},
    {0x0ACA229C, 0x7C, 7, 0},
    {0x0ACA22A0, 0x82, 7, 0},
    {0x0ACA22A4, 0x82, 7, 0},
    {0x0ACA22A8, 0x7F, 7, 0},
    {0x0ACA22AC, 0x80, 7, 0},
    {0x0ACA22B0, 0x80, 7, 0},
    {0x0ACA22B4, 0x81, 7, 0},
    {0x0ACA22B8, 0x80, 7, 0},
    {0x0ACA22BC, 0x80, 7, 0},
    {0x0ACA22C0, 0x82, 7, 0},
    {0x0ACA22C4, 0x85, 7, 0},
    {0x0ACA22C8, 0x82, 7, 0},
    {0x0ACA22CC, 0x83, 7, 0},
    {0x0ACA22D0, 0x86, 7, 0},
    {0x0ACA22D4, 0x82, 7, 0},
    {0x0ACA22D8, 0x8A, 7, 0},
    {0x0ACA22DC, 0x89, 7, 0},
    {0x0ACA22E0, 0x84, 7, 0},
    {0x0ACA22E4, 0x8D, 7, 0},
    {0x0ACA22E8, 0x8F, 7, 0},
    {0x0ACA22EC, 0x8C, 7, 0},
    {0x0ACA22F0, 0x92, 7, 0},
    {0x0ACA22F4, 0x9A, 7, 0},

};
//spectrum arc:attenuate 3dB at 8M
static RegSetting_t NTPCOMPRegsBW20M_arc8M[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

   	{0x0ACA21FC, 0x5B, 7, 0},
    {0x0ACA2200, 0x5D, 7, 0},
    {0x0ACA2204, 0x60, 7, 0},
    {0x0ACA2208, 0x62, 7, 0},
    {0x0ACA220C, 0x64, 7, 0},
    {0x0ACA2210, 0x66, 7, 0},
    {0x0ACA2214, 0x68, 7, 0},
    {0x0ACA2218, 0x6B, 7, 0},
    {0x0ACA221C, 0x6D, 7, 0},
    {0x0ACA2220, 0x6F, 7, 0},
    {0x0ACA2224, 0x72, 7, 0},
    {0x0ACA2228, 0x75, 7, 0},
    {0x0ACA222C, 0x77, 7, 0},
    {0x0ACA2230, 0x79, 7, 0},
    {0x0ACA2234, 0x7C, 7, 0},
    {0x0ACA2238, 0x7F, 7, 0},
    {0x0ACA223C, 0x81, 7, 0},
    {0x0ACA2240, 0x84, 7, 0},
    {0x0ACA2244, 0x86, 7, 0},
    {0x0ACA2248, 0x89, 7, 0},
    {0x0ACA224C, 0x8B, 7, 0},
    {0x0ACA2250, 0x8D, 7, 0},
    {0x0ACA2254, 0x90, 7, 0},
    {0x0ACA2258, 0x91, 7, 0},
    {0x0ACA225C, 0x93, 7, 0},
    {0x0ACA2260, 0x95, 7, 0},
    {0x0ACA2264, 0x96, 7, 0},
    {0x0ACA2268, 0x98, 7, 0},
    {0x0ACA226C, 0x98, 7, 0},
    {0x0ACA2270, 0x99, 7, 0},
    {0x0ACA2274, 0x99, 7, 0},
    {0x0ACA2278, 0x9A, 7, 0},
    {0x0ACA227C, 0x99, 7, 0},
    {0x0ACA2280, 0x9A, 7, 0},
    {0x0ACA2284, 0x98, 7, 0},
    {0x0ACA2288, 0x98, 7, 0},
    {0x0ACA228C, 0x97, 7, 0},
    {0x0ACA2290, 0x95, 7, 0},
    {0x0ACA2294, 0x94, 7, 0},
    {0x0ACA2298, 0x92, 7, 0},
    {0x0ACA229C, 0x90, 7, 0},
    {0x0ACA22A0, 0x8E, 7, 0},
    {0x0ACA22A4, 0x8B, 7, 0},
    {0x0ACA22A8, 0x89, 7, 0},
    {0x0ACA22AC, 0x87, 7, 0},
    {0x0ACA22B0, 0x84, 7, 0},
    {0x0ACA22B4, 0x82, 7, 0},
    {0x0ACA22B8, 0x7F, 7, 0},
    {0x0ACA22BC, 0x7D, 7, 0},
    {0x0ACA22C0, 0x7A, 7, 0},
    {0x0ACA22C4, 0x77, 7, 0},
    {0x0ACA22C8, 0x75, 7, 0},
    {0x0ACA22CC, 0x73, 7, 0},
    {0x0ACA22D0, 0x70, 7, 0},
    {0x0ACA22D4, 0x6D, 7, 0},
    {0x0ACA22D8, 0x6B, 7, 0},
    {0x0ACA22DC, 0x69, 7, 0},
    {0x0ACA22E0, 0x67, 7, 0},
    {0x0ACA22E4, 0x65, 7, 0},
    {0x0ACA22E8, 0x62, 7, 0},
    {0x0ACA22EC, 0x61, 7, 0},
    {0x0ACA22F0, 0x5E, 7, 0},
    {0x0ACA22F4, 0x5C, 7, 0},

};

//spectrum arc:attenuate 3dB at 9M
static RegSetting_t NTPCOMPRegsBW20M_arc9M[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

   	{0x0ACA21FC, 0x66, 7, 0},
    {0x0ACA2200, 0x67, 7, 0},
    {0x0ACA2204, 0x69, 7, 0},
    {0x0ACA2208, 0x6A, 7, 0},
    {0x0ACA220C, 0x6C, 7, 0},
    {0x0ACA2210, 0x6E, 7, 0},
    {0x0ACA2214, 0x70, 7, 0},
    {0x0ACA2218, 0x72, 7, 0},
    {0x0ACA221C, 0x74, 7, 0},
    {0x0ACA2220, 0x75, 7, 0},
    {0x0ACA2224, 0x78, 7, 0},
    {0x0ACA2228, 0x7A, 7, 0},
    {0x0ACA222C, 0x7C, 7, 0},
    {0x0ACA2230, 0x7E, 7, 0},
    {0x0ACA2234, 0x80, 7, 0},
    {0x0ACA2238, 0x83, 7, 0},
    {0x0ACA223C, 0x85, 7, 0},
    {0x0ACA2240, 0x87, 7, 0},
    {0x0ACA2244, 0x89, 7, 0},
    {0x0ACA2248, 0x8B, 7, 0},
    {0x0ACA224C, 0x8D, 7, 0},
    {0x0ACA2250, 0x8F, 7, 0},
    {0x0ACA2254, 0x91, 7, 0},
    {0x0ACA2258, 0x92, 7, 0},
    {0x0ACA225C, 0x94, 7, 0},
    {0x0ACA2260, 0x95, 7, 0},
    {0x0ACA2264, 0x97, 7, 0},
    {0x0ACA2268, 0x98, 7, 0},
    {0x0ACA226C, 0x99, 7, 0},
    {0x0ACA2270, 0x99, 7, 0},
    {0x0ACA2274, 0x99, 7, 0},
    {0x0ACA2278, 0x9A, 7, 0},
    {0x0ACA227C, 0x99, 7, 0},
    {0x0ACA2280, 0x9A, 7, 0},
    {0x0ACA2284, 0x98, 7, 0},
    {0x0ACA2288, 0x98, 7, 0},
    {0x0ACA228C, 0x97, 7, 0},
    {0x0ACA2290, 0x96, 7, 0},
    {0x0ACA2294, 0x94, 7, 0},
    {0x0ACA2298, 0x93, 7, 0},
    {0x0ACA229C, 0x91, 7, 0},
    {0x0ACA22A0, 0x8F, 7, 0},
    {0x0ACA22A4, 0x8D, 7, 0},
    {0x0ACA22A8, 0x8B, 7, 0},
    {0x0ACA22AC, 0x89, 7, 0},
    {0x0ACA22B0, 0x87, 7, 0},
    {0x0ACA22B4, 0x85, 7, 0},
    {0x0ACA22B8, 0x83, 7, 0},
    {0x0ACA22BC, 0x81, 7, 0},
    {0x0ACA22C0, 0x7E, 7, 0},
    {0x0ACA22C4, 0x7C, 7, 0},
    {0x0ACA22C8, 0x7A, 7, 0},
    {0x0ACA22CC, 0x78, 7, 0},
    {0x0ACA22D0, 0x76, 7, 0},
    {0x0ACA22D4, 0x74, 7, 0},
    {0x0ACA22D8, 0x72, 7, 0},
    {0x0ACA22DC, 0x71, 7, 0},
    {0x0ACA22E0, 0x6F, 7, 0},
    {0x0ACA22E4, 0x6D, 7, 0},
    {0x0ACA22E8, 0x6B, 7, 0},
    {0x0ACA22EC, 0x6A, 7, 0},
    {0x0ACA22F0, 0x68, 7, 0},
    {0x0ACA22F4, 0x66, 7, 0},

};
#if 0
//spectrum straight line:attenuate 3dB at 10M
static RegSetting_t NTPCOMPRegsBW20M_straightLine10M[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

   	{0x0ACA21FC, 0x6D, 7, 0},
    {0x0ACA2200, 0x6D, 7, 0},
    {0x0ACA2204, 0x6E, 7, 0},
    {0x0ACA2208, 0x6E, 7, 0},
    {0x0ACA220C, 0x6E, 7, 0},
    {0x0ACA2210, 0x6F, 7, 0},
    {0x0ACA2214, 0x6F, 7, 0},
    {0x0ACA2218, 0x70, 7, 0},
    {0x0ACA221C, 0x71, 7, 0},
    {0x0ACA2220, 0x72, 7, 0},
    {0x0ACA2224, 0x73, 7, 0},
    {0x0ACA2228, 0x75, 7, 0},
    {0x0ACA222C, 0x76, 7, 0},
    {0x0ACA2230, 0x77, 7, 0},
    {0x0ACA2234, 0x79, 7, 0},
    {0x0ACA2238, 0x7B, 7, 0},
    {0x0ACA223C, 0x7D, 7, 0},
    {0x0ACA2240, 0x7E, 7, 0},
    {0x0ACA2244, 0x80, 7, 0},
    {0x0ACA2248, 0x83, 7, 0},
    {0x0ACA224C, 0x85, 7, 0},
    {0x0ACA2250, 0x86, 7, 0},
    {0x0ACA2254, 0x89, 7, 0},
    {0x0ACA2258, 0x8B, 7, 0},
    {0x0ACA225C, 0x8D, 7, 0},
    {0x0ACA2260, 0x8F, 7, 0},
    {0x0ACA2264, 0x91, 7, 0},
    {0x0ACA2268, 0x93, 7, 0},
    {0x0ACA226C, 0x95, 7, 0},
    {0x0ACA2270, 0x97, 7, 0},
    {0x0ACA2274, 0x98, 7, 0},
    {0x0ACA2278, 0x9A, 7, 0},
    {0x0ACA227C, 0x98, 7, 0},
    {0x0ACA2280, 0x97, 7, 0},
    {0x0ACA2284, 0x94, 7, 0},
    {0x0ACA2288, 0x93, 7, 0},
    {0x0ACA228C, 0x91, 7, 0},
    {0x0ACA2290, 0x8E, 7, 0},
    {0x0ACA2294, 0x8C, 7, 0},
    {0x0ACA2298, 0x8A, 7, 0},
    {0x0ACA229C, 0x88, 7, 0},
    {0x0ACA22A0, 0x86, 7, 0},
    {0x0ACA22A4, 0x84, 7, 0},
    {0x0ACA22A8, 0x82, 7, 0},
    {0x0ACA22AC, 0x80, 7, 0},
    {0x0ACA22B0, 0x7E, 7, 0},
    {0x0ACA22B4, 0x7D, 7, 0},
    {0x0ACA22B8, 0x7B, 7, 0},
    {0x0ACA22BC, 0x79, 7, 0},
    {0x0ACA22C0, 0x77, 7, 0},
    {0x0ACA22C4, 0x76, 7, 0},
    {0x0ACA22C8, 0x75, 7, 0},
    {0x0ACA22CC, 0x73, 7, 0},
    {0x0ACA22D0, 0x72, 7, 0},
    {0x0ACA22D4, 0x71, 7, 0},
    {0x0ACA22D8, 0x70, 7, 0},
    {0x0ACA22DC, 0x70, 7, 0},
    {0x0ACA22E0, 0x6F, 7, 0},
    {0x0ACA22E4, 0x6E, 7, 0},
    {0x0ACA22E8, 0x6E, 7, 0},
    {0x0ACA22EC, 0x6E, 7, 0},
    {0x0ACA22F0, 0x6E, 7, 0},
    {0x0ACA22F4, 0x6D, 7, 0},

};
#endif
/**
//SRRC
static RegSetting_t NTPCOMPRegsBW20M_SRRC[]={
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA2000, 0x00, 7, 0},
    {0x0ACA2004, 0x00, 7, 0},
    {0x0ACA2008, 0x00, 7, 0},
    {0x0ACA200C, 0x00, 7, 0},
    {0x0ACA2010, 0x00, 7, 0},
    {0x0ACA2014, 0x00, 7, 0},
    {0x0ACA2018, 0x00, 7, 0},
    {0x0ACA201C, 0x00, 7, 0},
    {0x0ACA2020, 0x00, 7, 0},
    {0x0ACA2024, 0x00, 7, 0},
    {0x0ACA2028, 0x00, 7, 0},
    {0x0ACA202C, 0x00, 7, 0},
    {0x0ACA2030, 0x00, 7, 0},
    {0x0ACA2034, 0x00, 7, 0},
    {0x0ACA2038, 0x00, 7, 0},
    {0x0ACA203C, 0x00, 7, 0},
    {0x0ACA2040, 0x00, 7, 0},
    {0x0ACA2044, 0x00, 7, 0},
    {0x0ACA2048, 0x00, 7, 0},
    {0x0ACA204C, 0x00, 7, 0},
    {0x0ACA2050, 0x00, 7, 0},
    {0x0ACA2054, 0x00, 7, 0},
    {0x0ACA2058, 0x00, 7, 0},
    {0x0ACA205C, 0x00, 7, 0},
    {0x0ACA2060, 0x00, 7, 0},
    {0x0ACA2064, 0x00, 7, 0},
    {0x0ACA2068, 0x00, 7, 0},
    {0x0ACA206C, 0x00, 7, 0},
    {0x0ACA2070, 0x00, 7, 0},
    {0x0ACA2074, 0x00, 7, 0},
    {0x0ACA2078, 0x00, 7, 0},
    {0x0ACA207C, 0x00, 7, 0},
    {0x0ACA2080, 0x00, 7, 0},
    {0x0ACA2084, 0x00, 7, 0},
    {0x0ACA2088, 0x00, 7, 0},
    {0x0ACA208C, 0x00, 7, 0},
    {0x0ACA2090, 0x00, 7, 0},
    {0x0ACA2094, 0x00, 7, 0},
    {0x0ACA2098, 0x00, 7, 0},
    {0x0ACA209C, 0x00, 7, 0},
    {0x0ACA20A0, 0x00, 7, 0},
    {0x0ACA20A4, 0x00, 7, 0},
    {0x0ACA20A8, 0x00, 7, 0},
    {0x0ACA20AC, 0x00, 7, 0},
    {0x0ACA20B0, 0x00, 7, 0},
    {0x0ACA20B4, 0x00, 7, 0},
    {0x0ACA20B8, 0x00, 7, 0},
    {0x0ACA20BC, 0x00, 7, 0},
    {0x0ACA20C0, 0x00, 7, 0},
    {0x0ACA20C4, 0x00, 7, 0},
    {0x0ACA20C8, 0x00, 7, 0},
    {0x0ACA20CC, 0x00, 7, 0},
    {0x0ACA20D0, 0x00, 7, 0},
    {0x0ACA20D4, 0x00, 7, 0},
    {0x0ACA20D8, 0x00, 7, 0},
    {0x0ACA20DC, 0x00, 7, 0},
    {0x0ACA20E0, 0x00, 7, 0},
    {0x0ACA20E4, 0x00, 7, 0},
    {0x0ACA20E8, 0x00, 7, 0},
    {0x0ACA20EC, 0x00, 7, 0},
    {0x0ACA20F0, 0x00, 7, 0},
    {0x0ACA20F4, 0x00, 7, 0},
    {0x0ACA20F8, 0x00, 7, 0},
    {0x0ACA20FC, 0x32, 7, 0},
    {0x0ACA2100, 0x32, 7, 0},
    {0x0ACA2104, 0x32, 7, 0},
    {0x0ACA2108, 0x32, 7, 0},
    {0x0ACA210C, 0x32, 7, 0},
    {0x0ACA2110, 0x32, 7, 0},
    {0x0ACA2114, 0x32, 7, 0},
    {0x0ACA2118, 0x31, 7, 0},
    {0x0ACA211C, 0x31, 7, 0},
    {0x0ACA2120, 0x31, 7, 0},
    {0x0ACA2124, 0x30, 7, 0},
    {0x0ACA2128, 0x30, 7, 0},
    {0x0ACA212C, 0x30, 7, 0},
    {0x0ACA2130, 0x30, 7, 0},
    {0x0ACA2134, 0x30, 7, 0},
    {0x0ACA2138, 0x30, 7, 0},
    {0x0ACA213C, 0x2F, 7, 0},
    {0x0ACA2140, 0x2F, 7, 0},
    {0x0ACA2144, 0x2F, 7, 0},
    {0x0ACA2148, 0x2F, 7, 0},
    {0x0ACA214C, 0x2F, 7, 0},
    {0x0ACA2150, 0x2F, 7, 0},
    {0x0ACA2154, 0x2F, 7, 0},
    {0x0ACA2158, 0x2F, 7, 0},
    {0x0ACA215C, 0x30, 7, 0},
    {0x0ACA2160, 0x30, 7, 0},
    {0x0ACA2164, 0x30, 7, 0},
    {0x0ACA2168, 0x30, 7, 0},
    {0x0ACA216C, 0x30, 7, 0},
    {0x0ACA2170, 0x31, 7, 0},
    {0x0ACA2174, 0x31, 7, 0},
    {0x0ACA2178, 0x32, 7, 0},
    {0x0ACA217C, 0x33, 7, 0},
    {0x0ACA2180, 0x34, 7, 0},
    {0x0ACA2184, 0x34, 7, 0},
    {0x0ACA2188, 0x34, 7, 0},
    {0x0ACA218C, 0x35, 7, 0},
    {0x0ACA2190, 0x35, 7, 0},
    {0x0ACA2194, 0x37, 7, 0},
    {0x0ACA2198, 0x38, 7, 0},
    {0x0ACA219C, 0x39, 7, 0},
    {0x0ACA21A0, 0x3B, 7, 0},
    {0x0ACA21A4, 0x3C, 7, 0},
    {0x0ACA21A8, 0x3D, 7, 0},
    {0x0ACA21AC, 0x3E, 7, 0},
    {0x0ACA21B0, 0x3F, 7, 0},
    {0x0ACA21B4, 0x40, 7, 0},
    {0x0ACA21B8, 0x41, 7, 0},
    {0x0ACA21BC, 0x43, 7, 0},
    {0x0ACA21C0, 0x45, 7, 0},
    {0x0ACA21C4, 0x48, 7, 0},
    {0x0ACA21C8, 0x4A, 7, 0},
    {0x0ACA21CC, 0x00, 7, 0},
    {0x0ACA21D0, 0x00, 7, 0},
    {0x0ACA21D4, 0x00, 7, 0},









};

static RegSetting_t NTPCOMPRegsBW40M_SRRC[]={
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA2000, 0xAD, 7, 0},
    {0x0ACA2004, 0xAD, 7, 0},
    {0x0ACA2008, 0xA1, 7, 0},
    {0x0ACA200C, 0x7E, 7, 0},
    {0x0ACA2010, 0x6B, 7, 0},
    {0x0ACA2014, 0x5E, 7, 0},
    {0x0ACA2018, 0x58, 7, 0},
    {0x0ACA201C, 0x54, 7, 0},
    {0x0ACA2020, 0x53, 7, 0},
    {0x0ACA2024, 0x51, 7, 0},
    {0x0ACA2028, 0x51, 7, 0},
    {0x0ACA202C, 0x50, 7, 0},
    {0x0ACA2030, 0x4F, 7, 0},
    {0x0ACA2034, 0x4E, 7, 0},
    {0x0ACA2038, 0x4A, 7, 0},
    {0x0ACA203C, 0x49, 7, 0},
    {0x0ACA2040, 0x46, 7, 0},
    {0x0ACA2044, 0x45, 7, 0},
    {0x0ACA2048, 0x44, 7, 0},
    {0x0ACA204C, 0x42, 7, 0},
    {0x0ACA2050, 0x42, 7, 0},
    {0x0ACA2054, 0x42, 7, 0},
    {0x0ACA2058, 0x41, 7, 0},
    {0x0ACA205C, 0x40, 7, 0},
    {0x0ACA2060, 0x3E, 7, 0},
    {0x0ACA2064, 0x3D, 7, 0},
    {0x0ACA2068, 0x3C, 7, 0},
    {0x0ACA206C, 0x3B, 7, 0},
    {0x0ACA2070, 0x3A, 7, 0},
    {0x0ACA2074, 0x3A, 7, 0},
    {0x0ACA2078, 0x39, 7, 0},
    {0x0ACA207C, 0x38, 7, 0},
    {0x0ACA2080, 0x37, 7, 0},
    {0x0ACA2084, 0x36, 7, 0},
    {0x0ACA2088, 0x36, 7, 0},
    {0x0ACA208C, 0x35, 7, 0},
    {0x0ACA2090, 0x35, 7, 0},
    {0x0ACA2094, 0x35, 7, 0},
    {0x0ACA2098, 0x35, 7, 0},
    {0x0ACA209C, 0x35, 7, 0},
    {0x0ACA20A0, 0x34, 7, 0},
    {0x0ACA20A4, 0x34, 7, 0},
    {0x0ACA20A8, 0x34, 7, 0},
    {0x0ACA20AC, 0x34, 7, 0},
    {0x0ACA20B0, 0x34, 7, 0},
    {0x0ACA20B4, 0x34, 7, 0},
    {0x0ACA20B8, 0x34, 7, 0},
    {0x0ACA20BC, 0x34, 7, 0},
    {0x0ACA20C0, 0x35, 7, 0},
    {0x0ACA20C4, 0x35, 7, 0},
    {0x0ACA20C8, 0x35, 7, 0},
    {0x0ACA20CC, 0x35, 7, 0},
    {0x0ACA20D0, 0x35, 7, 0},
    {0x0ACA20D4, 0x35, 7, 0},
    {0x0ACA20D8, 0x36, 7, 0},
    {0x0ACA20DC, 0x36, 7, 0},
    {0x0ACA20E0, 0x36, 7, 0},
    {0x0ACA20E4, 0x37, 7, 0},
    {0x0ACA20E8, 0x37, 7, 0},
    {0x0ACA20EC, 0x37, 7, 0},
    {0x0ACA20F0, 0x37, 7, 0},
    {0x0ACA20F4, 0x37, 7, 0},
    {0x0ACA20F8, 0x37, 7, 0},
    {0x0ACA20FC, 0x37, 7, 0},
    {0x0ACA2100, 0x37, 7, 0},
    {0x0ACA2104, 0x37, 7, 0},
    {0x0ACA2108, 0x37, 7, 0},
    {0x0ACA210C, 0x37, 7, 0},
    {0x0ACA2110, 0x37, 7, 0},
    {0x0ACA2114, 0x37, 7, 0},
    {0x0ACA2118, 0x36, 7, 0},
    {0x0ACA211C, 0x36, 7, 0},
    {0x0ACA2120, 0x36, 7, 0},
    {0x0ACA2124, 0x35, 7, 0},
    {0x0ACA2128, 0x35, 7, 0},
    {0x0ACA212C, 0x35, 7, 0},
    {0x0ACA2130, 0x35, 7, 0},
    {0x0ACA2134, 0x35, 7, 0},
    {0x0ACA2138, 0x35, 7, 0},
    {0x0ACA213C, 0x34, 7, 0},
    {0x0ACA2140, 0x34, 7, 0},
    {0x0ACA2144, 0x34, 7, 0},
    {0x0ACA2148, 0x34, 7, 0},
    {0x0ACA214C, 0x34, 7, 0},
    {0x0ACA2150, 0x34, 7, 0},
    {0x0ACA2154, 0x34, 7, 0},
    {0x0ACA2158, 0x34, 7, 0},
    {0x0ACA215C, 0x35, 7, 0},
    {0x0ACA2160, 0x35, 7, 0},
    {0x0ACA2164, 0x35, 7, 0},
    {0x0ACA2168, 0x35, 7, 0},
    {0x0ACA216C, 0x35, 7, 0},
    {0x0ACA2170, 0x36, 7, 0},
    {0x0ACA2174, 0x36, 7, 0},
    {0x0ACA2178, 0x37, 7, 0},
    {0x0ACA217C, 0x38, 7, 0},
    {0x0ACA2180, 0x3A, 7, 0},
    {0x0ACA2184, 0x3A, 7, 0},
    {0x0ACA2188, 0x3A, 7, 0},
    {0x0ACA218C, 0x3B, 7, 0},
    {0x0ACA2190, 0x3B, 7, 0},
    {0x0ACA2194, 0x33, 7, 0},
    {0x0ACA2198, 0x30, 7, 0},
    {0x0ACA219C, 0x2D, 7, 0},
    {0x0ACA21A0, 0x2A, 7, 0},
    {0x0ACA21A4, 0x27, 7, 0},
    {0x0ACA21A8, 0x24, 7, 0},
    {0x0ACA21AC, 0x21, 7, 0},
    {0x0ACA21B0, 0x1E, 7, 0},
    {0x0ACA21B4, 0x1B, 7, 0},
    {0x0ACA21B8, 0x18, 7, 0},
    {0x0ACA21BC, 0x15, 7, 0},
    {0x0ACA21C0, 0x12, 7, 0},
    {0x0ACA21C4, 0x0F, 7, 0},
    {0x0ACA21C8, 0x0C, 7, 0},
    {0x0ACA21CC, 0x09, 7, 0},
    {0x0ACA21D0, 0x06, 7, 0},
    {0x0ACA21D4, 0x03, 7, 0},
    {0x0ACA21D8, 0x00, 7, 0},
    {0x0ACA21DC, 0x00, 7, 0},
    {0x0ACA21E0, 0x00, 7, 0},
    {0x0ACA21E4, 0x00, 7, 0},
    {0x0ACA21E8, 0x00, 7, 0},
    {0x0ACA21EC, 0x00, 7, 0},
    {0x0ACA21F0, 0x00, 7, 0},
    {0x0ACA21F4, 0x00, 7, 0},
    {0x0ACA21F8, 0x00, 7, 0},
};
static RegSetting_t NTPCOMPRegsBW20M_FCC_CE_Low[]={
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

   	{0x0ACA21FC, 0x00, 7, 0},
    {0x0ACA2200, 0x00, 7, 0},
    {0x0ACA2204, 0x00, 7, 0},
    {0x0ACA2208, 0x00, 7, 0},
    {0x0ACA220C, 0x00, 7, 0},
    {0x0ACA2210, 0x00, 7, 0},
    {0x0ACA2214, 0x00, 7, 0},
    {0x0ACA2218, 0x00, 7, 0},
    {0x0ACA221C, 0x00, 7, 0},
    {0x0ACA2220, 0x00, 7, 0},
    {0x0ACA2224, 0x00, 7, 0},
    {0x0ACA2228, 0x80, 7, 0},
    {0x0ACA222C, 0x7F, 7, 0},
    {0x0ACA2230, 0x82, 7, 0},
    {0x0ACA2234, 0x82, 7, 0},
    {0x0ACA2238, 0x7F, 7, 0},
    {0x0ACA223C, 0x7E, 7, 0},
    {0x0ACA2240, 0x81, 7, 0},
    {0x0ACA2244, 0x7D, 7, 0},
    {0x0ACA2248, 0x7E, 7, 0},
    {0x0ACA224C, 0x7F, 7, 0},
    {0x0ACA2250, 0x7E, 7, 0},
    {0x0ACA2254, 0x82, 7, 0},
    {0x0ACA2258, 0x81, 7, 0},
    {0x0ACA225C, 0x81, 7, 0},
    {0x0ACA2260, 0x7F, 7, 0},
    {0x0ACA2264, 0x7F, 7, 0},
    {0x0ACA2268, 0x81, 7, 0},
    {0x0ACA226C, 0x83, 7, 0},
    {0x0ACA2270, 0x82, 7, 0},
    {0x0ACA2274, 0x7D, 7, 0},
    {0x0ACA2278, 0x81, 7, 0},
    {0x0ACA227C, 0x85, 7, 0},
    {0x0ACA2280, 0x80, 7, 0},
    {0x0ACA2284, 0x84, 7, 0},
    {0x0ACA2288, 0x82, 7, 0},
    {0x0ACA228C, 0x81, 7, 0},
    {0x0ACA2290, 0x7E, 7, 0},
    {0x0ACA2294, 0x82, 7, 0},
    {0x0ACA2298, 0x7F, 7, 0},
    {0x0ACA229C, 0x7C, 7, 0},
    {0x0ACA22A0, 0x82, 7, 0},
    {0x0ACA22A4, 0x82, 7, 0},
    {0x0ACA22A8, 0x7F, 7, 0},
    {0x0ACA22AC, 0x80, 7, 0},
    {0x0ACA22B0, 0x80, 7, 0},
    {0x0ACA22B4, 0x81, 7, 0},
    {0x0ACA22B8, 0x80, 7, 0},
    {0x0ACA22BC, 0x80, 7, 0},
    {0x0ACA22C0, 0x82, 7, 0},
    {0x0ACA22C4, 0x85, 7, 0},
    {0x0ACA22C8, 0x82, 7, 0},
    {0x0ACA22CC, 0x83, 7, 0},
    {0x0ACA22D0, 0x86, 7, 0},
    {0x0ACA22D4, 0x82, 7, 0},
    {0x0ACA22D8, 0x8A, 7, 0},
    {0x0ACA22DC, 0x89, 7, 0},
    {0x0ACA22E0, 0x84, 7, 0},
    {0x0ACA22E4, 0x8D, 7, 0},
    {0x0ACA22E8, 0x8F, 7, 0},
    {0x0ACA22EC, 0x8C, 7, 0},
    {0x0ACA22F0, 0x92, 7, 0},
    {0x0ACA22F4, 0x9A, 7, 0},

};

static RegSetting_t NTPCOMPRegsBW40M_FCC_CE_Low[]={
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA2000, 0x00, 7, 0},
    {0x0ACA2004, 0x00, 7, 0},
    {0x0ACA2008, 0x00, 7, 0},
    {0x0ACA200C, 0x00, 7, 0},
    {0x0ACA2010, 0x00, 7, 0},
    {0x0ACA2014, 0x00, 7, 0},
    {0x0ACA2018, 0x00, 7, 0},
    {0x0ACA201C, 0x00, 7, 0},
    {0x0ACA2020, 0x00, 7, 0},
    {0x0ACA2024, 0x00, 7, 0},
    {0x0ACA2028, 0x00, 7, 0},
    {0x0ACA202C, 0x00, 7, 0},
    {0x0ACA2030, 0x12, 7, 0},
    {0x0ACA2034, 0x14, 7, 0},
    {0x0ACA2038, 0x14, 7, 0},
    {0x0ACA203C, 0x14, 7, 0},
    {0x0ACA2040, 0x14, 7, 0},
    {0x0ACA2044, 0x14, 7, 0},
    {0x0ACA2048, 0x16, 7, 0},
    {0x0ACA204C, 0x18, 7, 0},
    {0x0ACA2050, 0x1A, 7, 0},
    {0x0ACA2054, 0x1C, 7, 0},
    {0x0ACA2058, 0x1E, 7, 0},
    {0x0ACA205C, 0x1E, 7, 0},
    {0x0ACA2060, 0x1E, 7, 0},
    {0x0ACA2064, 0x20, 7, 0},
    {0x0ACA2068, 0x22, 7, 0},
    {0x0ACA206C, 0x24, 7, 0},
    {0x0ACA2070, 0x26, 7, 0},
    {0x0ACA2074, 0x28, 7, 0},
    {0x0ACA2078, 0x2C, 7, 0},
    {0x0ACA207C, 0x30, 7, 0},
    {0x0ACA2080, 0x32, 7, 0},
    {0x0ACA2084, 0x31, 7, 0},
    {0x0ACA2088, 0x31, 7, 0},
    {0x0ACA208C, 0x30, 7, 0},
    {0x0ACA2090, 0x30, 7, 0},
    {0x0ACA2094, 0x30, 7, 0},
    {0x0ACA2098, 0x30, 7, 0},
    {0x0ACA209C, 0x30, 7, 0},
    {0x0ACA20A0, 0x2F, 7, 0},
    {0x0ACA20A4, 0x2F, 7, 0},
    {0x0ACA20A8, 0x2F, 7, 0},
    {0x0ACA20AC, 0x2F, 7, 0},
    {0x0ACA20B0, 0x2F, 7, 0},
    {0x0ACA20B4, 0x2F, 7, 0},
    {0x0ACA20B8, 0x2F, 7, 0},
    {0x0ACA20BC, 0x2F, 7, 0},
    {0x0ACA20C0, 0x30, 7, 0},
    {0x0ACA20C4, 0x30, 7, 0},
    {0x0ACA20C8, 0x30, 7, 0},
    {0x0ACA20CC, 0x30, 7, 0},
    {0x0ACA20D0, 0x30, 7, 0},
    {0x0ACA20D4, 0x30, 7, 0},
    {0x0ACA20D8, 0x31, 7, 0},
    {0x0ACA20DC, 0x31, 7, 0},
    {0x0ACA20E0, 0x31, 7, 0},
    {0x0ACA20E4, 0x32, 7, 0},
    {0x0ACA20E8, 0x32, 7, 0},
    {0x0ACA20EC, 0x32, 7, 0},
    {0x0ACA20F0, 0x32, 7, 0},
    {0x0ACA20F4, 0x32, 7, 0},
    {0x0ACA20F8, 0x32, 7, 0},
    {0x0ACA20FC, 0x32, 7, 0},
    {0x0ACA2100, 0x32, 7, 0},
    {0x0ACA2104, 0x32, 7, 0},
    {0x0ACA2108, 0x32, 7, 0},
    {0x0ACA210C, 0x32, 7, 0},
    {0x0ACA2110, 0x32, 7, 0},
    {0x0ACA2114, 0x32, 7, 0},
    {0x0ACA2118, 0x31, 7, 0},
    {0x0ACA211C, 0x31, 7, 0},
    {0x0ACA2120, 0x31, 7, 0},
    {0x0ACA2124, 0x30, 7, 0},
    {0x0ACA2128, 0x30, 7, 0},
    {0x0ACA212C, 0x30, 7, 0},
    {0x0ACA2130, 0x30, 7, 0},
    {0x0ACA2134, 0x30, 7, 0},
    {0x0ACA2138, 0x30, 7, 0},
    {0x0ACA213C, 0x2F, 7, 0},
    {0x0ACA2140, 0x2F, 7, 0},
    {0x0ACA2144, 0x2F, 7, 0},
    {0x0ACA2148, 0x2F, 7, 0},
    {0x0ACA214C, 0x2F, 7, 0},
    {0x0ACA2150, 0x2F, 7, 0},
    {0x0ACA2154, 0x2F, 7, 0},
    {0x0ACA2158, 0x2F, 7, 0},
    {0x0ACA215C, 0x30, 7, 0},
    {0x0ACA2160, 0x30, 7, 0},
    {0x0ACA2164, 0x30, 7, 0},
    {0x0ACA2168, 0x30, 7, 0},
    {0x0ACA216C, 0x30, 7, 0},
    {0x0ACA2170, 0x31, 7, 0},
    {0x0ACA2174, 0x31, 7, 0},
    {0x0ACA2178, 0x32, 7, 0},
    {0x0ACA217C, 0x33, 7, 0},
    {0x0ACA2180, 0x34, 7, 0},
    {0x0ACA2184, 0x34, 7, 0},
    {0x0ACA2188, 0x34, 7, 0},
    {0x0ACA218C, 0x35, 7, 0},
    {0x0ACA2190, 0x35, 7, 0},
    {0x0ACA2194, 0x37, 7, 0},
    {0x0ACA2198, 0x38, 7, 0},
    {0x0ACA219C, 0x39, 7, 0},
    {0x0ACA21A0, 0x3B, 7, 0},
    {0x0ACA21A4, 0x3C, 7, 0},
    {0x0ACA21A8, 0x3D, 7, 0},
    {0x0ACA21AC, 0x3E, 7, 0},
    {0x0ACA21B0, 0x3F, 7, 0},
    {0x0ACA21B4, 0x40, 7, 0},
    {0x0ACA21B8, 0x41, 7, 0},
    {0x0ACA21BC, 0x43, 7, 0},
    {0x0ACA21C0, 0x45, 7, 0},
    {0x0ACA21C4, 0x48, 7, 0},
    {0x0ACA21C8, 0x4A, 7, 0},
    {0x0ACA21CC, 0x4C, 7, 0},
    {0x0ACA21D0, 0x4D, 7, 0},
    {0x0ACA21D4, 0x4D, 7, 0},
    {0x0ACA21D8, 0x4E, 7, 0},
    {0x0ACA21DC, 0x4F, 7, 0},
    {0x0ACA21E0, 0x53, 7, 0},
    {0x0ACA21E4, 0x59, 7, 0},
    {0x0ACA21E8, 0x65, 7, 0},
    {0x0ACA21EC, 0x78, 7, 0},
    {0x0ACA21F0, 0x9A, 7, 0},
    {0x0ACA21F4, 0xA6, 7, 0},
    {0x0ACA21F8, 0xA6, 7, 0},
};
**/
#define NTP_COMP_REG_BW20_NUM sizeof(NTPCOMPRegsBW20M)/sizeof(NTPCOMPRegsBW20M[0])

static RegSetting_t NTPCOMPRegsBW20M_U10[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA21FC, 0x4B, 7, 0},
    {0x0ACA2200, 0x4B, 7, 0},
    {0x0ACA2204, 0x4B, 7, 0},
    {0x0ACA2208, 0x4A, 7, 0},
    {0x0ACA220C, 0x4A, 7, 0},
    {0x0ACA2210, 0x4A, 7, 0},
    {0x0ACA2214, 0x49, 7, 0},
    {0x0ACA2218, 0x49, 7, 0},
    {0x0ACA221C, 0x49, 7, 0},
    {0x0ACA2220, 0x49, 7, 0},
    {0x0ACA2224, 0x48, 7, 0},
    {0x0ACA2228, 0x48, 7, 0},
    {0x0ACA222C, 0x47, 7, 0},
    {0x0ACA2230, 0x48, 7, 0},
    {0x0ACA2234, 0x47, 7, 0},
    {0x0ACA2238, 0x47, 7, 0},
    {0x0ACA223C, 0x47, 7, 0},
    {0x0ACA2240, 0x46, 7, 0},
    {0x0ACA2244, 0x47, 7, 0},
    {0x0ACA2248, 0x46, 7, 0},
    {0x0ACA224C, 0x46, 7, 0},
    {0x0ACA2250, 0x47, 7, 0},
    {0x0ACA2254, 0x47, 7, 0},
    {0x0ACA2258, 0x47, 7, 0},
    {0x0ACA225C, 0x47, 7, 0},
    {0x0ACA2260, 0x48, 7, 0},
    {0x0ACA2264, 0x48, 7, 0},
    {0x0ACA2268, 0x49, 7, 0},
    {0x0ACA226C, 0x49, 7, 0},
    {0x0ACA2270, 0x4A, 7, 0},
    {0x0ACA2274, 0x4B, 7, 0},
    {0x0ACA2278, 0x4C, 7, 0},
    {0x0ACA227C, 0x4C, 7, 0},
    {0x0ACA2280, 0x4D, 7, 0},
    {0x0ACA2284, 0x4F, 7, 0},
    {0x0ACA2288, 0x50, 7, 0},
    {0x0ACA228C, 0x51, 7, 0},
    {0x0ACA2290, 0x52, 7, 0},
    {0x0ACA2294, 0x54, 7, 0},
    {0x0ACA2298, 0x56, 7, 0},
    {0x0ACA229C, 0x57, 7, 0},
    {0x0ACA22A0, 0x59, 7, 0},
    {0x0ACA22A4, 0x5B, 7, 0},
    {0x0ACA22A8, 0x5D, 7, 0},
    {0x0ACA22AC, 0x5F, 7, 0},
    {0x0ACA22B0, 0x61, 7, 0},
    {0x0ACA22B4, 0x63, 7, 0},
    {0x0ACA22B8, 0x65, 7, 0},
    {0x0ACA22BC, 0x68, 7, 0},
    {0x0ACA22C0, 0x6A, 7, 0},
    {0x0ACA22C4, 0x6D, 7, 0},
    {0x0ACA22C8, 0x70, 7, 0},
    {0x0ACA22CC, 0x73, 7, 0},
    {0x0ACA22D0, 0x76, 7, 0},
    {0x0ACA22D4, 0x79, 7, 0},
    {0x0ACA22D8, 0x7D, 7, 0},
    {0x0ACA22DC, 0x80, 7, 0},
    {0x0ACA22E0, 0x84, 7, 0},
    {0x0ACA22E4, 0x88, 7, 0},
    {0x0ACA22E8, 0x8D, 7, 0},
    {0x0ACA22EC, 0x92, 7, 0},
    {0x0ACA22F0, 0x97, 7, 0},
    {0x0ACA22F4, 0x9A, 7, 0},

};

#define NTP_COMP_REG_BW20_U10_NUM sizeof(NTPCOMPRegsBW20M_U10)/sizeof(NTPCOMPRegsBW20M_U10[0])

static RegSetting_t NTPCOMPRegsBW20M_L10[]=
{
    {0x0ACA010C, 0x00, 19, 19},//params_prc_bypass

    {0x0ACA21FC, 0x9A, 7, 0},
    {0x0ACA2200, 0x97, 7, 0},
    {0x0ACA2204, 0x92, 7, 0},
    {0x0ACA2208, 0x8D, 7, 0},
    {0x0ACA220C, 0x88, 7, 0},
    {0x0ACA2210, 0x84, 7, 0},
    {0x0ACA2214, 0x80, 7, 0},
    {0x0ACA2218, 0x7D, 7, 0},
    {0x0ACA221C, 0x79, 7, 0},
    {0x0ACA2220, 0x76, 7, 0},
    {0x0ACA2224, 0x73, 7, 0},
    {0x0ACA2228, 0x70, 7, 0},
    {0x0ACA222C, 0x6D, 7, 0},
    {0x0ACA2230, 0x6A, 7, 0},
    {0x0ACA2234, 0x68, 7, 0},
    {0x0ACA2238, 0x65, 7, 0},
    {0x0ACA223C, 0x63, 7, 0},
    {0x0ACA2240, 0x61, 7, 0},
    {0x0ACA2244, 0x5F, 7, 0},
    {0x0ACA2248, 0x5D, 7, 0},
    {0x0ACA224C, 0x5B, 7, 0},
    {0x0ACA2250, 0x59, 7, 0},
    {0x0ACA2254, 0x57, 7, 0},
    {0x0ACA2258, 0x56, 7, 0},
    {0x0ACA225C, 0x54, 7, 0},
    {0x0ACA2260, 0x52, 7, 0},
    {0x0ACA2264, 0x51, 7, 0},
    {0x0ACA2268, 0x50, 7, 0},
    {0x0ACA226C, 0x4F, 7, 0},
    {0x0ACA2270, 0x4D, 7, 0},
    {0x0ACA2274, 0x4C, 7, 0},
    {0x0ACA2278, 0x4C, 7, 0},
    {0x0ACA227C, 0x4B, 7, 0},
    {0x0ACA2280, 0x4A, 7, 0},
    {0x0ACA2284, 0x49, 7, 0},
    {0x0ACA2288, 0x49, 7, 0},
    {0x0ACA228C, 0x48, 7, 0},
    {0x0ACA2290, 0x48, 7, 0},
    {0x0ACA2294, 0x47, 7, 0},
    {0x0ACA2298, 0x47, 7, 0},
    {0x0ACA229C, 0x47, 7, 0},
    {0x0ACA22A0, 0x47, 7, 0},
    {0x0ACA22A4, 0x46, 7, 0},
    {0x0ACA22A8, 0x46, 7, 0},
    {0x0ACA22AC, 0x47, 7, 0},
    {0x0ACA22B0, 0x46, 7, 0},
    {0x0ACA22B4, 0x47, 7, 0},
    {0x0ACA22B8, 0x47, 7, 0},
    {0x0ACA22BC, 0x47, 7, 0},
    {0x0ACA22C0, 0x48, 7, 0},
    {0x0ACA22C4, 0x47, 7, 0},
    {0x0ACA22C8, 0x48, 7, 0},
    {0x0ACA22CC, 0x48, 7, 0},
    {0x0ACA22D0, 0x49, 7, 0},
    {0x0ACA22D4, 0x49, 7, 0},
    {0x0ACA22D8, 0x49, 7, 0},
    {0x0ACA22DC, 0x49, 7, 0},
    {0x0ACA22E0, 0x4A, 7, 0},
    {0x0ACA22E4, 0x4A, 7, 0},
    {0x0ACA22E8, 0x4A, 7, 0},
    {0x0ACA22EC, 0x4B, 7, 0},
    {0x0ACA22F0, 0x4B, 7, 0},
    {0x0ACA22F4, 0x4B, 7, 0},
};

#define NTP_COMP_REG_BW20_L10_NUM sizeof(NTPCOMPRegsBW20M_L10)/sizeof(NTPCOMPRegsBW20M_L10[0])

static RegSetting_t BASIC_REG_SCRIPT_TX[]=
{
	{0xACD0080, 0x0   ,0,0},
	{0xACB8900, 0x1   ,3,3},
	{0xACB8900, 0x0   ,2,2},
	{0xACB8908, 0x801 ,21,10},
	{0xACB892C, 0x801 ,11,0},
	{0xACB892C, 0x801 ,23,12},
	{0xACB8930, 0x801 ,11,0},
	{0xACB8998, 0x0   ,1,0},
	{0xACB8A00, 0xc0  ,11,0},
	{0xACB8A00, 0xc0  ,23,12},
	{0xACB8A04, 0x0   ,11,0},
	{0xACB8A04, 0x0   ,23,12},
	{0xACB8A08, 0x0   ,11,0},
	{0xACB8A08, 0x0   ,23,12},
	{0xACB8A0C, 0x1   ,2,0},
	{0xACB8A0C, 0x1   ,5,3},
	{0xACB8A10, 0x1   ,2,0},
	{0xACB8A10, 0x1   ,5,3},
	{0xACB8AB8, 0x20  ,6,0},
	{0xACB8AB8, 0x20  ,13,7},
	{0xACB8AD0, 0x0   ,13,0},
	{0xACB8ACC, 0x0   ,12,0},
	{0xACB8A14, 0x1   ,0,0},
	{0xAC98040, 0x0   ,31,0},
	{0xac980cc, 0x1   ,0,0},
};

#define BASIC_REG_SCRIPT_TX_NUM sizeof(BASIC_REG_SCRIPT_TX)/sizeof(BASIC_REG_SCRIPT_TX[0])


static RegSetting_t BASIC_REG_SCRIPT_RX[]=
{
	{0xAC80800	,0x25BC60  ,31, 0},
	{0xAC80804	,0x25BC60  ,31, 0},
	{0xAC80808	,0x25BC60  ,31, 0},
	{0xAC8080C	,0x25BC60  ,31, 0},
	{0xAC80810	,0x25BC60  ,31, 0},
	{0xAC80814	,0x25BC60  ,31, 0},
	{0xAC80818	,0x25BC60  ,31, 0},
	{0xAC8081C	,0x25BA64  ,31, 0},
	{0xAC80820	,0x25B868  ,31, 0},
	{0xAC80824	,0x25B66C  ,31, 0},
	{0xAC80828	,0x25B46D  ,31, 0},
	{0xAC8082C	,0x25B26E  ,31, 0},
	{0xAC80830	,0x25B07C  ,31, 0},
	{0xAC80834	,0x25AE7D  ,31, 0},
	{0xAC80838	,0x25AC7E  ,31, 0},
	{0xAC8083C	,0x25AA70  ,31, 0},
	{0xAC80840	,0x25A840  ,31, 0},
	{0xAC80844	,0x25A644  ,31, 0},
	{0xAC80848	,0x25A448  ,31, 0},
	{0xAC8084C	,0x25224C  ,31, 0},
	{0xAC80850	,0x24204D  ,31, 0},
	{0xAC80854	,0x231E4E  ,31, 0},
	{0xAC80858	,0x221C5C  ,31, 0},
	{0xAC8085C	,0x211A20  ,31, 0},
	{0xAC80860	,0x201824  ,31, 0},
	{0xAC80864	,0x1F1628  ,31, 0},
	{0xAC80868	,0x1E142C  ,31, 0},
	{0xAC8086C	,0x1D122D  ,31, 0},
	{0xAC80870	,0x1C102E  ,31, 0},
	{0xAC80874	,0x1B0E3C  ,31, 0},
	{0xAC80878	,0x1A0C3D  ,31, 0},
	{0xAC8087C	,0x190A3E  ,31, 0},
	{0xAC80880	,0x180830  ,31, 0},
	{0xAC80884	,0x170631  ,31, 0},
	{0xAC80888	,0x160432  ,31, 0},
	{0xAC8088C	,0x150234  ,31, 0},
	{0xAC80890	,0x140035  ,31, 0},
	{0xAC80894	,0x137E36  ,31, 0},
	{0xAC80898	,0x127C38  ,31, 0},
	{0xAC8089C	,0x117A39  ,31, 0},

	{0xAC80444	,0x9a		,9 ,0 },  //one over r
	{0xACB8004	,0x20024002 ,31 ,1 },
	{0xACD0060	,0x2		  ,31 ,0 },
	{0xACD0000	,0x00010000 ,31 ,0 },
	{0xAC90164	,0xFFFFFFFF  ,31 ,0 },
	{0xACB8904	,0xFA,	  31 ,0 },
	{0xAC88320	,0x00000010, 31 ,0 },
	{0xaca805c	,0x4309261A ,31 ,0 },//dsss sync reg
	{0xACA803C	,0x77671F7B ,31 ,0 },// BRAGCT2
	{0xACA8574	,0x090a0f0f ,31 ,0 },// BRDLYSCCA
	{0xACB0078	,0x480035	,31 ,0 },// BRCALC2
	{0xACA8540	,0x0000017f ,31 ,0 },// BRCCACALC
	{0xACA8048	,0x342D6F0	,31 ,0 },// BRAGCT1
	{0xACA8040	,0x77bbd	,31 ,0 },// BRCONF
	{0xac80ca0	,0xf ,7 ,4 },  // power up enable
	{0xAC880AC	,0xc ,5 ,0 }, // params_ch_len_th1_high_snr 00AC	5 ,0	AC880AC 6
	{0xAC880AC	,0xc ,11 ,6 }, // ch_len_th1_low_snr
	{0xAC880AC	,0xc ,17 ,12 }, // params_ch_len_th2_high_snr	00AC	17 ,12	AC880AC 6
	{0xAC880AC	,0xc ,23 ,18 }, // ch_len_th2_low_snr
	{0xAC880B0	,0xc ,17 ,12 }, // params_ch_len_th_high_snr	00B0	17 ,12	AC880B0 6
	{0xAC880B0	,0xc ,23 ,18 }, // params_ch_len_th_low_snr
	{0xAC880C4	,0xc  ,5 ,0 }, //params_ch_len_th1_high_snr_2x
	{0xAC880C4	,0xc  ,11 ,6  }, // params_ch_len_th1_high_snr_4x
	{0xAC880C4	,0xc  ,17 ,12 }, // params_ch_len_th2_high_snr_2x
	{0xAC880C4	,0xc  ,23 ,18 }, // params_ch_len_th2_high_snr_4x
	{0xAC880C8	,0x1e ,5 ,0 },	 //params_ch_len_th3_high_snr_2x
	{0xAC880C8	,0x1e ,11 ,6 }, // params_ch_len_th3_high_snr_4x
	{0xAC880C8	,0xc  ,17 ,12 }, // params_ch_len_th_high_snr_2x
	{0xAC880C8	,0xc  ,23 ,18 }, // params_ch_len_th_high_snr_4x
	{0xac80154	 ,0x1c1c4F66   ,29 ,0 },
	{0xac8020c	 ,0x1a		   ,5 ,0 },
	{0xac8020c	 ,0x1a		   ,11 ,6 },
	{0xAC88234 ,0x6 ,3 ,0 }, //thr_bpsk_data
	{0xac80d40 ,0x6 ,24 ,21 },
	{0xac80444 ,0x1d ,19 ,14 },
	{0xac80464 ,0x0 ,17 ,12 },
	{0xac80434 ,0x0 ,1 ,1 },
	{0xAC80D08 ,0x3F ,11 ,0 }, //params_cca_fsm_watchdog_en  AC80D08  5 ,0
	{0xac80ca0 ,0x1 ,25 ,25 }, // 0 , use sync end of ltf to decide frame end;
	{0xac80ca0 ,0x1 ,0 ,0 },  //  double check suc continue to run dsss;
	{0xAC80CCC ,0xfe ,9 ,0 },  //frame_end_cnt_for_rx_phy_ready_thr1/2/3/4, hex2dec('108')/20=13.2us, filter delay 1.1us, so rx delay 14.3us
	{0xAC80D00 ,0xfe ,9 ,0 },
	{0xAC80D00 ,0xfe ,25 ,16 },
	{0xAC80D04 ,0xfe ,9 ,0 },
	{0xac80cc4 ,0x6  ,23 ,16 }, // 40M_no_initial_cnt
	{0xAC901CC ,0xd  ,22 ,17 }, //ht_min_length
	{0xac901cc ,0x7f ,16 ,9 }, //he_duration_limit, the minimum he data bits
	{0xAC80450	,0x80  ,21 ,14 },	// sat_thr, 8*16+2=130, U(8,-2)
	{0xAC80454	,0x10	,5 ,0 },   // n_above_thr_high_20M
	{0xAC80454	,0x10	,11 ,6 },	// n_above_thr_high_40M
	{0xAC80454	,0x28	,17 ,12 },	// n_above_thr_low_20M
	{0xAC80454	,0x28	,23 ,18 },	// n_above_thr_low_40M
	{0xAC80458	,0xd8  ,7 ,0 },   // pwr_sat_high_thr_dB, 12*4+3 = 51dB
	{0xAC80458	,0xd0  ,15 ,8 },	// pwr_sat_low_thr_dB, 12*4=48dB
	{0xAC80458	,0xcc  ,23 ,16 }, // pwr_sat_not_sat_thr_dB, 11*4 + 1 = 45dB
	{0xAC8045C	,0x1   ,1 ,0 },   // num_sat_buffer
	{0xAC8045C	,0x6   ,5 ,2 },   // n_sat_thr_20M
	{0xAC8045C	,0xb   ,9 ,6 },   // n_sat_thr_40M
	{0xAC8045C	,0x0   ,13 ,10 },	//continuous_not_sat_points
	{0xAC804BC ,0x0   ,0 ,0 }, // aagc_sat_condition_method
	{0xAC80D48 ,0x8 ,8 ,0 }, //iq_enable_cnt_mode_enable = 0, iq_enable_delay_cnt = 8;
	{0xacb8b34 ,0x1 ,0 ,0 }, // aagc init gain enable
	{0xAC880bc ,0x3c ,31 ,25 },  //aagc high gain value
	{0xAC901CC ,0x0 ,29 ,29 }, //sig_b_over_16 unsupported
	{0xAC88230 ,0x875 ,11 ,0 }, //fs_over_fc =	dec2hex(round(20e6/2.422e9*2^18)), 2.422e9 Hz is channle 3 frequency;
	{0xAC80D18 ,0x140000 ,21 ,0 }, // cca watch dog cnt , dsss_rx_processing thr,  hex2dec('140000')/20e3=65.5ms, dsss max long packets is 64ms
};

#define BASIC_REG_SCRIPT_RX_NUM sizeof(BASIC_REG_SCRIPT_RX)/sizeof(BASIC_REG_SCRIPT_RX[0])
ContTxParam_t ContTxParam;

int WiFiMode;
int OFDMMode;
int ChBW;
int RateIndex;
int g_PacketInterval = 1000;
int g_DutyCycle = 1;//10%
extern u32 chipversion;
extern u8 ETF_bStartTx;
extern u8 ETF_bStartRx;
extern char ch_and_type[20];


extern u8 CodeStart;
extern  u8 CodeEnd;
extern u8 ucWriteEfuseFlag;
extern int Atbm_Test_Success;
extern int atbm_test_rx_cnt;
extern int txevm_total;

struct atbm_vendor_cfg_ie private_ie;

int g_EtfRxMode = 0;
int g_CertSRRCFlag = 0;//1:DSSS;2:OFMD
int g_SrrcOfdmDigGainx4 = 14; //3.5dB
int g_SrrcOfdmDigGainForceVal = 0x5F;//pow(10.0,(DigitalScaler/20.0))*pow(2.0,6);
u8 	g_SrrcOfdmChannel = 0;
u8  g_SrrcOfdm_6M_mcs0 = 0;
int g_Channel = 0;

/*
 * ETF 测试电源管理全局状态（仅驱动内使用）
 *
 * atbm_etf_test_pm_lock:
 *   保护以下状态变量，防止并发 start/stop 竞争。
 *
 * atbm_etf_test_pm_session_ref:
 *   ETF 会话引用计数。>0 表示至少有一个测试会话在运行，总线应保持唤醒。
 *
 * atbm_etf_test_pm_mode:
 *   当前会话模式（TX/RX/TONE），主要用于状态跟踪和问题定位。
 *
 * atbm_etf_test_pm_bus_awake_valid/target:
 *   记录是否收到过 iwpriv bus_awake 配置以及其目标态。
 *   物理意义：ETF 结束后恢复到用户期望的总线状态，而不是固定休眠。
 */
static DEFINE_MUTEX(atbm_etf_test_pm_lock);
static int atbm_etf_test_pm_session_ref;
static int atbm_etf_test_pm_mode = ATBM_ETF_TEST_PM_IDLE;
static bool atbm_etf_test_pm_bus_awake_valid;
static bool atbm_etf_test_pm_bus_awake_target;

/**
 * @brief ETF 测试 PM 底层调用封装
 * @param hw_priv 驱动私有数据
 * @param suspend 总线电源请求：false=唤醒，true=休眠
 * @return 0 成功，负数失败
 *
 * @note 本函数只做参数检查和 `power_mgmt()` 转发，不维护会话计数。
 */
static int __atbm_etf_test_pm_call(struct atbm_common *hw_priv, bool suspend)
{
	/*
	 * power_mgmt(..., suspend) 语义：
	 *   suspend = false -> 请求总线保持唤醒/活动
	 *   suspend = true  -> 请求总线进入可休眠状态
	 */
	if (!hw_priv || !hw_priv->sbus_ops || !hw_priv->sbus_ops->power_mgmt)
		return -EINVAL;
	return hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, suspend);
}

/**
 * @brief ETF 命令前电源准备（强制唤醒）
 * @param hw_priv 驱动私有数据
 * @param cmd ETF 命令类型（用于日志定位）
 * @return 0 成功，负数失败
 *
 * @details 在 start/stop/singletone 流程前调用，先唤醒总线并等待稳定窗口。
 *          物理意义：减少低功耗状态切换时的首命令失败概率。
 */
int atbm_etf_test_pm_prepare(struct atbm_common *hw_priv, int cmd)
{
	/*
	 * ETF 命令前置唤醒：
	 * 物理意义：避免总线处于低功耗导致首条 ETF 命令失败。
	 */
	int ret = __atbm_etf_test_pm_call(hw_priv, false);
	if (ret) {
		atbm_printk_err("%s: cmd(%d) wake failed(%d)\n", __func__, cmd, ret);
		return ret;
	}
	/* 留出硬件/总线状态切换稳定窗口。 */
	msleep(20);
	return 0;
}

/**
 * @brief 持有 ETF 会话，阻止测试期间进入休眠
 * @param hw_priv 驱动私有数据（当前实现未使用）
 * @param mode ETF 会话模式（TX/RX/TONE）
 * @return 0 成功
 *
 * @note 必须与 `atbm_etf_test_pm_release_session()` 成对调用。
 */
int atbm_etf_test_pm_hold_session(struct atbm_common *hw_priv, int mode)
{
	(void)hw_priv;
	/*
	 * start_* 成功后进入会话保持：
	 * 只增计数不重复下发硬件命令，避免无谓的 PM 震荡。
	 */
	mutex_lock(&atbm_etf_test_pm_lock);
	atbm_etf_test_pm_session_ref++;
	atbm_etf_test_pm_mode = mode;
	mutex_unlock(&atbm_etf_test_pm_lock);
	return 0;
}

/**
 * @brief 在无活跃会话时恢复总线目标态
 * @param hw_priv 驱动私有数据
 * @param reason 预留原因参数（当前未使用）
 * @return 0 成功，负数失败
 *
 * @details 恢复策略：
 *          - 若已记录 bus_awake 目标态：恢复到该状态
 *          - 否则：默认恢复为可休眠状态
 */
int atbm_etf_test_pm_relax(struct atbm_common *hw_priv, int reason)
{
	int ret;
	bool suspend;
	(void)reason;
	/*
	 * relax 仅在无 ETF 活跃会话时生效：
	 * - 若已有 bus_awake 目标态，恢复到该目标态
	 * - 若无显式目标态，恢复到默认可休眠态
	 */
	mutex_lock(&atbm_etf_test_pm_lock);
	if (atbm_etf_test_pm_session_ref > 0) {
		mutex_unlock(&atbm_etf_test_pm_lock);
		return 0;
	}
	if (atbm_etf_test_pm_bus_awake_valid)
		suspend = !atbm_etf_test_pm_bus_awake_target;
	else
		suspend = true;
	mutex_unlock(&atbm_etf_test_pm_lock);
	ret = __atbm_etf_test_pm_call(hw_priv, suspend);
	if (ret)
		atbm_printk_err("%s: restore suspend(%d) failed(%d)\n", __func__, suspend, ret);
	return ret;
}

/**
 * @brief 释放 ETF 会话，并在引用归零后触发状态恢复
 * @param hw_priv 驱动私有数据
 * @param mode ETF 会话模式（当前实现未使用）
 * @return 0 成功，负数失败
 */
int atbm_etf_test_pm_release_session(struct atbm_common *hw_priv, int mode)
{
	(void)mode;
	/*
	 * stop_* 成功后释放会话引用。
	 * 注意：引用归零才允许真正恢复总线目标态。
	 */
	mutex_lock(&atbm_etf_test_pm_lock);
	if (atbm_etf_test_pm_session_ref > 0)
		atbm_etf_test_pm_session_ref--;
	if (atbm_etf_test_pm_session_ref == 0)
		atbm_etf_test_pm_mode = ATBM_ETF_TEST_PM_IDLE;
	mutex_unlock(&atbm_etf_test_pm_lock);
	return atbm_etf_test_pm_relax(hw_priv, 0);
}

/**
 * @brief ETF 异常路径统一清理
 * @param hw_priv 驱动私有数据
 * @param cmd 失败命令类型（当前仅用于语义保留）
 * @param err 失败错误码（当前仅用于语义保留）
 *
 * @details 用于 start/切换失败时回收电源状态，避免状态泄漏。
 */
void atbm_etf_test_pm_abort_cleanup(struct atbm_common *hw_priv, int cmd, int err)
{
	(void)cmd;
	(void)err;
	/* start/切换失败统一回收，避免“被唤醒但无会话”的状态泄漏。 */
	atbm_etf_test_pm_relax(hw_priv, 0);
}

/**
 * @brief 同步 bus_awake 用户目标态
 * @param wake bus_awake 值：1=保持唤醒，0=允许休眠
 *
 * @details 该目标态用于 ETF 测试结束后恢复总线状态。
 * @note 只更新策略状态，不修改会话引用计数。
 */
void atbm_etf_test_pm_set_bus_awake_state(int wake)
{
	/*
	 * 同步 iwpriv bus_awake 的目标态：
	 * wake=1 表示希望保持唤醒；wake=0 表示希望允许休眠。
	 *
	 * 注意：这里只记录策略，不直接修改 session_ref。
	 */
	mutex_lock(&atbm_etf_test_pm_lock);
	atbm_etf_test_pm_bus_awake_valid = true;
	atbm_etf_test_pm_bus_awake_target = !!wake;
	mutex_unlock(&atbm_etf_test_pm_lock);
}

extern char *strfilename;
#ifdef CONFIG_COUNTRY_VAL
#define WIFI_COUNTRY_VAL CONFIG_COUNTRY_VAL
#else
#define WIFI_COUNTRY_VAL "00"
#endif
#define CHIP_NAME_LEN 32
/*
 * bug修复说明（对应 doc/develop分支问题Review.md 2026-08 第1条）：
 * commit 13837f86（2026-08-19，"[优化] 补充OCEANUS_LITE_NO_WIFI6宏配置逻辑"）
 * 在 apollo_plat.h 的芯片版本枚举里，于 OCEANUS_LITE_ONLY_MIFI(25) 之后插入了
 * OCEANUS_LITE_NO_WIFI6(26)，导致原来的 DEMETER(26→27)、DEMETER_ONLY_MIFI(27→28)
 * 依次顺移了一位，但该提交没有同步修改本文件的 chip_str[] 名称表，
 * 于是 "ATBM6062X-S"/"ATBM6062X-S-MIFI"（USB 版为 "ATBM6062X-U"/"ATBM6062X-U-MIFI"）
 * 这两个本应属于 DEMETER/DEMETER_ONLY_MIFI 的真实型号名，被向前顶到了
 * OCEANUS_LITE_NO_WIFI6/DEMETER 的位置，型号名和芯片版本对不上。
 *
 * 修复方式：在原来的 "ATBM6062X-S"/"ATBM6062X-U" 之前给 OCEANUS_LITE_NO_WIFI6
 * 补插一项占位名。因为 OCEANUS_LITE_NO_WIFI6 是新增的芯片变体（fwio.c 里按
 * efuse bit16 从 OCEANUS_LITE 派生出来，见 atbm_efuse_read_bit(hw_priv,16)），
 * 目前仓库里没有任何地方记录过它对应的真实产品型号名（对照同类的
 * OCEANUS_NO_WIFI6 用的是完全独立的型号名 "ATBM6132C-S"，不能靠拼接后缀推断），
 * 所以这里先用 "NULL" 占位，和同样未定型号名的 RHEA(16) 保持一致的处理方式，
 * 避免瞎编型号名下发到 module_param chip_name。插入这一项之后，
 * 后面原有的 "ATBM6062X-S"/"ATBM6062X-S-MIFI" 等条目顺位下移，
 * 正好归还给 DEMETER/DEMETER_ONLY_MIFI，和枚举定义重新对齐。
 */
const char chip_str[CHIP_VERSION_MAX+1][CHIP_NAME_LEN]={
#ifdef SDIO_BUS
"ATBM6062-S40",
"ATBM6062-S20",
"ATBM6062-S20-noLDPC",
"ATBM6062-S40-noBLE",
"NULL",
"ATBM6162-S",
"ATBM6162-S-MIFI",
"ATBM6132C-S",
"ATBM6062LITE-S",
"ATBM6062LITE-S-TV",
"ATBM6062LITE-S-MIFI",
"ATBM6062LITE-S-DONGLE",
"ATBM6162X-S",
"ATBM6162X-S-MIFI",
"NULL",              /* OCEANUS_LITE_NO_WIFI6(26)：真实型号名待补，先占位，避免顶用 DEMETER 的名字 */
"ATBM6062X-S",       /* DEMETER(27)：修复13837f86错位后，从原来错位的OCEANUS_LITE_NO_WIFI6槽位归还回来 */
"ATBM6062X-S-MIFI",  /* DEMETER_ONLY_MIFI(28)：同上，从原来错位的DEMETER槽位归还回来 */
#else
"ATBM6062-U40",
"ATBM6062-U20",
"ATBM6062-U20-noLDPC",
"ATBM6062-U40-noBLE",
"NULL",
"ATBM6162-U",
"ATBM6162-U-MIFI",
"ATBM6132C-U",
"ATBM6062LITE-U",
"ATBM6062LITE-U-TV",
"ATBM6062LITE-U-MIFI",
"ATBM6062LITE-U-DONGLE",
"ATBM6162X-U",
"ATBM6162X-U-MIFI",
"NULL",              /* OCEANUS_LITE_NO_WIFI6(26)：真实型号名待补，先占位，避免顶用 DEMETER 的名字 */
"ATBM6062X-U",       /* DEMETER(27)：修复13837f86错位后，从原来错位的OCEANUS_LITE_NO_WIFI6槽位归还回来 */
"ATBM6062X-U-MIFI",  /* DEMETER_ONLY_MIFI(28)：同上，从原来错位的DEMETER槽位归还回来 */
#endif
"NULL",
"NULL",
"NULL"
};
#define PHY_RFIP_INVALID 0xffffffff
#define OCEANUS_TXPOW_LUT_DIGGAIN 38
/*The sequence of 'OceanusPower_LUT_Baisc_Addr_Table' must be the same with 'OCEANUS_TXPOW_LUT_ITERM_e' */
const Power_LUT_bit OceanusPower_LUT_Baisc_Addr_Table[] = {
    {0xACBD000,15,14}, //0 :txabb_degr[1:0]
    {0xACBD000,13,13}, //1 :txabb_input_res_tieh
    {0xACBD000,12,9}, //2 :txabb_gcw[3:0]
    {0xACBD000,8,7}, //3 :txabb_ibleed_bias_adj[1:0]
    {0xACBD000,6,1}, //4 :txabb_ibleed_ctrl[5:0]
    {0xACBD06C,15,10}, //5 :txabb_lpf_ccal[5:0]
    {0xACBD06C,9,7}, //6 :txabb_lpf2_tune[2:0]
    {0xACBD06C,6,5}, //7 :txabb_bandwidth_sel[1:0]
    {0xACBD06C,4,4}, //8 :txdac_gain
    {0xACBD06C,3,0}, //9 :txdac_iref_trim[3:0]
    {0xACBD288,10,9}, //10 :txrf_rf_casc_ctrl[1:0]
    {0xACBD0D8,15,15}, //11 :txpa_adptbias_en_LB
    {0xACBD0D8,14,10}, //12 :txpa_adptbias_tune_LB[4:0]
    {0xACBD0D8,9,9}, //13 :txpa_bulk_hr_en_LB
    {0xACBD0D8,8,6}, //14 :txpa_drv_ics_tune_LB[2:0]
    {0xACBD0D8,5,3}, //15 :txpa_drv_vcg_tune_LB[2:0]
    {0xACBD0D8,2,0}, //16 :txpa_pow_ics_tune_LB[2:0]
    {0xACBD144,15,13}, //17 :txpa_pow_vcg_tune_LB[2:0]
    {0xACBD144,12,12}, //18 :txpa_bias_opa_en_LB
    {0xACBD144,11,8}, //19 :txpa_vpmos_tune_LB[3:0]
    {0xACBD144,7,4}, //20 :txpa_vphc_tune_LB[3:0]
    {0xACBD144,3,2}, //21 :txpa_drv_bypass_en_LB[1:0]
    {0xACBD144,1,1}, //22 :txpa_drv_ics_lp_en_LB
    {0xACBD144,0,0}, //23 :txpa_pow_ics_lp_en_LB
    {0xACBD1B0,15,15}, //24 :txpa_adptbias_en
    {0xACBD1B0,14,10}, //25 :txpa_adptbias_tune[4:0]
    {0xACBD1B0,9,9}, //26 :txpa_bulk_hr_en
    {0xACBD1B0,8,5}, //27 :txpa_drv_ics_tune1[3:0]
    {0xACBD1B0,4,1}, //28 :txpa_drv_ics_tune2[3:0]
    {0xACBD21C,15,13}, //29 :txpa_drv_vcg_tune[2:0]
    {0xACBD21C,12,9}, //30 :txpa_pow_ics_tune1[3:0]
    {0xACBD21C,8,5}, //31 :txpa_pow_ics_tune2[3:0]
    {0xACBD21C,4,1}, //32 :txpa_pow_ics_tune3[3:0]
    {0xACBD288,15,13}, //33 :txpa_pow_vcg_tune[2:0]
    {0xACBD288,12,11}, //34 :txpa_drv_bypass_en[1:0]
    {0xACBD2F4,15,12}, //35 :txpa_vpmos_tune[3:0]
    {0xACBD360,15,12}, //36 :txpa_vphc_tune[3:0]
    {0xACBD3CC,15,8}, //37 :txrf_mixer_gain[7:0]
    {0xACBD288,8,0}, //38 :DigGain (dB)
    {0xACBD2F4,11,3}, //39 :txEPSILON[8:0]
    {0xACBD360,11,2}, //40 :txPHI[9:0]
    {0xACBD438,15,4}, //41 :txDIGOFFSETI[11:0]
    {0xACBD4A4,15,4}, //42 :txDIGOFFSETQ[11:0]

	{PHY_RFIP_INVALID,	31, 0},
};

Power_LUT_bit OceanusLiteFmPower_LUT_Baisc_Addr_Table[] = {
    {0xACBD000,15,14}, //0 :txabb_degr[1:0]
    {0xACBD000,13,13}, //1 :txabb_input_res_tieh
    {0xACBD000,12,9}, //2 :txabb_gcw[3:0]
    {0xACBD000,8,7}, //3 :txabb_ibleed_bias_adj[1:0]
    {0xACBD000,6,1}, //4 :txabb_ibleed_ctrl[5:0]
    {0xACBD08C,15,10}, //5 :txabb_lpf_ccal[5:0]
    {0xACBD08C,9,7}, //6 :txabb_lpf2_tune[2:0]
    {0xACBD08C,6,5}, //7 :txabb_bandwidth_sel[1:0]
    {0xACBD08C,4,4}, //8 :txdac_gain
    {0xACBD08C,3,0}, //9 :txdac_iref_trim[3:0]
    {0xACBD348,10,9}, //10 :txrf_rf_casc_ctrl[1:0]
    {0xACBD118,15,15}, //11 :txpa_adptbias_en_LB
    {0xACBD118,14,10}, //12 :txpa_adptbias_tune_LB[4:0]
    {0xACBD118,9,9}, //13 :txpa_bulk_hr_en_LB
    {0xACBD118,8,6}, //14 :txpa_drv_ics_tune_LB[2:0]
    {0xACBD118,5,3}, //15 :txpa_drv_vcg_tune_LB[2:0]
    {0xACBD118,2,0}, //16 :txpa_pow_ics_tune_LB[2:0]
    {0xACBD1A4,15,13}, //17 :txpa_pow_vcg_tune_LB[2:0]
    {0xACBD1A4,12,12}, //18 :txpa_bias_opa_en_LB
    {0xACBD1A4,11,8}, //19 :txpa_vpmos_tune_LB[3:0]
    {0xACBD1A4,7,4}, //20 :txpa_vphc_tune_LB[3:0]
    {0xACBD1A4,3,2}, //21 :txpa_drv_bypass_en_LB[1:0]
    {0xACBD1A4,1,1}, //22 :txpa_drv_ics_lp_en_LB
    {0xACBD1A4,0,0}, //23 :txpa_pow_ics_lp_en_LB
    {0xACBD230,15,15}, //24 :txpa_adptbias_en
    {0xACBD230,14,10}, //25 :txpa_adptbias_tune[4:0]
    {0xACBD230,9,9}, //26 :txpa_bulk_hr_en
    {0xACBD230,8,5}, //27 :txpa_drv_ics_tune1[3:0]
    {0xACBD230,4,1}, //28 :txpa_drv_ics_tune2[3:0]
    {0xACBD2BC,15,13}, //29 :txpa_drv_vcg_tune[2:0]
    {0xACBD2BC,12,9}, //30 :txpa_pow_ics_tune1[3:0]
    {0xACBD2BC,8,5}, //31 :txpa_pow_ics_tune2[3:0]
    {0xACBD2BC,4,1}, //32 :txpa_pow_ics_tune3[3:0]
    {0xACBD348,15,13}, //33 :txpa_pow_vcg_tune[2:0]
    {0xACBD348,12,11}, //34 :txpa_drv_bypass_en[1:0]
    {0xACBD3D4,15,12}, //35 :txpa_vpmos_tune[3:0]
    {0xACBD460,15,12}, //36 :txpa_vphc_tune[3:0]
    {0xACBD4EC,15,8}, //37 :txrf_mixer_gain[7:0]
    {0xACBD348,8,0}, //38 :DigGain (dB)
    {0xACBD3D4,11,3}, //39 :txEPSILON[8:0]
    {0xACBD460,11,2}, //40 :txPHI[9:0]
    {0xACBD578,15,4}, //41 :txDIGOFFSETI[11:0]
    {0xACBD604,15,4}, //42 :txDIGOFFSETQ[11:0]

	{PHY_RFIP_INVALID,	31, 0},
};

extern struct etf_test_config etf_config;


#define ATBM_SPECIAL_FREQ_MAX_LEN		128
static char wifi_freq_buf[ATBM_SPECIAL_FREQ_MAX_LEN]={0};
static char *wifi_freq = "NULL";
module_param(wifi_freq,charp,0644);
MODULE_PARM_DESC(wifi_freq,"wifi freq");
static char spec_oui_buf[256];
static char *spec_oui = "NULL";
module_param(spec_oui,charp,0644);
MODULE_PARM_DESC(spec_oui,"special oui");
static int wifi_tx_pw = 0;
static char wifi_txpw_buf[64]={0};
static char *wifi_txpw = "NULL";
module_param(wifi_txpw,charp,0644);
MODULE_PARM_DESC(wifi_txpw,"wifi tx power");

#if ATBM_GPIO_CONTROL_OLD


static struct atbm_gpio_config atbm_gpio_table[]=
{
	/*{
		.gpio = 4,
		.flags = 0,
		.fun_ctrl = {.base_addr	= 0x1740000C,.start_bit  = 0,.width		= 4,.val = 0,},
		.pup_ctrl = {.base_addr	= 0x1740000C,.start_bit  = 11,.width	= 1,.val = 0,},
		.pdu_ctrl = {.base_addr	= 0x1740000C,.start_bit  = 12,.width	= 1,.val = 0,},
		.dir_ctrl = {.base_addr	= 0x16800028,.start_bit  = 4,.width		= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800024,.start_bit  = 4,.width		= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800020,.start_bit  = 4,.width		= 1,.val = 0,},
	},*/
	{
		.gpio = 20,
		.flags = 0,
		.fun_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 0,.width		= 4,.val = 0,},
		.pup_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 11,.width	= 1,.val = 0,},
		.pdu_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 12,.width	= 1,.val = 0,},
		.dir_ctrl = {.base_addr	= 0x16800028,.start_bit  = 20,.width	= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800024,.start_bit  = 20,.width	= 1,.val = 0,},
		.in_val  = {.base_addr	= 0x16800020,.start_bit  = 20,.width	= 1,.val = 0,},
	},
	{
		.gpio = 21,
		.flags = 0,
		.fun_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 16,.width	= 4,.val = 0,},
		.pup_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 27,.width	= 1,.val = 0,},
		.pdu_ctrl = {.base_addr	= 0x1740002C,.start_bit  = 28,.width	= 1,.val = 0,},
		.dir_ctrl = {.base_addr	= 0x16800028,.start_bit  = 21,.width	= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800024,.start_bit  = 21,.width	= 1,.val = 0,},
		.in_val  = {.base_addr	= 0x16800020,.start_bit  = 21,.width	= 1,.val = 0,},
	},
	{
		.gpio = 22,
		.flags = 0,
		.fun_ctrl = {.base_addr	= 0x17400030,.start_bit  = 0,.width		= 4,.val = 0,},
		.pup_ctrl = {.base_addr	= 0x17400030,.start_bit  = 11,.width	= 1,.val = 0,},
		.pdu_ctrl = {.base_addr	= 0x17400030,.start_bit  = 12,.width	= 1,.val = 0,},
		.dir_ctrl = {.base_addr	= 0x16800028,.start_bit  = 22,.width	= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800024,.start_bit  = 22,.width	= 1,.val = 0,},
		.in_val  = {.base_addr	= 0x16800020,.start_bit  = 22,.width	= 1,.val = 0,},
	},
	{
		.gpio = 23,
		.flags = 0,
		.fun_ctrl = {.base_addr	= 0x17400030,.start_bit  = 16,.width	= 4,.val = 0,},
		.pup_ctrl = {.base_addr	= 0x17400030,.start_bit  = 27,.width	= 1,.val = 0,},
		.pdu_ctrl = {.base_addr	= 0x17400030,.start_bit  = 28,.width	= 1,.val = 0,},
		.dir_ctrl = {.base_addr	= 0x16800028,.start_bit  = 23,.width	= 1,.val = 0,},
		.out_val  = {.base_addr	= 0x16800024,.start_bit  = 23,.width	= 1,.val = 0,},
		.in_val  = {.base_addr	= 0x16800020,.start_bit  = 23,.width	= 1,.val = 0,},
	},
};

#endif //#if ATBM_GPIO_CONTROL_OLD

/**************************************************************************
**
** NAME        atbm_CmdLine_GetToken
**
** PARAMETERS:    *pLine -    current line location to parse.
**
** RETURNS:        the token located. It never be NULL, but can be "\0"
**              *pLine - next line location to parse.
**
** DESCRIPTION    Locate the next token from a cli.
**
**************************************************************************/
char * atbm_CmdLine_GetToken(char ** pLine)
{
    char *    str;
    char *    line;
    char ch;

    line = *pLine;

    /* escape white space */
    ch = line[0];
    while(ch != 0)
    {
        /* CmdLine_GetLine() has already replaced '\n' '\r' with 0 */
        if ( (ch == ' ') || (ch == ',') || (ch == '\t') ||(ch == ':'))
        {
            line++;
            ch = line[0];
            continue;
        }
        break;
    }

    str = line;
    while(ch != 0)
    {
        if ( (ch == ' ') || (ch == ',') || (ch == '\t')||(ch == ':') )
        {
            line[0] = 0;
            /* CmdLine_GetLine() has replaced '\n' '\r' with 0, so we can do line++ */
            line++;
            break;
        }
        line++;
        ch = line[0];
    }

    *pLine = line;

    return str;
}
int atbm_CmdLine_GetHex(char **pLine, unsigned int  *pDword)
{
    char *  str;
    char *  str0;
    int     got_hex;
    unsigned int  d = 0;

    str = atbm_CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return 0;
    }

    str0 = str;
    got_hex = 0;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
        if (ch >= '0' && ch <= '9')
        {
            d = (d<<4) | (ch - '0');
        }
        else if (ch >= 'a' && ch <= 'f')
        {
            d = (d<<4) | (ch - 'a' + 10);
        }
        else if (ch >= 'A' && ch <= 'F')
        {
            d = (d<<4) | (ch - 'A' + 10);
        }
        else
        {
            got_hex = 0;
            break;
        }
        got_hex = 1;
        str++;
    }
    if (got_hex)
    {
        *pDword = d;
    }
    else
    {
        atbm_printk_wext("Invalid hexdecimal: %s\n", str0);
    }

    return got_hex;
}
int atbm_CmdLine_GetSignInteger(char **pLine, int *pDword)
{
    char *  str;
    char *  str0;
    int     got_int;
	int negativeFlag = 0;
    int  d = 0;

    str = atbm_CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return 0;
    }

    str0 = str;
    got_int = 0;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
		if((ch == '-') && (str0 == str))
		{
			negativeFlag = -1;
            str++;
		}else if (ch >= '0' && ch <= '9')
        {
            d = d*10 + (ch - '0');
            got_int = 1;
            str++;
        }
        else
        {
            got_int = 0;
            break;
        }
    }
    if (got_int)
    {
    	if (negativeFlag < 0)
        	*pDword = d * negativeFlag;
    	else
    		*pDword = d;
    }
    else
    {
        atbm_printk_err("Invalid unsigned decimal: %s\n", str0);
    }

    return got_int;
}

int atbm_CmdLine_String2SignInteger(char *pStr)
{
    bool isNegative = false;
    int index = 0;
    int result = 0;

    if (pStr == NULL || pStr[0] == '\0') {
        return 0;
    }


    if (pStr[0] == '-') {
        isNegative = true;
		index = 1;
    }


    while (pStr[index] != '\0') {
        int digit = pStr[index] - '0';
        result = result * 10 + digit;
        index++;
    }

    if (isNegative) {
        result = -result;
    }

    return result;
}


/**************************************************************************
**
** NAME        atbm_CmdLine_GetInteger
**
** PARAMETERS:  *pLine - the current line location to parse.
**
** RETURNS:        TRUE if the next token is an unsigned decimal integer.
**              *pDword - the integer returned. Unchanged if return FALSE.
**              *pLine - next line location to parse.
**
** DESCRIPTION    Read an unsigned decimal integer from a cli.
**
**************************************************************************/
int atbm_parse_positive_coeff_x1000(const char *str, u32 *out)
{
	u32 int_part = 0;
	u32 frac_part = 0;
	int frac_digits = 0;
	int has_dot = 0;
	const char *p;

	if (!str || !*str || !out)
		return -EINVAL;

	for (p = str; *p; p++) {
		if (*p >= '0' && *p <= '9') {
			if (!has_dot) {
				int_part = int_part * 10 + (*p - '0');
			} else {
				if (frac_digits >= 3)
					return -EINVAL;
				frac_part = frac_part * 10 + (*p - '0');
				frac_digits++;
			}
		} else if (*p == '.' && !has_dot) {
			has_dot = 1;
		} else {
			return -EINVAL;
		}
	}

	while (frac_digits < 3) {
		frac_part *= 10;
		frac_digits++;
	}

	*out = int_part * 1000 + frac_part;
	if (*out < 0)
		return -EINVAL;

	return 0;
}

int atbm_CmdLine_GetInteger(char **pLine, unsigned int *pDword)
{
    char *  str;
    char *  str0;
    int     got_int;
    unsigned int  d = 0;

    str = atbm_CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return -1;
    }

    str0 = str;
    got_int = 0;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
        if (ch >= '0' && ch <= '9')
        {
            d = d*10 + (ch - '0');
            got_int = 1;
            str++;
        }
        else
        {
            got_int = 0;
            break;
        }
    }
    if (got_int)
    {
        *pDword = d;
    }
    else
    {
        atbm_printk_wext("Invalid unsigned decimal: %s\n", str0);
    }

    return got_int;
}

char *atbm_CmdLine_strtok_V2(char* str, const char *delimit)
{
    static char *tmp = NULL;
    char *ret = NULL;
	char *p = NULL;
	int i;

    if(delimit == NULL){
		return str;
	}

    if(str != NULL){
		tmp = str;
	}

    if(tmp == NULL){
		return NULL;
	}

    ret = tmp;
    p = strstr(tmp, delimit);
    if(p != NULL){
        tmp = p + strlen(delimit);
        for(i = 0; i < strlen(delimit); i ++){
            *(p + i) = '\0';
        }
    }
	else{
        tmp = NULL;
    }
    return ret;
}

unsigned char atbm_char2Hex(const char chart)
{
	unsigned char ret = 0;
	if((chart>='0')&&(chart<='9')){
		ret = chart-'0';
	}else if((chart>='a')&&(chart<='f')){
		ret = chart - 'a'+0x0a;
	}else if((chart>='A')&&(chart<='F')){
		ret = chart - 'A'+0x0a;
	}
	return ret;
}

/*
Func: atbm_str2mac
Param:
	str->string format of MAC address
	i.e. 00:11:22:33:44:55
Return:
	error -1
	OK 0
*/
int atbm_str2mac(char *dst_mac, char *src_str)
{
	int i;

	if(dst_mac == NULL || src_str == NULL)
		return -1;

	for(i=0; i<6; i++){
		dst_mac[i] = (atbm_char2Hex(src_str[i*3]) << 4) + (atbm_char2Hex(src_str[i*3 + 1]));
		atbm_printk_wext("atbm_str2mac: %x\n", dst_mac[i]);
	}

	return 0;
}


void atbm_set_special_oui(struct atbm_common *hw_priv, char *pdata, int len)
{
    memset(spec_oui_buf, 0, 256);
    memcpy(spec_oui_buf, pdata, len);
    spec_oui = spec_oui_buf;
}

int atbm_cronus_init_cfg_rate_power(void)
{
	int i = 0;
	atbm_printk_always("use default power\n");
	memset(rate_txpower_cfg, 0, sizeof(rate_txpower_cfg));
	for(i=0;i<sizeof(MCS_LUT_20M_Cronus)/sizeof(MCS_LUT_20M_Cronus[0]);i++)
		HW_WRITE_REG_BIT(RFIP_CRONUS_MCS_LUT_BASE_ADDR+0x10+(i<<2), 7, 0, (u32)MCS_LUT_20M_Cronus[i]);
	for(i=0;i<sizeof(MCS_LUT_40M_Cronus)/sizeof(MCS_LUT_40M_Cronus[0]);i++)
		HW_WRITE_REG_BIT(RFIP_CRONUS_MCS_LUT_BASE_ADDR+0xA0+(i<<2), 7, 0, (u32)MCS_LUT_40M_Cronus[i]);

	return 0;
}

/*
	cronuslite MCS9~MCS11 power is 0x40, which is 16dB
	demeter 20M MCS9~MCS11 power is 0x3c, which is 15dB
*/
void atbm_get_20M_power_mcs_lut(struct atbm_common *hw_priv, s8 *pMcsLut)
{
	if(pMcsLut == NULL)
		return;

	memcpy(pMcsLut, &MCS_LUT_20M[0], POW_20M_MAX);
	if(IS_DEMETER(hw_priv->chip_id))
	{
		pMcsLut[18] = 0x3C;//VHT MCS9
		pMcsLut[28] = 0x3C;//SU MCS9
		pMcsLut[29] = 0x3C;//SU MCS10
		pMcsLut[30] = 0x3C;//SU MCS11
	}
}

/*
	cronuslite MCS9~MCS11 power is 0x40, which is 16dB
	demeter/oceanus 40M MCS9~MCS11 power is 0x38, which is 14dB
*/
void atbm_get_40M_power_mcs_lut(struct atbm_common *hw_priv, s8 *pMcsLut)
{
	if(pMcsLut == NULL)
		return;

	memcpy(pMcsLut, &MCS_LUT_40M[0], POW_40M_MAX);
	if(IS_CRONUS_LITE(hw_priv->chip_id))
	{
		pMcsLut[18] = 0x40;//VHT MCS9
		pMcsLut[28] = 0x40;//SU MCS9
		pMcsLut[29] = 0x40;//SU MCS10
		pMcsLut[30] = 0x40;//SU MCS11
	}
	else if(IS_DEMETER(hw_priv->chip_id))
	{
		pMcsLut[18] = 0x38;//VHT MCS9
		pMcsLut[28] = 0x38;//SU MCS9
		pMcsLut[29] = 0x38;//SU MCS10
		pMcsLut[30] = 0x38;//SU MCS11
	}
}

int atbm_init_cfg_rate_power(struct atbm_common *hw_priv)
{
	//target_power[0]:0:2.4G;1:5G;
	//target_power[1]:0:20M;1:40M;
	//target_power[2]:power target
	//2.4G:
	//20M:11b 1M~11ax mcs11  summary 33
	//40M:11g 6M~11ax mcs11  summary 31
	//5G:
	//20M:11g 6M~11ax mcs11  summary 31
	//40M:11g 6M~11ax mcs11  summary 31
	u8 u8_target_power[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	u8 u8_target_power_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	s8 mcs_lut_20m_real[OFDM_20M_INDEX_MAX] = {0};
	s8 mcs_lut_40m_real[OFDM_40M_INDEX_MAX] = {0};

	if(IS_CRONUS_LITE((hw_priv->chip_id))||
		(IS_DEMETER(hw_priv->chip_id)))
	{
		atbm_get_20M_power_mcs_lut(hw_priv, mcs_lut_20m_real);
		atbm_get_40M_power_mcs_lut(hw_priv, mcs_lut_40m_real);
#if SET_TXPOWER_SUPPORT_VHT_2G4
		//cronus lite support 11ac
		//20M:rate_txpower[1]~rate_txpower[33] 33=11b(2)+11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[34]~rate_txpower[64] 31=11gn(9)+11ac(10)+11ax(12)
		//20M

		memcpy(&u8_target_power[1], &mcs_lut_20m_real[0], POW_20M_MAX);
		memcpy(&u8_target_power[POW_20M_MAX+1], &mcs_lut_40m_real[0], POW_40M_MAX);

		wsm_set_rate_power(hw_priv, u8_target_power, 0);

#else
		//cronus lite not support 11ac
		//20M:rate_txpower[1]~rate_txpower[23]
		//40M:rate_txpower[24]~rate_txpower[44]
		//20M

		memcpy(&u8_target_power[1], &mcs_lut_20m_real[0], 11);
		memcpy(&u8_target_power[12], &mcs_lut_20m_real[21], 12);
		memcpy(&u8_target_power[POW_20M_MAX_NO_AC+1], &mcs_lut_40m_real[0], 9);
		memcpy(&u8_target_power[POW_20M_MAX_NO_AC+1+11], &mcs_lut_40m_real[19], 12);

		wsm_set_rate_power(hw_priv, u8_target_power, 0);

#endif //#if SET_TXPOWER_SUPPORT_VHT_2G4
	}
	else if(IS_OCEANUS(hw_priv->chip_id))
	{
		//---------------------------------------------------Oceanus 2.4G
		///20M:rate_txpower[1]~rate_txpower[33] 33=11b(2)+11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[34]~rate_txpower[64] 31=11gn(9)+11ac(10)+11ax(12)
		//20M

		memcpy(&u8_target_power[1], &MCS_LUT_20M[0], POW_20M_MAX);
		memcpy(&u8_target_power[POW_20M_MAX+1], &MCS_LUT_40M[0], POW_40M_MAX);
		wsm_set_rate_power(hw_priv, u8_target_power, 0);

		//---------------------------------------------------Oceanus 5G
		//20M:rate_txpower[1]~rate_txpower[31] 31=11gn(9)+11ac(10)+11ax(12)
		//40M:rate_txpower[32]~rate_txpower[62] 31=11gn(9)+11ac(10)+11ax(12)

		memcpy(&u8_target_power_5g[1], &MCS_LUT_20UL_OFDM_5G[2], POW_20M_5G_MAX);
		memcpy(&u8_target_power_5g[POW_20M_5G_MAX+1], &MCS_LUT_40M_OFDM_5G[0], POW_40M_5G_MAX);

		wsm_set_rate_power(hw_priv, u8_target_power_5g, 1);
	}
	else if(IS_OCEANUS_LITE(hw_priv->chip_id))
	{
		//---------------------------------------------------Oceanus lite 2.4G
		//rate_txpower arrary:
		//20M:rate_txpower[1]~rate_txpower[40] 40=11b(2)+11g(8)+11n(8)+11ac(10)+11ax(12)
		//40M:rate_txpower[41]~rate_txpower[70] 30=11n(8)+11ac(10)+11ax(12)

		memcpy(&u8_target_power[1], &MCS_LUT_20M_OFDM_NEW[0], POW_20M_MAX_NEW);
		memcpy(&u8_target_power[POW_20M_MAX_NEW+1], &MCS_LUT_40M_OFDM_NEW[8], POW_40M_MAX_NEW);

		wsm_set_rate_power(hw_priv, u8_target_power, 0);

		//---------------------------------------------------Oceanus lite 5G
		//rate_txpower arrary:
		//20M:rate_txpower[1]~rate_txpower[38] 38=11g(8)+11n(8)+11ac(10)+11ax(12)
		//40M:rate_txpower[39]~rate_txpower[68] 30=11n(8)+11ac(10)+11ax(12)

		memcpy(&u8_target_power_5g[1], &MCS_LUT_20UL_OFDM_5G_NEW[2], POW_20M_5G_MAX_NEW);
		memcpy(&u8_target_power_5g[POW_20M_5G_MAX_NEW+1], &MCS_LUT_40M_OFDM_5G_NEW[8], POW_40M_5G_MAX_NEW);

		wsm_set_rate_power(hw_priv, u8_target_power_5g, 1);
	}

	return 0;
}

/*
'PowerIndex' is absolute index of all tx power LUTs, BLE: 0~3, DSSS: 4~5, OFDM 20M: 6~15, OFDM 40M: 16~25
*/
void  atbm_ETF_OceanusChip_PHY_RF_TX_Force_Set(u8 SrcPowerIndex, bool TxForceEn)
{
	u32 regval = 0;
	u32 SrcOffset = 0;
	u32 SrcAddr = 0;
	u32 DstOffset = 0;
	u32 DstAddr = 0;
	u32 idx = 0;
    u8 ForcePowerIndex = 0x1A;
    u32 params_tx_force_en = 0;
    Power_LUT_bit *pTxPowLutBaseAddr = (Power_LUT_bit *)OceanusPower_LUT_Baisc_Addr_Table;

	if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id())){
		pTxPowLutBaseAddr = (Power_LUT_bit *)OceanusLiteFmPower_LUT_Baisc_Addr_Table;
		ForcePowerIndex = 0x22;
		HW_WRITE_REG_BIT(0xACB8904,6,1,ForcePowerIndex);//params_tx_force_idx     ACB8904 U(6,0)  6:1
	}
	else{
		pTxPowLutBaseAddr = (Power_LUT_bit *)OceanusPower_LUT_Baisc_Addr_Table;
		ForcePowerIndex = 0x1A;
		HW_WRITE_REG_BIT(0xACB8904,5,1,ForcePowerIndex);//params_tx_force_idx     ACB8904 U(5,0)  5:1
	}

    params_tx_force_en = HW_READ_REG_BIT(0xACB8904,0,0); //params_tx_force_en

    if(TxForceEn || (1 == params_tx_force_en))
    {
        HW_WRITE_REG_BIT(0xACB8904,0,0,0x00); //params_tx_force_en
    }

	SrcOffset = (SrcPowerIndex<<2); //PowerIndex is absolute index of all tx power LUTs
    DstOffset = (ForcePowerIndex<<2);

    if(DstOffset != SrcOffset)
    {
    	while(pTxPowLutBaseAddr->addr != PHY_RFIP_INVALID)
    	{
    	    SrcAddr = pTxPowLutBaseAddr->addr + SrcOffset;
            DstAddr = pTxPowLutBaseAddr->addr + DstOffset;
            regval = HW_READ_REG_BIT(SrcAddr,pTxPowLutBaseAddr->endBit,pTxPowLutBaseAddr->startBit);
    		//int gain = N_BIT_TO_SIGNED_32BIT(regval, 8);
    		if(OCEANUS_TXPOW_LUT_DIGGAIN == idx)
    		{
				if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
					regval = 0x39;
				else
    				regval = 0x71;//pow(10.0,(gain/4/20.0))*pow(2.0,6);//dB to linear
    		}

    		//CS_PRINT("0x%x[%d:%d]=%x  --> ", SrcAddr,pTxPowLutBaseAddr->endBit,pTxPowLutBaseAddr->startBit, regval);

    		//CS_PRINT("0x%x[%d:%d]\n", DstAddr,pTxPowLutBaseAddr->endBit,pTxPowLutBaseAddr->startBit);

    		HW_WRITE_REG_BIT(DstAddr,pTxPowLutBaseAddr->endBit,pTxPowLutBaseAddr->startBit,regval);
    		pTxPowLutBaseAddr++;
    		idx++;
    	}
    }

    if(TxForceEn || (1 == params_tx_force_en))
    {
        HW_WRITE_REG_BIT(0xACB8904,0,0,0x01); //params_tx_force_en
    }
}

Power_LUT_bit Power_LUT_force_Addr[] = {
	{0xACB8910,  6, 0}, 	//txPAPOWERTRIM
	{0xACB8900,  12, 4},	//DigGain (dB)
	{0xACB8910,  24, 20},	//txpa_adptbias_tune
	{0xACB8910,  19, 19},	//txpa_adptbias_en
	{0xACB8910,  18, 16},  //txPAPOWICSTUNE
	{0xACB8ADC,  3, 2}, //	txpa_driver_cell_select
	{0xACB8910,  15, 10},  //txPAVPMOSTUNE
	{0xACB8900,  22, 13},  //PpaGain
	{0xACB8910,  9, 7}, //	txPADRIVERBIASCURRENTTRIM
	{0xACB8910,  25,25},		// txpa_bulk_hr_en
	{0xACB8910,  31, 29},  //txpa_drv_vcg_tune
	{0xACB8910,  28, 26},  //txpa_pow_vcg_tune
	{0xACB8ADC,  13, 10},  //txpa_power_dynamic_bias
	{0xACB8ADC,  9, 6}, //	txpa_driver_dynamic_bias
	{0xACB8ADC,  5,5},		// txpa_power_dynamic_bias_en
	{0xACB8ADC,  4,4},		// txpa_driver_dynamic_bias_en
	{0xACB8ADC,  1,1},		// txpa_driver_lowr
	{0xACB8ADC,  0,0},		// txpa_mixer_lowr
	{0xACB8914,  0,0},		// txdac_gain
	{0xACB8914,  11, 7},	//txabb_lpf_ccal
	{0xACB8914,  12,12},		// txabb_bandwidth_sel
	{0xACB8914,  19, 13},  //txpa_drvstg_pup
	{0xACB8914,  6, 1}, //	txabb_ibleed_ctrl
	{0xACB890c,  25, 24},  //rf_reserved_00 (txpa_drv_bypass_en)
	{0xACB8904,  21, 12},  //txEPSILON
	{0xACB8908,  9, 0}, //	txPHI
	{0xACB890c,  11, 0},	//txDIGOFFSETI
	{0xACB890c,  23, 12},  //txDIGOFFSETQ
	{PHY_RFIP_INVALID,	31, 0},
};
Power_LUT_bit Power_LUT_Basic_Addr[] = {
	{0xACBD000, 25, 19},//txPAPOWERTRIM
	{0xACBD000, 17, 11},//DigGain
	{0xACBD000, 10, 6},//txpa_adptbias_tune
	{0xACBD000, 5, 5},//txpa_adptbias_en
	{0xACBD000, 4, 2},//txPAPOWICSTUNE
	{0xACBD000, 1, 0},//txpa_driver_cell_select
	{0xACBD070, 25, 20},//txPAVPMOSTUNE
	{0xACBD070, 19, 10},//PpaGain
	{0xACBD070, 9, 7},//txPADRIVERBIASCURRENTTRIM
	{0xACBD070, 6, 6},//txpa_bulk_hr_en
	{0xACBD070, 5, 3},//txpa_drv_vcg_tune
	{0xACBD070, 2, 0},//txpa_pow_vcg_tune
	{0xACBD0E0, 25, 22},//txpa_power_dynamic_bias
	{0xACBD0E0, 21, 18},//txpa_driver_dynamic_bias
	{0xACBD0E0, 17, 17},//txpa_power_dynamic_bias_en
	{0xACBD0E0, 16, 16},//txpa_driver_dynamic_bias_en
	{0xACBD0E0, 15, 15},//txpa_driver_lowr
	{0xACBD0E0, 14, 14},//txpa_mixer_lowr
	{0xACBD0E0, 13, 13},//txdac_gain
	{0xACBD0E0, 12, 8},//txabb_lpf_ccal
	{0xACBD0E0, 7, 7},//txabb_bandwidth_sel
	{0xACBD0E0, 6, 0},//txpa_drvstg_pup
	{0xACBD150, 25, 20},//txabb_ibleed_ctrl
	{0xACBD1C0, 25, 24},//rf_reserved_00
	{0xACBD150, 19, 10},//txEPSILON
	{0xACBD150, 9, 0},//txPHI
	{0xACBD1C0, 23, 12},//txDIGOFFSETI
	{0xACBD1C0, 11, 0},//txDIGOFFSETQ
	{PHY_RFIP_INVALID,	31, 0},
};


void  atbm_cronus_PHY_RF_TX_Cal_Force_Set(u8 PowerIndex, Power_LUT_bit *pforcetable, Power_LUT_bit *pMemoryGainTable)
{
	u32 regval = 0;
	u32 AddrOffset = 0;
	u32 idx = 0;
	AddrOffset = (PowerIndex<<2);


	while(pMemoryGainTable->addr != PHY_RFIP_INVALID)
	{
		regval = HW_READ_REG_BIT(pMemoryGainTable->addr+AddrOffset,pMemoryGainTable->endBit,pMemoryGainTable->startBit);

		if(idx == 1)
		{
			regval = 0x65;//pow(10.0,(regval/4/20.0))*pow(2.0,6);//dB to linear
		}

		HW_WRITE_REG_BIT(pforcetable->addr,pforcetable->endBit,pforcetable->startBit,regval);
		pMemoryGainTable++;
		pforcetable++;
		idx++;
	}
}

void atbm_ETF_SingleToneEnable(void)
{
	//0 不发单频； 1 发tone1； 2 发tone2； 3 发tone1 + tone2
	HW_WRITE_REG_BIT(0xACB8998, 1, 0, 1);   //params_operative_mode


	//HW_WRITE_REG_BIT(0xACB899C, 6, 0, 0xa);  //f_leakage
	//HW_WRITE_REG_BIT(0xACB899C, 13, 7, 0x10); //f_tone
	//HW_WRITE_REG_BIT(0xACB899C, 20, 14, 4); //f_image
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
	{
		HW_WRITE_REG_BIT(0xACB8A00, 11, 0,  0); //tone1STEP, value*312.5k = fc
		HW_WRITE_REG_BIT(0xACB8A00, 23, 12, 0); //tone2STEP, value*312.5k = fc
		HW_WRITE_REG_BIT(0xACB8A04, 11, 0,  0); //tone1DELTAI,
		HW_WRITE_REG_BIT(0xACB8A04, 23, 12, 0); //tone1DELTAQ,
		HW_WRITE_REG_BIT(0xACB8A08, 11, 0,  0); //tone2DELTAI,
		HW_WRITE_REG_BIT(0xACB8A08, 23, 12, 0); //tone2DELTAQ,
		HW_WRITE_REG_BIT(0xACB8A0C, 2, 0, 2); //tone1AMPI
		HW_WRITE_REG_BIT(0xACB8A0C, 5, 3, 2); //tone1AMPQ
		HW_WRITE_REG_BIT(0xACB8A10, 2, 0, 2); //tone2AMPI
		HW_WRITE_REG_BIT(0xACB8A10, 5, 3, 2); //tone2AMPQ

		atbm_cronus_PHY_RF_TX_Cal_Force_Set(15, Power_LUT_force_Addr, Power_LUT_Basic_Addr);

		// force tx enable
		HW_WRITE_REG_BIT(0xACB8004, 21, 20, 1);	//Tx RF enable control selection
		HW_WRITE_REG_BIT(0xACB8004, 16, 16, 1);	//Tx RF enable
		HW_WRITE_REG_BIT(0xACB8004, 10, 10, 1); //Tx Force On mode
		HW_WRITE_REG_BIT(0xACB8900, 3, 3, 1); 	//params_tx_force_en
	}
	else
	{
		HW_WRITE_REG_BIT(0xACB8A00, 11, 0,  0); //tone1STEP, value*312.5k = fc
		HW_WRITE_REG_BIT(0xACB8A00, 23, 12, 0); //tone2STEP, value*312.5k = fc

		HW_WRITE_REG_BIT(0xACB8A04, 11, 0,  0); //tone1DELTAI,
		HW_WRITE_REG_BIT(0xACB8A08, 11, 0,  0); //tone2DELTAI,
		HW_WRITE_REG_BIT(0xACB8A0C, 2, 0, 2); //tone1AMPI
		HW_WRITE_REG_BIT(0xACB8A10, 2, 0, 2); //tone2AMPI


		atbm_ETF_OceanusChip_PHY_RF_TX_Force_Set(13,true);//10dBm
	/***********************************************************************
	ApbSel_TxRfEnable(ACB8004 [22:21]) set to be 0x02 to send Tone.
	If ApbSel_TxRfEnable(ACB8004 [22:21]) set to be 0x01 for sending Tone,
	params_TxRfEnable_use_old_design(ACB866C [18]) need to be 1.
	************************************************************************/
		HW_WRITE_REG_BIT(0xACB8004, 22, 21, 2); //Tx RF enable control selection
		HW_WRITE_REG_BIT(0xACB8004, 17, 17, 1); //Tx RF enable
		HW_WRITE_REG_BIT(0xACB8004, 11, 11, 1); //Tx Force On mode
	}

}

void atbm_ETF_SingleToneDisable(void)
{
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
	{
		//force tx disable
		HW_WRITE_REG_BIT(0xACB8004, 21, 20, 0);
		HW_WRITE_REG_BIT(0xACB8004, 16, 16, 0);
		HW_WRITE_REG_BIT(0xACB8004, 10, 10, 0);
		HW_WRITE_REG_BIT(0xACB8900, 3, 3, 0);
	}
	else
	{
		HW_WRITE_REG_BIT(0xACB8004, 22, 21, 0); //Tx RF enable control selection
		HW_WRITE_REG_BIT(0xACB8004, 17, 17, 0); //Tx RF enable
		HW_WRITE_REG_BIT(0xACB8004, 11, 11, 0); //Tx Force On mode

		HW_WRITE_REG_BIT(0xACB8998, 1, 0, 0);   //params_operative_mode
	}

}



int atbm_DCXOCodeWrite(struct atbm_common *hw_priv,int data)
{
#ifndef SPI_BUS
	u32 uiRegData = 0;
	u32 dcxoMask = 0x7f;

	if(IS_DEMETER(hw_priv->chip_id))
		dcxoMask = 0x3f;

	atbm_direct_read_reg_32(hw_priv, DCXO_TRIM_REG, &uiRegData);
	//hw_priv->sbus_ops->sbus_read_sync(hw_priv->sbus_priv,DCXO_TRIM_REG,&uiRegData,4);
	uiRegData &= ~dcxoMask;

	uiRegData |= (data&dcxoMask);

	atbm_direct_write_reg_32(hw_priv, DCXO_TRIM_REG, uiRegData);
	//hw_priv->sbus_ops->sbus_write_sync(hw_priv->sbus_priv,DCXO_TRIM_REG,&uiRegData,4);
#endif
	return 0;
}

u8 atbm_DCXOCodeRead(struct atbm_common *hw_priv)
{
#ifndef SPI_BUS

	u32 uiRegData = 0;
	u8 dcxo = 0;
	u32 dcxoMask = 0x7f;
	//u8 dcxo_hi,dcxo_low;

	if(IS_DEMETER(hw_priv->chip_id))
		dcxoMask = 0x3f;

	atbm_direct_read_reg_32(hw_priv, DCXO_TRIM_REG, &uiRegData);
	dcxo = uiRegData&dcxoMask;

	return dcxo;
#else
	return 0;
#endif
}



u32 atbm_efuse_read_chip_flag(struct atbm_common *hw_priv)
{
	int byteIndex = 0;
	u32 value = 0;
	u8 buff[4] = {0};

	for (byteIndex = 0; byteIndex < 3; byteIndex++)
	{
		atbm_efuse_read_byte(hw_priv,byteIndex, &value);
		buff[byteIndex] = value;
	}

	memcpy(&value, buff, 3);

	/*
		bit12:valid = 1
		bit13:ble,0:support;1:not support
		bit14:40M,0:support;1:not support
		bit15:LDPC,0:support;1:not support

		bit16:reserved
		bit17:reserved
	*/
	value = (value >> 12);
	value &= 0x3F;

	return value;
}


//get chip crystal type
u32 atbm_get_chip_crystal_type(struct atbm_common *hw_priv)
{
#ifndef SPI_BUS
	u32 crystal_type = 0;
	int ret = -1;

	ret = wsm_get_crystal_type(hw_priv, &crystal_type, 0);
	if(ret)
	{
		atbm_printk_err("%s fail,ret=%d\n", __func__, ret);
	}
	etf_config.chip_crystal_type = crystal_type;
	atbm_printk_always("crystal:%d\n",etf_config.chip_crystal_type);
	return etf_config.chip_crystal_type;
#else
	return 0;
#endif
}


static bool atbm_chip_work_on_5g(void)
{
    if((IS_OCEANUS(atbm_hw_priv_chip_id()))||
		(IS_OCEANUS_LITE(atbm_hw_priv_chip_id())))
    {
        u32 txrf_rf_bandsel = 0;
        txrf_rf_bandsel = HW_READ_REG_BIT(0x0ACC0028, 22, 22); //txrf_rf_bandsel
        return ((1 == txrf_rf_bandsel)?(true):(false));
    }
    else
    {
        return false;
    }
}

/*
* McsOffset: the return value of 'atbm_Get_MCS_LUT_Offset_Index'
* Return: the base pointer to one MCS LUT
*/
s8 *atbm_oceanus_mcs_lut_get(int bw)
{
    s8 *pMcsLut = NULL;
    if(atbm_chip_work_on_5g())
    {
        if(bw == 0)
            pMcsLut = (s8 *)MCS_LUT_20UL_OFDM_5G;
        else
            pMcsLut = (s8 *)MCS_LUT_40M_OFDM_5G;
    }
    else
    {
        if(bw == 0)
            pMcsLut = (s8 *)MCS_LUT_20M;
        else
           pMcsLut = (s8 *)MCS_LUT_40M;
    }
    return pMcsLut;
}

/*
* McsOffset: the return value of 'atbm_Get_MCS_LUT_Offset_Index'
* Return: the base pointer to one MCS LUT
*/
s8 *atbm_oceanus_lite_mcs_lut_get(int bw)
{
    s8 *pMcsLut = NULL;
    if(atbm_chip_work_on_5g())
    {
        if(bw == 0)
            pMcsLut = (s8 *)MCS_LUT_20UL_OFDM_5G_NEW;
        else
            pMcsLut = (s8 *)MCS_LUT_40M_OFDM_5G_NEW;
    }
    else
    {
        if(bw == 0)
            pMcsLut = (s8 *)MCS_LUT_20M_OFDM_NEW;
        else
           pMcsLut = (s8 *)MCS_LUT_40M_OFDM_NEW;
    }
    return pMcsLut;
}


/*
* McsOffset: the return value of 'atbm_Get_MCS_LUT_Offset_Index'
*/
static void atbm_oceanus_one_mcs_target_save(int bw,int McsOffset,int power_target)
{
    if(atbm_chip_work_on_5g())
    {
        if(bw == 0)
            MCS_LUT_20UL_OFDM_5G[McsOffset-BLE_MCS_LUT_NUM] = (s8)power_target;
        else
            MCS_LUT_40M_OFDM_5G[McsOffset-OFDM_40M_OFFSET] = (s8)power_target;
    }
    else
    {
        if(bw == 0)
            MCS_LUT_20M[McsOffset-BLE_MCS_LUT_NUM] = (s8)power_target;
        else
           MCS_LUT_40M[McsOffset-OFDM_40M_OFFSET] = (s8)power_target;
    }
}

/*
* McsOffset: the return value of 'atbm_Get_MCS_LUT_Offset_Index'
*/
static void atbm_oceanus_lite_one_mcs_target_save(int bw,int McsOffset,int power_target)
{
    if(atbm_chip_work_on_5g())
    {
        if(bw == 0)
            MCS_LUT_20UL_OFDM_5G_NEW[McsOffset-BLE_MCS_LUT_NUM] = (s8)power_target;
        else
            MCS_LUT_40M_OFDM_5G_NEW[McsOffset-OFDM_40M_OFFSET_NEW] = (s8)power_target;
    }
    else
    {
        if(bw == 0)
            MCS_LUT_20M_OFDM_NEW[McsOffset-BLE_MCS_LUT_NUM] = (s8)power_target;
        else
           MCS_LUT_40M_OFDM_NEW[McsOffset-OFDM_40M_OFFSET_NEW] = (s8)power_target;
    }
}

int atbm_set_target_power(int mode,int rateIndex,int bw,int power)
{
	int power_target = 0;
	u32 mcsLUTAddr = 0;
	int index = 0;
	int wifi_mode = 0;
	int ofdm_mode = 0;
	int rateMin = 0;
	int rateMax = 0;
	int neg = 0;

	power = (power * 4);

	if(neg)
		power = 0 - power;

	switch(mode){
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
			wifi_mode  = ATBM_WIFI_MODE_OFDM;
			ofdm_mode = ATBM_WIFI_OFDM_MD_MM;
			rateMin = 0;
			rateMax = 7;
			atbm_printk_err("Invalid mode ,%d\n",mode);
			return -1;
	}

	if((rateIndex < rateMin) || (rateIndex > rateMax)){
		atbm_printk_err("Invalid rate index:rateIndex[%d],range[%d,%d]\n",rateIndex,rateMin,rateMax);
		return -1;
	}

	bw = bw?1:0;
	mcsLUTAddr = atbm_Get_MCS_LUT_Addr(wifi_mode, ofdm_mode, bw, rateIndex);
	index = atbm_Get_MCS_LUT_Offset_Index(wifi_mode, ofdm_mode, bw, rateIndex);

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
	{
		if(bw == 0)
			power_target = MCS_LUT_20M_delta_mode_Cronus[index] + MCS_LUT_20M_delta_bw_Cronus[index] + power;
		else
			power_target = MCS_LUT_40M_delta_mode_Cronus[index-CRONUS_OFDM_40M_OFFSET] + MCS_LUT_40M_delta_bw_Cronus[index-CRONUS_OFDM_40M_OFFSET] + power;

		if(power_target > WIFI_POWER_TARGET_MAX*4)
			power_target = WIFI_POWER_TARGET_MAX*4;

		HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_target);//function register
		if(bw == 0)
			MCS_LUT_20M_Modify_Cronus[index] = power;
		else
			MCS_LUT_40M_Modify_Cronus[index-CRONUS_OFDM_40M_OFFSET] = power;
	}
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
	{
		if(bw == 0)
			power_target = MCS_LUT_20M_delta_mode_NEW[index-BLE_MCS_LUT_NUM] + MCS_LUT_20M_delta_bw_NEW[index-BLE_MCS_LUT_NUM] + power;
		else
			power_target = MCS_LUT_40M_delta_mode_NEW[index-OFDM_40M_OFFSET_NEW] + MCS_LUT_40M_delta_bw_NEW[index-OFDM_40M_OFFSET_NEW] + power;

		if(power_target > WIFI_POWER_TARGET_MAX*4)
			power_target = WIFI_POWER_TARGET_MAX*4;
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_target);//function register
		else
			HW_WRITE_REG_BIT(mcsLUTAddr, 15, 8, (u32)power_target);//function register
		//atbm_printk_always("mcsLUTAddr=0x%x\n", mcsLUTAddr);
		atbm_oceanus_lite_one_mcs_target_save(bw,index,power);
	}
	else
	{
		if(bw == 0)
			power_target = MCS_LUT_20M_delta_mode[index-BLE_MCS_LUT_NUM] + MCS_LUT_20M_delta_bw[index-BLE_MCS_LUT_NUM] + power;
		else
			power_target = MCS_LUT_40M_delta_mode[index-OFDM_40M_OFFSET] + MCS_LUT_40M_delta_bw[index-OFDM_40M_OFFSET] + power;

		if(power_target > WIFI_POWER_TARGET_MAX*4)
			power_target = WIFI_POWER_TARGET_MAX*4;

		HW_WRITE_REG_BIT(mcsLUTAddr, 15, 8, (u32)power_target);//function register
		//atbm_printk_always("mcsLUTAddr=0x%x\n", mcsLUTAddr);
		atbm_oceanus_one_mcs_target_save(bw,index,power);
	}

	//HW_WRITE_REG_BIT(0x0AC80CF8, 15, 8, (u32)power_target);//force register

	return 0;
}

/**
 * atbm_set_ladder_txpower_sub - Cronus Lite / Demeter / Oceanus 阶梯发射功率设置
 *
 * 用于非 Oceanus Lite 芯片（Cronus Lite、Demeter、Oceanus_FM）。按 5 种模式填表：
 * 11b(2)、11g/n(8)、11n mcs7(1)、11ac(10)、11ax(12)，再通过 wsm_set_rate_power 下发。
 *
 * 2.4G 布局（与 wsm_set_rate_power 约定一致）：
 * - Cronus Lite/Demeter 且不支持 11ac: 20M [1..23]，40M [24..44]（23+21）
 * - Cronus Lite/Demeter 支持 11ac 或 Oceanus_FM: 20M [1..33]，40M [34..64]（33+31）
 * 2.4G 的 40M 功率由 power_target 同一表导出，对 mcs0 或 11ac mcs7 再减 1 单位。
 *
 * 5G 仅 Oceanus_FM 支持：20M [1..31]，40M [32..62]（31+31），且使用 power_target_5g_40M。
 *
 * @hw_priv: 硬件私有数据
 * @delta_power: 功率偏移（dB），与 power_target 相加后乘 4 再写入
 * @return: 0 成功，负值失败
 */
int atbm_set_ladder_txpower_sub(struct atbm_common *hw_priv, int delta_power)
{
	/* 各模式速率数: 11b(2), 11g/n(8), 11n mcs7(1), 11ac(10), 11ax(12)，共 33 */
	 int RateMaxId[WIFI_MODE_MAX]={2,8,1,10,12};
	 u8 txrate_power[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	 u8 txrate_power_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};

#ifndef KXCOMTECH_OUTERPA_SW

#if MIFI_LOWPOWER
	int power_target[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {10,10},//11b
			 {10,10,10,10,10,10,10,10},//11g/n
			 {10},//11n mcs7
			 {10,10,10,10,10,10,10,10,10,10},//11ac
			 {10,10,10,10,10,10,10,10,10,10,10,10}//11ax

		 };

	int power_target_5g[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {21,21},//11b
			 {19,17,17,16,16,17,17,16},//11g/n
			 {15},//11n mcs7
			 {19,17,16,16,17,17,16,15,14,13},//11ac
			 {19,17,16,16,17,17,16,15,14,13,13,13}//11ax

		 };
	int power_target_5g_40M[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {21,21},//11b
			 {19,17,17,16,16,15,15,13},//11g/n
			 {12},//11n mcs7
			 {19,17,16,16,15,15,13,12,10, 7},//11ac
			 {19,17,16,16,15,15,13,12,10, 7, 8, 8}//11ax

		 };
#else
	int power_target[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {21,21},//11b
			 {21,20,19,19,19,19,19,18},//11g/n
			 {18},//11n mcs7
			 {21,19,19,19,19,19,18,18,17,16},//11ac
			 {21,19,19,19,19,19,18,18,17,16,16,16}//11ax

		 };

	int power_target_5g[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {21,21},//11b
			 {19,17,17,16,16,17,17,16},//11g/n
			 {15},//11n mcs7
			 {19,17,16,16,17,17,16,15,14,13},//11ac
			 {19,17,16,16,17,17,16,15,14,13,13,13}//11ax

		 };
	int power_target_5g_40M[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {21,21},//11b
			 {19,17,17,16,16,15,15,13},//11g/n
			 {12},//11n mcs7
			 {19,17,16,16,15,15,13,12,10, 7},//11ac
			 {19,17,16,16,15,15,13,12,10, 7, 8, 8}//11ax

		 };
#endif //MIFI_LOWPOWER

#else
	int power_target[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10}//ax

		 };
	 int power_target_5g[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10}//ax

		  };
	 int power_target_5g_40M[WIFI_MODE_MAX][WIFI_RATE_MAX]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10}//ax
		  };

#endif
	/* m: 20M 写入下标，从 1 开始；n: 40M 起始下标，Oceanus_FM=34 否则 24（与 wsm 约定一致） */
	 int i = 0,j = 0,ret = 0,m = 1,n = 0;
	 txrate_power[0] = 1;
	 /*
		2.4g txpower config
	 */

	if(IS_OCEANUS(hw_priv->chip_id))//6162
		 n = 34;
	else
		 n = 24;

	/* 2.4G: 按模式 i 填 20M/40M；非 Oceanus 时跳过 i==3(11ac)，20M 共 23 否则 33，40M 从 n 起 */
	 for(i = 0;i < 5;i++){
	 	if(!IS_OCEANUS((hw_priv->chip_id)) && (i == 3)) // skip 5g
			continue;
		 for(j = 0;j < RateMaxId[i];j++){
			 txrate_power[m] = (power_target[i][j] + delta_power)*4;
			 m++;
#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
			if( i > 0){
				txrate_power[n] = (power_target[i][j] + delta_power)*4;
				if((j == 0) || ((i>=3)&&(j == 7)))
					txrate_power[n] -= 1;//mcs0 || mcs7 40M比20M低1dB
				n++;
			}
#endif

		 }
	 }

	 /*
		5g txpower config
	 */
	/* 5G 仅 Oceanus_FM：20M [1..31]，40M 从 n=32 起 31 个，用 power_target_5g / power_target_5g_40M */
	if(IS_OCEANUS(hw_priv->chip_id)){
		m = 1;
		n = 32;
		 for(i = 1;i < 5;i++){
			 for(j = 0;j < RateMaxId[i];j++){
				 txrate_power_5g[m] = (power_target_5g[i][j] + delta_power)*4;
				 m++;
#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)

				txrate_power_5g[n] = (power_target_5g_40M[i][j] + delta_power)*4;
				n++;
#endif
			 }
		 }

	}

	ret = wsm_set_rate_power(hw_priv,txrate_power,0);
	if(ret)
		atbm_printk_err("%s:2.4G init fail\n", __func__);

	ret = wsm_set_rate_power(hw_priv,txrate_power_5g,1);
	if(ret)
		atbm_printk_err("%s:5G init fail\n", __func__);

	return ret;
}

/**
 * atbm_ceanus_lite_set_ladder_txpower_sub - Oceanus Lite 阶梯发射功率设置（按模式/速率填表并下发给固件）
 *
 * 按 11b/11g/11n/11ac/11ax/11ax er su 各模式的速率数，将 power_target 与 power_target_40M
 * 填到 txrate_power（2.4G）、txrate_power_5g（5G），再通过 wsm_set_rate_power 下发。
 *
 * 数组布局须与 wsm_set_rate_power() 一致：
 * - 2.4G: [0]=有效标志, [1..POW_20M_MAX_NEW]=20M 共43个, [POW_20M_MAX_NEW+1..]=40M 共33个
 * - 5G:   [0]=未用, [1..POW_20M_5G_MAX_NEW]=20M 共41个, [POW_20M_5G_MAX_NEW+1..]=40M 共33个
 *
 * @hw_priv: 硬件私有数据
 * @delta_power: 功率偏移（dB），会与 power_target 相加后乘 4 再写入
 * @return: 0 成功，负值失败
 */
int atbm_ceanus_lite_set_ladder_txpower_sub(struct atbm_common *hw_priv, int delta_power)
{
	/* 各模式速率数: 11b(2), 11g(8), 11n(8), 11ac(10), 11ax(12), 11ax er su(3) */
	 int RateMaxId[WIFI_MODE_MAX_NEW]={2,8,8,10,12,3};//
	 u8 txrate_power[RATE_CFG_TXPOWER_ARRY_MAX] = {0};
	 u8 txrate_power_5g[RATE_CFG_TXPOWER_ARRY_MAX] = {0};

#ifndef KXCOMTECH_OUTERPA_SW

#if MIFI_LOWPOWER
	int power_target[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {10,10},//11b
			 {10,10,10,10,10,10,10,10},//11g
			 {10,10,10,10,10,10,10,10},//11n
			 {10,10,10,10,10,10,10,10,10,10},//11ac
			 {10,10,10,10,10,10,10,10,10,10,10,10},//11ax
			 {10,10,10},//11ax er su
		 };

	int power_target_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {10,10},//11b
			 {10,10,10,10,10,10,10,10},//11g
			 {10,10,10,10,10,10,10,10},//11n
			 {10,10,10,10,10,10,10,10,10,10},//11ac
			 {10,10,10,10,10,10,10,10,10,10,10,10},//11ax
			 {10,10,10},//11ax er su
		 };

	int power_target_5g[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {19,17,17,16,16,17,17,16},//11g
			 {19,17,16,16,16,17,17,16},//11n
			 {19,17,16,16,17,17,16,15,14,13},//11ac
			 {19,17,16,16,17,17,16,15,14,13,13,13},//11ax
			 {19,17,16},//11ax er su
		 };
	int power_target_5g_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {19,17,17,16,16,15,15,13},//11g
			 {19,17,17,16,16,15,15,13},//11n
			 {19,17,16,16,15,15,13,12,10, 7},//11ac
			 {19,17,16,16,15,15,13,12,10, 7, 8, 8},//11ax
			 {19,17,16},//11ax er su
		 };
#else

	int power_target[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {21,20,19,19,19,19,19,18},//11g
			 {21,19,19,19,19,19,18,18},//11n
			 {21,19,19,19,19,19,18,18,17,16},//11ac
			 {21,19,19,19,19,19,18,18,17,16,16,16},//11ax
			 {21,19,19},//11ax er su
		 };

	int power_target_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {20,20,19,19,19,19,19,18},//11g
			 {20,19,19,19,19,19,17,17},//11n
			 {20,19,19,19,19,19,17,17,16,15},//11ac
			 {20,19,19,19,19,19,17,17,16,15,15,15},//11ax
			 {21,19,19},//11ax er su
		 };

	int power_target_5g[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {20,19,18,18,18,18,18,17},//11g
			 {20,18,18,18,18,18,17,17},//11n
			 {20,18,18,18,18,18,17,17,15,14},//11ac
			 {20,18,18,18,18,18,17,17,15,14,14,14},//11ax
			 {20,18,18},//11ax er su
		 };
	int power_target_5g_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {21,21},//11b
			 {19,19,18,18,18,18,18,17},//11g
			 {19,18,18,18,18,18,17,16},//11n
			 {19,18,18,18,18,18,17,16,14,13},//11ac
			 {19,18,18,18,18,18,17,16,14,13,13,13},//11ax
			 {19,18,18},//11ax er su
		 };
#endif //#if MIFI_LOWPOWER

#else
	int power_target[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ax
			 {-10,-10,-10},//11ax er su
		 };
	int power_target_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ax
			 {-10,-10,-10},//11ax er su
		 };
	 int power_target_5g[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ax
			 {-10,-10,-10},//11ax er su
		  };
	 int power_target_5g_40M[WIFI_MODE_MAX_NEW][WIFI_RATE_MAX_NEW]={
			 {-12,-12},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10},
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ac
			 {-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10,-10},//ax
			 {-10,-10,-10},//11ax er su
		  };

#endif
	/* m: 20M 写入下标，从 1 开始；n: 40M 写入起始下标，须与 wsm_set_rate_power 一致 */
	/*
	[0]     = 1
	[1..2]   11b:           1M/2M,5.5/11M
	[3..10]  11g:           6M,9M,12M,18M,24M,36M,48M,54M
	[11..18] 11n 20M:       MCS0..MCS7
	[19..28] 11ac 20M:     VHT MCS0..MCS9
	[29..40] 11ax 20M:     HE-SU MCS0..MCS11
	[41..43] 11ax ER-SU:   ER_SU242 MCS0..2 (或 3 个 er su)
	[44..51] 11n 40M
	[52..61] 11ac 40M
	[62..73] 11ax 40M
	[74..76] 11ax ER-SU 40M
	*/
	 int i = 0,j = 0,ret = 0,m = 1,n = 0;
	 txrate_power[0] = 1;
	 /*
		2.4g txpower config
	 */
	/* 40M 起始下标须与 wsm_set_rate_power 一致：POW_20M_MAX_NEW+1，非 OFDM_20M_INDEX_MAX_NEW+1 */
	n = POW_20M_MAX_NEW+1; // 2.4G: 20M 占 [1..43]，40M 从 44 开始

	/* 2.4G: 按模式 i、速率 j 顺序填 20M 与 40M；40M 仅 i>1（11n/11ac/11ax/er su） */
	 for(i = 0;i < WIFI_MODE_MAX_NEW;i++){
		 for(j = 0;j < RateMaxId[i];j++){
			 txrate_power[m] = (power_target[i][j] + delta_power)*4;
			 m++;
#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
			if( i > 1){
				txrate_power[n] = (power_target_40M[i][j] + delta_power)*4;
				n++;
			}
#endif

		 }
	 }

	 /*
		5g txpower config
		0	未在本段代码中赋值	1	保持数组初始值 0
		1～41	20M 功率	41	11g(8) + 11n(8) + 11ac(10) + 11ax(12) + 11ax er su(3)
		42～74	40M 功率	33	11n(8) + 11ac(10) + 11ax(12) + 11ax er su(3)
		75～	未使用	-	同上
	 */
	if(IS_OCEANUS_LITE(hw_priv->chip_id)){
		 m = 1;
		 n = POW_20M_5G_MAX_NEW+1;//11n mcs0~HE-ER-SU MCS11
		 /* 5G: 从 i=1 开始（无 11b），20M 共 41 个，40M 从下标 42 开始共 33 个 */
		 for(i = 1;i < WIFI_MODE_MAX_NEW;i++){
			 for(j = 0;j < RateMaxId[i];j++){
				 txrate_power_5g[m] = (power_target_5g[i][j] + delta_power)*4;
				 m++;
#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
				if( i > 1){//11n/ac/ax
					txrate_power_5g[n] = (power_target_5g_40M[i][j] + delta_power)*4;
					n++;
				}
#endif
			 }
		 }

	}

	ret = wsm_set_rate_power(hw_priv,txrate_power,0);
	if(ret)
		atbm_printk_err("%s:2.4G init fail\n", __func__);

	ret = wsm_set_rate_power(hw_priv,txrate_power_5g,1);
	if(ret)
		atbm_printk_err("%s:5G init fail\n", __func__);

	return ret;
}

int atbm_set_ladder_txpower(struct atbm_common *hw_priv, int delta_power)
{
	int ret = -1;

	if(IS_OCEANUS_LITE(hw_priv->chip_id))
		ret = atbm_ceanus_lite_set_ladder_txpower_sub(hw_priv, delta_power);//oceanus lite
	else
		ret = atbm_set_ladder_txpower_sub(hw_priv, delta_power);//cronus/cronuslite/demeter

	return ret;
}

static void atbm_internal_cmd_scan_dump(struct ieee80211_internal_scan_request *scan_req)
{
	int i;
	if(scan_req->n_ssids){
		for(i = 0;i<scan_req->n_ssids;i++){
			atbm_printk_debug("%s: ssid[%s][%d]\n",__func__,scan_req->ssids[i].ssid,scan_req->ssids[i].ssid_len);
		}
	}
	if(scan_req->n_channels){
		for(i = 0;i<scan_req->n_channels;i++){
			atbm_printk_debug("%s: channel[%d]\n",__func__,scan_req->channels[i]);
		}
	}
	if(scan_req->n_macs){
		for(i = 0;i<scan_req->n_macs;i++){
			atbm_printk_debug("%s: mac[%pM]\n",__func__,scan_req->macs[i].mac);
		}
	}
	atbm_printk_debug("%s: ie_len[%d]\n",__func__,scan_req->ie_len);
}

bool  atbm_internal_cmd_scan_build(struct ieee80211_local *local,struct ieee80211_internal_scan_request *req,
											   u8* channels,int n_channels,struct cfg80211_ssid *ssids,int n_ssids,
											   struct ieee80211_internal_mac *macs,int n_macs)
{
	u8* local_scan_ie;
	u8* scan_ie;
	int ie_len;
	/*
	*use default internal handle
	*/
	req->result_handle = NULL;
	req->priv = NULL;

	req->channels = channels;
	req->n_channels = n_channels;

	req->ssids =  ssids;
	req->n_ssids = n_ssids;

	req->macs = macs;
	req->n_macs = n_macs;

	req->no_cck = true;

	rcu_read_lock();
	local_scan_ie = rcu_dereference(local->internal_scan_ie);
	ie_len  = local->internal_scan_ie_len;

	if(local_scan_ie && ie_len){
		scan_ie = atbm_kzalloc(ie_len,GFP_ATOMIC);

		if(scan_ie == NULL){
			rcu_read_unlock();
			return false;
		}
		memcpy(scan_ie,local_scan_ie,ie_len);
		req->ies = scan_ie;
		req->ie_len = ie_len;
	}else {
		req->ies = NULL;
		req->ie_len = 0;
	}
	rcu_read_unlock();

	return true;
}
bool atbm_internal_cmd_scan_triger(struct ieee80211_sub_if_data *sdata,struct ieee80211_internal_scan_request *req)
{
	struct cfg80211_scan_request *scan_req = NULL;
	struct ieee80211_local *local  = sdata->local;
	u8 n_channels = 0;
	int i;
	struct wiphy *wiphy = local->hw.wiphy;
	u8 index;
	void *pos;
	void *pos_end;
	long status = 50*HZ;
	int valid_channels;

	ASSERT_RTNL();
	ieee80211_scan_cancel(local);
	atbm_flush_workqueue(local->workqueue);

	mutex_lock(&local->mtx);

	if(!ieee80211_sdata_running(sdata)){
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		goto err;
	}

	if (local->scan_req)
	{
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		goto err;
	}
#ifdef CONFIG_ATBM_SUPPORT_P2P
	if (!list_empty(&local->roc_list))
	{
		goto err;
	}
#endif
	if (ieee80211_work_busy(local)) {

		atbm_printk_scan("%s(%s):work_list is not empty,pend scan\n",__func__,sdata->name);
		goto err;
	}

	if(atbm_ieee80211_suspend(sdata->local)==true){

		atbm_printk_err("ieee80211_scan drop:suspend\n");
		goto err;
	}

	if(req->n_channels == 0){
		for (i = 0; i < IEEE80211_NUM_BANDS; i++)
			if (wiphy->bands[i])
				n_channels += wiphy->bands[i]->n_channels;
	}else {
		n_channels = req->n_channels;
	}
	scan_req = atbm_kzalloc(sizeof(*scan_req)
			+ sizeof(*scan_req->ssids) * req->n_ssids
			+ sizeof(*scan_req->channels) * n_channels
			+ req->ie_len + req->n_channels + sizeof(struct ieee80211_internal_mac)*req->n_macs, GFP_KERNEL);

	if(scan_req == NULL){
		atbm_printk_scan("%s:atbm_kzalloc scan_req err\n",__func__);
		goto err;
	}
	pos = (void *)&scan_req->channels[n_channels];
	pos_end = (void*)((u8*)pos+sizeof(*scan_req->ssids) * req->n_ssids+
			  req->ie_len + req->n_channels + sizeof(struct ieee80211_internal_mac)*req->n_macs);
	/*
	*set channel
	*/
	valid_channels = 0;
	if(req->n_channels){
		int freq;
		for (i = 0;i<req->n_channels;i++){

			if(req->channels[i] <= 14){
				freq = 2412+(req->channels[i] - 1)*5;
				if(req->channels[i] == 14)
						freq = 2484;
			}else {
				freq = 5000 + (5*req->channels[i]);
			}

			atbm_printk_err("%s:channel(%d),freq(%d)\n",__func__,req->channels[i],freq);

			scan_req->channels[valid_channels] = ieee80211_get_channel(wiphy,freq);

			if(scan_req->channels[valid_channels] == NULL){
				goto err;
			}
			valid_channels++;
		}
	}else {
		enum ieee80211_band band;
		/* all channels */
		for (band = 0; band < IEEE80211_NUM_BANDS; band++) {
			int j;
			if (!wiphy->bands[band])
				continue;
			for (j = 0; j < wiphy->bands[band]->n_channels; j++) {
				scan_req->channels[valid_channels] =  &wiphy->bands[band]->channels[j];
				valid_channels++;
			}
		}
	}
	scan_req->n_channels = valid_channels;
	/*
	*set ssid
	*/
	if( req->n_ssids){
		scan_req->ssids = (void *)pos;
		for(i=0;i<req->n_ssids;i++){
			atbm_printk_debug("%s:scan ssid(%s)(%d)\n",__func__,req->ssids[i].ssid,req->ssids[i].ssid_len);
			scan_req->ssids[i].ssid_len = req->ssids[i].ssid_len;
			memcpy(scan_req->ssids[i].ssid,req->ssids[i].ssid,req->ssids[i].ssid_len);
		}
		pos = scan_req->ssids+req->n_ssids;
	}
	scan_req->n_ssids = req->n_ssids;
	/*
	*set macs
	*/
	local->internal_scan.req.n_macs = req->n_macs;
	if(req->n_macs){
		local->internal_scan.req.macs = pos;
		memcpy(local->internal_scan.req.macs, req->macs,sizeof(struct ieee80211_internal_mac)*req->n_macs);
		pos = local->internal_scan.req.macs + req->n_macs;
	}
	/*
	*set ie
	*/
	if (req->ie_len) {
		scan_req->ie = (void *)pos;
		memcpy((void*)scan_req->ie,req->ies,req->ie_len);
		scan_req->ie_len = req->ie_len;
		pos = (u8*)scan_req->ie+req->ie_len;
	}

	/*
	*set channel
	*/
	if(req->channels){
		local->internal_scan.req.channels = pos;
		memcpy(local->internal_scan.req.channels,req->channels,req->n_channels);
	    pos = local->internal_scan.req.channels+req->n_channels;
	}
	WARN_ON(pos != pos_end);
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 1, 0))
	for (i = 0; i < IEEE80211_NUM_BANDS; i++)
		if (wiphy->bands[i])
			scan_req->rates[i] =
				(1 << wiphy->bands[i]->n_bitrates) - 1;

	scan_req->no_cck = req->no_cck;
#endif

	scan_req->wiphy = wiphy;

	local->internal_scan.req.n_channels = req->n_channels;
	local->internal_scan.req.ies = (u8*)scan_req->ie;
	local->internal_scan.req.ie_len = scan_req->ie_len;
	local->internal_scan.req.ssids = scan_req->ssids;
	local->internal_scan.req.n_ssids = scan_req->n_ssids;
	memcpy(local->internal_scan.req.bssid,req->bssid,6);

	local->internal_scan.req.req_flags = req->req_flags;

	rcu_assign_pointer(local->internal_scan.req.result_handle,req->result_handle);
	rcu_assign_pointer(local->internal_scan.req.priv,req->priv);

	atbm_common_hash_list_init(local->internal_scan.mac_hash_list,IEEE80211_INTERNAL_SCAN_HASHENTRIES);

	for(index = 0;index<local->internal_scan.req.n_macs;index++){
		int hash_index = atbm_hash_index(local->internal_scan.req.macs[index].mac,6,IEEE80211_INTERNAL_SCAN_HASHBITS);
		struct hlist_head *hlist = &local->internal_scan.mac_hash_list[hash_index];
		hlist_add_head(&local->internal_scan.req.macs[index].hnode,hlist);
	}

	atbm_internal_cmd_scan_dump(&local->internal_scan.req);

	if(ieee80211_internal_scan_triger(sdata,scan_req) == false){
		atbm_printk_scan("%s scan triger err\n",__func__);

		for(index = 0;index<local->internal_scan.req.n_macs;index++){
			hlist_del(&local->internal_scan.req.macs[index].hnode);
		}
		rcu_assign_pointer(local->internal_scan.req.result_handle,NULL);
		rcu_assign_pointer(local->internal_scan.req.priv,NULL);
		memset(&local->internal_scan.req,0,sizeof(struct ieee80211_internal_scan_sta));
		goto err;
	}
	if(local->scan_req_wrap.flags & IEEE80211_SCAN_REQ_SPILT){
		status = 60*HZ;
	}
	mutex_unlock(&local->mtx);

	/*
	 * Avoid lost wakeup: scan may finish on another CPU between
	 * ieee80211_internal_scan_triger() and wait_event_timeout().
	 */
	if (atomic_read(&local->internal_scan_status) == IEEE80211_INTERNAL_SCAN_STATUS__WAIT) {
		status = wait_event_timeout(local->internal_scan_wq,
				atomic_read(&local->internal_scan_status) != IEEE80211_INTERNAL_SCAN_STATUS__WAIT,
				status);
	} else {
		status = 1;
	}

	if (status == 0) {
		return false;
	}

	if (atomic_read(&local->internal_scan_status) == IEEE80211_INTERNAL_SCAN_STATUS__ABORT) {
		return false;
	}


	return true;
err:
	if(scan_req)
		atbm_kfree(scan_req);
	mutex_unlock(&local->mtx);

	return false;
}

bool (__rcu *sta_handle)(struct ieee80211_internal_sta_info *stainfo,void *priv);

bool atbm_internal_cmd_stainfo(struct ieee80211_local *local,struct ieee80211_internal_sta_req *sta_req)
{
	struct ieee80211_internal_sta_info stainfo;
	struct sta_info *sta;
	u8 index = 0;
	struct hlist_head *hhead;
	struct hlist_node *node;
	struct ieee80211_internal_mac *mac_node;
	unsigned int hash_index = 0;
	struct hlist_head atbm_sta_mac_hlist[ATBM_COMMON_HASHENTRIES];
	unsigned char maxrate_id = 0;
	unsigned char dcm_used  = 0;
	int rate_val = 0;
	unsigned char support_40M_symbol = 0;

	memset(&stainfo,0,sizeof(struct ieee80211_internal_sta_info));

	WARN_ON(sta_req->sta_handle == NULL);
	BUG_ON((sta_req->n_macs != 0)&&(sta_req->macs == NULL));

	atbm_common_hash_list_init(atbm_sta_mac_hlist,ATBM_COMMON_HASHENTRIES);

	for(index = 0;index<sta_req->n_macs;index++){
		hash_index = atbm_hash_index(sta_req->macs[index].mac,
								 6,ATBM_COMMON_HASHBITS);

		hhead = &atbm_sta_mac_hlist[hash_index];
		hlist_add_head(&sta_req->macs[index].hnode,&atbm_sta_mac_hlist[hash_index]);
	}

	mutex_lock(&local->sta_mtx);
	sta_handle = rcu_dereference(sta_req->sta_handle);
	list_for_each_entry_rcu(sta, &local->sta_list, list) {
		struct ieee80211_channel_state *chan_state = ieee80211_get_channel_state(local, sta->sdata);

		if(sta->sdata->vif.type != sta_req->type){
			continue;
		}

		if(sta->uploaded == false){
			continue;
		}

		if(sta->dead == true){
			continue;
		}

		if(sta_req->n_macs){
			u8 sta_needed = false;

			hash_index = atbm_hash_index(sta->sta.addr,6,ATBM_COMMON_HASHBITS);
			hhead = &atbm_sta_mac_hlist[hash_index];
			hlist_for_each(node,hhead){
				mac_node = hlist_entry(node,struct ieee80211_internal_mac,hnode);
				if (memcmp(mac_node->mac,sta->sta.addr,6) == 0){
					sta_needed = true;
					break;
				}
			}

			if(sta_needed == false){
				continue;
			}
		}
		stainfo.sdata = sta->sdata;

		if(sta_req->req_flag&IEEE80211_INTERNAL_STA_FLAGS_CHANNEL){
			stainfo.channel = channel_hw_value(chan_state->oper_channel);
			stainfo.channel_type = !!(test_sta_flag(sta,WLAN_STA_40M_CH)&&!test_sta_flag(sta,WLAN_STA_40M_CH_SEND_20M));
		}

		if(sta_req->req_flag&IEEE80211_INTERNAL_STA_FLAGS_SIGNAL){
			stainfo.signal = sta->last_signal2;
			stainfo.avg_signal = (s8) -atbm_ewma_read(&sta->avg_signal2);
		}

		if(sta_req->req_flag&IEEE80211_INTERNAL_STA_FLAGS_TXRXBYTE){
			stainfo.rx_bytes = sta->rx_bytes;
			stainfo.tx_bytes = sta->tx_bytes;
		}

		if(sta_req->req_flag&IEEE80211_INTERNAL_STA_FLAGS_TOPRATE){

			if(sta != NULL)
    		{
   		 		RATE_CONTROL_RATE *rate_info = (RATE_CONTROL_RATE*)sta->rate_ctrl_priv;
		 		if(rate_info!= NULL){
    	 			maxrate_id = rate_info->max_tp_rate_idx;
					if(rate_info->tx_rc_flags&ATBM_IEEE80211_TX_RC_HE_DCM)
					{
						dcm_used = 1;
			}
					if(rate_info->bw_20M_cnt <= 0)
					{
						support_40M_symbol = 1;
					}
//					atbm_printk_always("id:%d,max_tp_rate_idx: %d\n", maxrate_id, rate_info->max_tp_rate_idx);
				}
   			}

			rate_val = atbm_get_rate_from_rateid(maxrate_id, dcm_used, support_40M_symbol);
			stainfo.top_rate = rate_val;
		}

		if(sta_req->req_flag&IEEE80211_INTERNAL_STA_FLAGS_SSID){
			rcu_read_lock();

			stainfo.ssid_len = 0;
			memset(stainfo.ssid,0,IEEE80211_MAX_SSID_LEN);

			if(sta->sdata->vif.type == NL80211_IFTYPE_STATION){
				struct cfg80211_bss *cbss = sta->sdata->u.mgd.associated;

				if(cbss){
					const char *ssid = NULL;
                    ssid = ieee80211_bss_get_ie(cbss, ATBM_WLAN_EID_SSID);
                    if(ssid){
                        memcpy(stainfo.ssid, &ssid[2], ssid[1]);
                        stainfo.ssid_len = ssid[1];
                    }
				}
			}else if(sta->sdata->vif.type == NL80211_IFTYPE_AP){
				struct ieee80211_bss_conf *bss_conf = &sta->sdata->vif.bss_conf;
				stainfo.ssid_len = bss_conf->ssid_len;
				if(stainfo.ssid_len)
					memcpy(stainfo.ssid,bss_conf->ssid,stainfo.ssid_len);

			}else {
				WARN_ON(1);
			}
			rcu_read_unlock();
		}
		memcpy(stainfo.mac,sta->sta.addr,6);
		stainfo.filled = sta_req->req_flag;
		if(sta_handle)
			sta_handle(&stainfo,sta_req->priv);

		memset(&stainfo,0,sizeof(struct ieee80211_internal_sta_info));
	}
	mutex_unlock(&local->sta_mtx);

	return true;
}
bool atbm_internal_cmd_monitor_req(struct ieee80211_sub_if_data *sdata,struct ieee80211_internal_monitor_req *monitor_req)
{
	struct ieee80211_local *local  = sdata->local;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	bool res = false;
	unsigned int freq;
	struct ieee80211_sub_if_data *other_sdata;

	struct ieee80211_channel *chan;
	enum nl80211_iftype old_type = sdata->vif.type;

	if(!ieee80211_sdata_running(sdata)){
		return false;
	}

	if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_PASSIVE){
		return false;
	}

	list_for_each_entry(other_sdata, &local->interfaces, list){

		if(!ieee80211_sdata_running(other_sdata)){
			continue;
		}

		priv = (struct atbm_vif *)other_sdata->vif.drv_priv;

		if(priv->join_status != ATBM_APOLLO_JOIN_STATUS_PASSIVE){
			return false;
		}
	}
	if(ieee8011_channel_valid(&local->hw,monitor_req->ch) == false){
		return false;
	}

	switch(monitor_req->chtype){
	case NL80211_CHAN_NO_HT:
	case NL80211_CHAN_HT20:
	case NL80211_CHAN_HT40MINUS:
	case NL80211_CHAN_HT40PLUS:
		break;
	default:
		atbm_printk_err("error, %d\n", monitor_req->chtype);
		return false;
	}

	if(monitor_req->ch <= 14){
		freq = 2412+(monitor_req->ch - 1)*5;
	}else {
		freq = 5000 + (5*monitor_req->ch);
	}
	chan = ieee80211_get_channel(local->hw.wiphy, freq);

	if(chan == NULL){
		return false;
	}

	local->internal_monitor.req.ch = monitor_req->ch;
	local->internal_monitor.req.chtype = monitor_req->chtype;

	rcu_assign_pointer(local->internal_monitor.req.monitor_rx,monitor_req->monitor_rx);
	rcu_assign_pointer(local->internal_monitor.req.priv,monitor_req->priv);

	atbm_printk_debug("%s:[%s] channel %d\n",__func__,sdata->name,local->internal_monitor.req.ch);
	if(ieee80211_if_change_type(sdata, NL80211_IFTYPE_MONITOR)){
		res  = false;
		goto err;
	}

	if(ieee80211_set_channel(local->hw.wiphy,sdata->dev,chan,monitor_req->chtype)){
		goto err;
	}

	return true;
err:
	ieee80211_if_change_type(sdata,old_type);
	rcu_assign_pointer(local->internal_monitor.req.monitor_rx,NULL);
	rcu_assign_pointer(local->internal_monitor.req.priv,NULL);
	local->internal_monitor.req.ch = 0;

	return res;
}

bool atbm_internal_cmd_stop_monitor(struct ieee80211_sub_if_data *sdata)
{
	if(!ieee80211_sdata_running(sdata)){
		return false;
	}

	if(sdata->vif.type != NL80211_IFTYPE_MONITOR){
		return false;
	}

	ieee80211_if_change_type(sdata,NL80211_IFTYPE_STATION);

	rcu_assign_pointer(sdata->local->internal_monitor.req.monitor_rx,NULL);
	rcu_assign_pointer(sdata->local->internal_monitor.req.priv,NULL);

	synchronize_rcu();
	sdata->local->internal_monitor.req.ch = 0;
	sdata->local->internal_monitor.req.chtype = 0;

	return true;
}
bool atbm_internal_cmd_req_iftype(struct ieee80211_sub_if_data *sdata,struct ieee80211_internal_iftype_req *req)
{
	enum nl80211_iftype new_iftype;
	enum nl80211_iftype old_iftype = sdata->vif.type;
	struct ieee80211_local *local = sdata->local;
	bool change_channel = true;
	bool change_iftype  = true;

	ASSERT_RTNL();
	atbm_printk_debug("%s:type(%d),channel(%d)\n",__func__,req->if_type,req->channel);

	if (sdata->vif.type == NL80211_IFTYPE_STATION && sdata->u.mgd.associated){

		goto params_err;
	}

	if (sdata->vif.type == NL80211_IFTYPE_AP && sdata->u.ap.beacon){

		goto params_err;
	}

	switch(req->if_type){
	case IEEE80211_INTERNAL_IFTYPE_REQ__MANAGED:
		new_iftype = NL80211_IFTYPE_STATION;
		if(new_iftype == sdata->vif.type){
			change_iftype  = false;
		}
		change_channel = false;
		break;
	case IEEE80211_INTERNAL_IFTYPE_REQ__MONITOR:
		new_iftype = NL80211_IFTYPE_MONITOR;
		if(new_iftype == sdata->vif.type){
			change_iftype = false;
		}
		break;
	default:
		goto params_err;
	}

	if(change_iftype == true){
		if(ieee80211_if_change_type(sdata, new_iftype)){
			goto params_err;
		}
	}
	if(change_channel == true) {
		struct ieee80211_channel *chan = ieee8011_chnum_to_channel(&sdata->local->hw,req->channel);

		if(chan == NULL){
			goto interface_err;
		}

		if(ieee80211_set_channel(local->hw.wiphy,sdata->dev,chan,NL80211_CHAN_HT20)){
			goto interface_err;
		}
	}

	return true;
interface_err:
	ieee80211_if_change_type(sdata,old_iftype);
params_err:
	return false;
}
bool atbm_internal_wsm_adaptive(struct atbm_common *hw_priv,struct ieee80211_internal_wsm_adaptive *adaptive)
{
	char* cmd = NULL;
	int len;
	bool res = true;

	cmd = atbm_kzalloc(ATBM_WSM_CMD_LEN,GFP_KERNEL);

	if(cmd == NULL){
		res = false;
		goto err;
	}

	len = snprintf(cmd,ATBM_WSM_CMD_LEN,ATBM_WSM_ADAPTIVE"%d",adaptive->enable);

	if(len<=0){
		res = false;
		goto err;
	}
	if(len+1>ATBM_WSM_CMD_LEN){
		res = false;
		goto err;
	}
	atbm_printk_debug("%s:wsm [%s][%d]\n",__func__,cmd,len);

	if( wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1,0) < 0){
		res = false;
	}

err:
	if(cmd)
		atbm_kfree(cmd);
	return res;
}

bool atbm_internal_wsm_txpwr_dcxo(struct atbm_common *hw_priv,struct ieee80211_internal_wsm_txpwr_dcxo *txpwr_dcxo)
{
//	int len;
//	char* cmd = NULL;
	bool res = true;
	struct efuse_headr reg_efuse;

	if(txpwr_dcxo->txpwr_L > 31 || txpwr_dcxo->txpwr_L < 0){
		atbm_printk_err("error, txpwr_L %d\n", txpwr_dcxo->txpwr_L);
		res = false;
		goto err;
	}

	if(txpwr_dcxo->txpwr_M > 31 || txpwr_dcxo->txpwr_M < 0){
		atbm_printk_err("error, txpwr_M %d\n", txpwr_dcxo->txpwr_M);
		res = false;
		goto err;
	}

	if(txpwr_dcxo->txpwr_H > 31 || txpwr_dcxo->txpwr_H < 0){
		atbm_printk_err("error, txpwr_H %d\n", txpwr_dcxo->txpwr_H);
		res = false;
		goto err;
	}

	if(txpwr_dcxo->dcxo > 127 || txpwr_dcxo->dcxo < 0){
		atbm_printk_err("error, dcxo %d\n", txpwr_dcxo->dcxo);
		res = false;
		goto err;
	}

	memset(&reg_efuse, 0, sizeof(struct efuse_headr));
			reg_efuse.delta_gain1 	= txpwr_dcxo->txpwr_L;
			reg_efuse.delta_gain2 	= txpwr_dcxo->txpwr_M;
			reg_efuse.delta_gain3 	= txpwr_dcxo->txpwr_H;
			reg_efuse.dcxo_trim		= txpwr_dcxo->dcxo;


	atbm_set_reg_deltagain(&reg_efuse);
 	atbm_DCXOCodeWrite(hw_priv,reg_efuse.dcxo_trim);

err:

	return res;
}

bool atbm_internal_wsm_txpwr(struct atbm_common *hw_priv,struct ieee80211_internal_wsm_txpwr *txpwr)
{

	int res = true;

	switch(txpwr->txpwr_indx){
		case 0:
			res = atbm_set_ladder_txpower(hw_priv, LADDER_POWER_INIT);
			break;
		case 3:
		case 15:
			res = atbm_set_ladder_txpower(hw_priv, LADDER_POWER_MID);
			break;
		case 63:
			res = atbm_set_ladder_txpower(hw_priv, LADDER_POWER_HIGH);
			break;
		default:
			atbm_printk_err("error, txpwr_indx %d\n", txpwr->txpwr_indx);
			res = -1;
			break;
	}


	return res;
}
int atbm_internal_rate_to_rateidx(struct atbm_common *hw_priv,int rate)
{
	int rate_data[32]={10,20,55,110,
					60,90,120,180,240,360,480,540,
					65,130,195,260,390,520,585,650,
					86,172,258,344,516,688,774,860,1032,1147,1290,1434};
	int rateidx[32]={0,1,2,3,
				   6,7,8,9,10,11,12,13,
				   14,15,16,17,18,19,20,21,
				   26,27,28,29,30,31,32,33,34,35,36,37};
	int i = 0;
	for(i = 0; i<32;i++){
		if(rate_data[i] == rate)
			return rateidx[i];

	}
	atbm_printk_err("atbm_internal_rate_to_rateidx:not found rate:%d \n",rate);
	return -1;
}



bool atbm_internal_wsm_set_rate(struct atbm_common *hw_priv,struct ieee80211_internal_rate_req *req)
{
#if 0
	int len;
	char* cmd = NULL;
	bool res = true;

	cmd = atbm_kzalloc(ATBM_WSM_CMD_LEN,GFP_KERNEL);

	if(cmd == NULL){
		res = false;
		goto err;
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_CLEAR_TX_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_FIX_RATE,0);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_CLEAE_TOP_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_TOP_RATE,0);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_CLEAR_MIN_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_MIN_RATE,0);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_SET_TX_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_FIX_RATE,req->rate);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_SET_TOP_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_TOP_RATE,req->rate);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}

	if(req->flags & IEEE80211_INTERNAL_RATE_FLAGS_SET_MIN_RATE){
		len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_MIN_RATE,req->rate);

		if(len<=0){
			res = false;
			goto err;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			res = false;
			goto err;
		}

		memset(cmd,0,ATBM_WSM_CMD_LEN);
	}
err:
	if(cmd)
		atbm_kfree(cmd);
	return res;
#else
	atbm_printk_err("atbm_internal_wsm_set_rate not support!!\n");
	return -1;
#endif
}

int atbm_internal_wsm_set_rate_power(struct atbm_common *hw_priv,
												   struct ieee80211_internal_rate_power_req *req)
{
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		return atbm_cronus_set_txpower_mode(hw_priv, req->power);
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		return atbm_oceanus_lite_set_txpower_mode(hw_priv, req->power);
	else
		return atbm_set_txpower_mode(hw_priv, req->power);
}

int atbm_internal_wsm_set_beacon_loss_cnt(struct ieee80211_sub_if_data *sdata,u8 conter)
{
	struct ieee80211_local *local = sdata->local;
	struct atbm_common *hw_priv=local->hw.priv;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	int wifi_status = 0;

	if (sdata->vif.type != NL80211_IFTYPE_STATION){
		atbm_printk_err("%s : not stations mode \n",__func__);
		return -1;
	}
	wifi_status = atbm_get_sta_wifi_connect_status(sdata);
	if(wifi_status == 0){
		atbm_printk_err("%s : not connect AP \n",__func__);
		return -1;
	}




	if(wsm_set_update_bss_lost_counter(hw_priv,conter,priv->if_id) < 0){
		atbm_printk_err("%s :set conter err! \n",__func__);
		return -1;
	}
	return 0;
}


int atbm_internal_wsm_set_ampdu(struct ieee80211_sub_if_data *sdata,u8 ampdu_value)
{
	ampdu = ampdu_value;
	if(ampdu == 0){
		struct ieee80211_local *local = sdata->local;
		struct ieee80211_sub_if_data *temp_sdata = NULL;
		u8 bssid[ETH_ALEN];
		struct sta_info* sta;
		list_for_each_entry_rcu(temp_sdata, &local->interfaces, list){
			if(temp_sdata->vif.type == NL80211_IFTYPE_STATION){
				struct ieee80211_if_managed* ifmgd = &temp_sdata->u.mgd;
				if(ifmgd->associated){
					memcpy(bssid, ifmgd->associated->bssid, ETH_ALEN);
					//mutex_lock(&local->sta_mtx);
					sta = sta_info_get(temp_sdata, bssid);
					if (sta) {
						ieee80211_sta_tear_down_tx_BA_sessions(sta, false);
						clear_sta_flag(sta, WLAN_STA_BLOCK_BA);

					}
					//mutex_unlock(&local->sta_mtx);
				}
			}
			if(temp_sdata->vif.type == NL80211_IFTYPE_AP){
				mutex_lock(&local->sta_mtx);
				list_for_each_entry(sta, &local->sta_list, list) {
					ieee80211_sta_tear_down_tx_BA_sessions(sta, false);
					clear_sta_flag(sta, WLAN_STA_BLOCK_BA);
				}
				mutex_unlock(&local->sta_mtx);
			}

		}
	}

	return 0;
}



int atbm_get_tx_power(void)
{
	return wifi_tx_pw;
}

void atbm_set_tx_power(struct atbm_common *hw_priv, int txpw)
{
	char *p20, *p40, *pHT;

	wifi_tx_pw = txpw;

	if(wifi_tx_pw & BIT(0))
		p20 = "20M-High ";
	else
		p20 = "20M-Normal ";


	if(wifi_tx_pw & BIT(1))
		p40 = "40M-High ";
	else
		p40 = "40M-Normal ";

	if((hw_priv->channel_type == NL80211_CHAN_HT20)||(hw_priv->channel_type == NL80211_CHAN_NO_HT))
		pHT = "20M-Mode";
	else
		pHT = "40M-Mode";

	memset(wifi_txpw_buf, 0, sizeof(wifi_txpw_buf));
	sprintf(wifi_txpw_buf, "%s, %s, %s", p20, p40, pHT);
	wifi_txpw = wifi_txpw_buf;

	return;
}


void atbm_set_freq(struct ieee80211_local *local)
{

   struct hlist_head *hlist;
   struct hlist_node *node;
   struct hlist_node *node_temp;
   struct ieee80211_special_freq *freq_node;
   int hash_index = 0;
   int n_freqs = 0;
   int len = 0;
   int total_len = 0;
   char *freq_show = wifi_freq_buf;

   memset(freq_show,0,ATBM_SPECIAL_FREQ_MAX_LEN);

   for(hash_index = 0;hash_index<ATBM_COMMON_HASHENTRIES;hash_index++){
	   hlist = &local->special_freq_list[hash_index];
	   hlist_for_each_safe(node,node_temp,hlist){
		   freq_node = hlist_entry(node,struct ieee80211_special_freq,hnode);
		   n_freqs ++ ;
		   len = scnprintf(freq_show+total_len,ATBM_SPECIAL_FREQ_MAX_LEN-total_len,"ch:%d, freq:%d \n",
			   channel_hw_value(freq_node->channel),freq_node->freq);
		   total_len += len;
	   }
   }

   if(n_freqs == 0){
	   wifi_freq = "NULL";
   }else {
	   wifi_freq = wifi_freq_buf;
   }

#if 0
   int i;

   memset(wifi_freq_buf, 0, sizeof(wifi_freq_buf));
   for(i=0; i<CHANNEL_NUM; i++){
	   if(pdata[i].flag == 1){
		   sprintf(wifi_freq_buf+strlen(wifi_freq_buf), "ch:%d, freq:%d \n", i+1, pdata[i].special_freq);
	   }
   }

   wifi_freq = wifi_freq_buf;

   return;
#endif
}
bool atbm_internal_freq_set(struct ieee80211_hw *hw,struct ieee80211_internal_set_freq_req *req)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct atbm_common *hw_priv = (struct atbm_common *)hw->priv;
	struct ieee80211_channel *channel;
	char* cmd = NULL;
	int len;
	bool res = true;
	struct ieee80211_special_freq special_req;

	ASSERT_RTNL();

	channel = ieee8011_chnum_to_channel(hw,req->channel_num);

	if(channel == NULL){
		res = false;
		goto out;
	}

	if(req->set == false){
		req->freq = channel_center_freq(channel);
	}

	if((req->freq < 2300) || (req->freq>2600)){
		atbm_printk_err("%s %d\n",__func__,__LINE__);
		res = false;
		goto out;
	}

	mutex_lock(&local->mtx);
	__ieee80211_recalc_idle(local);
	mutex_unlock(&local->mtx);
#if 0
	if((local->hw.conf.flags & IEEE80211_CONF_IDLE) == 0){
		res = false;
		goto out;
	}
#endif
	cmd = atbm_kzalloc(ATBM_WSM_CMD_LEN,GFP_KERNEL);

	if(cmd == NULL){
		res = false;
		atbm_printk_err("%s %d\n",__func__,__LINE__);
		goto out;
	}

	len = snprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_SET_FREQ,req->channel_num,(int)req->freq);

	if(len <= 0){
		res = false;
		atbm_printk_err("%s %d\n",__func__,__LINE__);
		goto out;
	}

	if(len+1>ATBM_WSM_CMD_LEN){
		atbm_printk_err("%s %d\n",__func__,__LINE__);
		res = false;
		goto out;
	}
	special_req.channel = channel;
	special_req.freq    = req->freq;

    wifi_special_freq = special_req.freq;
	//atbm_printk_err("%s %d wifi_special_freq:%d \n",__func__,__LINE__, wifi_special_freq);

	if(channel_center_freq(channel) != req->freq){
		if(ieee80211_special_freq_update(local,&special_req) == false){
			atbm_printk_err("%s %d\n",__func__,__LINE__);
			res = false;
			goto out;
		}
	}else {
		ieee80211_special_freq_clear(local,&special_req);
	}
	if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
		ieee80211_special_freq_clear(local,&special_req);
		atbm_printk_err("%s %d\n",__func__,__LINE__);
		res = false;
		goto out;
	}
out:
	if(cmd)
		atbm_kfree(cmd);

	return res;
}
bool atbm_internal_channel_auto_select(struct ieee80211_sub_if_data *sdata,
													  struct ieee80211_internal_channel_auto_select_req *req)
{
	struct ieee80211_internal_scan_request scan_req;

	scan_req.req_flags = IEEE80211_INTERNAL_SCAN_FLAGS__CCA;
	/*
	*all off supported channel will be scanned
	*/
	scan_req.channels   = req->channels;
	scan_req.n_channels = req->n_channels;
	scan_req.macs       = NULL;
	scan_req.n_macs     = 0;
	scan_req.ies		= NULL;
	scan_req.ie_len		= 0;
	scan_req.no_cck     = false;
	scan_req.priv		= NULL;
	scan_req.result_handle = NULL;
	scan_req.ssids      = NULL;
	scan_req.n_ssids    = 0;
	scan_req.req_flags |= IEEE80211_INTERNAL_SCAN_FLAGS__RADAR_DETECT;

	return atbm_internal_cmd_scan_triger(sdata,&scan_req);
}

/* Neighbor loop + NULL channel: see mac80211/atbm_best_ch_scan_fix.h */
static bool atbm_best_ch_channel_special(struct ieee80211_hw *hw, int chnum)
{
	struct ieee80211_channel *ch;

	if (chnum <= 0 || chnum >= IEEE80211_ATBM_MAX_SCAN_CHANNEL_INDEX)
		return true;
	ch = ieee8011_chnum_to_channel(hw, chnum);
	if (!ch)
		return true;
	return channel_in_special(ch);
}

static bool atbm_internal_channel_auto_select_results_handle(struct ieee80211_hw *hw,struct atbm_internal_scan_results_req *req,struct ieee80211_internal_scan_sta *sta_info)
{
	struct ieee80211_internal_channel_auto_select_results *cca_results = (struct ieee80211_internal_channel_auto_select_results *)req->priv;
	s8 signal = (s8)sta_info->signal;
	u8 cur_channel = sta_info->channel;

	if(ieee8011_channel_valid(hw,cur_channel) == false){
		return false;
	}

	if(sta_info->cca == false){
		return false;
	}

	req->n_stas ++;
	cca_results->n_aps[cur_channel-1]++;

	if(cca_results->version == 1)
		cca_results->weight[cur_channel-1] += ieee80211_rssi_weight(signal);
	else
		cca_results->weight[cur_channel-1]++;

	if (atbm_best_ch_channel_special(hw, cur_channel))
		return true;

	/*
	*2.4G channel
	*/
	atbm_printk_debug("ssid[%s],channel[%d],signal(%d),enc(%d),\n",sta_info->ssid,cur_channel,signal,sta_info->enc_type);
	switch(cca_results->best_channel_flag){
		case 2:{
			if((sta_info->ssid_len > 0) &&
				(memcmp(sta_info->ssid,cca_results->ap_ssid,sta_info->ssid_len) == 0) &&
				(cca_results->apInfo_num < 13))
			{
				atbm_printk_err("ssid[%s],channel[%d],signal(%d),enc(%d),\n",sta_info->ssid,cur_channel,signal,sta_info->enc_type);
				memcpy(cca_results->apInfo[cca_results->apInfo_num].mac_addr,sta_info->bssid,6);
				cca_results->apInfo[cca_results->apInfo_num].encrypt_type = sta_info->enc_type;
				cca_results->apInfo[cca_results->apInfo_num].rssi = signal;
				cca_results->apInfo[cca_results->apInfo_num].channel = cur_channel;
				cca_results->apInfo_num++;
			}else{

				if(cca_results->apInfo_num >= 13){
					atbm_printk_err("ssid[%s] num is lager 13! \n",cca_results->ap_ssid);
					cca_results->apInfo_num = 0;
				}
			}
		}break;
		case 3:{
			if(memcmp(sta_info->bssid,cca_results->conn_ap_mac,6) == 0){
				atbm_printk_err("conn ap , not statistical data! \n");
				return true;
			}
		}break;
		default:
			break;

	}

	/*
	*channel 1-13
	*weight[x] +=  val[x] + val[x-1] + val[x-2] + val[x-3] + val[x+1] + val[x+2] + val[x+3]
	*/
	if(cur_channel<=13){
		u8 low;
		u8 high;

		low = cur_channel>=4?cur_channel-3:1;
		high = cur_channel<= 10 ? cur_channel+3:13;

		{
			int idx;

			for (idx = (int)cur_channel + 1; idx <= (int)high; idx++) {
				if (atbm_best_ch_channel_special(hw, idx))
					continue;
				if (cca_results->version == 1)
					cca_results->weight[idx - 1] +=
						ieee80211_rssi_weight(signal - 2 * (idx - (int)cur_channel));
				else
					cca_results->weight[idx - 1]++;
			}

			for (idx = (int)cur_channel - 1; idx >= (int)low; idx--) {
				if (atbm_best_ch_channel_special(hw, idx))
					continue;
				if (cca_results->version == 1)
					cca_results->weight[idx - 1] +=
						ieee80211_rssi_weight(signal - 2 * ((int)cur_channel - idx));
				else
					cca_results->weight[idx - 1]++;
			}
		}

		if(cur_channel == 12){
			cca_results->weight[13] += ieee80211_rssi_weight(signal - 8);
		}else if(cur_channel == 13){
			cca_results->weight[13] += ieee80211_rssi_weight(signal - 5);
		}
	}
	/*
	*channel 14
	*/
	else if(cur_channel == 14){
		cca_results->weight[11] += ieee80211_rssi_weight(signal - 8);
		cca_results->weight[12] += ieee80211_rssi_weight(signal - 5);
	}
	/*
	*5G channel
	*/
	else {

	}

	return true;
}

bool atbm_internal_channel_auto_select_results2(struct ieee80211_sub_if_data *sdata,
												struct ieee80211_internal_channel_auto_select_results *results,
												struct best_ch_scan_result_def *chan_def,
												int support_chan_num)
{
	#undef ATBM_BUSY_RATIO_MIN
	#define ATBM_BUSY_RATIO_MIN		60
	#define INIT_BUSY_RATION 128
	struct atbm_internal_scan_results_req results_req;
	struct ieee80211_local *local = sdata->local;
	u8 *busy_ratio, *radar_exist;
	u8 i;
	typedef struct BestChanDefStruct{
		u32 min_ap_num;
		u8  min_busy_ratio;
		u8  min_ap_num_ration;
		u8  channel;
		struct BestChanDefStruct *next;
	}BestChanDef;
	u8 channel;
//	struct ieee80211_supported_band *sband;
	int band;
	BestChanDef bestChanDefArray[64];
	BestChanDef *bestChanList = NULL;

	results_req.n_stas = 0;
	results_req.flush = true;
	results_req.priv = results;
	results_req.result_handle = atbm_internal_channel_auto_select_results_handle;
	busy_ratio = ieee80211_scan_cca_val_get(&local->hw);
	radar_exist = ieee80211_scan_radar_detected_get(&local->hw);

	if(ieee80211_scan_internal_req_results(local,&results_req) == false){
		goto err;
	}

	memset(bestChanDefArray, 0, sizeof(bestChanDefArray));
	for(i = 0; i < support_chan_num; i++){
		int freq;
		struct ieee80211_channel *pchannel;
		/*
		*0 means that the channel do not process cca
		*/
		channel = chan_def[i].chan;
		if(channel <= 14){
			freq = 2412+(channel - 1)*5;
			if(channel == 14)
					freq = 2484;
			band = 0;
		}else {
			freq = 5000 + (5*channel);
			band = 1;
		}
		pchannel = ieee80211_get_channel(sdata->local->hw.wiphy,freq);
		atbm_printk_err("%s:channel(%d),freq(%d)\n",__func__,channel,freq);

		atbm_printk_err("chan %d busy:%d radar:%d special:%d\n", channel,
					busy_ratio[channel-1],
					radar_exist[channel-1],
					pchannel ? channel_in_special(pchannel) : -1);

		chan_def[i].busy_ratio = busy_ratio[channel-1];
		//chan_def[i].weight = results->weight[channel-1];
		chan_def[i].channel_ap_num = results->n_aps[channel-1];
		chan_def[i].chan = channel;

		if(chan_def[i].chan_flags & BEST_CHAN_SCAN_FLAGS_DISABLED){
			continue;
		}
		if(radar_exist[channel-1] == 1){
			chan_def[i].chan_flags |= BEST_CHAN_SCAN_FLAGS_RADAR_DETECTED;
			continue;
		}
		/*
		*special freq must be skiped
		*/
		if(pchannel && channel_in_special(pchannel)){
			atbm_printk_debug("%s:skip special freq(%d)\n",__func__,freq);
			continue;
		}

		atbm_printk_err("i = %d , busy_ratio[%d] = %d wigh:%d\n",i,channel-1,busy_ratio[channel-1],results->weight[channel-1]);
		bestChanDefArray[i].min_ap_num = results->weight[channel-1];
		bestChanDefArray[i].min_busy_ratio = busy_ratio[channel-1];
		bestChanDefArray[i].min_ap_num_ration = busy_ratio[channel-1];
		bestChanDefArray[i].channel = channel;

		if(!bestChanList){
			bestChanList = &bestChanDefArray[i];
		}else{
			BestChanDef *bestChanTmp = bestChanList;
			BestChanDef *bestChanPrev = NULL;
			while(bestChanTmp){
				if(bestChanDefArray[i].min_busy_ratio<ATBM_BUSY_RATIO_MIN){
					if(bestChanDefArray[i].min_ap_num<=bestChanTmp->min_ap_num){
						if(bestChanDefArray[i].min_ap_num==bestChanTmp->min_ap_num){
							if(bestChanDefArray[i].min_busy_ratio<=bestChanTmp->min_ap_num_ration){
								bestChanDefArray[i].next = bestChanTmp;
								break;
							}
						}else {
							bestChanDefArray[i].next = bestChanTmp;
							break;
						}
					}
				}else if(bestChanDefArray[i].min_busy_ratio<=bestChanTmp->min_busy_ratio){
					bestChanDefArray[i].next = bestChanTmp;
					break;
				}
				bestChanPrev = bestChanTmp;
				bestChanTmp = bestChanTmp->next;
			}

			if(bestChanPrev)
				bestChanPrev->next = &bestChanDefArray[i];
			else
				bestChanList = &bestChanDefArray[i];
		}
	}

	for(i = 0; i < 3; i++){
		if(!bestChanList)
			break;
		results->susgest_3_channel[i] = bestChanList->channel;
		bestChanList = bestChanList->next;
	}
	atbm_printk_err("suggest chan [%d] [%d] [%d]\n",results->susgest_3_channel[0], results->susgest_3_channel[1], results->susgest_3_channel[2]);
	ieee80211_scan_cca_val_put(&local->hw);
	ieee80211_scan_radar_detected_put(&local->hw);
	return true;
err:
	ieee80211_scan_cca_val_put(&local->hw);
	ieee80211_scan_radar_detected_put(&local->hw);
	return false;
}

/**
 * @brief 处理最佳信道自动选择结果（版本1和版本2使用）
 *
 * @details 该函数从内部扫描结果中分析各信道质量，根据信道占用率、AP数量、权重等指标选择最佳信道。
 *          此函数主要用于版本1和版本2的最佳信道扫描，返回单个推荐信道。
 *
 * **处理流程**:
 *
 * **步骤1：获取扫描结果**
 * - 调用 `ieee80211_scan_internal_req_results()` 获取内部扫描结果
 * - 通过回调函数 `atbm_internal_channel_auto_select_results_handle` 统计每个信道的AP数量和权重
 * - 回调函数会遍历扫描到的所有AP，统计每个信道的 `n_aps[]` 和 `weight[]`
 *
 * **步骤2：获取CCA数据**
 * - 调用 `ieee80211_scan_cca_val_get()` 获取每个信道的占用率（`busy_ratio`）
 * - 调用 `ieee80211_scan_radar_detected_get()` 获取雷达检测结果（`radar_exist`）
 * - CCA数据表示信道的繁忙程度（0-255，值越大表示越繁忙）
 *
 * **步骤3：遍历支持的信道**
 * - 对 `chan_def` 中每个信道进行评估
 * - 计算信道的频率和频段（2.4G或5G）
 * - 获取信道结构体指针，检查是否为特殊频率
 * - 跳过以下信道：
 *   - 被禁用的信道（`BEST_CHAN_SCAN_FLAGS_DISABLED`）
 *   - 检测到雷达的信道（`radar_exist[channel-1] == 1`）
 *   - 特殊频率信道（`channel_in_special(pchannel)`）
 *
 * **步骤4：信道选择算法**
 *
 * **情况A：低占用率信道（占用率 < ATBM_BUSY_RATIO_MIN，默认60）**
 * - 优先选择低占用率信道
 * - 在此类信道中，选择 `weight` 最小的信道（表示AP数量最少或干扰最小）
 * - 如果多个信道的 `weight` 相同，选择占用率最低的信道
 * - 更新 `min_ap_num[band]`、`best_chan[band]`、`min_ap_num_ration[band]`
 *
 * **情况B：高占用率信道（占用率 >= ATBM_BUSY_RATIO_MIN）**
 * - 如果所有低占用率信道都未找到（`min_ap_num[band] == (u32)(-1)`）
 * - 选择占用率最低的信道（`min_busy_ratio[band]`）
 * - 更新 `min_busy_ratio[band]` 和 `best_chan[band]`
 *
 * **步骤5：最终推荐信道选择**
 * - 分别选择2.4G和5G频段的最佳信道：
 *   - `results->susgest_24g_channel = best_chan[0]`
 *   - `results->susgest_5g_channel = best_chan[1]`
 * - 根据综合评估选择最终推荐信道（`results->susgest_channel`）：
 *   - 如果只有一个频段有最佳信道，直接使用该频段的信道
 *   - 如果两个频段都有最佳信道：
 *     - **两个频段都是低占用率**：选择 `weight` 更小的频段
 *     - **两个频段都是高占用率**：选择占用率更低的频段
 *     - **一个低占用率，一个高占用率**：优先选择低占用率频段
 *
 * **信道评估指标**:
 * - **占用率（busy_ratio）**: 信道繁忙程度，0-255，值越大表示越繁忙
 * - **AP数量（n_aps）**: 扫描到的AP数量
 * - **权重（weight）**: 信道的干扰程度，值越小表示干扰越小
 *   - 版本1：根据RSSI计算权重（`ieee80211_rssi_weight(signal)`）
 *   - 版本2：简单计数（每个AP权重+1）
 *
 * **频段识别**:
 * - 2.4G频段：channel <= 14
 *   - 频率计算：`freq = 2412 + (channel - 1) * 5`
 *   - 特殊：channel 14 的频率为 2484
 * - 5G频段：channel > 14
 *   - 频率计算：`freq = 5000 + (5 * channel)`
 *
 * **阈值说明**:
 * - `ATBM_BUSY_RATIO_MIN`: 占用率阈值，默认60
 *   - 占用率 < 60：低占用率信道（优先选择）
 *   - 占用率 >= 60：高占用率信道（次选）
 *
 * @param sdata 指向ieee80211_sub_if_data结构体的指针，表示子接口数据
 * @param results 指向ieee80211_internal_channel_auto_select_results结构体的指针，
 *                包含内部扫描结果和用于输出最佳信道选择结果的结构体
 *                - 输入：包含扫描结果（n_aps[]、weight[]）
 *                - 输出：包含推荐信道（susgest_channel、susgest_24g_channel、susgest_5g_channel）
 * @param chan_def 指向best_ch_scan_result_def结构体数组的指针，包含支持的信道定义和扫描结果
 *                 - 输入：包含支持的信道列表（chan、chan_flags）
 *                 - 输出：包含每个信道的评估结果（busy_ratio、channel_ap_num）
 * @param support_chan_num 支持的信道数量（chan_def数组的大小）
 *
 * @return bool 成功返回true，失败返回false
 *
 * @note 该函数用于版本1和版本2的最佳信道扫描，返回单个推荐信道
 * @note 版本3使用 `atbm_internal_channel_auto_select_results2()`，返回3个推荐信道
 * @note 函数会跳过禁用、雷达检测和特殊频率的信道
 * @note 信道占用率阈值 `ATBM_BUSY_RATIO_MIN` 定义为60
 * @note 权重（`weight`）表示信道的干扰程度，值越小表示干扰越小
 * @note 特殊频率信道会被跳过，不参与最佳信道选择
 * @note 函数会释放CCA和雷达检测数据（`ieee80211_scan_cca_val_put()`、`ieee80211_scan_radar_detected_put()`）
 *
 * @see atbm_internal_channel_auto_select_results_handle() - 扫描结果处理回调函数
 * @see atbm_internal_channel_auto_select_results2() - 版本3的最佳信道选择函数（返回3个推荐信道）
 * @see doc/扫描流程说明.md - 扫描流程详细说明
 */
bool atbm_internal_channel_auto_select_results(struct ieee80211_sub_if_data *sdata,
												struct ieee80211_internal_channel_auto_select_results *results,
												struct best_ch_scan_result_def *chan_def,
												int support_chan_num)
{
	#undef ATBM_BUSY_RATIO_MIN
	#define ATBM_BUSY_RATIO_MIN		60
	#define INIT_BUSY_RATION 128
	struct atbm_internal_scan_results_req results_req;
	struct ieee80211_local *local = sdata->local;
	u8 *busy_ratio, *radar_exist;
	u8 i;
	u32 min_ap_num[2] = { (u32)(-1), (u32)(-1) };
	u8  min_busy_ratio[2] = { 128, 128 };
	u8  min_ap_num_ration[2] = { 128, 128 };
	u8 channel, best_chan[2] = { 0 };
//	struct ieee80211_supported_band *sband;
	int band;

	results_req.n_stas = 0;
	results_req.flush = true;
	results_req.priv = results;
	results_req.result_handle = atbm_internal_channel_auto_select_results_handle;
	busy_ratio = ieee80211_scan_cca_val_get(&local->hw);
	radar_exist = ieee80211_scan_radar_detected_get(&local->hw);

	if(ieee80211_scan_internal_req_results(local,&results_req) == false){
		goto err;
	}

	for(i = 0; i < support_chan_num; i++){
		int freq;
		struct ieee80211_channel *pchannel;
		/*
		*0 means that the channel do not process cca
		*/
		channel = chan_def[i].chan;
		if(channel <= 14){
			freq = 2412+(channel - 1)*5;
			if(channel == 14)
					freq = 2484;
			band = 0;
		}else {
			freq = 5000 + (5*channel);
			band = 1;
		}
		pchannel = ieee80211_get_channel(sdata->local->hw.wiphy,freq);
		atbm_printk_debug("%s:channel(%d),freq(%d)\n",__func__,channel,freq);

		atbm_printk_err("chan %d busy:%d radar:%d special:%d n_aps:%d weight:%d\n", channel,
					busy_ratio[channel-1],
					radar_exist[channel-1],
					pchannel ? channel_in_special(pchannel) : -1,
					results->n_aps[channel-1],
					results->weight[channel-1]);

		chan_def[i].busy_ratio = busy_ratio[channel-1];
		//chan_def[i].weight = results->weight[channel-1];
		chan_def[i].channel_ap_num = results->n_aps[channel-1];
		chan_def[i].chan = channel;

		if(chan_def[i].chan_flags & BEST_CHAN_SCAN_FLAGS_DISABLED){
			continue;
		}
		if(radar_exist[channel-1] == 1){
			chan_def[i].chan_flags |= BEST_CHAN_SCAN_FLAGS_RADAR_DETECTED;
			continue;
		}
		/*
		*special freq must be skiped
		*/
		if(pchannel && channel_in_special(pchannel)){
			atbm_printk_debug("%s:skip special freq(%d)\n",__func__,freq);
			continue;
		}

		atbm_printk_debug("channel[%d] min_ap_num [%d]  min_ap_num_ration[%d] min_busy_ratio[%d] \n",channel,min_ap_num[band],min_ap_num_ration[band],min_busy_ratio[band]);
		atbm_printk_debug("i = %d , busy_ratio[%d] = %d wigh:%d\n",i,channel-1,busy_ratio[channel-1],results->weight[channel-1]);

		if(busy_ratio[channel-1]<ATBM_BUSY_RATIO_MIN){
			if(results->weight[channel-1]<=min_ap_num[band]){
				if(results->weight[channel-1]==min_ap_num[band]){
					if(busy_ratio[channel-1]<=min_ap_num_ration[band]){
						min_ap_num[band] = results->weight[channel-1];
						best_chan[band] = channel;
						min_ap_num_ration[band] = busy_ratio[channel-1];
					}
				}else {
					min_ap_num[band] = results->weight[channel-1];
					best_chan[band] = channel;
					min_ap_num_ration[band] = busy_ratio[channel-1];
				}
			}
		}else if(min_ap_num[band] == (u32)(-1)){
			if(busy_ratio[channel-1]<min_busy_ratio[band]){
				min_busy_ratio[band] = busy_ratio[channel-1];
				best_chan[band] = channel;
			}
		}
	}

	if(best_chan[0] == 0 && best_chan[1] == 0){
		atbm_printk_err("auto select fail! \n");
		goto err;
	}

	results->susgest_24g_channel = best_chan[0];
	results->susgest_5g_channel = best_chan[1];
	if(best_chan[0] == 0){
		results->susgest_channel = best_chan[1];
	}else if(best_chan[1] == 0){
		results->susgest_channel = best_chan[0];
	}else{
		if(min_busy_ratio[0] <= ATBM_BUSY_RATIO_MIN && min_busy_ratio[1] <= ATBM_BUSY_RATIO_MIN){
			results->susgest_channel = min_ap_num[0] < min_ap_num[1] ? results->susgest_24g_channel : results->susgest_5g_channel;
		}else if(min_busy_ratio[0] > ATBM_BUSY_RATIO_MIN && min_busy_ratio[1] > ATBM_BUSY_RATIO_MIN){
			results->susgest_channel = min_busy_ratio[0] < min_busy_ratio[1] ? results->susgest_24g_channel : results->susgest_5g_channel;
		}else{
			results->susgest_channel = (min_busy_ratio[0] <= ATBM_BUSY_RATIO_MIN) ? results->susgest_24g_channel : results->susgest_5g_channel;
		}
	}
	atbm_printk_err("suggest chan [%d] 2.4g[%d]  5g[%d]\n",results->susgest_channel, results->susgest_24g_channel, results->susgest_5g_channel);
	ieee80211_scan_cca_val_put(&local->hw);
	ieee80211_scan_radar_detected_put(&local->hw);
	return true;
err:
	ieee80211_scan_cca_val_put(&local->hw);
	ieee80211_scan_radar_detected_put(&local->hw);
	return false;
}


/**
 * @brief 最佳信道扫描结束处理函数（扫描连续信道范围）
 *
 * @details 该函数用于处理连续信道范围的最佳信道扫描，从 `start_channel` 到 `end_channel` 的所有信道。
 *          与 `atbm_dev_best_channel_scan_optional_process()` 不同，此函数扫描连续的信道范围，
 *          而不是用户指定的信道列表。
 *
 * **处理流程**:
 *
 * **步骤1：初始化扫描请求**
 * - 分配信道数组内存（`CHANNEL_NUM` 大小）
 * - 初始化 `ieee80211_internal_channel_auto_select_req` 结构体
 * - 初始化 `start` 标志为 0（表示尚未找到起始信道）
 *
 * **步骤2：查找起始信道**
 * - 遍历所有支持的频段（2.4G 和 5G）
 * - 对每个频段，遍历所有支持的信道
 * - 当找到第一个 >= `start_channel` 的信道时，设置 `start = 1`，开始处理
 *
 * **步骤3：处理信道范围内的所有信道**
 * - **跳过不支持的信道**（如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）:
 *   - 信道 34、38、42、46（某些5G频段不支持）
 *   - 信道 > 165（超出支持范围）
 * - **标记禁用信道**: 如果信道被禁用（`IEEE80211_CHAN_DISABLED`），
 *   设置 `BEST_CHAN_SCAN_FLAGS_DISABLED` 标志，但不加入扫描请求
 * - **有效信道**: 如果信道有效且未被禁用，加入扫描请求（`req.channels`）
 * - **保存信道信息**: 将每个信道信息保存到 `scan_result->chan[result_id]`
 *
 * **步骤4：检查结束条件**
 * - 当遇到第一个 >= `end_channel` 的信道时：
 *   - 如果已经找到起始信道（`start == 1`），跳转到扫描请求
 *   - 如果尚未找到起始信道（`start == 0`），退出循环（起始信道无效）
 *
 * **步骤5：构建扫描结果**
 * - 设置 `scan_result->support_chan_num = result_id`（实际找到的信道数量）
 * - 检查是否有有效信道（`req.n_channels > 0`）
 *
 * **步骤6：执行扫描**
 * - 调用 `atbm_internal_channel_auto_select()` 执行内部扫描
 * - 扫描结果会填充到 `results` 结构体中
 *
 * **与 `atbm_dev_best_channel_scan_optional_process()` 的区别**:
 * - `atbm_dev_best_channel_scan_end_process()`: 扫描连续的信道范围（`start_channel` 到 `end_channel`）
 *   - 扫描范围内的所有信道（按顺序）
 *   - 支持跨频段扫描（2.4G 和 5G）
 * - `atbm_dev_best_channel_scan_optional_process()`: 扫描指定的信道列表（`channel_list` 中的信道）
 *   - 只扫描列表中指定的信道
 *   - 不要求信道连续
 *
 * **信道范围处理**:
 * - 支持跨频段扫描：如果 `start_channel` 在 2.4G 频段，`end_channel` 在 5G 频段，会扫描两个频段
 * - 如果起始信道无效（未找到），返回 `-EOPNOTSUPP`
 * - 如果所有信道都被跳过或禁用，返回 `-1`（`req.n_channels <= 0`）
 *
 * **信道验证规则**:
 * - 必须存在于硬件支持的频段中
 * - 不能是不支持的信道（34、38、42、46、>165，如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）
 * - 禁用的信道会被标记但不参与扫描
 *
 * @param sdata 指向ieee80211_sub_if_data结构体的指针，表示子接口数据
 * @param start_channel 起始信道（扫描范围的起始信道，包含）
 * @param end_channel 结束信道（扫描范围的结束信道，包含）
 * @param results 指向ieee80211_internal_channel_auto_select_results结构体的指针，
 *                用于输出扫描结果和最佳信道选择结果（输出）
 * @param scan_result 指向Best_Channel_Scan_Result结构体的指针，用于输出扫描结果
 *                    - 输入：未使用
 *                    - 输出：包含扫描范围内的信道列表（`chan[]`）和支持的信道数量（`support_chan_num`）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -1: 内存分配失败或没有有效信道
 *         - -EOPNOTSUPP: 不支持的操作（起始信道无效或扫描失败）
 *
 * @note 该函数扫描连续的信道范围（从 `start_channel` 到 `end_channel`）
 * @note 支持跨频段扫描（2.4G 和 5G）
 * @note 函数会跳过不支持的信道（34、38、42、46、>165，如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）
 * @note 禁用的信道会被标记（`BEST_CHAN_SCAN_FLAGS_DISABLED`）但不参与扫描
 * @note 如果起始信道无效（未找到），返回 `-EOPNOTSUPP`
 * @note 如果所有信道都被跳过或禁用，返回 `-1`（`req.n_channels <= 0`）
 * @note 函数会释放分配的信道数组内存
 *
 * @see atbm_dev_best_channel_scan_optional_process() - 扫描指定信道列表的最佳信道扫描函数
 * @see atbm_internal_channel_auto_select() - 内部信道自动选择扫描函数
 * @see atbm_internal_channel_auto_select_results() - 处理最佳信道自动选择结果函数
 * @see doc/扫描流程说明.md - 扫描流程详细说明
 */
int atbm_dev_best_channel_scan_end_process(struct ieee80211_sub_if_data *sdata,
														u8  start_channel,u8 end_channel,
														struct ieee80211_internal_channel_auto_select_results *results,
														Best_Channel_Scan_Result *scan_result){
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_supported_band *sband;
	struct ieee80211_internal_channel_auto_select_req req;
	int band;
	int i, start = 0, /*id = 0, */result_id = 0;
	int ret = 0;

	memset(&req, 0, sizeof(req));
	atbm_printk_err("channel num:%d\n", CHANNEL_NUM);
	req.channels = (u8 *)atbm_kmalloc(CHANNEL_NUM, GFP_KERNEL);
	if(!req.channels){
		ret = -1;
		goto exit;
	}

	for (band = 0; band < IEEE80211_NUM_BANDS; band++) {
		sband = local->hw.wiphy->bands[band];
		if (!sband)
			continue;
		/*
		*2.4G channel and 5G
		*/
		for(i = 0;i<sband->n_channels;i++){
			if(start == 0 && channel_hw_value(&sband->channels[i]) >= start_channel){
				start = 1;
			}
			if(start == 1){
#ifndef CONFIG_ATBM_5G_PRETEND_2G
				if(channel_hw_value(&sband->channels[i]) == 34
					|| channel_hw_value(&sband->channels[i]) == 38
					|| channel_hw_value(&sband->channels[i]) == 42
					|| channel_hw_value(&sband->channels[i]) == 46
					|| channel_hw_value(&sband->channels[i]) > 165){
					atbm_printk_err("skip unsupported channel:%d\n", channel_hw_value(&sband->channels[i]));
				}else
#endif
				{
					scan_result->chan[result_id].chan = channel_hw_value(&sband->channels[i]);
					if(sband->channels[i].flags & IEEE80211_CHAN_DISABLED){
						scan_result->chan[result_id].chan_flags |= BEST_CHAN_SCAN_FLAGS_DISABLED;
						atbm_printk_err("skip disabled channel:%d\n", channel_hw_value(&sband->channels[i]));
					}else{
						req.channels[req.n_channels] = channel_hw_value(&sband->channels[i]);
						req.n_channels++;
						atbm_printk_err("Valid channel:%d\n", channel_hw_value(&sband->channels[i]));
					}
					result_id++;
				}
			}
			atbm_printk_err("channel:%d end:%d\n", channel_hw_value(&sband->channels[i]), end_channel);
			if(channel_hw_value(&sband->channels[i]) >= end_channel){
				if(start)
					goto scan_req;
				else
					break;
			}
		}
	}
	atbm_printk_err("Unvalid channel %d %d\n", start_channel, end_channel);
	ret = -EOPNOTSUPP;
	goto exit;
scan_req:
	scan_result->support_chan_num = result_id;
	if(WARN_ON(req.n_channels <= 0))
		return -1;

	if(atbm_internal_channel_auto_select(sdata,&req) == false){
		ret = -EOPNOTSUPP;
		goto exit;
	}

exit:
	if(req.channels){
		atbm_kfree(req.channels);
	}
	return ret;
}


/**
 * @brief 最佳信道扫描可选处理函数（支持指定信道列表）
 *
 * @details 该函数用于处理指定信道列表的最佳信道扫描，与 `atbm_dev_best_channel_scan_end_process()` 不同，
 *          此函数支持扫描用户指定的信道列表，而不是连续的信道范围。
 *
 * **处理流程**:
 *
 * **步骤1：初始化扫描请求**
 * - 分配信道数组内存（`CHANNEL_NUM` 大小）
 * - 初始化 `ieee80211_internal_channel_auto_select_req` 结构体
 *
 * **步骤2：遍历指定信道列表**
 * - 遍历所有支持的频段（2.4G 和 5G）
 * - 对每个频段，遍历所有支持的信道
 * - 查找 `channel_list` 中指定的每个信道
 *
 * **步骤3：验证和过滤信道**
 * - **匹配指定信道**: 如果当前信道在 `channel_list` 中，进行验证
 * - **跳过不支持的信道**（如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）:
 *   - 信道 34、38、42、46（某些5G频段不支持）
 *   - 信道 > 165（超出支持范围）
 * - **标记禁用信道**: 如果信道被禁用（`IEEE80211_CHAN_DISABLED`），
 *   设置 `BEST_CHAN_SCAN_FLAGS_DISABLED` 标志，但不加入扫描请求
 * - **有效信道**: 如果信道有效且未被禁用，加入扫描请求（`req.channels`）
 *
 * **步骤4：构建扫描结果**
 * - 将每个匹配的信道信息保存到 `scan_result->chan[result_id]`
 * - 设置 `scan_result->support_chan_num = result_id`（实际匹配的信道数量）
 * - 如果所有指定信道都已处理（`result_id >= channel_quantity`），跳转到扫描请求
 *
 * **步骤5：执行扫描**
 * - 检查是否有有效信道（`req.n_channels > 0`）
 * - 调用 `atbm_internal_channel_auto_select()` 执行内部扫描
 * - 扫描结果会填充到 `results` 结构体中
 *
 * **与 `atbm_dev_best_channel_scan_end_process()` 的区别**:
 * - `atbm_dev_best_channel_scan_end_process()`: 扫描连续的信道范围（`start_channel` 到 `end_channel`）
 * - `atbm_dev_best_channel_scan_optional_process()`: 扫描指定的信道列表（`channel_list` 中的信道）
 *
 * **信道验证规则**:
 * - 必须存在于硬件支持的频段中
 * - 不能是不支持的信道（34、38、42、46、>165，如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）
 * - 禁用的信道会被标记但不参与扫描
 *
 * @param sdata 指向ieee80211_sub_if_data结构体的指针，表示子接口数据
 * @param channel_list 指向u8数组的指针，包含要扫描的信道列表（输入）
 *                     【客户传入要求】匹配用 channel_list[result_id] 对硬件信道，
 *                     硬件按 2.4G→5G、信道号升序枚举。因此列表必须同样按
 *                     2.4G→5G、信道号升序、中间不留 0。乱序如 [11,6,1] 会对不上后面的信道导致出错，需要特别注意。
 * @param channel_quantity 要扫描的信道数量（channel_list数组的大小）
 * @param results 指向ieee80211_internal_channel_auto_select_results结构体的指针，
 *                用于输出扫描结果和最佳信道选择结果（输出）
 * @param scan_result 指向Best_Channel_Scan_Result结构体的指针，用于输出扫描结果
 *                    - 输入：未使用
 *                    - 输出：包含匹配的信道列表（`chan[]`）和支持的信道数量（`support_chan_num`）
 *
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -1: 内存分配失败或没有有效信道
 *         - -EOPNOTSUPP: 不支持的操作（未找到指定信道或扫描失败）
 *
 * @note 该函数支持扫描用户指定的信道列表，而不是连续的信道范围
 * @note 客户传入的 channel_list 必须按硬件枚举顺序：先 2.4G 再 5G，信道号升序，中间不能插 0；不按此顺序会匹配失败，驱动侧不改匹配逻辑。
 * @note 函数会跳过不支持的信道（34、38、42、46、>165，如果未启用 `CONFIG_ATBM_5G_PRETEND_2G`）
 * @note 禁用的信道会被标记（`BEST_CHAN_SCAN_FLAGS_DISABLED`）但不参与扫描
 * @note 如果所有指定信道都未找到或不支持，返回 `-EOPNOTSUPP`
 * @note 如果所有指定信道都被禁用，返回 `-1`（`req.n_channels <= 0`）
 * @note 函数会释放分配的信道数组内存
 *
 * @see atbm_dev_best_channel_scan_end_process() - 扫描连续信道范围的最佳信道扫描函数
 * @see atbm_internal_channel_auto_select() - 内部信道自动选择扫描函数
 * @see atbm_internal_channel_auto_select_results() - 处理最佳信道自动选择结果函数
 * @see doc/扫描流程说明.md - 扫描流程详细说明
 */
int atbm_dev_best_channel_scan_optional_process(struct ieee80211_sub_if_data *sdata,
														u8 * channel_list,u8 channel_quantity,
														struct ieee80211_internal_channel_auto_select_results *results,
														Best_Channel_Scan_Result *scan_result){
	struct ieee80211_local *local = sdata->local;
	struct ieee80211_supported_band *sband;
	struct ieee80211_internal_channel_auto_select_req req;
	int band;
	int i, /*id = 0, */result_id = 0;
	int ret = 0;

	memset(&req, 0, sizeof(req));
	atbm_printk_err("channel num:%d\n", CHANNEL_NUM);
	req.channels = (u8 *)atbm_kmalloc(CHANNEL_NUM, GFP_KERNEL);
	if(!req.channels){
		ret = -1;
		goto exit;
	}

	for (band = 0; band < IEEE80211_NUM_BANDS; band++) {
		sband = local->hw.wiphy->bands[band];
		if (!sband)
			continue;
		/*
		*2.4G channel and 5G
		*/
		for(i = 0;i<sband->n_channels;i++){
			/* 只对 channel_list[result_id]，要求客户列表与硬件枚举同序（2.4G→5G、信道号升序） */
			if(channel_hw_value(&sband->channels[i]) == channel_list[result_id]){
#ifndef CONFIG_ATBM_5G_PRETEND_2G
				if(channel_hw_value(&sband->channels[i]) == 34
					|| channel_hw_value(&sband->channels[i]) == 38
					|| channel_hw_value(&sband->channels[i]) == 42
					|| channel_hw_value(&sband->channels[i]) == 46
					|| channel_hw_value(&sband->channels[i]) > 165){
					atbm_printk_err("skip unsupported channel:%d\n", channel_hw_value(&sband->channels[i]));
				}else
#endif
				{
					scan_result->chan[result_id].chan = channel_hw_value(&sband->channels[i]);
					if(sband->channels[i].flags & IEEE80211_CHAN_DISABLED){
						scan_result->chan[result_id].chan_flags |= BEST_CHAN_SCAN_FLAGS_DISABLED;
						atbm_printk_err("skip disabled channel:%d\n", channel_hw_value(&sband->channels[i]));
					}else{
						req.channels[req.n_channels] = channel_hw_value(&sband->channels[i]);
						req.n_channels++;
						atbm_printk_err("Valid channel:%d\n", channel_hw_value(&sband->channels[i]));
					}
					result_id++;
				}
			}
			//atbm_printk_err("channel:%d end:%d\n", channel_hw_value(&sband->channels[i]), end_channel);
			if(result_id >= channel_quantity){
					goto scan_req;
			}
		}
	}
	ret = -EOPNOTSUPP;
	goto exit;
scan_req:
	scan_result->support_chan_num = result_id;
	/* 指定信道都找到但全部 DISABLED 时 n_channels==0，必须走 exit 释放 req.channels */
	if(WARN_ON(req.n_channels <= 0)){
		ret = -1;
		goto exit;
	}

	if(atbm_internal_channel_auto_select(sdata,&req) == false){
		ret = -EOPNOTSUPP;
		goto exit;
	}

exit:
	if(req.channels){
		atbm_kfree(req.channels);
	}
	return ret;
}

#ifdef CONFIG_ATBM_MONITOR_SPECIAL_MAC
bool atbm_internal_mac_monitor(struct ieee80211_hw *hw,struct ieee80211_internal_mac_monitor *monitor)
{

	struct atbm_common *hw_priv = (struct atbm_common *)hw->priv;
	char* cmd = NULL;
	int len = 0;
	bool ret = true;

	cmd = atbm_kzalloc(ATBM_WSM_CMD_LEN,GFP_KERNEL);

	if(cmd == NULL){
		ret = false;
		goto exit;
	}

	if(monitor->flags & (IEEE80211_INTERNAL_MAC_MONITOR_START | IEEE80211_INTERNAL_MAC_MONITOR_STOP)){

		atbm_printk_err("mac_monitor:enable(%d),mac[%pM]\n",__func__,
						!!(monitor->flags&IEEE80211_INTERNAL_MAC_MONITOR_START),
						monitor->mac);
		len = scnprintf(cmd, ATBM_WSM_CMD_LEN, ATBM_WSM_MONITOR_MAC,monitor->index,
						!!(monitor->flags&IEEE80211_INTERNAL_MAC_MONITOR_START),
						monitor->mac[0],monitor->mac[1],
						monitor->mac[2],monitor->mac[3],
						monitor->mac[4],monitor->mac[5]);

		if(len<=0){
			ret = false;
			goto exit;
		}

		if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
			ret = false;
			goto exit;
		}
	}

	if(monitor->flags & IEEE80211_INTERNAL_MAC_MONITOR_RESULTS){

		int i = 0;
		if(wsm_read_mib(hw_priv,WSM_MIB_ID_GET_MONITOR_MAC_STATUS,cmd,ATBM_WSM_CMD_LEN,0) != 0){
			ret = false;
			goto exit;
		}

		for (i = 0;i<IEEE80211_INTERNAL_MAC_MONITOR_RESULTS;i++){
			monitor->reults[i].found     = 	*cmd++;
			monitor->reults[i].rssi      = 	*cmd++;
			monitor->reults[i].forcestop =	*cmd++;
			monitor->reults[i].used   	 =	*cmd++;
			monitor->reults[i].index     =  *cmd++;
			monitor->reults[i].enabled   =  *cmd++;
			memcpy(monitor->reults[i].mac,cmd,6); cmd += 6;
			monitor->reults[i].delta_time = __le32_to_cpu(*((u32*)cmd)); cmd += 4;

			if(monitor->reults[i].used == 0){
				monitor->reults[i].used = 1;
				break;
			}
		}
	}

exit:
	if(cmd)
		atbm_kfree(cmd);
	return ret;
}
#endif
bool atbm_internal_request_chip_cap(struct ieee80211_hw *hw,struct ieee80211_internal_req_chip *req)
{
	struct atbm_common *hw_priv = (struct atbm_common *)hw->priv;

	if(req->flags & IEEE80211_INTERNAL_REQ_CHIP_FLAGS__CHIP_VER){
		if(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSE8){
			req->chip_version = chip_6038;
		}else if(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSEI){
			req->chip_version = chip_6032i;
		}else if(hw_priv->wsm_caps.firmwareCap &CAPABILITIES_EFUSEB){
			req->chip_version = chip_101B;
		}else {
			req->chip_version = chip_6032i;
		}
	}

	/*other code */

	return true;
}
#ifdef CONFIG_ATBM_SUPPORT_AP_CONFIG
bool atbm_internal_update_ap_conf(struct ieee80211_sub_if_data *sdata,
									     struct ieee80211_internal_ap_conf *conf_req,bool clear)
{

	if(!ieee80211_sdata_running(sdata)){
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		goto err;
	}

	if(conf_req&&conf_req->channel){
		if(ieee8011_channel_valid(&sdata->local->hw,(int)conf_req->channel) == false){
			goto err;
		}
	}

	return ieee80211_update_ap_config(sdata,conf_req,clear);
err:
	return false;
}
#endif
int atbm_internal_addr_read_bit(struct atbm_common *hw_priv,u32 addr,u8 endBit,
	u8 startBit,u32 *data )
{
	u32	reg_val=0;
	u32 regmask=0;
	int ret = 0;

	ret=atbm_direct_read_reg_32(hw_priv,addr,&reg_val);
	if(ret<0){
		goto rw_end;
	}
	regmask = ~((1<<startBit) -1);
	regmask &= ((1<<endBit) -1)|(1<<endBit);
	reg_val &= regmask;
	reg_val >>= startBit;

	*data = reg_val;
rw_end:
	return ret;
}

int atbm_internal_addr_write_bit(struct atbm_common *hw_priv,u32 addr,u8 endBit,
											u8 startBit,u32 data)
{
	u32	reg_val=0;
	u32 regmask=0;
	int ret = 0;

	ret = atbm_direct_read_reg_32(hw_priv,addr,&reg_val);

	if(ret<0){
		atbm_printk_err("%s:read err\n",__func__);
		goto rw_end;
	}
	atbm_printk_err("%s:ret(%d)\n",__func__,ret);
	regmask = ~((1<<startBit) -1);
	regmask &= ((1<<endBit) -1)|(1<<endBit);
	reg_val &= ~regmask;
	reg_val |= (data <<startBit)&regmask;
	ret = atbm_direct_write_reg_32(hw_priv,addr,reg_val);

	if(ret<0)
	{
		atbm_printk_err("%s:write err\n",__func__);
		goto rw_end;
	}

	if(ret)
		ret = 0;
rw_end:
	atbm_printk_err("%s:ret(%d)\n",__func__,ret);

	return ret;
}

#if ATBM_GPIO_CONTROL_OLD

static int atbm_internal_gpio_set(struct atbm_common *hw_priv,struct atbm_ctr_addr *gpio_addr)
{
	unsigned int status = -1;

	if(atbm_bh_is_term(hw_priv)){
		atbm_printk_err("%s:atbm term\n",__func__);
		goto exit;
	}

	status = atbm_internal_addr_write_bit(hw_priv,gpio_addr->base_addr,
			gpio_addr->start_bit+gpio_addr->width,gpio_addr->start_bit,gpio_addr->val);
exit:
	return status;
}

static int atbm_internal_gpio_get(struct atbm_common *hw_priv,struct atbm_ctr_addr *gpio_addr)
{
	unsigned int status = -1;

	if(atbm_bh_is_term(hw_priv)){
		atbm_printk_err("%s:atbm term\n",__func__);
		goto exit;
	}

	status = atbm_internal_addr_read_bit(hw_priv,gpio_addr->base_addr,
			gpio_addr->start_bit+gpio_addr->width-1,gpio_addr->start_bit,&gpio_addr->val);
exit:
	return status;
}

static struct atbm_gpio_config *atbm_internal_gpio_reqest(struct atbm_common *hw_priv,int gpio)
{
	int i = 0;
	struct atbm_gpio_config *gpio_dev = NULL;

	for(i = 0;i < ARRAY_SIZE(atbm_gpio_table);i++){
		gpio_dev = &atbm_gpio_table[i];
		if(gpio_dev->gpio == gpio){
			return gpio_dev;
		}
	}

	return NULL;

}
bool atbm_internal_gpio_config(struct atbm_common *hw_priv,int gpio,bool dir ,bool pu,bool default_val)
{
	struct atbm_gpio_config *gpio_dev = NULL;
	bool ret = true;
	int status = -1;

	gpio_dev = atbm_internal_gpio_reqest(hw_priv,gpio);

	if(gpio_dev == NULL){
		atbm_printk_err("%s:gpio (%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	gpio_dev->fun_ctrl.val = 3;
	gpio_dev->dir_ctrl.val = dir == true ? 1:0;
	gpio_dev->pup_ctrl.val = pu  == true ? 1:0;
	gpio_dev->pdu_ctrl.val = pu  == false ? 1:0;

	status = atbm_internal_gpio_set(hw_priv,&gpio_dev->fun_ctrl);

	if(status){
		atbm_printk_err("%s:gpio function(%d)(%d) is err\n",__func__,gpio,status);
		ret =  false;
		goto exit;
	}

	status = atbm_internal_gpio_set(hw_priv,&gpio_dev->dir_ctrl);

	if(status){
		atbm_printk_err("%s:gpio dir(%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	status = atbm_internal_gpio_set(hw_priv,&gpio_dev->pup_ctrl);

	if(status){
		atbm_printk_err("%s:gpio pup(%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	status = atbm_internal_gpio_set(hw_priv,&gpio_dev->pup_ctrl);

	if(status){
		atbm_printk_err("%s:gpio pdu(%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(dir == true){
		gpio_dev->out_val.val = default_val == true ? 1:0;
		status = atbm_internal_gpio_set(hw_priv,&gpio_dev->out_val);
		if(status){
			atbm_printk_err("%s:gpio out(%d) is err\n",__func__,gpio);
			ret =  false;
			goto exit;
		}
	}

	gpio_dev->flags = ATBM_GPIO_CONFIG__FUNCTION_CONFIGD;

	if(dir == true)
		gpio_dev->flags |= ATBM_GPIO_CONFIG__OUTPUT;
	else
		gpio_dev->flags |= ATBM_GPIO_CONFIG__INPUT;

	if(pu)
		gpio_dev->flags |= ATBM_GPIO_CONFIG__PUP;
	else
		gpio_dev->flags |= ATBM_GPIO_CONFIG__PUD;
exit:
	return ret;
}

bool atbm_internal_gpio_output(struct atbm_common *hw_priv,int gpio,bool set)
{
	struct atbm_gpio_config *gpio_dev = NULL;
	bool ret =true;

	gpio_dev = atbm_internal_gpio_reqest(hw_priv,gpio);

	if(gpio_dev == NULL){
		atbm_printk_err("%s:gpio (%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(!(gpio_dev->flags & ATBM_GPIO_CONFIG__FUNCTION_CONFIGD)){
		atbm_printk_err("%s:gpio (%d) is not configed\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(!(gpio_dev->flags & ATBM_GPIO_CONFIG__OUTPUT)){
		atbm_printk_err("%s:gpio (%d) is not output mode\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	gpio_dev->out_val.val = set == true ? 1:0;

	if(atbm_internal_gpio_set(hw_priv,&gpio_dev->out_val)){
		atbm_printk_err("%s:gpio out(%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}
exit:
	return ret;
}

bool atbm_internal_gpio_input(struct atbm_common *hw_priv,int gpio,bool *set)
{
	struct atbm_gpio_config *gpio_dev = NULL;
	bool ret =true;

	gpio_dev = atbm_internal_gpio_reqest(hw_priv,gpio);

	if(gpio_dev == NULL){
		atbm_printk_err("%s:gpio (%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(!(gpio_dev->flags & ATBM_GPIO_CONFIG__FUNCTION_CONFIGD)){
		atbm_printk_err("%s:gpio (%d) is not configed\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(!(gpio_dev->flags & ATBM_GPIO_CONFIG__INPUT)){
		atbm_printk_err("%s:gpio (%d) is not input mode\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	if(atbm_internal_gpio_get(hw_priv,&gpio_dev->in_val)){
		atbm_printk_err("%s:gpio out(%d) is err\n",__func__,gpio);
		ret =  false;
		goto exit;
	}

	*set = gpio_dev->in_val.val ? true:false;
exit:
	return ret;
}
#endif //#if ATBM_GPIO_CONTROL_OLD

static char *atbm_trim_token_space(char *token)
{
	char *end = NULL;

	if (token == NULL) {
		return NULL;
	}

	while ((*token == ' ') || (*token == '\t') || (*token == '\r') || (*token == '\n')) {
		token++;
	}

	if (*token == '\0') {
		return token;
	}

	end = token + strlen(token) - 1;
	while ((end >= token) &&
		((*end == ' ') || (*end == '\t') || (*end == '\r') || (*end == '\n'))) {
		*end = '\0';
		end--;
	}

	return token;
}

static int atbm_parse_temp_dcxo_line(char *line, s16 *table, int max_elements)
{
	char *token = NULL;
	int index = 0;

	if ((line == NULL) || (table == NULL) || (max_elements <= 0)) {
		return 0;
	}

	for (token = atbm_CmdLine_strtok_V2(line, ",");
		(token != NULL) && (index < max_elements);
		token = atbm_CmdLine_strtok_V2(NULL, ",")) {
		token = atbm_trim_token_space(token);
		if ((token == NULL) || (*token == '\0')) {
			continue;
		}
		table[index++] = atbm_CmdLine_String2SignInteger(token);
	}

	return index;
}

int atbm_read_temp_dcxo_table(struct atbm_common *hw_priv, struct atbm_temp_dcxo_table *temp_dcxo_talbe)
{
	int /*i=0, */strLen = 0, readnum = 0;
	char *file = NULL;
	char *readbuf=NULL;
	char *pTempTable = NULL;
	char *pDcxoTable = NULL;
	char temp_table[128] = {0};
	char delta_dcxo_table[128] = {0};
	char *line_end = NULL;

#ifdef SPECIFY_CONFIG_FILE_PATH
	file = atbm_get_temp_dcxo_table_pathfile(hw_priv);
#else

#ifdef CONFIG_TEMP_DCXO_TABLE
	file = CONFIG_TEMP_DCXO_TABLE;
#else
	file = "/tmp/temp_dcxo_table.txt";
#endif

#endif

	if(temp_dcxo_talbe == NULL)
	{
		atbm_printk_err("Invalid parameter,temp_dcxo_talbe == NULL\n");
		return -1;
	}
	if(file == NULL)
	{
		atbm_printk_err("Invalid parameter,file == NULL\n");
		return -1;
	}
	readbuf = atbm_kmalloc(1024, GFP_KERNEL);
	if(readbuf == NULL)
	{
		atbm_printk_err("alloc fail,readbuf == NULL\n");
		return -1;
	}

	atbm_printk_always("file:%s\n", file);
	memset(readbuf, 0, 1024);
	if((readnum = atbm_access_file(file,readbuf,1024,1)) > 0)
	{
		if (readnum >= 1024) {
			readnum = 1023;
		}
		readbuf[readnum] = '\0';
		atbm_printk_always("%s\n", readbuf);
		pTempTable = strstr(readbuf, "temp_table");
		pDcxoTable = strstr(readbuf, "delta_dcxo_table");
		if(pTempTable && pDcxoTable &&
			(pDcxoTable > (pTempTable + strlen("temp_table="))))
		{
			strLen = pDcxoTable - (pTempTable+strlen("temp_table="));
			if (strLen >= sizeof(temp_table)) {
				strLen = sizeof(temp_table) - 1;
			}
			memcpy(temp_table, pTempTable+strlen("temp_table="), strLen);
			temp_table[strLen] = '\0';
			atbm_parse_temp_dcxo_line(temp_table,
				temp_dcxo_talbe->temp_table,
				TEMP_DCXO_ELEMENTS_MAX);
		}
		else
			atbm_printk_err("Invalid parameter,temp_table == NULL\n");

		if(pDcxoTable)
		{
			pDcxoTable += strlen("delta_dcxo_table=");
			line_end = strpbrk(pDcxoTable, "\r\n");
			if (line_end != NULL) {
				strLen = line_end - pDcxoTable;
			} else {
				strLen = strlen(pDcxoTable);
			}
			if (strLen >= sizeof(delta_dcxo_table)) {
				strLen = sizeof(delta_dcxo_table) - 1;
			}
			memcpy(delta_dcxo_table, pDcxoTable, strLen);
			delta_dcxo_table[strLen] = '\0';
			atbm_parse_temp_dcxo_line(delta_dcxo_table,
				temp_dcxo_talbe->delta_dcxo_table,
				TEMP_DCXO_ELEMENTS_MAX);
		}
		else
			atbm_printk_err("Invalid parameter,delta_dcxo_table == NULL\n");
	}

	atbm_kfree(readbuf);
	return 0;
}

#define TEMP_DUTY_TEMP_MIN	(-40)
#define TEMP_DUTY_TEMP_MAX	127
#define TEMP_DUTY_RATIO_MIN	10
#define TEMP_DUTY_RATIO_MAX	100

static const s8 atbm_builtin_temp_thr_table[TEMP_DUTY_TABLE_ELEMENTS_MAX] = {
	40, 55, 65, 75, 85, 95, 105, 115
};
static const u8 atbm_builtin_max_duty_ratio_table[TEMP_DUTY_TABLE_ELEMENTS_MAX] = {
	100, 85, 50, 40, 30, 20, 10, 10
};

void atbm_temp_duty_table_set_builtin_default(struct atbm_temp_duty_table *table)
{
	if (!table)
		return;

	memcpy(table->temp_thr_table, atbm_builtin_temp_thr_table,
	       sizeof(table->temp_thr_table));
	memcpy(table->max_duty_ratio_table, atbm_builtin_max_duty_ratio_table,
	       sizeof(table->max_duty_ratio_table));
}

int atbm_temp_duty_table_validate(const struct atbm_temp_duty_table *table)
{
	int i;

	if (!table)
		return -EINVAL;

	for (i = 0; i < TEMP_DUTY_TABLE_ELEMENTS_MAX; i++) {
		if (table->temp_thr_table[i] < TEMP_DUTY_TEMP_MIN ||
		    table->temp_thr_table[i] > TEMP_DUTY_TEMP_MAX) {
			atbm_printk_err("temp[%d]=%d out of range [%d,%d]\n",
					i, table->temp_thr_table[i],
					TEMP_DUTY_TEMP_MIN, TEMP_DUTY_TEMP_MAX);
			return -EINVAL;
		}
		if (table->max_duty_ratio_table[i] < TEMP_DUTY_RATIO_MIN ||
		    table->max_duty_ratio_table[i] > TEMP_DUTY_RATIO_MAX) {
			atbm_printk_err("duty[%d]=%u out of range [%d,%d]\n",
					i, table->max_duty_ratio_table[i],
					TEMP_DUTY_RATIO_MIN, TEMP_DUTY_RATIO_MAX);
			return -EINVAL;
		}
	}

	for (i = 1; i < TEMP_DUTY_TABLE_ELEMENTS_MAX; i++) {
		if (table->temp_thr_table[i] <= table->temp_thr_table[i - 1]) {
			atbm_printk_err("temp thresholds must be strictly ascending\n");
			return -EINVAL;
		}
	}

	return 0;
}

static int atbm_parse_temp_duty_line(char *line, void *table, int max_elements,
				     bool is_temp)
{
	char *token = NULL;
	int index = 0;
	int i;
	s16 val_buf[TEMP_DUTY_TABLE_ELEMENTS_MAX];

	if ((line == NULL) || (table == NULL) || (max_elements <= 0))
		return 0;

	for (token = atbm_CmdLine_strtok_V2(line, ",");
	     (token != NULL) && (index < max_elements);
	     token = atbm_CmdLine_strtok_V2(NULL, ",")) {
		token = atbm_trim_token_space(token);
		if ((token == NULL) || (*token == '\0'))
			continue;
		val_buf[index++] = atbm_CmdLine_String2SignInteger(token);
	}

	if (is_temp) {
		s8 *temp_tbl = (s8 *)table;

		for (i = 0; i < index; i++)
			temp_tbl[i] = (s8)val_buf[i];
	} else {
		u8 *duty_tbl = (u8 *)table;

		for (i = 0; i < index; i++)
			duty_tbl[i] = (u8)val_buf[i];
	}

	return index;
}

static int atbm_parse_temp_duty_config_buf(char *readbuf,
					   struct atbm_temp_duty_table *table)
{
	char *pTemp = NULL;
	char *pDuty = NULL;
	char temp_line[128] = {0};
	char duty_line[128] = {0};
	int strLen = 0;
	char *line_end = NULL;
	int temp_cnt = 0;
	int duty_cnt = 0;

	pTemp = strstr(readbuf, "temp_thr_table");
	pDuty = strstr(readbuf, "max_duty_ratio_table");
	if (!pTemp || !pDuty ||
	    (pDuty <= (pTemp + strlen("temp_thr_table=")))) {
		atbm_printk_err("invalid temp duty config format\n");
		return -EINVAL;
	}

	strLen = pDuty - (pTemp + strlen("temp_thr_table="));
	if (strLen >= (int)sizeof(temp_line))
		strLen = sizeof(temp_line) - 1;
	memcpy(temp_line, pTemp + strlen("temp_thr_table="), strLen);
	temp_line[strLen] = '\0';
	temp_cnt = atbm_parse_temp_duty_line(temp_line, table->temp_thr_table,
					     TEMP_DUTY_TABLE_ELEMENTS_MAX, true);

	pDuty += strlen("max_duty_ratio_table=");
	line_end = strpbrk(pDuty, "\r\n");
	if (line_end != NULL)
		strLen = line_end - pDuty;
	else
		strLen = strlen(pDuty);
	if (strLen >= (int)sizeof(duty_line))
		strLen = sizeof(duty_line) - 1;
	memcpy(duty_line, pDuty, strLen);
	duty_line[strLen] = '\0';
	duty_cnt = atbm_parse_temp_duty_line(duty_line,
					     table->max_duty_ratio_table,
					     TEMP_DUTY_TABLE_ELEMENTS_MAX, false);

	if (temp_cnt != TEMP_DUTY_TABLE_ELEMENTS_MAX ||
	    duty_cnt != TEMP_DUTY_TABLE_ELEMENTS_MAX) {
		atbm_printk_err("temp duty table count invalid: temp=%d duty=%d (need %d)\n",
				  temp_cnt, duty_cnt, TEMP_DUTY_TABLE_ELEMENTS_MAX);
		return -EINVAL;
	}

	return 0;
}

int atbm_read_temp_duty_user_table(struct atbm_common *hw_priv,
				   struct atbm_temp_duty_table *table)
{
	int readnum = 0;
	char *file = NULL;
	char *readbuf = NULL;

	if (!table || !hw_priv)
		return -EINVAL;

	file = atbm_get_temp_duty_user_table_pathfile(hw_priv);

	readbuf = atbm_kmalloc(1024, GFP_KERNEL);
	if (!readbuf) {
		atbm_printk_err("alloc fail, readbuf == NULL\n");
		return -ENOMEM;
	}

	atbm_printk_always("read temp duty table from %s\n", file);
	memset(readbuf, 0, 1024);
	readnum = atbm_access_file(file, readbuf, 1024, 1);
	if (readnum <= 0) {
		atbm_printk_err("read temp duty table file failed: %s\n", file);
		atbm_kfree(readbuf);
		return -ENOENT;
	}

	if (readnum >= 1024)
		readnum = 1023;
	readbuf[readnum] = '\0';
	atbm_printk_always("%s\n", readbuf);

	if (atbm_parse_temp_duty_config_buf(readbuf, table)) {
		atbm_kfree(readbuf);
		return -EINVAL;
	}

	atbm_kfree(readbuf);
	return 0;
}

char *atbm_strtok(char* str, const char *delimit)
{
    static char *tmp = NULL;
    char *ret = NULL;
	char *p = NULL;
	int i;

    if(delimit == NULL){
		return str;
	}

    if(str != NULL){
		tmp = str;
	}

    if(tmp == NULL){
		return NULL;
	}

    ret = tmp;
    p = strstr(tmp, delimit);
    if(p != NULL){
        tmp = p + strlen(delimit);
        for(i = 0; i < strlen(delimit); i ++){
            *(p + i) = '\0';
        }
    }
	else{
        tmp = NULL;
    }

    return ret;
}

int atbm_read_max_power_for_specific_channel(char *src_file, struct atbm_chan_max_power_table *chan_max_power)
{
	int readnum = 0;
	char *token[64] = {NULL};
	int i = 0;
	int chan_index = 0;
	int power_index = 0;
	u8 channel[CHANNEL_MAX_POWER_ELEMENTS_MAX] = {0};
	int power[CHANNEL_MAX_POWER_ELEMENTS_MAX] = {0};
	u8 u8_power[CHANNEL_MAX_POWER_ELEMENTS_MAX] = {0};
	char *readbuf = NULL;
	char *pstr = NULL;

	readbuf = atbm_kmalloc(1024+1, GFP_KERNEL);
	if(!readbuf){
		atbm_printk_err("readbuf malloc error! \n");
		return -1;
	}

	readbuf[1024] = '\0';
	memset(readbuf, 0, 1024);
	if((readnum = atbm_access_file(src_file,readbuf,1024,1)) <= 0)
	{
		atbm_kfree(readbuf);
		return -1;
	}

	token[i] = atbm_strtok(readbuf, "\n");
	while((token[i] != NULL) && (i < 63))
	{
		i++;
		token[i] = atbm_strtok(NULL, "\n");
	}

	for (i=0;(i<64)&&(token[i]!=NULL);i++)
	{
		atbm_printk_always("%s\n", token[i]?token[i]:"NULL");
		pstr = strstr(token[i], "CHAN=");
		if((pstr) && (chan_index < CHANNEL_MAX_POWER_ELEMENTS_MAX))
		{
			int ch;
			sscanf(pstr, "CHAN=%d", &ch);
			channel[chan_index++] = (u8)ch;
			continue;
		}
		pstr = strstr(token[i], "POWER_MAX=");
		if((pstr) && (power_index < CHANNEL_MAX_POWER_ELEMENTS_MAX))
		{
			sscanf(pstr, "POWER_MAX=%d", &power[power_index]);
			u8_power[power_index] = (power[power_index]*4)/10;
			power_index++;
		}
	}

	//for (i=0;i<CHANNEL_MAX_POWER_ELEMENTS_MAX;i++)
	{
		//atbm_printk_always("%d=%d,0x%x\n", channel[i], power[i], u8_power[i]);
	}

	memcpy(chan_max_power->channel_tbl, channel, sizeof(channel));
	memcpy(chan_max_power->max_power_tbl, u8_power, sizeof(u8_power));


	if(readbuf)
		atbm_kfree(readbuf);
	return 0;
}

/* Standard 5G channel sets for channel-max-power config expand/validate */
static const u8 atbm_ch_max_pwr_5g_20m[] = {
	36, 40, 44, 48, 52, 56, 60, 64,
	100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144,
	149, 153, 157, 161, 165
};
static const u8 atbm_ch_max_pwr_5g_40m[] = {
	38, 46, 54, 62, 102, 110, 118, 126, 134, 142, 151, 159
};
static const u8 atbm_ch_max_pwr_5g_80m[] = {
	42, 58, 106, 122, 138, 155
};

/**
 * atbm_ch_max_pwr_trim - trim leading/trailing spaces/tabs/CR of an in-place string
 * @s: mutable C string
 *
 * Return: pointer to first non-space character (may be empty string).
 */
static char *atbm_ch_max_pwr_trim(char *s)
{
	int len;

	if (!s)
		return s;
	while (*s == ' ' || *s == '\t')
		s++;
	len = strlen(s);
	while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r'))
		s[--len] = '\0';
	return s;
}

/**
 * atbm_ch_max_pwr_step - implicit expand step by band/bw
 * @band: 0=2.4G, 1=5G
 * @bw_idx: 0=20M, 1=40M, 2=80M
 *
 * Return: channel step used for range expansion.
 */
static int atbm_ch_max_pwr_step(u8 band, u8 bw_idx)
{
	if (band == 0)
		return 1;
	if (bw_idx == 0)
		return 4;
	if (bw_idx == 1)
		return 8;
	return 16;
}

/**
 * atbm_ch_max_pwr_channel_valid - check channel against band/bw standard set
 * @band: 0=2.4G, 1=5G
 * @bw_idx: 0=20M, 1=40M, 2=80M
 * @ch: channel number
 *
 * 5G 20M uses primary channels; 5G 40M/80M use center channels only.
 *
 * Return: true if legal, false otherwise.
 */
static bool atbm_ch_max_pwr_channel_valid(u8 band, u8 bw_idx, int ch)
{
	const u8 *tbl;
	int n, i;

	if (band == 0)
		return (ch >= 1 && ch <= 14);

	if (bw_idx == 0) {
		tbl = atbm_ch_max_pwr_5g_20m;
		n = ARRAY_SIZE(atbm_ch_max_pwr_5g_20m);
	} else if (bw_idx == 1) {
		tbl = atbm_ch_max_pwr_5g_40m;
		n = ARRAY_SIZE(atbm_ch_max_pwr_5g_40m);
	} else if (bw_idx == 2) {
		tbl = atbm_ch_max_pwr_5g_80m;
		n = ARRAY_SIZE(atbm_ch_max_pwr_5g_80m);
	} else {
		return false;
	}

	for (i = 0; i < n; i++) {
		if (tbl[i] == ch)
			return true;
	}
	return false;
}

/**
 * atbm_ch_max_pwr_add_or_override - append entry or override same key
 * @ptable: destination table
 * @pentry: in/out current entry count
 * @band: 0=2.4G, 1=5G
 * @bw_idx: 0=20M, 1=40M, 2=80M
 * @ch: channel number
 * @max_01dbm: max power in 0.1dBm
 *
 * Same (band,channel,bw) keeps later power (override). Validates channel first.
 *
 * Return: 0 on success, -EINVAL on illegal channel or table full.
 */
static int atbm_ch_max_pwr_add_or_override(struct atbm_channel_max_power_table *ptable,
					  int *pentry, u8 band, u8 bw_idx, int ch, s16 max_01dbm)
{
	int i;

	if (!ptable || !pentry)
		return -EINVAL;

	if (!atbm_ch_max_pwr_channel_valid(band, bw_idx, ch)) {
		atbm_printk_err("%s: invalid channel band=%u bw=%u ch=%d\n",
				__func__, band, bw_idx, ch);
		return -EINVAL;
	}

	for (i = 0; i < *pentry; i++) {
		if (ptable->entries[i].band == band &&
		    ptable->entries[i].channel == (u8)ch &&
		    ptable->entries[i].bw == bw_idx) {
			ptable->entries[i].max_power_01dbm = max_01dbm;
			return 0;
		}
	}

	if (*pentry >= ATBM_CHANNEL_MAX_POWER_MAX_ENTRIES) {
		atbm_printk_err("%s: too many entries, max=%d\n",
				__func__, ATBM_CHANNEL_MAX_POWER_MAX_ENTRIES);
		return -EINVAL;
	}

	ptable->entries[*pentry].band = band;
	ptable->entries[*pentry].bw = bw_idx;
	ptable->entries[*pentry].channel = (u8)ch;
	ptable->entries[*pentry].reserved = 0;
	ptable->entries[*pentry].max_power_01dbm = max_01dbm;
	(*pentry)++;
	return 0;
}

/**
 * atbm_ch_max_pwr_expand_channel_spec - parse/expand channel field into table
 * @ch_str: channel spec: single | start-end | a/b/c
 * @band: 0=2.4G, 1=5G
 * @bw_idx: 0=20M, 1=40M, 2=80M
 * @max_01dbm: max power in 0.1dBm applied to all expanded channels
 * @ptable: destination table
 * @pentry: in/out entry count
 *
 * Rejects explicit step (':') and mixed nested forms (both '/' and '-').
 * On any failure, caller must discard @ptable contents.
 *
 * Return: 0 on success, -EINVAL on syntax/validity/limit errors.
 */
static int atbm_ch_max_pwr_expand_channel_spec(const char *ch_str, u8 band, u8 bw_idx,
					       s16 max_01dbm,
					       struct atbm_channel_max_power_table *ptable,
					       int *pentry)
{
	char buf[128];
	char *p;
	char *endptr;
	int step;
	int ret;

	if (!ch_str || !ch_str[0] || !ptable || !pentry || strlen(ch_str) >= sizeof(buf))
		return -EINVAL;

	if (strchr(ch_str, ':')) {
		atbm_printk_err("%s: explicit step syntax not supported: %s\n",
				__func__, ch_str);
		return -EINVAL;
	}

	/* Mixed nested forms like 36/40-48 are rejected */
	if (strchr(ch_str, '/') && strchr(ch_str, '-')) {
		atbm_printk_err("%s: mixed range/group not supported: %s\n",
				__func__, ch_str);
		return -EINVAL;
	}

	memcpy(buf, ch_str, strlen(ch_str) + 1);
	step = atbm_ch_max_pwr_step(band, bw_idx);

	if (strchr(buf, '/')) {
		for (p = buf; p && *p; ) {
			char *tok = p;
			char *slash = strchr(p, '/');
			int ch;

			if (slash) {
				*slash = '\0';
				p = slash + 1;
			} else {
				p = NULL;
			}
			tok = atbm_ch_max_pwr_trim(tok);
			if (!tok[0]) {
				atbm_printk_err("%s: empty group token in '%s'\n",
						__func__, ch_str);
				return -EINVAL;
			}
			ch = (int)simple_strtol(tok, &endptr, 10);
			if (endptr == tok || *endptr != '\0') {
				atbm_printk_err("%s: bad group token '%s' in '%s'\n",
						__func__, tok, ch_str);
				return -EINVAL;
			}
			ret = atbm_ch_max_pwr_add_or_override(ptable, pentry, band, bw_idx, ch, max_01dbm);
			if (ret)
				return ret;
		}
		return 0;
	}

	if (strchr(buf, '-')) {
		char *dash = strchr(buf, '-');
		char *left;
		char *right;
		int start, end, ch;

		*dash = '\0';
		left = atbm_ch_max_pwr_trim(buf);
		right = atbm_ch_max_pwr_trim(dash + 1);
		if (!left[0] || !right[0]) {
			atbm_printk_err("%s: bad range '%s'\n", __func__, ch_str);
			return -EINVAL;
		}
		start = (int)simple_strtol(left, &endptr, 10);
		if (endptr == left || *endptr != '\0') {
			atbm_printk_err("%s: bad range start '%s'\n", __func__, ch_str);
			return -EINVAL;
		}
		end = (int)simple_strtol(right, &endptr, 10);
		if (endptr == right || *endptr != '\0') {
			atbm_printk_err("%s: bad range end '%s'\n", __func__, ch_str);
			return -EINVAL;
		}
		if (start > end) {
			atbm_printk_err("%s: reverse range '%s'\n", __func__, ch_str);
			return -EINVAL;
		}
		if (((end - start) % step) != 0) {
			atbm_printk_err("%s: range '%s' not aligned to step=%d\n",
					__func__, ch_str, step);
			return -EINVAL;
		}
		for (ch = start; ch <= end; ch += step) {
			ret = atbm_ch_max_pwr_add_or_override(ptable, pentry, band, bw_idx, ch, max_01dbm);
			if (ret)
				return ret;
		}
		return 0;
	}

	{
		char *tok = atbm_ch_max_pwr_trim(buf);
		int ch = (int)simple_strtol(tok, &endptr, 10);

		if (!tok[0] || endptr == tok || *endptr != '\0') {
			atbm_printk_err("%s: bad single channel '%s'\n", __func__, ch_str);
			return -EINVAL;
		}
		return atbm_ch_max_pwr_add_or_override(ptable, pentry, band, bw_idx, ch, max_01dbm);
	}
}

int atbm_read_channel_max_power_table(char *src_file, struct atbm_channel_max_power_table *ptable)
{
	/*
	 * Read new-format set_channel_max_power_table*.txt.
	 * channel field may be single / start-end / a/b/c; expanded then validated.
	 * Return: 0 success, -ENOENT missing file, -ENOMEM, -EINVAL bad content.
	 * On -EINVAL, *ptable is cleared (no partial enable table).
	 */
	int readnum = 0;
	char *token[128] = {NULL};
	char *readbuf = NULL;
	int i = 0;
	int entry = 0;
	int enable_seen = 0;
	char *line = NULL;

	if (!src_file || !ptable)
		return -EINVAL;

	memset(ptable, 0, sizeof(*ptable));
	ptable->version = 1;

	readbuf = atbm_kmalloc(2048 + 1, GFP_KERNEL);
	if (!readbuf) {
		atbm_printk_err("%s: readbuf malloc error\n", __func__);
		return -ENOMEM;
	}
	memset(readbuf, 0, 2048 + 1);

	readnum = atbm_access_file(src_file, readbuf, 2048, 1);
	if (readnum <= 0) {
		atbm_kfree(readbuf);
		return -ENOENT;
	}

	token[0] = atbm_strtok(readbuf, "\n");
	while ((token[i] != NULL) && (i < (ARRAY_SIZE(token) - 1))) {
		i++;
		token[i] = atbm_strtok(NULL, "\n");
	}

	for (i = 0; i < ARRAY_SIZE(token) && token[i] != NULL; i++) {
		line = token[i];
		char *band = NULL;
		char *ch_str = NULL;
		char *bw_str = NULL;
		char *max_str = NULL;
		char *comma1 = NULL, *comma2 = NULL, *comma3 = NULL;
		char *endptr = NULL;
		int bw = 0, max_01dbm = 0;
		int n = 0;
		int len = 0;
		u8 band_idx = 0;
		u8 bw_idx = 0;
		int ret;

		while (*line == ' ' || *line == '\t')
			line++;

		if (line[0] == '#' || line[0] == '\0')
			continue;

		if (sscanf(line, "enable=%d", &n) == 1) {
			ptable->enable = n ? 1 : 0;
			enable_seen = 1;
			continue;
		}

		/* Optional header line */
		if (!strncmp(line, "band,channel,bw,max_01dbm", strlen("band,channel,bw,max_01dbm")))
			continue;

		atbm_printk_always("parsing line: %s\n", line);
		comma1 = strchr(line, ',');
		if (!comma1)
			goto parse_err;
		comma2 = strchr(comma1 + 1, ',');
		if (!comma2)
			goto parse_err;
		comma3 = strchr(comma2 + 1, ',');
		if (!comma3)
			goto parse_err;

		*comma1 = '\0';
		*comma2 = '\0';
		*comma3 = '\0';

		band = line;
		ch_str = comma1 + 1;
		bw_str = comma2 + 1;
		max_str = comma3 + 1;

		while (*band == ' ' || *band == '\t')
			band++;
		while (*ch_str == ' ' || *ch_str == '\t')
			ch_str++;
		while (*bw_str == ' ' || *bw_str == '\t')
			bw_str++;
		while (*max_str == ' ' || *max_str == '\t')
			max_str++;

		len = strlen(band);
		while (len > 0 && (band[len - 1] == ' ' || band[len - 1] == '\t' || band[len - 1] == '\r'))
			band[--len] = '\0';
		len = strlen(ch_str);
		while (len > 0 && (ch_str[len - 1] == ' ' || ch_str[len - 1] == '\t' || ch_str[len - 1] == '\r'))
			ch_str[--len] = '\0';
		len = strlen(bw_str);
		while (len > 0 && (bw_str[len - 1] == ' ' || bw_str[len - 1] == '\t' || bw_str[len - 1] == '\r'))
			bw_str[--len] = '\0';
		len = strlen(max_str);
		while (len > 0 && (max_str[len - 1] == ' ' || max_str[len - 1] == '\t' || max_str[len - 1] == '\r'))
			max_str[--len] = '\0';

		bw = (int)simple_strtol(bw_str, &endptr, 10);
		if (endptr == bw_str)
			goto parse_err;
		while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r')
			endptr++;
		if (*endptr != '\0')
			goto parse_err;

		max_01dbm = (int)simple_strtol(max_str, &endptr, 10);
		if (endptr == max_str)
			goto parse_err;
		while (*endptr == ' ' || *endptr == '\t' || *endptr == '\r')
			endptr++;
		if (*endptr != '\0')
			goto parse_err;

		if ((!strncmp(band, "2G4", 3)) || (!strncmp(band, "2g4", 3)))
			band_idx = 0;
		else if ((!strncmp(band, "5G", 2)) || (!strncmp(band, "5g", 2)))
			band_idx = 1;
		else
			goto parse_err;

		if (bw == 20)
			bw_idx = 0;
		else if (bw == 40)
			bw_idx = 1;
		else if (bw == 80)
			bw_idx = 2;
		else
			goto parse_err;

		/* 2.4G does not support 80M in this table */
		if (band_idx == 0 && bw_idx == 2)
			goto parse_err;

		if (max_01dbm < -200 || max_01dbm > 300)
			goto parse_err;

		ret = atbm_ch_max_pwr_expand_channel_spec(ch_str, band_idx, bw_idx,
							 (s16)max_01dbm, ptable, &entry);
		if (ret) {
			atbm_printk_err("%s: expand/validate failed for channel='%s' line: %s\n",
					__func__, ch_str, line);
			goto fail_cleanup;
		}
	}

	if (!enable_seen) {
		atbm_printk_err("%s: missing enable field in %s\n", __func__, src_file);
		goto fail_cleanup;
	}
	if (ptable->enable && entry == 0) {
		atbm_printk_err("%s: enable=1 but no valid entries in %s\n", __func__, src_file);
		goto fail_cleanup;
	}

	ptable->entry_num = (u16)entry;
	atbm_printk_always("%s: read %d entries from %s\n", __func__, entry, src_file);
	atbm_kfree(readbuf);
	return 0;

parse_err:
	atbm_printk_err("%s: invalid line format: %s\n", __func__, line);
fail_cleanup:
	/* Discard partial table so callers cannot misuse leftover entries */
	memset(ptable, 0, sizeof(*ptable));
	ptable->version = 1;
	atbm_kfree(readbuf);
	return -EINVAL;
}

/*
WSM_EDCA_SET(&priv->edca, queue, params->aifs,
                                params->cw_min, params->cw_max, params->txop, 0xc8,
                                params->uapsd);

*/
bool atbm_internal_edca_update(struct ieee80211_sub_if_data *sdata,int queue,int aifs,int cw_win,int cw_max,int txop)
{
	bool ret = false;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;

	if(!ieee80211_sdata_running(sdata)){
		atbm_printk_scan("%s:%d\n",__func__,__LINE__);
		goto exit;
	}

	if(atomic_read(&priv->enabled) == 0){
		atbm_printk_err("%s:disabled\n",__func__);
		goto exit;
	}

	WSM_EDCA_SET(&priv->edca, queue, aifs,
                 cw_win, cw_max, txop, 0xc8,
                 priv->edca.params[queue].uapsdEnable);
	ret = wsm_set_edca_params(priv->hw_priv, &priv->edca, priv->if_id);
	if (ret) {
		atbm_printk_err("%s:wsm_set_edca_params\n",__func__);
		goto exit;
	}

	ret = true;
exit:

	return ret;
}


int atbm_internal_recv_6441_vendor_ie(struct atbm_vendor_cfg_ie *recv_ie)
{

//	if(recv_ie){
	//	if(memcmp(recv_ie,&private_ie,sizeof(struct atbm_vendor_cfg_ie))){
			memcpy(&private_ie,recv_ie,sizeof(struct atbm_vendor_cfg_ie));
			return 0;
	//	}
//	}
//	return -1;
}
struct atbm_vendor_cfg_ie * atbm_internal_get_6441_vendor_ie(void)
{
	struct atbm_vendor_cfg_ie ie;
	memset(&ie,0,sizeof(struct atbm_vendor_cfg_ie));
	if(memcmp(&ie,&private_ie,sizeof(struct atbm_vendor_cfg_ie)) == 0)
		return NULL;

	return &private_ie;
}


int country_chan_found(const char *country)
{
	int i = 0,chan = 0;
	struct country_chan{
		  	char *country;
		  	u8 chan;
	 };
/* 国家码映射表 */
struct country_chan country_t[]={
    {"AR", 13},
    {"AM", 13},
    {"AU", 13},
    {"AT", 13},
    {"AZ", 13},
    {"BH", 13},
    {"BY", 13},
    {"BE", 13},
    {"BZ", 13},
    {"BO", 13},
    {"BR", 13},
    {"BN", 13},
    {"BG", 13},
    {"CA", 11},
    {"CL", 13},
    {"CN", 13},
    {"CO", 11},
    {"CR", 13},
    {"HR", 13},
    {"CY", 13},
    {"CZ", 13},
    {"DK", 13},
    {"DO", 11},
    {"EC", 13},
    {"EG", 13},
    {"SV", 13},
    {"EE", 13},
    {"FI", 13},
    {"FR", 13},
    {"GE", 13},
    {"DE", 13},
    {"GR", 13},
    {"GT", 11},
    {"HN", 13},
    {"HK", 13},
    {"HU", 13},
    {"IS", 13},
    {"IN", 13},
    {"ID", 13},
    {"IR", 13},
    {"IQ", 13},
    {"IE", 13},
    {"IL", 13},
    {"IT", 13},
    {"JP", 14},
    {"JO", 13},
    {"KZ", 13},
    {"KR", 13},
    {"KW", 13},
    {"LV", 13},
    {"LB", 13},
    {"LI", 13},
    {"LT", 13},
    {"LU", 13},
    {"MO", 13},
    {"MK", 13},
    {"MY", 13},
    {"MT", 13},
    {"MX", 11},
    {"MC", 13},
    {"MA", 13},
    {"NL", 13},
    {"NZ", 13},
    {"NG", 13},
    {"KP", 13},
    {"NO", 13},
    {"OM", 13},
    {"PK", 13},
    {"PA", 11},
    {"PE", 13},
    {"PH", 13},
    {"PL", 13},
    {"PT", 13},
    {"PR", 11},
    {"QA", 13},
    {"RO", 13},
    {"RU", 13},
    {"SA", 13},
    {"SG", 13},
    {"SK", 13},
    {"SI", 13},
    {"ZA", 13},
    {"ES", 13},
    {"LK", 13},
    {"SE", 13},
    {"CH", 13},
    {"SY", 13},
    {"TW", 11},
    {"TH", 13},
    {"TT", 13},
    {"TN", 13},
    {"TR", 13},
    {"UA", 13},
    {"AE", 13},
    {"GB", 13},
    {"US", 11},
    {"UY", 13},
    {"UZ", 11},
    {"VE", 13},
    {"VN", 13},
    {"YE", 13},
    {"ZW", 13},
    {"RS", 13},
    {"KE", 13},
    {"CI", 13},
    {"BD", 13},
    {"MV", 13},
	{"01",14},
    {"00",14},
    {NULL, 0}
};

	do{
		if(memcmp(country,country_t[i].country,2) == 0){
			chan = country_t[i].chan;
			break;
		}
		i++;
	}while(country_t[i].country);

	if(country_t[i].country == NULL){
		return 14;
	}

	return chan;

}

#ifdef CONFIG_CPTCFG_CFG80211_COUNTRY_CODE


int atbm_set_country_code_on_driver(struct ieee80211_local *local,char *country)
{

	int i = 0,found = 0;
	if(!local || !country){
		atbm_printk_err("%s %d : %s,%s\n",__func__,__LINE__,local==NULL?"local is NULL":" ",country?" ":"country is NULL");
		return -1;
	}
	//country_code = atbm_country_code;
	for(i = 0;memcmp(atbm_country_code[i],"00",2)!=0;i++){
		if(memcmp(country,atbm_country_code[i],2) == 0){
			found = 1;
			break;
		}
	}

	if(found == 0){
#if 0
		if(memcmp(country,"00",2) == 0){
			atbm_printk_err("country code is 00 , The original country code is [%c%c] "
							",support channel[%d] is not change !!!!",
				local->country_code[0],local->country_code[1],local->country_support_chan);
		}
#endif
		atbm_printk_err("unknow country code (%c%c) \n",country[0],country[1]);
		return 0;
	}

	if(regulatory_hint(local->hw.wiphy,country) != 0){
		atbm_printk_err("not set country code to cfg80211\n");
		return -1;
	}

	memcpy(local->country_code,country,2);
	local->country_support_chan = country_chan_found(country);
	atbm_apply_country_power_limit(local->hw.priv, country);
#ifdef CONFIG_ATBM_COUNTRY_MCS_POWER_LUT
	{
		struct atbm_common *hw_priv = local->hw.priv;

		if (hw_priv)
			atbm_country_mcs_power_apply(hw_priv, country);
	}
#endif
	return 0;
}
#else
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(4, 9, 84))
#include <net/cfg80211.h>
#endif
int atbm_set_country_code_on_driver(struct ieee80211_local *local,char *country)
{

	if(!local || !country){
		atbm_printk_err("%s %d : %s,%s\n",__func__,__LINE__,local==NULL?"local is NULL":" ",country?" ":"country is NULL");
		return -1;
	}

	//memcpy(country_code,&msg->externData[0],2);
//	atbm_printk_err("atbm_dev_set_country_code:country_code = %c%c---------------\n",country[0],country[1]);


	local->country_support_chan = country_chan_found(country);
	memcpy(local->country_code,country,2);
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(5, 5, 0))
//	struct cfg80211_registered_device *rdev =
//		container_of(local->hw.wiphy, struct cfg80211_registered_device,wiphy);
	//wiphy_to_rdev(local->hw.wiphy);
//	struct cfg80211_internal_bss *bss, *tmp;

//	list_for_each_entry_safe(bss, tmp, &rdev->bss_list, list) {
//
//		cfg80211_unlink_bss(rdev, bss);

//	}


#else
	cfg80211_bss_flush(local->hw.wiphy);

#endif

	atbm_apply_country_power_limit(local->hw.priv, country);
#ifdef CONFIG_ATBM_COUNTRY_MCS_POWER_LUT
	{
		struct atbm_common *hw_priv = local->hw.priv;

		if (hw_priv)
			atbm_country_mcs_power_apply(hw_priv, country);
	}
#endif

	return 0;
}



#endif

unsigned int atbm_get_rate_from_rateid(unsigned char maxrate_id,unsigned char dcm_used,unsigned char support_40M_symbol)
{
	unsigned int rate_val = 0;
	switch(maxrate_id)
	{
				case WSM_TRANSMIT_RATE_1:
					rate_val = 10;
				break;
				case WSM_TRANSMIT_RATE_2:
					rate_val = 20;
				break;
				case WSM_TRANSMIT_RATE_5:
					rate_val = 55;
				break;
				case WSM_TRANSMIT_RATE_11:
					rate_val = 110;
				break;
				case WSM_TRANSMIT_RATE_6:
					rate_val = 60;
				break;
				case WSM_TRANSMIT_RATE_9:
					rate_val = 90;
				break;
				case WSM_TRANSMIT_RATE_12:
					rate_val = 120;
				break;
				case WSM_TRANSMIT_RATE_18:
					rate_val = 180;
				break;
				case WSM_TRANSMIT_RATE_24:
					rate_val = 240;
				break;
				case WSM_TRANSMIT_RATE_36:
					rate_val = 260;
				break;
				case WSM_TRANSMIT_RATE_48:
					rate_val = 480;
				break;
				case WSM_TRANSMIT_RATE_54:
					rate_val = 540;
				break;
				case WSM_TRANSMIT_RATE_HT_6:
					rate_val = 65;
				break;
				case WSM_TRANSMIT_RATE_HT_13:
					rate_val = 130;
				break;
				case WSM_TRANSMIT_RATE_HT_19:
					rate_val = 195;
				break;
				case WSM_TRANSMIT_RATE_HT_26:
					rate_val = 260;
				break;
				case WSM_TRANSMIT_RATE_HT_39:
					rate_val = 390;
				break;
				case WSM_TRANSMIT_RATE_HT_52:
					rate_val = 520;
				break;
				case WSM_TRANSMIT_RATE_HT_58:
					rate_val = 580;
				break;
				case WSM_TRANSMIT_RATE_HT_65:
					rate_val = 650;
				break;
				 case WSM_TRANSMIT_RATE_HE_MCSER0:
					if(dcm_used){
						rate_val = 35;
					}else{
						rate_val = 70;
					}
					break;
				case WSM_TRANSMIT_RATE_HE_MCSER1:
					if(dcm_used){
						rate_val = 70;
					}else
					{
						rate_val = 140;
					}
					break;
				case WSM_TRANSMIT_RATE_HE_MCSER2:
					if(dcm_used){
						rate_val = 110;
				   } else
					{
						rate_val = 220;
					}
					break;
				case WSM_TRANSMIT_RATE_HE_MCS0:
					rate_val = 75;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS1:
					rate_val = 145;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS2:
					rate_val = 220;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS3:
					rate_val = 340;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS4:
					rate_val = 515;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS5:
					rate_val = 690;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS6:
					rate_val = 770;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS7:
					rate_val = 860;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS8:
					rate_val = 1030;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS9:
					rate_val = 1140;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS10:
					rate_val = 1290;
					break;
				case WSM_TRANSMIT_RATE_HE_MCS11:
					rate_val = 1430;
					break;

				case WSM_TRANSMIT_RATE_VHT_MCS0:
					rate_val = 65;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS1:
					rate_val = 130;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS2:
					rate_val = 195;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS3:
					rate_val = 260;
						break;
				case WSM_TRANSMIT_RATE_VHT_MCS4:
					rate_val = 390;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS5:
					rate_val = 520;
						break;
				case WSM_TRANSMIT_RATE_VHT_MCS6:
					rate_val = 580;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS7:
					rate_val = 650;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS8:
					rate_val = 780;
					break;
				case WSM_TRANSMIT_RATE_VHT_MCS9:
					rate_val = 900;
					break;
				default:
					rate_val = 0;
					atbm_printk_err("maxrate_id:%d,invalid rate!\n",maxrate_id);
					break;
	}
	if(support_40M_symbol == 1)
	{
		rate_val = rate_val * 2;
	}

    rate_val = rate_val *50000;
	return rate_val;

}


int atbm_internal_get_tx_pkt_status(struct ieee80211_sub_if_data *sdata,char *mac_addr,long *tx_pkt,long *tx_fail_pkt)
{
	struct ieee80211_sta* sta = NULL;
	struct sta_info* stainfo = NULL;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	int ret = 0;
	char zero_buf[6]={0};

	if(memcmp(mac_addr,zero_buf,6) != 0){
		rcu_read_lock();
		//according to mac hex, find out sta link id
		sta = ieee80211_find_sta(&sdata->vif, mac_addr);
		if (sta){
		    stainfo = container_of(sta, struct sta_info, sta);
		}
		rcu_read_unlock();
	}else{
		rcu_read_lock();
		stainfo = sta_info_get(sdata, priv->bssid);
		rcu_read_unlock();
	}

	if(stainfo != NULL)
    {
   		 RATE_CONTROL_RATE *rate_info = (RATE_CONTROL_RATE*)stainfo->rate_ctrl_priv;
		 if(rate_info!= NULL){
    	 	*tx_pkt = rate_info->total_tx_counter;
			*tx_fail_pkt = rate_info->total_tx_fail_counter;
		}else{
			atbm_printk_err("%s rate_info is not found \n",__func__);
			ret = -1;
		}
    }else{
    	atbm_printk_err("%s stainfo is not found \n",__func__);
		ret = -1;
	}
    return ret;
}

int atbm_internal_ioctl_get_tx_rate(struct ieee80211_sub_if_data *sdata,char *mac_addr)
{
	int /*i,*/sta_id = 0,maxrate_id = 0,dcm_used,support_40M_symbol,curr_tx_rate;
	struct sta_info* stainfo = NULL;
	struct atbm_vif *priv = (struct atbm_vif *)sdata->vif.drv_priv;
	if (sdata->vif.type == NL80211_IFTYPE_AP) {
		struct ieee80211_sta* sta;

		//according to mac hex, find out sta link id
		if(!mac_addr){
			atbm_printk_err("%s mac addr is null\n",__func__);
			return -1;
		}
		rcu_read_lock();
		sta = ieee80211_find_sta(&sdata->vif, mac_addr);
		if (sta){
			sta_id = sta->aid;
		    stainfo = container_of(sta, struct sta_info, sta);
			}
		rcu_read_unlock();
		atbm_printk_wext("atbm_ioctl_get_rate() sta_id %d\n", sta_id);

	}
	else{
			rcu_read_lock();
			stainfo = sta_info_get(sdata, priv->bssid);
			rcu_read_unlock();
	}


    if(stainfo != NULL)
    {
   		 RATE_CONTROL_RATE *rate_info = (RATE_CONTROL_RATE*)stainfo->rate_ctrl_priv;
		 if(rate_info!= NULL){
    	 	maxrate_id = rate_info->max_tp_rate_idx;
			if(rate_info->tx_rc_flags&ATBM_IEEE80211_TX_RC_HE_DCM)
			{
				dcm_used = 1;
			}
			if(rate_info->bw_20M_cnt <= 0)
			{
				support_40M_symbol = 1;
			}
			atbm_printk_always("id:%d,max_tp_rate_idx: %d\n", maxrate_id, rate_info->max_tp_rate_idx);
		}
    }else
	{
		return 0;
    }

	curr_tx_rate = atbm_get_rate_from_rateid(maxrate_id,0,0)/50000;
	return curr_tx_rate;

}
unsigned int HW_READ_REG(unsigned int addr)
{
#ifndef SPI_BUS
	unsigned int regdata=0;

	atbm_direct_read_reg_32(atbm_hw_priv_dereference(), addr, &regdata);

	return regdata;
#else
	return 0;
#endif
}

void HW_WRITE_REG(unsigned int addr, unsigned int data)
{
#ifndef SPI_BUS
	atbm_direct_write_reg_32(atbm_hw_priv_dereference(), addr, data);
#else
	return;
#endif
}

u32 atbm_hw_priv_chip_id()
{
	struct atbm_common *hw_priv = atbm_hw_priv_dereference();

	return hw_priv->chip_id;
}


unsigned int HW_READ_REG_BIT(unsigned int addr,int endbit,int startbit)
{
	unsigned int regdata=0;
	unsigned int regmask=0;


	regdata = HW_READ_REG(addr);

	regmask = ~((1<<startbit) -1);
	regmask &= ((1<<endbit) -1)|(1<<endbit);
	regdata &= regmask;
	regdata >>=  startbit;
	return regdata;
}
void HW_WRITE_REG_BIT(unsigned int addr,unsigned int endBit,unsigned int startBit,unsigned int data )
{
	unsigned int	uiRegValue=0;
	unsigned int  regmask=0;

	uiRegValue=HW_READ_REG(addr);
	regmask = ~((1<<startBit) -1);
	regmask &= ((1<<endBit) -1)|(1<<endBit);
	uiRegValue &= ~regmask;
	uiRegValue |= (data <<startBit)&regmask;
	HW_WRITE_REG(addr,uiRegValue);
}

//get current paramters from registers
void atbm_ETF_PHY_Cont_Tx_Param_Get(ContTxParam_t *pContTxParam)
{
    if(NULL == pContTxParam)
    {
        return;
    }

    pContTxParam->nt_contf.Reg 	= HW_READ_REG(WIFI_AX_REG_NT_CONFIG);
    pContTxParam->tx_rate 	  	= HW_READ_REG(WIFI_AX_REG_TX_RATE);
    pContTxParam->tx_length 	= HW_READ_REG(WIFI_AX_REG_TX_LEN);
    pContTxParam->TxVector0.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR0);
    pContTxParam->TxVector1.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR1);
    pContTxParam->TxVector2.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR2);
    pContTxParam->TxVector3.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR3);
    pContTxParam->TxVector4.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR4);
    pContTxParam->TxVector5.Reg = HW_READ_REG(WIFI_AX_REG_TX_VECTOR5);
    //ATBMPhyRegI2CRead(WIFI_AX_REG_TX_MPDU_NUM, &pContTxParam->MPDUNum);
    pContTxParam->TxIfsTime 	= HW_READ_REG(WIFI_AX_REG_TX_IFS_TIME);
    pContTxParam->ScrambleSeed	= HW_READ_REG(WIFI_AX_REG_SCRAMBLE_SEED);

}
//set all paramters except "pContTxParam->nt_contf"
void atbm_ETF_PHY_Cont_Tx_Param_Set(ContTxParam_t *pContTxParam)
{
	atbm_printk_always("tx_rate:%d\n", pContTxParam->tx_rate);
	atbm_printk_always("tx_length:%d\n", pContTxParam->tx_length);

	atbm_printk_always("TxVector0:0x%x\n", pContTxParam->TxVector0.Reg);
	atbm_printk_always("TxVector1:0x%x\n", pContTxParam->TxVector1.Reg);
	atbm_printk_always("TxVector2:0x%x\n", pContTxParam->TxVector2.Reg);
	atbm_printk_always("TxVector3:0x%x\n", pContTxParam->TxVector3.Reg);
	atbm_printk_always("TxVector4:0x%x\n", pContTxParam->TxVector4.Reg);
	atbm_printk_always("TxVector5:0x%x\n", pContTxParam->TxVector5.Reg);

	atbm_printk_always("TxIfsTime:%d\n", pContTxParam->TxIfsTime);
	atbm_printk_always("ScrambleSeed:%d\n", pContTxParam->ScrambleSeed);

    HW_WRITE_REG(WIFI_AX_REG_TX_RATE, 	 (unsigned int )pContTxParam->tx_rate);
    HW_WRITE_REG(WIFI_AX_REG_TX_LEN, 	 pContTxParam->tx_length);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR0, pContTxParam->TxVector0.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR1, pContTxParam->TxVector1.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR2, pContTxParam->TxVector2.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR3, pContTxParam->TxVector3.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR4, pContTxParam->TxVector4.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_VECTOR5, pContTxParam->TxVector5.Reg);
    HW_WRITE_REG(WIFI_AX_REG_TX_IFS_TIME, pContTxParam->TxIfsTime);

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
    	HW_WRITE_REG(WIFI_AX_REG_SCRAMBLE_SEED, pContTxParam->ScrambleSeed);
	else
	{
		//HW_WRITE_REG(WIFI_AX_REG_NTTMP_CNT_RST_CONFIG, 0x0);
		//HW_WRITE_REG_BIT(WIFI_AX_REG_POST_FEC_PADDING_CONFIG, 0, 0, 0x0);

		//HW_WRITE_REG_BIT(0x0AC9007C, 5, 5, 0x1);//params_rx_phy_reg_params_sel  for sounding
		//HW_WRITE_REG_BIT(0x0AC9007C, 6, 6, 0x1);//params_sounding_ndp_en
		//HW_WRITE_REG_BIT(0x0AC9032C, 29, 29, 0x0);//params_rx_phy_reg_params_sel

	    HW_WRITE_REG_BIT(0x0ACB8004,1,0, pContTxParam->BssBw); //Bss_bw: ACB8004 [1:0] 0:20M; 1:40M; 2:80M
	    HW_WRITE_REG_BIT(0x0ACB8900,2,1, pContTxParam->PrimaryIndex); //Primary_index: ACB8900 [2:1]

	    //HW_WRITE_REG_BIT(PHY_BBDIG_RICTRL,2,2, pContTxParam->FcBand); //bandsel
	}
}


void atbm_ETF_PHY_Cont_Tx_Enable(ContTxParam_t *pContTxParam,bool TxEnable)
{
    NtContf_t NtContf = {{0}};
    if(NULL == pContTxParam)
    {
        NtContf.Reg = HW_READ_REG(WIFI_AX_REG_NT_CONFIG);
    }
    else
    {
        NtContf = pContTxParam->nt_contf;
    }
    if(TxEnable)
    {
        NtContf.Bits.CONT = 1;
    }
    else
    {
        NtContf.Bits.CONT = 0;
    }
    HW_WRITE_REG(WIFI_AX_REG_NT_CONFIG, NtContf.Reg);
}
//start tx (set only "pContTxParam->nt_contf")
void atbm_ETF_PHY_Cont_Tx_Start(ContTxParam_t *pContTxParam)
{
    atbm_ETF_PHY_Cont_Tx_Enable(pContTxParam,true);
}

//stop tx (set only "pContTxParam->nt_contf")
void atbm_ETF_PHY_Cont_Tx_Stop(ContTxParam_t *pContTxParam)
{
    atbm_ETF_PHY_Cont_Tx_Enable(pContTxParam,false);
}

static WLAN_RATE_T atbm_ETF_ATBMPhyRateMapping(ETF_PHY_TX_PARAM_T *pTxParam)
{
    WLAN_RATE_T eRate = _6Mbps_BPSK_Code1_2_;
	pTxParam->DataRateMbps = 0;
    if(ATBM_WIFI_MODE_DSSS == pTxParam->WiFiMode)
    {
        switch(pTxParam->Rate) //int type, the value differentiated by WiFiMode(DSS,LM,MM,GF)
        {
            case ATBM_WIFI_RATE_1M:
                eRate = _1Mbps_DSSS_;
				//pTxParam->DataRateMbps = 1;
                break;
            case ATBM_WIFI_RATE_2M:
                eRate = _2Mbps_DSSS_;
				//pTxParam->DataRateMbps = 2;
                break;
            case ATBM_WIFI_RATE_5D5M:
                eRate = _5_5Mbps_CCK_;
				//pTxParam->DataRateMbps = 5.5;
                break;
            case ATBM_WIFI_RATE_11M:
                eRate = _11Mbps_CCK_;
				//pTxParam->DataRateMbps = 11;
                break;
            default:
                eRate = _1Mbps_DSSS_;
				//pTxParam->DataRateMbps = 1;
                break;
        }
    }
    else if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)&&(ATBM_WIFI_OFDM_MD_LM == pTxParam->OFDMMode)) //legacy mode
    {
        switch(pTxParam->Rate)
        {
            case ATBM_WIFI_RATE_6M:
                eRate = _6Mbps_BPSK_Code1_2_;
				//pTxParam->DataRateMbps = 6;
                break;
            case ATBM_WIFI_RATE_9M:
                eRate = _9Mbps_BPSK_Code3_4_;
				//pTxParam->DataRateMbps = 9;
                break;
            case ATBM_WIFI_RATE_12M:
                eRate = _12Mbps_QPSK_Code1_2_;
				//pTxParam->DataRateMbps = 12;
                break;
            case ATBM_WIFI_RATE_18M:
                eRate = _18Mbps_QPSK_Code3_4_;
				//pTxParam->DataRateMbps = 18;
                break;
            case ATBM_WIFI_RATE_24M:
                eRate = _24Mbps_16QAM_Code1_2_;
				//pTxParam->DataRateMbps = 24;
                break;
            case ATBM_WIFI_RATE_36M:
                eRate = _36Mbps_16QAM_Code3_4_;
				//pTxParam->DataRateMbps = 36;
				break;
            case ATBM_WIFI_RATE_48M:
                eRate = _48Mbps_64QAM_Code2_3_;
				//pTxParam->DataRateMbps = 48;
				break;
            case ATBM_WIFI_RATE_54M:
                eRate = _54Mbps_64QAM_Code3_4_;
				//pTxParam->DataRateMbps = 54;
				break;
            default:
                eRate = _6Mbps_BPSK_Code1_2_;
				//pTxParam->DataRateMbps = 6;
                break;
        }
    }
    else if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)
            &&((ATBM_WIFI_OFDM_MD_MM == pTxParam->OFDMMode)||(ATBM_WIFI_OFDM_MD_GF == pTxParam->OFDMMode))) //MM,GF mode
    {

		if(pTxParam->BW == ATBM_WIFI_BW_40M)
		{
			if(pTxParam->GIMode == ATBM_WIFI_GI_MD_NORMAL)
			{
				switch(pTxParam->Rate)
				{
				case ATBM_WIFI_RATE_MCS0:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 13.5;
					break;
				case ATBM_WIFI_RATE_MCS1:
					eRate = _13_5Mbps_QPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 27;
					break;
				case ATBM_WIFI_RATE_MCS2:
					eRate = _19_5Mbps_QPSK_Code_3_4_;
					//pTxParam->DataRateMbps = 40.5;
					break;
				case ATBM_WIFI_RATE_MCS3:
					eRate = _26_Mbps_16QAM_Code_1_2_;
					//pTxParam->DataRateMbps = 54;
					break;
				case ATBM_WIFI_RATE_MCS4:
					eRate = _39_Mbps_16QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 81;
					break;
				case ATBM_WIFI_RATE_MCS5:
					eRate = _52_Mbps_64QAM_Code_2_3_;
					//pTxParam->DataRateMbps = 108;
					break;
				case ATBM_WIFI_RATE_MCS6:
					eRate = _58_5Mbps_64QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 121.5;
					break;
				case ATBM_WIFI_RATE_MCS7:
					eRate = _65_Mbps_64QAM_Code_5_6_;
					//pTxParam->DataRateMbps = 135;
					break;
				case ATBM_WIFI_RATE_MCS32:
					eRate = _6Mbps_MCS32_BPSK_Code1_2_; /*Driver need add MCS32 */
					//pTxParam->DataRateMbps = 6;
					break;
				default:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps =13.5;
					break;
				}
			}
			if(pTxParam->GIMode == ATBM_WIFI_GI_MD_SHORT)
			{
		/*
		0 BPSK 1/2 1 108 6 108 54   13.5 15.0
		1 QPSK 1/2 2 108 6 216 108	27.0 30.0
		2 QPSK 3/4 2 108 6 216 162	40.5 45.0
		3 16-QAM 1/2 4 108 6 432 216 54.0 60.0
		4 16-QAM 3/4 4 108 6 432 324 81.0 90.0
		5 64-QAM 2/3 6 108 6 648 432 108.0 120.0
		6 64-QAM 3/4 6 108 6 648 486 121.5 135.0
		7 64-QAM 5/6 6 108 6 648 540 135.0 150.0
		*/
				switch(pTxParam->Rate)
				{
				case ATBM_WIFI_RATE_MCS0:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 15;
					break;
				case ATBM_WIFI_RATE_MCS1:
					eRate = _13_5Mbps_QPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 30;
					break;
				case ATBM_WIFI_RATE_MCS2:
					eRate = _19_5Mbps_QPSK_Code_3_4_;
					//pTxParam->DataRateMbps = 45;
					break;
				case ATBM_WIFI_RATE_MCS3:
					eRate = _26_Mbps_16QAM_Code_1_2_;
					//pTxParam->DataRateMbps = 60;
					break;
				case ATBM_WIFI_RATE_MCS4:
					eRate = _39_Mbps_16QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 90;
					break;
				case ATBM_WIFI_RATE_MCS5:
					eRate = _52_Mbps_64QAM_Code_2_3_;
					//pTxParam->DataRateMbps = 120;
					break;
				case ATBM_WIFI_RATE_MCS6:
					eRate = _58_5Mbps_64QAM_Code_3_4_;
					//pTxParam->DataRateMbps =135;
					break;
				case ATBM_WIFI_RATE_MCS7:
					eRate = _65_Mbps_64QAM_Code_5_6_;
					//pTxParam->DataRateMbps = 150;
					break;
				case ATBM_WIFI_RATE_MCS32:
					eRate = _6Mbps_MCS32_BPSK_Code1_2_; /*Driver need add MCS32 */
					//pTxParam->DataRateMbps = 6.7;
					break;
				default:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 15;
					break;
				}
			} //short GI


		}
		else
		{
			if(pTxParam->GIMode == ATBM_WIFI_GI_MD_NORMAL)
			{
				switch(pTxParam->Rate)
				{
				case ATBM_WIFI_RATE_MCS0:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 6.5;
					break;
				case ATBM_WIFI_RATE_MCS1:
					eRate = _13_5Mbps_QPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 13.5;
					break;
				case ATBM_WIFI_RATE_MCS2:
					eRate = _19_5Mbps_QPSK_Code_3_4_;
					//pTxParam->DataRateMbps = 19.5;
					break;
				case ATBM_WIFI_RATE_MCS3:
					eRate = _26_Mbps_16QAM_Code_1_2_;
					//pTxParam->DataRateMbps = 26;
					break;
				case ATBM_WIFI_RATE_MCS4:
					eRate = _39_Mbps_16QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 39;
					break;
				case ATBM_WIFI_RATE_MCS5:
					eRate = _52_Mbps_64QAM_Code_2_3_;
					//pTxParam->DataRateMbps = 52;
					break;
				case ATBM_WIFI_RATE_MCS6:
					eRate = _58_5Mbps_64QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 58.5;
					break;
				case ATBM_WIFI_RATE_MCS7:
					eRate = _65_Mbps_64QAM_Code_5_6_;
					//pTxParam->DataRateMbps = 65;
					break;
				case ATBM_WIFI_RATE_MCS32:
					eRate = _6Mbps_MCS32_BPSK_Code1_2_; /*Driver need add MCS32 */
					//pTxParam->DataRateMbps = 6;
					break;
				default:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 6.5;
					break;
				}
			}
			if(pTxParam->GIMode == ATBM_WIFI_GI_MD_SHORT)
			{
				switch(pTxParam->Rate)
				{
				case ATBM_WIFI_RATE_MCS0:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 7.2;
					break;
				case ATBM_WIFI_RATE_MCS1:
					eRate = _13_5Mbps_QPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 14.4;
					break;
				case ATBM_WIFI_RATE_MCS2:
					eRate = _19_5Mbps_QPSK_Code_3_4_;
					//pTxParam->DataRateMbps = 21.7;
					break;
				case ATBM_WIFI_RATE_MCS3:
					eRate = _26_Mbps_16QAM_Code_1_2_;
					//pTxParam->DataRateMbps = 28.9;
					break;
				case ATBM_WIFI_RATE_MCS4:
					eRate = _39_Mbps_16QAM_Code_3_4_;
					//pTxParam->DataRateMbps = 43.3;
					break;
				case ATBM_WIFI_RATE_MCS5:
					eRate = _52_Mbps_64QAM_Code_2_3_;
					//pTxParam->DataRateMbps = 57.8;
					break;
				case ATBM_WIFI_RATE_MCS6:
					eRate = _58_5Mbps_64QAM_Code_3_4_;
					//pTxParam->DataRateMbps =65;
					break;
				case ATBM_WIFI_RATE_MCS7:
					eRate = _65_Mbps_64QAM_Code_5_6_;
					//pTxParam->DataRateMbps = 72.2;
					break;
				case ATBM_WIFI_RATE_MCS32:
					eRate = _6Mbps_MCS32_BPSK_Code1_2_; /*Driver need add MCS32 */
					//pTxParam->DataRateMbps = 6.7;
					break;
				default:
					eRate = _6_5Mbps_BPSK_Code_1_2_;
					//pTxParam->DataRateMbps = 6.5;
					break;
				}
			} //short GI
		}   //20M
	}
    else if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode) && OFDM_MD_IS_HE(pTxParam->OFDMMode))
    {
        switch(pTxParam->Rate)
        {
        case ATBM_WIFI_RATE_MCS0:
            eRate = _6_5Mbps_BPSK_Code_1_2_;
            //pTxParam->DataRateMbps = 6.5;
            break;
        case ATBM_WIFI_RATE_MCS1:
            eRate = _13_5Mbps_QPSK_Code_1_2_;
            //pTxParam->DataRateMbps = 13.5;
            break;
        case ATBM_WIFI_RATE_MCS2:
            eRate = _19_5Mbps_QPSK_Code_3_4_;
            //pTxParam->DataRateMbps = 19.5;
            break;
        case ATBM_WIFI_RATE_MCS3:
            eRate = _26_Mbps_16QAM_Code_1_2_;
            //pTxParam->DataRateMbps = 26;
            break;
        case ATBM_WIFI_RATE_MCS4:
            eRate = _39_Mbps_16QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 39;
            break;
        case ATBM_WIFI_RATE_MCS5:
            eRate = _52_Mbps_64QAM_Code_2_3_;
            //pTxParam->DataRateMbps = 52;
            break;
        case ATBM_WIFI_RATE_MCS6:
            eRate = _58_5Mbps_64QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 58.5;
            break;
        case ATBM_WIFI_RATE_MCS7:
            eRate = _65_Mbps_64QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65;
            break;

        case ATBM_WIFI_RATE_MCS8:
            eRate = _xx_Mbps_256QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 65; //need check
            break;
        case ATBM_WIFI_RATE_MCS9:
            eRate = _xx_Mbps_256QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65; //need check
            break;
        case ATBM_WIFI_RATE_MCS10:
            eRate = _xx_Mbps_1024QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 65; //need check
            break;
        case ATBM_WIFI_RATE_MCS11:
            eRate = _xx_Mbps_1024QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65; //need check
            break;

        default:
            eRate = _6_5Mbps_BPSK_Code_1_2_;
            //pTxParam->DataRateMbps = 6.5;
            break;
        }
    }
	else if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode) && OFDM_MD_IS_VHT(pTxParam->OFDMMode))
    {
        switch(pTxParam->Rate)
        {
        case ATBM_WIFI_RATE_MCS0:
            eRate = _6_5Mbps_BPSK_Code_1_2_;
            //pTxParam->DataRateMbps = 6.5;
            break;
        case ATBM_WIFI_RATE_MCS1:
            eRate = _13_5Mbps_QPSK_Code_1_2_;
            //pTxParam->DataRateMbps = 13.5;
            break;
        case ATBM_WIFI_RATE_MCS2:
            eRate = _19_5Mbps_QPSK_Code_3_4_;
            //pTxParam->DataRateMbps = 19.5;
            break;
        case ATBM_WIFI_RATE_MCS3:
            eRate = _26_Mbps_16QAM_Code_1_2_;
            //pTxParam->DataRateMbps = 26;
            break;
        case ATBM_WIFI_RATE_MCS4:
            eRate = _39_Mbps_16QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 39;
            break;
        case ATBM_WIFI_RATE_MCS5:
            eRate = _52_Mbps_64QAM_Code_2_3_;
            //pTxParam->DataRateMbps = 52;
            break;
        case ATBM_WIFI_RATE_MCS6:
            eRate = _58_5Mbps_64QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 58.5;
            break;
        case ATBM_WIFI_RATE_MCS7:
            eRate = _65_Mbps_64QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65;
            break;
        case ATBM_WIFI_RATE_MCS8:
            eRate = _xx_Mbps_256QAM_Code_3_4_;
            //pTxParam->DataRateMbps = 65; //need check
            break;
        case ATBM_WIFI_RATE_MCS9:
            eRate = _xx_Mbps_256QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65; //need check
            break;
        default:
            eRate = _65_Mbps_64QAM_Code_5_6_;
            //pTxParam->DataRateMbps = 65;
            break;
        }
    }
    return eRate;
}

/*
    1001: 802.11ax HE MU PPDU
    1000: 802.11ax HE TB PPDU
    0111: 802.11ax HE ER SU PPDU
    0110: 802.11ax HE SU PPDU
    0101: 802.11n OFDM long (mixed-mode) preamble
    0100: 802.11n OFDM short (greenfield-mode) preamble
    0010: 802.11a OFDM preamble
    0001: 802.11b DSSS long preamble
    0000: 802.11b DSSS short preamble (note this is not supported for 1MBit/s)

*/
unsigned int atbm_ETF_TxVector1TxModeGet(ATBMWiFiMode_e WiFiMode,ATBMWiFiOFDMMode_e OFDMMode,ATBMWiFiPreamble_e PreambleMode)
{
    unsigned int Vector1TxMode = 0;
    if(ATBM_WIFI_MODE_DSSS == WiFiMode)
    {
        if(ATBM_WIFI_PREAMBLE_SHORT == PreambleMode)
        {
            Vector1TxMode = 0x00;
        }
        else
        {
            Vector1TxMode = 0x01;
        }
    }
    else
    {//OFDM
        switch(OFDMMode)
        {
            case ATBM_WIFI_OFDM_MD_LM:
                Vector1TxMode = 0x02;
                break;
            case ATBM_WIFI_OFDM_MD_GF:
                Vector1TxMode = 0x04;
                break;
            case ATBM_WIFI_OFDM_MD_MM:
                Vector1TxMode = 0x05;
                break;
            case ATBM_WIFI_OFDM_MD_HE_SU:
                Vector1TxMode = 0x06;
                break;
            case ATBM_WIFI_OFDM_MD_HE_ER_SU:
                Vector1TxMode = 0x07;
                break;
            case ATBM_WIFI_OFDM_MD_HE_TB:
                Vector1TxMode = 0x08;
                break;
            case ATBM_WIFI_OFDM_MD_HE_MU:
                Vector1TxMode = 0x09;
                break;
			case ATBM_WIFI_OFDM_MD_VHT:
            case ATBM_WIFI_OFDM_MD_VHT_SU:
            case ATBM_WIFI_OFDM_MD_VHT_MU:
                Vector1TxMode = 0x0A;
                break;
            default:
                Vector1TxMode = 0x06;
                break;
        }
    }
    return Vector1TxMode;
}

/*
0: 1x HE-LTF
1: 2x HE-LTF
2: 4x HE-LTF
*/
unsigned int atbm_ETF_TxVector4LtfTypeGet(ETF_PHY_TX_PARAM_T *pTxParam)
{
    unsigned int LtfType = 0;
    if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)&&OFDM_MD_IS_HE(pTxParam->OFDMMode))
    {//OFDM
        switch(pTxParam->GIMode)
        {
            case ATBM_WIFI_GILTF_0P8_1X:
            case ATBM_WIFI_GILTF_1P6_1X:
                LtfType = 0x00;
                break;
            case ATBM_WIFI_GILTF_0P8_2X:
            case ATBM_WIFI_GILTF_1P6_2X:
                LtfType = 0x01;
                break;
            case ATBM_WIFI_GILTF_0P8_4X:
            case ATBM_WIFI_GILTF_3P2_4X:
                LtfType = 0x02;
                break;
            default:
                LtfType = 0x00;
                break;
        }
    }
    return LtfType;
}

/*
0: 0.4us.  not supported in HE PPDU.
1: 0.8us
2: 1.6us
3: 3.2us
*/
unsigned int atbm_ETF_TxVector4GiTypeGet(ETF_PHY_TX_PARAM_T *pTxParam)
{
    unsigned int GiType = 0;
    if(ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)
    {//OFDM
        if(OFDM_MD_IS_HE(pTxParam->OFDMMode))
        {
            switch(pTxParam->GIMode)
            {
                case ATBM_WIFI_GILTF_0P8_1X:
                case ATBM_WIFI_GILTF_0P8_2X:
                case ATBM_WIFI_GILTF_0P8_4X:
                    GiType = 0x01;
                    break;
                case ATBM_WIFI_GILTF_1P6_1X:
                case ATBM_WIFI_GILTF_1P6_2X:
                    GiType = 0x02;
                    break;
                case ATBM_WIFI_GILTF_3P2_4X:
                    GiType = 0x03;
                    break;
                default:
                    GiType = 0x00;
                    break;
            }
        }
        else if((OFDM_MD_IS_VHT(pTxParam->OFDMMode)) || (ATBM_WIFI_OFDM_MD_MM == pTxParam->OFDMMode)||(ATBM_WIFI_OFDM_MD_GF == pTxParam->OFDMMode))
        {
            switch(pTxParam->GIMode)
            {
                case ATBM_WIFI_GI_MD_SHORT:
                    GiType = 0x00;
                    break;
                case ATBM_WIFI_GI_MD_NORMAL:
                    GiType = 0x01;
                    break;
                default:
                    GiType = 0x00;
                    break;
            }
        }
		else if(ATBM_WIFI_OFDM_MD_LM == pTxParam->OFDMMode)
		{
			GiType = 0x01;//msut be 1 (0.8us) for LM
		}
    }

    return GiType;
}

void atbm_ETF_PHY_Cont_Tx_Param_Parse(ETF_PHY_TX_PARAM_T *pTxParam,ContTxParam_t *pContTxParam)
{
    //pContTxParam->nt_contf.Bits.CONT = 1;
    pContTxParam->nt_contf.Bits.INF = (pTxParam->InfiniteLongPacket)?(1):(0);
    pContTxParam->nt_contf.Bits.IFS = pTxParam->PacketInterval*160; //old FPGA code with "*160" (from us to colock cyles)
    pContTxParam->nt_contf.Bits.NFRAMES = pTxParam->PacketNum;

    pContTxParam->TxIfsTime = pTxParam->PacketInterval*160;
	if(pContTxParam->TxIfsTime >= 0x1FFFFF)
		pContTxParam->TxIfsTime = 0x1FFFFF;


    pContTxParam->tx_rate = atbm_ETF_ATBMPhyRateMapping(pTxParam);
    pContTxParam->tx_length = pTxParam->PSDULen;


    /* TxVector0 */
    if(ATBM_WIFI_MODE_DSSS == pTxParam->WiFiMode)
    {//802.11b
        pContTxParam->TxVector0.Bits11b.ServiceField = pTxParam->ServiceField;
    }
    else
    {
        pContTxParam->TxVector0.Bits.Smoothing = pTxParam->Smoothing;
        pContTxParam->TxVector0.Bits.Sounding = pTxParam->Sounding;
        pContTxParam->TxVector0.Bits.Aggregation = pTxParam->Aggregation;
        pContTxParam->TxVector0.Bits.STBC = pTxParam->STBC;
        pContTxParam->TxVector0.Bits.Beamformed = pTxParam->BeamFormed;
        pContTxParam->TxVector0.Bits.Doppler = pTxParam->Doppler;
        pContTxParam->TxVector0.Bits.BurstLength = pTxParam->BurstLen;
		if(IS_CRONUS(atbm_hw_priv_chip_id()))
		{
			if(pTxParam->TxopDuration>=512)
	        {
	            pContTxParam->TxVector0.Bits.TxopDuration = (((pTxParam->TxopDuration-512)/128)<<1)|0x01;
	        }
	        else
	        {
	            pContTxParam->TxVector0.Bits.TxopDuration = ((pTxParam->TxopDuration/8)<<1);
	        }
		}
        else
        	pContTxParam->TxVector0.Bits.TxopDuration = 0x7F;
        //pContTxParam->TxVector0.Bits.TxopDuration = pTxParam->TxopDuration;
        pContTxParam->TxVector0.Bits.NoSigExtn = pTxParam->NoSigExtn;
    }
    /*    0: 1 LTF symbols; 1: 2LTF symbols;  3: 4LTF symbols;   5: 6LTF symbols;    7: 8 LTF symbols    */
    if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)&&(ATBM_WIFI_OFDM_MD_HE_TB == pTxParam->OFDMMode))
    {
        pContTxParam->TxVector0.Bits.NumOfLTF = pTxParam->LTFNum - 1;
    }
    else
    {
        pContTxParam->TxVector0.Bits.NumOfLTF = 0;
    }


    /* TxVector1 */
    pContTxParam->TxVector1.Bits.TxPower = pTxParam->TxPower;
    pContTxParam->TxVector1.Bits.TxStreams = pTxParam->TxStreams;
    pContTxParam->TxVector1.Bits.TxAntennas = pTxParam->TxAntennas;
    pContTxParam->TxVector1.Bits.TxMode = atbm_ETF_TxVector1TxModeGet(pTxParam->WiFiMode,pTxParam->OFDMMode,pTxParam->PreambleMode);
    if((ATBM_WIFI_MODE_OFDM == pTxParam->WiFiMode)&&(ATBM_WIFI_OFDM_MD_HE_ER_SU == pTxParam->OFDMMode))
    {
        pContTxParam->TxVector1.Bits.ChBW = 0;//(ATBM_WIFI_BW_RU242==pTxParam->BW)?(0):(1) , only support RU242
    }
    else if(ATBM_WIFI_BW_20M == pTxParam->BW)
    {
        pContTxParam->TxVector1.Bits.ChBW = 0;
    }
    else if(ATBM_WIFI_BW_40M == pTxParam->BW)
    {
        pContTxParam->TxVector1.Bits.ChBW = 1;
    }
    else/* if(ATBM_WIFI_BW_80M == pTxParam->BW)*/
    {
        pContTxParam->TxVector1.Bits.ChBW = 2;
    }
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
	{
		pContTxParam->TxVector1.Bits.ChOffset = pTxParam->ChOffset;
		pContTxParam->TxVector1.Bits.BeamChange = pTxParam->BeamChange;
	}
	else
	{
		pContTxParam->TxVector1.Bits.ChOffset = 0;
		pContTxParam->TxVector1.Bits.BeamChange = 1;//pTxParam->BeamChange; Must be 1 in Leto
	}

    pContTxParam->TxVector1.Bits.TxAbsPower = pTxParam->TxAbsPower;
    pContTxParam->TxVector1.Bits.TxPowerModeSel = pTxParam->TxPowerModeSel;
    pContTxParam->TxVector1.Bits.iTx = pTxParam->TxAntSel;


    /* TxVector2 */
    pContTxParam->TxVector2.Bits.PEDisambiguity = pTxParam->PEDisambiguity;
    pContTxParam->TxVector2.Bits.StartingStsNum = pTxParam->StartingStsNum;
    pContTxParam->TxVector2.Bits.HELTFMode = pTxParam->HELTFMode;
    pContTxParam->TxVector2.Bits.HESigA2Reserved = pTxParam->HESigA2Reserved;
    pContTxParam->TxVector2.Bits.PreFecPaddingFactor = pTxParam->AFactor;
    pContTxParam->TxVector2.Bits.SpatialReuse1 = pTxParam->SpatialReuse1;
    pContTxParam->TxVector2.Bits.SpatialReuse2 = pTxParam->SpatialReuse2;
    pContTxParam->TxVector2.Bits.SpatialReuse3 = pTxParam->SpatialReuse3;
    pContTxParam->TxVector2.Bits.SpatialReuse4 = pTxParam->SpatialReuse4;

    /* TxVector3 */
    pContTxParam->TxVector3.Bits.TriggerResponding = pTxParam->TriggerResponding;
    pContTxParam->TxVector3.Bits.TriggerMethod = pTxParam->TriggerMethod;
    pContTxParam->TxVector3.Bits.NomPacketPadding = pTxParam->Padding;
    pContTxParam->TxVector3.Bits.BSSColor = pTxParam->BSSColor;
    pContTxParam->TxVector3.Bits.UplinkFlag = pTxParam->UplinkFlag;
    pContTxParam->TxVector3.Bits.ScramblerInitialvalue = pTxParam->ScramblerValue;
    pContTxParam->TxVector3.Bits.ScramblerInitialvalue_en = pTxParam->ScramblerValueEn;
    pContTxParam->TxVector3.Bits.LdpcExtraSymbol = pTxParam->LdpcExtrSysm;

    /* TxVector4 */
    pContTxParam->TxVector4.Bits.HELTFType = atbm_ETF_TxVector4LtfTypeGet(pTxParam);
    pContTxParam->TxVector4.Bits.MidamblePeriod = pTxParam->MidamblePeriod;
    pContTxParam->TxVector4.Bits.Dcm = pTxParam->DCM;
    pContTxParam->TxVector4.Bits.Coding = pTxParam->Coding;
    pContTxParam->TxVector4.Bits.GI_Type = atbm_ETF_TxVector4GiTypeGet(pTxParam);
    //Ru_allocation include ru_allocation[0] and ru_allocation[7:1] (ru_allocation_code)
    pContTxParam->TxVector4.Bits.RUAllocation = pTxParam->RuAllocation;
    pContTxParam->TxVector4.Bits.ReservedForMAC = pTxParam->ReservedForMAC;

    /* TxVector5 */
    pContTxParam->TxVector5.Bits.CFO = pTxParam->CFO;
    pContTxParam->TxVector5.Bits.PPM = pTxParam->PPM;

    //AMPDU: MPDU length and number
    //pContTxParam->MPDUNum = pTxParam->MPDUNum;
#if 0 //no need to set mpdu_len in new fpga
    pContTxParam->MPDULen = pTxParam->MPDULen;
#endif

    pContTxParam->ScrambleSeed = pTxParam->ScramblerValue;
    //pContTxParam->TxAntSel = pTxParam->TxAntSel;
    pContTxParam->BssBw = (unsigned char)pTxParam->BssBw;
    pContTxParam->PrimaryIndex = (unsigned char)pTxParam->PrimaryIndex;
    pContTxParam->FcBand = (pTxParam->FreqMHz > 4000)?(1):(0);

    pContTxParam->ScrInitValChange = (pTxParam->ScramblerValueEn>>1)&0x01;

	pContTxParam->precom = pTxParam->precompensation;//only channel1 20M used


}


void atbm_wifiax_ntp_comp_setting(ContTxParam_t *pContTxParam)
{
    unsigned int i = 0;
    unsigned int RegNum = 0;
    RegSetting_t *pReg = NTPCOMPRegsBW20M;
//	unsigned int addr = 0;
//	int reg_idx = 0;

	if(!IS_CRONUS(atbm_hw_priv_chip_id()))
		return;

    if(NULL == pContTxParam)
    {
        return;
    }

    //0ACB8900  40  [12:4]  //params_tx_digital_scale
    ATBMPhyRegBitsSet(0x0ACB8900, 0x40, 9, 4);

#if 0
    ACA0104[9:0]  21c // NtScale_512
    ACA0104[29:20] 21c // NtScale_128


    ACA0104[19:10] 175 // NtScale_256
    ACA0110[9:0] 175 // NtScale_64

    ACA0104[19:10] 104 // NtScale_256
    ACA0110[9:0] 104 // NtScale_64
#endif

    //only valid for 40M
    ATBMPhyRegBitsSet(0x0ACA0104, 0x21C, 10, 0);// NtScale_512
    ATBMPhyRegBitsSet(0x0ACA0104, 0x21C, 10, 20);// NtScale_128

    //precomp
    if(1 == pContTxParam->TxVector1.Bits.ChBW)
    {//Bandwidth 40M
        RegNum = NTP_COMP_REG_BW40_NUM;
        pReg = NTPCOMPRegsBW40M;
    }
    else if(0 == pContTxParam->TxVector1.Bits.ChBW)
    {//Bandwidth 20M
        if(0 == pContTxParam->TxVector1.Bits.ChOffset)
        {//ZERO
            RegNum = NTP_COMP_REG_BW20_NUM;
			if(pContTxParam->precom == 0)
            	pReg = NTPCOMPRegsBW20M;
			else if(pContTxParam->precom == 1)
				pReg = NTPCOMPRegsBW20M_arc8M;
			else if(pContTxParam->precom == 2)
				pReg = NTPCOMPRegsBW20M_arc9M;
            ATBMPhyRegBitsSet(0x0ACA0104, 0x104, 10, 10);// NtScale_256
            ATBMPhyRegBitsSet(0x0ACA0110, 0x104, 10, 0);// NtScale_64
        }
        else if(1 == pContTxParam->TxVector1.Bits.ChOffset)
        {//U10
            RegNum = NTP_COMP_REG_BW20_U10_NUM;
            pReg = NTPCOMPRegsBW20M_U10;
            ATBMPhyRegBitsSet(0x0ACA0104, 0x168, 10, 10);// NtScale_256
            ATBMPhyRegBitsSet(0x0ACA0110, 0x168, 10, 0);// NtScale_64
        }
        else
        {//L10
            RegNum = NTP_COMP_REG_BW20_L10_NUM;
            pReg = NTPCOMPRegsBW20M_L10;
            ATBMPhyRegBitsSet(0x0ACA0104, 0x168, 10, 10);// NtScale_256
            ATBMPhyRegBitsSet(0x0ACA0110, 0x168, 10, 0);// NtScale_64
        }
    }
/*
	if(pContTxParam->precom == 3){
		RegNum = NTP_COMP_REG_BW40_NUM;
        pReg = NTPCOMPRegsBW20M_SRRC;

		//SRRC 20M && /FCC/CE high chan
		ATBMPhyRegBitsSet(0x0ACA0104, 0x380, 10, 0);// NtScale_512
        ATBMPhyRegBitsSet(0x0ACA0110, 0x380, 10, 20);// NtScale_128
	}
	else if(pContTxParam->precom == 4){
		RegNum = NTP_COMP_REG_BW40_NUM;
        pReg = NTPCOMPRegsBW40M_SRRC;
		//SRRC 40M && /FCC/CE high chan
		ATBMPhyRegBitsSet(0x0ACA0104, 0x250, 10, 0);// NtScale_512
        ATBMPhyRegBitsSet(0x0ACA0110, 0x250, 10, 20);// NtScale_128
	}
	else if(pContTxParam->precom == 6){
		RegNum = NTP_COMP_REG_BW20_NUM;
        pReg = NTPCOMPRegsBW20M_FCC_CE_Low;
		//20M /FCC/CE low chan
		ATBMPhyRegBitsSet(0x0ACA0104, 0x250, 10, 0);// NtScale_512
        ATBMPhyRegBitsSet(0x0ACA0110, 0x250, 10, 20);// NtScale_128
	}
	else if(pContTxParam->precom == 7){
		RegNum = NTP_COMP_REG_BW40_NUM;
        pReg = NTPCOMPRegsBW40M_FCC_CE_Low;
		//40M /FCC/CE low chan
		ATBMPhyRegBitsSet(0x0ACA0104, 0x250, 10, 0);// NtScale_512
        ATBMPhyRegBitsSet(0x0ACA0110, 0x250, 10, 20);// NtScale_128
	}
	*/
	for(i=0;i<RegNum;i++)
    {
        ATBMPhyRegBitsSet(pReg->Addr, pReg->Val, (pReg->Msb + 1 - pReg->Lsb), pReg->Lsb);
        pReg++;
    }

}

//set tx parameters, tx action not starting
void atbm_ETF_PHY_TxParamSet(ContTxParam_t *pContTxParam)
{
    atbm_ETF_PHY_Cont_Tx_Param_Set(pContTxParam);
    //NTPComp
    atbm_wifiax_ntp_comp_setting(pContTxParam);
}


////load Tx basic reigster setting, mem etc
void atbm_ETF_PHY_Load_Basic_Reg_TxSetting(void)
{
    RegSetting_t *pReg = NULL;
	int i;
    unsigned int RegNum = 0;

    pReg = BASIC_REG_SCRIPT_TX;
    RegNum = BASIC_REG_SCRIPT_TX_NUM;

    /* RegNum is calculated by sizeof(RxRegsBW20M)/sizeof(RxRegsBW20M[0]) or
     * sizeof(RxRegsBW40M)/sizeof(RxRegsBW40M[0]), which ensures no overrun */
    for(i=0;i<RegNum;i++)
    {
        ATBMPhyRegBitsSet(pReg->Addr, pReg->Val, (pReg->Msb + 1 - pReg->Lsb), pReg->Lsb);
        pReg++;
    }
}

void atbm_ETF_PHY_Chip_Reset(void)
{
	ATBMPhyRegI2CWrite(0xACD0008, 0x04);
	ATBMPhyRegI2CWrite(0xACD0008, 0x07);
}


//stop rx
void atbm_ETF_PHY_Cont_Rx_Stop(ContRxParam_t *pRxParam)
{
    ATBMPhyRegBitsSet(0x0ACD0000, 0, 1, 16);//EnableRx        0000        16  ACD0000
}

unsigned int atbm_ETF_PHY_ChannelCenterFrequencyGet(unsigned int ChannelNo)
{
	unsigned int ChFreqMHz = 0;
    if((ChannelNo >= 1)&&(ChannelNo <= 13))
    {
        ChFreqMHz = 2412 + 5*(ChannelNo-1);
    }
    else if(ChannelNo < 1)
    {
        ChFreqMHz = 2412;
    }
    else if(ChannelNo > 13)
    {
        ChFreqMHz = 2484;
    }
	return ChFreqMHz;
}

void atbm_ETF_PHY_Cont_Rx_Param_Parse(ETF_PHY_RX_PARAM_T *pRxParam,ContRxParam_t *pContRxParam)
{
    //UI parameters parse
    switch(pRxParam->BssBw)
    {
        case ATBM_WIFI_BW_20M:
            pContRxParam->BssBw = 0;
			pContRxParam->BandWidthMHz = 20;
            break;
        case ATBM_WIFI_BW_40M:
            pContRxParam->BssBw = 1;
			pContRxParam->BandWidthMHz = 40;
            break;
        case ATBM_WIFI_BW_80M:
            pContRxParam->BssBw = 2;
            break;
        default:
            pContRxParam->BssBw = 0;
            break;
    }
    pContRxParam->FreqMHz = pRxParam->FreqMHz;
    pContRxParam->BssBw = pRxParam->BssBw;
    pContRxParam->FcBand = (pRxParam->FreqMHz > 4000)?(1):(0);

    pContRxParam->StationID0 = pRxParam->StationID0;
    pContRxParam->StationID1 = 0xFFF;
    pContRxParam->StationID2 = 0xFFF;
    pContRxParam->StationID3 = 0xFFF;

    pContRxParam->NRx = pRxParam->TxAntennas;
    pContRxParam->RxAntSel = pRxParam->TxAntSel;
    pContRxParam->VhtGrpId = pRxParam->VhtGrpId;
    pContRxParam->VhtUsrPos = pRxParam->VhtUsrPos;
    pContRxParam->BfReportFbType = pRxParam->BfReportFbType;
    pContRxParam->PrimaryIndex = pRxParam->PrimaryIndex;

    //pContRxParam->FreqMHz = atbm_ETF_PHY_ChannelCenterFrequencyGet(pRxParam->ChannelNum);
}


//rx counter reset
void atbm_ETF_wifiax_cont_rx_cnt_rst(void)
{
    HW_WRITE_REG_BIT(0x0AC88058,19,19, 1);//params_rst_rnn_evm
    HW_WRITE_REG_BIT(0x0AC88058,19,19, 0);

    HW_WRITE_REG_BIT(0x0AC88058,20,20, 1); //ch_len_small_flag_stat_clr
    HW_WRITE_REG_BIT(0x0AC88058,20,20, 0);

    HW_WRITE_REG_BIT(0x0ACD0020,0,0, 1); //params_rst_frame_num
    HW_WRITE_REG_BIT(0x0ACD0020,0,0, 0);

    HW_WRITE_REG_BIT(0x0AC90044,16,16, 1); //params_rst_ro_sounding_counter
    HW_WRITE_REG_BIT(0x0AC90044,16,16, 0);

    //    params_rst_violation_unsupport_cnt
    //    params_rst_sig_cnt
    HW_WRITE_REG_BIT(0x0AC90308,1,0, 0x03);
    HW_WRITE_REG_BIT(0x0AC90308,1,0, 0x00);

    //params_rst_power_up_and_carrier_lost_num
    HW_WRITE_REG_BIT(0x0AC80C1C,15,15, 0x01);
    HW_WRITE_REG_BIT(0x0AC80C1C,15,15, 0x00);

    HW_WRITE_REG_BIT(0x0A50067C,1,1, 0x01); //clear mac cnt;
    HW_WRITE_REG_BIT(0x0A50067C,1,1, 0x00);

    HW_WRITE_REG_BIT(0x0AC8005C,13,13, 0x01); //sync_locked_num_clr(RDT)
    HW_WRITE_REG_BIT(0x0AC8005C,13,13, 0x00);

    HW_WRITE_REG_BIT(0x0AC8005C,10,10, 0x01); //frame_det_num_clr
    HW_WRITE_REG_BIT(0x0AC8005C,10,10, 0x00);

    HW_WRITE_REG_BIT(0x0AC8005C,9,9, 0x01); //params_det_ok_siir_failed_num_clr
    HW_WRITE_REG_BIT(0x0AC8005C,9,9, 0x00);

    HW_WRITE_REG_BIT(0x0AC90040,21,21, 0x01); //params_ldpc_ro_clr
    HW_WRITE_REG_BIT(0x0AC90040,21,21, 0x00);

    HW_WRITE_REG_BIT(0x0AC8005C,11,11, 0x01); //params_sync_buf_ovfl_cnt_clr
    HW_WRITE_REG_BIT(0x0AC8005C,11,11, 0x00);
}

static RegSetting_t RxRegsBW20M[]=
{
    {0x0ACB89A0, 0x3FD,    9,  0},//rx precompen filter
    {0x0ACB89A0,    0x4,  19, 10},
    {0x0ACB89A0,    0x8,  29, 20},
    {0x0ACB89A4,  0x3EE,   9,  0},
    {0x0ACB89A4,  0x3CC,  19, 10},
    {0x0ACB89A4,  0x179,  29, 20},
};
#define RX_REG_BW20_NUM sizeof(RxRegsBW20M)/sizeof(RxRegsBW20M[0])

static RegSetting_t RxRegsBW40M[]=
{
    {0x0ACB89A0, 0x3FA,    9,  0},//rx precompen filter
    {0x0ACB89A0,    0xB,  19, 10},
    {0x0ACB89A0,    0xF,  29, 20},
    {0x0ACB89A4,  0x3DF,   9,  0},
    {0x0ACB89A4,  0x39F,  19, 10},
    {0x0ACB89A4,  0x1DE,  29, 20},
};
#define RX_REG_BW40_NUM sizeof(RxRegsBW40M)/sizeof(RxRegsBW40M[0])

//rx counter reset
void atbm_cronus_ETF_wifiax_cont_rx_cnt_rst(void)
{
    ATBMPhyRegBitsSet(0x0AC88334, 1, 1,  8);//params_rst_rnn_evm      334     8   AC88334 0       REG_CFG ro_evm reset
    ATBMPhyRegBitsSet(0x0AC88334, 0, 1,  8);

    ATBMPhyRegBitsSet(0x0AC882F4, 1, 1,  2); //ch_len_small_flag_stat_clr
    ATBMPhyRegBitsSet(0x0AC882F4, 0, 1, 2);

    ATBMPhyRegBitsSet(0x0ACD0020, 1, 1,  0); //params_rst_frame_num        0020        0   ACD0020 0
    ATBMPhyRegBitsSet(0x0ACD0020, 0, 1, 0);

    ATBMPhyRegBitsSet(0x0AC90298, 1, 1,  0); //params_rst_ro_sounding_counter      0298        0:0 AC90298
    ATBMPhyRegBitsSet(0x0AC90298, 0, 1, 0);
}

void atbm_cronus_ETF_PHY_Cont_Rx_Start(ContRxParam_t *pRxParam)
{
    unsigned int i = 0;
    unsigned int RegNum = 0;
    RegSetting_t *pReg = NULL;

    //RF register setting
    //if(pRxParam->RFRegNeedSet)
    //{
    //   wifiax_rx_rf_set(pRxParam);
    //}

    //rx counter reset
    atbm_cronus_ETF_wifiax_cont_rx_cnt_rst();

    //带宽寄存器：ACB8004 [0]?20M
    //params_primary_channel_is_upper_flag      094C        0   ACB894C 1   1: primary is upper; 0: primayr is lower;
    if(20 == pRxParam->BandWidthMHz)
    {
        ATBMPhyRegBitsSet(0x0ACB8004, 0, 1, 0); //bandwidth 20MHz
        RegNum = RX_REG_BW20_NUM;
        pReg = RxRegsBW20M;
    }
    else
    {
        ATBMPhyRegBitsSet(0x0ACB8004, 1, 1, 0); //bandwidth 40MHz
        RegNum = RX_REG_BW40_NUM;
        pReg = RxRegsBW40M;
    }
    for(i=0;i<RegNum;i++)
    {
        ATBMPhyRegBitsSet(pReg->Addr, pReg->Val, (pReg->Msb + 1 - pReg->Lsb), pReg->Lsb);
        pReg++;
    }

    if(1 == pRxParam->PrimaryIndex)
    {
        ATBMPhyRegBitsSet(0x0ACB894C, 1, 1, 0); //U10, primary is upper
    }
    else
    {
        ATBMPhyRegBitsSet(0x0ACB894C, 0, 1, 0); //L10, primayr is lower
    }

    ATBMPhyRegBitsSet(0x0AC901B8, pRxParam->StationID0, 12, 0); //StationID0
    ATBMPhyRegBitsSet(0x0AC901BC, pRxParam->StationID1, 12, 0); //StationID1
    ATBMPhyRegBitsSet(0x0AC901C0, pRxParam->StationID2, 12, 0); //StationID2
    ATBMPhyRegBitsSet(0x0AC901C4, pRxParam->StationID3, 12, 0); //StationID3

    //params_fs_over_fc_clock_lock, AC88230 [11:0], fs_over_fc_clock_lock = dec2hex(round[2^18*(20*10^6)/FreqHz])
    //ATBMPhyRegBitsSet(0x0AC88230, pRxParam->FreqMHz, 12, 0); //params_fs_over_fc_clock_lock
}

//start rx
void atbm_ETF_PHY_Cont_Rx_Start(ContRxParam_t *pRxParam)
{
    unsigned char VhtGrpId = pRxParam->VhtGrpId;
    unsigned char VhtUsrPos = pRxParam->VhtUsrPos;


    //rx counter reset
    atbm_ETF_wifiax_cont_rx_cnt_rst();

	//params_clk_cont_force_on		ACD0158		15
	HW_WRITE_REG_BIT(0x0ACD0158, 15, 15, 0x1);

    HW_WRITE_REG_BIT(0x0ACB8004,1,0, pRxParam->BssBw); //Bss_bw: ACB8004 [1:0] 0:20M; 1:40M; 2:80M
    HW_WRITE_REG_BIT(0x0ACB8900,2,1,pRxParam->PrimaryIndex); //Primary_index: ACB8900 [2:1]

	if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id())){
		/*bbdig_apb_ram_822		ACBDCD8 	15:0			{params_local_sta_id_vec_2[3:0], params_local_sta_id_vec_1[11:0]}
		bbdig_apb_ram_823		ACBDCDC 	15:0			{params_local_sta_id_vec_3[7:0], params_local_sta_id_vec_2[11:4]}
		bbdig_apb_ram_824		ACBDCE0 	15:0			{params_local_sta_id_vec_4[11:0], params_local_sta_id_vec_3[11:8]}
		bbdig_apb_ram_825		ACBDCE4 	15:0			{params_local_sta_id_vec_backup_2[3:0], params_local_sta_id_vec_backup_1[11:0]}
		bbdig_apb_ram_826		ACBDCE8 	15:0			{params_local_sta_id_vec_backup_3[7:0], params_local_sta_id_vec_backup_2[11:4]}
		bbdig_apb_ram_827		ACBDCEC 	15:0			{params_local_sta_id_vec_backup_4[11:0], params_local_sta_id_vec_backup_3[11:8]}*/
		HW_WRITE_REG_BIT(0x0ACBDCD8,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDCDC,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDCE0,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));

		HW_WRITE_REG_BIT(0x0ACBDCE4,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDCE8,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDCEC,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));
	}
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id())){
		/*
		bbdig_apb_ram_710       ACBDB18     15:0            {params_local_sta_id_vec_2[3:0], params_local_sta_id_vec_1[11:0]}
		bbdig_apb_ram_711       ACBDB1C     15:0            {params_local_sta_id_vec_3[7:0], params_local_sta_id_vec_2[11:4]}
		bbdig_apb_ram_712       ACBDB20     15:0            {params_local_sta_id_vec_4[11:0], params_local_sta_id_vec_3[11:8]}
		*/
		HW_WRITE_REG_BIT(0x0ACBDB58,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDB5C,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDB60,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));
		/*
		bbdig_apb_ram_713       ACBDB24     15:0            {params_local_sta_id_vec_backup_2[3:0], params_local_sta_id_vec_backup_1[11:0]}
		bbdig_apb_ram_714       ACBDB28     15:0            {params_local_sta_id_vec_backup_3[7:0], params_local_sta_id_vec_backup_2[11:4]}
		bbdig_apb_ram_715       ACBDB2C     15:0            {params_local_sta_id_vec_backup_4[11:0], params_local_sta_id_vec_backup_3[11:8]}
		*/
		HW_WRITE_REG_BIT(0x0ACBDB64,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDB68,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDB6C,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));
	}
	else{
		/*
		bbdig_apb_ram_710       ACBDB18     15:0            {params_local_sta_id_vec_2[3:0], params_local_sta_id_vec_1[11:0]}
		bbdig_apb_ram_711       ACBDB1C     15:0            {params_local_sta_id_vec_3[7:0], params_local_sta_id_vec_2[11:4]}
		bbdig_apb_ram_712       ACBDB20     15:0            {params_local_sta_id_vec_4[11:0], params_local_sta_id_vec_3[11:8]}
		*/
		HW_WRITE_REG_BIT(0x0ACBDB18,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDB1C,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDB20,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));
		/*
		bbdig_apb_ram_713       ACBDB24     15:0            {params_local_sta_id_vec_backup_2[3:0], params_local_sta_id_vec_backup_1[11:0]}
		bbdig_apb_ram_714       ACBDB28     15:0            {params_local_sta_id_vec_backup_3[7:0], params_local_sta_id_vec_backup_2[11:4]}
		bbdig_apb_ram_715       ACBDB2C     15:0            {params_local_sta_id_vec_backup_4[11:0], params_local_sta_id_vec_backup_3[11:8]}
		*/
		HW_WRITE_REG_BIT(0x0ACBDB24,15,0, ((pRxParam->StationID1&0x0F)<<12)|(pRxParam->StationID0&0xFFF));
		HW_WRITE_REG_BIT(0x0ACBDB28,15,0, ((pRxParam->StationID2&0xFF)<<8)|((pRxParam->StationID1&0xFF0)>>4));
		HW_WRITE_REG_BIT(0x0ACBDB2C,15,4, ((pRxParam->StationID3&0xFFF)<<4)|((pRxParam->StationID2&0xF00)>>8));
	}


    //HW_WRITE_REG_BIT(0x0AC88240,8,8, 0);//ac88240 0 [8:8]  //mld_enable
    HW_WRITE_REG_BIT(0x0ACB8B48,1,1, pRxParam->NRx); //N_rx

    //HW_WRITE_REG_BIT(0x0ACB8B48,2,2, pRxParam->RxAntSel); //rx_ant_sel acb8b48 [2:2]

    /*
    bbdig_apb_ram_716   　 ACBDB30 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_717   　 ACBDB34 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_718   　 ACBDB38 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_719   　 ACBDB3C 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_720   　 ACBDB40 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_721   　 ACBDB44 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_722   　 ACBDB48 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_723   　 ACBDB4C 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_724   　 ACBDB50 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_725   　 ACBDB54 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_726   　 ACBDB58 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_727   　 ACBDB5C 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_728   　 ACBDB60 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_729   　 ACBDB64 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_730   　 ACBDB68 　 15:0    　 　 {4'b0, vht_sig_a_read[2:0], vht_sig_a_read[2:0] ,vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    bbdig_apb_ram_731   　 ACBDB6C 　 15:0    　 　 {10'b0, vht_sig_a_read[2:0],vht_sig_a_read[2:0]}
    */
    if(((VhtGrpId >= 1)&&(VhtGrpId <= 62))
        &&((VhtUsrPos >= 1)&&(VhtUsrPos <= 4)))
    {
        unsigned int VhtUsrPosAddr = 0x0ACBDB30 + ((VhtGrpId-1)>>2)*4;
        unsigned int AddrBitStart = ((VhtGrpId-1)%4)*3;
        HW_WRITE_REG_BIT(VhtUsrPosAddr, AddrBitStart+2, AddrBitStart, (VhtUsrPos - 1)|(1<<2)); //params_vht_user_pos_in_group_id_x
    }

    HW_WRITE_REG_BIT(0x0AC9032C,4,3, pRxParam->BfReportFbType);//params_bf_report_fb_type 4:3 AC9032C

}



////load Tx basic reigster setting, mem etc
void atbm_ETF_PHY_Load_Basic_Reg_RxSetting(void)
{
    RegSetting_t *pReg = NULL;
	int i;
    unsigned int RegNum = 0;

    pReg = BASIC_REG_SCRIPT_RX;
    RegNum = BASIC_REG_SCRIPT_RX_NUM;

    for(i=0;i<RegNum;i++)
    {
        ATBMPhyRegBitsSet(pReg->Addr, pReg->Val, (pReg->Msb + 1 - pReg->Lsb), pReg->Lsb);
        pReg++;
    }
}


void atbm_ETF_PHY_Start_Tx_Step1(ETF_HE_TX_CONFIG_REQ* pItem)
{
	ETF_HE_TX_CONFIG_REQ *pEtfHeTxConfigReq = (ETF_HE_TX_CONFIG_REQ *)pItem;
	ETF_PHY_TX_PARAM_T *pContTxMsgParam= &pEtfHeTxConfigReq->TxConfig;

	memset(&ContTxParam, 0, sizeof(ContTxParam_t));

	//atbm_ETF_PHY_Chip_Reset();
	//get current parameter setting from registers
	//atbm_ETF_PHY_Cont_Tx_Param_Get(&ContTxParam);
	//stop tx
	atbm_ETF_PHY_Cont_Tx_Stop(&ContTxParam);
	//translate user parameter(ETF_PHY_TX_PARAM_T) to driver parameter(ContTxParam_t)
	atbm_ETF_PHY_Cont_Tx_Param_Parse(pContTxMsgParam,&ContTxParam);
	//set all paramters except "ContTxParam.nt_contf"
	atbm_ETF_PHY_TxParamSet(&ContTxParam);
}
void atbm_ETF_PHY_Start_Tx_Step2(ETF_HE_TX_CONFIG_REQ* pItem)
{
	//load register script
	//atbm_ETF_PHY_Load_Basic_Reg_TxSetting();

	atbm_ETF_PHY_Cont_Tx_Start(&ContTxParam);
	HW_WRITE_REG_BIT(0x0ACD010C, 7, 7, 0x1);
}
void atbm_ETF_PHY_Stop_Tx(ETF_HE_TX_CONFIG_REQ* pItem)
{
	//stop tx
	atbm_ETF_PHY_Cont_Tx_Stop(NULL);
	HW_WRITE_REG_BIT(0x0ACD0008, 0, 0, 0x0);
	HW_WRITE_REG_BIT(0x0ACD0008, 0, 0, 0x1);
}
void atbm_ETF_PHY_Start_Rx(ETF_HE_RX_CONFIG_REQ* pItem)
{
	ETF_HE_RX_CONFIG_REQ *pEtfHeRxConfigReq = (ETF_HE_RX_CONFIG_REQ *)pItem;
	ETF_PHY_RX_PARAM_T *pContRxMsgParam= &pEtfHeRxConfigReq->RxConfig;
	ContRxParam_t ContRxParam;

	//atbm_ETF_PHY_Chip_Reset();
	//stop rx
	//atbm_ETF_PHY_Cont_Rx_Stop(NULL);

	atbm_ETF_PHY_Cont_Rx_Param_Parse(pContRxMsgParam,&ContRxParam);
	//start rx
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		atbm_cronus_ETF_PHY_Cont_Rx_Start(&ContRxParam);
	else
		atbm_ETF_PHY_Cont_Rx_Start(&ContRxParam);

	//load register script
	//atbm_ETF_PHY_Load_Basic_Reg_RxSetting();
	ATBMPhyRegBitsSet(0x0ACD0000, 1, 1, 16);//EnableRx        0000        16  ACD0000
}
void atbm_ETF_PHY_Stop_Rx(ETF_HE_RX_CONFIG_REQ* pItem)
{
	//stop rx
	atbm_ETF_PHY_Cont_Rx_Stop(NULL);
}
void atbm_ETF_PHY_TxRxParamInit(ETF_HE_TX_CONFIG_REQ* pItem)
{
	ETF_PHY_TX_PARAM_T *pEtfPhyTxParam = &pItem->TxConfig;

	pEtfPhyTxParam->FreqMHz=2422;
	pEtfPhyTxParam->ChannelNum=7;
	pEtfPhyTxParam->WiFiMode=0;
	pEtfPhyTxParam->OFDMMode=2;
	pEtfPhyTxParam->BW=0;
	pEtfPhyTxParam->BssBw = 0;
	pEtfPhyTxParam->ChOffset=0;
	pEtfPhyTxParam->Rate=0;
	pEtfPhyTxParam->GIMode=0;
	pEtfPhyTxParam->PreambleMode=0;
	pEtfPhyTxParam->PSDULen=1024;
	pEtfPhyTxParam->PacketInterval=16;
	pEtfPhyTxParam->DigitalScaler=1;
	pEtfPhyTxParam->PacketNum=0;
	pEtfPhyTxParam->DataRateMbps=0;
	pEtfPhyTxParam->TxMode=0;
	pEtfPhyTxParam->InfiniteLongPacket=0;
	pEtfPhyTxParam->MPDUNum=1;
	pEtfPhyTxParam->MPDULen=0;
	pEtfPhyTxParam->Smoothing=0;
	pEtfPhyTxParam->Sounding=1;
	pEtfPhyTxParam->Aggregation=0;
	pEtfPhyTxParam->STBC=0;
	pEtfPhyTxParam->LTFNum=1;
	pEtfPhyTxParam->BeamFormed=0;
	pEtfPhyTxParam->Doppler=0;
	pEtfPhyTxParam->BurstLen=4090;
	pEtfPhyTxParam->TxopDuration=0;
	pEtfPhyTxParam->NoSigExtn=1;
	pEtfPhyTxParam->ServiceField=0;
	pEtfPhyTxParam->TxPower=0;
	pEtfPhyTxParam->TxStreams=0;
	pEtfPhyTxParam->TxAntennas=0;
	pEtfPhyTxParam->TxAbsPower=0;
	pEtfPhyTxParam->TxPowerModeSel=0;
	pEtfPhyTxParam->StartingStsNum=0;
	pEtfPhyTxParam->HELTFMode=0;
	pEtfPhyTxParam->HESigA2Reserved=0x3;
	pEtfPhyTxParam->SpatialReuse1=0;
	pEtfPhyTxParam->SpatialReuse2=0;
	pEtfPhyTxParam->SpatialReuse3=0;
	pEtfPhyTxParam->SpatialReuse4=0;
	pEtfPhyTxParam->TriggerResponding=0;
	pEtfPhyTxParam->TriggerMethod=0;
	pEtfPhyTxParam->BSSColor=0;
	pEtfPhyTxParam->UplinkFlag=1;
	pEtfPhyTxParam->ScramblerValueEn=0;
	pEtfPhyTxParam->ScramblerValue=0;
	pEtfPhyTxParam->LdpcExtrSysm=0;
	pEtfPhyTxParam->ReservedForMAC=0;
	pEtfPhyTxParam->CFO=0;
	pEtfPhyTxParam->PPM=0;
	pEtfPhyTxParam->DCM=0;
	pEtfPhyTxParam->Coding=0;
	pEtfPhyTxParam->Padding=0;
	pEtfPhyTxParam->AFactor=0;
	pEtfPhyTxParam->PEDisambiguity=0;
	pEtfPhyTxParam->MidamblePeriod=0;
	pEtfPhyTxParam->BeamChange=0;
	pEtfPhyTxParam->RuAllocation=0;
	pEtfPhyTxParam->DefaultRFBW=0;
	pEtfPhyTxParam->StationID0=1440;
}



int atbm_set_channel(struct atbm_common *hw_priv, u8 flag)
{
	int ret = -1;
	//set channel
	struct wsm_set_chantype arg = {
			.band = 0,			//0:2.4G,1:5G
			.flag = flag,		//no use
			.channelNumber = hw_priv->etf_channel, // channel number
			.channelType =  hw_priv->etf_channel_type,	// channel type
			};

	ret = wsm_set_chantype_func(hw_priv,&arg,0);
	return ret;
}



#define PRINT_VARIABLE(var)  {atbm_printk_always(#var"=%d\n", var);}
void atbm_ETF_TxConfigShow(ETF_PHY_TX_PARAM_T *pEtfPhyTxParam)
{
	PRINT_VARIABLE(pEtfPhyTxParam->FreqMHz				);
	PRINT_VARIABLE(pEtfPhyTxParam->ChannelNum           );
	PRINT_VARIABLE(pEtfPhyTxParam->WiFiMode             );
	PRINT_VARIABLE(pEtfPhyTxParam->OFDMMode             );
	PRINT_VARIABLE(pEtfPhyTxParam->BW                   );
	PRINT_VARIABLE(pEtfPhyTxParam->ChOffset             );
	PRINT_VARIABLE(pEtfPhyTxParam->Rate                 );
	PRINT_VARIABLE(pEtfPhyTxParam->GIMode               );
	PRINT_VARIABLE(pEtfPhyTxParam->PreambleMode         );
	PRINT_VARIABLE(pEtfPhyTxParam->PSDULen              );
	PRINT_VARIABLE(pEtfPhyTxParam->PacketInterval       );
	PRINT_VARIABLE(pEtfPhyTxParam->DigitalScaler        );
	PRINT_VARIABLE(pEtfPhyTxParam->PacketNum            );
	PRINT_VARIABLE(pEtfPhyTxParam->DataRateMbps         );
	PRINT_VARIABLE(pEtfPhyTxParam->TxMode               );
	PRINT_VARIABLE(pEtfPhyTxParam->InfiniteLongPacket   );
	PRINT_VARIABLE(pEtfPhyTxParam->MPDUNum              );
	PRINT_VARIABLE(pEtfPhyTxParam->MPDULen              );
	PRINT_VARIABLE(pEtfPhyTxParam->Smoothing            );
	PRINT_VARIABLE(pEtfPhyTxParam->Sounding             );
	PRINT_VARIABLE(pEtfPhyTxParam->Aggregation          );
	PRINT_VARIABLE(pEtfPhyTxParam->STBC                 );
	PRINT_VARIABLE(pEtfPhyTxParam->LTFNum               );
	PRINT_VARIABLE(pEtfPhyTxParam->BeamFormed           );
	PRINT_VARIABLE(pEtfPhyTxParam->Doppler              );
	PRINT_VARIABLE(pEtfPhyTxParam->BurstLen             );
	PRINT_VARIABLE(pEtfPhyTxParam->TxopDuration         );
	PRINT_VARIABLE(pEtfPhyTxParam->NoSigExtn            );
	PRINT_VARIABLE(pEtfPhyTxParam->ServiceField         );
	PRINT_VARIABLE(pEtfPhyTxParam->TxPower              );
	PRINT_VARIABLE(pEtfPhyTxParam->TxStreams            );
	PRINT_VARIABLE(pEtfPhyTxParam->TxAntennas           );
	PRINT_VARIABLE(pEtfPhyTxParam->TxAbsPower           );
	PRINT_VARIABLE(pEtfPhyTxParam->TxPowerModeSel       );
	PRINT_VARIABLE(pEtfPhyTxParam->StartingStsNum       );
	PRINT_VARIABLE(pEtfPhyTxParam->HELTFMode            );
	PRINT_VARIABLE(pEtfPhyTxParam->HESigA2Reserved      );
	PRINT_VARIABLE(pEtfPhyTxParam->SpatialReuse1        );
	PRINT_VARIABLE(pEtfPhyTxParam->SpatialReuse2        );
	PRINT_VARIABLE(pEtfPhyTxParam->SpatialReuse3        );
	PRINT_VARIABLE(pEtfPhyTxParam->SpatialReuse4        );
	PRINT_VARIABLE(pEtfPhyTxParam->TriggerResponding    );
	PRINT_VARIABLE(pEtfPhyTxParam->TriggerMethod        );
	PRINT_VARIABLE(pEtfPhyTxParam->BSSColor             );
	PRINT_VARIABLE(pEtfPhyTxParam->UplinkFlag           );
	PRINT_VARIABLE(pEtfPhyTxParam->ScramblerValueEn     );
	PRINT_VARIABLE(pEtfPhyTxParam->ScramblerValue       );
	PRINT_VARIABLE(pEtfPhyTxParam->LdpcExtrSysm         );
	PRINT_VARIABLE(pEtfPhyTxParam->ReservedForMAC       );
	PRINT_VARIABLE(pEtfPhyTxParam->CFO                  );
	PRINT_VARIABLE(pEtfPhyTxParam->PPM                  );
	PRINT_VARIABLE(pEtfPhyTxParam->DCM                  );
	PRINT_VARIABLE(pEtfPhyTxParam->Coding               );
	PRINT_VARIABLE(pEtfPhyTxParam->Padding              );
	PRINT_VARIABLE(pEtfPhyTxParam->AFactor              );
	PRINT_VARIABLE(pEtfPhyTxParam->PEDisambiguity       );
	PRINT_VARIABLE(pEtfPhyTxParam->MidamblePeriod       );
	PRINT_VARIABLE(pEtfPhyTxParam->BeamChange           );
	PRINT_VARIABLE(pEtfPhyTxParam->RuAllocation         );
	PRINT_VARIABLE(pEtfPhyTxParam->DefaultRFBW          );
	PRINT_VARIABLE(pEtfPhyTxParam->StationID0           );
}

void atbm_etf_tx_rx_param_config(ETF_PHY_TX_PARAM_T *pParamTxRx, int channel, int mode, int rate, int chBW, int chOff, int ldpc)
{
	u32 ChipId = 0;

	ChipId = HW_READ_REG_BIT(0x0ACC017C, 31, 0);


	pParamTxRx->ChannelNum = channel;
	pParamTxRx->PrimaryIndex = 0;
	//0:DSSS,else OFDM
	pParamTxRx->WiFiMode = mode>0?ATBM_WIFI_MODE_OFDM:ATBM_WIFI_MODE_DSSS;
	switch(mode){
	case 0:
		break;
	case 1://11g
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_LM;
		break;
	case 2://11n
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_MM;
		break;
	case 3://11ax HE-SU
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_HE_SU;
		pParamTxRx->GIMode = ATBM_WIFI_GILTF_0P8_2X;
		break;
	case 4://11ac VHT
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_VHT;
		pParamTxRx->GIMode = ATBM_WIFI_GI_MD_NORMAL;
		break;
	case 5://11ax HE_ER_SU
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_HE_ER_SU;
		pParamTxRx->GIMode = ATBM_WIFI_GILTF_0P8_2X;
		break;
	default:
		pParamTxRx->OFDMMode = ATBM_WIFI_OFDM_MD_MM;
		break;
	}

	pParamTxRx->BW = chBW;//0:20M;1:40M;
	pParamTxRx->BssBw = chBW;
	pParamTxRx->ChOffset = chOff;//0:ZERO;1:10U;2:10L;
	pParamTxRx->Rate = rate;
	if((ldpc) || (rate >= 10))
		pParamTxRx->Coding = 1;//HE-SU MCS11 coding: 0:BCC;1:LDPC

	if((chBW == ATBM_WIFI_BW_20M) && (chOff != ATBM_WIFI_CH_OFFSET_0))
		pParamTxRx->BssBw = ATBM_WIFI_BW_40M;

	if(IS_CRONUS(ChipId))
		pParamTxRx->HESigA2Reserved = 0x03;
	else
	{
		pParamTxRx->HESigA2Reserved = 0x1F;
		pParamTxRx->ScramblerValueEn = 0x02;
		pParamTxRx->ScramblerValue = 0x01;
	}

	if(pParamTxRx->OFDMMode == ATBM_WIFI_OFDM_MD_HE_SU)
		pParamTxRx->Padding = 2;//16us

}


void atbm_ETF_RxResetCount(void)
{
	// TODO: 鍦ㄦ娣诲姞鎺т欢閫氱煡澶勭悊绋嬪簭浠ｇ爜
	HW_WRITE_REG_BIT(0x0AC88334, 8, 8, 1);//params_rst_rnn_evm      334     8   AC88334 0       REG_CFG ro_evm reset
	HW_WRITE_REG_BIT(0x0AC88334, 8, 8, 0);

	HW_WRITE_REG_BIT(0x0AC882F4, 2, 2,  1); //ch_len_small_flag_stat_clr
	HW_WRITE_REG_BIT(0x0AC882F4, 2, 2, 0);

	HW_WRITE_REG_BIT(0x0ACD0020, 0, 0, 1); //params_rst_frame_num        0020        0   ACD0020 0
	HW_WRITE_REG_BIT(0x0ACD0020, 0, 0, 0);

	HW_WRITE_REG_BIT(0x0AC90298, 0, 0,  1); //params_rst_ro_sounding_counter      0298        0:0 AC90298
	HW_WRITE_REG_BIT(0x0AC90298, 0, 0, 0);
}


u32 atbm_rand(void)
{
	u32 random_num = 0;
	u32 randseed = 0;

#if (LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 0))
	randseed = ktime_get_seconds();
#else
	struct timex txc;
	do_gettimeofday(&(txc.time));
	//randseed = jiffies;
	randseed = txc.time.tv_sec;
#endif
	random_num = randseed * 1103515245 + 12345;
	return ((random_num/65536)%32768);
}

int atbm_mac2hex(char *mac, u8  *umac)
{
	int i = 0, j = 0;
	unsigned char d = 0;
	char ch = 0,buffer[12] = {0};

	if(mac)
		memcpy(buffer, mac, strlen(mac));

    for (i=0;i<12;i++)
    {
        ch = buffer[i];

        if (ch >= '0' && ch <= '9')
        {
            d = (d<<4) | (ch - '0');
        }
        else if (ch >= 'a' && ch <= 'f')
        {
            d = (d<<4) | (ch - 'a' + 10);
        }
        else if (ch >= 'A' && ch <= 'F')
        {
            d = (d<<4) | (ch - 'A' + 10);
        }
		if((i%2 == 1)){
			umac[j++] = d;
			d = 0;
		}
    }

    return 0;
}

//get chip version funciton
u32 atbm_get_chip_version(struct atbm_common *hw_priv)
{
#ifndef SPI_BUS
	u32 uiRegData;
	atbm_direct_read_reg_32(hw_priv, CHIP_VERSION_REG, &uiRegData);
	//hw_priv->sbus_ops->sbus_read_sync(hw_priv->sbus_priv,CHIP_VERSION_REG,&uiRegData,4);

	return uiRegData;
#else
	return 0;
#endif
}

void atbm_etf_PT_test_config(char *param)
{
	int Freq = 0;
	int txEvm = 0;
	int rxEvm = 0;
	int rxEvmthreshold = 0;
	int txEvmthreshold = 0;
	int Txpwrmax = 0;
	int Txpwrmin = 0;
	int Rxpwrmax = 0;
	int Rxpwrmin = 0;
	int rssifilter = 0;
	int cableloss = 0;
	int default_dcxo = 0;
	int noFreqCali = 0;
	char mac[12] = {0};
	int dcxo_max_min = 0;
	char *ptr = NULL;
	char const *pos = NULL;
	char const *pos_end = NULL;
	int ret = 0;
	int i   = 0;
	int len = 0;
	int data_len = 0;

	memset(&etf_config, 0, sizeof(struct etf_test_config));


	if(strstr(param, "cfg:"))
	{
		atbm_printk_always("<USE CONFIG FILE>\n");
		atbm_printk_always("param:%s\n", param);

		ptr = param;
		ptr += strlen("cfg:");
		data_len = strlen(param);

		ptr[data_len] = 0;

		for(i = 0;i<data_len;i++){
			if(ptr[i] == ',')
				ptr[i] = ATBM_SPACE;
		}

		pos = atbm_skip_space(ptr,data_len+1);

		if(pos == NULL){
			goto exit;
		}

		pos = atbm_skip_space(pos,data_len+1-(pos-ptr));

		if(pos == NULL){
			goto exit;
		}

		len = data_len + 1 - (pos - ptr);

		if(len <= 0){
			goto exit;
		}

		pos_end = memchr(pos,ATBM_TAIL,len);

		if(pos_end != NULL)
			len = pos_end - pos+1;

		/*
		*parase Freq
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,Freq,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase txEvm
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,txEvm,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase rxEvm
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,rxEvm,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase txEvmthreshold
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,txEvmthreshold,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase rxEvmthreshold
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,rxEvmthreshold,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase Txpwrmax
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,Txpwrmax,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase Txpwrmin
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,Txpwrmin,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase Rxpwrmax
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,Rxpwrmax,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase Rxpwrmin
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,Rxpwrmin,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase rssifilter
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,rssifilter,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase cableloss
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,cableloss,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase default_dcxo
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,default_dcxo,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase noFreqCali
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,noFreqCali,atbm_accsii_to_int,false,exit,ret);
		/*
		*parase dcxo_max_min
		*/
		ATBM_WEXT_PROCESS_PARAMS(pos,len,dcxo_max_min,atbm_accsii_to_int,false,exit,ret);

		if(pos)
		{
			memcpy(mac, pos, sizeof(mac));
		}
		/*
		sscanf(param, "cfg:%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s",
			&Freq, &txEvm, &rxEvm, &txEvmthreshold,&rxEvmthreshold,&Txpwrmax,
			&Txpwrmin, &Rxpwrmax, &Rxpwrmin, &rssifilter, &cableloss, &default_dcxo,&noFreqCali, &dcxo_max_min, mac);
		*/
		etf_config.freq_ppm = Freq;
		etf_config.txevm = (txEvm?txEvm:65536); //txevm filter
		etf_config.rxevm = (rxEvm?rxEvm:65536); //rxevm filter
		etf_config.txevmthreshold = txEvmthreshold;
		etf_config.rxevmthreshold = rxEvmthreshold;
		etf_config.txpwrmax = Txpwrmax;
		etf_config.txpwrmin = Txpwrmin;
		etf_config.rxpwrmax = Rxpwrmax;
		etf_config.rxpwrmin = Rxpwrmin;
		etf_config.rssifilter = rssifilter;
		etf_config.cableloss = (cableloss?cableloss:30)*4;
		etf_config.default_dcxo = default_dcxo;
		etf_config.noFfreqCaliFalg = noFreqCali;
		dcxo_max_min &= 0xffff;
		etf_config.dcxo_code_min = dcxo_max_min & 0xff;
		etf_config.dcxo_code_max = (dcxo_max_min >> 8) & 0xff;

		if(etf_config.dcxo_code_min < DCXO_CODE_MAX)
			CodeStart = etf_config.dcxo_code_min;
		else
			CodeStart = DCXO_CODE_MINI;
		if((etf_config.dcxo_code_max > DCXO_CODE_MINI) && (etf_config.dcxo_code_max <= DCXO_CODE_MAX))
			CodeEnd = etf_config.dcxo_code_max;
		else
			CodeEnd = DCXO_CODE_MAX;

		if(strlen(mac) == 12){
			etf_config.writemacflag = 1;
			atbm_mac2hex(mac, etf_config.writemac);
		}
	}
	else
	{
		etf_config.freq_ppm = 7000;
		etf_config.rxevm = (rxEvm?rxEvm:65536);
		etf_config.rssifilter = -100;
		etf_config.txevm = (txEvm?txEvm:65536);
		etf_config.txevmthreshold = 400;
		etf_config.rxevmthreshold = 400;
		etf_config.cableloss = 30*4;
		CodeStart = DCXO_CODE_MINI;
		CodeEnd = DCXO_CODE_MAX;
	}
exit:
	etf_config.featureid = atbm_rand();
	atbm_printk_always("featureid:%d\n", etf_config.featureid);
	atbm_printk_always("Freq:%d,txEvm:%d,rxEvm:%d,txevmthreshold:%d,rxevmthreshold:%d,Txpwrmax:%d,Txpwrmin:%d,Rxpwrmax:%d,Rxpwrmin:%d,rssifilter:%d,cableloss:%d,default_dcxo:%d,noFreqCali:%d",
		etf_config.freq_ppm,etf_config.txevm,etf_config.rxevm,etf_config.txevmthreshold,etf_config.rxevmthreshold,
		etf_config.txpwrmax,etf_config.txpwrmin,etf_config.rxpwrmax,
		etf_config.rxpwrmin,etf_config.rssifilter,etf_config.cableloss,etf_config.default_dcxo,
		etf_config.noFfreqCaliFalg);
	atbm_printk_always("dcxomin:%d,dcxomax:%d", etf_config.dcxo_code_min, etf_config.dcxo_code_max);
	if(strlen(mac) == 12){
		atbm_printk_always("WRITE MAC:%02X%02X%02X%02X%02X%02X\n",
					etf_config.writemac[0],etf_config.writemac[1],etf_config.writemac[2],
					etf_config.writemac[3],etf_config.writemac[4],etf_config.writemac[5]);
		}
	atbm_printk_always("\n");
}

//SRRC 认证 11b 10dBm || 3dBm
//#include <math.h>
void atbm_CertifiRegConfig_SRRC(bool bCf, int ofdm_mode, int precom,int bw)
{
	u32 digitalgain = 0;
	u32 digitalgain_force = 0;
	u32 mixergain = 0;
	u32 Iref_trim = 0;

	if(ofdm_mode == 0){//-------DSSS
		if((precom == 8) || (precom == 9)){
			g_SrrcOfdmDigGainx4 = 0x30;//12dB
			g_SrrcOfdmDigGainForceVal = 0xFE;//12dB
		}
		else if(precom == 10){
			g_SrrcOfdmDigGainx4 = 0x18;//6dB
			g_SrrcOfdmDigGainForceVal = 0x7F;//6dB
		}
		if(precom == 8)
			mixergain = 0x1D;//3.25
		else
			mixergain = 0x4;//1
		Iref_trim = 0x6;//60uA
	}
	else{//------OFDM
		if((precom == 3) || (precom == 4) || (precom == 6) || (precom == 7) || (precom == 9)){
            //digital gain 3.5dB
            g_SrrcOfdmDigGainx4 = 12;//3.0 * 4
            g_SrrcOfdmDigGainForceVal = 0x5A;//pow(10.0,(DigitalScaler/20.0))*pow(2.0,6);

			if(((precom == 4) || (precom == 7)) && (0 != bw))
			{
				 g_SrrcOfdmDigGainx4 = 20;//5.0*4
				 g_SrrcOfdmDigGainForceVal = 0x71;//pow(10.0,(DigitalScaler/20.0))*pow(2.0,6);
			}

			if((g_SrrcOfdm_6M_mcs0) && ((precom == 6) || (precom == 7)))
			{
				 g_SrrcOfdmDigGainx4 = 20;//5.0*4
				 g_SrrcOfdmDigGainForceVal = 0x71;//pow(10.0,(DigitalScaler/20.0))*pow(2.0,6);
			}

            if(0 == bw)
            {//20M BW, PpaGain 1.75
            	if((precom == 3) || (precom == 6))
                	mixergain = 0x1D;//FCC 20M chan9 3.25
				else
					mixergain = 0x7;
            }
            else
            {//40M BW, PpaGain 3.5
           		if((precom == 4) || (precom == 7))
                	mixergain = 0x3E;//FCC 40M chan9 4.5
				else
					mixergain = 0x1E;
            }
		}
		else if(precom == 10){
			g_SrrcOfdmDigGainx4 = 0x8;//2dB
			g_SrrcOfdmDigGainForceVal = 0x50;//2dB
    		if(0 == bw)
            {//20M BW, PpaGain 1.0
                mixergain = 0x4;
            }
            else
            {//40M BW, PpaGain 2.0
                mixergain = 0x0C;
            }
		}
		Iref_trim = 0x7;//40uA
	}

	digitalgain = (u32)g_SrrcOfdmDigGainx4;//3.5 * 4
    digitalgain_force = g_SrrcOfdmDigGainForceVal;//pow(10.0,(DigitalScaler/20.0))*pow(2.0,6);

	//rf config
	HW_WRITE_REG_BIT(0xACB8900, 3, 3, 0x1);       //force enable
	HW_WRITE_REG_BIT(0xACB8910, 6, 0, 0xF);       //txPAPOWERTRIM
	HW_WRITE_REG_BIT(0xACB8910, 13, 10, 0xF);       //txpa_power_dynamic_biase
	HW_WRITE_REG_BIT(0xACC02D0, 3, 2, 0x0);       //ABB RCCAL
	HW_WRITE_REG_BIT(0xACC0298, 1, 1, 0x0);       //ABB RCCAL
	HW_WRITE_REG_BIT(0xACC00A4, 13, 9, 0x1F);       //ABB RCCAL

	if(bCf){

			//--------------20M
			//rf config
			//DigGain 12dB
			HW_WRITE_REG_BIT(0xACBD010, 17, 11, (u32)digitalgain);//function
			HW_WRITE_REG_BIT(0xACBD014, 17, 11, (u32)digitalgain);//function
			HW_WRITE_REG_BIT(0xACB8900, 12, 4, (u32)digitalgain_force);//force digital gain
			//PpaGain 1dB
			HW_WRITE_REG_BIT(0xACBD080, 19, 10, (u32)mixergain);//function
			HW_WRITE_REG_BIT(0xACBD084, 19, 10, (u32)mixergain);//function
			HW_WRITE_REG_BIT(0xACB8900, 22, 13, (u32)mixergain);//force mixer gain
			HW_WRITE_REG_BIT(0x0ACC016C, 9, 8, 0x2); //Vcascode(V):1
			HW_WRITE_REG_BIT(0x0ACC015C, 5, 2, Iref_trim);//Iref_trim(uA):60uA
			HW_WRITE_REG_BIT(0xACBD160, 25, 20, 0x14);//TxabbBleedctrl:20 function power table
			HW_WRITE_REG_BIT(0xACBD164, 25, 20, 0x14);//TxabbBleedctrl:20 function power table

		if(ofdm_mode == 0){
			atbm_printk_always("---DSSS---\n");
			HW_WRITE_REG_BIT(0xACB0010, 9, 0, 0x3FE);
			HW_WRITE_REG_BIT(0xACB0014, 9, 0, 0x3F9);
			HW_WRITE_REG_BIT(0xACB0018, 9, 0, 0x3F5);
			HW_WRITE_REG_BIT(0xACB001C, 9, 0, 0x3FC);
			HW_WRITE_REG_BIT(0xACB0020, 9, 0, 0x018);
			HW_WRITE_REG_BIT(0xACB0024, 9, 0, 0x04E);
			HW_WRITE_REG_BIT(0xACB0028, 9, 0, 0x092);
			HW_WRITE_REG_BIT(0xACB002C, 9, 0, 0x0CB);
			HW_WRITE_REG_BIT(0xACB0030, 9, 0, 0x0E2);
		}
		else{
			atbm_printk_always("---OFDM---\n");
            if(0 == bw)
            {//20M BW
                HW_WRITE_REG_BIT(0xACA0104,19,10,0x50);//NtScale_256
                HW_WRITE_REG_BIT(0xACA0110,9,0,0x50);//NtScale_64
                HW_WRITE_REG_BIT(0xACB89A8,9,0,0x3F2);    //params_tx_precomp_coeffs_00
                HW_WRITE_REG_BIT(0xACB89A8,19,10,0x02C);    //params_tx_precomp_coeffs_01
                HW_WRITE_REG_BIT(0xACB89A8,29,20,0x074);  //params_tx_precomp_coeffs_02
                HW_WRITE_REG_BIT(0xACB89AC,9,0,0x0BA);     //params_tx_precomp_coeffs_03
                HW_WRITE_REG_BIT(0xACB89AC,19,10,0x0ED);  //params_tx_precomp_coeffs_04
                HW_WRITE_REG_BIT(0xACB89AC,29,20,0x100);  //params_tx_precomp_coeffs_05
            }

            if(precom == 10)
            {
//SRRC_Cert_OFDM_ShapeFilter_Cronus.txt
    			HW_WRITE_REG_BIT(0xACB0010, 9, 0, 0x003);
    			HW_WRITE_REG_BIT(0xACB0014, 9, 0, 0x005);
    			HW_WRITE_REG_BIT(0xACB0018, 9, 0, 0x3FD);
    			HW_WRITE_REG_BIT(0xACB001C, 9, 0, 0x3E9);
    			HW_WRITE_REG_BIT(0xACB0020, 9, 0, 0x3DC);
    			HW_WRITE_REG_BIT(0xACB0024, 9, 0, 0x3F6);
    			HW_WRITE_REG_BIT(0xACB0028, 9, 0, 0x03E);
    			HW_WRITE_REG_BIT(0xACB002C, 9, 0, 0x093);
    			HW_WRITE_REG_BIT(0xACB0030, 9, 0, 0x0B8);
            }
		}
	}
	else{
		//revert ;The power table is reconfigured in firmware
		HW_WRITE_REG_BIT(0xACB8900,  3,  3, 0x0);//force en
		HW_WRITE_REG_BIT(0xACB8910,  6,  0, 0xb);
		HW_WRITE_REG_BIT(0xACB8910, 13, 10, 0x8);
		HW_WRITE_REG_BIT(0xACC02d0,  3,  2, 0x3);
		HW_WRITE_REG_BIT(0xACC0298,  1,  1, 0x0);
		HW_WRITE_REG_BIT(0xACC00a4, 13,  9, 0xf);
		HW_WRITE_REG_BIT(0xACB8900, 12,  4, 0x40);
		HW_WRITE_REG_BIT(0xACB8900, 22, 13, 0x5);

		HW_WRITE_REG_BIT(0xACC016C,  9,  8, 0x1);
		HW_WRITE_REG_BIT(0xACC015C,  5,  2, 0x6);
		HW_WRITE_REG_BIT(0xACBd160, 25, 20, 0x20);
		HW_WRITE_REG_BIT(0xACBd164, 25, 20, 0x20);

		HW_WRITE_REG_BIT(0xACB0010,  9,  0, 0x0);
		HW_WRITE_REG_BIT(0xACB0014,  9,  0, 0x3);
		HW_WRITE_REG_BIT(0xACB0018,  9,  0, 0x0);
		HW_WRITE_REG_BIT(0xACB001C,  9,  0, 0x3f7);
		HW_WRITE_REG_BIT(0xACB0020,  9,  0, 0x0);
		HW_WRITE_REG_BIT(0xACB0024,  9,  0, 0x3C);
		HW_WRITE_REG_BIT(0xACB0028,  9,  0, 0xb0);
		HW_WRITE_REG_BIT(0xACB002C,  9,  0, 0x12b);
		HW_WRITE_REG_BIT(0xACB0030,  9,  0, 0x160);

        HW_WRITE_REG_BIT(0xACA0104,19,10,0x104);//NtScale_256
        HW_WRITE_REG_BIT(0xACA0110,9,0,0x104);//NtScale_64
        HW_WRITE_REG_BIT(0xACB89A8,9,0,0x3FD);    //params_tx_precomp_coeffs_00
        HW_WRITE_REG_BIT(0xACB89A8,19,10,0x004);    //params_tx_precomp_coeffs_01
        HW_WRITE_REG_BIT(0xACB89A8,29,20,0x008);  //params_tx_precomp_coeffs_02
        HW_WRITE_REG_BIT(0xACB89AC,9,0,0x3EE);     //params_tx_precomp_coeffs_03
        HW_WRITE_REG_BIT(0xACB89AC,19,10,0x3CC);  //params_tx_precomp_coeffs_04
        HW_WRITE_REG_BIT(0xACB89AC,29,20,0x179);  //params_tx_precomp_coeffs_05
	}
}

int atbm_internal_get_start_rx_results(struct atbm_common *hw_priv,u32 *rx_status_success,u32 *rx_status_error,int *rssi)
{
	int ret = 0;
//	u32 ofdm_mpdu[2] = {0,0};
	u32 ofdm_psdu[2] = {0,0};
	u32 dsss_psdu[2] = {0,0};
	u32 rssi_reg = 0;
	s8 rssidB = 0;

	if(ETF_bStartRx == 0){
		atbm_printk_wext("%s:start rx not running\n",__func__);
		ret = -EOPNOTSUPP;
		goto exit;
	}
	/*
		ofdm_mpdu_cnt 		ACd0124 [31:0] U(32,0)
		ofdm_mpdu_err_cnt 	ACd0128 [31:0] U(32,0)
		ofdm_psdu_cnt 		ACd002c [31:0] U(32,0)
		ofdm_psdu_err_cnt 	ACd0024 [31:0] U(32,0)
		dsss_psdu_cnt 		ACd012c [31:0] U(32,0)
		dsss_psdu_err_cnt 	ACd0130 [31:0] U(32,0)
	*/
	//ofdm_mpdu
	/*
	ret = wsm_read_shmem(hw_priv,(u32)RX_STATUS_OFMD_MPDU_ADDR,ofdm_mpdu,sizeof(ofdm_mpdu));

	if(ret != 0){
		ret = -EINVAL;
		goto exit;
	}
	*/
	//ofdm_psdu total
	ret = wsm_read_shmem(hw_priv,(u32)RX_STATUS_OFMD_PSDU_TOTAL_ADDR,&ofdm_psdu[0],sizeof(ofdm_psdu[0]));

	if(ret != 0){
		ret = -EINVAL;
		goto exit;
	}
	//ofdm_psdu error
	ret = wsm_read_shmem(hw_priv,(u32)RX_STATUS_OFMD_PSDU_ERROR_ADDR,&ofdm_psdu[1],sizeof(ofdm_psdu[1]));

	if(ret != 0){
		ret = -EINVAL;
		goto exit;
	}

	//dsss_psdu total
	ret = wsm_read_shmem(hw_priv,(u32)RX_STATUS_DSSS_PSDU_TOTAL_ADDR,&dsss_psdu[0],sizeof(dsss_psdu[0]));

	if(ret != 0){
		ret = -EINVAL;
		goto exit;
	}

	//dsss_psdu error
	ret = wsm_read_shmem(hw_priv,(u32)RX_STATUS_DSSS_PSDU_ERROR_ADDR,&dsss_psdu[1],sizeof(dsss_psdu[1]));

	if(ret != 0){
		ret = -EINVAL;
		goto exit;
	}

	if(g_EtfRxMode == 0)
	{
		*rx_status_success = (ofdm_psdu[0] - ofdm_psdu[1]);
		*rx_status_error = ofdm_psdu[1];
	}
	else if(g_EtfRxMode == 1)
	{
		*rx_status_success = (dsss_psdu[0] - dsss_psdu[1]);
		*rx_status_error = dsss_psdu[1];
	}
	else if(g_EtfRxMode == 2)
	{
		*rx_status_success = (ofdm_psdu[0] - ofdm_psdu[1]) + (dsss_psdu[0] - dsss_psdu[1]);
		*rx_status_error = ofdm_psdu[1]  + dsss_psdu[1];
	}

	if(IS_CRONUS(hw_priv->chip_id))
		rssidB =  HW_READ_REG_BIT(0xAC80CD8,9,2);
	else
	{
		rssi_reg =  HW_READ_REG_BIT(0x0AC80C30, 18, 9);
		rssidB = ((rssi_reg & 0x3ff)/4-256);
	}

	*rssi = rssidB;

exit:
	return ret;
}


void atbm_wlan_get_freq_value(int chan_number, u32 *centrefreq)
{
//	int index = 0;

	if ((chan_number > 0) && (chan_number <= 14))
	{
		*centrefreq = Rf_Channel_Table[chan_number - 1];
	}
	else if ((chan_number > 22) && (chan_number <= 35))
	{
		//*centrefreq = Rf_Special_Channel_Table[chan_number - 23];
	}
	else
	{
		if(chan_number <= 165)
		{//ch36 (5180) ~ ch165 (5825)
			*centrefreq = 5180 + (chan_number-36)*5; //(iChnlID-36)/4*20
		}
	}
}

int atbm_get_packet_length(int mode, int rateIndex, int bw)
{
	int packetLen = 0;
#if 1
	//保证每个包至少16个symbol
	u32 packetLen_DSSS[] = {16,28,80,156};
	u32 packetLen_OFDM_LM[] = {188,284,380,568,756,1136,1512,1700};
	u32 packetLen_OFDM_MM[] = {204,408,616,820,1228,1640,1844,2064};
	u32 packetLen_OFDM_VHT[] = {204,408,616,820,1228,1640,1844,2048,2456};
	u32 packetLen_OFDM_HE[] = {220,440,660,876,1316,1756,1976,2192,2632,2924,3292,3656};
	u32 packetLen_OFDM_MM_40M[] = {424,852,1276,1700,2552,3404,3828,4252};
	u32 packetLen_OFDM_VHT_40M[] = {424,852,1276,1700,2552,3404,3828,4252,5104,5672};
	u32 packetLen_OFDM_HE_40M[] = {440,876,1316,1756,2632,3512,3948,4388,5264,5852,6580,7312};

#else
	u32 packetLen_DSSS[] = {12,24,60,124};
	u32 packetLen_OFDM_LM[] = {52,76,104,156,204,308,408,460};
	u32 packetLen_OFDM_MM[] = {44,88,128,172,256,340,380,424};
	u32 packetLen_OFDM_VHT[] = {40,80,120,156,236,312,392,392,468};
	u32 packetLen_OFDM_HE[] = {28,60,88,120,180,240,268,300,360,400,452,500};
	u32 packetLen_OFDM_MM_40M[] = {84,176,256,340,508,676,760,848};
	u32 packetLen_OFDM_VHT_40M[] = {84,164,244,324,488,648,728,812,972,1080};
	u32 packetLen_OFDM_HE_40M[] = {60,120,180,240,360,480,540,600,720,800,904,1004};
#endif
	switch(mode){
	case 0://DSSS
		packetLen = packetLen_DSSS[rateIndex];
		break;
	case 1://LM
		packetLen = packetLen_OFDM_LM[rateIndex];
		break;
	case 2://MM
		if(bw)
			packetLen = packetLen_OFDM_MM_40M[rateIndex];
		else
			packetLen = packetLen_OFDM_MM[rateIndex];
		break;
	case 4://VHT
		if(bw)
			packetLen = packetLen_OFDM_VHT_40M[rateIndex];
		else
			packetLen = packetLen_OFDM_VHT[rateIndex];
		break;
	case 3://HE
	case 5://HE
		if(bw)
			packetLen = packetLen_OFDM_HE_40M[rateIndex];
		else
			packetLen = packetLen_OFDM_HE[rateIndex];
		break;
	default:
		packetLen = 40;
		break;
	}
	//atbm_printk_always("mode=%d, bw=%d, rateIndex=%d, packetLen=%d\n", mode, bw, rateIndex, packetLen);
	return packetLen;
}

int atbm_get_packet_interval_us(int mode, int rateIndex, int bw) {
	int packet_interval_us = 0;

	u32 interval_us_DSSS[] = {1152,1008,1047,1021};
	u32 interval_us_OFDM_LM[] = {2256,2272,2280,2272,2268,2272,2268,2266};
	u32 interval_us_OFDM_MM[] = {2259,2176,2274,2270,2267,2270,2269,2286};
	u32 interval_us_OFDM_VHT[] = {2259,2259,2274,2270,2267,2270,2269,2268,2267};
	u32 interval_us_OFDM_HE[] = {2397,2389,2386,2377,2378,2379,2379,2376,2377,2376,2377,2376};
	u32 interval_us_OFDM_MM_40M[] = {2348,2272,2355,2353,2355,2356,2355,2354};
	u32 interval_us_OFDM_VHT_40M[] = {2261,2272,2268,2266,2268,2269,2277,2267,2268,2268};
	u32 interval_us_OFDM_HE_40M[] = {2389,2377,2378,2379,2377,2378,2376,2377,2376,2377,2376,2376};

	switch(mode){
	case 0://DSSS
		packet_interval_us = interval_us_DSSS[rateIndex];
		break;
	case 1://LM
		packet_interval_us = interval_us_OFDM_LM[rateIndex];
		break;
	case 2://MM
		if(bw)
			packet_interval_us = interval_us_OFDM_MM_40M[rateIndex];
		else
			packet_interval_us = interval_us_OFDM_MM[rateIndex];
		break;
	case 4://VHT
		if(bw)
			packet_interval_us = interval_us_OFDM_VHT_40M[rateIndex];
		else
			packet_interval_us = interval_us_OFDM_VHT[rateIndex];
		break;
	case 3://HE
	case 5://HE
		if(bw)
			packet_interval_us = interval_us_OFDM_HE_40M[rateIndex];
		else
			packet_interval_us = interval_us_OFDM_HE[rateIndex];
		break;
	default:
		packet_interval_us = 620;
		break;
	}
	//atbm_printk_always("mode=%d, bw=%d, rateIndex=%d, packet_interval_us=%d\n", mode, bw, rateIndex, packet_interval_us);
	return packet_interval_us;
}

/*
from caiwei:
表中是不同模式下mcs7/8/9筛选到的种子，其他模式及mcs使用默认种子0x6c(108)

表中为10进制数
模式			20M		40M
Ax mcs7			41		108
Ax mcs8			120		108
Ax mcs9			120		117
11n mcs7		7		108
Ac mcs7			108		108
Ac Mcs8			45		21
Ac Mcs9			-		108
*/
/*
	@bw:1:40M;else 20M
	@rateIndex:[0,41]
*/
void ETFTxConfigSetScrambleSeed(struct atbm_common *hw_priv, int bw, int mode, int rateIndex, bool bRevert)
{
	u32 scramble = 0x6C;//默认扰码种子

	if(IS_CRONUS(hw_priv->chip_id))
		return;


	if(bRevert)
	{
		//停止发包后应该恢复到默认扰码种子
		HW_WRITE_REG_BIT(0x0ACD010C, 6, 0, scramble);
	}
	else
	{
		//Oceanus/Cronuslite 不同速率和带宽使用指定的扰码种子进行发包
		if(bw == 1)
		{
			if((mode == 3) && (rateIndex == 9))
				scramble = 0x75;
			else if((mode == 4) && (rateIndex == 8))
				scramble = 0x15;
		}
		else
		{
			if((mode == 2) && (rateIndex == 7))
				scramble = 0x7;
			else if((mode == 3) && (rateIndex == 7))
				scramble = 0x29;
			else if((mode == 3) && ((rateIndex == 8) || (rateIndex == 9)))
				scramble = 0x78;
			else if((mode == 4) && (rateIndex == 8))
				scramble = 0x23;
			else if((mode == 3) && (rateIndex == 11))
				scramble = 0x69;
		}
		HW_WRITE_REG_BIT(0x0ACD010C, 6, 0, scramble);
	}

}


int atbm_internal_start_tx(struct atbm_common *hw_priv,start_tx_param_t *tx_param)
{
	int i = 0;
	int channel = 0;
	int rateIdx = 0;
	int rateMin = 0;
	int rateMax = 0;
	int mode = 0;//0
	int bw = 0;
	int chOff = 0;
	int ldpc = 0;
	int packetLen = 0;
	int precom = 0;
	//int len = 0;
	int ret = 0;
	int etf_v2 = 0;
	int pm_prepared = 0;
	struct atbm_vif *vif;
	char *threshold_param = NULL;
//	u16 ChannelType = 0;
	u8 is_5g_flag = 0;
	u8 ch_id_mod8 = 0xff;
	int flag20UL = 0;
	int dutyCycle_x[10] = {1,2,4,6,9,13,20,36,81,890};

	ETF_HE_TX_CONFIG_REQ  EtfConfig;


	if(ETF_bStartTx || ETF_bStartRx){

		if(ETF_bStartTx){
			atbm_internal_stop_tx(hw_priv);
			msleep(500);
		}else{
			atbm_printk_err("Error! already start_tx, please stop_rx first!\n");
			return 0;
		}

	}

	if(tx_param == NULL){
		atbm_printk_err("atbm_internal_start_tx : tx_param is NULL \n");
		return -EINVAL;
	}
	/*
	*parase channel
	*/
	channel = tx_param->channel;
	if((channel < 0) || (channel > 165)){
		atbm_printk_err("atbm_internal_start_tx : channel[%d] err\n",channel);
		return -EINVAL;
	}

	if ((channel >= 36) &&  (channel <= 165))//  36 is 5180M
		is_5g_flag = 1;
	else
		is_5g_flag = 0;

	/*
	*parase mode
	*/
	mode = tx_param->mode;
	if((mode < 0) || (mode > 5)){
		atbm_printk_err("atbm_internal_start_tx : mode[%d] err\n",mode);
		return -EINVAL;
	}
	/*
	*parase rateIdx
	*/
	rateIdx = tx_param->rate_id;
	switch(mode){
		case 0://DSSS
			rateMin = 0;
			rateMax = 3;
			break;
		case 1://LM
		case 2://MM
			rateMin = 0;
			rateMax = 7;
			break;
		case 3://HE-SU
			rateMin = 0;
			rateMax = 11;
			break;
		case 4://VHT
			rateMin = 0;
			rateMax = (tx_param->bw)?9:8;//20M:mcs0~mcs8;40M:mcs0~mcs9
			break;
		case 5://HE-ER_SU
			rateMin = 0;
			rateMax = 2;//only support mcs0~mcs2
			break;
		default:
			break;
	};
	if((rateIdx < rateMin) || (rateIdx > rateMax)){
		atbm_printk_err("atbm_internal_start_tx : rateIdx[%d] err,rateMin[%d],rateMax[%d]\n",rateIdx,rateMin,rateMax);
		return -EINVAL;
	}
	/*
	*parase bw,0:20M,1:40M;
	*/
	bw = tx_param->bw;
/*
	if((bw == 1) && (tx_param->precom == 0) &&
		(hw_priv->chip_version == CRONUS_NO_HT40 || hw_priv->chip_version == CRONUS_NO_HT40_LDPC)){
		atbm_printk_err("atbm_internal_start_tx : CHIP NOT SUPPORT HT40\n");
		return -EINVAL;
	}
*/
	if((bw < 0) || (bw > 1)){
		atbm_printk_err("atbm_internal_start_tx : bw[%d] err\n",bw);
		return -EINVAL;
	}

	//HE_ER_SU only support 20M
	if((mode == 5) && (bw == 1)){
		atbm_printk_err("atbm_internal_start_tx : bw[%d] mode[%d]err,HE_ER_SU only support 20M\n",bw,mode);
		return -EINVAL;
	}

	/*
	*parase chOff,0:ZERO
	*/
	chOff = tx_param->chOff;
	if((bw == 1) && (chOff != 0)){
		atbm_printk_err("atbm_internal_start_tx : chOff[%d] err\n",chOff);
		return -EINVAL;
	}

	/*
	*parase LDPC,0:BBC;1:LDPC
	*/
	ldpc = tx_param->ldpc;
/*
	if(ldpc == 1 && hw_priv->chip_version == CRONUS_NO_HT40_LDPC){
		atbm_printk_err("atbm_internal_start_tx : CHIP NOT SUPPORT LDPC\n");
		return -EINVAL;
	}
*/
	if((ldpc < 0) || (ldpc > 1)){
		atbm_printk_err("atbm_internal_start_tx : ldpc[%d] err\n",ldpc);
		return -EINVAL;
	}

	//HE 40M must use LDPC
	if((mode == 3) && (bw) && (ldpc == 0)){
		atbm_printk_err("atbm_internal_start_tx : ldpc[%d],bw[%d],mode[%d] err,HE 40M must use LDPC\n",ldpc,bw,mode);
		return -EINVAL;
	}

	/*
	*get packetLen
	*/
	packetLen = atbm_get_packet_length(mode, rateIdx, bw);
	if((packetLen < 0)){
		atbm_printk_err("atbm_internal_start_tx : packetLen[%d] err\n",packetLen);
		return -EINVAL;
	}

	/*
	*parase precom;only channel1 20M used
	*/
	precom = tx_param->precom;
	if((precom < 0) || (precom > 10)){
		atbm_printk_err("atbm_internal_start_tx : precom[%d] err\n",precom);
		return -EINVAL;
	}

	//if((channel != 1) || (bw != 0))
		//precom = 0;

	threshold_param = tx_param->threshold_param;

	ret = atbm_etf_test_pm_prepare(hw_priv, ATBM_ETF_TEST_PM_CMD_START_TX);
	if (ret) {
		goto exit_pm;
	}
	pm_prepared = 1;


	/**********************************************************************
	if etf_v2 =1 ,PRODUCT TEST with "golden WIFI". used scan send probe req
		: len == 99999 is PRODUCT TEST result need write efuse
		: len == 99998 is PRODUCT TEST result not write efuse
	else etf_v2 =0, RF test used phy TX
	**********************************************************************/
	if(packetLen == 99999){
		ucWriteEfuseFlag = 1;
		etf_v2 = 1;
		hw_priv->etf_len = 1000;
	}
	else if(packetLen == 99998)
	{
		ucWriteEfuseFlag = 0;
		etf_v2 = 1;
		hw_priv->etf_len = 1000;
	}
	else if(packetLen == 0){
	//Prevent USB from being unplugged suddenly in product testing
	//11b 100% duty cycle
		packetLen = 1024;
	}

	/**********************************************************************
	if etf_v2 =1 ,PRODUCT TEST with "golden WIFI". used scan send probe req
	else etf_v2 =0, RF test used phy TX
	**********************************************************************/
	if(etf_v2)
	{
		//etf_v2 will auto stop not need call atbm_ioctl_stop_tx
		hw_priv->etf_channel = channel;
		hw_priv->etf_channel_type = NL80211_CHAN_HT20;
		hw_priv->etf_rate = WSM_TRANSMIT_RATE_HT_65;
		hw_priv->etf_greedfiled = 0;

		atbm_for_each_vif(hw_priv,vif,i){
			if((vif != NULL)){
				atbm_printk_wext("Product Test\n");
				down(&hw_priv->scan.lock);
				mutex_lock(&hw_priv->conf_mutex);

				atbm_test_rx_cnt = 0;
				txevm_total = 0;
				hw_priv->bStartTx = 1;
				hw_priv->bStartTxWantCancel = 1;
				hw_priv->etf_test_v2 =1;
				atbm_etf_PT_test_config(threshold_param);
				if(chipversion == 0x49)
					atbm_get_chip_crystal_type(hw_priv);

				if(wsm_start_tx_v2(hw_priv, vif->vif) != 0)
				{
					up(&hw_priv->scan.lock);
					atbm_printk_err("%s:%d,wsm_start_tx_v2 error\n", __func__, __LINE__);
				}

				mutex_unlock(&hw_priv->conf_mutex);
				break;
			}
		}
	}
	else {
		atbm_printk_always("**ETF_PHY_Start_Tx***\n");

		atbm_ETF_PHY_TxRxParamInit(&EtfConfig);

		atbm_etf_tx_rx_param_config(&EtfConfig.TxConfig, channel, mode, rateIdx, bw, chOff, ldpc);

		//FCC USED
		if(((mode == ATBM_WIFI_OFDM_MD_MM) || (mode == ATBM_WIFI_OFDM_MD_LM)) && ((precom == 6) || (precom == 7)) && (rateIdx == 0))
			g_SrrcOfdm_6M_mcs0 = 1;
		else
			g_SrrcOfdm_6M_mcs0 = 0;

		EtfConfig.TxConfig.PSDULen = packetLen;
		EtfConfig.TxConfig.precompensation = precom;
		if((precom) && (g_DutyCycle == 1))
		{
			EtfConfig.TxConfig.PSDULen = 1024;//(packetLen<1024)?1024:packetLen;
			if(EtfConfig.TxConfig.WiFiMode == ATBM_WIFI_MODE_DSSS)
				EtfConfig.TxConfig.PacketInterval = 3;//intervale must >= 3
			else
				EtfConfig.TxConfig.PacketInterval = 6;//srrc/fcc 100% DUTY CYCLE
		}
		else{
			/* 修复：iwpriv 的 duty_ratio 设置命令(atbm_ioctl_set_duty_ratio)允许
			 * g_DutyCycle==0（表示0%），导致下面 dutyCycle_x[g_DutyCycle-1] 变成
			 * dutyCycle_x[-1] 数组越界读；这里做范围保护，非法值按1(10%)处理 */
			int duty_idx = (g_DutyCycle >= 1 && g_DutyCycle <= 10) ? (g_DutyCycle - 1) : 0;
			EtfConfig.TxConfig.PacketInterval = atbm_get_packet_interval_us(mode, rateIdx, bw)/dutyCycle_x[duty_idx];
			if(g_DutyCycle == 10){
				if(EtfConfig.TxConfig.WiFiMode == ATBM_WIFI_MODE_DSSS)
					EtfConfig.TxConfig.PacketInterval = 3;//intervale must >= 3
				else
					EtfConfig.TxConfig.PacketInterval = 1;//srrc/fcc 100% DUTY CYCLE
			}
		}

		//atbm_printk_always("===PSDULen=%d,PacketInterval=%d\n", EtfConfig.TxConfig.PSDULen, EtfConfig.TxConfig.PacketInterval);
		hw_priv->etf_channel = channel;
		g_SrrcOfdmChannel = channel;
		g_Channel = channel;
		if(bw == 1)
		{
			//hw_priv->etf_channel = channel + 2;
			hw_priv->etf_channel_type = NL80211_CHAN_HT40MINUS;
		}
		else
		{
			//lmac:0:zero;1:invalid;2:10U;3:10L
			//hamc:0:zero;1:10U;2:10L
			hw_priv->etf_channel_type = chOff?(chOff+1):(chOff);
		}

		if(IS_OCEANUS((hw_priv->chip_id)) &&
			(is_5g_flag) && ((bw == 0)))
		{
			/*
				11g:6M/9M/12M/18M/24M，11n/ax/ac MCS0~MCS3 使用20M
				其他速率使用20UL
			*/
/*
				11g:6M/9M/12M/18M，11n/ax/ac MCS0~MCS2 使用20M
				其他速率使用20UL
			*/
#if (OCEANUS_5G_ALL_RATE_USE_20UL ==  0)
			if(((mode == 1) && (rateIdx > 4)) || ((mode >= 2) && (rateIdx > 3)))
#endif
			{
				EtfConfig.TxConfig.BssBw = 1;
				ch_id_mod8 = (channel & 0x7);
				if((ch_id_mod8 == 4) || (ch_id_mod8 == 5))
				{
					EtfConfig.TxConfig.PrimaryIndex = 0;//ACB8900 [2:1]
					hw_priv->etf_channel_type = 3;
				}
				else
				{
					EtfConfig.TxConfig.PrimaryIndex = 1;//ACB8900 [2:1]
					hw_priv->etf_channel_type = 2;
				}
				flag20UL = 1;
				atbm_for_each_vif(hw_priv,vif,i){
					if((vif != NULL)){
						mutex_lock(&hw_priv->conf_mutex);
						WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_TX_TXBW20M_USE_20UL,&flag20UL, sizeof(flag20UL), vif->if_id));
						mutex_unlock(&hw_priv->conf_mutex);
						break;
					}
				}
			}
		}

		atbm_for_each_vif(hw_priv,vif,i){
			if((vif != NULL)){
				struct atbm_pure_phy_param phy_param;
				//down(&hw_priv->scan.lock);
				mutex_lock(&hw_priv->conf_mutex);
				memset(&phy_param, 0, sizeof(phy_param));
				phy_param.test_dir = ATBM_PURE_PHY_DIR_TX;
				phy_param.singletone = 0;
				phy_param.mode = mode;
				phy_param.rate_id = rateIdx;
				phy_param.bw = bw;
				ret = wsm_set_pure_phy_param(hw_priv, &phy_param, vif->if_id);
				if (ret) {
					atbm_printk_err("wsm_set_pure_phy_param err,ret:%d\n", ret);
				}
				if(precom < 9)
				{
					//1: lmac config rfpll reg 0x0acc0288 and reduce 1dB
					//5: lmac config DSSS digital gain=1.5dB && ppagain=4dB
					//8: lmac config DSSS digital gain=9dB && ppagain=2.5dB
					if((precom == 1) ||(precom == 2))
						WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_SET_PRE_COMPENSATION,&precom, sizeof(precom), vif->if_id));
				}
				ret = atbm_set_channel(hw_priv, BIT(WSM_SET_CHANTYPE_FLAGS__ETF_TEST_START));//set channel and start TPC
				if(ret != 0)
				{
					//up(&hw_priv->scan.lock);
					atbm_printk_err("atbm_set_channel err,ret:%d\n", ret);
					//goto exit;
				}
				mutex_unlock(&hw_priv->conf_mutex);
				break;
			}
		}

		if((precom >= 3)&&(precom <= 10))//FCC/CE/SRRC
		{
			if(vif != NULL)
				WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_SET_PRE_COMPENSATION,&precom, sizeof(precom), vif->if_id));
		}

		mutex_lock(&hw_priv->conf_mutex);
		ETF_bStartTx = 1;
		mutex_unlock(&hw_priv->conf_mutex);
		atbm_wlan_get_freq_value(EtfConfig.TxConfig.ChannelNum, &EtfConfig.TxConfig.FreqMHz);
		//atbm_ETF_TxConfigShow(&EtfConfig.TxConfig);

		ETFTxConfigSetScrambleSeed(hw_priv, bw, mode, rateIdx, false);

		atbm_ETF_PHY_Start_Tx_Step1(&EtfConfig);
		atbm_ETF_PHY_Start_Tx_Step2(&EtfConfig);
		if((precom >= 3) && (precom <= 10)){
			g_CertSRRCFlag = 1;//OFDM 10dBm
			//5是power表索引，因为只是从ofdm开始计算，所以这个5等价GUI的13
			atbm_ETF_OceanusChip_PHY_RF_TX_Force_Set(5, true);
			atbm_CertifiRegConfig_SRRC(true, mode, precom, bw);
		}

		WiFiMode = EtfConfig.TxConfig.WiFiMode;
		OFDMMode = EtfConfig.TxConfig.OFDMMode;
		ChBW = EtfConfig.TxConfig.BW;
		RateIndex = EtfConfig.TxConfig.Rate;
	}

	if (ETF_bStartTx) {
		ret = atbm_etf_test_pm_hold_session(hw_priv, ATBM_ETF_TEST_PM_TX);
		if (ret)
			goto exit_pm;
	} else {
		atbm_etf_test_pm_relax(hw_priv, 0);
	}
	return 0;
exit_pm:
	if (ret && pm_prepared)
		atbm_etf_test_pm_abort_cleanup(hw_priv, ATBM_ETF_TEST_PM_CMD_START_TX, ret);
	return ret;
}

void clear_mode_and_bw_delta_lut(void)
{
	memset(MCS_LUT_20M_delta_mode, 0, sizeof(MCS_LUT_20M_delta_mode));
	memset(MCS_LUT_20M_delta_bw, 0, sizeof(MCS_LUT_20M_delta_bw));
	memset(MCS_LUT_40M_delta_mode, 0, sizeof(MCS_LUT_40M_delta_mode));
	memset(MCS_LUT_40M_delta_bw, 0, sizeof(MCS_LUT_40M_delta_bw));

	memset(MCS_LUT_20M_delta_mode_NEW, 0, sizeof(MCS_LUT_20M_delta_mode_NEW));
	memset(MCS_LUT_20M_delta_bw_NEW, 0, sizeof(MCS_LUT_20M_delta_bw_NEW));
	memset(MCS_LUT_40M_delta_mode_NEW, 0, sizeof(MCS_LUT_40M_delta_mode_NEW));
	memset(MCS_LUT_40M_delta_bw_NEW, 0, sizeof(MCS_LUT_40M_delta_bw_NEW));
}

int atbm_internal_stop_tx(struct atbm_common *hw_priv)
{
	struct atbm_vif *vif;
	int i = 0,ret = 0;
	int pm_mode = ATBM_ETF_TEST_PM_TX;


	if(0 == ETF_bStartTx){
		atbm_printk_err("please start start_tx first,then stop_tx\n");
		return -EINVAL;
	}

	ret = atbm_etf_test_pm_prepare(hw_priv, ATBM_ETF_TEST_PM_CMD_STOP_TX);
	if (ret)
		return ret;

	//clear mode and bw delta lut, avoid affecting the next test
	clear_mode_and_bw_delta_lut();

	hw_priv->etf_channel = 7;
	hw_priv->etf_channel_type = 0;

	atbm_for_each_vif(hw_priv,vif,i){
			if((vif != NULL)){
				mutex_lock(&hw_priv->conf_mutex);
				ret = atbm_set_channel(hw_priv, 0);//set channel and start TPC
				if(ret != 0)
				{
					atbm_printk_err("atbm_set_channel err,ret:%d\n", ret);
				}
				mutex_unlock(&hw_priv->conf_mutex);
				break;
			}
		}
	//g_PacketInterval = 16;//default 16us

	ETFTxConfigSetScrambleSeed(hw_priv, 0, 0, 0, true);

	if(ETF_bStartTx == 1)
	{
		atbm_ETF_PHY_Stop_Tx(NULL);
		atbm_printk_err("stop_tx\n");

		if(g_CertSRRCFlag >= 1)//revert SRRC config
			atbm_CertifiRegConfig_SRRC(false, 0, 0, 0);
		g_CertSRRCFlag = 0;
	}
   	else if(ETF_bStartTx == 2)
	{
		pm_mode = ATBM_ETF_TEST_PM_TONE;
		atbm_ETF_SingleToneDisable();
		atbm_printk_err("stop singletone\n");
	}

	mutex_lock(&hw_priv->conf_mutex);
	ETF_bStartTx = 0;
	mutex_unlock(&hw_priv->conf_mutex);

	atbm_etf_test_pm_release_session(hw_priv, pm_mode);

	return ret;
}

int atbm_internal_start_rx(struct atbm_common *hw_priv,start_rx_param_t *rx_param)
{
	int i = 0;
	int ret = 0;
	int bw = 0;
	int chOff = 0;
	int channel = 0;
	int mode = 0;
	int pm_prepared = 0;
	u8 ucDbgPrintOpenFlag = 1;
	int precom = 0;
	struct atbm_vif *vif;
	ETF_HE_RX_CONFIG_REQ  EtfConfig;


	if(ETF_bStartTx || ETF_bStartRx){
		if(ETF_bStartRx){
			atbm_internal_stop_rx(hw_priv,NULL);
			msleep(500);
		}else{
			atbm_printk_err("Error! already start_rx, please stop_tx first!\n");
			return 0;
		}
	}
	/*
	*parase channel
	*/
	channel = rx_param->channel;
	if((channel < 0) || (channel > 165)){
		atbm_printk_err("atbm_internal_start_rx : channel[%d] err ! \n",channel);
		return -EINVAL;
	}
	/*
	*parase bw:0:20M;1:40M;2:RU242;3:RU106;
	*/
	bw = rx_param->bw;
	if(bw == 1 &&
		(hw_priv->chip_version == CRONUS_NO_HT40 || hw_priv->chip_version == CRONUS_NO_HT40_LDPC)){
		atbm_printk_err("atbm_internal_start_tx : CHIP NOT SUPPORT HT40\n");
		return -EINVAL;
	}

	if((bw < 0) || (bw > 1)){
		atbm_printk_err("atbm_internal_start_rx : bw[%d] err ! \n",bw);
		return -EINVAL;
	}
	/*
	*parase chOff:0:zero;1:10U;2:10L;
	*/
	chOff = rx_param->chOff;
	if((chOff < 0) || (chOff > 2)){
		atbm_printk_err("atbm_internal_start_rx : chOff[%d] err ! \n",chOff);
		return -EINVAL;
	}

	/*
	*parase mode:0:ofdm;1:dsss
	*/
	mode= rx_param->mode;
	g_EtfRxMode = rx_param->mode;
	if((mode < 0) || (mode > 2)){
		atbm_printk_err("atbm_internal_start_rx : mode[%d] err ! \n",mode);
		return -EINVAL;
	}

	precom = rx_param->precom;

	if((bw == 0) && (chOff != 0))
	{
		atbm_printk_err("Invalid chOffset!chOff[0]\n");
		return -EINVAL;
	}

	if((bw == 1) && (chOff == 0))
	{
		atbm_printk_err("Invalid chOffset!chOff[1,2]\n");
		return -EINVAL;
	}

	ret = atbm_etf_test_pm_prepare(hw_priv, ATBM_ETF_TEST_PM_CMD_START_RX);
	if (ret)
		goto exit_pm;
	pm_prepared = 1;




	//open lmac print
	atbm_for_each_vif(hw_priv,vif,i){
		if (vif != NULL)
		{
			WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_DBG_PRINT_TO_HOST,
				&ucDbgPrintOpenFlag, sizeof(ucDbgPrintOpenFlag), vif->if_id));
			break;
		}
	}

	//bw: 0:20M;1:40M_10U;2:40M_10L
	hw_priv->etf_channel = channel;
	//lmac:0:zero;1:invalid;2:10U;3:10L
	//hamc:0:zero;1:10U;2:10L
	hw_priv->etf_channel_type = chOff?(chOff+1):(chOff);

	hw_priv->etf_channel_type |= (0xa << 16);//use rx flag start rx status timer in lmac
	if(mode == 0)
		hw_priv->etf_channel_type |= (0xb << 24);//use rx flag start rx counter
	else if(mode == 1)
		hw_priv->etf_channel_type |= (0xc << 24);//use rx flag start rx counter
	atbm_for_each_vif(hw_priv,vif,i){
			if((vif != NULL)){
				struct atbm_pure_phy_param phy_param;
				//down(&hw_priv->scan.lock);
				mutex_lock(&hw_priv->conf_mutex);
				memset(&phy_param, 0, sizeof(phy_param));
				phy_param.test_dir = ATBM_PURE_PHY_DIR_RX;
				phy_param.singletone = 0;
				phy_param.mode = mode;
				phy_param.rate_id = 0;
				phy_param.bw = bw;
				ret = wsm_set_pure_phy_param(hw_priv, &phy_param, vif->if_id);
				if (ret) {
					atbm_printk_err("wsm_set_pure_phy_param err,ret:%d\n", ret);
				}

				if (IS_DEMETER(hw_priv->chip_id))
					WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_SET_PRE_COMPENSATION,&precom, sizeof(precom), vif->if_id));

				ret = atbm_set_channel(hw_priv, BIT(WSM_SET_CHANTYPE_FLAGS__ETF_TEST_START));//set channel and start TPC
				if(ret != 0)
				{
					//up(&hw_priv->scan.lock);
					atbm_printk_err("atbm_set_channel err,ret:%d\n", ret);
					//goto exit;
				}
				mutex_unlock(&hw_priv->conf_mutex);
				break;
			}
		}

	ETF_bStartRx = 1;

	atbm_ETF_PHY_TxRxParamInit((ETF_HE_TX_CONFIG_REQ*)&EtfConfig);
	EtfConfig.RxConfig.ChannelNum = channel;
	EtfConfig.RxConfig.BW = bw;
	EtfConfig.RxConfig.BssBw = bw;
	EtfConfig.RxConfig.ChOffset = chOff;
	//20M PrimaryIndex=0;40M 10U PrimaryIndex=1;40M 10L PrimaryInde=0
	EtfConfig.RxConfig.PrimaryIndex = (chOff==1)?1:0;
	atbm_wlan_get_freq_value(EtfConfig.RxConfig.ChannelNum, &EtfConfig.RxConfig.FreqMHz);

	atbm_ETF_PHY_Start_Rx(&EtfConfig);

	ret = atbm_etf_test_pm_hold_session(hw_priv, ATBM_ETF_TEST_PM_RX);
	if (ret)
		goto exit_pm;

	return ret;
exit_pm:
	if (ret && pm_prepared)
		atbm_etf_test_pm_abort_cleanup(hw_priv, ATBM_ETF_TEST_PM_CMD_START_RX, ret);
	return ret;
}

int atbm_internal_stop_rx(struct atbm_common *hw_priv,get_result_rx_data *rx_data)
{
	int i = 0;
	int ret = 0;
	u8 ucDbgPrintOpenFlag = 0;
	struct atbm_vif *vif;

	if((0 == ETF_bStartRx)){
		atbm_printk_err("please start start_rx first,then stop_rx\n");
		return -EINVAL;
	}

	ret = atbm_etf_test_pm_prepare(hw_priv, ATBM_ETF_TEST_PM_CMD_STOP_RX);
	if (ret)
		return ret;

	//close lmac print
	atbm_for_each_vif(hw_priv,vif,i){
		if (vif != NULL)
		{
			WARN_ON(wsm_write_mib(hw_priv, WSM_MIB_ID_DBG_PRINT_TO_HOST,
				&ucDbgPrintOpenFlag, sizeof(ucDbgPrintOpenFlag), vif->if_id));
			break;
		}
	}

	//for lmac HW_RF_5G_20M_IMPROV_MODE=1
	hw_priv->etf_channel_type = 0;
	atbm_for_each_vif(hw_priv,vif,i){
			if((vif != NULL)){
				//down(&hw_priv->scan.lock);
				mutex_lock(&hw_priv->conf_mutex);
				ret = atbm_set_channel(hw_priv, 0);//clear lmac etf flag and cancel rx status timer
				if(ret != 0)
				{
					//up(&hw_priv->scan.lock);
					atbm_printk_err("atbm_set_channel err,ret:%d\n", ret);
					//goto exit;
				}
				mutex_unlock(&hw_priv->conf_mutex);
				break;
			}
		}

	ETF_bStartRx = 0;


	{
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
		if(rx_data){
			rx_data->rxError = rxError;
			rx_data->rxSuccess = rxSuccess;
		}
		atbm_printk_always("rxSuc:%d,Err:%d\n", rxSuccess,  rxError);
	}

	atbm_ETF_RxResetCount();//clear rx statstics
	atbm_ETF_PHY_Stop_Rx(NULL);

	atbm_etf_test_pm_release_session(hw_priv, ATBM_ETF_TEST_PM_RX);

	return ret;
}

void atbm_etf_set_deltagain(struct efuse_headr efuse)
{
	int i=0;
	u8 efuse_deltagain = 0;
	int delta_gain = 0;
	u32 regValue = 0;
	int default_digitalgain_index = 0;
	u32 ChipId = 0;

	ChipId = HW_READ_REG_BIT(0x0ACC017C, 31, 0);

	if(g_CertSRRCFlag){
		//SRRC certification
		for(i=0;i<sizeof(force_digital_gain_table)/sizeof(force_digital_gain_table[0]);i++)
			if(g_SrrcOfdmDigGainForceVal == force_digital_gain_table[i]){
				default_digitalgain_index = i;
				break;
			}

		if(g_SrrcOfdmChannel < 5)
			efuse_deltagain = efuse.delta_gain1;
		else if(g_SrrcOfdmChannel < 10)
			efuse_deltagain = efuse.delta_gain2;
		else
			efuse_deltagain = efuse.delta_gain3;
		if(IS_OCEANUS((ChipId))||(IS_OCEANUS_LITE(ChipId)))
		{
			delta_gain = efuse_deltagain==32?0:efuse_deltagain;
			delta_gain = _6bitTo32bit(delta_gain);
		}
		else
		{
			delta_gain = efuse_deltagain==16?0:efuse_deltagain;
			delta_gain = _5bitTo32bit(delta_gain);
		}
		default_digitalgain_index += delta_gain;

		regValue = force_digital_gain_table[default_digitalgain_index];

		atbm_printk_always("%d==regValue:0x%x\n", default_digitalgain_index, regValue);
		//HW_WRITE_REG_BIT(0xACB8900, 12, 4, regValue);//force digital gain
	}
	else{
		if(IS_CRONUS(atbm_hw_priv_chip_id()))
			atbm_cronus_set_reg_deltagain(&efuse);
		else
			atbm_set_reg_deltagain(&efuse);
	}
}

void atbm_cronus_set_reg_deltagain(struct efuse_headr *efuse)
{
	int delta_gain = 0;
	if(efuse == NULL){
		atbm_printk_err("get_reg_deltagain : param is NULL");
		return;
	}

	delta_gain = efuse->delta_gain1==16?0:efuse->delta_gain1;
	delta_gain = _5bitTo32bit(delta_gain);
	HW_WRITE_REG_BIT(0xACB8B28, 6, 0, delta_gain);
	delta_gain = efuse->delta_gain2==16?0:efuse->delta_gain2;
	delta_gain = _5bitTo32bit(delta_gain);
	HW_WRITE_REG_BIT(0xACB8B28, 13, 7, delta_gain);
	delta_gain = efuse->delta_gain3==16?0:efuse->delta_gain3;
	delta_gain = _5bitTo32bit(delta_gain);
	HW_WRITE_REG_BIT(0xACB8B28, 20, 14, delta_gain);
}


void atbm_set_reg_deltagain(struct efuse_headr *efuse)
{
	int delta_gain = 0;
	u32 ChipId = 0;

	if(efuse == NULL){
		atbm_printk_err("atbm_get_reg_deltagain : param is NULL");
		return;
	}

	if(IS_DEMETER(atbm_hw_priv_chip_id()))
	{
		atbm_printk_err("atbm_set_reg_deltagain : not support this function in demeter");
		return;
	}

	if ((g_Channel >= 0) && (g_Channel <= 4))
	{
		delta_gain = efuse->delta_gain1;
	}else if ((g_Channel >= 5) && (g_Channel <= 9))
	{
		delta_gain = efuse->delta_gain2;
	}else if ((g_Channel >= 10) && (g_Channel <= 14))
	{
		delta_gain = efuse->delta_gain3;
	}else if((g_Channel >= 36) && (g_Channel <= 40))
	{
		delta_gain = efuse->delta_gain1_5g;
	}else if((g_Channel >= 44) && (g_Channel <= 52))
	{
		delta_gain = efuse->delta_gain2_5g;
	}else if((g_Channel >= 56) && (g_Channel <= 64))
	{
		delta_gain = efuse->delta_gain3_5g;
	}else if((g_Channel >= 100) && (g_Channel <= 104))
	{
		delta_gain = efuse->delta_gain4_5g;
	}else if((g_Channel >= 108) && (g_Channel <= 116))
	{
		delta_gain = efuse->delta_gain5_5g;
	}else if((g_Channel >= 120) && (g_Channel <= 128))
	{
		delta_gain = efuse->delta_gain6_5g;
	}else if((g_Channel >= 132) && (g_Channel <= 140))
	{
		delta_gain = efuse->delta_gain7_5g;
	}else if((g_Channel >= 144) && (g_Channel <= 149))
	{
		delta_gain = efuse->delta_gain8_5g;
	}else if((g_Channel >= 153) && (g_Channel <= 157))
	{
		delta_gain = efuse->delta_gain9_5g;
	}else if((g_Channel >= 161) && (g_Channel <= 165))
	{
		delta_gain = efuse->delta_gain10_5g;
	}

	ChipId = HW_READ_REG_BIT(0x0ACC017C, 31, 0);

	if(IS_OCEANUS((ChipId))||(IS_OCEANUS_LITE(ChipId)))
	{
		delta_gain = delta_gain==32?0:delta_gain;
		delta_gain = _6bitTo32bit(delta_gain);
	}
	else
	{
		delta_gain = delta_gain==16?0:delta_gain;
		delta_gain = _5bitTo32bit(delta_gain);
	}

	HW_WRITE_REG_BIT(0xACB8B28, 6, 0, delta_gain);

}

void atbm_cronus_get_reg_deltagain(struct efuse_headr *efuse)
{
	int delta_gain = 0;
	if(efuse == NULL){
		atbm_printk_err("get_reg_deltagain : param is NULL");
		return;
	}

	delta_gain = HW_READ_REG_BIT(0xACB8B28, 6, 0);
	_32bitTo5bit(delta_gain);
	efuse->delta_gain1 = delta_gain;

	delta_gain = HW_READ_REG_BIT(0xACB8B28, 13, 7);
	_32bitTo5bit(delta_gain);
	efuse->delta_gain2 = delta_gain;

	delta_gain = HW_READ_REG_BIT(0xACB8B28, 20, 14);
	_32bitTo5bit(delta_gain);
	efuse->delta_gain3 = delta_gain;
}


void atbm_get_reg_deltagain(struct efuse_headr *efuse)
{
	int delta_gain = 0;
	u32 ChipId = 0;

	if(efuse == NULL){
		atbm_printk_err("atbm_get_reg_deltagain : param is NULL");
		return;
	}

	ChipId = HW_READ_REG_BIT(0x0ACC017C, 31, 0);
	delta_gain = HW_READ_REG_BIT(0xACB8B28, 6, 0);
	if(IS_OCEANUS((ChipId))||(IS_OCEANUS_LITE(ChipId)))
		_32bitTo6bit(delta_gain);
	else
		_32bitTo5bit(delta_gain);
	efuse->delta_gain1 = delta_gain;
}

int atbm_cronus_Get_MCS_LUT_Offset_Index(int WiFiMode,int OFDMMode,int ChBW,int RateIndex)
{
	int offsetIndex = 0;
	u8 DSSS_Index[] = {0, 1};

	u8 OFDM_LM_MM_Index[] = {2, 3, 4, 5, 6, 7, 8, 9, 10};

	u8 OFDM_SU_ER_SU_Index[] = {11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22};

	u8 OFDM_TB_Index[] = {24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35};

	if(WiFiMode == ATBM_WIFI_MODE_DSSS)
	{
		if(RateIndex < 2)
			offsetIndex = DSSS_Index[0];//1M/2M
		else
			offsetIndex = DSSS_Index[1];//5.5M/11M
	}
	else
	{
		if(OFDMMode == ATBM_WIFI_OFDM_MD_LM)
			offsetIndex = OFDM_LM_MM_Index[RateIndex];//6M - 54M
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_MM)
		{
			if(RateIndex == 0)
				offsetIndex = OFDM_LM_MM_Index[RateIndex];//mcs0/mcs32
			else
				offsetIndex = OFDM_LM_MM_Index[RateIndex+1];//mcs1~mcs7
		}
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_SU)
			offsetIndex = OFDM_SU_ER_SU_Index[RateIndex];//mcs0 - mcs11
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_ER_SU)
		{
			if(RateIndex < 3)
				offsetIndex = OFDM_SU_ER_SU_Index[RateIndex];//mcs0/mcs1/mcs2
			else
				atbm_printk_always("HE_ER_SU only support MCS0/MCS1/MCS2\n");
		}
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_TB)
			offsetIndex = OFDM_TB_Index[RateIndex];//mcs0 - mcs11
	}

	if(ChBW == ATBM_WIFI_BW_40M)
		offsetIndex += CRONUS_OFDM_40M_OFFSET;

	return offsetIndex;
}


int atbm_oceanus_Get_MCS_LUT_Offset_Index(int WiFiMode,int OFDMMode,int ChBW,int RateIndex)
{
    u8 BLE_Index[] = {0, 1, 2, 3};
    u8 DSSS_Index[] = {4, 5};
    u8 OFDM_LM_MM_Index[] = {6, 7, 8, 9, 10, 11, 12, 13, 14};
    u8 OFDM_VHT_Index[] = {15, 16, 17, 18, 19, 20,21, 22, 23, 24};
    u8 OFDM_SU_ER_SU_Index[] = { 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36};
    u8 OFDM_TB_Index[] = {38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49};

	int offsetIndex = 0;

    if((WiFiMode != ATBM_WIFI_MODE_DSSS)&&(WiFiMode != ATBM_WIFI_MODE_OFDM))
    {
        offsetIndex = BLE_Index[RateIndex];
    }
	else if(WiFiMode == ATBM_WIFI_MODE_DSSS)
	{
		if(RateIndex < 2)
			offsetIndex = DSSS_Index[0];//1M/2M
		else
			offsetIndex = DSSS_Index[1];//5.5M/11M
	}
	else
	{
		if(OFDMMode == ATBM_WIFI_OFDM_MD_LM)
			offsetIndex = OFDM_LM_MM_Index[RateIndex];//6M - 54M
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_MM)
		{
			if(RateIndex == 0)
            {
                offsetIndex = OFDM_LM_MM_Index[RateIndex];//mcs0/mcs32/MCS8
            }
			else
            {
                if(RateIndex > 9)
                {//mcs9~mcs15
                    RateIndex -= 9;
                }
                else
                {//mcs1~mcs7

                }
                offsetIndex = OFDM_LM_MM_Index[RateIndex+1];//mcs9~mcs15
            }
		}
		else if((OFDMMode == ATBM_WIFI_OFDM_MD_VHT)||(OFDMMode == ATBM_WIFI_OFDM_MD_VHT_SU)||(OFDMMode == ATBM_WIFI_OFDM_MD_VHT_MU))
        {
            offsetIndex = OFDM_VHT_Index[RateIndex];//mcs0 - mcs11
        }
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_SU)
        {
            offsetIndex = OFDM_SU_ER_SU_Index[RateIndex];//mcs0 - mcs11
        }
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_ER_SU)
		{
			if(RateIndex < 3)
				offsetIndex = OFDM_SU_ER_SU_Index[RateIndex];//mcs0/mcs1/mcs2
			else
				atbm_printk_always("HE_ER_SU only support MCS0/MCS1/MCS2");
		}
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_TB)
			offsetIndex = OFDM_TB_Index[RateIndex];//mcs0 - mcs11
	}

	if(ChBW == ATBM_WIFI_BW_40M)
    {
        offsetIndex += OFDM_40M_MCS_LUT_OFFSET;
    }

	return offsetIndex;

}

int atbm_oceanus_lite_Get_MCS_LUT_Offset_Index(int WiFiMode,int OFDMMode,int ChBW,int RateIndex)
{
    u8 BLE_Index[] = {0, 1, 2, 3};
    u8 DSSS_Index[] = {4, 5};
    u8 OFDM_LM_Index[] = {6, 7, 8, 9, 10, 11, 12, 13};
	u8 OFDM_MM_Index[] = {14, 15, 16, 17, 18, 19, 20, 21};
    u8 OFDM_VHT_Index[] = {22, 23, 24, 25, 26, 27,28, 29, 30, 31};
    u8 OFDM_HE_SU_Index[] = { 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43};
	u8 OFDM_HE_ER_SU_Index[] = {44, 45, 46};
    u8 OFDM_HE_TB_Index[] = {48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59};

	int offsetIndex = 0;

    if((WiFiMode != ATBM_WIFI_MODE_DSSS)&&(WiFiMode != ATBM_WIFI_MODE_OFDM))
    {
        offsetIndex = BLE_Index[RateIndex];
    }
	else if(WiFiMode == ATBM_WIFI_MODE_DSSS)
	{
		if(RateIndex < 2)
			offsetIndex = DSSS_Index[0];//1M/2M
		else
			offsetIndex = DSSS_Index[1];//5.5M/11M
	}
	else
	{
		if(OFDMMode == ATBM_WIFI_OFDM_MD_LM)
			offsetIndex = OFDM_LM_Index[RateIndex];//6M - 54M
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_MM)
		{
			offsetIndex = OFDM_MM_Index[RateIndex];//MCS0 - MCS7
		}
		else if((OFDMMode == ATBM_WIFI_OFDM_MD_VHT)||(OFDMMode == ATBM_WIFI_OFDM_MD_VHT_SU)||(OFDMMode == ATBM_WIFI_OFDM_MD_VHT_MU))
        {
            offsetIndex = OFDM_VHT_Index[RateIndex];//mcs0 - mcs9
        }
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_SU)
        {
            offsetIndex = OFDM_HE_SU_Index[RateIndex];//mcs0 - mcs11
        }
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_ER_SU)
		{
			if(RateIndex < 3)
				offsetIndex = OFDM_HE_ER_SU_Index[RateIndex];//mcs0/mcs1/mcs2
			else
				atbm_printk_always("HE_ER_SU only support MCS0/MCS1/MCS2");
		}
		else if(OFDMMode == ATBM_WIFI_OFDM_MD_HE_TB)
			offsetIndex = OFDM_HE_TB_Index[RateIndex];//mcs0 - mcs11
	}

	if(ChBW == ATBM_WIFI_BW_40M)
    {
        offsetIndex += OFDM_40M_MCS_LUT_OFFSET_NEW;
    }

	return offsetIndex;

}


int atbm_Get_MCS_LUT_Offset_Index(int WiFiMode,int OFDMMode,int ChBW,int RateIndex)
{
	int offsetIndex = 0;

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		offsetIndex = atbm_cronus_Get_MCS_LUT_Offset_Index(WiFiMode, OFDMMode, ChBW, RateIndex);
	else if(IS_OCEANUS_LITE((atbm_hw_priv_chip_id())))
		offsetIndex = atbm_oceanus_lite_Get_MCS_LUT_Offset_Index(WiFiMode, OFDMMode, ChBW, RateIndex);
	else
		offsetIndex = atbm_oceanus_Get_MCS_LUT_Offset_Index(WiFiMode, OFDMMode, ChBW, RateIndex);

	return offsetIndex;
}




/***********************************************************
* Get register address of MCS LUT by the index of control on Tx UI
*
***********************************************************/
unsigned int atbm_Get_MCS_LUT_Addr_ByTxUICtrlIndex(int WiFiModeCtrlIndex,int OfdmModeCtrlIndex,int ChBwCtrlIndex,int RateCtrlIndex)
{
	int offsetIndex = 0;
	u32 mcsLUTAddr = 0x0ACBD510;//cronuslite/oceanus/oceanuslite/demeter mcs LUT base addr

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		mcsLUTAddr = 0xACBE010;//cronus mcs LUT base addr

	if(IS_OCEANUS_LITE_FM((atbm_hw_priv_chip_id())))
		mcsLUTAddr = 0x0ACBD690;//oceanuslite mcs LUT base addr

	offsetIndex = atbm_Get_MCS_LUT_Offset_Index(WiFiModeCtrlIndex,OfdmModeCtrlIndex,ChBwCtrlIndex,RateCtrlIndex);
	mcsLUTAddr += (offsetIndex << 2);
	return mcsLUTAddr;
}
unsigned int atbm_Get_MCS_LUT_Addr(int wifi_mode,int ofdm_mode, int ch_bw, int rate_index)
{
    return atbm_Get_MCS_LUT_Addr_ByTxUICtrlIndex(wifi_mode,ofdm_mode,ch_bw,rate_index);
}


void atbm_cronus_set_power_by_mode(int wifi_mode, int ofdm_mode, int bw, int rateIndex, int delfault_power, int power_delta, int powerTarFlag)
{
	u32 mcsLUTAddr = 0;
	int power_current = 0;
	int power_tar = 0;
	//int index = 0;

	mcsLUTAddr = atbm_Get_MCS_LUT_Addr(wifi_mode, ofdm_mode, bw, rateIndex);

	if(0 == powerTarFlag)
	{
		power_current = delfault_power;//HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		power_tar = power_current + power_delta;
	}
	else
		power_tar = power_delta;
	//atbm_printk_always("0x%x:%x\n", mcsLUTAddr, power_tar);

	//atbm_printk_always("mcsLUTAddr:0x%x:%d,%d,%d\n", mcsLUTAddr, delfault_power>>2, power_delta>>2, power_tar>>2);

	if(power_tar > WIFI_POWER_TARGET_MAX*4)
		power_tar = WIFI_POWER_TARGET_MAX*4;

	HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_tar);//function register
}
void atbm_cronus_set_power_by_bandwidth(int bw, u32 addrOffset, int delfault_power, int power_delta)
{
	//int i = 0;
	u32 basicAddr = 0;
	u32 mcsLUTAddr = 0;
	int power_current = 0;
	int power_tar = 0;

	if(bw == 0)
		basicAddr = 0xACBE010;//20M
	else
		basicAddr = 0xACBE0A0;//40M

	//for(i=0;i<36;i++)
	{
		mcsLUTAddr = basicAddr + addrOffset;

		power_current = delfault_power;//HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		power_tar = power_current + power_delta;

		if(power_tar > WIFI_POWER_TARGET_MAX*4)
			power_tar = WIFI_POWER_TARGET_MAX*4;

		//atbm_printk_always("mcsLUTAddr:0x%x:%d,%d,%d\n", mcsLUTAddr, delfault_power>>2, power_delta>>2, power_tar>>2);
		HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_tar);//function register
	}

}

void atbm_cronus_get_power_by_bandwidth(int bw)
{
	int i = 0;
	u32 basicAddr = 0;
	u32 mcsLUTAddr = 0;
	int power_tar = 0;

	if(bw == 0)
		basicAddr = 0xACBE010;//20M
	else
		basicAddr = 0xACBE0A0;//40M

	for(i=0;i<CRONUS_OFDM_INDEX_MAX;i++)
	{
		mcsLUTAddr = basicAddr + (i << 2);

		power_tar = HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		atbm_printk_always("0x%x:%x\n", mcsLUTAddr, power_tar);
	}

}

char pathfile[256] = "";
char pathfile5G[256] = "";
static char channel_max_power_pathfile[256] = "";
static char channel_max_power_table_pathfile[256] = "";

//获取 atbm_txpwer_dcxo_cfg.txt 路径
char *atbm_get_txpwer_dcxo_cfg_pathfile(struct atbm_common *hw_priv)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		file = "atbm_txpwer_dcxo_cfg_6062.txt";
	else if(IS_OCEANUS(atbm_hw_priv_chip_id()))
		file = "atbm_txpwer_dcxo_cfg_6162.txt";
	else if(IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
		file = "atbm_txpwer_dcxo_cfg_6062Ctxt";
	else if(IS_DEMETER(atbm_hw_priv_chip_id()))
		file = "atbm_txpwer_dcxo_cfg_6062Dtxt";
	else
		file = "atbm_txpwer_dcxo_cfg.txt";

	memset(pathfile, 0, sizeof(pathfile));
	sprintf(pathfile, "%s%s", path, file);

	return pathfile;
}

//获取 set_rate_power.txt、set_rate_power_5g.txt 路径
char *atbm_get_rate_power_cfg_pathfile(struct atbm_common *hw_priv, bool b2G4)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;

	if(b2G4)
	{
		if(IS_CRONUS(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6062.txt";
		else if(IS_OCEANUS(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6162.txt";
		else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6162C.txt";
		else if(IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6062C.txt";
		else if(IS_DEMETER(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6062D.txt";
		else
			file = "set_rate_power.txt";

		memset(pathfile, 0, sizeof(pathfile));
		sprintf(pathfile, "%s%s", path, file);
	}
	else
	{
		if(IS_OCEANUS(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6162_5g.txt";
		else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
			file = "set_rate_power_6162C_5g.txt";
		else
			file = "set_rate_power_5g.txt";

		memset(pathfile5G, 0, sizeof(pathfile5G));
		sprintf(pathfile5G, "%s%s", path, file);
	}


	return b2G4?pathfile:pathfile5G;
}

//获取 temp_dcxo_table.txt 路径
char *atbm_get_temp_dcxo_table_pathfile(struct atbm_common *hw_priv)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		file = "temp_dcxo_table_6062.txt";
	else if(IS_OCEANUS(atbm_hw_priv_chip_id()))
		file = "temp_dcxo_table_6162.txt";
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		file = "temp_dcxo_table_6162C.txt";
	else if(IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
		file = "temp_dcxo_table_6062C.txt";
	else if(IS_DEMETER(atbm_hw_priv_chip_id()))
		file = "temp_dcxo_table_6062D.txt";
	else
		file = "temp_dcxo_table.txt";

	memset(pathfile, 0, sizeof(pathfile));
	sprintf(pathfile, "%s%s", path, file);

	return pathfile;
}

char *atbm_get_temp_duty_user_table_pathfile(struct atbm_common *hw_priv)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;

	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		file = "temp_duty_user_table_6062.txt";
	else if(IS_OCEANUS(atbm_hw_priv_chip_id()))
		file = "temp_duty_user_table_6162.txt";
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		file = "temp_duty_user_table_6162C.txt";
	else if(IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
		file = "temp_duty_user_table_6062C.txt";
	else if(IS_DEMETER(atbm_hw_priv_chip_id()))
		file = "temp_duty_user_table_6062D.txt";
	else
		file = "temp_duty_user_table.txt";

	memset(pathfile, 0, sizeof(pathfile));
	sprintf(pathfile, "%s%s", path, file);

	return pathfile;
}

//获取 temp_dcxo_table.txt 路径
char *atbm_get_channel_max_power_pathfile(struct atbm_common *hw_priv)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;
	if(IS_CRONUS(atbm_hw_priv_chip_id()))
		file = "set_max_power_for_specific_channel_6062.txt";
	else if(IS_OCEANUS(atbm_hw_priv_chip_id()))
		file = "set_max_power_for_specific_channel_6162.txt";
	else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		file = "set_max_power_for_specific_channel_6162C.txt";
	else if(IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
		file = "set_max_power_for_specific_channel_6062C.txt";
	else if(IS_DEMETER(atbm_hw_priv_chip_id()))
		file = "set_max_power_for_specific_channel_6062D.txt";
	else
		file = "set_max_power_for_specific_channel.txt";

	memset(channel_max_power_pathfile, 0, sizeof(channel_max_power_pathfile));
	sprintf(channel_max_power_pathfile, "%s%s", path, file);

	return channel_max_power_pathfile;
}

char *atbm_get_channel_max_power_table_pathfile(struct atbm_common *hw_priv)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;
	if (IS_CRONUS(atbm_hw_priv_chip_id()))
		file = "set_channel_max_power_table_6062.txt";
	else if (IS_OCEANUS(atbm_hw_priv_chip_id()))
		file = "set_channel_max_power_table_6162.txt";
	else if (IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
		file = "set_channel_max_power_table_6162C.txt";
	else if (IS_CRONUS_LITE(atbm_hw_priv_chip_id()))
		file = "set_channel_max_power_table_6062C.txt";
	else if (IS_DEMETER(atbm_hw_priv_chip_id()))
		file = "set_channel_max_power_table_6062D.txt";
	else
		file = "set_channel_max_power_table.txt";

	memset(channel_max_power_table_pathfile, 0, sizeof(channel_max_power_table_pathfile));
	sprintf(channel_max_power_table_pathfile, "%s%s", path, file);
	return channel_max_power_table_pathfile;
}

//获取 atbm_deltagain_usrdelta_cfg.txt 路径
char *atbm_get_deltagain_usrdelta_cfg_pathfile(struct atbm_common *hw_priv,bool b2G4)
{
#ifdef SPECIFY_CONFIG_FILE_PATH
	char *path = SPECIFY_CONFIG_FILE_PATH;
#else
	char *path = "/tmp/";
#endif
	char *file = NULL;
    char *pchip_name = "";
	if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
    {
        pchip_name = "_6162c";
    }
	else
    {
        pchip_name = "";
    }

	memset(pathfile, 0, sizeof(pathfile));
	sprintf(pathfile, "%satbm_deltagain_usrdelta_cfg%s%s.txt", path, pchip_name,(b2G4)?("_2g"):("_5g"));

	return pathfile;
}

int atbm_cronus_internal_cmd_get_cfg_txpower(struct atbm_common *hw_priv)
{
	int i = 0;
	struct efuse_headr efuse = {0};
	int powerTarFlag = 0;
	const char *ratebuf[] = {"b_1M_2M",
								"b_5_5M_11M",
								"g_6M_n_6_5M",
								"g_9M",
								"g_12M_n_13M",
								"g_18M_n_19_5M",
								"g_24M_n_26M",
								"g_36M_n_39M",
								"g_48M_n_52M",
								"g_54M_n_58_5M",
								"n_65M",
								"HE-SU_MCS0",
								"HE-SU_MCS1",
								"HE-SU_MCS2",
								"HE-SU_MCS3",
								"HE-SU_MCS4",
								"HE-SU_MCS5",
								"HE-SU_MCS6",
								"HE-SU_MCS7",
								"HE-SU_MCS8",
								"HE-SU_MCS9",
								"HE-SU_MCS10",
								"HE-SU_MCS11",};

	powerTarFlag = rate_txpower_cfg[0];
	if(powerTarFlag)
		atbm_printk_cfg("set absolute power\n");
	else
		atbm_printk_cfg("set delta power\n");

	for(i=1;i<=44;i++)
	{
		if(i <= 23)
			atbm_printk_cfg("%s=%d\n", ratebuf[i-1], rate_txpower_cfg[i]);
		else
			atbm_printk_cfg("%s_40M=%d\n", ratebuf[i-22], rate_txpower_cfg[i]);
	}

	if(hw_priv){
		atbm_get_reg_deltagain(&efuse);
		efuse.dcxo_trim = atbm_DCXOCodeRead(hw_priv);
		atbm_printk_always("\n\nreg value : delta_gain1:%d  delta_gain2:%d  delta_gain3:%d  dcxo:%d\n",
			efuse.delta_gain1,efuse.delta_gain2,efuse.delta_gain3,efuse.dcxo_trim);
	}else{
		atbm_printk_always("\n\n hw_priv is NULL,efuse get fail!\n");
	}

	return 0;
}


static const char *atbm_txpower_qdb_to_string(int qdb, char *buf, size_t buf_size)
{
	int centi_dbm = qdb * 25;

	scnprintf(buf, buf_size, "%s%d.%02d",
		centi_dbm < 0 ? "-" : "",
		abs(centi_dbm) / 100, abs(centi_dbm) % 100);
	return buf;
}

int atbm_cronus_internal_cmd_get_txpower(struct atbm_common *hw_priv,char **results)
{
	//int ret = 0;
	int i = 0;
	int power_current = 0;
	u32 mcsLUTAddr = 0xACBE010;
	int delta_power = 0;
	int total_len = 0,copy_len = 0;
	char power[8], mode[8], bw[8];


	if(results != NULL){
		if(*results){
			atbm_printk_err("%s :results is not NULL!!!\n",__func__);
			return -1;
		}
		*results = atbm_kzalloc(4096,GFP_KERNEL);
		if(*results == NULL){
			atbm_printk_always("%s , no memory!! \n",__func__);
			return -ENOMEM;
		}
	}

	//20M
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"20M:\n");
		if(copy_len > 0)
			total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}
	}else
		atbm_printk_always("20M:\n");

	for(i=0;i<sizeof(MCS_LUT_20M_Cronus)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+(i<<2), 7, 0);//read current power
		delta_power = power_current - MCS_LUT_20M_Cronus[i];
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_Cronus[i],
				atbm_txpower_qdb_to_string(MCS_LUT_20M_Modify_Cronus[i], power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode_Cronus[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw_Cronus[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_Cronus[i],
			atbm_txpower_qdb_to_string(MCS_LUT_20M_Modify_Cronus[i], power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode_Cronus[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw_Cronus[i], bw, sizeof(bw)));
		}

	}

	//40M
	//atbm_printk_always("\n40M:\n");
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"\n40M:\n");
		if(copy_len > 0)
				total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}

	}else
		atbm_printk_always("\n40M:\n");
	for(i=2;i<sizeof(MCS_LUT_40M_Cronus)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+0x90+(i<<2), 7, 0);//read current power
		delta_power = power_current - MCS_LUT_40M_Cronus[i];
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_Cronus[i],
				atbm_txpower_qdb_to_string(MCS_LUT_40M_Modify_Cronus[i], power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode_Cronus[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw_Cronus[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_Cronus[i],
			atbm_txpower_qdb_to_string(MCS_LUT_40M_Modify_Cronus[i], power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode_Cronus[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw_Cronus[i], bw, sizeof(bw)));
		}
	}


	return total_len;

}
int atbm_cronus_internal_cmd_get_txpower_value(struct atbm_common *hw_priv,char *results)
{
	//int ret = 0;
	int i = 0,cnt = 0;
//	int power_current = 0;
//	u32 mcsLUTAddr = 0xACBE010;
//	int delta_power = 0;
//	int total_len = 0;//, copy_len = 0;


	if(results == NULL){

		atbm_printk_err("%s :results is  NULL!!!\n",__func__);
		return -1;

	}

	//20M
	if(results)
		atbm_printk_always("20M:\n");
	cnt = 0;
	for(i=0;i<sizeof(MCS_LUT_20M_Cronus)/sizeof(u8);i++)
	{

		results[cnt] = MCS_LUT_20M_Modify_Cronus[i]>>2;
		results[cnt+1] = MCS_LUT_20M_delta_mode_Cronus[i]>>2;
		results[cnt+2] = MCS_LUT_20M_delta_bw_Cronus[i]>>2;
		cnt += 3;
	}
	cnt++;
	//40M
	atbm_printk_always("\ncnt:%d\n",cnt);
	if(results)
		atbm_printk_always("\n40M:\n");
	for(i=2;i<sizeof(MCS_LUT_40M_Cronus)/sizeof(u8);i++)
	{
		results[cnt] = MCS_LUT_40M_Modify_Cronus[i]>>2;
		results[cnt+1] = MCS_LUT_40M_delta_mode_Cronus[i]>>2;
		results[cnt+2] = MCS_LUT_40M_delta_bw_Cronus[i]>>2;
		cnt += 3;
	}


	return cnt;


}

int atbm_cronus_set_txpower_mode(struct atbm_common *hw_priv, int power_value)
{
	int i;
	int ret = 0;
	int total_delta_power = 0;

	if(power_value > 127)
		power_value -= 256;

	if(power_value <= 16 && power_value >= -16){
		power_value = power_value * 2;
	}else{
		atbm_printk_err("power_value %d overflow!\n",power_value);
		ret = -1;
		goto err;
	}
	atbm_printk_err("power_value = %d \n",power_value);

	for(i=0;i<CRONUS_OFDM_INDEX_MAX;i++){
		/*
			set HT20 all rate power
		*/
		MCS_LUT_20M_delta_bw_Cronus[i] = power_value;
		total_delta_power = MCS_LUT_20M_delta_mode_Cronus[i] + power_value;
		atbm_cronus_set_power_by_bandwidth(0, (i<<2), MCS_LUT_20M_Modify_Cronus[i], total_delta_power);

#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
		/*
			set HT40 all rate power
		*/
		MCS_LUT_40M_delta_bw_Cronus[i] = power_value;
		total_delta_power = MCS_LUT_40M_delta_mode_Cronus[i] + power_value;
		atbm_cronus_set_power_by_bandwidth(1, (i<<2), MCS_LUT_40M_Modify_Cronus[i], total_delta_power);
#endif
	}
	//ret = wsm_set_power_delta(hw_priv, &total_delta_power, 0);
err:
	return ret;
}


void atbm_set_power_by_mode(int wifi_mode, int ofdm_mode, int bw, int rateIndex, int delfault_power, int power_delta, int powerTarFlag)
{
	u32 mcsLUTAddr = 0;
	int power_current = 0;
	int power_tar = 0;
	//int index = 0;

	mcsLUTAddr = atbm_Get_MCS_LUT_Addr(wifi_mode, ofdm_mode, bw, rateIndex);

	if(0 == powerTarFlag)
	{
		power_current = delfault_power;//HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		power_tar = power_current + power_delta;
	}
	else
		power_tar = power_delta;
	//atbm_printk_always("0x%x:%x\n", mcsLUTAddr, power_tar);

	//atbm_printk_always("mcsLUTAddr:0x%x:%d,%d,%d\n", mcsLUTAddr, delfault_power>>2, power_delta>>2, power_tar>>2);

	if(power_tar > WIFI_POWER_TARGET_MAX*4)
		power_tar = WIFI_POWER_TARGET_MAX*4;
	if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
		HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_tar);//function register
	else
		HW_WRITE_REG_BIT(mcsLUTAddr, 15, 8, (u32)power_tar);//function register
}
void atbm_set_power_by_bandwidth(int bw, u32 addrOffset, int delfault_power, int power_delta)
{
	//int i = 0;
	u32 basicAddr = 0;
	u32 mcsLUTAddr = 0;
	int power_current = 0;
	int power_tar = 0;

	if(bw == 0){
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD6A0;//20M
		else
			basicAddr = 0x0ACBD520;//20M
	}
	else
	{
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD780;//40M
		 else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD600;//40M
		else
			basicAddr = 0x0ACBD5D8;//40M
	}

	//for(i=0;i<36;i++)
	{
		mcsLUTAddr = basicAddr + addrOffset;

		power_current = delfault_power;//HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		power_tar = power_current + power_delta;

		if(power_tar > WIFI_POWER_TARGET_MAX*4)
			power_tar = WIFI_POWER_TARGET_MAX*4;

		//atbm_printk_always("mcsLUTAddr:0x%x:%d,%d,%d\n", mcsLUTAddr, delfault_power>>2, power_delta>>2, power_tar>>2);
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_tar);//function register
		else
			HW_WRITE_REG_BIT(mcsLUTAddr, 15, 8, (u32)power_tar);//function register
	}

}

void atbm_get_power_by_bandwidth(int bw)
{
	int i = 0;
	u32 basicAddr = 0;
	u32 mcsLUTAddr = 0;
	int power_tar = 0;
	int rateNum = 0;

	if(bw == 0)
	{
		rateNum = sizeof(MCS_LUT_20M)/sizeof(MCS_LUT_20M[0]);
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD6A0;//20M
		else
			basicAddr = 0x0ACBD520;//20M
	}
	else
	{
		rateNum = sizeof(MCS_LUT_40M)/sizeof(MCS_LUT_40M[0]);
		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD780;//40M
		else if(IS_OCEANUS_LITE(atbm_hw_priv_chip_id()))
			basicAddr = 0x0ACBD600;//40M
		else
			basicAddr = 0x0ACBD5D8;//40M
	}

	for(i=0;i<rateNum;i++)
	{
		mcsLUTAddr = basicAddr + (i << 2);

		if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
			power_tar = HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//read current power
		else
			power_tar = HW_READ_REG_BIT(mcsLUTAddr, 15, 8);//read current power
		atbm_printk_always("0x%x:%x\n", mcsLUTAddr, power_tar);
	}

}

static int atbm_buf_append(char *dst, int cap, int *off, const char *src)
{
	int n = 0;

	if (!dst || !src || !off || *off < 0 || *off >= cap)
		return -1;
	while (src[n])
		n++;
	if (n >= cap - *off)
		return -1;
	memcpy(dst + *off, src, n);
	*off += n;
	dst[*off] = 0;
	return 0;
}

static int atbm_buf_append_int(char *dst, int cap, int *off, int val)
{
	char tmp[16];
	int i = 0, j, neg = 0;
	unsigned int u;

	if (val < 0) {
		neg = 1;
		u = (unsigned int)(-(val + 1)) + 1u;
	} else {
		u = (unsigned int)val;
	}
	do {
		tmp[i++] = (char)('0' + (u % 10u));
		u /= 10u;
	} while (u && i < (int)sizeof(tmp) - 2);
	if (neg)
		tmp[i++] = '-';
	for (j = 0; j < i / 2; j++) {
		char c = tmp[j];
		tmp[j] = tmp[i - 1 - j];
		tmp[i - 1 - j] = c;
	}
	tmp[i] = 0;
	return atbm_buf_append(dst, cap, off, tmp);
}

static int atbm_buf_append_csv(char *dst, int cap, int *off, const int *arr, int start, int count)
{
	int i;

	for (i = 0; i < count; i++) {
		if (i && atbm_buf_append(dst, cap, off, ","))
			return -1;
		if (atbm_buf_append_int(dst, cap, off, arr[start + i]))
			return -1;
	}
	return 0;
}

/*
 * atbm_fill_cfg_txpower_user — 按芯片约定向用户缓冲填紧凑功率表（不必与 dmesg 逐行一致）。
 *
 * 返回值：
 *   >0  : 已写入 dst 的字节数（不含结尾 '\0'）
 *   0   : 未写入有效内容（或写满前回退为 0 的异常路径）
 *   <0  : 参数非法（dst 为空或 dst_size<=1），当前为 -EINVAL
 *   缓冲不够时尽量写完已拼前缀，返回已写长度，并打 "user buf full"
 *
 * 公共行（各芯片都有）：
 *   mode=abs|delta          rate_txpower_cfg[0]：1=绝对功率，0=delta
 *   dg=g1,g2,g3 dcxo=x      寄存器 deltagain1/2/3 与 dcxo；hw_priv 空则为 dg=na
 *
 * 功率行：逗号分隔十进制整数，顺序与配置文件 / rate_txpower_cfg[_5g] 下标一致。
 *
 * --- Cronus ---
 *   2g20= 23 项  cfg[1..23]   b_1M_2M,b_5_5M_11M,g_6M_n_6_5M,g_9M,g_12M_n_13M,
 *                             g_18M_n_19_5M,g_24M_n_26M,g_36M_n_39M,g_48M_n_52M,
 *                             g_54M_n_58_5M,n_65M,HE-SU_MCS0..MCS11
 *   2g40= 21 项  cfg[24..44]  g_6M_n_6_5M 起至 HE-SU_MCS11（无 11b）
 *   无 5g 行
 *
 * --- Oceanus Lite ---
 *   2g20= POW_20M_MAX_NEW(43) 项     cfg[1..43]
 *         11b(2)+11g(8)+HT(8)+VHT(10)+HE-SU(12)+HE-ER(3)
 *   2g40= (RATE_CFG_FILE_ITEM_MAX_NEW-1-43)=30 项  cfg[44..]
 *         HT(8)+VHT(10)+HE-SU(12)
 *   5g20= POW_20M_5G_MAX_NEW(41) 项  cfg_5g[1..41]
 *         11g(8)+HT(8)+VHT(10)+HE-SU(12)+HE-ER(3)
 *   5g40= 30 项                      cfg_5g[42..]  同 2g40 速率序
 *
 * --- Cronus Lite / Demeter ---
 *   SET_TXPOWER_SUPPORT_VHT_2G4=1（当前）：
 *     2g20= 33 项  cfg[1..33]   11b/g/n + VHT_MCS0..9 + HE-SU_MCS0..11
 *     2g40= 31 项  cfg[34..64]  g/n + VHT + HE-SU（无 11b）
 *   SET_TXPOWER_SUPPORT_VHT_2G4=0：同 Cronus，2g20=23 / 2g40=21
 *   无 5g 行
 *
 * --- Oceanus / 其余双频 ---
 *   2g20= 33 项  cfg[1..33]     同 Cronus Lite+VHT 的 2g20
 *   2g40= 31 项  cfg[34..64]
 *   5g20= 31 项  cfg_5g[1..31]  g_6M 起（ratebuf[i+1]）+ HT/VHT/HE-SU
 *   5g40= 31 项  cfg_5g[32..62]
 */
int atbm_fill_cfg_txpower_user(struct atbm_common *hw_priv, char *dst, int dst_size)
{
	int off = 0;
	int n20, n40;
	struct efuse_headr efuse = {0};

	if (!dst || dst_size <= 1)
		return -EINVAL;

	memset(dst, 0, dst_size);
	if (atbm_buf_append(dst, dst_size, &off, "mode=") ||
	    atbm_buf_append(dst, dst_size, &off, rate_txpower_cfg[0] ? "abs\n" : "delta\n"))
		goto truncated;

	if (IS_CRONUS(atbm_hw_priv_chip_id())) {
		/* Cronus: 2g20=23, 2g40=21 */
		n20 = 23;
		n40 = 21;
		if (atbm_buf_append(dst, dst_size, &off, "2g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1, n20) ||
		    atbm_buf_append(dst, dst_size, &off, "\n2g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1 + n20, n40))
			goto truncated;
	} else if (IS_OCEANUS_LITE(atbm_hw_priv_chip_id())) {
		/* Oceanus Lite: 2g20=43, 2g40=30, 5g20=41, 5g40=30 */
		n20 = POW_20M_MAX_NEW;
		n40 = (RATE_CFG_FILE_ITEM_MAX_NEW - 1) - n20;
		if (atbm_buf_append(dst, dst_size, &off, "2g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1, n20) ||
		    atbm_buf_append(dst, dst_size, &off, "\n2g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1 + n20, n40))
			goto truncated;

		n20 = POW_20M_5G_MAX_NEW;
		n40 = POW_20M_5G_MAX_NEW + (RATE_CFG_FILE_ITEM_MAX_NEW - 1 - POW_20M_MAX_NEW) - n20;
		if (atbm_buf_append(dst, dst_size, &off, "\n5g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg_5g, 1, n20) ||
		    atbm_buf_append(dst, dst_size, &off, "\n5g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg_5g, 1 + n20, n40))
			goto truncated;
	} else if (hw_priv && (IS_CRONUS_LITE(hw_priv->chip_id) || IS_DEMETER(hw_priv->chip_id))) {
		/* Cronus Lite / Demeter: 2g20=33, 2g40=31（无 VHT 时 23/21） */
#if SET_TXPOWER_SUPPORT_VHT_2G4
		n20 = 33;
		n40 = 31;
#else
		n20 = 23;
		n40 = 21;
#endif
		if (atbm_buf_append(dst, dst_size, &off, "2g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1, n20) ||
		    atbm_buf_append(dst, dst_size, &off, "\n2g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1 + n20, n40))
			goto truncated;
	} else {
		/* Oceanus / 其余双频: 2g20=33, 2g40=31, 5g20=31, 5g40=31 */
		n20 = 33;
		n40 = 31;
		if (atbm_buf_append(dst, dst_size, &off, "2g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1, n20) ||
		    atbm_buf_append(dst, dst_size, &off, "\n2g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg, 1 + n20, n40) ||
		    atbm_buf_append(dst, dst_size, &off, "\n5g20=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg_5g, 1, 31) ||
		    atbm_buf_append(dst, dst_size, &off, "\n5g40=") ||
		    atbm_buf_append_csv(dst, dst_size, &off, rate_txpower_cfg_5g, 32, 31))
			goto truncated;
	}

	if (hw_priv) {
		atbm_get_reg_deltagain(&efuse);
		efuse.dcxo_trim = atbm_DCXOCodeRead(hw_priv);
		if (atbm_buf_append(dst, dst_size, &off, "\ndg=") ||
		    atbm_buf_append_int(dst, dst_size, &off, efuse.delta_gain1) ||
		    atbm_buf_append(dst, dst_size, &off, ",") ||
		    atbm_buf_append_int(dst, dst_size, &off, efuse.delta_gain2) ||
		    atbm_buf_append(dst, dst_size, &off, ",") ||
		    atbm_buf_append_int(dst, dst_size, &off, efuse.delta_gain3) ||
		    atbm_buf_append(dst, dst_size, &off, " dcxo=") ||
		    atbm_buf_append_int(dst, dst_size, &off, efuse.dcxo_trim) ||
		    atbm_buf_append(dst, dst_size, &off, "\n"))
			goto truncated;
	} else if (atbm_buf_append(dst, dst_size, &off, "\ndg=na\n")) {
		goto truncated;
	}

	return off;

truncated:
	atbm_printk_err("get_cfg_txpower user buf full (%d/%d)\n", off, dst_size);
	return off;
}

int atbm_internal_cmd_get_cfg_txpower(struct atbm_common *hw_priv)
{
	int i = 0;
	struct efuse_headr efuse = {0};
	const char *ratebuf[] = {"b_1M_2M",
								"b_5_5M_11M",
								"g_6M_n_6_5M",
								"g_9M",
								"g_12M_n_13M",
								"g_18M_n_19_5M",
								"g_24M_n_26M",
								"g_36M_n_39M",
								"g_48M_n_52M",
								"g_54M_n_58_5M",
								"n_65M",
								"VHT_MCS0",
								"VHT_MCS1",
								"VHT_MCS2",
								"VHT_MCS3",
								"VHT_MCS4",
								"VHT_MCS5",
								"VHT_MCS6",
								"VHT_MCS7",
								"VHT_MCS8",
								"VHT_MCS9",
								"HE-SU_MCS0",
								"HE-SU_MCS1",
								"HE-SU_MCS2",
								"HE-SU_MCS3",
								"HE-SU_MCS4",
								"HE-SU_MCS5",
								"HE-SU_MCS6",
								"HE-SU_MCS7",
								"HE-SU_MCS8",
								"HE-SU_MCS9",
								"HE-SU_MCS10",
								"HE-SU_MCS11",};
		const char *ratebuf_old[] = {"b_1M_2M",
								"b_5_5M_11M",
								"g_6M_n_6_5M",
								"g_9M",
								"g_12M_n_13M",
								"g_18M_n_19_5M",
								"g_24M_n_26M",
								"g_36M_n_39M",
								"g_48M_n_52M",
								"g_54M_n_58_5M",
								"n_65M",
								"HE-SU_MCS0",
								"HE-SU_MCS1",
								"HE-SU_MCS2",
								"HE-SU_MCS3",
								"HE-SU_MCS4",
								"HE-SU_MCS5",
								"HE-SU_MCS6",
								"HE-SU_MCS7",
								"HE-SU_MCS8",
								"HE-SU_MCS9",
								"HE-SU_MCS10",
								"HE-SU_MCS11",};
		(void)ratebuf_old;

	atbm_printk_always("set absolute power\n");

	if(hw_priv && ((IS_CRONUS_LITE(hw_priv->chip_id))||
		(IS_DEMETER(hw_priv->chip_id))))
	{
#if SET_TXPOWER_SUPPORT_VHT_2G4
		for(i=1;i<=64;i++)
		{
			if(i <= 33)
				atbm_printk_always("%s=%d\n", ratebuf[i-1], rate_txpower_cfg[i]);
			else
				atbm_printk_always("%s_40M=%d\n", ratebuf[i-32], rate_txpower_cfg[i]);
		}
#else
		for(i=1;i<=44;i++)
		{
			if(i <= 23)
				atbm_printk_always("%s=%d\n", ratebuf_old[i-1], rate_txpower_cfg[i]);
			else
				atbm_printk_always("%s_40M=%d\n", ratebuf_old[i-22], rate_txpower_cfg[i]);
		}
#endif
	}
	else
	{
		atbm_printk_always("2.4G:\n");
		for(i=1;i<=64;i++)
		{
			if(i <= 33)
				atbm_printk_always("%s=%d\n", ratebuf[i-1], rate_txpower_cfg[i]);
			else
				atbm_printk_always("%s_40M=%d\n", ratebuf[i-32], rate_txpower_cfg[i]);
		}

		atbm_printk_always("5G:\n");
		for(i=1;i<=62;i++)
		{
			if(i <= 31)
				atbm_printk_always("%s=%d\n", ratebuf[i+1], rate_txpower_cfg_5g[i]);
			else
				atbm_printk_always("%s_40M=%d\n", ratebuf[i-30], rate_txpower_cfg_5g[i]);
		}
	}

	if(hw_priv){
		atbm_get_reg_deltagain(&efuse);
		efuse.dcxo_trim = atbm_DCXOCodeRead(hw_priv);
		atbm_printk_always("\n\nreg value : delta_gain1:%d  delta_gain2:%d  delta_gain3:%d  dcxo:%d\n",
			efuse.delta_gain1,efuse.delta_gain2,efuse.delta_gain3,efuse.dcxo_trim);
	}else{
		atbm_printk_always("\n\n hw_priv is NULL,efuse get fail!\n");
	}

	return 0;
}

int atbm_oceanus_lite_internal_cmd_get_cfg_txpower(struct atbm_common *hw_priv)
{
	int i = 0;
	int powerTarFlag = 0;
	struct efuse_headr efuse = {0};
	/* set_rate_power_6162C.txt 20M，顺序须与配置文件一致 */
	static const char *ratebuf_2g4_20m[] = {
		"b_1M_2M", "b_5_5M_11M",
		"g_6M", "g_9M", "g_12M", "g_18M", "g_24M", "g_36M", "g_48M", "g_54M",
		"HT_MCS0", "HT_MCS1", "HT_MCS2", "HT_MCS3", "HT_MCS4", "HT_MCS5", "HT_MCS6", "HT_MCS7",
		"VHT_MCS0", "VHT_MCS1", "VHT_MCS2", "VHT_MCS3", "VHT_MCS4", "VHT_MCS5", "VHT_MCS6", "VHT_MCS7", "VHT_MCS8", "VHT_MCS9",
		"HE-SU_MCS0", "HE-SU_MCS1", "HE-SU_MCS2", "HE-SU_MCS3", "HE-SU_MCS4", "HE-SU_MCS5", "HE-SU_MCS6", "HE-SU_MCS7", "HE-SU_MCS8", "HE-SU_MCS9", "HE-SU_MCS10", "HE-SU_MCS11",
		"HE-ER_SU242_MCS0", "HE-ER_SU242_MCS1", "HE-ER_SU242_MCS2",
	};
	/* set_rate_power_6162C.txt / set_rate_power_6162C_5g.txt 40M */
	static const char *ratebuf_40m[] = {
		"HT_MCS0", "HT_MCS1", "HT_MCS2", "HT_MCS3", "HT_MCS4", "HT_MCS5", "HT_MCS6", "HT_MCS7",
		"VHT_MCS0", "VHT_MCS1", "VHT_MCS2", "VHT_MCS3", "VHT_MCS4", "VHT_MCS5", "VHT_MCS6", "VHT_MCS7", "VHT_MCS8", "VHT_MCS9",
		"HE-SU_MCS0", "HE-SU_MCS1", "HE-SU_MCS2", "HE-SU_MCS3", "HE-SU_MCS4", "HE-SU_MCS5", "HE-SU_MCS6", "HE-SU_MCS7", "HE-SU_MCS8", "HE-SU_MCS9", "HE-SU_MCS10", "HE-SU_MCS11",
	};
	/* set_rate_power_6162C_5g.txt 20M */
	static const char *ratebuf_5g_20m[] = {
		"g_6M", "g_9M", "g_12M", "g_18M", "g_24M", "g_36M", "g_48M", "g_54M",
		"HT_MCS0", "HT_MCS1", "HT_MCS2", "HT_MCS3", "HT_MCS4", "HT_MCS5", "HT_MCS6", "HT_MCS7",
		"VHT_MCS0", "VHT_MCS1", "VHT_MCS2", "VHT_MCS3", "VHT_MCS4", "VHT_MCS5", "VHT_MCS6", "VHT_MCS7", "VHT_MCS8", "VHT_MCS9",
		"HE-SU_MCS0", "HE-SU_MCS1", "HE-SU_MCS2", "HE-SU_MCS3", "HE-SU_MCS4", "HE-SU_MCS5", "HE-SU_MCS6", "HE-SU_MCS7", "HE-SU_MCS8", "HE-SU_MCS9", "HE-SU_MCS10", "HE-SU_MCS11",
		"HE-ER_SU242_MCS0", "HE-ER_SU242_MCS1", "HE-ER_SU242_MCS2",
	};
#define OCEANUS_LITE_5G_CFG_ITEM_MAX	(1 + POW_20M_5G_MAX_NEW + \
		(RATE_CFG_FILE_ITEM_MAX_NEW - 1 - POW_20M_MAX_NEW))

	powerTarFlag = rate_txpower_cfg[0];
	if(powerTarFlag)
		atbm_printk_always("set absolute power\n");
	else
		atbm_printk_always("set delta power\n");

	/* 2.4G: [1..POW_20M_MAX_NEW] 20M, [POW_20M_MAX_NEW+1..] 40M，共 RATE_CFG_FILE_ITEM_MAX_NEW-1 项 */
	atbm_printk_always("2.4G:\n");
	for(i = 1; i < RATE_CFG_FILE_ITEM_MAX_NEW; i++)
	{
		if(i <= POW_20M_MAX_NEW)
			atbm_printk_always("%s=%d\n", ratebuf_2g4_20m[i-1], rate_txpower_cfg[i]);
		else
			atbm_printk_always("%s_40M=%d\n", ratebuf_40m[i - POW_20M_MAX_NEW - 1], rate_txpower_cfg[i]);
	}

	/* 5G: [1..POW_20M_5G_MAX_NEW] 20M, 40M 从下标 POW_20M_5G_MAX_NEW+1 起 */
	atbm_printk_always("5G:\n");
	for(i = 1; i < OCEANUS_LITE_5G_CFG_ITEM_MAX; i++)
	{
		if(i <= POW_20M_5G_MAX_NEW)
			atbm_printk_always("%s=%d\n", ratebuf_5g_20m[i-1], rate_txpower_cfg_5g[i]);
		else
			atbm_printk_always("%s_40M=%d\n", ratebuf_40m[i - POW_20M_5G_MAX_NEW - 1], rate_txpower_cfg_5g[i]);
	}

	if(hw_priv){
		atbm_get_reg_deltagain(&efuse);
		efuse.dcxo_trim = atbm_DCXOCodeRead(hw_priv);
		atbm_printk_always("\n\nreg value : delta_gain1:%d  delta_gain2:%d  delta_gain3:%d  dcxo:%d\n",
			efuse.delta_gain1,efuse.delta_gain2,efuse.delta_gain3,efuse.dcxo_trim);
	}else{
		atbm_printk_always("\n\n hw_priv is NULL,efuse get fail!\n");
	}

#undef OCEANUS_LITE_5G_CFG_ITEM_MAX
	return 0;
}


int atbm_internal_cmd_get_txpower(struct atbm_common *hw_priv,char **results)
{
	//int ret = 0;
	int i = 0;
	int power_current = 0;
	u32 mcsLUTAddr = 0x0ACBD520;
	int total_len = 0,copy_len = 0;
	s8 *pMcsLut = NULL;
	char power[8], mode[8], bw[8];


	if(results != NULL){
		if(*results){
			atbm_printk_err("%s :results is not NULL!!!\n",__func__);
			return -1;
		}
		*results = atbm_kzalloc(4096,GFP_KERNEL);
		if(*results == NULL){
			atbm_printk_always("%s , no memory!! \n",__func__);
			return -ENOMEM;
		}
	}

	//20M
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"20M:\n");
		if(copy_len > 0)
			total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}
	}else
		atbm_printk_always("20M:\n");

    pMcsLut = atbm_oceanus_mcs_lut_get(0);	//BW 20M
	for(i=0;i<sizeof(MCS_LUT_20M)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+(i<<2), 15, 8);//read current power
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name[i],
				atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name[i],
			atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw[i], bw, sizeof(bw)));
		}

	}

	//40M
	//atbm_printk_always("\n40M:\n");
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"\n40M:\n");
		if(copy_len > 0)
				total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}

	}else
		atbm_printk_always("\n40M:\n");

    pMcsLut = atbm_oceanus_mcs_lut_get(1);  //BW 40M
	for(i=0;i<sizeof(MCS_LUT_40M)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+0xB8+(i<<2), 15, 8);//read current power
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name[i+2],
				atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name[i+2],
			atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw[i], bw, sizeof(bw)));
		}
	}


	return total_len;

}

int atbm_oceanus_lite_internal_cmd_get_txpower(struct atbm_common *hw_priv,char **results)
{
	//int ret = 0;
	int i = 0;
	int total_len = 0,copy_len = 0;
	s8 *pMcsLut = NULL;
	int power_current = 0;
	u32 mcsLUTAddr = 0x0ACBD520;
	int end_bit = 15;
	int start_bit = 8;
	char power[8], mode[8], bw[8];

	if(IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id())){
		mcsLUTAddr = 0x0ACBD6A0;
		end_bit = 7;
		start_bit = 0;
	}


	if(results != NULL){
		if(*results){
			atbm_printk_err("%s :results is not NULL!!!\n",__func__);
			return -1;
		}
		*results = atbm_kzalloc(4096,GFP_KERNEL);
		if(*results == NULL){
			atbm_printk_always("%s , no memory!! \n",__func__);
			return -ENOMEM;
		}
	}

	//20M
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"20M:\n");
		if(copy_len > 0)
			total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}
	}else
		atbm_printk_always("20M:\n");

    pMcsLut = atbm_oceanus_lite_mcs_lut_get(0);	//BW 20M
	for(i=0;i<sizeof(MCS_LUT_20M_OFDM_NEW)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+(i<<2), end_bit, start_bit);//read current power
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_NEW[i],
				atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode_NEW[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw_NEW[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_NEW[i],
			atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_mode_NEW[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_20M_delta_bw_NEW[i], bw, sizeof(bw)));
		}

	}

	//40M
	//atbm_printk_always("\n40M:\n");
	if(results){
		copy_len = scnprintf(*results+total_len,4096-total_len,"\n40M:\n");
		if(copy_len > 0)
				total_len += copy_len;
		else{
			atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
			return total_len;
		}

	}else
		atbm_printk_always("\n40M:\n");

    pMcsLut = atbm_oceanus_lite_mcs_lut_get(1);  //BW 40M
	for(i=0;i<sizeof(MCS_LUT_40M_OFDM_NEW)/sizeof(u8);i++)
	{
		power_current = HW_READ_REG_BIT(mcsLUTAddr+0xE0+(i<<2), end_bit, start_bit);//read current power
		//
		if(results){
			copy_len = scnprintf(*results+total_len,4096-total_len,"%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_NEW[i+2],
				atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode_NEW[i], mode, sizeof(mode)),
				atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw_NEW[i], bw, sizeof(bw)));
			if(copy_len > 0)
				total_len += copy_len;
			else{
				atbm_printk_err("%s %d : overflow!!\n",__func__,__LINE__);
				return total_len;
			}
		}else{
			atbm_printk_always("%s:power:[%s]dBm mode:[%s]dB bw:[%s]dB\n", rate_name_NEW[i+2],
			atbm_txpower_qdb_to_string(power_current, power, sizeof(power)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_mode_NEW[i], mode, sizeof(mode)),
			atbm_txpower_qdb_to_string(MCS_LUT_40M_delta_bw_NEW[i], bw, sizeof(bw)));
		}
	}


	return total_len;

}

int atbm_internal_cmd_get_txpower_value(struct atbm_common *hw_priv,char *results)
{
	//int ret = 0;
	int i = 0,cnt = 0;
//	int power_current = 0;
	//	int delta_power = 0;
	//	int total_len = 0,copy_len = 0;
    s8 *pMcsLut20M = NULL;	//BW 20M
    s8 *pMcsLut40M = NULL;	//BW 40M


	if(results == NULL){

		atbm_printk_err("%s :results is  NULL!!!\n",__func__);
		return -1;

	}

	//20M
	if(results)
		atbm_printk_always("20M:\n");
    pMcsLut20M = atbm_oceanus_mcs_lut_get(0);	//BW 20M
    pMcsLut40M = atbm_oceanus_mcs_lut_get(1);	//BW 40M
	cnt = 0;
	for(i=0;i<sizeof(MCS_LUT_20M)/sizeof(u8);i++)
	{

		results[cnt] = pMcsLut20M[i]>>2;
		results[cnt+1] = MCS_LUT_20M_delta_mode[i]>>2;
		results[cnt+2] = MCS_LUT_20M_delta_bw[i]>>2;
		cnt += 3;
	}
	cnt++;
	//40M
	atbm_printk_always("\ncnt:%d\n",cnt);
	if(results)
		atbm_printk_always("\n40M:\n");
	for(i=0;i<sizeof(MCS_LUT_40M)/sizeof(u8);i++)
	{
		results[cnt] = pMcsLut40M[i]>>2;
		results[cnt+1] = MCS_LUT_40M_delta_mode[i]>>2;
		results[cnt+2] = MCS_LUT_40M_delta_bw[i]>>2;
		cnt += 3;
	}


	return cnt;


}

int atbm_oceanus_lite_internal_cmd_get_txpower_value(struct atbm_common *hw_priv,char *results)
{
	//int ret = 0;
	int i = 0,cnt = 0;
//	int power_current = 0;
	//	int delta_power = 0;
	//	int total_len = 0,copy_len = 0;
    s8 *pMcsLut20M = NULL;	//BW 20M
    s8 *pMcsLut40M = NULL;	//BW 40M


	if(results == NULL){

		atbm_printk_err("%s :results is  NULL!!!\n",__func__);
		return -1;

	}

	//20M
	if(results)
		atbm_printk_always("20M:\n");
    pMcsLut20M = atbm_oceanus_lite_mcs_lut_get(0);	//BW 20M
    pMcsLut40M = atbm_oceanus_lite_mcs_lut_get(1);	//BW 40M
	cnt = 0;
	for(i=0;i<sizeof(MCS_LUT_20M_OFDM_NEW)/sizeof(u8);i++)
	{

		results[cnt] = pMcsLut20M[i]>>2;
		results[cnt+1] = MCS_LUT_20M_delta_mode_NEW[i]>>2;
		results[cnt+2] = MCS_LUT_20M_delta_bw_NEW[i]>>2;
		cnt += 3;
	}
	cnt++;
	//40M
	atbm_printk_always("\ncnt:%d\n",cnt);
	if(results)
		atbm_printk_always("\n40M:\n");
	for(i=0;i<sizeof(MCS_LUT_40M_OFDM_NEW)/sizeof(u8);i++)
	{
		results[cnt] = pMcsLut40M[i]>>2;
		results[cnt+1] = MCS_LUT_40M_delta_mode_NEW[i]>>2;
		results[cnt+2] = MCS_LUT_40M_delta_bw_NEW[i]>>2;
		cnt += 3;
	}


	return cnt;


}


int atbm_set_txpower_mode(struct atbm_common *hw_priv, int power_value)
{
	int i = 0;
	int ret = 0;
	int total_delta_power = 0;

	if(power_value > 127)
		power_value -= 256;

	if(power_value <= 16 && power_value >= -16){
		power_value = power_value * 2;
	}else{
		atbm_printk_err("power_value %d overflow!\n",power_value);
		ret = -1;
		goto err;
	}
	atbm_printk_err("power_value = %d \n",power_value);


	/*
		set HT20 all rate power
	*/
	for(i=0;i<(sizeof(MCS_LUT_20M)/sizeof(MCS_LUT_20M[0]));i++)
	{
		MCS_LUT_20M_delta_bw[i] = power_value;
		total_delta_power = MCS_LUT_20M_delta_mode[i] + power_value;
		//atbm_set_power_by_bandwidth(0, (i<<2), pMcsLut20M[i], total_delta_power);
	}

#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
	/*
		set HT40 all rate power
	*/
	for(i=0;i<(sizeof(MCS_LUT_40M)/sizeof(MCS_LUT_40M[0]));i++)
	{
		MCS_LUT_40M_delta_bw[i] = power_value;
		total_delta_power = MCS_LUT_40M_delta_mode[i] + power_value;
		//atbm_set_power_by_bandwidth(1, (i<<2), pMcsLut40M[i], total_delta_power);
	}
#endif

	ret = wsm_set_power_delta(hw_priv, &total_delta_power, 0);

err:
	return ret;
}

int atbm_oceanus_lite_set_txpower_mode(struct atbm_common *hw_priv, int power_value)
{
	int i = 0;
	int ret = 0;
	int total_delta_power = 0;

	if(power_value > 127)
		power_value -= 256;

	if(power_value <= 16 && power_value >= -16){
		power_value = power_value * 2;
	}else{
		atbm_printk_err("power_value %d overflow!\n",power_value);
		ret = -1;
		goto err;
	}
	atbm_printk_err("power_value = %d \n",power_value);


	/*
		set HT20 all rate power
	*/
	for(i=0;i<(sizeof(MCS_LUT_20M_OFDM_NEW)/sizeof(MCS_LUT_20M_OFDM_NEW[0]));i++)
	{
		MCS_LUT_20M_delta_bw_NEW[i] = power_value;
		total_delta_power = MCS_LUT_20M_delta_mode_NEW[i] + power_value;
		//atbm_set_power_by_bandwidth(0, (i<<2), pMcsLut20M[i], total_delta_power);
	}

#if !defined(ATBM_NOT_SUPPORT_40M_CHW_2G) || !defined(ATBM_NOT_SUPPORT_40M_CHW_5G)
	/*
		set HT40 all rate power
	*/
	for(i=0;i<(sizeof(MCS_LUT_40M_OFDM_NEW)/sizeof(MCS_LUT_40M_OFDM_NEW[0]));i++)
	{
		MCS_LUT_40M_delta_bw_NEW[i] = power_value;
		total_delta_power = MCS_LUT_40M_delta_mode_NEW[i] + power_value;
		//atbm_set_power_by_bandwidth(1, (i<<2), pMcsLut40M[i], total_delta_power);
	}
#endif

	ret = wsm_set_power_delta(hw_priv, &total_delta_power, 0);

err:
	return ret;
}

void atbm_set_extern_pa_gpio(void)
{

#ifdef ATBM_USE_EXTERN_PA

	//GPIO1
	HW_WRITE_REG_BIT(0x17400034, 19, 16, 0xb);
	HW_WRITE_REG_BIT(0x17400058, 7, 6, 0);//pa_en
	//GPIO2
	HW_WRITE_REG_BIT(0x17400014, 19, 16, 0xb);
	HW_WRITE_REG_BIT(0x17400054, 19, 18, 1);//lna_en
	//GPIO3
	HW_WRITE_REG_BIT(0x17400014, 3, 0, 0xb);
	HW_WRITE_REG_BIT(0x17400054, 17, 16, 1);//c_rx
#else
	atbm_printk_err("Use an internal power amplifier!\n");
#endif
}


void atbm_set_freq_temp(struct atbm_common *hw_priv)
{

	struct hlist_head *hlist;
	struct hlist_node *node;
	struct hlist_node *node_temp;
	struct ieee80211_special_freq *freq_node;
	int hash_index = 0;
	int n_freqs = 0;
	int len = 0;
	//int total_len = 0;
	unsigned char cmd[64]={0};

//	struct atbm_common *hw_priv=local->hw.priv;

	struct ieee80211_local *local = hw_to_local(hw_priv->hw);


	for(hash_index = 0;hash_index<ATBM_COMMON_HASHENTRIES;hash_index++){
	   hlist = &local->special_freq_list[hash_index];
	   hlist_for_each_safe(node,node_temp,hlist){
		   freq_node = hlist_entry(node,struct ieee80211_special_freq,hnode);
		   n_freqs ++ ;
			memset(cmd,0,64);
		  	len = snprintf(cmd, 64, ATBM_WSM_SET_FREQ,channel_hw_value(freq_node->channel),(int)freq_node->freq);
			atbm_printk_err("set freq : cmd = %s \n",cmd);
			if(wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, cmd, len+1, 0) < 0){
				atbm_printk_err("cmd = %s set err!!\n",cmd);
			}


	   }
	}
}
void atbm_set_txpw_temp(struct atbm_common *hw_priv)
{
	int ret = 0;
	atbm_printk_err("atbm_set_txpw_temp = %d \n",wifi_tx_pw);
	switch(wifi_tx_pw){
		case 0:{

				atbm_set_ladder_txpower(hw_priv, LADDER_POWER_INIT);
			}break;
		case 15:{

				atbm_set_ladder_txpower(hw_priv, LADDER_POWER_MID);
			}break;
		case 63:{

				atbm_set_ladder_txpower(hw_priv, LADDER_POWER_HIGH);
			}break;
		default:{
			atbm_printk_err("atbm_set_txpw_temp:%d err,only support=>0,15,63\n",wifi_tx_pw);
			ret = -1;
			}break;
	}


}


int atbm_default_driver_configuration(struct atbm_common *hw_priv)
{
	int gpio4 = 1;
	char readbuf[256] = "";
//	int deltagain[4]={0};
//	int bgain[3]={0};
//	int gngain[3]={0};
	int err = 0;
	int if_id = -1;//result;
//	struct efuse_headr reg_efuse;
//	struct ieee80211_local *local = hw_to_local(hw_priv->hw);

	if(atbm_get_chip_crystal_type(hw_priv) == ATBM_SHARE_CRYSTAL)
		atbm_set_cfo_allow_flag(0);
	else
		atbm_set_cfo_allow_flag(1);

#if 0//def CONFIG_ATBM_GET_GPIO4
	gpio4 = Atbm_Input_Value_Gpio(hw_priv,4);//choose gpio you want
#endif

#ifdef SPECIFY_CONFIG_FILE_PATH
	strfilename = atbm_get_txpwer_dcxo_cfg_pathfile(hw_priv);
#endif

	if(strfilename && gpio4){
		if(atbm_access_file(strfilename,readbuf,sizeof(readbuf),1) > 0)
		{
			atbm_set_txpwr_by_atbm_txpwer_dcxo_cfg_file(hw_priv, strfilename, 1);
		}
	}

	atbm_open_auto_cfo(hw_priv,1);
	{
	/*
		s8 rate_txpower[23] = {0};//validfalg,data
		if(atbm_get_delta_gain(&rate_txpower[0]) ==  0){
			for(i=22;i>11;i--)
				rate_txpower[i] = rate_txpower[i-1];
			rate_txpower[11] = 1;
			{
				if(hw_priv->wsm_caps.firmwareVersion > 12040)
					err = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_RATE_TX_POWER, rate_txpower, sizeof(rate_txpower), if_id);
				else
					err = wsm_write_mib(hw_priv, WSM_MIB_ID_SET_RATE_TX_POWER, rate_txpower, 12, if_id);
				if(err < 0){
					atbm_printk_err("write mib failed(%d). \n", err);
				}
			}
		}
		*/
		u16 win_txpower = 0;
		if(hw_priv->wsm_caps.firmwareCap & BIT(30))
		{
			wsm_read_mib(hw_priv, WSM_MIB_ID_GET_WIN_TXPOWER, (void *)&win_txpower, sizeof(win_txpower), if_id);
			atbm_printk_err("win txpower:%d", win_txpower);
		}

		if(win_txpower ==  0)
		{
			if(IS_CRONUS(atbm_hw_priv_chip_id()))
			{
#if HMAC_INIT_POWER_LUT
				atbm_cronus_init_cfg_rate_power();
#endif //#if HMAC_INIT_POWER_LUT
				err = atbm_cronus_wsm_set_rate_power(hw_priv);
			}
			else
			{
#if HMAC_INIT_POWER_LUT
				atbm_init_cfg_rate_power(hw_priv);
#endif //#if HMAC_INIT_POWER_LUT
				err = atbm_rate_power_cfg_set_power(hw_priv);
			}
		}
	}

	atbm_set_channel_max_power(hw_priv, 1);

	{
		atbm_printk_err("get chip id [%x][%x][%x] \n",
							hw_priv->wsm_caps.firmwareExCap,
							hw_priv->wsm_caps.firmwareExCap >> 7,
							(hw_priv->wsm_caps.firmwareExCap >> 7) & 0x7
						);

		atbm_set_chip_type(chip_str[hw_priv->chip_version - CRONUS]);
	}

	{
		struct ieee80211_local *local = hw_to_local(hw_priv->hw);
		//container_of(hw_priv->hw, struct ieee80211_local, hw);



		if(memcmp(WIFI_COUNTRY_VAL,"00",2) == 0)
			atbm_set_country_code_on_driver(local,"01");
		else
			atbm_set_country_code_on_driver(local,WIFI_COUNTRY_VAL);

		atbm_printk_err("default country code:%s,support channel=%d\n",WIFI_COUNTRY_VAL,
							local->country_support_chan);
	}
	atbm_set_extern_pa_gpio();
	atbm_wifi_insmod_stat_set(1);
	atbm_set_freq_temp(hw_priv);
#if HMAC_INIT_POWER_LUT
	if(err != 0)
		atbm_set_txpw_temp(hw_priv);
#endif //#if HMAC_INIT_POWER_LUT
    //用户delta gain修正值设置
    atbm_set_tx_deltagain_usrdelta_by_atbm_cfg_file(hw_priv);
	/*
	* 使能 DPD。等价于 iwpriv wlan0 fwcmd dpd,2，
	* ioctl 会把逗号换成空格后再写 MIB。
	*/
	{
		static const char dpd_fwcmd[] = "dpd 2";
		int dpd_ret;
		dpd_ret = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD,
					 (void *)dpd_fwcmd, sizeof(dpd_fwcmd), 0);
		if (dpd_ret < 0)
			atbm_printk_err("default fwcmd dpd 2 fail(%d)\n", dpd_ret);
		else	
			atbm_printk_init("default enable:dpd \n");
	}
	return 0;
}


int atbm_open_auto_cfo(struct atbm_common *hw_priv,int open)
{
	char *ppm_buf="cfo 1 0 ";
	char *ppm_buf_close="cfo 0 0 ";
	int err = 0;
	if(atbm_get_cfo_allow_flag() == 0){
		atbm_printk_err("not support auto cfo! \n");
		return 0;
	}
	if(open){
		err = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, ppm_buf, 8, 0);

	}else{
		err = wsm_write_mib(hw_priv, WSM_MIB_ID_FW_CMD, ppm_buf_close, 8, 0);
	}

	if(err < 0){
		atbm_printk_err(" cfo fail!!!. \n");
	}else
		atbm_wifi_cfo_set(open);

	return err;
}

int atbm_get_work_channel(struct ieee80211_sub_if_data *sdata,int get_new_sdata)
{
	unsigned short channel = 0;
  	struct ieee80211_local *local = sdata->local;
	struct ieee80211_channel_state *chan_state = NULL;
	struct ieee80211_sub_if_data *sdata_update;
	struct ieee80211_sub_if_data *sdata_used = sdata;

	mutex_lock(&local->mtx);

	list_for_each_entry(sdata_update, &local->interfaces, list){

//		atbm_printk_err("%s,current work channel is [%d]\n", __func__,ieee80211_get_channel_mode(local, sdata_update));
		if(ieee80211_get_channel_mode(local, sdata_update) == CHAN_MODE_FIXED ||
		   ieee80211_get_channel_mode(local, sdata_update) == CHAN_MODE_HOPPING){
		    channel = 1;
			break;
		}
	}
	if(channel == 1){
		chan_state = ieee80211_get_channel_state(local, sdata_update);
		if(chan_state){
			channel = channel_hw_value(chan_state->oper_channel);
			if(get_new_sdata)
				sdata_used = sdata_update;
		}else
			channel = 0;
	}
#ifdef CONFIG_ATBM_STA_LISTEN
	else{

		if(local->listen_channel){
			channel = channel_hw_value(local->listen_channel);
			if(get_new_sdata)
				sdata_used = local->listen_sdata;
		}else
			channel = 0;
	}
#endif

	/*
	chan_state = ieee80211_get_channel_state(local, sdata);
	if((ieee80211_get_channel_mode(local, NULL) == CHAN_MODE_FIXED) && (chan_state)){
		channel = channel_hw_value(chan_state->oper_channel);
	}else {
		channel = 0;
	}
	*/
	mutex_unlock(&local->mtx);
	return channel;

}

int atbm_get_sta_wifi_connect_status(struct ieee80211_sub_if_data *sdata)
{
	struct ieee80211_sub_if_data *sdata_tmp = NULL;
	struct ieee80211_local *local = NULL;
	struct ieee80211_if_managed *ifmgd=NULL;
	struct sta_info *sta = NULL;
	unsigned int wifi_status = 0;

	local = sdata->local;
	list_for_each_entry(sdata_tmp, &local->interfaces, list){
		if (sdata_tmp->vif.type != NL80211_IFTYPE_STATION){
			continue;
		}

		if(!ieee80211_sdata_running(sdata_tmp)){
			continue;
		}

		sdata = sdata_tmp;

		ifmgd = &sdata->u.mgd;

		mutex_lock(&ifmgd->mtx);

		if(ifmgd->associated == NULL){
			mutex_unlock(&ifmgd->mtx);
			//goto unlock;
			continue;
		}

		rcu_read_lock();

		sta = sta_info_get(sdata,ifmgd->associated->bssid);

		if(sta){
			wifi_status = test_sta_flag(sta, WLAN_STA_AUTHORIZED);
			rcu_read_unlock();
			mutex_unlock(&ifmgd->mtx);
			break;
		//break;
		}

		rcu_read_unlock();
		mutex_unlock(&ifmgd->mtx);
		//break;
	}

	return wifi_status;
}



/***************************************************************************
+function name :
+			ieee80211_get_support_channel
+
+func performance:
+			Gets all the channels supported by the current chip
+
+param descriptor:
+			struct ieee80211_local *local :
+									global variable
+			char *buffer:
+					Holds a one-dimensional array of channel numbers
+			char *scan_n_channels:
+					Holds a one-dimensional array of the number of channels
+					supported by each frequency band
+return :
+		Total number of supported channels
+******************************************************************************/


/* 九安限制扫描（06fbf275）先关掉：只写 local、扫描不读，限制不生效；修完再打开。 */
#if 0
int ieee80211_get_support_channel(struct ieee80211_local *local,char *buffer,char *scan_n_channels)
{
	struct wiphy *wiphy = local->hw.wiphy;
	int i = 0,j = 0,scan_n_channel = 0;

	for (i = 0; i < IEEE80211_NUM_BANDS; i++){
		if (wiphy->bands[i]){
			scan_n_channels[i] = wiphy->bands[i]->n_channels;
			for (j = 0; j < wiphy->bands[i]->n_channels; j++) {

				/* 调用方栈缓冲只有 chan_num[50]，这里不检查长度，信道多会写越界 */
				buffer[scan_n_channel + j] = ieee80211_frequency_to_channel(wiphy->bands[i]->channels[j].center_freq);
			//	atbm_printk_err("channel:%d \n",buffer[scan_n_channel + j]);
			}
			scan_n_channel += wiphy->bands[i]->n_channels;
		}
	}

	return scan_n_channel;
}

/* 只刷新显示串，写 module_param 不会回调 setter，也不参与扫描过滤，这个功能做的有bug，不清楚是否还有人使用目前未修复 */
static char channel_limit[64]="2.4G:start[-1] end[-1]\n5G:start[-1] end[-1]";

module_param_string(channel_limit, channel_limit,64, 0644);

/* 九安限制扫描（06fbf275）：结果只写入 local->channel_* 和上面的显示串。
 * scan.c / cfg.c 不读这些字段，普通扫描和 best_ch 都不会裁信道。 */
int ieee80211_set_scan_channel_limit(struct ieee80211_local *local,struct atbm_scan_chan_limit *ch_ilmit)
{
	int channel_2_start,channel_2_end,channel_5_start,channel_5_end;
	u8 chan_num[50] = {0};
	u8 chan_cnt[5] = {0};
    struct atbm_common *hw_priv = local->hw.priv;;
	channel_2_start = ch_ilmit->channel_2_4G_start;
	channel_2_end = ch_ilmit->channel_2_4G_end;
	channel_5_start = ch_ilmit->channel_5G_start;
	channel_5_end = ch_ilmit->channel_5G_end;

	/* channel_2_start-256==-1 实际是 start==255 才清全部限制，不是用户传 -1 */
	if((channel_2_start - 256) == -1){
		local->channel_2_4G_start = -1;
		local->channel_2_4G_end = -1;
		local->channel_5G_start = -1;
		local->channel_5G_end = -1;
		snprintf(channel_limit,64,"2.4G:start[-1] end[-1]\n5G:start[-1] end[-1]");
		return 0;
	}

	ieee80211_get_support_channel(local,chan_num,chan_cnt);

	atbm_printk_err("%s,chan cnt1 = %d, chan cnt2 = %d , %d %d %d %d \n",__func__,chan_cnt[0],chan_cnt[1],
		chan_num[0],chan_num[chan_cnt[0] - 1],chan_num[chan_cnt[0]],chan_num[chan_cnt[1] + chan_cnt[0] -1 ]);
	/* 5G 范围只在 chip_version==OCEANUS 时校验，Lite/Demeter 等不查 */
	if(hw_priv->chip_version == OCEANUS){
		if((channel_5_start < chan_num[chan_cnt[0]]) ||
			(channel_5_end > chan_num[chan_cnt[1] + chan_cnt[0] -1 ]) ||
			(channel_5_start > channel_5_end)){
			atbm_printk_err("%s :start[%d] end[%d] 5G channel not vail! \n",__func__,channel_5_start,channel_5_end);
			return -EINVAL;
		}

	}
	if((channel_2_start < chan_num[0])  ||
		(channel_2_end > chan_num[chan_cnt[0] - 1]) ||
		(channel_2_start > channel_2_end)){
		atbm_printk_err("%s :start[%d] end[%d] 2.4G channel not vail! \n",__func__,channel_2_start,channel_2_end);
		return -EINVAL;
	}
	local->channel_2_4G_start = channel_2_start;
	local->channel_2_4G_end = channel_2_end;
	local->channel_5G_start = channel_5_start;
	local->channel_5G_end = channel_5_end;
	snprintf(channel_limit,64,"2.4G:start[%d] end[%d]\n5G:start[%d] end[%d]",
		channel_2_start,channel_2_end,channel_5_start,channel_5_end);
	return 0;
}
#endif


void atbm_internal_set_power_target(int power_target)
{
	int mcsLUTAddr = 0;

	atbm_printk_always("power_target:%d,0x%x\n", power_target, power_target);

	mcsLUTAddr = atbm_Get_MCS_LUT_Addr(WiFiMode, OFDMMode, ChBW, RateIndex);

	if(IS_CRONUS(atbm_hw_priv_chip_id()) || IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
		HW_WRITE_REG_BIT(mcsLUTAddr, 7, 0, (u32)power_target);//function register
	else
		HW_WRITE_REG_BIT(mcsLUTAddr, 15, 8, (u32)power_target);//function register

}

int atbm_internal_get_power_target()
{
	int mcsLUTAddr = 0;
	int power_target = 0;

	mcsLUTAddr = atbm_Get_MCS_LUT_Addr(WiFiMode, OFDMMode, ChBW, RateIndex);

	if(IS_CRONUS(atbm_hw_priv_chip_id()) || IS_OCEANUS_LITE_FM(atbm_hw_priv_chip_id()))
		power_target = (s8)HW_READ_REG_BIT(mcsLUTAddr, 7, 0);//function register
	else
		power_target = (s8)HW_READ_REG_BIT(mcsLUTAddr, 15, 8);//function register

	return power_target;
}





