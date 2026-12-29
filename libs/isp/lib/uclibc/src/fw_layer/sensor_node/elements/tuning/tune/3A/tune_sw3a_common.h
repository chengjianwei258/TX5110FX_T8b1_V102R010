/************************************************************************************************
 * This source code is CONFIDENTIAL and any use by you is subject to the terms of the agreement
 * between you and Arm China or the terms of the agreement between you and the party authorised
 * by Arm China to disclose this document to you.
 *
 * The confidential and proprietary information contained in this file may only be used by a
 * person authorised under and to the extent permitted by a subsisting licensing agreement from
 * Arm China.
 *
 * This entire notice must be reproduced on all copies of this file and copies of this file may
 * only be made by a person if such person is permitted to do so under the terms of a subsisting
 * license agreement from Arm China.
 *
 * Release Information: Linlon-i5-r0p2-00eac0
 *
 * Copyright (C) 2021 Arm Technology (China) Co. Ltd. All rights reserved.
 *
 ***********************************************************************************************/

#ifndef __TUNE_SW3A_COMMON_H__
#define __TUNE_SW3A_COMMON_H__

#include "types_utils.h"
////////////////////////  AEC  ///////////////////////////
#define AE_UPDATE_BUFFER_LEN (4)   /// must >= 4

typedef enum
{
    EXP_METERRING_MODE_CENTER           = 0,
    EXP_METERRING_MODE_AVERAGE,
    EXP_METERRING_MODE_UP_TO_DOWN,
    EXP_METERRING_MODE_DOWN_TO_UP,
    EXP_METERRING_MODE_LEFT_TO_RIGHT,
    EXP_METERRING_MODE_RIGHT_TO_LEFT,
    EXP_METERRING_MODE_MAX,
} exp_meterring_mode_t;

/// AEC converge params no need trigger by lux
typedef struct
{
    u32  aeConvergeStep;//  defaultValue="0" numberType="uint" min="3" max="32" edit="true"
    u32  aeMaxConvSpeed;//  defaultValue="0" numberType="uint" min="30" max="200" edit="true"
    u32  aeStableInRange;//  defaultValue="0" numberType="uint" min="2" max="255" edit="true"
    u32  aeStableOutRange;//  defaultValue="0" numberType="uint" min="5" max="512" edit="true"
    u32  aeSaturationThr;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  aeStatsYIdx;//  defaultValue="0" numberType="uint" min="0" max="3" edit="true"
    u32  aeChgFrameCnt;//  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
}ae_converge_param_t;

/// AEC target  parameters, trigger by Lux
typedef struct
{
    u32  aeTarget;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  aeHighContrTarget;//  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32  aeLowLevel;//  defaultValue="0" numberType="uint" min="0" max="100000" edit="true"
    u32  aeHighLevel;//  defaultValue="0" numberType="uint" min="0" max="100000" edit="true"
    u32  aeLowContrast;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  aeHighContrast;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  aeLongTarget;//  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32  aeLmRatioMax;//  defaultValue="0" numberType="uint" min="1" max="64" edit="true"
    u32  aeMidTarget;//  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32  aeMsRatioMax;//  defaultValue="0" numberType="uint" min="1" max="64" edit="true"
    u32  aeShortTarget;//  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32  aeSvsRatioMax;//  defaultValue="0" numberType="uint" min="1" max="64" edit="true"
    u32  aeSaturationMaxPercent;//  defaultValue="0" numberType="uint" min="0" max="102400" edit="true"
} ae_target_param_t;

/// AEC ROI information
typedef struct
{
    BOOL    aeManualRoiEnable;     //  defaultValue="false" edit="true"
    roi_t   roi;                   /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
} aec_roi_t;

/// AEC Weight table
typedef struct
{
    u8      aeWeightTabSel;   //  defaultValue="0" numberType="uint" min="0" max="5" edit="true"
    u32     tab[6][225]; // type="tableDialogMultiLine" defaultValue=[225:225:225:225:225:225] numberType="int" min="0" max="65536" edit="true"
} aec_weight_tab_t;

