/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: ts_comm_isp.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */

#ifndef __TS_COMM_ISP_H__
#define __TS_COMM_ISP_H__

#include "ts_type.h"
#include "ts_errno.h"
#include "ts_common.h"
#include "ts_comm_video.h"

// i5

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/****************************************************************************
 * MACRO DEFINITION                                                         *
 ****************************************************************************/
#define AWB_ZONE_ORIG_ROW               (32)
#define AWB_ZONE_ORIG_COLUMN            (32)
#define AE_ZONE_ROW                     (15)
#define AE_ZONE_COLUMN                  (17)

#define AWB_ZONE_BIN                              (1)

#define ISP_MAX_STITCH_NUM (1)

#define AWB_ZONE_NUM                    (AWB_ZONE_ORIG_ROW * AWB_ZONE_ORIG_COLUMN * AWB_ZONE_BIN)
#define AWB_ZONE_STITCH_MAX             (AWB_ZONE_NUM * ISP_MAX_STITCH_NUM)

#define GAMMA_NODE_NUM                  (1025)
#define PREGAMMA_NODE_NUM               (257)
#define PREGAMMA_SEG_NUM                (8)
#define ISP_BAYER_CHN_NUM               (4)

/****************************************************************************
 * GENERAL STRUCTURES                                                       *
 ****************************************************************************/
/*
ISP Error Code
0x40 = ISP_NOT_INIT
0x41 = ISP_MEM_NOT_INIT
0x42 = ISP_ATTR_NOT_CFG
0x43 = ISP_SNS_UNREGISTER
0x44 = ISP_INVALID_ADDR
0x45 = ISP_NOMEM
0x46 = ISP_NO_INT
*/
typedef enum _isp_aec_light_mode
{
    isp_normal_ae = 0,
    isp_highlight_suppress,
    isp_lowlight_strengthen,
} ISP_AEC_LIGHT_MODE;

typedef enum tsISP_ERR_CODE_E
{
    ERR_ISP_NOT_INIT                = 0x40,// ISP not init
    ERR_ISP_MEM_NOT_INIT            = 0x41,//ISP memory not init
    ERR_ISP_ATTR_NOT_CFG            = 0x42,//ISP attribute not cfg
    ERR_ISP_SNS_UNREGISTER          = 0x43,//ISP sensor unregister
    ERR_ISP_INVALID_ADDR            = 0x44,//ISP invalid address
    ERR_ISP_NOMEM                   = 0x45,//ISP nomem
    ERR_ISP_NO_INT                  = 0x46,//ISP
} ISP_ERR_CODE_E;

typedef struct
{
    TS_U32 left;   /// ROI left axis
    TS_U32 top;    /// ROI top axis
    TS_U32 width;  /// ROI width
    TS_U32 height; /// ROI height
} ROI_T;

typedef enum
{
    ISP_EXP_METERRING_MODE_CENTER           = 0,
    ISP_EXP_METERRING_MODE_AVERAGE,
    ISP_EXP_METERRING_MODE_UP_TO_DOWN,
    ISP_EXP_METERRING_MODE_DOWN_TO_UP,
    ISP_EXP_METERRING_MODE_LEFT_TO_RIGHT,
    ISP_EXP_METERRING_MODE_RIGHT_TO_LEFT,
    ISP_EXP_METERRING_MODE_MAX,
} ISP_EXP_METERING_MPDE_T;

#define TS_ERR_ISP_NULL_PTR         TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, EN_ERR_NULL_PTR)
#define TS_ERR_ISP_ILLEGAL_PARAM    TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, EN_ERR_ILLEGAL_PARAM)
#define TS_ERR_ISP_NOT_SUPPORT      TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, EN_ERR_NOT_SUPPORT)

#define TS_ERR_ISP_NOT_INIT         TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_NOT_INIT)
#define TS_ERR_ISP_MEM_NOT_INIT     TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_MEM_NOT_INIT)
#define TS_ERR_ISP_ATTR_NOT_CFG     TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_ATTR_NOT_CFG)
#define TS_ERR_ISP_SNS_UNREGISTER   TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_SNS_UNREGISTER)
#define TS_ERR_ISP_INVALID_ADDR     TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_INVALID_ADDR)
#define TS_ERR_ISP_NOMEM            TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_NOMEM)
#define TS_ERR_ISP_NO_INT           TS_DEF_ERR(TS_ID_ISP, EN_ERR_LEVEL_ERROR, ERR_ISP_NO_INT)

/*
Defines the working mode of ISP
0 = automatic mode
1 = manual mode
*/
typedef enum tsISP_OP_TYPE_E {
    E_OP_TYPE_AUTO    = 0,
    E_OP_TYPE_MANUAL = 1,
    E_OP_TYPE_BUTT
} ISP_OP_TYPE_E;

/*Defines the format of the input Bayer image*/
typedef enum tsISP_BAYER_FORMAT_E
{
    E_BAYER_RGGB    = 0,
    E_BAYER_GRBG    = 1,
    E_BAYER_GBRG    = 2,
    E_BAYER_BGGR    = 3,
    E_BAYER_BUTT
} ISP_BAYER_FORMAT_E;

/*Defines the bitwidth of the input Bayer image, used for lsc online calibration*/
typedef enum tsISP_BAYER_RAWBIT_E
{
    BAYER_RAWBIT_8BIT    = 8,
    BAYER_RAWBIT_10BIT   = 10,
    BAYER_RAWBIT_12BIT   = 12,
    BAYER_RAWBIT_14BIT   = 14,
    BAYER_RAWBIT_16BIT   = 16,
    BAYER_RAWBIT_BUTT

} ISP_BAYER_RAWBIT_E;

typedef struct{
	TS_BOOL	bOnline;
	TS_U32	u32VinoutHtotalMargin;
	TS_U32  u32VinoutVtotalMargin;
}ISP_ONLINE_PARAM_S;

/* ISP public attribute, contains the public image attribute */
typedef struct tsISP_PUB_ATTR_S
{
    RECT_S          stWndRect;      /* RW; Start position of the cropping window, image width, and image height */
    SIZE_S          stSnsSize;      /* RW; Width and height of the image output from the sensor*/
    TS_FLOAT        f32FrameRate;   /* RW; Range: [0, 0xFFFF]; For frame rate */
    ISP_BAYER_FORMAT_E  enBayer;    /* RW; Range:[0,3] ;Format:2.0;the format of the input Bayer image*/
    WDR_MODE_E      enWDRMode;      /* RW; WDR mode select*/
	//TS_BOOL			bOnline;
	ISP_ONLINE_PARAM_S	stOnlineParam;
    TS_U8           u8SnsMode;      /* RW; Range: [0, 0xFF]; Format: 8.0; For special sensor mode switches */
	TS_BOOL			bDynFpsSync;
} ISP_PUB_ATTR_S;

/*Defines the WDR mode of the ISP*/
typedef struct tsISP_WDR_MODE_S
{
    WDR_MODE_E  enWDRMode;
} ISP_WDR_MODE_S;

#if 0
typedef struct tsISP_GAMMA_ATTR_S
{
    TS_BOOL   bEnable;                     /*RW; Range:[0, 1]; Format:1.0;Enable/Disable Gamma Function*/
    TS_U16    u16Table[GAMMA_NODE_NUM];    /*RW; Range:[0, 4095]; Format:12.0;Gamma LUT nodes value*/

    ISP_GAMMA_CURVE_TYPE_E enCurveType;    /*RW; Range:[0, 3]; Format:2.0;Gamma curve type*/
} ISP_GAMMA_ATTR_S;
#else

typedef enum tsISP_GAMMA_BASE_SELECTION_E {
	ISP_GAMMA_BASIC_SELECTION_LINEAR_OUTDOOR = 0,
	ISP_GAMMA_BASIC_SELECTION_LINEAR_LOWLIGHT,
	ISP_GAMMA_BASIC_SELECTION_DOL_OUTDOOR,
	ISP_GAMMA_BASIC_SELECTION_DOL_LOWLIGHT,
	ISP_GAMMA_BASIC_SELECTION_SRGB,
	ISP_GAMMA_BASIC_SELECTION_REC709,
	ISP_GAMMA_BASIC_SELECTION_GMA1_8,
	ISP_GAMMA_BASIC_SELECTION_GMA2_0,
	ISP_GAMMA_BASIC_SELECTION_GMA2_2,
	ISP_GAMMA_BASIC_SELECTION_GMA2_4,
	ISP_GAMMA_BASIC_SELECTION_GMA2_6,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM0,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM1,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM2,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM3,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM4,
	ISP_GAMMA_BASIC_SELECTION_CUSTOM5,
	ISP_GAMMA_BASIC_SELECTION_BUTT
}ISP_GAMMA_BASE_SELECTION_E;

typedef enum tsISP_GAMMA_CONTRAST_ENHANCE_ENABLE_E{
	ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_BASIC = 0,
	ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_GCC,
	ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_GCE,
	ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_BUTT
} ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_E;

typedef struct tsISP_GAMMA_ATTR_S {
	TS_BOOL b_manual_mode_ggc;
	TS_BOOL b_ggc_enable;
	TS_U16 ggc_lowiso_thr;
	TS_U16 ggc_highiso_thr;
	TS_U16 ggc_converge_speed;
	ISP_GAMMA_BASE_SELECTION_E e_ggc_basic_selection;
	ISP_GAMMA_CONTRAST_ENHANCE_ENABLE_E e_ggc_contrast_enhance_enable;
	TS_BOOL b_ggc_contrast_auto_mode;
	TS_U16 ggc_contrast_auto_str;
	TS_U16 ggc_contrast_manual_str;
	TS_U16 ggc_dehaze_strength_light;
	TS_U16 ggc_dehaze_strength_dark;
	TS_U16 ggc_global_lumination_adj;
	TS_U8 ggc_local_lum_adj_node_0;
	TS_U8 ggc_local_lum_adj_node_1;
	TS_U8 ggc_local_lum_adj_node_2;
	TS_U8 ggc_local_lum_adj_node_3;
	TS_U8 ggc_local_lum_adj_node_4;
	TS_U8 ggc_local_lum_adj_node_5;
	TS_U8 ggc_lcoal_lum_adj_node_6;
	TS_U8 ggc_local_adaptive_node_0;
	TS_U8 ggc_local_adaptive_node_1;
	TS_U8 ggc_local_adaptive_node_2;
	TS_U8 ggc_local_adaptive_node_3;
	TS_U8 ggc_local_adaptive_node_4;
	TS_U8 ggc_local_adaptive_node_5;
	TS_U8 ggc_local_adaptive_node_6;
	TS_U16 ggc_contrast_smooth_rate;
} ISP_GAMMA_ATTR_S;
#endif

typedef struct tsISP_DEHAZE_ATTR_S {
	TS_U32 u32DeHazeStrength; //[0-8192]
} ISP_DEHAZE_ATTR_S;

typedef enum tsISP_LTM_LOG_LEVEL_E {
	ISP_LTM_LOG_LEVEL_PFF = 0,
	ISP_LTM_LOG_LEVEL_FILE,
	ISP_LTM_LOG_LEVEL_UART,
	ISP_LTM_LOG_LEVEL_BUTT
} ISP_LTM_LOG_LEVEL_E;

typedef struct tsISP_LTM_ATTR_S {
	TS_BOOL bManualModeLtm;
	ISP_LTM_LOG_LEVEL_E eLtmLogLevel;
	TS_U16 u16LtmConvergeSpeed;
	TS_U16 u16LtmSpatialFilterTime;
	TS_U16 u16LtmMinLighten;
	TS_U16 u16LtmMaxLighten;
	TS_U16 u16LtmGain;
	TS_U16 u16LtmDarkPrc;
	TS_U16 u16LtmBrightPrc;
	TS_U16 u16LtmContrastMax;
	TS_U16 u16LtmContrastMin;
	TS_BOOL bLtmGdgEnable;
	TS_U16 u16LtmTargetLdr;
	TS_U8 u8LtmHiTargetPrc;
	TS_U16 u16LtmDarkLevel;
	TS_U8 u8LtmDarkMinPrc;
	TS_U8 u8LtmDarkMaxParc;
	TS_U16 u16LtmDarkGainRatio;
	TS_U16 u16LtmAmplifyalpha;
	TS_U16 u16LtmAmplifyalphaMax;
} ISP_LTM_ATTR_S;

typedef enum tsISP_CMB_OUT_MODE_E {
	ISP_CMB_OUT_MODE_NORMAL_OUTPUT = 0,
	ISP_CMB_OUT_MODE_LONG_EXPO_FRAME,
	ISP_CMB_OUT_MODE_MEDIUM_EXPO_FRAME,
	ISP_CMB_OUT_MDOE_SHORT_EXPO_FRAME,
	ISP_CMB_OUT_MDOE_BUTT
} ISP_CMB_OUT_MODE_E;

typedef struct tsISP_CMB_ATTR_S {
	TS_BOOL bManualModeCmb;
	ISP_CMB_OUT_MODE_E eCmbOutMode;
	TS_U16 u16CmbNpMultLm;
	TS_U16 u16CmbNpMultMs;
	TS_U16 u16CmbMovLmMult;
	TS_U16 u16CmbMovMsMult;
	TS_U16 u16CmbThresh1Ms;
	TS_U16 u16CmbThresh2Ms;
	TS_U16 u16CmbThresh1Lm;
	TS_U16 u16CmbThresh2Lm;
	TS_U8 u8CmbOutputAlphaMs;
	TS_U8 u8CmbOutputAlphaLm;
	TS_U8 u8CmbOutputMs;
	TS_U8 u8CmbOutputLm;
	TS_U16 u16CmbBlLongR;
	TS_U16 u16CmbBlLongGr;
	TS_U16 u16CmbBlLongGb;
	TS_U16 u16CmbBlLongB;
	TS_U16 u16CmbBlMediumR;
	TS_U16 u16CmbBlMediumGr;
	TS_U16 u16CmbBlMediumGb;
	TS_U16 u16CmbBlMediumB;
	TS_U16 u16CmbBlShortR;
	TS_U16 u16CmbBlShortGr;
	TS_U16 u16CmbBlShortGb;
	TS_U16 u16CmbBlShortB;
} ISP_CMB_ATTR_S;

typedef struct tsISP_DOL2_NP_ATTR_S {
    TS_U16 dol2_np_lgain;
    TS_U16 dol2_np_mgain;
    TS_U16 dol2_np_trans_gain;
    TS_U16 dol2_np_fit_order;
} ISP_DOL2_NP_ATTR_S;

typedef struct tsISP_SCALE_ATTR_S {
    TS_U8 psc_roi;
    TS_U8 sca_roi;
    TS_U8 sca_dewarp;
    TS_U8 scb_roi;
    TS_U8 scb_dewarp;
    TS_U8 scd_roi;
    TS_U8 sce_roi;
} ISP_SCALE_ATTR_S;

/* statistics structs */
#define HIST_NUM        (1024)
#define BAYER_PATTERN_NUM   (4)
#define WDR_CHN_MAX         (4)
#define ISP_CHN_MAX_NUM     (4)

typedef struct tsISP_AE_STATISTICS_S
{
	TS_U32 ae0Hist[HIST_NUM];
    TS_U32 au32FEHist1024Value[ISP_CHN_MAX_NUM][HIST_NUM];                                 /*R; Range: [0x0, 0xFFFFFFFF]; Format:32.0; Global 1024 bins histogram of FE*/
    TS_U16 au16FEGlobalAvg[ISP_CHN_MAX_NUM][BAYER_PATTERN_NUM];                            /*R; Range: [0x0, 0xFFFF]; Format:16.0; Global average value of FE*/
    TS_U16 au16FEZoneAvg[ISP_CHN_MAX_NUM][AE_ZONE_ROW][AE_ZONE_COLUMN][BAYER_PATTERN_NUM]; /*R; Range: [0x0, 0xFFFF]; Format:16.0; Zone average value of FE.*/
    TS_U32 au32BEHist1024Value[HIST_NUM];                                                  /*R; Range: [0x0, 0xFFFFFFFF]; Format:32.0; Global 1024 bins histogram of BE*/
    TS_U16 au16BEGlobalAvg[BAYER_PATTERN_NUM];                                             /*R; Range: [0x0, 0xFFFF]; Format:16.0; Global average value of BE*/
    TS_U16 au16BEZoneAvg[AE_ZONE_ROW][AE_ZONE_COLUMN][BAYER_PATTERN_NUM];                  /*R; Range: [0x0, 0xFFFF]; Format:16.0; Zone average value of BE*/
} ISP_AE_STATISTICS_S;


