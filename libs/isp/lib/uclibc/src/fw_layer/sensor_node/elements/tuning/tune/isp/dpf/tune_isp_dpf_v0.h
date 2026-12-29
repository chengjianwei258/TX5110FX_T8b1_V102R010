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

#ifndef __TUNE_ISP_DPF_V0_H__
#define __TUNE_ISP_DPF_V0_H__

#include "tune_utils.h"

/***************************************************
*                      DPF                          *
 ***************************************************/
typedef struct
{
    u32 dpfByp;           // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
} dpf_switch_param_by_gain_t;

typedef struct
{
    u32 dpfSadThr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSadSlp;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue1Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue1Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue2Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue2Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHueStr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSat1Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSat1Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSatStr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma11Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma11Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma12Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma12Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma21Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma21Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma22Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma22Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLumaStr;     // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHslTh;       // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHslSlope;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfPurpleStr;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSaturStr;    // defaultValue="0" numberType="uint" min="0" max="255" edit="true"

}dpf_core_param_by_gain_t;

/// DPF Strength params auto by Gain
typedef struct
{
    u32 dpfStrLutTab[33]; // type="tableRGB" defaultValue=[33] numberType="int" min="0" max="255" edit="true"
} dpf_str_lut_by_gain_t;

typedef struct {
    u32 dpfByp;         // defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 dpfSadThr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSadSlp;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue1Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue1Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue2Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHue2Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHueStr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSat1Th;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSat1Slope;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSatStr;      // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma11Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma11Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma12Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma12Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma21Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma21Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma22Th;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLuma22Slope; // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfLumaStr;     // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHslTh;       // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfHslSlope;    // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfPurpleStr;   // defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dpfSaturStr;    // defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dpfStrLutTab[33]; //  type="tableDialog" defaultValue=[33] numberType="int" min="0" max="255" edit="true"
} tune_dpf_manual_param_t;

typedef struct
{
    DYNAMIC_TABLE(dpf_switch_param_by_gain_t, dpfGainSwitchTab);
    DYNAMIC_TABLE(dpf_core_param_by_gain_t, dpfGainInterpTab);
    DYNAMIC_TABLE(dpf_str_lut_by_gain_t, dpfStrLutTab);
} tune_dpf_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL dpfBypass;         //  defaultValue="false" edit="true"
    BOOL dpfTuneEnable;     //  defaultValue="false" edit="true"
    u32 debugMode;          // defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32 dpfOffCenMultS;     // defaultValue="0" numberType="uint" min="0" max="31" edit="true"
    u32 dpfOffCenMult;    // defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dpfCenX;          // defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    u32 dpfCenY;          // defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    op_type_e opType;     // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"

    /// dynamic parameters
    tune_dpf_manual_param_t manualParam;
    tune_dpf_auto_param_t autoParam;
} tune_dpf_param_t;

#endif
