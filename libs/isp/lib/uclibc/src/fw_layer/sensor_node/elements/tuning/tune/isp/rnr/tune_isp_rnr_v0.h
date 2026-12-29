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

#ifndef __TUNE_ISP_RNR_V0_H__
#define __TUNE_ISP_RNR_V0_H__

#if (defined(HW_BUILD_FOR_I5) ||  defined(HW_BUILD_FOR_I5_R1P0)  || defined(HW_BUILD_FOR_I3) || defined(HW_BUILD_FOR_CUST0))

#include "tune_utils.h"

/***************************************************
*                      RNR                          *
 ***************************************************/
///RNR region params auto by Gain
typedef struct
{
    u32  rnr_g_dns_str;          // defaultValue="0" numberType="uint" min="0" max="63" edit="true"
    u32  rnr_rb_dns_str;         // defaultValue="0" numberType="uint" min="0" max="63" edit="true"   
    u32  rnr_ns_thr;             // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  rnr_ns_lvl;             // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  rnr_ns_slp;             // defaultValue="0" numberType="uint" min="0" max="31" edit="true"
    u32  rnr_edge_th_en;         // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  rnr_max_edge_thr;       // defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
} rnr_core_param_by_gain_t;

typedef struct{
    u32  rnr_g_dns_str;          // defaultValue="0" numberType="uint" min="0" max="63" edit="true"
    u32  rnr_rb_dns_str;         // defaultValue="0" numberType="uint" min="0" max="63" edit="true"
    u32  rnr_ns_thr;             // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  rnr_ns_lvl;             // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  rnr_ns_slp;             // defaultValue="0" numberType="uint" min="0" max="31" edit="true"
    u32  rnr_edge_th_en;         // defaultValue="0" numberType="uint" min="0" max="1" edit="true" 
    u32  rnr_max_edge_thr;       // defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
} tune_rnr_manual_param_t; 

typedef struct{
    DYNAMIC_TABLE(rnr_core_param_by_gain_t, rnrGainInterpTab);
    DYNAMIC_TABLE(rnr_core_param_by_gain_t, rnrGainInterpTabHot);
} tune_rnr_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL rnrBypass;         //  defaultValue="false" edit="true"
    BOOL rnrTuneEnable;   //  defaultValue="false" edit="true"
    op_type_e opType;     // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    tune_rnr_manual_param_t manualParam;
    tune_rnr_auto_param_t autoParam;
} tune_rnr_param_t;

#endif

#endif