/************ AWB*************/
#define ISP_AAC_BLOCK_NUMBER				 (ISP_AAC_BLOCK_ROW * ISP_AAC_BLOCK_COLUMN)
typedef struct tsISP_WB_STATISTICS_S
{
    TS_U16 u16GlobalR;          /*R; Range: [0x0, 0xFFFF];Global WB output Average R */
    TS_U16 u16GlobalG;          /*R; Range: [0x0, 0xFFFF];Global WB output Average G */
    TS_U16 u16GlobalB;          /*R; Range: [0x0, 0xFFFF];Global WB output Average B */
    TS_U16 u16CountAll;         /*R; Range: [0x0, 0xFFFF];normalized number of Gray points */

	TS_U16 usAWBZonePixelsCounted[ISP_AAC_BLOCK_NUMBER];
	TS_U64 ullAWBZoneRGRatioSum[ISP_AAC_BLOCK_NUMBER];
	TS_U64 ullAWBZoneBGRatioSum[ISP_AAC_BLOCK_NUMBER];

    TS_U16 au16ZoneAvgR[AWB_ZONE_NUM];            /*R; Range: [0x0, 0xFFFF];Zone Average R */
    TS_U16 au16ZoneAvgG[AWB_ZONE_NUM];            /*R; Range: [0x0, 0xFFFF];Zone Average G */
    TS_U16 au16ZoneAvgB[AWB_ZONE_NUM];            /*R; Range: [0x0, 0xFFFF];Zone Average B */
    TS_U16 au16ZoneCountAll[AWB_ZONE_NUM];        /*R; Range: [0x0, 0xFFFF];normalized number of Gray points */
} ISP_WB_STATISTICS_S;

#define ISP_AF_ZONE_ROW			 9
#define ISP_AF_ZONE_COLUMN		 9

typedef struct tsISP_AF_STATISTICS_S
{
	ts_u64 stAfStat[ISP_AF_ZONE_ROW][ISP_AF_ZONE_COLUMN];
} ISP_AF_STATISTICS_S;


typedef enum tsISP_VD_TYPE_E
{
    ISP_VD_FE_START   = 0,
    ISP_VD_FE_END,
    ISP_VD_BE_END,
	ISP_VD_FIRST_FRAME,

    ISP_VD_BUTT
} ISP_VD_TYPE_E;

typedef enum tsISP_MODULE_OSD_MODE_E {
	ISP_MODULE_OSD_MODE_DISABLE = 0,
	ISP_MODULE_OSD_MODE_HISTOGRAM,
	ISP_MODULE_OSD_MESH_GRID,
	ISP_MODULE_OSD_MODE_IMAHE_PSNR,
	ISP_MODULE_OSD_MODE_BUTT
} ISP_MODULE_OSD_MODE_E;

typedef enum tsISP_TPG_MODE_E {
	ISP_MODULE_TPG_MODE_NOT = 0,
	ISP_MODULE_TPG_COLOR_BAR,
	ISP_MODULE_TPG_COLOR_BAR_MONO,
	ISP_MODULE_TPG_MONO_PATCH,
	ISP_MODULE_TPG_SIMPLE_COLOR,
	ISP_MODULE_TPG_SHIFTING_COLOR_BAR,
	ISP_MODULE_TPG_SHIFTING_COLOR_BAR_MONO,
	ISP_MODULE_TPG_BUTT
} ISP_TPG_MODE_E;

typedef enum tsISP_DEBUG_OUT_MODE_E{
	ISP_DEBUG_OUT_MODE_INPUT_CHN_0 = 0,
	ISP_DEBUG_OUT_MODE_VIN0,
	ISP_DEBUG_OUT_MODE_TPG0,
	ISP_DEBUG_OUT_MODE_LIN0,
	ISP_DEBUG_OUT_MODE_DPC,
	ISP_DEBUG_OUT_MODE_RNR,
	ISP_DEBUG_OUT_MODE_CAC,/**Not support in dt56**/
	ISP_DEBUG_OUT_MODE_BLC,
	ISP_DEBUG_OUT_MODE_DGN,
	ISP_DEBUG_OUT_MODE_LSC,
	ISP_DEBUG_OUT_MODE_WBG,
	ISP_DEBUG_OUT_MODE_LTM,
	ISP_DEBUG_OUT_MODE_DMS,
	ISP_DEBUG_OUT_MODE_CCM,
	ISP_DEBUG_OUT_MODE_DPF,
	ISP_DEBUG_OUT_MODE_GGC,
	ISP_DEBUG_OUT_MODE_DTH,
	ISP_DEBUG_OUT_MODE_CSC1,
	ISP_DEBUG_OUT_MODE_CSC2A,
	ISP_DEBUG_OUT_MODE_MVD,
	ISP_DEBUG_OUT_MODE_CNR_LSH,
	ISP_DEBUG_OUT_MODE_INPUT_CHN_1,
	ISP_DEBUG_OUT_MODE_VIN1,
	ISP_DEBUG_OUT_MODE_INPUT_CHN_2,
	ISP_DEBUG_OUT_MODE_VIN2,
	ISP_DEBUG_OUT_MODE_TNR,
	ISP_DEBUG_OUT_MODE_BUTT
} ISP_DEBUG_OUT_MODE_E;

typedef struct tsISP_MODULE_BYPASS_S {
	ts_u32 bypass_dpc : 1;
	ts_u32 bypass_rnr : 1;
	ts_u32 bypass_dms : 1;
	ts_u32 bypass_lsh : 1;
	ts_u32 bypass_cnr : 1;
	ts_u32 bypass_mvd : 1;
	ts_u32 bypass_tnr : 1;
	ts_u32 bypass_cac : 1;
	ts_u32 bypass_ltm : 1;
	ts_u32 bypass_cmb : 1;
	ts_u32 bypass_dpf : 1;
	ts_u32 rsv_21 : 21;
} ISP_MODULE_BYPASS_S;

typedef struct tsISP_GENERAL_TOP_S
{
	ISP_MODULE_OSD_MODE_E e_osd_mode;
	ISP_TPG_MODE_E e_tpg_mode;
	TS_U8 tpg_shift_speed;
	TS_BOOL b_manual_mode_all_module;
	ISP_MODULE_BYPASS_S st_bypass;
	ISP_DEBUG_OUT_MODE_E e_debug_out_mode;
	TS_U8 skip_frame;
	TS_U8 out_index;
	TS_U8 disp_type;
} ISP_GENERAL_TOP_S;

typedef struct tsISP_USR_PREFERENCE_S{
	TS_U32	brightness;
	TS_U32	contrast;
	TS_U32	saturation;
	TS_U32	sharpness;
	TS_U32	chrominance;
	TS_U32	raw_denoise;	/* 2D */
	TS_U32	yuv_denoise;	/* 3D */
}ISP_USR_PREFERENCE_S;

typedef enum tsISP_DUMP_VIN_ZSL_STROBE_E {
	ISP_DUMP_VIN_ZSL_STROBE_NORMAL = 0,
	ISP_DUMP_VIN_ZSL_STROBE_720p,
	ISP_DUMP_VIN_ZSL_STROBE_1080p,
	ISP_DUMP_VIN_ZSL_STROBE_640x480,
	ISP_DUMP_VIN_ZSL_STROBE_BUTT
} ISP_DUMP_VIN_ZSL_STROBE_E;

typedef enum tsISP_DUMP_VIN_ZSL_LOAD_E {
	ISP_DUMP_VIN_ZSL_LOAD_1080p = 0,
	ISP_DUMP_VIN_ZSL_LOAD_720p,
	ISP_DUMP_VIN_ZSL_LOAD_640x480,
	ISP_DUMP_VIN_ZSL_LOAD_BUTT
} ISP_DUMP_VIN_ZSL_LOAD_E;
	
typedef enum tsISP_VIN_DUMP_RAW_MODE_E {
	ISP_VIN_DUMP_RAW_MODE_SENSOR_RAW16_OR_RAW12 = 0,
	ISP_VIN_DUMP_RAW_MODE_FBC_RAW8,
	ISP_VIN_DUMP_RAW_MODE_CMB_RAW20,
	ISP_VIN_DUMP_RAW_MODE_CMB_RAW16,
	ISP_VIN_DUMP_RAW_MODE_LTM_RAW12,
	ISP_VIN_DUMP_RAW_MODE_L2Q_RAW12,
	ISP_VIN_DUMP_RAW_MODE_LTM_AMD_L2Q_RAW12,
	ISP_VIN_DUMP_RAW_MODE_BUTT
} ISP_VIN_DUMP_RAW_MODE_E;

typedef struct tsISP_GENERALDUMP_ATTR_S {
	ISP_DUMP_VIN_ZSL_STROBE_E e_vin_zsl_strobe;
	ISP_DUMP_VIN_ZSL_LOAD_E e_vin_zsl_load;
	TS_U8 vin_dump_multi_cam_index;
	ISP_VIN_DUMP_RAW_MODE_E e_vin_dump_raw_mode;
	TS_U16 vin_dump_raw;
	TS_U16 vin_win_sv_dump0;
	TS_U16 vin_win_ev_dump0;
	TS_U16 vin_win_sh_dump0;
	TS_U16 vin_win_eh_dump0;
	TS_U16 vin_win_sv_dump1;
	TS_U16 vin_win_ev_dump1;
	TS_U16 vin_win_sh_dump1;
	TS_U16 vin_win_eh_dump1;
	TS_U16 vout0_dump_yuv420_8bit;
	TS_U16 vout0_dump_yuv422_8bit;
	TS_U16 vout0_dump_rgb24;
	TS_U16 vout0_dump_rgb888;
	TS_U16 vout0_dump_rgb10;
	TS_U16 vout0_dump_rgb565;
	TS_U16 vout2_dump_rgb24;
	TS_U16 vout3_dump_tnr_yuv420_8bit;
	TS_U16 vout1_dump_yuv420_8bit;
	TS_U16 vout2_dump_yuv420_8bit;
	TS_U16 vout3_dump_sce_yuv420_8bit;
	TS_BOOL b_vout_save_at_the_same_time;
	TS_U8 vout_dump_dm_select_r0;
	TS_U8 vout_dump_dm_select_r1;
	TS_U8 vout_dump_tnr_select_r0;
	TS_U8 vout_dump_tnr_select_r1;
	TS_U8 vout_dump_csc2_select_r0;
	TS_U8 vout_dump_csc2_select_r1;
	TS_U8 vout_simultaneous_dump_frame;
	TS_U8 vout0_cut16_9;
	TS_U8 vout1_cut16_9;
	TS_U8 vout2_cut16_9;
	TS_U8 vout3_cut16_9;
	TS_U16 vin_load4_ch_raw;
	TS_BOOL b_vin_ddr_process_enable;
	TS_U16 vin_ddr_process_num;
	TS_U8 vin_ddr_process_fps;
} ISP_GENERALDUMP_ATTR_S;

typedef enum tsISP_DPF_DEBUG_MODE_E {
	ISP_DPF_DEBUG_MODE_NORMAL_OUTPUT = 0,
	ISP_DPF_DEBUG_MODE_HUE_MASK_MAP,
	ISP_DPF_DEBUG_MODE_SATURATION_MASK_MAP,
	ISP_DPF_DEBUG_MODE_SAD_MASK_MAP,
	ISP_DPF_DEBUG_MODE_CONTRAST_MASK_MAP,
	ISP_DPF_DEBUG_MODE_DPF_AFFECTIVE_AREA_MASK_MAP,
	ISP_DPF_DEBUG_MODE_BUTT
} ISP_DPF_DEBUG_MODE_E;

#pragma pack(1)

//for tuningTool start
#define DYNAMIC_TAB(PARAM_T, TAB_NAME)            \
struct                      \
{                                                   \
    TS_U32  validSize;                                 \
    struct                                          \
    {                                               \
        TS_U32     region;                             \
        /* Require type of u32 for each param */    \
        PARAM_T params;                             \
    } tab[15];                  \
} TAB_NAME

typedef struct
{
    TS_U32  sdeContrastY;       /// default 1024, [0:4096]
    TS_U32  sdeBrightness;   /// default 1024, [0:4096]
    TS_U32  sdeSatRatioU;       /// sde staturation ratio for u, default 1024, [0,4096]
    TS_U32  sdeSatRatioV;       /// sde staturation ratio for v, default 1024, [0,4096]
    TS_U32  sdeContrastU;    /// default 1024, [0:4096]
    TS_U32  sdeContrastV;    /// default 1024, [0:4096]
} ISP_SDE_LUX_PARAM_S;

typedef struct
{
    TS_U32  sdeContrastY;       /// default 1024, [0:4096]
    TS_U32  sdeBrightness;   /// default 1024, [0:4096]
    TS_U32  sdeSatRatioU;       /// sde staturation ratio for u, default 1024, [0,4096]
    TS_U32  sdeSatRatioV;       /// sde staturation ratio for v, default 1024, [0,4096]
    TS_U32  sdeContrastU;    /// default 1024, [0:4096]
    TS_U32  sdeContrastV;    /// default 1024, [0:4096]
} ISP_SDE_GAIN_PARAM_S;

typedef struct
{
    TS_U32  sdeContrastY;       /// default 1024, [0:4096]
    TS_U32  sdeBrightness;   /// default 1024, [0:4096]
    TS_U32  sdeSatRatioU;       /// sde staturation ratio for u, default 1024, [0,4096]
    TS_U32  sdeSatRatioV;       /// sde staturation ratio for v, default 1024, [0,4096]
    TS_U32  sdeContrastU;    /// default 1024, [0:4096]
    TS_U32  sdeContrastV;    /// default 1024, [0:4096]
} ISP_SDE_MANUAL_PARAM_S;

typedef struct
{
    DYNAMIC_TAB(ISP_SDE_LUX_PARAM_S, sdeLuxInterpTab);
    DYNAMIC_TAB(ISP_SDE_GAIN_PARAM_S, sdeGainSwitchTab);
    DYNAMIC_TAB(ISP_SDE_GAIN_PARAM_S, sdeGainSwitchTabHot);
} ISP_SDE_AUTO_PARAM_S;

typedef struct 
{
    /// static parameters
    TS_BOOL sdeBypass;
    TS_BOOL sdeTuneEnable;   /// default 1, [0:1], SDE tuning enable/disable
    TS_BOOL sdeNegEn;        /// default 0,[0:1]
    TS_U16  sdeSaturation;   /// default 1024, [0:4096]
    TS_U16  sdeHue;          /// default 0, [0:63]
    TS_U16  sdeClipYLow;     /// default 0, [0:1023]
    TS_U16  sdeClipYHigh;    /// default 0, [0:1023]
    ISP_OP_TYPE_E opType;     /// default 0, [0:1]

    ISP_SDE_MANUAL_PARAM_S manualParam;
    ISP_SDE_AUTO_PARAM_S autoParam;
} ISP_SDE_S;

typedef struct
{
    TS_U32  ggcAdvCurveContrastManualStr;      /// default 20,[0:100], Global contrast strength(not used in auto mode)
    TS_U32  ggcAdvCurveContrastAutoMode;       /// default 1, [0:1], Enable of global contrast auto mode
    TS_U32  ggcAdvCurveContrastAutoStr;         /// default 250, [0:2000], Target of global contrast in auto mode
    TS_U32  ggcAdvCurveContrastSmoothRate;     /// default 220, [0:256], Smooth rate when scene changes

    TS_U32  ggcAdvCurveDehazeStrLight;    /// default 0, [0:8192], Hist cut in light area
    TS_U32  ggcAdvCurveDehazeStrDark;     /// default 0, [0:8192], Hist cut in dark area
    TS_U32  ggcAdvCurveGlobalLuminationAdj;    /// default 128, [0:256], Global lumination adjust

    TS_U32   ggcAdvCurveLocalAdaptiveNode0;     /// default 0, [0:100], Local adaptive in node 0
    TS_U32   ggcAdvCurveLocalAdaptiveNode1;     /// default 0, [0:100], Local adaptive in node 1
    TS_U32   ggcAdvCurveLocalAdaptiveNode2;     /// default 0, [0:100], Local adaptive in node 2
    TS_U32   ggcAdvCurveLocalAdaptiveNode3;     /// default 0, [0:100], Local adaptive in node 3
    TS_U32   ggcAdvCurveLocalAdaptiveNode4;     /// default 0, [0:100], Local adaptive in node 4
    TS_U32   ggcAdvCurveLocalAdaptiveNode5;     /// default 0, [0:100], Local adaptive in node 5
    TS_U32   ggcAdvCurveLocalAdaptiveNode6;     /// default 0, [0:100], Local adaptive in node 6

    TS_U32  ggcAdvCurveLocalLumAdjNode0;        /// default 50, [0:100], Lum adjust in node 0
    TS_U32  ggcAdvCurveLocalLumAdjNode1;        /// default 50, [0:100], Lum adjust in node 1
    TS_U32  ggcAdvCurveLocalLumAdjNode2;        /// default 50, [0:100], Lum adjust in node 2
    TS_U32  ggcAdvCurveLocalLumAdjNode3;        /// default 50, [0:100], Lum adjust in node 3
    TS_U32  ggcAdvCurveLocalLumAdjNode4;        /// default 50, [0:100], Lum adjust in node 4
    TS_U32  ggcAdvCurveLocalLumAdjNode5;        /// default 50, [0:100], Lum adjust in node 5
    TS_U32  ggcAdvCurveLocalLumAdjNode6;        /// default 50, [0:100], Lum adjust in node 6
} ISP_GGC_LUX_ADV_PARAM_S;

