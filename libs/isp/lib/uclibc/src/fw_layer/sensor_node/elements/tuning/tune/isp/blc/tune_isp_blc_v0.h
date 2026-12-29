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

#ifndef __TUNE_ISP_BLC_V0_H__
#define __TUNE_ISP_BLC_V0_H__

#include "tune_utils.h"

/***************************************************
*                      BLC                          *
 ***************************************************/
typedef struct
{
    u32 normalBlcR;  //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcGr; //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcGb; //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcB;  //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcL;     //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcM;     //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcS;     //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcVs;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcR;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcGr;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcGb;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcB;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcR;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcGr;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcGb;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcB;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcR;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcGr;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcGb;   //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcB;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
} blc_core_param_by_gain_t;

typedef struct{
    u32 normalBlcR;  // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcGr; // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcGb; // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 normalBlcB;  // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcL;     // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcM;     // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcS;     // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 lncBlcVs;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcR;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcGr;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcGb;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolLBlcB;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcR;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcGr;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcGb;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolMBlcB;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcR;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcGr;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcGb;   // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dolSBlcB;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
} tune_blc_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(blc_core_param_by_gain_t,blcGainInterpTab);
    DYNAMIC_TABLE(blc_core_param_by_gain_t,blcGainInterpTabHot);
} tune_blc_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL blcBypass;       //  defaultValue="false" edit="true"
    BOOL blcTuneEnable;   //  defaultValue="false" edit="true"
                           /// tuning blc will override calibration blc if blcTuneEnable is TRUE
    BOOL blcEn;           //  defaultValue="false" edit="true"
    op_type_e opType;     // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    // DYNAMIC_TABLE(blc_core_param_by_gain_t, blcGainInterpTab);
    tune_blc_manual_param_t manualParam;
    tune_blc_auto_param_t autoParam;
} tune_blc_param_t;

#endif
