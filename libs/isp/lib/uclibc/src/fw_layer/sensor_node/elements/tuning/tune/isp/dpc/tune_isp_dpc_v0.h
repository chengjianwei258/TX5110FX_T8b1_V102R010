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

#ifndef __TUNE_ISP_DPC_V0_H__
#define __TUNE_ISP_DPC_V0_H__

#include "tune_utils.h"

/***************************************************
*                      DPC                          *
 ***************************************************/
typedef struct
{
    /// default 0, [0:1], DPC bypass mode enable/disable
    u32  dpcByp;    // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    /// default 0, [0:1], Green equalization tuning enable/disable          
    u32  dpcGeEn;    // defaultValue="0" numberType="uint" min="0" max="1" edit="true"         
} dpc_switch_param_by_gain_t;

typedef struct
{
    /// default 0, [0:256], Alpha value from correction value to median value for defective pixel
    u32 dpcIntplAlpha;  // defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    /// default 1, [0:4095], Deviation  adjust slope
    u32 dpcDivSlp;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:4095], Deviation  adjust threshold (This will be Manual in future version)
    u32 dpcDivThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 10, [0:4095], Deviation  judgement threshold
    u32 dpcStdevMaskThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 200, [0:4095], Edge(not defective) judgement threshold
    u32 dpcDpDisThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 16, [0:4095], Current pixel ratio threshold to median value for judgement
    u32 dpcCurMedThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 100, [0:4095], Green equalization strength
    u32 dpcGeStr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:255], GE judgement mask threshold (This will be Manual in future version)
    u32 dpcGeThr;  // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    /// default 256, [0:4095], GE local deviation  sensitivity (This will be Manual in future version)
    u32 dpcGeSen;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 256, [0:4095], GE judgement mask slope (This will be Manual in future version)
    u32 dpcGeSlope;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 64, [0:4095], GE noise profile modulation gain
    u32 dpcNpGain;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:4095], GE noise profile modulation offset
    u32 dpcNpOffset;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
} dpc_core_param_by_gain_t;

typedef struct{
    /// default 0, [0:1], DPC bypass mode enable/disable
    u32 dpcByp;  // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    /// default 0, [0:1], Green equalization tuning enable/disable
    u32 dpcGeEn;  // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    /// default 0, [0:256], Alpha value from correction value to median value for defective pixel
    u32 dpcIntplAlpha;  // defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    /// default 1, [0:4095], Deviation  adjust slope
    u32 dpcDivSlp;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:4095], Deviation  adjust threshold (This will be Manual in future version)
    u32 dpcDivThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 10, [0:4095], Deviation  judgement threshold
    u32 dpcStdevMaskThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 200, [0:4095], Edge(not defective) judgement threshold
    u32 dpcDpDisThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 16, [0:4095], Current pixel ratio threshold to median value for judgement
    u32 dpcCurMedThr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 100, [0:4095], Green equalization strength
    u32 dpcGeStr;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:255], GE judgement mask threshold (This will be Manual in future version)
    u32 dpcGeThr;  // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    /// default 256, [0:4095], GE local deviation  sensitivity (This will be Manual in future version)
    u32 dpcGeSen;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 256, [0:4095], GE judgement mask slope (This will be Manual in future version)
    u32 dpcGeSlope;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 64, [0:4095], GE noise profile modulation gain
    u32 dpcNpGain;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    /// default 0, [0:4095], GE noise profile modulation offset
    u32 dpcNpOffset;  // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
} tune_dpc_manual_param_t;


typedef struct{
    DYNAMIC_TABLE(dpc_switch_param_by_gain_t, dpcGainSwitchTab);
    DYNAMIC_TABLE(dpc_core_param_by_gain_t, dpcGainInterpTab);
} tune_dpc_auto_param_t;
/// DPC tune param
typedef struct
{
    /// static parameters
    BOOL dpcBypass;         //  defaultValue="false" edit="true"
    BOOL dpcTuneEnable;     //  defaultValue="false" edit="true"
    BOOL dpcEn;             //  defaultValue="false" edit="true"
    op_type_e opType;      // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    /// dynamic parameters
    tune_dpc_manual_param_t manualParam;
    tune_dpc_auto_param_t autoParam;
} tune_dpc_param_t;

#endif