typedef struct
{
    TS_U32   ggcAdvCurveContrastManualStr;      /// default 20,[0:100], Global contrast strength(not used in auto mode)
    TS_U32 ggcAdvCurveContrastAutoMode;       /// default 1, [0:1], Enable of global contrast auto mode
    TS_U32  ggcAdvCurveContrastAutoStr;         /// default 250, [0:2000], Target of global contrast in auto mode
    TS_U32  ggcAdvCurveContrastSmoothRate;     /// default 220, [0:256], Smooth rate when scene changes

    TS_U32  ggcAdvCurveDehazeStrLight;    /// default 0, [0:8192], Hist cut in light area
    TS_U32  ggcAdvCurveDehazeStrDark;     /// default 0, [0:8192], Hist cut in dark area
    TS_U32  ggcAdvCurveGlobalLuminationAdj;    /// default 128, [0:256], Global lumination adjust

    TS_U32   ggcAdvCurveLocalAdaptiveNode0;     /// default 0, [0:100], Local adaptive in node 0
    TS_U32   ggcAdvCurveLocalAdaptiveNode1;     /// default 0, [0:100], Local adaptive in node 1
    TS_U32   ggcAdvCurveLocalAdaptiveNode2;     /// default 0, [0:100], Local adaptive in node 2
    TS_U32   ggcAdvCurveLocalAdaptiveNode3;     /// default 0, [0:100], Local adaptive in node 3
    TS_U32   ggcAdvCurveLocalAdaptiveNode4;     /// default 0, [0:100], Local adaptive in node 4
    TS_U32   ggcAdvCurveLocalAdaptiveNode5;     /// default 0, [0:100], Local adaptive in node 5
    TS_U32   ggcAdvCurveLocalAdaptiveNode6;     /// default 0, [0:100], Local adaptive in node 6

    TS_U32  ggcAdvCurveLocalLumAdjNode0;        /// default 50, [0:100], Lum adjust in node 0
    TS_U32  ggcAdvCurveLocalLumAdjNode1;        /// default 50, [0:100], Lum adjust in node 1
    TS_U32  ggcAdvCurveLocalLumAdjNode2;        /// default 50, [0:100], Lum adjust in node 2
    TS_U32  ggcAdvCurveLocalLumAdjNode3;        /// default 50, [0:100], Lum adjust in node 3
    TS_U32  ggcAdvCurveLocalLumAdjNode4;        /// default 50, [0:100], Lum adjust in node 4
    TS_U32  ggcAdvCurveLocalLumAdjNode5;        /// default 50, [0:100], Lum adjust in node 5
    TS_U32  ggcAdvCurveLocalLumAdjNode6;        /// default 50, [0:100], Lum adjust in node 6
} ISP_GGC_GAIN_ADV_PARAM_S;

typedef struct
{
    TS_U32  ggcBaseCurve[129];
} ISP_GGC_LUX_BASE_PARAM_S;

typedef struct
{
    TS_U32  ggcBaseCurve[129];
} ISP_GGC_GAIN_BASE_PARAM_S;

typedef struct{
    TS_U32  ggcBaseCurve[129];                    /// default 0, [0:19], Several preset GGC cuve selection, refer to calibration param struct CalibrationToneCurve, if exceed max index will enable cuve interpolation

    TS_U32   ggcAdvCurveContrastManualStr;      /// default 20,[0:100], Global contrast strength(not used in auto mode)
    TS_U32 ggcAdvCurveContrastAutoMode;       /// default 1, [0:1], Enable of global contrast auto mode
    TS_U32  ggcAdvCurveContrastAutoStr;        /// default 250, [0:2000], Target of global contrast in auto mode
    TS_U32  ggcAdvCurveContrastSmoothRate;     /// default 220, [0:256], Smooth rate when scene changes

    TS_U32  ggcAdvCurveDehazeStrLight;         /// default 0, [0:8192], Hist cut in light area
    TS_U32  ggcAdvCurveDehazeStrDark;          /// default 0, [0:8192], Hist cut in dark area
    TS_U32  ggcAdvCurveGlobalLuminationAdj;    /// default 128, [0:256], Global lumination adjust

    TS_U32   ggcAdvCurveLocalAdaptiveNode0;     /// default 0, [0:100], Local adaptive in node 0
    TS_U32   ggcAdvCurveLocalAdaptiveNode1;     /// default 0, [0:100], Local adaptive in node 1
    TS_U32   ggcAdvCurveLocalAdaptiveNode2;     /// default 0, [0:100], Local adaptive in node 2
    TS_U32   ggcAdvCurveLocalAdaptiveNode3;     /// default 0, [0:100], Local adaptive in node 3
    TS_U32   ggcAdvCurveLocalAdaptiveNode4;     /// default 0, [0:100], Local adaptive in node 4
    TS_U32   ggcAdvCurveLocalAdaptiveNode5;     /// default 0, [0:100], Local adaptive in node 5
    TS_U32   ggcAdvCurveLocalAdaptiveNode6;     /// default 0, [0:100], Local adaptive in node 6

    TS_U32  ggcAdvCurveLocalLumAdjNode0;        /// default 50, [0:100], Lum adjust in node 0
    TS_U32  ggcAdvCurveLocalLumAdjNode1;        /// default 50, [0:100], Lum adjust in node 1
    TS_U32  ggcAdvCurveLocalLumAdjNode2;        /// default 50, [0:100], Lum adjust in node 2
    TS_U32  ggcAdvCurveLocalLumAdjNode3;        /// default 50, [0:100], Lum adjust in node 3
    TS_U32  ggcAdvCurveLocalLumAdjNode4;        /// default 50, [0:100], Lum adjust in node 4
    TS_U32  ggcAdvCurveLocalLumAdjNode5;        /// default 50, [0:100], Lum adjust in node 5
    TS_U32  ggcAdvCurveLocalLumAdjNode6;        /// default 50, [0:100], Lum adjust in node 6
} ISP_GGC_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_GGC_LUX_BASE_PARAM_S, ggcBaseCurveLuxInterpLut);
    DYNAMIC_TAB(ISP_GGC_GAIN_BASE_PARAM_S, ggcBaseCurveGainInterpLut);
    DYNAMIC_TAB(ISP_GGC_LUX_ADV_PARAM_S, ggcAdvCurveLuxInterpParam);
    DYNAMIC_TAB(ISP_GGC_GAIN_ADV_PARAM_S, ggcAdvCurveGainInterpParam);
} ISP_GGC_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL ggcBypass;
    TS_BOOL ggcTuneEnable;               /// default 1, [0:1], GGC tuning enable/disable
    TS_U8   ggcContrastEnhanceMode;      /// default 2, [0:2], [0]BasicCurve, [1]AdvCurve, [2]BasicCurve+AdvCurve
    TS_U8   ggcBaseCurveConvergeSpeed;   /// default 50,[10:100], Auto GGC curve switch convergence speed (100 as fastest)
    ISP_OP_TYPE_E opBaseCurveType;        /// default 0, [0:1]
    ISP_OP_TYPE_E opAdvCurveType;         /// default 0, [0:1]
    TS_U32 ggcBaseCurve[129];            /// read only
    // TS_U32 ggcAdvCurve[129];             /// read only

    ISP_GGC_MANUAL_PARAM_S manualParam;
    ISP_GGC_AUTO_PARAM_S autoParam;
} ISP_GGC_S;

/***************************************************
*                      BLC                          *
 ***************************************************/
typedef struct
{
    TS_U32 normalBlcR;      /// default 0, [0:65535]
    TS_U32 normalBlcGr;     /// default 0, [0:65535]
    TS_U32 normalBlcGb;     /// default 0, [0:65535]
    TS_U32 normalBlcB;      /// default 0, [0:65535]
    TS_U32 lncBlcL;         /// default 0, [0:4095]
    TS_U32 lncBlcM;         /// default 0, [0:4095]
    TS_U32 lncBlcS;         /// default 0, [0:4095]
    TS_U32 lncBlcVs;        /// default 0, [0:4095]
    TS_U32 dolLBlcR;        /// default 0, [0:4095]
    TS_U32 dolLBlcGr;       /// default 0, [0:4095]
    TS_U32 dolLBlcGb;       /// default 0, [0:4095]
    TS_U32 dolLBlcB;        /// default 0, [0:4095]
    TS_U32 dolMBlcR;        /// default 0, [0:4095]
    TS_U32 dolMBlcGr;       /// default 0, [0:4095]
    TS_U32 dolMBlcGb;       /// default 0, [0:4095]
    TS_U32 dolMBlcB;        /// default 0, [0:4095]
    TS_U32 dolSBlcR;        /// default 0, [0:4095]
    TS_U32 dolSBlcGr;       /// default 0, [0:4095]
    TS_U32 dolSBlcGb;       /// default 0, [0:4095]
    TS_U32 dolSBlcB;        /// default 0, [0:4095]
} ISP_BLC_GAIN_PARAM_S;

typedef struct{
    TS_U32 normalBlcR;      /// default 0, [0:65535]
    TS_U32 normalBlcGr;     /// default 0, [0:65535]
    TS_U32 normalBlcGb;     /// default 0, [0:65535]
    TS_U32 normalBlcB;      /// default 0, [0:65535]
    TS_U32 lncBlcL;         /// default 0, [0:4095]
    TS_U32 lncBlcM;         /// default 0, [0:4095]
    TS_U32 lncBlcS;         /// default 0, [0:4095]
    TS_U32 lncBlcVs;        /// default 0, [0:4095]
    TS_U32 dolLBlcR;        /// default 0, [0:4095]
    TS_U32 dolLBlcGr;       /// default 0, [0:4095]
    TS_U32 dolLBlcGb;       /// default 0, [0:4095]
    TS_U32 dolLBlcB;        /// default 0, [0:4095]
    TS_U32 dolMBlcR;        /// default 0, [0:4095]
    TS_U32 dolMBlcGr;       /// default 0, [0:4095]
    TS_U32 dolMBlcGb;       /// default 0, [0:4095]
    TS_U32 dolMBlcB;        /// default 0, [0:4095]
    TS_U32 dolSBlcR;        /// default 0, [0:4095]
    TS_U32 dolSBlcGr;       /// default 0, [0:4095]
    TS_U32 dolSBlcGb;       /// default 0, [0:4095]
    TS_U32 dolSBlcB;        /// default 0, [0:4095]
} ISP_BLC_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_BLC_GAIN_PARAM_S,blcGainInterpTab);
    DYNAMIC_TAB(ISP_BLC_GAIN_PARAM_S,blcGainInterpTabHot);
} ISP_BLC_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL blcBypass;
    TS_BOOL blcTuneEnable;    /// default 0, [0:1], BLC tuning enable/disable;
                           /// tuning blc will override calibration blc if blcTuneEnable is TRUE
    // BOOL blcBypass;       /// default 0, [0:1]
    TS_BOOL blcEn;        /// default 0,[0:1]    /// dynamic parameters
    ISP_OP_TYPE_E opType;     /// default 0, [0:1]

    // DYNAMIC_TABLE(blc_core_param_by_gain_t, blcGainInterpTab);
    ISP_BLC_MANUAL_PARAM_S manualParam;
    ISP_BLC_AUTO_PARAM_S autoParam;
} ISP_BLC_S;

/***************************************************
*                        LSC                        *
 ***************************************************/
/// LSC Params
typedef struct
{
    TS_U32       lscStrength;          /// default 1024, [0:2047], LSC strength
} ISP_LSC_GAIN_PARAM_S;

typedef struct
{
    TS_U32       lscStrength;
} ISP_LSC_MANUAL_PARAM_S;

typedef struct 
{
    DYNAMIC_TAB(ISP_LSC_GAIN_PARAM_S, lscGainInterpTab);
} ISP_LSC_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL       lscBypass;
    TS_BOOL       lscTuneEnable;         /// default 1, [0:1], LSC tuning enable/disable
    TS_BOOL       lscEn;         /// default 1, [0:1], LSC tuning enable/disable
    // BOOL       lscBypass;         /// default 1, [0:1], LSC tuning enable/disable
    ISP_OP_TYPE_E  opType;         /// default 1, [0:1], LSC tuning enable/disable

    ISP_LSC_MANUAL_PARAM_S manualParam;
    ISP_LSC_AUTO_PARAM_S autoParam;
} ISP_LSC_S;


/***************************************************
*                      CCM                          *
 ***************************************************/
typedef struct
{
    TS_U32 ccmSaturation;      /// default 256, [0:512],
} ISP_CCM_GAIN_PARAM_S;

typedef struct
{
    TS_U32 ccmSaturation;      /// default 256, [0:512],
} ISP_CCM_LUX_PARAM_S;

typedef struct{
    TS_U32 ccmSaturation;
    TS_S32 ccmMatrixManual[9];
} ISP_CCM_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_CCM_GAIN_PARAM_S, ccmGainInterpTab);
    DYNAMIC_TAB(ISP_CCM_LUX_PARAM_S, ccmLuxInterpTab);
    DYNAMIC_TAB(ISP_CCM_GAIN_PARAM_S, ccmGainInterpTabHot);

} ISP_CCM_AUTO_PARAM_S;
/// It's for color api configuration
typedef struct
{
    /// static parameters
    TS_BOOL ccmBypass;           /// default 0, [0:1]
    TS_BOOL ccmTuneEnable;       /// default 1, [0:1]
    TS_BOOL ccmEn;               /// default 1, [0:1]
    // BOOL ccmBypass;           /// default 1, [0:1]
    ISP_OP_TYPE_E opType;         /// default 0, [0:1]
    TS_U32     ccmIndex;         /// [0,8]color matrix index  only read
    TS_U32     interPara;        /// [0:256] intermediate parameter only read

    ISP_CCM_MANUAL_PARAM_S manualParam;
    ISP_CCM_AUTO_PARAM_S autoParam;
} ISP_CCM_S;

/***************************************************
*                      DPC                          *
 ***************************************************/
typedef struct
{
    TS_U32  dpcByp;          /// default 0, [0:1], DPC bypass mode enable/disable
    TS_U32  dpcGeEn;         /// default 0, [0:1], Green equalization tuning enable/disable
} ISP_DPC_SWITCH_GAIN_PARAM_S;

typedef struct
{
    TS_U32  dpcIntplAlpha;   /// default 0, [0:256], Alpha value from correction value to median value for defective pixel
    TS_U32  dpcDivSlp;       /// default 1, [0:4095], Deviation  adjust slope
    TS_U32  dpcDivThr;       /// default 0, [0:4095], Deviation  adjust threshold (This will be Manual in future version)
    TS_U32  dpcStdevMaskThr; /// default 10, [0:4095], Deviation  judgement threshold
    TS_U32  dpcDpDisThr;     /// default 200, [0:4095], Edge(not defective) judgement threshold
    TS_U32  dpcCurMedThr;    /// default 16, [0:4095], Current pixel ratio threshold to median value for judgement
    TS_U32  dpcGeStr;        /// default 100, [0:4095], Green equalization strength
    TS_U32  dpcGeThr;        /// default 0, [0:255], GE judgement mask threshold (This will be Manual in future version)
    TS_U32  dpcGeSen;        /// default 256, [0:4095], GE local deviation  sensitivity (This will be Manual in future version)
    TS_U32  dpcGeSlope;      /// default 256, [0:4095], GE judgement mask slope (This will be Manual in future version)
    TS_U32  dpcNpGain;       /// default 64, [0:4095], GE noise profile modulation gain
    TS_U32  dpcNpOffset;     /// default 0, [0:4095], GE noise profile modulation offset
} ISP_DPC_GAIN_PARAM_S;

