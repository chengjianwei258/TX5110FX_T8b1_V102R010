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

#ifndef __TUNE_ISP_CCM_V0_H__
#define __TUNE_ISP_CCM_V0_H__

#include "tune_utils.h"

/***************************************************
*                      CCM                          *
 ***************************************************/
typedef struct
{
    u32 ccmSaturation;      // defaultValue="0" numberType="uint" min="0" max="512" edit="true"
} ccm_core_param_by_gain_t;

typedef struct
{
    u32 ccmSaturation;      // defaultValue="0" numberType="uint" min="0" max="512" edit="true"
} ccm_core_param_by_lux_t;

typedef struct{
    u32 ccmSaturation;      // defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    s32 ccmMatrixManual[9]; // type="tableRGB" defaultValue=[9] numberType="int" min="-8191" max="16382" edit="true"
} tune_ccm_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(ccm_core_param_by_gain_t, ccmGainInterpTab);
    DYNAMIC_TABLE(ccm_core_param_by_lux_t, ccmLuxInterpTab);
    DYNAMIC_TABLE(ccm_core_param_by_gain_t, ccmGainInterpTabHot);

    
} tune_ccm_auto_param_t;
/// It's for color api configuration
typedef struct
{
    /// static parameters
    BOOL ccmBypass;           //  defaultValue="false" edit="true"
    BOOL ccmTuneEnable;       //  defaultValue="false" edit="true"
    BOOL ccmEn;               //  defaultValue="false" edit="true"
    // BOOL ccmBypass;           /// default 1, [0:1]
    op_type_e opType;         // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    u32     ccmIndex;         // defaultValue="0" numberType="uint" min="0" max="8" edit="false"
    u32     interPara;        // defaultValue="0" numberType="uint" min="0" max="256" edit="false"

    tune_ccm_manual_param_t manualParam;
    tune_ccm_auto_param_t autoParam;
} tune_ccm_param_t;

#endif
