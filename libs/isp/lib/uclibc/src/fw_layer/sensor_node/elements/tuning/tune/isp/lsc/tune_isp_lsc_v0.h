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

#ifndef __TUNE_ISP_LSC_V0_H__
#define __TUNE_ISP_LSC_V0_H__

#include "tune_utils.h"

/***************************************************
*                        LSC                        *
 ***************************************************/
/// LSC Params
typedef struct
{
    u32       lscStrength;   // defaultValue="0" numberType="uint" min="0" max="2047" edit="true"
} lsc_core_param_by_gain_t;

typedef struct
{
    u32       lscStrength;  // defaultValue="0" numberType="uint" min="0" max="2047" edit="true"
} tune_lsc_manual_param_t;

typedef struct 
{
    DYNAMIC_TABLE(lsc_core_param_by_gain_t, lscGainInterpTab);
} tune_lsc_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL       lscBypass;       //  defaultValue="false" edit="true"
    BOOL       lscTuneEnable;   //  defaultValue="false" edit="true"
    BOOL       lscEn;           //  defaultValue="false" edit="true"
    // BOOL       lscBypass;         /// default 1, [0:1], LSC tuning enable/disable
    op_type_e  opType;    // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    tune_lsc_manual_param_t manualParam;
    tune_lsc_auto_param_t autoParam;
} tune_lsc_param_t;

#endif