typedef struct{
    TS_U32  dpcByp;          /// default 0, [0:1], DPC bypass mode enable/disable
    TS_U32  dpcGeEn;         /// default 0, [0:1], Green equalization tuning enable/disable
    TS_U32  dpcIntplAlpha;   /// default 0, [0:256], Alpha value from correction value to median value for defective pixel
    TS_U32  dpcDivSlp;       /// default 1, [0:4095], Deviation  adjust slope
    TS_U32  dpcDivThr;       /// default 0, [0:4095], Deviation  adjust threshold (This will be Manual in future version)
    TS_U32  dpcStdevMaskThr; /// default 10, [0:4095], Deviation  judgement threshold
    TS_U32  dpcDpDisThr;     /// default 200, [0:4095], Edge(not defective) judgement threshold
    TS_U32  dpcCurMedThr;    /// default 16, [0:4095], Current pixel ratio threshold to median value for judgement
    TS_U32  dpcGeStr;        /// default 100, [0:4095], Green equalization strength
    TS_U32  dpcGeThr;        /// default 0, [0:255], GE judgement mask threshold (This will be Manual in future version)
    TS_U32  dpcGeSen;        /// default 256, [0:4095], GE local deviation  sensitivity (This will be Manual in future version)
    TS_U32  dpcGeSlope;      /// default 256, [0:4095], GE judgement mask slope (This will be Manual in future version)
    TS_U32  dpcNpGain;       /// default 64, [0:4095], GE noise profile modulation gain
    TS_U32  dpcNpOffset;     /// default 0, [0:4095], GE noise profile modulation offset
} ISP_DPC_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_DPC_SWITCH_GAIN_PARAM_S, dpcGainSwitchTab);
    DYNAMIC_TAB(ISP_DPC_GAIN_PARAM_S, dpcGainInterpTab);
} ISP_DPC_AUTO_PARAM_S;

/// DPC tune param
typedef struct
{
    /// static parameters
    TS_BOOL dpcBypass;
    TS_BOOL dpcTuneEnable;          /// default 1, [0:1], DPC tuning enable/disable
    TS_BOOL dpcEn;       /// default 0, [0:1]
    ISP_OP_TYPE_E opType;     /// default 0, [0:1]
    /// dynamic parameters
    ISP_DPC_MANUAL_PARAM_S manualParam;
    ISP_DPC_AUTO_PARAM_S autoParam;
} ISP_DPC_S;
/***************************************************
*                      RNR                          *
 ***************************************************/
///RNR region params auto by Gain
typedef struct
{
    TS_U32  rnr_g_dns_str;          /// default 8, [0:63], 
    TS_U32  rnr_rb_dns_str;         /// default 8, [0:63],    
    TS_U32  rnr_ns_thr;             /// default 18, [0:255],
    TS_U32  rnr_ns_lvl;             /// default 18, [0:255], 
    TS_U32  rnr_ns_slp;             /// default 8, [0:31], 
    TS_U32  rnr_edge_th_en;         /// default 1, [0:1], 
    TS_U32  rnr_max_edge_thr;       /// default 63, [0:1023], 
} ISP_RNR_BY_GAIN_PARAM_S;

typedef struct{
    TS_U32  rnr_g_dns_str;          /// default 8, [0:63], 
    TS_U32  rnr_rb_dns_str;         /// default 8, [0:63],
    TS_U32  rnr_ns_thr;             /// default 18, [0:255],
    TS_U32  rnr_ns_lvl;             /// default 18, [0:255], 
    TS_U32  rnr_ns_slp;             /// default 8, [0:31], 
    TS_U32  rnr_edge_th_en;         /// default 1, [0:1], 
    TS_U32  rnr_max_edge_thr;       /// default 63, [0:1023], 
} ISP_RNR_MANUAL_PARAM_S; 

typedef struct{
    DYNAMIC_TAB(ISP_RNR_BY_GAIN_PARAM_S, rnrGainInterpTab);
    DYNAMIC_TAB(ISP_RNR_BY_GAIN_PARAM_S, rnrGainInterpTabHot);
} ISP_RNR_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL rnrBypass;
    TS_BOOL rnrTuneEnable;   /// default 1, [0:1], rnr tuning enable/disable
    ISP_OP_TYPE_E opType;     /// default 0, [0:1]

    ISP_RNR_MANUAL_PARAM_S manualParam;
    ISP_RNR_AUTO_PARAM_S autoParam;
} ISP_RNR_S;


/***************************************************
*                      NP                           *
 ***************************************************/
///NP region params auto by Gain
typedef struct
{
    TS_U32    NPLutTab[128];
} ISP_NP_LUT_BY_GAIN_PARAM_S;

typedef struct{
    TS_U32    NPLutTab[128]; 
} ISP_NP_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_NP_LUT_BY_GAIN_PARAM_S, npLutTab);
} ISP_NP_AUTO_PARAM_S;
typedef struct
{
    /// static parameters
    TS_BOOL npBypass;       /// default 0, [0:1], NP bypass mode enable/disable
    TS_BOOL npTuneEnable;  /// default 1, [0:1], NP tuning enable/disable
    TS_BOOL npEn;          /// default 1, [0:1]
    TS_U32  LGain;         /// default 128, [1:4096], NP moduation gain for L frame, 128 for 1x
    TS_U32  MGain;         /// default 182, [1:4096], NP moduation gain for M frame, 128 for 1x
    TS_U32  TransGain;     /// default 0, [0:1024], blending weighting for trans zone, 1024 for 100%
    TS_U32  FitOrder;      /// default 4, [1:5], blending curve fitting order of trans zone
    ISP_OP_TYPE_E opType;   /// default 1, [0:1]

    ISP_NP_MANUAL_PARAM_S manualParam;
    ISP_NP_AUTO_PARAM_S autoParam;
} ISP_NP_S;

/***************************************************
*                      DMS                          *
 ***************************************************/
typedef struct
{
    TS_U32 dmsNpOffAbs;            /// default 1, [0:1], Noise profile offset mode switch (This will be Manual in future version)
    TS_U32 dmsSharpenEn;           /// default 1, [0:1], DMS sharpen tuning enable/disable
    TS_U32 dmsHfDetailEnhEn;       /// default 1, [0:1], DMS high frequency detail information enhance tuning enable/disable
} ISP_DMS_SWITCH_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32 dmsNpLutTab[128];
}ISP_DMS_LUT_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32 dmsNpOffAbs;            /// default 1, [0:1], Noise profile offset mode switch (This will be Manual in future version)
    TS_U32 dmsSharpenEn;           /// default 1, [0:1], DMS sharpen tuning enable/disable
    TS_U32 dmsHfDetailEnhEn;       /// default 1, [0:1], DMS high frequency detail information enhance tuning enable/disable
    TS_U32 dmsNpOff;              /// default 40, [0:255], Noise profile offset value
    TS_U32 dmsGreySmalliasSlp;    /// default 5000, [0:8191], Grey small alias slope value
    TS_U32 dmsGreenUseRbThr;      /// default 253, [0:4095], Green small alias threshold value (This will be Manual in future version)
    TS_U32 dmsGreenUseRbSlp;      /// default 1350, [0:8191], Green small alias slope value (This will be Manual in future version)
    TS_U32 dmsDxSlp;              /// default 235, [0:255], Diagonal direction interpolation strength slope value
    TS_U32 dmsDxThr;              /// default 100, [0:4095], Diagonal direction interpolation strength threshold value
    TS_U32 dmsDxOffset;           /// default 2048, [0:4095], Diagonal direction interpolation strength threshold value
    TS_U32 dmsDpSlp;              /// default 255, [0:255], Polaris direction interpolation strength slope value
    TS_U32 dmsDpThr;              /// default 200, [0:4095], Polaris direction interpolation strength threshold value
    TS_U32 dmsDpOffset;           /// default 2048, [0:4095], Polaris direction interpolation strength threshold value
    TS_U32 dmsDuSlp;              /// default 64, [0:255], Directional/Undirectional blending strength slope value
    TS_U32 dmsDuThr;              /// default 50, [0:256], Directional/Undirectional blending strength threshold value
    TS_U32 dmsDuOffset;           /// default 0, [0:256], Directional/Undirectional blending strength threshold value
    TS_U32 dmsDuShSlp;            /// default 100, [0:65535]
    TS_U32 dmsDuShThresh;         /// default 100, [0:65535]
    TS_U32 dmsDuShOffset;          /// default 32, [0:65535]
    TS_U32 dmsDpxSlp;             /// default 160, [0:255], Direction interpolation blending slope value
    TS_U32 dmsDpxThr;             /// default 20, [0:4095], Direction interpolation blending strength threshold value
    TS_U32 dmsDpxOffset;          /// default 2048, [0:4095], Direction interpolation blending strength threshold value
    TS_U32 dmsFcSlp;              /// default 255, [0:512], False Color Removal strength
    TS_U32 dmsAliasThresh;        /// default 90, [0:511]
    TS_U32 dmsAliasSlope;         /// default 150, [0:65535]
    TS_U32 dmsBldaliasThr;        /// default 435, [0:1024], Alias blending strength threshold value
    TS_U32 dmsBldaliasSlp;        /// default 201, [0:255], Alias blending strength slope value
    TS_U32 dmsSatThr;             /// default 369, [0:4095], sat threshold value (This will be Manual in future version)
    TS_U32 dmsSatSlp;             /// default 178, [0:255], sat slope value (This will be Manual in future version)
    TS_U32 dmsSharpenStr;         /// default 4096, [0:16384], DMS sharpen strength
    TS_U32 dmsHfDetailEnhStr;     /// default 96, [0:255], DMS high frequency detail information enhance strength
    TS_U32 dmsFcrateStr;          /// default 0, [0:3], False Color Rate Strength selection
    TS_U32 dmsSmallaliasDetThresh;  /// default 253,  [0:4095]
    TS_U32 dmsSmallaliasDetSlp;     /// default 5000,  [0:4095]
} ISP_DMS_GAIN_PARAM_S;

typedef struct{
    TS_U32  dmsNpOffAbs;            /// default 1, [0:1], Noise profile offset mode switch (This will be Manual in future version)
    TS_U32  dmsSharpenEn;           /// default 1, [0:1], DMS sharpen tuning enable/disable
    TS_U32  dmsHfDetailEnhEn;       /// default 1, [0:1], DMS high frequency detail information enhance tuning enable/disable
    TS_U32  dmsNpOff;              /// default 40, [0:255], Noise profile offset value
    TS_U32  dmsGreySmalliasSlp;    /// default 5000, [0:8191], Grey small alias slope value
    TS_U32  dmsGreenUseRbThr;      /// default 253, [0:4095], Green small alias threshold value (This will be Manual in future version)
    TS_U32  dmsGreenUseRbSlp;      /// default 1350, [0:8191], Green small alias slope value (This will be Manual in future version)
    TS_U32  dmsDxSlp;              /// default 235, [0:255], Diagonal direction interpolation strength slope value
    TS_U32  dmsDxThr;              /// default 100, [0:4095], Diagonal direction interpolation strength threshold value
    TS_U32  dmsDxOffset;           /// default 2048, [0:4095], Diagonal direction interpolation strength threshold value
    TS_U32  dmsDpSlp;              /// default 255, [0:255], Polaris direction interpolation strength slope value
    TS_U32  dmsDpThr;              /// default 200, [0:4095], Polaris direction interpolation strength threshold value
    TS_U32  dmsDpOffset;           /// default 2048, [0:4095], Polaris direction interpolation strength threshold value
    TS_U32  dmsDuSlp;              /// default 64, [0:255], Directional/Undirectional blending strength slope value
    TS_U32  dmsDuThr;              /// default 50, [0:256], Directional/Undirectional blending strength threshold value
    TS_U32  dmsDuOffset;           /// default 0, [0:256], Directional/Undirectional blending strength threshold value
    TS_U32  dmsDuShSlp;            /// default 100, [0:65535]
    TS_U32  dmsDuShThresh;         /// default 100, [0:65535]
    TS_U32  dmsDuShOffset;          /// default 32, [0:65535]
    TS_U32  dmsDpxSlp;             /// default 160, [0:255], Direction interpolation blending slope value
    TS_U32  dmsDpxThr;             /// default 20, [0:4095], Direction interpolation blending strength threshold value
    TS_U32  dmsDpxOffset;          /// default 2048, [0:4095], Direction interpolation blending strength threshold value
    TS_U32  dmsFcSlp;              /// default 255, [0:512], False Color Removal strength
    TS_U32  dmsAliasThresh;        /// default 90, [0:511]
    TS_U32  dmsAliasSlope;         /// default 150, [0:65535]
    TS_U32  dmsBldaliasThr;        /// default 435, [0:1024], Alias blending strength threshold value
    TS_U32  dmsBldaliasSlp;        /// default 201, [0:255], Alias blending strength slope value
    TS_U32  dmsSatThr;             /// default 369, [0:4095], sat threshold value (This will be Manual in future version)
    TS_U32  dmsSatSlp;             /// default 178, [0:255], sat slope value (This will be Manual in future version)
    TS_U32  dmsSharpenStr;         /// default 4096, [0:16384], DMS sharpen strength
    TS_U32  dmsHfDetailEnhStr;     /// default 96, [0:255], DMS high frequency detail information enhance strength
    TS_U32  dmsFcrateStr;          /// default 0, [0:3], False Color Rate Strength selection
    TS_U32  dmsSmallaliasDetThresh;  /// default 253,  [0:4095]
    TS_U32  dmsSmallaliasDetSlp;     /// default 5000,  [0:4095]
    TS_U32 dmsNpLutTab[128];
} ISP_DMS_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_DMS_GAIN_PARAM_S, dmsGainInterpTab);
    DYNAMIC_TAB(ISP_DMS_LUT_BY_GAIN_PARAM_S, dmsNpLutTab);
} ISP_DMS_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL dmsBypass;
    TS_BOOL dmsTuneEnable;            /// default 1,  [0:1], DMS tuning enable/disable
    TS_BOOL dmsEn;                    /// default 1,  [0:1]
    TS_BOOL dmsBdOption;            /// default 1,  [0:1]
    ISP_OP_TYPE_E opType;            /// default 1,  [0:1]
    TS_U32  dmsDebugMode;           /// 0  [0,30]
    TS_U32  dmsDpSlpSft;             /// default 0, [0:4095]
    TS_U32  dmsDxSlpSft;             /// default 0, [0:4095]
    TS_U32  dmsDpxSlpSft;             /// default 0, [0:4095]
    TS_U32  dmsDuSlpSft;             /// default 0, [0:4095]
    TS_U32  dmsFcSlpSft;             /// default 0, [0:4095]
    TS_U32  dmsDuShSlpSft;           /// default 0, [0:4095]
    TS_U32  dmsFcStr;           /// default 0, [0:4095]
    TS_U32  dmsDthThrMin;           /// default 0, [0:4095]
    TS_U32  dmsDthThrMax;           /// default 0, [0:4095]
    TS_U32  dmsDthSlp;           /// default 0, [0:4095]
    TS_U32  dmsDthStr;           /// default 0, [0:4095]

    ISP_DMS_MANUAL_PARAM_S manualParam;
    ISP_DMS_AUTO_PARAM_S autoParam;
} ISP_DMS_S;

/***************************************************
*                      DPF                          *
 ***************************************************/
typedef struct
{
    TS_U32 dpfByp;           /// default 0, [0:1], DPF bypass mode enable/disable
} ISP_DPF_SWITCH_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  dpfSadThr      ; /// default 1200, [0:4095], SAD map : threshold value
    TS_U32  dpfSadSlp      ; /// default 1024, [0:4095], SAD map : slope value
    TS_U32  dpfHue1Th      ; /// default 1690, [0:4095], Hue map : threshold1 value
    TS_U32  dpfHue1Slope   ; /// default 284, [0:4095], Hue map : slope1 value
    TS_U32  dpfHue2Th      ; /// default 2150, [0:4095], Hue map : threshold2 value
    TS_U32  dpfHue2Slope   ; /// default 1422, [0:4095], Hue map : slope2 value
    TS_U32  dpfHueStr      ; /// default 768, [0:4095], Hue map strength
    TS_U32  dpfSat1Th      ; /// default 164, [0:4095], Saturation map : threshold1 value
    TS_U32  dpfSat1Slope   ; /// default 123, [0:4095], Saturation map : slope1 value
    TS_U32  dpfSatStr      ; /// default 512, [0:4095], Saturation map strength
    TS_U32  dpfLuma11Th    ; /// default 0, [0:4095], Contrast map : Luma1/threshold1 value (This will be Manual in future version)
    TS_U32  dpfLuma11Slope ; /// default 1024, [0:4095], Contrast map : Luma1/slope1 value
    TS_U32  dpfLuma12Th    ; /// default 1500, [0:4095], Contrast map: Luma1/threshold2 value
    TS_U32  dpfLuma12Slope ; /// default 0, [0:4095], Contrast map : Luma1/slope2 value (This will be Manual in future version)
    TS_U32  dpfLuma21Th    ; /// default 3450, [0:4095], Contrast map : Luma2/threshold1 value
    TS_U32  dpfLuma21Slope ; /// default 1024, [0:4095], Contrast map : Luma2/slope1 value
    TS_U32  dpfLuma22Th    ; /// default 3900, [0:4095], Contrast map : Luma2/threshold2 value
    TS_U32  dpfLuma22Slope ; /// default 0, [0:4095], Contrast map : Luma2/slope2 value (This will be Manual in future version)
    TS_U32  dpfLumaStr     ; /// default 512, [0:4095], Contrast map strength
    TS_U32  dpfHslTh       ; /// default 0, [0:4095], Hue/Saturation/Contrast merged mask map: threshold value
    TS_U32  dpfHslSlope    ; /// default 36, [0:4095], Hue/Saturation/Contrast merged mask map: slope value
    TS_U32  dpfPurpleStr   ; /// default 511, [0:4095], Final DPF mask map strength
    TS_U32  dpfSaturStr    ; /// default 0, [0:255], DPF strength
}ISP_DPF_GAIN_PARAM_S;

