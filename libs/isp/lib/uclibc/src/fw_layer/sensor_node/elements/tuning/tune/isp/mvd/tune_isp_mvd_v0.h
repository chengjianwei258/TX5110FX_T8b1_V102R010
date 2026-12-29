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

#ifndef __TUNE_ISP_MVD_V0_H__
#define __TUNE_ISP_MVD_V0_H__

#if (defined(HW_BUILD_FOR_I5)       ||\
     defined(HW_BUILD_FOR_I5_R1P0)  ||\
     defined(HW_BUILD_FOR_I3)       ||\
     defined(HW_BUILD_FOR_CUST0))

#include "tune_utils.h"

/***************************************************
*                      MVD                          *
 ***************************************************/
typedef struct
{
    u32  mvdPipeBErode1;        //  defaultValue="0" numberType="uint" min="0" max="5" edit="true"
    u32  mvdPipeBDilate;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32  mvdPipeBErode2;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32  mvdPipeBMapRefineThr;  //  defaultValue="0" numberType="uint" min="0" max="8" edit="true"
} mvd_switch_param_by_gain_t;

typedef struct
{
    u32  mvdNpOffset;           //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdPipeaThr;           //  defaultValue="0" numberType="uint" min="0" max="25" edit="true"
    u32  mvdNPCurveSlp1;        //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true" 
    u32  mvdNPCurveSlp2;        //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  mvdNPCurveStage1;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdNPCurveStage2;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdNPCurveY1;          //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  mvdNPCurveY2;         //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"  
    u32  mvdNPCurveY3;         //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
} mvd_core_param_by_gain_t;

typedef struct{
    u32  mvdPipeBErode1;        //  defaultValue="0" numberType="uint" min="0" max="5" edit="true"
    u32  mvdPipeBDilate;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32  mvdPipeBErode2;        //  defaultValue="0" numberType="uint" min="0" max="7" edit="true"
    u32  mvdNpOffset;           //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdPipeaThr;           //  defaultValue="0" numberType="uint" min="0" max="25" edit="true"
    u32  mvdPipeBMapRefineThr;  //  defaultValue="0" numberType="uint" min="0" max="8" edit="true"
    u32  mvdNPCurveSlp1;        //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"    
    u32  mvdNPCurveSlp2;        //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  mvdNPCurveStage1;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdNPCurveStage2;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  mvdNPCurveY1;      //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  mvdNPCurveY2;      //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"  
    u32  mvdNPCurveY3;      //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
} tune_mvd_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(mvd_switch_param_by_gain_t, mvdGainSwitchTab);
    DYNAMIC_TABLE(mvd_switch_param_by_gain_t, mvdGainSwitchTabHot);
    DYNAMIC_TABLE(mvd_core_param_by_gain_t, mvdGainInterpTab);
    DYNAMIC_TABLE(mvd_core_param_by_gain_t, mvdGainInterpTabHot);
} tune_mvd_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL mvdBypass;                 //  defaultValue="false" edit="true"
    BOOL mvdTuneEnable;             //  defaultValue="false" edit="true"
    u32  mvdPipeABSadBitdepth;    //  defaultValue="0" numberType="uint" min="0" max="15" edit="true"
    u32  mvdLosstCompMode;        //  defaultValue="0" numberType="uint" min="0" max="3" edit="true"
    u32  mvdPipeABRGB2YCR;        //  defaultValue="0" numberType="uint" min="0" max="511" edit="true"
    u32  mvdPipeABRGB2YCG;        //  defaultValue="0" numberType="uint" min="0" max="511" edit="true"
    u32  mvdPipeABRGB2YCB;        //  defaultValue="0" numberType="uint" min="0" max="511" edit="true"
    op_type_e opType;      // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL" 
 
    /// dynamic parameters
    tune_mvd_manual_param_t manualParam;
    tune_mvd_auto_param_t autoParam;
} tune_mvd_param_t;

#endif

#endif