typedef struct _knee_point_t
{
    u32 frameRate;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"
    u32 totalGain;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"
    u32 incrementPriority; //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
}aec_exp_knee_point_t;


/// Face AEC Converge parameters, trigger by Lux
typedef struct
{
    u32     faceAeStatsSel;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     faceAeConvergeStep;//  defaultValue="0" numberType="uint" min="1" max="32" edit="true"
    u32     faceAeStableRange;//  defaultValue="0" numberType="uint" min="1" max="255" edit="true"
    u32     faceAeRawTarget;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32     faceAeYuvTarget;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32     faceAeScale;//  defaultValue="0" numberType="uint" min="10" max="1000" edit="true"
    u32     faceAeCropTop;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"
    u32     faceAeCropBot;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"
    u32     faceAeCropLef;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"
    u32     faceAeCropRig;//  defaultValue="0" numberType="uint" min="0" max="50" edit="true"

    u32     faceAeInCntThr;        //  defaultValue="0" numberType="uint" min="1" max="100" edit="true"
    u32     faceAeOutCntThr;       //  defaultValue="0" numberType="uint" min="1" max="100" edit="true"
    u32     faceAeSmallSizeThr;    //  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
                                    ///  less than this value, judge as small face.permillage 10:1-1000)
} face_aec_converge_params_t;

typedef struct{
    u32  expLineCount[4];   // type="tableDialog" defaultValue=[4] numberType="int" min="0" max="2147483647" edit="true"
    u32  totalGain[4];      // type="tableDialog" defaultValue=[4] numberType="int" min="0" max="2147483647" edit="true"
} tune_aec_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(ae_target_param_t, aecLuxConvTabSBase);
    DYNAMIC_TABLE(ae_target_param_t, aecLuxConvTabLBase);
    DYNAMIC_TABLE(ae_target_param_t, aecLuxConvTabSBaseHlSup);
    DYNAMIC_TABLE(face_aec_converge_params_t, faceAecLuxConvTab);
    DYNAMIC_TABLE(aec_exp_knee_point_t, aecExpKneePoint);
} tune_aec_auto_param_t;

typedef enum _aec_exp_mode_t
{
    AEC_EXP_MODE_SLOW_SHUTTTER = 0,
    AEC_EXP_MODE_FIX_FRAME_RATE,
} aec_exp_mode_t;

typedef enum _ae_LIGHTMode
{
    normal_ae = 0,
    highlight_suppress,
    lowlight_strengthen,
} aec_light_mode_t;

/// AEC tuning paramters structure
typedef struct
{
    BOOL                      aecBypass;            //  defaultValue="false" edit="true"
    BOOL                      aeTuneEnable;         //  defaultValue="false" edit="true"
    BOOL                      aeEnable;             //  defaultValue="false" edit="true"
    BOOL                      aeHdrExpBaseSel;      //  defaultValue="false" edit="true"
    u8                        aeStatsSel;           //  defaultValue="0" numberType="uint" min="0" max="3" edit="true"
    BOOL                      antiFlickerEnable;    //  defaultValue="false" edit="true"
    u8                        antiFlickerFrequency;   //  defaultValue="0" numberType="uint" min="40" max="70" edit="true"
    u16                       sensitivityRatio;       //  defaultValue="0" numberType="uint" min="4090" max="40960" edit="true"
    BOOL                      exposureTableEnable;    //  defaultValue="false" edit="true"
    aec_roi_t                 aeRoi;                  
    aec_weight_tab_t          aeWeightTab;
    ae_converge_param_t       aeConvParam;
    aec_exp_mode_t            eAECExpMode;
    aec_light_mode_t          highlightSupMode;
    op_type_e                 opType;                 // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    
    tune_aec_manual_param_t manualParam;
    tune_aec_auto_param_t autoParam;
} tune_aec_param_t;