/// DPF Strength params auto by Gain
typedef struct
{
    TS_U32 dpfStrLutTab[33];
} ISP_DPF_LUT_BY_GAIN_PARAM_S;

typedef struct {
    TS_U32  dpfByp;           /// default 0, [0:1], DPF bypass mode enable/disable
    TS_U32  dpfSadThr      ; /// default 1200, [0:4095], SAD map : threshold value
    TS_U32  dpfSadSlp      ; /// default 1024, [0:4095], SAD map : slope value
    TS_U32  dpfHue1Th      ; /// default 1690, [0:4095], Hue map : threshold1 value
    TS_U32  dpfHue1Slope   ; /// default 284, [0:4095], Hue map : slope1 value
    TS_U32  dpfHue2Th      ; /// default 2150, [0:4095], Hue map : threshold2 value
    TS_U32  dpfHue2Slope   ; /// default 1422, [0:4095], Hue map : slope2 value
    TS_U32  dpfHueStr      ; /// default 768, [0:4095], Hue map strength
    TS_U32  dpfSat1Th      ; /// default 164, [0:4095], Saturation map : threshold1 value
    TS_U32  dpfSat1Slope   ; /// default 123, [0:4095], Saturation map : slope1 value
    TS_U32  dpfSatStr      ; /// default 512, [0:4095], Saturation map strength
    TS_U32  dpfLuma11Th    ; /// default 0, [0:4095], Contrast map : Luma1/threshold1 value (This will be Manual in future version)
    TS_U32  dpfLuma11Slope ; /// default 1024, [0:4095], Contrast map : Luma1/slope1 value
    TS_U32  dpfLuma12Th    ; /// default 1500, [0:4095], Contrast map: Luma1/threshold2 value
    TS_U32  dpfLuma12Slope ; /// default 0, [0:4095], Contrast map : Luma1/slope2 value (This will be Manual in future version)
    TS_U32  dpfLuma21Th    ; /// default 3450, [0:4095], Contrast map : Luma2/threshold1 value
    TS_U32  dpfLuma21Slope ; /// default 1024, [0:4095], Contrast map : Luma2/slope1 value
    TS_U32  dpfLuma22Th    ; /// default 3900, [0:4095], Contrast map : Luma2/threshold2 value
    TS_U32  dpfLuma22Slope ; /// default 0, [0:4095], Contrast map : Luma2/slope2 value (This will be Manual in future version)
    TS_U32  dpfLumaStr     ; /// default 512, [0:4095], Contrast map strength
    TS_U32  dpfHslTh       ; /// default 0, [0:4095], Hue/Saturation/Contrast merged mask map: threshold value
    TS_U32  dpfHslSlope    ; /// default 36, [0:4095], Hue/Saturation/Contrast merged mask map: slope value
    TS_U32  dpfPurpleStr   ; /// default 511, [0:4095], Final DPF mask map strength
    TS_U32  dpfSaturStr    ; /// default 0, [0:255], DPF strength
    TS_U32  dpfStrLutTab[33];
} ISP_DPF_MANUAL_PARAM_S;

typedef struct
{
    DYNAMIC_TAB(ISP_DPF_SWITCH_BY_GAIN_PARAM_S, dpfGainSwitchTab);
    DYNAMIC_TAB(ISP_DPF_GAIN_PARAM_S, dpfGainInterpTab);
    DYNAMIC_TAB(ISP_DPF_LUT_BY_GAIN_PARAM_S, dpfStrLutTab);
} ISP_DPF_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL dpfBypass;
    TS_BOOL dpfTuneEnable;     /// default 1, [0:7], DPF tuning enable/disable
    TS_U32 debugMode;           /// default 1, [0:1]
    TS_U32 dpfOffCenMultS;   /// default 4, [0:31]
    TS_U32 dpfOffCenMult;    /// default 45252, [0:65535]
    TS_U32 dpfCenX;          /// default 100, [0:8191]
    TS_U32 dpfCenY;          /// default 100, [0:8191]
    ISP_OP_TYPE_E opType;     /// default 1, [0:1]


    /// dynamic parameters
    ISP_DPF_MANUAL_PARAM_S manualParam;
    ISP_DPF_AUTO_PARAM_S autoParam;
} ISP_DPF_S;

/***************************************************
*                      MVD                          *
 ***************************************************/
typedef struct
{
    TS_U32  mvdPipeBErode1;        /// default 0, [0:5], Erode 1 processing size. Notes: [0] Disable: less noise.
    TS_U32  mvdPipeBDilate;        /// default 15, [0:7], Dilate processing size. Notes: [0] Disable: better foreground.
    TS_U32  mvdPipeBErode2;        /// default 9, [0:7], Erode 2 processing size. Notes: [0] Disable: better foreground and larger ghost tail.
    TS_U32  mvdPipeBMapRefineThr;  /// default 5, [0:8], Map refine threshold Notes: less foreground hole.
} ISP_MVD_SWITCH_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  mvdNpOffset;           /// default 5, [0:4095], Noise Profile offset control. Notes: All still, no motion detected. ��: smoother motion vector and less noise.
    TS_U32  mvdPipeaThr;           /// default 10, [0:25], The motion threshold in Pipe A. Notes: Previous motion. smoother motion vector and less noise.
    TS_U32  mvdNPCurveSlp1;         
    TS_U32  mvdNPCurveSlp2; 
    TS_U32  mvdNPCurveStage1; 
    TS_U32  mvdNPCurveStage2; 
    TS_U32  mvdNPCurveY1; 
    TS_U32  mvdNPCurveY2;        
    TS_U32  mvdNPCurveY3;        
} ISP_MVD_GAIN_PARAM_S;

typedef struct{
    TS_U32  mvdPipeBErode1;        /// default 0, [0:5], Erode 1 processing size. Notes: [0] Disable: less noise.
    TS_U32  mvdPipeBDilate;        /// default 15, [0:7], Dilate processing size. Notes: [0] Disable: better foreground.
    TS_U32  mvdPipeBErode2;        /// default 9, [0:7], Erode 2 processing size. Notes: [0] Disable: better foreground and larger ghost tail.
    TS_U32  mvdNpOffset;           /// default 5, [0:4095], Noise Profile offset control. Notes: All still, no motion detected. ��: smoother motion vector and less noise.
    TS_U32  mvdPipeaThr;           /// default 10, [0:25], The motion threshold in Pipe A. Notes: Previous motion. smoother motion vector and less noise.
    TS_U32  mvdPipeBMapRefineThr;  /// default 5, [0:8], Map refine threshold Notes: less foreground hole.
    TS_U32  mvdNPCurveSlp1;         
    TS_U32  mvdNPCurveSlp2; 
    TS_U32  mvdNPCurveStage1; 
    TS_U32  mvdNPCurveStage2; 
    TS_U32  mvdNPCurveY1; 
    TS_U32  mvdNPCurveY2;        
    TS_U32  mvdNPCurveY3;     
} ISP_MVD_MANUAL_PARAMS;

typedef struct{
    DYNAMIC_TAB(ISP_MVD_SWITCH_BY_GAIN_PARAM_S, mvdGainSwitchTab);
    DYNAMIC_TAB(ISP_MVD_SWITCH_BY_GAIN_PARAM_S, mvdGainSwitchTabHot);
    DYNAMIC_TAB(ISP_MVD_GAIN_PARAM_S, mvdGainInterpTab);
    DYNAMIC_TAB(ISP_MVD_GAIN_PARAM_S, mvdGainInterpTabHot);
} ISP_MVD_AUTO_PARAMS;


typedef struct
{
    /// static parameters
    TS_BOOL mvdBypass;
    TS_BOOL mvdTuneEnable;             /// default 1, [0:1], MVD tuning enable/disable
    TS_U32  mvdPipeABSadBitdepth;    /// default 12, [0:15]
    TS_U32  mvdLosstCompMode;        /// default 3, [0:3]
    TS_U32  mvdPipeABRGB2YCR;        /// default 77, [0:511]
    TS_U32  mvdPipeABRGB2YCG;        /// default 150, [0:511]
    TS_U32  mvdPipeABRGB2YCB;        /// default 29, [0:511]
    ISP_OP_TYPE_E opType;      /// default 1, [0:1]  
 
    /// dynamic parameters
    ISP_MVD_MANUAL_PARAMS manualParam;
    ISP_MVD_AUTO_PARAMS autoParam;
} ISP_MVD_S;

/***************************************************
*                      TNR                          *
 ***************************************************/
typedef struct
{
    TS_U32  tnrGlobalNoiseThr      ; /// default 160, [0:1023], Adaptive noise threshold. Notes: [0] Disable, less adaptive noise threshold.
    TS_U32  tnrNr2dGradSlope       ; /// default 32, [0:1023], 2DNR edge gradient detection. Notes: smoother 2DNR edge.
    TS_U32  tnrNr2dYnoiseThr       ; /// default 20, [0:1023], 2DNR Y noise threshold. Notes: [0] Disable; Most blur, less Y noise.
    TS_U32  tnrNr2dUVnoiseThr      ; /// default 20, [0:1023], 2DNR UV noise threshold. Notes: [0] Disable; Most blur, less UV noise.
    TS_U32  tnrNr2dNoiseBackRatio  ; /// default 40, [0:64], motion noise addback ratio Notes: [0] no noise addback
    TS_U32  tnrMotionThr           ; /// default 4, [0:13], Make sure the motion area has less hole.
    TS_U32  tnrMotionCurveMid      ; /// default 6, [0:11], Control motion tail.
    TS_U32  tnrMotionCurveEnd      ; /// default 6, [0:11], Control motion tail.    
    TS_U32  tnrMotionCurveOffset1   ; /// default 0, [0:1024], Control motion tail.
    TS_U32  tnrMotionCurveOffset2   ; /// default 0, [0:1024], Control motion tail.
    TS_U32  tnrMotionCurveY1       ; /// default 20, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrMotionCurveY2       ; /// default 32, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrMotionCurveY3       ; /// default 64, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrNr2dCurveMid        ; /// default 7, [0:9], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveEnd        ; /// default 7, [0:9], 2DNR blending by motion.    
    TS_U32  tnrNr2dCurveOffset1     ; /// default 0, [0:256], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveOffset2     ; /// default 0, [0:256], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveY1         ; /// default 0, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveY2         ; /// default 16, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveY3         ; /// default 32, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC1         ; /// default 0, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC2         ; /// default 16, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC3         ; /// default 32, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr3dCurveMid        ; /// default 7, [0:9], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveEnd        ; /// default 7, [0:9], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveOffset1     ; /// default 0, [0:256], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveOffset2     ; /// default 0, [0:256], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveY1         ; /// default 48, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveY2         ; /// default 22, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveY3         ; /// default 12, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC1         ; /// default 44, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC2         ; /// default 22, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC3         ; /// default 0, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
} ISP_TNR_GAIN_PARAN_S;

typedef struct
{
    TS_U32  tnrNr2dPyramidWtTable[6]; /// default 2, [0:100]
} ISP_TNR_2DTABLE_GAIN_PARAN_S;

typedef struct 
{
    TS_U32  tnrGlobalNoiseThr      ; /// default 160, [0:1023], Adaptive noise threshold. Notes: [0] Disable, less adaptive noise threshold.
    TS_U32  tnrNr2dGradSlope       ; /// default 32, [0:1023], 2DNR edge gradient detection. Notes: smoother 2DNR edge.
    TS_U32  tnrNr2dYnoiseThr       ; /// default 20, [0:1023], 2DNR Y noise threshold. Notes: [0] Disable; Most blur, less Y noise.
    TS_U32  tnrNr2dUVnoiseThr      ; /// default 20, [0:1023], 2DNR UV noise threshold. Notes: [0] Disable; Most blur, less UV noise.
    TS_U32  tnrNr2dNoiseBackRatio  ; /// default 40, [0:64], motion noise addback ratio Notes: [0] no noise addback
    TS_U32  tnrMotionThr           ; /// default 4, [0:13], Make sure the motion area has less hole.
    TS_U32  tnrMotionCurveMid      ; /// default 6, [0:11], Control motion tail.
    TS_U32  tnrMotionCurveEnd      ; /// default 6, [0:11], Control motion tail.    
    TS_U32  tnrMotionCurveOffset1   ; /// default 0, [0:1024], Control motion tail.
    TS_U32  tnrMotionCurveOffset2   ; /// default 0, [0:1024], Control motion tail.
    TS_U32  tnrMotionCurveY1       ; /// default 20, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrMotionCurveY2       ; /// default 32, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrMotionCurveY3       ; /// default 64, [0:64], Blending ratio. Notes: less motion ghost tail.
    TS_U32  tnrNr2dCurveMid        ; /// default 7, [0:9], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveEnd        ; /// default 7, [0:9], 2DNR blending by motion.    
    TS_U32  tnrNr2dCurveOffset1     ; /// default 0, [0:256], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveOffset2     ; /// default 0, [0:256], 2DNR blending by motion.
    TS_U32  tnrNr2dCurveY1         ; /// default 0, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveY2         ; /// default 16, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveY3         ; /// default 32, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC1         ; /// default 0, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC2         ; /// default 16, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr2dCurveC3         ; /// default 32, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
    TS_U32  tnrNr3dCurveMid        ; /// default 7, [0:9], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveEnd        ; /// default 7, [0:9], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveOffset1     ; /// default 0, [0:256], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveOffset2     ; /// default 0, [0:256], 3DNR blending by motion.
    TS_U32  tnrNr3dCurveY1         ; /// default 48, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveY2         ; /// default 22, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveY3         ; /// default 12, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC1         ; /// default 44, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC2         ; /// default 22, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
    TS_U32  tnrNr3dCurveC3         ; /// default 0, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
    TS_U32  tnrNr2dPyramidWtTable[6]  ; /// default 2, [0:2], 2DNR low frequency processing strength. Should be checked with Algorithm if 1 parameter controlls all
} ISP_TNR_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_TNR_GAIN_PARAN_S, tnrGainInterpTab);
    DYNAMIC_TAB(ISP_TNR_GAIN_PARAN_S, tnrGainInterpTabHot);
    DYNAMIC_TAB(ISP_TNR_2DTABLE_GAIN_PARAN_S, tnrNr2dPyramidWtTable);
} ISP_TNR_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL tnrBypass;
    TS_BOOL tnrTuneEnable;       /// default 1, [0:1], TNR tuning enable/disable
    ISP_OP_TYPE_E opType;        /// default 1, [0:1]
    /// dynamic parameters
    ISP_TNR_MANUAL_PARAM_S manualParam;
    ISP_TNR_AUTO_PARAM_S autoParam;
} ISP_TNR_S;

/***************************************************
*                      LSH                          *
 ***************************************************/
typedef struct
{
    TS_U32  lshLumMid            ; /// default 6, [0:11]
    TS_U32  lshLumEnd            ; /// default 6, [0:11]
    TS_U32  lshEdgeThinMid       ; /// default 5, [0:11]
    TS_U32  lshEdgeThinEnd       ; /// default 6, [0:11]
    TS_U32  lshNrFreqMid         ; /// default 4, [0:11]
    TS_U32  lshNrFreqEnd         ; /// default 4, [0:11]
    TS_U32  lshDetailType        ; /// default 0, [0:1]
    TS_U32  lshDetailFreqMid     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqEnd     ; /// default 4, [0:11]
    TS_U32  lshDetailLumMid      ; /// default 8, [0:11]
    TS_U32  lshDetailLumEnd      ; /// default 8, [0:11]
    TS_U32  lshDltiEn            ; /// default 1, [0:1] (not used)
    TS_U32  lshDltiPosMid        ; /// default 7, [0:11]
    TS_U32  lshDltiPosEnd        ; /// default 6, [0:11]
    TS_U32  lshDltiNegMid        ; /// default 7, [0:11]
    TS_U32  lshDltiNegEnd        ; /// default 8, [0:11]
} ISP_LSH_SWITCH_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  lshDetailType        ; /// default 0, [0:1]
    TS_U32  lshDetailFreqMid     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqEnd     ; /// default 4, [0:11]
    TS_U32  lshDetailLumMid      ; /// default 8, [0:11]
    TS_U32  lshDetailLumEnd      ; /// default 8, [0:11]
    TS_U32  lshDltiPosMid        ; /// default 7, [0:11]
    TS_U32  lshDltiPosEnd        ; /// default 6, [0:11]
    TS_U32  lshDltiNegMid        ; /// default 7, [0:11]
    TS_U32  lshDltiNegEnd        ; /// default 8, [0:11]
} ISP_LSH_SWITCH_BY_LUX_PARAM_S;

