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

#ifndef __TUNE_ISP_GGC_V0_H__
#define __TUNE_ISP_GGC_V0_H__

#if (defined(HW_BUILD_FOR_I5) || defined(HW_BUILD_FOR_I5_R1P0)  || defined(HW_BUILD_FOR_I3) || defined(HW_BUILD_FOR_CUST0))

#include "tune_utils.h"

/***************************************************
*                      GGC                          *
 ***************************************************/
typedef struct
{
    u32   ggcAdvCurveContrastManualStr;      //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveContrastAutoMode;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  ggcAdvCurveContrastAutoStr;        //  defaultValue="0" numberType="uint" min="0" max="2000" edit="true"
    u32  ggcAdvCurveContrastSmoothRate;     //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32  ggcAdvCurveDehazeStrLight;         //  defaultValue="0" numberType="uint" min="0" max="8192" edit="true"
    u32  ggcAdvCurveDehazeStrDark;          //  defaultValue="0" numberType="uint" min="0" max="8192" edit="true"
    u32  ggcAdvCurveGlobalLuminationAdj;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32 ggcAdvCurveLocalAdaptiveNode0; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode1; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode2; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode3; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode4; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode5; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode6; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"

    u32 ggcAdvCurveLocalLumAdjNode0; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode1; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode2; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode3; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode4; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode5; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode6; //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"

} ggc_adv_curve_param_by_lux_t;

typedef struct
{
    u32   ggcAdvCurveContrastManualStr;      //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveContrastAutoMode;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  ggcAdvCurveContrastAutoStr;        //  defaultValue="0" numberType="uint" min="0" max="2000" edit="true"
    u32  ggcAdvCurveContrastSmoothRate;     //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32  ggcAdvCurveDehazeStrLight;         //  defaultValue="0" numberType="uint" min="0" max="9192" edit="true"
    u32  ggcAdvCurveDehazeStrDark;          //  defaultValue="0" numberType="uint" min="0" max="9192" edit="true"
    u32  ggcAdvCurveGlobalLuminationAdj;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32 ggcAdvCurveLocalAdaptiveNode0; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode1; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode2; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode3; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode4; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode5; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode6; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"

    u32 ggcAdvCurveLocalLumAdjNode0; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode1; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode2; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode3; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode4; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode5; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode6; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"

} ggc_adv_curve_param_by_gain_t;

typedef struct
{
    u32  ggcBaseCurve[129];     // type="curve" defaultValue=[129] numberType="int" min="0" max="4095" edit="true"
} ggc_base_curve_by_lux_t;

typedef struct
{
    u32  ggcBaseCurve[129];     // type="curve" defaultValue=[129] numberType="int" min="0" max="4095" edit="true"
} ggc_base_curve_by_gain_t;

typedef struct{
    u32  ggcBaseCurve[129];                 // type="curve" defaultValue=[129] numberType="int" min="0" max="4095" edit="true"

    u32   ggcAdvCurveContrastManualStr;      //  defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveContrastAutoMode;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  ggcAdvCurveContrastAutoStr;        //  defaultValue="0" numberType="uint" min="0" max="2000" edit="true"
    u32  ggcAdvCurveContrastSmoothRate;     //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32  ggcAdvCurveDehazeStrLight;         //  defaultValue="0" numberType="uint" min="0" max="8192" edit="true"
    u32  ggcAdvCurveDehazeStrDark;          //  defaultValue="0" numberType="uint" min="0" max="8192" edit="true"
    u32  ggcAdvCurveGlobalLuminationAdj;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32 ggcAdvCurveLocalAdaptiveNode0; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode1; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode2; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode3; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode4; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode5; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalAdaptiveNode6; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"

    u32 ggcAdvCurveLocalLumAdjNode0; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode1; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode2; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode3; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode4; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode5; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"
    u32 ggcAdvCurveLocalLumAdjNode6; // defaultValue="0" numberType="uint" min="0" max="100" edit="true"

} tune_ggc_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(ggc_base_curve_by_lux_t, ggcBaseCurveLuxInterpLut);
    DYNAMIC_TABLE(ggc_base_curve_by_gain_t, ggcBaseCurveGainInterpLut);
    DYNAMIC_TABLE(ggc_adv_curve_param_by_lux_t, ggcAdvCurveLuxInterpParam);
    DYNAMIC_TABLE(ggc_adv_curve_param_by_gain_t, ggcAdvCurveGainInterpParam);
} tune_ggc_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL ggcBypass;                   //  defaultValue="false" edit="true"
    BOOL ggcTuneEnable;               //  defaultValue="false" edit="true"
    u8   ggcContrastEnhanceMode;      //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u8   ggcBaseCurveConvergeSpeed;   //  defaultValue="0" numberType="uint" min="10" max="100" edit="true"
    op_type_e opBaseCurveType;        // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    op_type_e opAdvCurveType;         // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    u32 ggcBaseCurve[129];            // type="curve" defaultValue=[129] numberType="int" min="0" max="4095" edit="false"
    // u32 ggcAdvCurve[129];             /// read only

    tune_ggc_manual_param_t manualParam;
    tune_ggc_auto_param_t autoParam;
} tune_ggc_param_t;

#endif

#endif