////////////////////////  AWB  ///////////////////////////
#define AWB_MAX_DETECT_ZONE        10
#define AWB_MAX_MISLEAD_COLOR_ZONE 10
#define AWB_MAX_EXTRA_COLOR_ZONE   10

typedef struct
{
    BOOL    awbManualRoiEnable;       //  defaultValue="false" edit="true"
    /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
    roi_t   roi;                    
} awb_roi_t;

typedef struct _awb_detect_zone_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    s32     left;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     right;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     top;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     bottom;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"

}awb_detect_zone_t;

typedef struct _awb_mislead_color_zone_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     zoneIdx;//  defaultValue="0" numberType="uint" min="0" max="16" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    u32     detectPrcThr;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32     detectPrcBuf;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    s32     left;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     right;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     top;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     bottom;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"

}awb_mislead_color_zone_t;

typedef struct _awb_prefcolor_zone_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     lightIdx;//  defaultValue="0" numberType="uint" min="0" max="6" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    u32     xOffsetThr;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     yOffsetThr;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     xClipRatio;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     yClipRatio;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     shiftRGain;//  defaultValue="0" numberType="uint" min="128" max="512" edit="true"
    u32     shiftBGain;//  defaultValue="0" numberType="uint" min="128" max="512" edit="true"
}awb_prefcolor_zone_t;

typedef struct _awb_extra_color_zone_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    u32     detectPrcThr;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32     detectPrcBuf;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    s32     left;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     right;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     top;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    s32     bottom;//  defaultValue="0" numberType="uint" min="-1000" max="1000" edit="true"
    u32     lightIdx;//  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32     weight;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     shiftRGain;//  defaultValue="0" numberType="uint" min="128" max="512" edit="true"
    u32     shiftBGain;//  defaultValue="0" numberType="uint" min="128" max="512" edit="true"
}awb_extra_color_zone_t;

typedef struct _awb_statistic_shift_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     lightIdx;//  defaultValue="0" numberType="uint" min="0" max="6" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    u32     limitYPrc;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightReducePrc;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

}awb_statistics_shift_t;

typedef struct _awb_light_source_area_param_t
{
    u32     enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32     lightIdx;//  defaultValue="0" numberType="uint" min="0" max="6" edit="true"
    u32     luxStart;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxEnd;//  defaultValue="0" numberType="uint" min="1" max="1000" edit="true"
    u32     luxBuf;//  defaultValue="0" numberType="uint" min="1" max="256" edit="true"
    u32     scaleLeft;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32     scaleRight;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32     scaleTop;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32     scaleBottom;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
}awb_light_source_area_param_t;

typedef struct _awb_light_source_prob_t
{
    u32     probH;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probA;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probTL84;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probCWF;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probD65;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probDF;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     probShade;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

}awb_light_source_prob_t;

typedef struct _awb_special_gain_t
{
    u32     specialHGainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialHGainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialAGainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialAGainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialTL84GainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialTL84GainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialCWFGainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialCWFGainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialD65GainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialD65GainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialDFGainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialDFGainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialShadeGainR;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
    u32     specialShadeGainB;//  defaultValue="0" numberType="uint" min="256" max="1024" edit="true"
}awb_special_gain_t;

typedef struct _awb_special_gain_weight_t
{
    u32     weightH;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightA;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightTL84;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightCWF;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightD65;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightDF;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32     weightShade;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

}awb_special_gain_weight_t;

typedef struct _awb_non_neutral_predict_t
{
    u32 neutralPointPrcThrL;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 neutralPointPrcThrH;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 defaultGainWeight;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 defaultGainR;//  defaultValue="0" numberType="uint" min="256" max="2048" edit="true"
    u32 defaultGainG;//  defaultValue="0" numberType="uint" min="256" max="2048" edit="true"
    u32 defaultGainB;//  defaultValue="0" numberType="uint" min="256" max="2048" edit="true"
    u32 enqueNeutralPointThr;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 enqueCWFDFThr;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

} awb_non_neutral_predict_t;

