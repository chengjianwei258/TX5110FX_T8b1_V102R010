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

#ifndef __TUNE_ISP_NP_V0_H__
#define __TUNE_ISP_NP_V0_H__

#include "tune_utils.h"

/***************************************************
*                      NP                           *
 ***************************************************/
///NP region params auto by Gain
typedef struct
{
    u32    NPLutTab[128]; // type="curve" defaultValue=[128] numberType="int" min="0" max="255" edit="true"
} np_lut_param_by_gain_t;

typedef struct{
    u32    NPLutTab[128]; // type="curve" defaultValue=[128] numberType="int" min="0" max="255" edit="true"
} tune_np_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(np_lut_param_by_gain_t, npLutTab);
} tune_np_auto_param_t;
typedef struct
{
    /// static parameters
    BOOL npBypass;      //  defaultValue="false" edit="true"
    BOOL npTuneEnable;  //  defaultValue="false" edit="true"
    BOOL npEn;          //  defaultValue="false" edit="true"
    u32  LGain;         //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  MGain;         //  defaultValue="0" numberType="uint" min="0" max="4096" edit="true"
    u32  TransGain;     //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  FitOrder;      //  defaultValue="0" numberType="uint" min="1" max="5" edit="true"
    op_type_e opType;   // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    tune_np_manual_param_t manualParam;
    tune_np_auto_param_t autoParam;
} tune_np_param_t;

#endif
