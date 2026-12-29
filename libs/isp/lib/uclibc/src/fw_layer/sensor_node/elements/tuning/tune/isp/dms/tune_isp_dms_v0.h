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

#ifndef __TUNE_ISP_DMS_V0_H__
#define __TUNE_ISP_DMS_V0_H__

#if (defined(HW_BUILD_FOR_I5) || defined(HW_BUILD_FOR_I5_R1P0)  || defined(HW_BUILD_FOR_I3) || defined(HW_BUILD_FOR_CUST0))

#include "tune_utils.h"

/***************************************************
*                      DMS                          *
 ***************************************************/
typedef struct
{
    u32 dmsNpLutTab[128];         // type="curve" defaultValue=[128] numberType="int" min="0" max="4095" edit="true"
} dms_np_lut_by_gain_t;

typedef struct
{
    u32  dmsNpOffAbs;            //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  dmsSharpenEn;           //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  dmsHfDetailEnhEn;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32  dmsNpOff;              //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsGreySmalliasSlp;    //  defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    u32  dmsGreenUseRbThr;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsGreenUseRbSlp;      //  defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    u32  dmsDxSlp;              //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsDxThr;              //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsDxOffset;           //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsDpSlp;              //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsDpThr;              //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsDpOffset;           //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsDuSlp;              //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  dmsDuThr;              //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  dmsDuOffset;           //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32  dmsDuShSlp;            //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32  dmsDuShThresh;         //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32  dmsDuShOffset;         //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32  dmsDpxSlp;             //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsDpxThr;             //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsDpxOffset;          //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsFcSlp;              //  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32  dmsAliasThresh;        //  defaultValue="0" numberType="uint" min="0" max="511" edit="true"
    u32  dmsAliasSlope;         //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32  dmsBldaliasThr;        //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32  dmsBldaliasSlp;        //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsSatThr;             //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsSatSlp;             //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsSharpenStr;         //  defaultValue="0" numberType="uint" min="0" max="16384" edit="true"
    u32  dmsHfDetailEnhStr;     //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32  dmsFcrateStr;          //  defaultValue="0" numberType="uint" min="0" max="3" edit="true"
    u32  dmsSmallaliasDetThresh;  //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32  dmsSmallaliasDetSlp;     //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
} dms_core_param_by_gain_t;

typedef struct{
    u32 dmsNpOffAbs;            //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 dmsSharpenEn;           //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 dmsHfDetailEnhEn;       //  defaultValue="0" numberType="uint" min="0" max="1" edit="true"
    u32 dmsNpOff;               //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsGreySmalliasSlp;     //  defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    u32 dmsGreenUseRbThr;       //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsGreenUseRbSlp;       //  defaultValue="0" numberType="uint" min="0" max="8191" edit="true"
    u32 dmsDxSlp;               //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsDxThr;               //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDxOffset;            //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDpSlp;               //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsDpThr;               //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDpOffset;            //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDuSlp;               //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 dmsDuThr;               //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 dmsDuOffset;            //  defaultValue="0" numberType="uint" min="0" max="256" edit="true"
    u32 dmsDuShSlp;             //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dmsDuShThresh;          //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dmsDuShOffset;          //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dmsDpxSlp;              //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsDpxThr;              //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDpxOffset;           //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsFcSlp;               //  defaultValue="0" numberType="uint" min="0" max="512" edit="true"
    u32 dmsAliasThresh;         //  defaultValue="0" numberType="uint" min="0" max="511" edit="true"
    u32 dmsAliasSlope;          //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"
    u32 dmsBldaliasThr;         //  defaultValue="0" numberType="uint" min="0" max="1024" edit="true"
    u32 dmsBldaliasSlp;         //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsSatThr;              //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsSatSlp;              //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsSharpenStr;          //  defaultValue="0" numberType="uint" min="0" max="16384" edit="true"
    u32 dmsHfDetailEnhStr;      //  defaultValue="0" numberType="uint" min="0" max="255" edit="true"
    u32 dmsFcrateStr;           //  defaultValue="0" numberType="uint" min="0" max="3" edit="true"
    u32 dmsSmallaliasDetThresh; //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsSmallaliasDetSlp;    //  defaultValue="0" numberType="uint" min="0" max="65535" edit="true"

    u32 dmsNpLutTab[128];       // type="curve" defaultValue=[128] numberType="int" min="0" max="255" edit="true"
} tune_dms_manual_param_t;

typedef struct{
    DYNAMIC_TABLE(dms_core_param_by_gain_t, dmsGainInterpTab);
    DYNAMIC_TABLE(dms_np_lut_by_gain_t, dmsNpLutTab);
} tune_dms_auto_param_t;

typedef struct
{
    /// static parameters
    BOOL dmsBypass;         //  defaultValue="false" edit="true"
    BOOL dmsTuneEnable;    //  defaultValue="false" edit="true"
    BOOL dmsEn;           //  defaultValue="false" edit="true"
    BOOL dmsBdOption;     //  defaultValue="false" edit="true"
    op_type_e opType;    // defaultValue="OP_TYPE_AUTO" edit="true" items="OP_TYPE_AUTO;OP_TYPE_MANUAL"
    u32  dmsDebugMode;  //  defaultValue="0" numberType="uint" min="0" max="30" edit="true"
    u32 dmsDpSlpSft;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDxSlpSft;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDpxSlpSft;  //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDuSlpSft;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsFcSlpSft;   //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDuShSlpSft; //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsFcStr;      //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDthThrMin;  //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDthThrMax;  //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDthSlp;     //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"
    u32 dmsDthStr;     //  defaultValue="0" numberType="uint" min="0" max="4095" edit="true"

    
    tune_dms_manual_param_t manualParam;
    tune_dms_auto_param_t autoParam;
} tune_dms_param_t;

#endif

#endif