typedef struct _face_awb_param_t
{
    u32      enable;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      enableNR;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      weight;//  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32      refTargetTolerance;//  defaultValue="0" numberType="uint" min="0" max="32" edit="true"
    u32      faceScale;//  defaultValue="0" numberType="uint" min="10" max="1000" edit="true"
    u32      faceSizeRatioLow;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32      faceSizeRatioHi;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32      distThrLow;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32      distThrHi;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32      facePrefGainR;//  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u32      facePrefGainB;//  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
} face_awb_param_t;

typedef struct _luma_weight_lut
{
    u32 weightLut[16];  // type="tableDialog" defaultValue=[16] numberType="uint" min="0" max="100" edit="true"
} luma_weight_lut_t;

typedef struct _awb_shrink_param_t
{
    u32      enable;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      lightIdx;      //  defaultValue="0" numberType="uint" min="0" max="6" edit="true"
    u32      ratio;         //  defaultValue="0" numberType="uint" min="0" max="128" edit="true"
    u32      enLeft;        //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      enRight;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      enTop;         //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      enBot;         //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32      leftObj;       //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32      rightObj;      //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32      topObj;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32      botObj;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
}awb_shrink_param_t;

typedef struct
{
    u16 awbRgain;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u16 awbGgain;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u16 awbBgain;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
} tune_awb_manual_param_t;

typedef struct
{
    DYNAMIC_TABLE(awb_light_source_area_param_t, awbLightSourceAreaScale); /// awb standard detect zone params

    DYNAMIC_TABLE(awb_detect_zone_t, awbDetectZone); ///awb detect zone

    DYNAMIC_TABLE(awb_mislead_color_zone_t, awbMisleadColorZone); /// awb mislead zone

    DYNAMIC_TABLE(awb_prefcolor_zone_t, awbPrefColorZone); /// awb perference color zone

    DYNAMIC_TABLE(awb_light_source_prob_t, awbLightsourceProb); /// awb light source prob

    DYNAMIC_TABLE(awb_statistics_shift_t, awbStatisticsShift); /// awb statistics shift for each light source

    DYNAMIC_TABLE(awb_extra_color_zone_t, awbExtraColorZone); /// awb extra color for mix extra color zone awb gain

    DYNAMIC_TABLE(awb_special_gain_t, awbSpecialGain); /// awb special gain for all light source area

    DYNAMIC_TABLE(awb_special_gain_weight_t, awbSpecialGainWeight); /// blend special gain weight

    DYNAMIC_TABLE(luma_weight_lut_t, awbLumaWeightLut); ///luma lut table

    DYNAMIC_TABLE(awb_non_neutral_predict_t, awbNonNeutralPredict); /// blend non neutral predict gain

    DYNAMIC_TABLE(awb_shrink_param_t, awbShrinkParam); /// awb shrink param for each light source
} tune_awb_auto_param_t;