typedef struct
{
    TS_U32  lshMotionR           ; /// default 256, [0:256]
    TS_U32  lshDetailType        ; /// default 0, [0:1]
    TS_U32  lshEdgeNlmSlp        ; /// default 256, [0:4095]
    TS_U32  lshEdgeN2wNormR      ; /// default 512, [0:4095]
    TS_U32  lshDetailNwAlpha     ; /// default 70, [0:256] (This will be Manual in future version)
    TS_U32  lshDetailNrR         ; /// default 100, [0:256]  (This will be Manual in future version)
    TS_U32  lshLumMid            ; /// lshLumMid default 6, [0:11]
    TS_U32  lshLumEnd            ; /// default 6, [0:11]
    TS_U32  lshLumOffset1        ; /// default 32, [0:1024]
    TS_U32  lshLumOffset2        ; /// default 32, [0:1024]
    TS_U32  lshLumY1             ; /// default 0, [0:1023]
    TS_U32  lshLumY2             ; /// default 0, [0:1023]
    TS_U32  lshLumY3             ; /// default 0, [0:1023]    
    TS_U32  lshNrFreqMid         ; /// default 4, [0:11]
    TS_U32  lshNrFreqEnd         ; /// default 4, [0:11]    
    TS_U32  lshNrFreqOffset1     ; /// default 8, [0:1024]
    TS_U32  lshNrFreqOffset2     ; /// default 8, [0:1024]
    TS_U32  lshNrFreqY1          ; /// default 0, [0:256]
    TS_U32  lshNrFreqY2          ; /// default 0, [0:256]
    TS_U32  lshNrFreqY3          ; /// default 0, [0:256]    
    TS_U32  lshEdgeThinMid       ; /// default 5, [0:11]
    TS_U32  lshEdgeThinEnd       ; /// default 6, [0:11]
    TS_U32  lshEdgeThinOffset1   ; /// default 0, [0:1024]
    TS_U32  lshEdgeThinOffset2   ; /// default 0, [0:1024]
    TS_U32  lshEdgeThinY1        ; /// default 150, [0:256]
    TS_U32  lshEdgeThinY2        ; /// default 100, [0:256]
    TS_U32  lshEdgeThinY3        ; /// default 0, [0:256]
    TS_U32  lshNegStr1           ; /// default 256, [0:16383]
    TS_U32  lshPosStr1           ; /// default 256, [0:16383]
    TS_U32  lshNegMinOffset1     ; /// default 0, [0:1023]
    TS_U32  lshPosMaxOffset1     ; /// default 0, [0:1023]
    TS_U32  lshNegClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
    TS_U32  lshPosClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
    TS_U32  lshDetailFreqMid     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqEnd     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqOffset1 ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqOffset2 ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqY1      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY2      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY3      ; /// default 256, [0:4095]
    TS_U32  lshDetailLumMid      ; /// default 8, [0:11]
    TS_U32  lshDetailLumEnd      ; /// default 8, [0:11]
    TS_U32  lshDetailLumOffset1  ; /// default 128, [0:1024]
    TS_U32  lshDetailLumOffset2  ; /// default 128, [0:1024]
    TS_U32  lshDetailLumY1       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY2       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY3       ; /// default 256, [0:4095]
    TS_U32  lshNegStr2           ; /// default 500, [0:16383]
    TS_U32  lshPosStr2           ; /// default 500, [0:16383]
    TS_U32  lshNegMinOffset2     ; /// default 1023, [0:1023]
    TS_U32  lshPosMaxOffset2     ; /// default 1023, [0:1023]
    TS_U32  lshNegClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
    TS_U32  lshPosClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
    TS_U32  lshDltiEn            ; /// default 1, [0:1] (not used)
    TS_U32  lshDltiPosMid        ; /// default 7, [0:11]
    TS_U32  lshDltiPosEnd        ; /// default 6, [0:11]
    TS_U32  lshDltiPosOffset1    ; /// default 64, [0:1024]
    TS_U32  lshDltiPosOffset2    ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalPosY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalPosY2    ; /// default 180, [0:256]
    TS_U32  lshDltiFinalPosY3    ; /// default 50, [0:256]
    TS_U32  lshDltiNegMid        ; /// default 7, [0:11]
    TS_U32  lshDltiNegEnd        ; /// default 8, [0:11]   
    TS_U32  lshDltiNegOffset1    ; /// default 64, [0:1024]         
    TS_U32  lshDltiNegOffset2    ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalNegY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalNegY2    ; /// default 200, [0:256]
    TS_U32  lshDltiFinalNegY3    ; /// default 150, [0:256]
} ISP_LSH_GAIN_PARAM_S;

typedef struct
{
    TS_U32  lshEdgeNlmWeightTab[32]; /// default 2, [0:100]
} ISP_LSH_WEIGHT_LUT_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  lshDetailType         ;
    TS_U32  lshNegStr1           ; /// default 256, [0:16383]
    TS_U32  lshPosStr1           ; /// default 256, [0:16383]
    TS_U32  lshNegStr2           ; /// default 256, [0:16383]
    TS_U32  lshPosStr2           ; /// default 256, [0:16383]
    TS_U32  lshDetailFreqMid         ; /// default 4, [0:11]
    TS_U32  lshDetailFreqEnd         ; /// default 4, [0:11]        
    TS_U32  lshDetailFreqOffset1  ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqOffset2  ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqY1      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY2      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY3      ; /// default 256, [0:4095]
    TS_U32  lshDetailLumMid         ; /// default 4, [0:11]
    TS_U32  lshDetailLumEnd         ; /// default 4, [0:11]     
    TS_U32  lshDetailLumOffset1   ; /// default 128, [0:1024]
    TS_U32  lshDetailLumOffset2   ; /// default 128, [0:1024]
    TS_U32  lshDetailLumY1       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY2       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY3       ; /// default 256, [0:4095]
    TS_U32  lshDltiPosMid        ; /// default 7, [0:11]
    TS_U32  lshDltiPosEnd        ; /// default 6, [0:11]    
    TS_U32  lshDltiPosOffset1     ; /// default 64, [0:1024]
    TS_U32  lshDltiPosOffset2     ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalPosY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalPosY2    ; /// default 180, [0:256]
    TS_U32  lshDltiFinalPosY3    ; /// default 50, [0:256]
    TS_U32  lshDltiNegMid        ; /// default 7, [0:11]
    TS_U32  lshDltiNegEnd        ; /// default 6, [0:11]        
    TS_U32  lshDltiNegOffset1     ; /// default 64, [0:1024]
    TS_U32  lshDltiNegOffset2     ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalNegY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalNegY2    ; /// default 200, [0:256]
    TS_U32  lshDltiFinalNegY3    ; /// default 150, [0:256]
} ISP_LSH_LUX_PARAM_S;

typedef struct{
    TS_U32  lshMotionR           ; /// default 256, [0:256]
    TS_U32  lshDetailType        ; /// default 0, [0:1]
    TS_U32  lshEdgeNlmSlp        ; /// default 256, [0:4095]
    TS_U32  lshEdgeN2wNormR      ; /// default 512, [0:4095]
    TS_U32  lshDetailNwAlpha     ; /// default 70, [0:256] (This will be Manual in future version)
    TS_U32  lshDetailNrR         ; /// default 100, [0:256]  (This will be Manual in future version)
    TS_U32  lshLumMid            ; /// lshLumMid default 6, [0:11]
    TS_U32  lshLumEnd            ; /// default 6, [0:11]
    TS_U32  lshLumOffset1        ; /// default 32, [0:1024]
    TS_U32  lshLumOffset2        ; /// default 32, [0:1024]
    TS_U32  lshLumY1             ; /// default 0, [0:1023]
    TS_U32  lshLumY2             ; /// default 0, [0:1023]
    TS_U32  lshLumY3             ; /// default 0, [0:1023]    
    TS_U32  lshNrFreqMid         ; /// default 4, [0:11]
    TS_U32  lshNrFreqEnd         ; /// default 4, [0:11]    
    TS_U32  lshNrFreqOffset1     ; /// default 8, [0:1024]
    TS_U32  lshNrFreqOffset2     ; /// default 8, [0:1024]
    TS_U32  lshNrFreqY1          ; /// default 0, [0:256]
    TS_U32  lshNrFreqY2          ; /// default 0, [0:256]
    TS_U32  lshNrFreqY3          ; /// default 0, [0:256]    
    TS_U32  lshEdgeThinMid       ; /// default 5, [0:11]
    TS_U32  lshEdgeThinEnd       ; /// default 6, [0:11]
    TS_U32  lshEdgeThinOffset1   ; /// default 0, [0:1024]
    TS_U32  lshEdgeThinOffset2   ; /// default 0, [0:1024]
    TS_U32  lshEdgeThinY1        ; /// default 150, [0:256]
    TS_U32  lshEdgeThinY2        ; /// default 100, [0:256]
    TS_U32  lshEdgeThinY3        ; /// default 0, [0:256]
    TS_U32  lshNegStr1           ; /// default 256, [0:16383]
    TS_U32  lshPosStr1           ; /// default 256, [0:16383]
    TS_U32  lshNegMinOffset1     ; /// default 0, [0:1023]
    TS_U32  lshPosMaxOffset1     ; /// default 0, [0:1023]
    TS_U32  lshNegClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
    TS_U32  lshPosClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
    TS_U32  lshDetailFreqMid     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqEnd     ; /// default 4, [0:11]
    TS_U32  lshDetailFreqOffset1 ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqOffset2 ; /// default 0, [0:1024]
    TS_U32  lshDetailFreqY1      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY2      ; /// default 256, [0:4095]
    TS_U32  lshDetailFreqY3      ; /// default 256, [0:4095]
    TS_U32  lshDetailLumMid      ; /// default 8, [0:11]
    TS_U32  lshDetailLumEnd      ; /// default 8, [0:11]
    TS_U32  lshDetailLumOffset1  ; /// default 128, [0:1024]
    TS_U32  lshDetailLumOffset2  ; /// default 128, [0:1024]
    TS_U32  lshDetailLumY1       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY2       ; /// default 256, [0:4095]
    TS_U32  lshDetailLumY3       ; /// default 256, [0:4095]
    TS_U32  lshNegStr2           ; /// default 500, [0:16383]
    TS_U32  lshPosStr2           ; /// default 500, [0:16383]
    TS_U32  lshNegMinOffset2     ; /// default 1023, [0:1023]
    TS_U32  lshPosMaxOffset2     ; /// default 1023, [0:1023]
    TS_U32  lshNegClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
    TS_U32  lshPosClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
    TS_U32  lshDltiEn            ; /// default 1, [0:1] (not used)
    TS_U32  lshDltiPosMid        ; /// default 7, [0:11]
    TS_U32  lshDltiPosEnd        ; /// default 6, [0:11]
    TS_U32  lshDltiPosOffset1    ; /// default 64, [0:1024]
    TS_U32  lshDltiPosOffset2    ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalPosY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalPosY2    ; /// default 180, [0:256]
    TS_U32  lshDltiFinalPosY3    ; /// default 50, [0:256]
    TS_U32  lshDltiNegMid        ; /// default 7, [0:11]
    TS_U32  lshDltiNegEnd        ; /// default 8, [0:11]   
    TS_U32  lshDltiNegOffset1    ; /// default 64, [0:1024]         
    TS_U32  lshDltiNegOffset2    ; /// default 64, [0:1024]
    TS_U32  lshDltiFinalNegY1    ; /// default 256, [0:256]
    TS_U32  lshDltiFinalNegY2    ; /// default 200, [0:256]
    TS_U32  lshDltiFinalNegY3    ; /// default 150, [0:256]
    TS_U32  lshEdgeNlmWeightTab[32];
} ISP_LSH_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_LSH_GAIN_PARAM_S, lshGainInterpTab);
    DYNAMIC_TAB(ISP_LSH_GAIN_PARAM_S, lshGainInterpTabHot);
    DYNAMIC_TAB(ISP_LSH_WEIGHT_LUT_BY_GAIN_PARAM_S, lshWeightLutTab);
    DYNAMIC_TAB(ISP_LSH_LUX_PARAM_S, lshLuxInterpTab);
} ISP_LSH_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL lshBypass;
    TS_BOOL lshTuneEnable;     /// default 1, [0:1], LSH tuning enable/disable
    TS_BOOL lshMvOptEnable;    /// default 1, [0:1], for mv motion  
    ISP_OP_TYPE_E opType;       /// default 1, [0:1]
   
    /// dynamic parameters
    ISP_LSH_MANUAL_PARAM_S manualParam;
    ISP_LSH_AUTO_PARAM_S autoParam;
} ISP_LSH_S;

/***************************************************
*                      CNR                          *
 ***************************************************/
typedef struct
{
    TS_U32  cnrLumaNoiseMid     ; /// default 10, [0:11]
    TS_U32  cnrLumaNoiseEnd     ; /// default 10, [0:11]
    TS_U32  cnrRfiltSatMid      ; /// default 5, [0:10]
    TS_U32  cnrRfiltSatEnd      ; /// default 5, [0:10]
    TS_U32  cnrRfiltDiffMid     ; /// default 5, [0:11]
    TS_U32  cnrRfiltDiffEnd     ; /// default 5, [0:11]
    TS_U32  cnrUvBlendMid       ; /// default 9, [0:11]
    TS_U32  cnrUvBlendEnd       ; /// default 9, [0:11]
    TS_U32  cnrFcSupMid         ; /// default 5, [0:11]
    TS_U32  cnrFcSupEnd         ; /// default 5, [0:11]
} ISP_CNR_SWITCH_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  cnrMotionNoiseGain  ; /// default 256, [0:16383]
    TS_U32  cnrLumaNoiseOffset  ; /// default 0, [0:1024]
    TS_U32  cnrLumaNoiseY1      ; /// default 10, [0:1023]
    TS_U32  cnrLumaNoiseY2      ; /// default 10, [0:1023]
    TS_U32  cnrLumaNoiseY3      ; /// default 10, [0:1023]
    TS_U32  cnrRfiltSatOffset   ; /// default 0, [0:512]
    TS_U32  cnrRfiltSatY1       ; /// default 256, [0:256]
    TS_U32  cnrRfiltSatY2       ; /// default 128, [0:256]
    TS_U32  cnrRfiltSatY3       ; /// default 0, [0:256]
    TS_U32  cnrRfiltDiffOffset  ; /// default 0, [0:1024]
    TS_U32  cnrRfiltDiffY1      ; /// default 200, [0:256]
    TS_U32  cnrRfiltDiffY2      ; /// default 100, [0:256]
    TS_U32  cnrRfiltDiffY3      ; /// default 0, [0:256]
    TS_U32  cnrGaussNoiseOffset ; /// default 0, [0:128]
    TS_U32  cnrGaussNoiseGain   ; /// default 256, [0:16383]
    TS_U32  cnrUvdiffSft        ; /// default 2, [0:15]
    TS_U32  cnrUvBlendOffset    ; /// default 512, [0:1024]
    TS_U32  cnrUvBlendY1        ; /// default 256, [0:256]
    TS_U32  cnrUvBlendY2        ; /// default 230, [0:256]
    TS_U32  cnrUvBlendY3        ; /// default 156, [0:256]
    TS_U32  cnrFcSupOffset      ; /// default 32, [0:1024]
    TS_U32  cnrFcSupY1          ; /// default 200, [0:256]
    TS_U32  cnrFcSupY2          ; /// default 100, [0:256]
    TS_U32  cnrFcSupY3          ; /// default 0, [0:256]
} ISP_CNR_GAIN_PARAM_S;

typedef struct
{
    TS_U32 cnrRadialLutTab[33];  /// default 2, [0:100]
} ISP_CNR_RADIAL_LUT_PARAM_S;

