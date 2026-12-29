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

#ifndef __TUNE_ISP_LSH_V0_H__
#define __TUNE_ISP_LSH_V0_H__

#include "tune_utils.h"

/***************************************************
*                      LSH                          *
 ***************************************************/
typedef struct
{
    u32 lshMotionR;           //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDetailType;        //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 lshEdgeNlmSlp;        //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshEdgeN2wNormR;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailNwAlpha;     //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDetailNrR;         //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshLumMid;            //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshLumEnd;            //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshLumOffset1;        //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshLumOffset2;        //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshLumY1;             //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshLumY2;             //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshLumY3;             //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshNrFreqMid;         //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshNrFreqEnd;         //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshNrFreqOffset1;     //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshNrFreqOffset2;     //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshNrFreqY1;          //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshNrFreqY2;          //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshNrFreqY3;          //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshEdgeThinMid;       //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshEdgeThinEnd;       //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshEdgeThinOffset1;   //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshEdgeThinOffset2;   //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshEdgeThinY1;        //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshEdgeThinY2;        //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshEdgeThinY3;        //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshNegStr1;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshPosStr1;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshNegMinOffset1;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshPosMaxOffset1;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshNegClipRatio1;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshPosClipRatio1;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshDetailFreqMid;     //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailFreqEnd;     //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailFreqOffset1; //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailFreqOffset2; //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailFreqY1;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailFreqY2;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailFreqY3;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumMid;      //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailLumEnd;      //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailLumOffset1;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailLumOffset2;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailLumY1;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumY2;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumY3;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshNegStr2;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshPosStr2;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshNegMinOffset2;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshPosMaxOffset2;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshNegClipRatio2;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshPosClipRatio2;     //  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32 lshDltiEn;            //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 lshDltiPosMid;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiPosEnd;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiPosOffset1;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiPosOffset2;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiFinalPosY1;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalPosY2;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalPosY3;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiNegMid;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiNegEnd;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiNegOffset1;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiNegOffset2;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiFinalNegY1;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalNegY2;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalNegY3;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

} lsh_core_param_by_gain_t;

typedef struct
{
    u32  lshEdgeNlmWeightTab[32]; // type="normalCurve" defaultValue=[32] numberType="uint" min="0" max="63" edit="true"
} lsh_weight_lut_param_by_gain_t;

typedef struct
{
    u32 lshDetailType;        //  defaultValue="0" numberType="uint" min="0" max="0" edit="true"
    u32 lshNegStr1;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshPosStr1;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshNegStr2;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshPosStr2;           //  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32 lshDetailFreqMid;     //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailFreqEnd;     //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailFreqOffset1; //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailFreqOffset2; //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailFreqY1;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailFreqY2;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailFreqY3;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumMid;      //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailLumEnd;      //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDetailLumOffset1;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailLumOffset2;  //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDetailLumY1;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumY2;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDetailLumY3;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 lshDltiPosMid;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiPosEnd;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiPosOffset1;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiPosOffset2;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiFinalPosY1;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalPosY2;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalPosY3;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiNegMid;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiNegEnd;        //  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32 lshDltiNegOffset1;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiNegOffset2;    //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 lshDltiFinalNegY1;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalNegY2;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 lshDltiFinalNegY3;    //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
} lsh_core_param_by_lux_t;

typedef struct{
    u32  lshMotionR           ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDetailType        ;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  lshEdgeNlmSlp        ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshEdgeN2wNormR      ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailNwAlpha     ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDetailNrR         ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshLumMid            ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshLumEnd            ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshLumOffset1        ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshLumOffset2        ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshLumY1             ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshLumY2             ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshLumY3             ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshNrFreqMid         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshNrFreqEnd         ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshNrFreqOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshNrFreqOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshNrFreqY1          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshNrFreqY2          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshNrFreqY3          ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshEdgeThinMid       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshEdgeThinEnd       ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshEdgeThinOffset1   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshEdgeThinOffset2   ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshEdgeThinY1        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshEdgeThinY2        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshEdgeThinY3        ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshNegStr1           ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  lshPosStr1           ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  lshNegMinOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshPosMaxOffset1     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshNegClipRatio1     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshPosClipRatio1     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshDetailFreqMid     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDetailFreqEnd     ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDetailFreqOffset1 ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDetailFreqOffset2 ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDetailFreqY1      ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailFreqY2      ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailFreqY3      ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailLumMid      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDetailLumEnd      ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDetailLumOffset1  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDetailLumOffset2  ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDetailLumY1       ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailLumY2       ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshDetailLumY3       ;//  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  lshNegStr2           ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  lshPosStr2           ;//  defaultValue="0" numberType="uint" min="0" max="16383" edit="true"
    u32  lshNegMinOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshPosMaxOffset2     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshNegClipRatio2     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshPosClipRatio2     ;//  defaultValue="0" numberType="uint" min="0" max="1023" edit="true"
    u32  lshDltiEn            ;//  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  lshDltiPosMid        ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDltiPosEnd        ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDltiPosOffset1    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDltiPosOffset2    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDltiFinalPosY1    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDltiFinalPosY2    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDltiFinalPosY3    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDltiNegMid        ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDltiNegEnd        ;//  defaultValue="0" numberType="uint" min="0" max="11" edit="true"
    u32  lshDltiNegOffset1    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDltiNegOffset2    ;//  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  lshDltiFinalNegY1    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDltiFinalNegY2    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  lshDltiFinalNegY3    ;//  defaultValue="0" numberType="uint" min="0" max="256" edit="true"

    u32  lshEdgeNlmWeightTab[32]; // type="normalCurve" defaultValue=[32] numberType="uint" min="0" max="63" edit="true"
} tune_lsh_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(lsh_core_param_by_gain_t, lshGainInterpTab);
    DYNAMIC_TABLE(lsh_core_param_by_gain_t, lshGainInterpTabHot);
    DYNAMIC_TABLE(lsh_weight_lut_param_by_gain_t, lshWeightLutTab);
    DYNAMIC_TABLE(lsh_core_param_by_lux_t, lshLuxInterpTab);
} tune_lsh_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL lshBypass;          //  defaultValue="false" edit="true"
    BOOL lshTuneEnable;      //  defaultValue="false" edit="true"
    BOOL lshMvOptEnable;     //  defaultValue="false" edit="true"
    op_type_e opType;        // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
   
    /// dynamic parameters
    tune_lsh_manual_param_t manualParam;
    tune_lsh_auto_param_t autoParam;
} tune_lsh_param_t;

#endif