/// AWB tuning parameters
typedef struct
{   
    BOOL              awbBypass;        //  defaultValue="false" edit="true"
    BOOL              awbTuneEnable;    //  defaultValue="false" edit="true"
    BOOL              awbEnable;        //  defaultValue="false" edit="true"
    u8                awbConvergeStep;    //  defaultValue="0" numberType="uint" min="1" max="20" edit="true"
    u8                awbStableRange;     //  defaultValue="0" numberType="uint" min="1" max="20" edit="true"
    BOOL              awbLumaWeightEnable;   //  defaultValue="false" edit="true"
    u16               awbPrefGainR;//  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbPrefGainB;//  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbLowlightLuxThr;//  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbLowctRgPosThr;//  defaultValue="0" numberType="uint" min="1" max="8192" edit="true"
    u16               awbDarkPixelThr;//  defaultValue="0" numberType="uint" min="0" max="2048" edit="true"
    u16               awbSatPixelThr;//  defaultValue="0" numberType="uint" min="2049" max="4095" edit="true"
    u8                awbDarkPrcThr;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u8                awbSatPrcThr;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    awb_roi_t         awbRoi;             /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
    face_awb_param_t faceAwbParam;
    u16               awbMaxRgain;      //  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbMinRgain;     //  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbMaxBgain;     //  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    u16               awbMinBgain;     //  defaultValue="0" numberType="uint" min="1" max="1024" edit="true"
    op_type_e opType;        // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    tune_awb_manual_param_t manualParam;
    tune_awb_auto_param_t autoParam;
} tune_awb_param_t;

////////////////////////  AF  ///////////////////////////
/// AF table index
typedef enum
{
    AF_NEAR_LIMIT_IDX = 0,
    AF_7CM_IDX        = 1,
    AF_10CM_IDX       = 2,
    AF_14CM_IDX       = 3,
    AF_20CM_IDX       = 4,
    AF_30CM_IDX       = 5,
    AF_40CM_IDX       = 6,
    AF_50CM_IDX       = 7,
    AF_60CM_IDX       = 8,
    AF_120CM_IDX      = 9,
    AF_HYP_F_IDX      = 10,
    AF_INF_LIMIT_IDX  = 11,
    AF_MAX_IDX        = 12,
} af_table_index_t;

/// AF Converge parameters, trigger by afZoomVal
typedef struct
{
    u32    afNearEndPos;
    u32    afFarEndPos;
    u32    afNearMarginPercent;
    u32    afFarMarginPercent;
    u32    afMoveStep;
} af_zoom_focus_mapping_t;

/// AF ROI information
typedef struct
{
    BOOL    afManualRoiEnable;     /// default 0,[0:1] Manual, Enable manual set AF process ROI
    roi_t   roi;                   /// default left/top 1,[0:14] w/h 13,[1:15]Manual, ROI 0-14 block number
} af_roi_t;

/// af monitor and contrast search params
typedef struct
{
    u32     afLumaChangeThr;         /// default 15,[0:50] Manual, If current average luma is larger than Thr*Ref_Value,  change cnt + 1, 118:
    u32     afLumaChangeCntThr;      /// default 6,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change, 119:
    u32     afLumaStableThr;         /// default 3,[0:50] Manual, If current (average luma - previous frame average luma) is smaller then StableThr, stable cnt +1, 120:
    u32     afLumaStableCntThr;      /// default 6,[0:50] Manual, stable cnt > StableCntThr, judge as scene stable, 121:
    u32     afExposureChgThr;        /// default 5,[0:100] Manual, exposure thange > Thr then judge as change and trigger AF, 122:
    u32     afFvChangeEnable;        /// default 1,[0:1] Manual, 1 - scene change reference FV change, 123:
    u32     afFvChangeThr;           /// default 20,[0:50] Manual, curr FV > Thr*Ref_Value then change cnt + 1, 124:
    u32     afFvChangeCntThr;        /// default 2,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change, 125:
    u32     afFvStableThr;           /// default 10,[0:50] Manual, curr fv - previous frame fv < StableThr then stable cnt +1, 126:
    u32     afFvStableCntThr;        /// default 5,[0:50] Manual, stable cnt > StableCntThr, judge as scene stable, 127:
    u32     afFvIncRatio;            /// default 1060,[1000:1500] Manual, fv increase ratio > xxx/1000 judge as fv inc
    u32     afFvDecRatio;            /// default 980,[500:1000] Manual, fv decrease ratio < xxx/1000 judge as fv dec
    u32     afIncDecPeakRatio;       /// default 86,[50:100] Manual, FVIncDecPeakRatio for find the peak, 100 base, 128:
    u32     afDecDecPeakRatio;       /// default 86,[50:100] Manual, FVDecDecPeakRatio for find the peak, 100 base, 129:
    u32     roiScale;                /// default 100,[10:1000]Manual, lowlight scene could set large ROI to do contrast af, 100 base
} af_param_by_lux_t;