typedef struct 
{
    TS_U32  cnrLumaNoiseMid     ; /// cnrLumaNoiseMid default 10, [0:11]
    TS_U32  cnrLumaNoiseEnd     ; /// default 10, [0:11]
    TS_U32  cnrRfiltSatMid      ; /// default 5, [0:10]
    TS_U32  cnrRfiltSatEnd      ; /// default 5, [0:10]
    TS_U32  cnrRfiltDiffMid     ; /// default 5, [0:11]
    TS_U32  cnrRfiltDiffEnd     ; /// default 5, [0:11]
    TS_U32  cnrUvBlendMid       ; /// default 9, [0:11]
    TS_U32  cnrUvBlendEnd       ; /// default 9, [0:11]
    TS_U32  cnrFcSupMid         ; /// default 5, [0:11]
    TS_U32  cnrFcSupEnd         ; /// default 5, [0:11]
    TS_U32  cnrMotionNoiseGain  ; /// default 256, [0:16383]
    TS_U32  cnrLumaNoiseOffset  ; /// default 0, [0:1024]
    TS_U32  cnrLumaNoiseY1      ; /// default 10, [0:1023]
    TS_U32  cnrLumaNoiseY2      ; /// default 10, [0:1023]
    TS_U32  cnrLumaNoiseY3      ; /// default 10, [0:1023]
    TS_U32  cnrRfiltSatOffset   ; /// default 0, [0:512]
    TS_U32  cnrRfiltSatY1       ; /// default 256, [0:256]
    TS_U32  cnrRfiltSatY2       ; /// default 128, [0:256]
    TS_U32  cnrRfiltSatY3       ; /// default 0, [0:256]
    TS_U32  cnrRfiltDiffOffset  ; /// default 0, [0:1024]
    TS_U32  cnrRfiltDiffY1      ; /// default 200, [0:256]
    TS_U32  cnrRfiltDiffY2      ; /// default 100, [0:256]
    TS_U32  cnrRfiltDiffY3      ; /// default 0, [0:256]
    TS_U32  cnrGaussNoiseOffset ; /// default 0, [0:128]
    TS_U32  cnrGaussNoiseGain   ; /// default 256, [0:16383]
    TS_U32  cnrUvdiffSft        ; /// default 2, [0:15]
    TS_U32  cnrUvBlendOffset    ; /// default 512, [0:1024]
    TS_U32  cnrUvBlendY1        ; /// default 256, [0:256]
    TS_U32  cnrUvBlendY2        ; /// default 230, [0:256]
    TS_U32  cnrUvBlendY3        ; /// default 156, [0:256]
    TS_U32  cnrFcSupOffset      ; /// default 32, [0:1024]
    TS_U32  cnrFcSupY1          ; /// default 200, [0:256]
    TS_U32  cnrFcSupY2          ; /// default 100, [0:256]
    TS_U32  cnrFcSupY3          ; /// default 0, [0:256]
    TS_U32 cnrRadialLutTab[33];  /// default 2, [0:100]
} ISP_CNR_MANUAL_PARAM_S;

typedef struct 
{
    DYNAMIC_TAB(ISP_CNR_SWITCH_BY_GAIN_PARAM_S, cnrGainSwitchTab);
    DYNAMIC_TAB(ISP_CNR_GAIN_PARAM_S, cnrGainInterpTab);
    DYNAMIC_TAB(ISP_CNR_GAIN_PARAM_S, cnrGainInterpTabHot);
    DYNAMIC_TAB(ISP_CNR_RADIAL_LUT_PARAM_S, cnrRadialLutTab);
} ISP_CNR_AUTO_PARAM_S;


typedef struct
{
    /// static parameters
    TS_BOOL cnrBypass;
    TS_BOOL cnrTuneEnable;        /// default 1, [0:1], CNR tuning enable/disable
    TS_BOOL dynamicType;          /// default 1, [0:1]
    ISP_OP_TYPE_E opType ;         /// default 1, [0:1]
    /// dynamic parameters
    ISP_CNR_MANUAL_PARAM_S manualParam;
    ISP_CNR_AUTO_PARAM_S autoParam;
} ISP_CNR_S;


typedef struct {
    //ae
    TS_U32 expTime[4];
    TS_U32 totalGain[4];
    TS_U32 ispDgain[4];
    TS_U32 luxIdx;
    TS_U32 lineTime;
    TS_U32 targetLuma;
    TS_U32 curLuma;
    //awb
    TS_U32 rGain;
    TS_U32 gGain;
    TS_U32 bGain;
    TS_U32 ct;
    //sensor
    TS_FLOAT minFps;
    TS_FLOAT maxFps;
    TS_FLOAT curFps;
    TS_U16 width;
    TS_U16 height;
    TS_U8  camSession;
    TS_U8  sensorName[20];
} ISP_INFO_S;

/***************************************************
*                      AEC                          *
 ***************************************************/
typedef struct
{
    TS_U32  aeConvergeStep;         /// default 6,[3:32] AE convergence speed
    TS_U32  aeMaxConvSpeed;         /// default 60,[30 : 200] 100 base percent
    TS_U32  aeStableInRange;        /// default 4,[2:255] AE convergence stability range in
    TS_U32  aeStableOutRange;       /// default 32,[5:512] AE convergence stability range out
    TS_U32  aeSaturationThr;        /// default 960,[0:1023] AE Saturation Threshold, use to calculation linear Y
    TS_U32  aeStatsYIdx;            /// default 3,[0,3] which stats Y use to judge ae stable out
    TS_U32  aeChgFrameCnt;          /// default 15,[0, 4096] AE change time out frames
}ISP_AEC_CONVERGE_PARAM_S;

/// AEC target  parameters, trigger by Lux
typedef struct
{
    TS_U32  aeTarget;               /// default 250,[0:1023] base brightness target
    TS_U32  aeHighContrTarget;      /// default 60,[0:100] high dynamic range target
    TS_U32  aeLowLevel;             /// default 15000,[0:100000] dark area percent 100000 is 100%
    TS_U32  aeHighLevel;            /// default 95000,[0:100000] bright area percent 100000 is 100%
    TS_U32  aeLowContrast;          /// default 15,[0:255] dynamic range lower bound
    TS_U32  aeHighContrast;         /// default 25,[0:255] dynamic range upper bound
    TS_U32  aeLongTarget;           /// default 40,[0:100] HDR Long Target for DOL2/3/4
    TS_U32  aeLmRatioMax;           /// default 32,[1:64] HDR Max L/M ratio
    TS_U32  aeMidTarget;            /// default 40,[0:100] HDR Mid Target for DOL3/4
    TS_U32  aeMsRatioMax;           /// default 32,[1:64] HDR Max M/S ratio
    TS_U32  aeShortTarget;          /// default 40,[0:100] HDR Short Target for DOL4
    TS_U32  aeSvsRatioMax;          /// default 32,[1:64] HDR Max S/VS ratio
    TS_U32  aeSaturationMaxPercent; /// default 10240, [0:102400]AE Saturation Max Pcent use for Long base DOL, 1024 is %1
} ISP_AEC_TARGET_PARAM_S;

/// AEC ROI information
typedef struct
{
    TS_BOOL    aeManualRoiEnable;     /// default 0,[0:1] Manual, Enable manual set AE process ROI
    ROI_T   roi;                   /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
} ISP_AEC_ROI_PARAM_S;

/// AEC Weight table
typedef struct
{
    TS_U8      aeWeightTabSel;        /// default 0,[0:5] Manual, AE weight table selection, refer to tuning param
    TS_U32     tab[ISP_EXP_METERRING_MODE_MAX][225];
} ISP_AEC_WEIGHT_TAB_PARAM_S;

typedef struct _KEED_POINT_T
{
    TS_U32 frameRate;
    TS_U32 totalGain;
    TS_U32 incrementPriority; /// 0:exp  1:gain
} ISP_AEC_EXP_KNEE_POINT_PARAM_S;


/// Face AEC Converge parameters, trigger by Lux
typedef struct
{
    TS_U32     faceAeStatsSel;         /// default 1, [0]RAW, [1]YUV
    TS_U32     faceAeConvergeStep;     /// default 6,[1:32] AE convergence speed
    TS_U32     faceAeStableRange;      /// default 2,[1:255] AE convergence stability range
    TS_U32     faceAeRawTarget;        /// default 250,[0:1023] Auto exposure target - Base  brightness target
    TS_U32     faceAeYuvTarget;        /// default 250,[0:1023] Auto exposure target - Base  brightness target
    TS_U32     faceAeScale;            /// default 100,[10:1000]
    TS_U32     faceAeCropTop;          /// default 1,[0:50]
    TS_U32     faceAeCropBot;          /// default 1,[0:50]
    TS_U32     faceAeCropLef;          /// default 1,[0:50]
    TS_U32     faceAeCropRig;          /// default 1,[0:50]
    TS_U32     faceAeInCntThr;         /// (face in count(1-100) greater than this value, judge as had face enter)
    TS_U32     faceAeOutCntThr;        /// (face out count(1-100) greater than this value, judge as face disappear)
    TS_U32     faceAeSmallSizeThr;     /// (face size (face_width * face_height / img_width * img_height)
                                    ///  less than this value, judge as small face.permillage 10:1-1000)
} ISP_AEC_FACE_CONVERFE_PARAM_S;

typedef struct{
    TS_U32  expLineCount[4];
    TS_U32  totalGain[4];
} ISP_AEC_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_AEC_TARGET_PARAM_S, aecLuxConvTabSBase);
    DYNAMIC_TAB(ISP_AEC_TARGET_PARAM_S, aecLuxConvTabLBase);
    DYNAMIC_TAB(ISP_AEC_TARGET_PARAM_S, aecLuxConvTabSBaseHlSup);
    DYNAMIC_TAB(ISP_AEC_FACE_CONVERFE_PARAM_S, faceAecLuxConvTab);
    DYNAMIC_TAB(ISP_AEC_EXP_KNEE_POINT_PARAM_S, aecExpKneePoint);
} ISP_AEC_AUTO_PARAM_S;

typedef enum
{
    ISP_AEC_EXP_MODE_SLOW_SHUTTTER = 0,
    ISP_AEC_EXP_MODE_FIX_FRAME_RATE,
} ISP_AEC_EXP_MODE_T;

/// AEC tuning paramters structure
typedef struct
{
    TS_BOOL                      aecBypass;
    TS_BOOL                      aeTuneEnable;
    TS_BOOL                      aeEnable;               /// default 1, [0]disable, [1]enable
    TS_BOOL                      aeHdrExpBaseSel;        /// default 1,[0:1] Manual, [0]short base exposure, [1]long base exposure
    TS_U8                        aeStatsSel;             /// default 2,[0:3] Manual, AE statistics information position selection, [0]AE0, [1]AE1, [2]AE2, [3]AE3
    TS_BOOL                      antiFlickerEnable;      /// default 0,[0:1] Manual, [0]Anti flicker disable,  [1]Anti flicker enable, 81:
    TS_U8                        antiFlickerFrequency;   /// default 50,[40:70] Manual, Anti flicker frequency setting  (ex: 50/60), 82:
    TS_U16                       sensitivityRatio;       /// default 4096,[410:40960] manual, lux index compensation to reference module, value is 4096*refY/testY
    TS_BOOL                      exposureTableEnable;    /// default 1, enable use exposure table do ae converge
    ISP_AEC_ROI_PARAM_S                 aeRoi;                  /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
    ISP_AEC_WEIGHT_TAB_PARAM_S          aeWeightTab;
    ISP_AEC_CONVERGE_PARAM_S       aeConvParam;
    ISP_AEC_EXP_MODE_T           eAECExpMode;
    ISP_AEC_LIGHT_MODE                highlightSupMode;
    ISP_OP_TYPE_E                opType;                 ///default 0, [0]auto, [1]manual
    
    ISP_AEC_MANUAL_PARAM_S manualParam;
    ISP_AEC_AUTO_PARAM_S autoParam;
} ISP_AEC_S;

/***************************************************
*                      AWB                          *
 ***************************************************/
typedef struct
{
    TS_BOOL    awbManualRoiEnable;     /// default 0,[0:1] Manual, Enable manual set AWB process ROI
    ROI_T   roi;                    /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
} ISP_AWB_ROI;

typedef struct _ISP_AWB_DETECT_ZONE_PARAM_S
{
    TS_U32     enable;       /// default 0, [0]disable, [1]enable
    TS_U32     luxStart;     /// lux index region start [1:1000]
    TS_U32     luxEnd;       /// lux index region end [1:1000]
    TS_U32     luxBuf;       /// lux index left and right buffer [1:256]
    TS_S32     left;         /// zone left [-1000:1000]
    TS_S32     right;        /// zone right [-1000:1000]
    TS_S32     top;          /// zone top [-1000:1000]
    TS_S32     bottom;       /// zone bottom [-1000:1000]
}ISP_AWB_DETECT_ZONE_PARAM_S;

typedef struct _ISP_AWB_MISLEAD_COLOR_ZONE_PARAM_S
{
    TS_U32     enable;         /// default 0, [0]disable, [1]enable
    TS_U32     zoneIdx;        /// detect color zone index [0:16][0:6] is H/A/TL84/CWF/D65/DF/SHADE
    TS_U32     luxStart;       /// lux index region start [1:1000]
    TS_U32     luxEnd;         /// lux index region end [1:1000]
    TS_U32     luxBuf;         /// lux index left and right buffer [1:256]
    TS_U32     detectPrcThr;   /// detect point percent threshold [0:1024]
    TS_U32     detectPrcBuf;   /// detect point percent buffer [0:512]
    TS_S32     left;           /// zone left [-1000:1000]
    TS_S32     right;          /// zone right [-1000:1000]
    TS_S32     top;            /// zone top [-1000:1000]
    TS_S32     bottom;         /// zone bottom [-1000:1000]
}ISP_AWB_MISLEAD_COLOR_ZONE_PARAM_S;

typedef struct _ISP_PREFCLOR_ZONE_PARAM_S
{
    TS_U32     enable;       /// default 0, [0]disable, [1]enable
    TS_U32     lightIdx;     /// default 0 [0: 6] light source index [0:6] H/A/TL84/CWF/D65/DF/SHADE
    TS_U32     luxStart;     /// lux index region start [1:1000]
    TS_U32     luxEnd;       /// lux index region end [1:1000]
    TS_U32     luxBuf;       /// lux index left and right buffer [1:256]
    TS_U32     xOffsetThr;   /// default 0[0: 256] percent of light source area width, x large than Thr then remapping x
    TS_U32     yOffsetThr;   /// default 0[0: 256] percent of light source area heihgt, y large than Thr then remapping y
    TS_U32     xClipRatio;   /// default 0 [0: 256] daylight locus offset clip ratio
    TS_U32     yClipRatio;   /// default 0 [0: 256] green and magenta offset clip ratio
    TS_U32     shiftRGain;   /// default 256 [128: 512]
    TS_U32     shiftBGain;   /// default 256 [128: 512]
}ISP_PREFCLOR_ZONE_PARAM_S;

typedef struct _ISP_EXTRA_COLOR_ZONE_PARAM_S
{
    TS_U32     enable;         /// default 0, [0]disable, [1]enable
    TS_U32     luxStart;       /// lux index region start [1:1000]
    TS_U32     luxEnd;         /// lux index region end [1:1000]
    TS_U32     luxBuf;         /// lux index left and right buffer [1:256]
    TS_U32     detectPrcThr;   /// detect point percent threshold [0:1024]
    TS_U32     detectPrcBuf;   /// detect point percent buffer [0:512]
    TS_S32     left;           /// zone left [-1000:1000]
    TS_S32     right;          /// zone right [-1000:1000]
    TS_S32     top;            /// zone top [-1000:1000]
    TS_S32     bottom;         /// zone bottom [-1000:1000]
    TS_U32     lightIdx;       /// light source index [0:7] H/A/TL84/CWF/D65/DF/SHADE/NULL
    TS_U32     weight;         /// extra color weight[0:256]
    TS_U32     shiftRGain;     /// default 256 [128: 512]
    TS_U32     shiftBGain;     /// default 256 [128: 512]
} ISP_EXTRA_COLOR_ZONE_PARAM_S;

typedef struct _ISP_AWB_STATISTICS_SHIFT_PARAM_S
{
    TS_U32     enable;           /// default 0, [0]disable, [1]enable
    TS_U32     lightIdx;         /// light source index [0:6] H/A/TL84/CWF/D65/DF/SHADE
    TS_U32     luxStart;         /// lux index region start [1:1000]
    TS_U32     luxEnd;           /// lux index region end [1:1000]
    TS_U32     luxBuf;           /// lux index left and right buffer [1:256]
    TS_U32     limitYPrc;        /// default 0 [0: 256] projection indide shrink 256 is 100%
    TS_U32     weightReducePrc;  /// default 0[0: 256] weight reduce percent 256 is 100%
}ISP_AWB_STATISTICS_SHIFT_PARAM_S;

