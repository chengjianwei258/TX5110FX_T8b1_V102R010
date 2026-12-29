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

#ifndef __TUNE_ISP_CNR_V0_H__
#define __TUNE_ISP_CNR_V0_H__

#include "tune_utils.h"

/***************************************************
*                      CNR                          *
 ***************************************************/
typedef struct
{
    u32  cnrLumaNoiseMid     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrLumaNoiseEnd     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrRfiltSatMid      ;//  defaultValue="0" numberType="uint" min="0" max="10" edit="true"
    u32  cnrRfiltSatEnd      ;//  defaultValue="0" numberType="uint" min="0" max="10" edit="true"
    u32  cnrRfiltDiffMid     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrRfiltDiffEnd     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrUvBlendMid       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrUvBlendEnd       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrFcSupMid         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrFcSupEnd         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"

} cnr_switch_param_by_gain_t;

typedef struct
{
    u32  cnrMotionNoiseGain  ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  cnrLumaNoiseOffset  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrLumaNoiseY1      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrLumaNoiseY2      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrLumaNoiseY3      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrRfiltSatOffset   ;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32  cnrRfiltSatY1       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltSatY2       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltSatY3       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffOffset  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrRfiltDiffY1      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffY2      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffY3      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrGaussNoiseOffset ;//  defaultValue="0" numberType="uint" min="0" max="128" edit="true"
    u32  cnrGaussNoiseGain   ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  cnrUvdiffSft        ;//  defaultValue="0" numberType="uint" min="0" max="15" edit="true"
    u32  cnrUvBlendOffset    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrUvBlendY1        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrUvBlendY2        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrUvBlendY3        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupOffset      ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrFcSupY1          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupY2          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupY3          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

} cnr_core_param_by_gain_t;

typedef struct
{
    u32 cnrRadialLutTab[33];  // type="tableDialog" defaultValue=[33] numberType="uint" min="0" max="65535" edit="true"
} cnr_radial_lut_param_t;

typedef struct
{
    u32  cnrLumaNoiseMid     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrLumaNoiseEnd     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrRfiltSatMid      ;//  defaultValue="0" numberType="uint" min="0" max="10" edit="true"
    u32  cnrRfiltSatEnd      ;//  defaultValue="0" numberType="uint" min="0" max="10" edit="true"
    u32  cnrRfiltDiffMid     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrRfiltDiffEnd     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrUvBlendMid       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrUvBlendEnd       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrFcSupMid         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrFcSupEnd         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  cnrMotionNoiseGain  ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  cnrLumaNoiseOffset  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrLumaNoiseY1      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrLumaNoiseY2      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrLumaNoiseY3      ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  cnrRfiltSatOffset   ;//  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32  cnrRfiltSatY1       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltSatY2       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltSatY3       ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffOffset  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrRfiltDiffY1      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffY2      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrRfiltDiffY3      ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrGaussNoiseOffset ;//  defaultValue="0" numberType="uint" min="0" max="128" edit="true"
    u32  cnrGaussNoiseGain   ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  cnrUvdiffSft        ;//  defaultValue="0" numberType="uint" min="0" max="15" edit="true"
    u32  cnrUvBlendOffset    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrUvBlendY1        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrUvBlendY2        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrUvBlendY3        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupOffset      ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  cnrFcSupY1          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupY2          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  cnrFcSupY3          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32 cnrRadialLutTab[33];  // type="tableDialog" defaultValue=[33] numberType="uint" min="0" max="65535" edit="true"
} tune_cnr_manual_param_t;

typedef struct 
{
    DYNAMIC_TABLE(cnr_switch_param_by_gain_t, cnrGainSwitchTab);
    DYNAMIC_TABLE(cnr_core_param_by_gain_t, cnrGainInterpTab);
    DYNAMIC_TABLE(cnr_core_param_by_gain_t, cnrGainInterpTabHot);
    DYNAMIC_TABLE(cnr_radial_lut_param_t, cnrRadialLutTab);
} tune_cnr_auto_param_t;


typedef struct
{
    /// static parameters
    BOOL cnrBypass;             //  defaultValue="false" edit="true"
    BOOL cnrTuneEnable;        //  defaultValue="false" edit="true"
    BOOL dynamicType;          //  defaultValue="false" edit="true"
    op_type_e opType ;         // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    /// dynamic parameters
    tune_cnr_manual_param_t manualParam;
    tune_cnr_auto_param_t autoParam;
} tune_cnr_param_t;

#endif