/// Face roi scale params
typedef struct
{
    u32     roiScale;               /// default 100,[10:1000] whole roi scale ratio
    u32     topRatio;               /// default 100,[10:1000] roi left scale ratio
    u32     botRatio;               /// default 100,[10:1000] roi bottom scale ratio
    u32     leftRatio;              /// default 100,[10:1000] roi left scale ratio
    u32     rightRatio;             /// default 100,[10:1000] roi right scale ratio
    u32     faceInCntThr;           /// default 4, [1:100](face in count greater than this value, judge as had face enter)
    u32     faceOutCntThr;          /// default 8, [1:100](face out count greater than this value, judge as face disappear)
    u32     faceSmallSizeThr;       /// default 10, [1:1000] (face size (face_width * face_height / img_width * img_height)
                                    ///  less than this value, judge as small face.permillage 10:1-1000)
} face_af_roi_param_t;

/// AF tuning paramters structure
typedef struct
{
    BOOL                      afEnable;                /// default 1, [0]disable, [1]enable
    BOOL                      afSourceSelYuv;          /// default 0,[0:1] Manual, [0]raw stats  [1]yuv stats, 115:
    u8                        afBackjumpCompStep;      /// default 4,[0:7] Manual, BackJumpCompStep when  direct change, 117:
    u8                        afMoveSkipFrame;         /// default 1,[0:3]Manual set skip frame num after motor move finish
    af_roi_t                  afRoi;                   /// default 5,[0:14] Manual, ROI start x, 0-14 block number, 135:
    u8                        afRoiBlockNumX;          /// default 5,[1:9] Manual, ROI sub block number x
    u8                        afRoiBlockNumY;          /// default 5,[1:9] Manual, ROI sub block number y
    u8                        afNearRange;             /// default 20,[0:100] Manual, pos < search range * xxx% set as near range
    u8                        afFarRange;              /// default 70,[0:100] Manual, pos > search range * xxx% set as far range
    u16                       afBloomingThr;           /// default 3800,[0:4095] Manual, pixel value > Thr, judge as blooming pixel
    u32                       afBloomingCntThr;        /// default 80,[0:100] Manual, plooming pixel count thr, > thr judge as poing light af scene
    u32                       afBloomingGainThr;       /// default 1023,[0:maxGain] Manual, ae total gain > thr then start judge poinng light af scene
    u32                       afLowlightGainThr;       /// default 65536,[0:542720] Manual, gain < Thr, judge as Low light scene, 132:
    u8                        afMacroSearchEndThr;     /// default 50,[0:100] Manual, set search end pos = search max - search Range * 50%, 133:
    u32                       afWeight[25];
    u32                       afGammaLut[33];
//    u32                       afTable[AF_MAX_IDX];
    u32                       afMotorZoomInit;
    DYNAMIC_TABLE(af_zoom_focus_mapping_t, afZoomFocusMappingTab);

    DYNAMIC_TABLE(af_param_by_lux_t, afParamByLux);

    DYNAMIC_TABLE(face_af_roi_param_t, faceAfRoiParam);
}tune_af_param_t;

/// SW 3A tuning parameters
typedef struct
{
    tune_version_t   sw3aAlgoVersion; // create_xml="false"
    tune_version_t   sw3aTuneVersion; // create_xml="false"
    tune_alg_attr_t  sw3aAlgoAttr;    // create_xml="false"
    tune_aec_param_t ae;
    tune_awb_param_t awb;
    tune_af_param_t  af;              // create_xml="false"
} tune_sw3a_params_t;

#endif
