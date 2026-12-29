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

#ifndef __TUNE_ISP_TNR_V0_H__
#define __TUNE_ISP_TNR_V0_H__

#if (defined(HW_BUILD_FOR_I5)  || defined(HW_BUILD_FOR_I5_R1P0)  || defined(HW_BUILD_FOR_I3)   ||  defined(HW_BUILD_FOR_CUST0))

#include "tune_utils.h"

/***************************************************
*                      TNR                          *
 ***************************************************/
typedef struct
{
    u32  tnrGlobalNoiseThr      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dGradSlope       ;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  tnrNr2dYnoiseThr       ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dUVnoiseThr      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dNoiseBackRatio  ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionThr           ;//  defaultValue="0" numberType="uint" min="0" max="13" edit="true"
    u32  tnrMotionCurveMid      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  tnrMotionCurveEnd      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  tnrMotionCurveOffset1   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  tnrMotionCurveOffset2   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  tnrMotionCurveY1       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionCurveY2       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionCurveY3       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveMid        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr2dCurveEnd        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr2dCurveOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr2dCurveOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr2dCurveY1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveY2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveY3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveMid        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr3dCurveEnd        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr3dCurveOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr3dCurveOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr3dCurveY1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveY2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveY3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"

} tnr_core_param_by_gain_t;

typedef struct
{
    u32  tnrNr2dPyramidWtTable[6]; // type="tableDialog" defaultValue=[6] numberType="int" min="0" max="511" edit="true"
} tnr_2dPyramidWtTable_by_gain_t;

typedef struct
{
    u32  tnrGlobalNoiseThr      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dGradSlope       ;//  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  tnrNr2dYnoiseThr       ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dUVnoiseThr      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  tnrNr2dNoiseBackRatio  ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionThr           ;//  defaultValue="0" numberType="uint" min="0" max="13" edit="true"
    u32  tnrMotionCurveMid      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  tnrMotionCurveEnd      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  tnrMotionCurveOffset1   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  tnrMotionCurveOffset2   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  tnrMotionCurveY1       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionCurveY2       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrMotionCurveY3       ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveMid        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr2dCurveEnd        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr2dCurveOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr2dCurveOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr2dCurveY1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveY2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveY3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr2dCurveC3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveMid        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr3dCurveEnd        ;//  defaultValue="0" numberType="uint" min="0" max="9" edit="true"
    u32  tnrNr3dCurveOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr3dCurveOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  tnrNr3dCurveY1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveY2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveY3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC1         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC2         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"
    u32  tnrNr3dCurveC3         ;//  defaultValue="0" numberType="uint" min="0" max="64" edit="true"

    u32  tnrNr2dPyramidWtTable[6]  ; // type="tableDialog" defaultValue=[6] numberType="int" min="0" max="511" edit="true"
} tune_tnr_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(tnr_core_param_by_gain_t, tnrGainInterpTab);
    DYNAMIC_TABLE(tnr_core_param_by_gain_t, tnrGainInterpTabHot);
    DYNAMIC_TABLE(tnr_2dPyramidWtTable_by_gain_t, tnrNr2dPyramidWtTable);
} tune_tnr_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL tnrBypass;             //  defaultValue="false" edit="true"
    BOOL tnrTuneEnable;       //  defaultValue="false" edit="true"
    op_type_e opType;        // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    /// dynamic parameters
    tune_tnr_manual_param_t manualParam;
    tune_tnr_auto_param_t autoParam;
} tune_tnr_param_t;

#endif

#endif
