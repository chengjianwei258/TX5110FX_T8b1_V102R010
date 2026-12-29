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

#ifndef __TUNE_ISP_SDE_V0_H__
#define __TUNE_ISP_SDE_V0_H__

#include "tune_utils.h"


/***************************************************
*                      SDE                          *
 ***************************************************/
/// SDE Params auto by lux
typedef struct
{
    u32  sdeContrastY;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeBrightness;   //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioU;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioV;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastU;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastV;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
} sde_core_param_by_lux_t;

/// SDE Params auto interpolate by gain
typedef struct
{
    u32  sdeContrastY;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeBrightness;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioU;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioV;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastU;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastV;     //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
} sde_core_param_by_gain_t;

typedef struct{
    u32  sdeContrastY;   //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeBrightness;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioU;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeSatRatioV;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastU;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  sdeContrastV;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
} tune_sde_manual_param_t; 

typedef struct{
    DYNAMIC_TABLE(sde_core_param_by_lux_t, sdeLuxInterpTab);
    DYNAMIC_TABLE(sde_core_param_by_gain_t, sdeGainSwitchTab);
    DYNAMIC_TABLE(sde_core_param_by_gain_t, sdeGainSwitchTabHot);
} tune_sde_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL sdeBypass;        //  defaultValue="false" edit="true"
    BOOL sdeTuneEnable;    //  defaultValue="false" edit="true"
    BOOL sdeNegEn;         //  defaultValue="false" edit="true"
    u16  sdeSaturation;    //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u16  sdeHue;           //  defaultValue="0" numberType="uint" min="0" max="63" edit="true"
    u16  sdeClipYLow;      //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u16  sdeClipYHigh;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    op_type_e opType;      // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    tune_sde_manual_param_t manualParam;
    tune_sde_auto_param_t autoParam;
} tune_sde_param_t;

#endif