typedef struct _ISP_AWB_LIGHT_SOURCE_AREA_PARAMS_S
{
    TS_U32     enable;        /// default 0, [0]disable, [1]enable
    TS_U32     lightIdx;      /// default 0 [0: 6] reference light source index
    TS_U32     luxStart;      /// lux index region start [1:1000]
    TS_U32     luxEnd;        /// lux index region end [1:1000]
    TS_U32     luxBuf;        /// lux index left and right buffer [1:256]
    TS_U32     scaleLeft;     /// default 256 [0: 512] light source area left scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
    TS_U32     scaleRight;    /// default 256 [0: 512] light source area right scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
    TS_U32     scaleTop;      /// default 256 [0: 512] light source area top scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
    TS_U32     scaleBottom;   /// default 256 [0: 512] light source area bottom scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
}ISP_AWB_LIGHT_SOURCE_AREA_PARAMS_S;

typedef struct _ISP_AWB_LIGHT_SOURCE_PROB_PARAM_S
{
    TS_U32     probH;         /// default 256 [0: 256]
    TS_U32     probA;         /// default 256 [0: 256]
    TS_U32     probTL84;      /// default 256 [0: 256]
    TS_U32     probCWF;       /// default 256 [0: 256]
    TS_U32     probD65;       /// default 256 [0: 256]
    TS_U32     probDF;        /// default 256 [0: 256]
    TS_U32     probShade;     /// default 256 [0: 256]
}ISP_AWB_LIGHT_SOURCE_PROB_PARAM_S;

typedef struct _ISP_SPEICAL_GAIN_PARAM_S
{
    TS_U32     specialHGainR;       /// default 256 [256: 1024] use for H
    TS_U32     specialHGainB;       /// default 256 [256: 1024] use for H
    TS_U32     specialAGainR;       /// default 256 [256: 1024] use for A
    TS_U32     specialAGainB;       /// default 256 [256: 1024] use for A
    TS_U32     specialTL84GainR;    /// default 256 [256: 1024] use for TL84
    TS_U32     specialTL84GainB;    /// default 256 [256: 1024] use for TL84
    TS_U32     specialCWFGainR;     /// default 256 [256: 1024] use for CWF
    TS_U32     specialCWFGainB;     /// default 256 [256: 1024] use for CWF
    TS_U32     specialD65GainR;     /// default 256 [256: 1024] use for D65
    TS_U32     specialD65GainB;     /// default 256 [256: 1024] use for D65
    TS_U32     specialDFGainR;      /// default 256 [256: 1024] use for DF
    TS_U32     specialDFGainB;      /// default 256 [256: 1024] use for DF
    TS_U32     specialShadeGainR;   /// default 256 [256: 1024] use for Shade
    TS_U32     specialShadeGainB;   /// default 256 [256: 1024] use for Shade
}ISP_SPEICAL_GAIN_PARAM_S;

typedef struct _ISP_AWB_SPECIAL_WEIGHTR_PARAM_S
{
    TS_U32     weightH;         /// default 0 [0: 256]
    TS_U32     weightA;         /// default 0 [0: 256]
    TS_U32     weightTL84;      /// default 0 [0: 256]
    TS_U32     weightCWF;       /// default 0 [0: 256]
    TS_U32     weightD65;       /// default 0 [0: 256]
    TS_U32     weightDF;        /// default 0 [0: 256]
    TS_U32     weightShade;     /// default 0 [0: 256]
}ISP_AWB_SPECIAL_WEIGHTR_PARAM_S;

typedef struct _ISP_AWB_NON_PREDICT_PARAM_S
{
    TS_U32 neutralPointPrcThrL;     /// default 10,  [0:256] neutral point percent less than neutralPointPrcThrL then use non-neutral awb gain as final awb gain
    TS_U32 neutralPointPrcThrH;     /// default 20,  [0:256] neutral point percent large than neutralPointPrcThrH then use neutral awb gain as final awb gain
    TS_U32 defaultGainWeight;       /// default 128, [0:256] use this weight blend default gain and temporal predict gain as non-neutral awb gain
    TS_U32 defaultGainR;            /// default 512, [256:2048] default R gain
    TS_U32 defaultGainG;            /// default 256, [256:2048] default G gain
    TS_U32 defaultGainB;            /// default 512, [256:2048] default B gain
    TS_U32 enqueNeutralPointThr;    /// default 128, [0:256] H/A/TL84/D65/SHADE white point large than this threshold, then meet Condition 1
    TS_U32 enqueCWFDFThr;           /// default 128, [0:256] CWF and DF white point less than this threshold, then meet Condition 2
} ISP_AWB_NON_PREDICT_PARAM_S;

typedef struct _ISP_AWB_FACE_PARAM_S
{
    TS_U32      enable;              /// default 0,[0:1] enable face awb
    TS_U32      enableNR;            /// default 0,[0:1] enable exclude face roi white point
    TS_U32      weight;              /// default 40,[0:100] face awb max weight
    TS_U32      refTargetTolerance;  /// default 8,[0:32] face reference target tolerance range
    TS_U32      faceScale;           /// default 100,[10,1000] face roi scale ratio, 100 base
    TS_U32      faceSizeRatioLow;    /// default 102,[0:1024] face size ratio threshold low, 1024 base
    TS_U32      faceSizeRatioHi;     /// default 204,[0:1024] face size ratio threshold high, 1024 base
    TS_U32      distThrLow;          /// default 30,[0:255] distance low threshold between face XY and face target
    TS_U32      distThrHi;           /// default 150,[0:255] distance high threshold between face XY and face target
    TS_U32      facePrefGainR;       /// default 256,[1:1024] Manual, preference R Gain
    TS_U32      facePrefGainB;       /// default 256,[1:1024] Manual, preference B Gain
} ISP_AWB_FACE_PARAM_S;

typedef struct _ISP_AWB_LUMA_WEIGHT_LUT_PARAM_S
{
    TS_U32 weightLut[16];
} ISP_AWB_LUMA_WEIGHT_LUT_PARAM_S;

typedef struct _ISP_QWB_SHRINK_PARAM_S
{
    TS_U32      enable;        /// default 0, [0]disable, [1]enable
    TS_U32      lightIdx;      /// default 0, [0: 6] reference light source index
    TS_U32      ratio;         /// default 10, [0:128] shink ratio
    TS_U32      enLeft;        /// default 0, [0,1]enable/disable left shrink
    TS_U32      enRight;       /// default 0, [0,1]enable/disable left shrink
    TS_U32      enTop;         /// default 0, [0,1]enable/disable top shrink
    TS_U32      enBot;         /// default 0, [0,1]enable/disable bottom shrink
    TS_U32      leftObj;       /// default 0, [0,7]left shrink object(left adjacent color zone)
    TS_U32      rightObj;      /// default 0, [0,7]right shrink object(right adjacent color zone)
    TS_U32      topObj;        /// default 0, [0,7]top shrink object(top adjacent color zone)
    TS_U32      botObj;        /// default 0, [0,7]bottom shrink object(bottom adjacent color zone)
}ISP_QWB_SHRINK_PARAM_S;

typedef struct
{
    TS_U16 awbRgain;
    TS_U16 awbGgain;
    TS_U16 awbBgain;
} ISP_AWB_MANUAL_PARAM_S;

typedef struct
{
    DYNAMIC_TAB(ISP_AWB_LIGHT_SOURCE_AREA_PARAMS_S, awbLightSourceAreaScale); /// awb standard detect zone params

    DYNAMIC_TAB(ISP_AWB_DETECT_ZONE_PARAM_S, awbDetectZone); ///awb detect zone

    DYNAMIC_TAB(ISP_AWB_MISLEAD_COLOR_ZONE_PARAM_S, awbMisleadColorZone); /// awb mislead zone

    DYNAMIC_TAB(ISP_PREFCLOR_ZONE_PARAM_S, awbPrefColorZone); /// awb perference color zone

    DYNAMIC_TAB(ISP_AWB_LIGHT_SOURCE_PROB_PARAM_S, awbLightsourceProb); /// awb light source prob

    DYNAMIC_TAB(ISP_AWB_STATISTICS_SHIFT_PARAM_S, awbStatisticsShift); /// awb statistics shift for each light source

    DYNAMIC_TAB(ISP_EXTRA_COLOR_ZONE_PARAM_S, awbExtraColorZone); /// awb extra color for mix extra color zone awb gain

    DYNAMIC_TAB(ISP_SPEICAL_GAIN_PARAM_S, awbSpecialGain); /// awb special gain for all light source area

    DYNAMIC_TAB(ISP_AWB_SPECIAL_WEIGHTR_PARAM_S, awbSpecialGainWeight); /// blend special gain weight

    DYNAMIC_TAB(ISP_AWB_LUMA_WEIGHT_LUT_PARAM_S, awbLumaWeightLut); ///luma lut table

    DYNAMIC_TAB(ISP_AWB_NON_PREDICT_PARAM_S, awbNonNeutralPredict); /// blend non neutral predict gain

    DYNAMIC_TAB(ISP_QWB_SHRINK_PARAM_S, awbShrinkParam); /// awb shrink param for each light source
} ISP_AWB_AUTO_PARAM_S;

/// AWB tuning parameters
typedef struct
{
    TS_BOOL              awbBypass;
    TS_BOOL              awbTuneEnable;
    TS_BOOL              awbEnable;          /// default 1, [0]disable, [1]enable
    TS_U8                awbConvergeStep;    /// default 10,[1:20] Manual, AWB convergence speed, 92:
    TS_U8                awbStableRange;     /// default 1,[1:100] Manual, AWB convergence stability range, 93:
    TS_BOOL              awbLumaWeightEnable;/// default 1,[0:1][0]disable, [1]enable
    TS_U16               awbPrefGainR;       /// default 256,[1:1024] Manual, shift R Gain, 99:
    TS_U16               awbPrefGainB;       /// default 256,[1:1024] Manual, shift B Gain, 100:
    TS_U16               awbLowlightLuxThr;  /// default 420,[1:1024] Manual, Lowlight lux index threshold, 101:
    TS_U16               awbLowctRgPosThr;   /// default 3800,[1:8192] Manual, RGPos(RG ratio = R/G) lowCT threshold, 102:
    TS_U16               awbDarkPixelThr;    /// default 4,[0:2048] aac_min_th
    TS_U16               awbSatPixelThr;     /// default 4090,[2049:4095] aac_max_th
    TS_U8                awbDarkPrcThr;      /// default 50, [0:255]dark pixel percent large than this threshold, drop this white point
    TS_U8                awbSatPrcThr;       /// default 25, [0:255] saturation pixel percent large than this threshold, drop this white point
    ISP_AWB_ROI         awbRoi;             /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
    ISP_AWB_FACE_PARAM_S faceAwbParam;
    TS_U16               awbMaxRgain;        /// default 1024,[1:1024]  
    TS_U16               awbMinRgain;        /// default 1,[1:1024]
    TS_U16               awbMaxBgain;        /// default 1024,[1:1024]  
    TS_U16               awbMinBgain;        /// default 1,[1:1024]
    ISP_OP_TYPE_E opType;        /// default 0, [0]auto, [1]manual

    ISP_AWB_MANUAL_PARAM_S manualParam;
    ISP_AWB_AUTO_PARAM_S autoParam;
} ISP_AWB_S;


/***************************************************
*                      HSV                          *
 ***************************************************/

typedef struct
{
    TS_U32  tableValue[33]; /// default 0x80, [0:511]
} ISP_HSV_TABLE33_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  tableValue[36]; /// default 0x80, [0:511]
} ISP_HSV_TABLE36_BY_GAIN_PARAM_S;

typedef struct
{
    TS_U32  tableValue[37]; /// default 0x80, [0:511]
} ISP_HSV_TABLE37_BY_GAIN_PARAM_S;

typedef struct{
    TS_U32  hsvStrBS[33];          /// default 0x80, [0:511]
    TS_U32  hsvSBV[37];            /// default 0x80, [0:511]
    TS_U32  hsvSBS[33];            /// default 0x80, [0:511]
    TS_U32  hsvSBH[36];            /// default 0x80, [0:511]
    TS_U32  hsvVBH[36];            /// default 0x80, [0:511]
    TS_U32  hsvHBH[36];            /// default 0x80, [0:511]
} ISP_HSV_MANUAL_PARAM_S;

typedef struct{
    DYNAMIC_TAB(ISP_HSV_TABLE33_BY_GAIN_PARAM_S, hsvStrBS);
    DYNAMIC_TAB(ISP_HSV_TABLE37_BY_GAIN_PARAM_S, hsvSBV);    
    DYNAMIC_TAB(ISP_HSV_TABLE33_BY_GAIN_PARAM_S, hsvSBS);
    DYNAMIC_TAB(ISP_HSV_TABLE36_BY_GAIN_PARAM_S, hsvSBH);
    DYNAMIC_TAB(ISP_HSV_TABLE36_BY_GAIN_PARAM_S, hsvVBH);
    DYNAMIC_TAB(ISP_HSV_TABLE36_BY_GAIN_PARAM_S, hsvHBH);
} ISP_HSV_AUTO_PARAM_S;

typedef struct
{
    /// static parameters
    TS_BOOL hsvBypass;
    TS_BOOL hsvTuneEnable;     /// default 1, [0:1], LSH tuning enable/disable
    TS_BOOL hsvDebugMode;    /// default 1, [0:9], debug mode 
    TS_BOOL hsvVBHEn;    /// default 1, [0:1], 
    TS_BOOL hsvHBHEn;    /// default 1, [0:1], 
    TS_BOOL hsvSBHEn;    /// default 1, [0:1], 
    TS_BOOL hsvSBSEn;    /// default 1, [0:1], 
    TS_BOOL hsvSBVEn;    /// default 1, [0:1], 
    TS_BOOL hsvVBHFrac;    /// default 1, [0:7], 
    TS_BOOL hsvHBHFrac;    /// default 1, [0:7], 
    TS_BOOL hsvSBHFrac;    /// default 1, [0:7], 
    TS_BOOL hsvSBSFrac;    /// default 1, [0:7], 
    TS_BOOL hsvSBVFrac;    /// default 1, [0:7], 
    ISP_OP_TYPE_E opType;       /// default 1, [0:1]
   
    /// dynamic parameters
    ISP_HSV_MANUAL_PARAM_S manualParam;
    ISP_HSV_AUTO_PARAM_S autoParam;
} ISP_HSV_S;

typedef enum
{
    JSON_TUNING,
    JSON_CALIBRATION,
} ISP_JSON_TYPE_E;

typedef enum {
    DUMP_MODE_RAW,
    DUMP_MODE_YUV,
    DUMP_MODE_AAO,
    DUMP_MODE_TXT,
    DUMP_MODE_REG,
    DUMP_MODE_AI,
} ISP_DUMP_MODE_E;

typedef struct {
    TS_U8  camId;
    TS_U32 frameNum;
    ISP_DUMP_MODE_E dumpMode;
} ISP_CAP_INPUT_S;

typedef struct {
    TS_U16 size;
    TS_U32 addr;
    TS_U16 senNum;
} ISP_CAP_OUTPUT_S;

typedef struct {
    ISP_CAP_INPUT_S input;
    ISP_CAP_OUTPUT_S output;
} ISP_CAP_S;

typedef enum
{
	ISP_COMPLEX_SCENE_OPT_EXIT = 0,
	ISP_COMPLEX_SCENE_INTO,
} ISP_COMPLEX_SCENE_OPT_E;

/***************************************************
*		     	ir auto attr		               *  
***************************************************/

typedef enum {
    ISP_IR_SWITCH_TO_NONE,
	ISP_IR_SWITCH_TO_DAY,
	ISP_IR_SWITCH_TO_NIGHT,
	ISP_IR_SWITCH_STATUS_BUTT,
}ISP_IR_SWITCH_STATUS_E;
	
typedef struct{
	TS_U32                 Day2NightThresh;  //  defaultValue="2004604572" numberType="uint" min="0" max="4096" edit="true"
	TS_U32                 IrNight2DayThresh;
    TS_U32                 WlNight2DayThresh;
    TS_U32                 RgMax;
    TS_U32                 RgMin;
    TS_U32                 BgMax;
    TS_U32                 BgMin;
	ISP_IR_SWITCH_STATUS_E IR_switch;
}ISP_IR_AUTO_ATTR_S;

#pragma pack()

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* __TS_COMM_ISP_H__ */
