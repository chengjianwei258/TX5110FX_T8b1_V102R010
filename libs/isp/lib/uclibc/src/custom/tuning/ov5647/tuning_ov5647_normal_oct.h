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
#ifndef __TUNING_OV5647_NORMAL_H__
#define __TUNING_OV5647_NORMAL_H__


//#define PTZ
//#define DT57
/*
*
* tuneVersion
*
*/
{
    0, 0, 0, 64704, /// major, minor, debug, check
    "os04l10_normal", /// sensor name
},
/*
*
* sw3aParams
*
*/
{
  /*
  *
  * sw3aParams0
  *
  */
  {
    /*
    *
    * sw3aAlgoVersion
    *
    */
    {
        0, 1, 0, 0, /// major, minor, debug, check
    },
    /*
    *
    * sw3aTuneVersion
    *
    */
    {
        0, 1, 0, 16212, /// major, minor, debug, check
    },
    /*
    *
    * sw3aAlgoAttr
    *
    */
    {
        "algo.sw3a.default", /// sw3aAlgoAttr.name
    },
    /*
    *
    * ae
    *
    */
    {
        0     ,  ///aeBypass
        1     ,  /// aeTuneEnable
        1     ,  /// aeEnable
        0     ,  /// aeHdrExpBaseSel
        3     ,  /// aeStatsSel
        0     ,  /// antiFlickerEnable
        50    ,  /// antiFlickerFrequency
        4096  ,  /// default 4096,[410:40960] manual,lux index compensation to reference module, value is 4096*refY/testY
        1     ,  /// exposureTableEnable
        /*
        *
        * aeRoi
        *
        */
        {
            0     ,  /// aeManualRoiEnable
            {1   , 1   , 13  , 13  },  /// roi left top width height
        },
        /*
        *
        * aeWeightTab
        *
        */
        {
            1     ,  /// aeWeightTabSel
            {
                {
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                    0   , 7   , 8   , 8   , 9   , 9   , 10  , 10  , 10  , 9   , 9   , 8   , 8   , 7   , 0   ,
                    0   , 8   , 9   , 9   , 10  , 11  , 11  , 11  , 11  , 11  , 10  , 9   , 9   , 8   , 0   ,
                    0   , 8   , 9   , 10  , 11  , 12  , 12  , 12  , 12  , 12  , 11  , 10  , 9   , 8   , 0   ,
                    0   , 9   , 10  , 11  , 12  , 13  , 13  , 13  , 13  , 13  , 12  , 11  , 10  , 9   , 0   ,
                    0   , 9   , 11  , 12  , 13  , 13  , 14  , 14  , 14  , 13  , 13  , 12  , 11  , 9   , 0   ,
                    0   , 10  , 11  , 12  , 13  , 14  , 14  , 14  , 14  , 14  , 13  , 12  , 11  , 10  , 0   ,
                    0   , 10  , 11  , 12  , 13  , 14  , 14  , 15  , 14  , 14  , 13  , 12  , 11  , 10  , 0   ,
                    0   , 10  , 11  , 12  , 13  , 14  , 14  , 14  , 14  , 14  , 13  , 12  , 11  , 10  , 0   ,
                    0   , 9   , 11  , 12  , 13  , 13  , 14  , 14  , 14  , 13  , 13  , 12  , 11  , 9   , 0   ,
                    0   , 9   , 10  , 11  , 12  , 13  , 13  , 13  , 13  , 13  , 12  , 11  , 10  , 9   , 0   ,
                    0   , 8   , 9   , 10  , 11  , 12  , 12  , 12  , 12  , 12  , 11  , 10  , 9   , 8   , 0   ,
                    0   , 8   , 9   , 9   , 10  , 11  , 11  , 11  , 11  , 11  , 10  , 9   , 9   , 8   , 0   ,
                    0   , 7   , 8   , 8   , 9   , 9   , 10  , 10  , 10  , 9   , 9   , 8   , 8   , 7   , 0   ,
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                },
                {
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                    1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   , 1   ,
                },
                {
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                    0   , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 0   ,
                    0   , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 0   ,
                    0   , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 0   ,
                    0   , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 0   ,
                    0   , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 0   ,
                    0   , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 0   ,
                    0   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 0   ,
                    0   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 0   ,
                    0   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 0   ,
                    0   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 0   ,
                    0   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 0   ,
                    0   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 0   ,
                    0   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 0   ,
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                },
                {
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                    0   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 3   , 0   ,
                    0   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 4   , 0   ,
                    0   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 5   , 0   ,
                    0   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 6   , 0   ,
                    0   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 7   , 0   ,
                    0   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 8   , 0   ,
                    0   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 9   , 0   ,
                    0   , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 10  , 0   ,
                    0   , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 0   ,
                    0   , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 12  , 0   ,
                    0   , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 0   ,
                    0   , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 14  , 0   ,
                    0   , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 0   ,
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                },
                {
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 15  , 14  , 13  , 12  , 11  , 10  , 9   , 8   , 7   , 6   , 5   , 4   , 3   , 0   ,
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                },
                {
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 3   , 4   , 5   , 6   , 7   , 8   , 9   , 10  , 11  , 12  , 13  , 14  , 15  , 0   ,
                    0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                },
            },
        },

        /*
        *
        * aeConvParam
        *
        */
        {
            6     ,  /// aeConvergeStep default 6,[3:32]
            60    ,  /// aeMaxConvSpeed default 60,[30 : 200] 100 base percent
            4     ,  /// aeStableInRange default 4,[2:255] AE convergence stability range in
            96    ,  /// aeStableOutRange default 32,[5:512] AE convergence stability range out
            960   ,  /// aeSaturationThr default 960,[0:1023] AE Saturation Threshold, use to calculation linaer Y
            2     ,  /// aeStatsYIdx default 3,[0,3] which stats Y use to judge ae stable out
            15    ,  /// aeChgFrameCnt default 15,[0, 4096] AE change time out frames
        },
        0     , ///eAECExpMode
        0     , /// highlightSupMode
        0     , ///optype
        ///manual param
        {
            //expTime
            {
                100, 100, 100, 100
            },
            //totalGain
            {
                1024, 1024, 1024, 1024
            },
        },

        ///auto param
        {
            /*
            *
            * aecLuxConvTabSBase
            *
            */
            {
                12    ,  /// validSize
                {
                    /// [0]lux index 0, 50, 100, ...
                    /// [1]aeTarget, default 250,[0:1023] Base brightness target
                    /// [2]aeHighContrTarget, default 60,[0:100] high dynamic range target
                    /// [3]aeLowLevel, default 15000,[0:100000] dark area percent 100000 is 100%
                    /// [4]aeHighLevel, default 95000,[0:100000] bright area percent 100000 is 100%
                    /// [5]aeLowContrast, default 15,[0:255] dynamic range lower bound
                    /// [6]aeHighContrast, default 25,[0:255] dynamic range upper bound
                    /// [7]aeLongTarget, default 40,[0:100] HDR Long Target for DOL2/3/4
                    /// [8]aeLmRatioMax, default 32,[1:1024] HDR Max L/M ratio
                    /// [9]aeMidTarget, default 40,[0:100] HDR Mid Target for DOL3/4
                    /// [10]aeMsRatioMax, default 32,[1:1024] HDR Max M/S ratio
                    /// [11]aeShortTarget, default 40,[0:100] HDR Short Target for DOL4
                    /// [12]aeSvsRatioMax, default 32,[1:128] HDR Max S/VS ratio
                    /// [13]aeSaturationMaxPercent, default 10240, [0:102400]AE Saturation Max Pcent use for Long base DOL, 1024 is %1
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13
                    {50    , {200  , 100   , 20000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {100   , {200  , 100  , 18000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {150   , {220  ,100   , 16000, 51000, 15   , 50   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {200   , {210  , 100   , 15000, 52000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {250   , {200  , 100   , 15000, 53500, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {300   , {200  , 100  , 10000, 55000, 15   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {350   , {180  , 100   , 10000, 57000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {400   , {170  , 100   , 20000, 50000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {450   , {160  , 100  , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {485   , {160   , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {500   , {150   , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {510   , {120   , 100  , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                },
            },

            /*
            *
            * aecLuxConvTabLBase
            *
            */
            {
                12    ,  /// validSize
                {
                    /// [0]lux index 0, 50, 100, ...
                    /// [1]aeTarget, default 250,[0:1023] Base brightness target
                    /// [2]aeHighContrTarget, default 60,[0:100] high dynamic range target
                    /// [3]aeLowLevel, default 15000,[0:100000] dark area percent 100000 is 100%
                    /// [4]aeHighLevel, default 95000,[0:100000] bright area percent 100000 is 100%
                    /// [5]aeLowContrast, default 15,[0:255] dynamic range lower bound
                    /// [6]aeHighContrast, default 25,[0:255] dynamic range upper bound
                    /// [7]aeLongTarget, default 40,[0:100] HDR Long Target for DOL2/3/4
                    /// [8]aeLmRatioMax, default 32,[1:1024] HDR Max L/M ratio
                    /// [9]aeMidTarget, default 40,[0:100] HDR Mid Target for DOL3/4
                    /// [10]aeMsRatioMax, default 32,[1:1024] HDR Max M/S ratio
                    /// [11]aeShortTarget, default 40,[0:100] HDR Short Target for DOL4
                    /// [12]aeSvsRatioMax, default 32,[1:128] HDR Max S/VS ratio
                    /// [13]aeSaturationMaxPercent, default 10240, [0:102400]AE Saturation Max Pcent use for Long base DOL, 1024 is %1
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13
                    {50    , {235  , 100   , 20000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {100   , {230  , 100  , 18000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {150   , {220  ,100   , 16000, 51000, 15   , 50   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {200   , {210  , 100   , 15000, 52000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {250   , {200  , 100   , 15000, 53500, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {300   , {200  , 100  , 10000, 55000, 15   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {350   , {180  , 100   , 10000, 57000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {400   , {170  , 100   , 20000, 50000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {450   , {160  , 100  , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {485   , {160   , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {500   , {150   , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {510   , {120   , 100  , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                },
            },
            /*
            *
            * aecLuxConvTabSBaseHlSup
            *
            */
            {
                12    ,  /// validSize
                {
                    /// [0]lux index 0, 50, 100, ...
                    /// [1]aeTarget, default 250,[0:1023] Base brightness target
                    /// [2]aeHighContrTarget, default 60,[0:100] high dynamic range target
                    /// [3]aeLowLevel, default 15000,[0:100000] dark area percent 100000 is 100%
                    /// [4]aeHighLevel, default 95000,[0:100000] bright area percent 100000 is 100%
                    /// [5]aeLowContrast, default 15,[0:255] dynamic range lower bound
                    /// [6]aeHighContrast, default 25,[0:255] dynamic range upper bound
                    /// [7]aeLongTarget, default 40,[0:100] HDR Long Target for DOL2/3/4
                    /// [8]aeLmRatioMax, default 32,[1:1024] HDR Max L/M ratio
                    /// [9]aeMidTarget, default 40,[0:100] HDR Mid Target for DOL3/4
                    /// [10]aeMsRatioMax, default 32,[1:1024] HDR Max M/S ratio
                    /// [11]aeShortTarget, default 40,[0:100] HDR Short Target for DOL4
                    /// [12]aeSvsRatioMax, default 32,[1:128] HDR Max S/VS ratio
                    /// [13]aeSaturationMaxPercent, default 10240, [0:102400]AE Saturation Max Pcent use for Long base DOL, 1024 is %1
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13
                    {50    , {235  , 100   , 20000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {100   , {230  , 100   , 18000, 60000, 15   , 60   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {150   , {210  , 100   , 16000, 51000, 15   , 50   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {200   , {185  , 100   , 15000, 52000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {250   , {135  , 100   , 15000, 53500, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {300   , {135  , 100   , 10000, 55000, 15   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {350   , {135  , 100  , 10000, 57000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {400   , {135  , 100   , 20000, 50000, 15   , 40   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {450   , {85  , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {485   , {70  , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {500   , {50   ,100  , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                    {510   , {30   , 100   , 20000, 50000, 30   , 30   , 40   , 16   , 40   , 16   , 40   , 16   , 10240}},
                },
            },

            /*
            *
            * faceAecLuxConvTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]faceAeLuxIdx
                    /// [1]faceAeStatsSel (0:RAW 1:YUV)
                    /// [2]faceAeConvergeStep (Face AE Convergance Step, 1-32)
                    /// [3]faceAeStableRange (Face Stable Range, 1-255)
                    /// [4]faceAeRawTarget (FACE_STATS_SEL = 0 use raw target, 10bit)
                    /// [5]faceAeYuvTarget (FACE_STATS_SEL = 1 use yuv Target, 10bit)
                    /// [6]faceAeScale (100 base,10 - 1000)
                    /// [7]faceAeCropTop
                    /// [8]faceAeCropBot
                    /// [9]faceAeCropLef
                    /// [10]faceAeCropRig
                    /// [11]faceAeInCntThr (face in count(1-100) greater than this value, judge as had face enter)
                    /// [12]faceAeOutCntThr (face out count(1-100) greater than this value, judge as face disappear)
                    /// [13]faceAeSmallSizeThr (face size (face_width * face_height / img_width * img_height), less than this value, judge as small face. 10000 base range:1-10000)
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13
                    {50    , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {100   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {150   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {200   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {250   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {300   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {350   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {400   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {450   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                    {500   , {1    , 10   , 2    , 188  , 600  , 100  , 2    , 1    , 1    , 1    , 4    , 8    , 1    }},
                },
            },
            /*
            *
            * aecExpKneePoint
            *
            */
            {
                3     ,  /// validSize
                {
                    /// [0]index 0,1,2,...10
                    /// [1]frameRate
                    /// [2]totalGain
                    /// [3]incrementPriority; 0: exp time 1:gain
                    /// 0     1      2      3
                    {0     , {100000, 1024 , 0    }},
                    {1     , {15   , 1024 , 1    }},
                    {2     , {15   , 1048576, 0    }},
                    //{3     , {12   , 262144, 1    }},

                },
            },
 
        },
    },
    /*
    *
    * awb
    *
    */
    {
        0     ,  ///awbBypass
        1     ,  /// awbTuneEnable
        1     ,  /// awbEnable
        6     ,  /// awbConvergeStep
        1     ,  /// awbStableRange
        1     ,  /// awbLumaWeightEnable
        256   ,    /// awbPrefGainR
        256   ,  /// awbPrefGainB
        450   ,  /// awbLowlightLuxThr
        3800  ,  /// awbLowctRgPosThr
        4     ,  /// awbDarkPixelThr
        4090  ,  /// awbSatPixelThr
        50    ,  /// awbDarkPrcThr
        25    ,  /// awbSatPrcThr
        /*
        *
        * awbRoi
        *
        */
        {
            0     ,  /// awbManualRoiEnable
            {0   , 0   , 15  , 15  },  /// roi left top width height
        },
                        /*
        *
        * faceAwbParam
        *
        */
       {
        0     ,  /// face awb enable
        1     ,  /// enable exclude face roi white point
        40    ,  /// face awb max weight
        8     ,  /// face reference target tolerance range
        120   ,  /// faceScale, [10, 1000] 100 base
        60    ,  /// face size ratio threshold low, 1024 base
        100   ,  /// face size ratio threshold high, 1024 base
        50    ,  /// distance low threshold between face XY and face target
        200   ,  /// distance high threshold between face XY and face target
        256   ,  /// face awb preference r gain
        256   ,  /// face awb preference b gain
        },

        1024,
        1,
        1024,
        1,
        
        0,       /// optype

        ///manual param
        {
            256,
            256,
            256,
        },
        ///auto param
        {
            /*
            *
            * awbLightSourceAreaScale
            *
            */
            {
                1     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] default 0 [0: 6] light source index
                    /// [3] lux index region start [1:1000]
                    /// [4] lux index region end [1:1000]
                    /// [5] lux index left and right buffer [1:256]
                    /// [6] default 256 [0: 512] light source area left scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
                    /// [7] default 256 [0: 512] light source area right scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
                    /// [8] default 256 [0: 512] light source area top scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
                    /// [9] default 256 [0: 512] light source area bottom scale 256 is 1x, 512 is up scale 2x, 0 is down scale 2x
                    /// 0     1      2      3      4      5      6      7      8      9
                    {0     , {0    , 0    , 0    , 1000 , 20   , 256  , 256  , 256  , 256  }},
                },
            },
            /*
            *
            * awbDetectZone
            *
            */
            {
                1     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] lux index region start [1:1000]
                    /// [3] lux index region end [1:1000]
                    /// [4] lux index left and right buffer [1:256]
                    /// [5] zone left [-1000:1000]
                    /// [6] zone right [-1000:1000]
                    /// [7] zone top [-1000:1000]
                    /// [8] zone bottom [-1000:1000]
                    /// 0     1      2      3      4      5      6      7      8
                    {0     , {0    , 190  , 250  , 20   , -53  , 114  , -234 , -265 }},
                },
            },
            /*
            *
            * awbMisleadColorZone
            *
            */
            {
                4     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] detect color zone index, 0:6 is H/A/TL84/CWF/D65/DF/SHADE. [0:16]
                    /// [3] lux index region start [1:1000]
                    /// [4] lux index region end [1:1000]
                    /// [5] lux index left and right buffer [1:256]
                    /// [6] detect point percent threshold [0:1024]
                    /// [7] detect white point percent buffer [0:512]
                    /// [8] zone left [-1000:1000]
                    /// [9] zone right [-1000:1000]
                    /// [10] zone top [-1000:1000]
                    /// [11] zone bottom [-1000:1000]
                    /// 0     1      2      3      4      5      6      7      8      9      10     11
                    {0     , {0    , 6    , 0    , 1000 , 10   , 40   , 50   , -78  , 52   , -225 , -248 }},
                    {1     , {0    , 2    , 0    , 1000 , 10   , 200  , 50   , -120 , -25  , -234 , -270 }},
                    {2     , {0    , 7    , 190  , 250  , 20   , 300  , 50   , -8   , 104  , -267 , -319 }},
                    {3     , {0    , 4    , 150  , 280  , 20   , 300  , 200  , 77   , 259  , -251 , -383 }},
                },
            },
            /*
            *
            * awbPrefColorZone
            *
            */
            {
                4     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] ref light source index (0:6) H/A/TL84/CWF/D65/DF/SHADE
                    /// [3] lux index low thr(0:1000)
                    /// [4] lux index high thr(0:1000)
                    /// [5] lux index interpolation left and right buf(0:255)
                    /// [6] percent of light source area width, x large than Thr then clip x,(0:256) 256 is 100%
                    /// [7] percent of light source area height, y large than Thr then clip y,(0:256) 256 is 100%
                    /// [8] X offset clip ratio (0:256) 256 is 100%
                    /// [9] X offset clip ratio (0:256) 256 is 100%
                    /// [10] shift R gain 256 base (128:512)
                    /// [11] shift B gain 256 base (128:512)
                    /// 0     1      2      3      4      5      6      7      8      9      10     11
                // {0     , {1    , 0    , 240  , 400  , 10   , 96   , 128  , 128  , 128  , 256  , 276  }},
                // {1     , {1    , 1    , 240  , 400  , 10   , 96   , 128  , 128  , 128  , 256  , 236  }},
                    {0     , {0   , 0    , 120  , 420  , 10   , 96   , 128  , 128  , 128  , 256  , 265  }},
                    {1     , {0   , 1    , 120  , 420  , 10   , 96   , 128  , 128  , 128  , 256  , 262  }},
                    {2     , {1   , 2    , 120  , 420  , 10   , 96   , 128  , 128  , 128  , 252  , 265  }},
                    {3     , {0   , 4    , 120  , 420  , 10   , 96   , 128  , 128  , 128  , 252  , 265  }},
                },
            },
            /*
            *
            * awbLightsourceProb
            *
            */
            {
                5    ,  /// validSize
                {
                    /// [0] lux index
                    /// [1] H prob[0:256]
                    /// [2] A prob[0:256]
                    /// [3] TL84 prob[0:256]
                    /// [4] CWF prob[0:256]
                    /// [5] D65 prob[0:256]
                    /// [6] DF prob[0:256]
                    /// [7] Shade prob[0:256]
                    /// 0     1      2      3      4      5      6      7
                    {50    , {16   , 16   , 256  , 128  , 256  , 128  , 128  }},
                    {150   , {32   , 32   , 128  , 64   , 256  , 192  , 128  }},
                    {200   , {64   , 64   , 192  , 128  , 256  , 128  , 128  }},
                    {300   , {128  , 128  , 256  , 192  , 256  , 192  , 128  }},
                    {400   , {128  , 128  , 256  , 192  , 192  , 160  , 128  }},

                },
            },
            /*
            *
            * awbStatisticsShift
            *
            */
            {
                7     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10, 0-6 must set as H/A/TL84/CWF/D65/DF/SHADE
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] light source index [0:6]
                    /// [3] lux index region start [1:1000]
                    /// [4] lux index region end [1:1000]
                    /// [5] lux index left and right buffer [1:256]
                    /// [6] default 0[0: 256] limitY threshold Prc
                    /// [7] default 0[0: 256] weight reduce percent 256 is 100%
                    /// 0     1      2      3      4      5      6      7
                    {0     , {0    , 0    , 0    , 1000 , 10   , 32   , 256  }},
                    {1     , {0    , 1    , 0    , 1000 , 10   , 32   , 256  }},
                    {2     , {0    , 2    , 0    , 1000 , 10   , 32   , 256  }},
                    {3     , {0    , 3    , 0    , 1000 , 10   , 96   , 256  }},
                    {4     , {0    , 4    , 0    , 1000 , 10   , 32   , 256  }},
                    {5     , {0    , 5    , 0    , 1000 , 10   , 128  , 256  }},
                    {6     , {0    , 6    , 0    , 1000 , 10   , 32   , 256  }},
                },
            },
            /*
            *
            * awbExtraColorZone
            *
            */
            {
                3     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 10
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] lux index region start [1:1000]
                    /// [3] lux index region end [1:1000]
                    /// [4] lux index left and right buffer [1:256]
                    /// [5] detect point percent threshold [0:1024]
                    /// [6] detect white point percent buffer [0:512]
                    /// [7] zone left [-1000:1000]
                    /// [8] zone right [-1000:1000]
                    /// [9] zone top [-1000:1000]
                    /// [10] zone bottom [-1000:1000]
                    /// [11] light source index [0:7] H/A/TL84/CWF/D65/DF/SHADE/NULL
                    /// [12] extra color weight[0:256]
                    /// [13] shiftRGain, default 256 [128: 512]
                    /// [14] shiftBGain, default 256 [128: 512]
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14
                    {0     , {0    , 440  , 1000 , 20   , 256  , 128  , 112  , 344  , -383 , -461 , 7    , 128  , 256  , 256  }},
                    {1     , {0    , 440  , 1000 , 20   , 256  , 128  , -23  , 194  , -186 , -232 , 7    , 128  , 256  , 256  }},
                    {2     , {0    , 120  , 200  , 20   , 250  , 50   , 97   , 149  , -319 , -352 , 3    , 256  , 256  , 256  }},
                },
            },
            /*
            *
            * awbSpecialGain
            *
            */
            {
                5     ,  /// validSize
                {
                    /// [0] lux index
                    /// [1] default 256 [256: 1024] use for H
                    /// [2] default 256 [256: 1024] use for H
                    /// [3] default 256 [256: 1024] use for A
                    /// [4] default 256 [256: 1024] use for A
                    /// [5] default 256 [256: 1024] use for TL84
                    /// [6] default 256 [256: 1024] use for TL84
                    /// [7] default 256 [256: 1024] use for CWF
                    /// [8] default 256 [256: 1024] use for CWF
                    /// [9] default 256 [256: 1024] use for D65
                    /// [10] default 256 [256: 1024] use for D65
                    /// [11] default 256 [256: 1024] use for DF
                    /// [12] default 256 [256: 1024] use for DF
                    /// [13] default 256 [256: 1024] use for Shade
                    /// [14] default 256 [256: 1024] use for Shade
                    /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14

                /*
                    {100   , {361  , 632  , 361  , 632  , 400  , 553  , 452  , 460  , 432  , 501  , 520  , 453  , 432  , 501  }},
                    {150   , {361  , 632  , 361  , 632  , 432  , 500  , 452  , 480  , 432  , 501  , 520  , 453  , 432  , 501  }},
                    {250   , {361  , 632  , 361  , 632  , 432  , 530  , 432  , 520  , 432  , 501  , 432  , 501  , 432  , 501  }},
                */

                    {100   , {361  , 632  , 361  , 632  , 400  , 553  , 452  , 460  , 432  , 395  , 520  , 453  , 432  , 501  }},
                    {150   , {361  , 632  , 361  , 632  , 432  , 500  , 452  , 480  , 432  , 395  , 520  , 453  , 432  , 501  }},
                    {250   , {361  , 632  , 361  , 632  , 432  , 530  , 432  , 520  , 432  , 395  , 432  , 501  , 432  , 501  }},
                    {300   , {361  , 500  , 361  , 500  , 432  , 530  , 432  , 520  , 432  , 395  , 432  , 501  , 432  , 501  }},
                    {350   , {361  , 425  , 361  , 425  , 432  , 530  , 432  , 520  , 432  , 395  , 432  , 501  , 432  , 501  }},


                },
            },
            /*
            *
            * awbSpecialGainWeight
            *
            */
            {
                6     ,  /// validSize
                {
                    /// [0] lux index
                    /// [1] H weight[0:256]
                    /// [2] A weight[0:256]
                    /// [3] TL84 weight[0:256]
                    /// [4] CWF weight[0:256]
                    /// [5] D65 weight[0:256]
                    /// [6] DF weight[0:256]
                    /// [7] Shade weight[0:256]
                    /// 0     1      2      3      4      5      6      7

                    {50    , {0    , 0    , 48   , 48   , 0    , 64   , 0    }},
                    {100   , {0    , 0    , 32   , 32   , 0    , 64   , 0    }},
                    {150   , {0    , 0    , 32   , 24   , 0    , 64   , 0    }},
                    {250   , {0    , 0    , 0    , 0    , 0    , 0    , 0    }},
                    {300   , {0    , 0    , 0    , 0    , 0    , 0    , 0    }},
                    {350   , {0    , 0    , 0    , 0    , 0    , 0    , 0    }},
                },
            },
            /*
            *
            * awbLumaWeightLut
            *
            */
            {
                3     ,  /// validSize
                {
                    {
                        150   ,  /// region
                        {
                            {
                                32  , 48  , 64  , 128 , 192 , 224 , 256 , 256 , 256 , 256 , 256 , 224 , 196 , 128 , 48  , 32  ,
                            },
                        },
                    },
                    {
                        250   ,  /// region
                        {
                            {
                                32  , 128 , 196 , 256 , 256 , 256 , 256 , 256 , 256 , 256 , 224 , 192 , 128 , 64  , 48  , 32  ,
                            },
                        },
                    },
                    {
                        350   ,  /// region
                        {
                            {
                                32  , 128 , 196 , 256 , 256 , 256 , 256 , 256 , 256 , 256 , 224 , 192 , 128 , 64  , 48  , 32  ,
                            },
                        },
                    },
                },
            },
            /*
            *
            * awbNonNeutralPredict
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0] lux index
                    /// [1] neutralPointPrcThrL[0:256]
                    /// [2] neutralPointPrcThrH[0:256]
                    /// [3] defaultGainWeight[0:256]
                    /// [4] defaultGainR[256:2048]
                    /// [5] defaultGainG[256:2048]
                    /// [6] defaultGainB[256:2048]
                    /// [7] enqueNeutralPointThr[0:256]
                    /// [8] enqueCWFDFThr[0:256]
                    /// 0     1      2      3      4      5      6      7      8
                    {50    , {10   , 20   , 128  , 380  , 256  , 480  , 128  , 128  }},
                    {100   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {150   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {200   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {250   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {300   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {350   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {400   , {10   , 20   , 128  , 384  , 256  , 480  , 128  , 128  }},
                    {460   , {10   , 20   , 256  , 335  , 256  , 480  , 128  , 128  }},
                    {500   , {10   , 20   , 256  , 326  , 256  , 480  , 128  , 128  }},
                },
            },
            /*
            *
            * awbShrinkParam
            *
            */
            {
                7     ,  /// validSize
                {
                    /// [0] index 0,1,2,3 .. 6, 0-6 must set as H/A/TL84/CWF/D65/DF/SHADE
                    /// [1] default 0, [0]disable, [1]enable
                    /// [2] light source index [0:6]
                    /// [3] shrink ratio of the light source [0:128]
                    /// [4] enable left, [0]disable, [1]enable
                    /// [5] enable right, [0]disable, [1]enable
                    /// [6] enable top, [0]disable, [1]enable
                    /// [7] enable bot, [0]disable, [1]enable
                    /// [8] left object, 0,1,2,3 .. 6 for H/A/TL84/CWF/D65/DF/SHADE
                    /// [9] right object, 0,1,2,3 .. 6 for H/A/TL84/CWF/D65/DF/SHADE
                    /// [10] top object, 0,1,2,3 .. 6 for H/A/TL84/CWF/D65/DF/SHADE
                    /// [11] bot object, 0,1,2,3 .. 6 for H/A/TL84/CWF/D65/DF/SHADE
                    /// 0     1      2      3      4      5      6      7      8      9      10     11
                    {0     , {0    , 0    , 10   , 1    , 0    , 0    , 1    , 2    , 0    , 0    , 1 }},
                    {1     , {0    , 1    , 10   , 1    , 0    , 1    , 0    , 2    , 1    , 0    , 1 }},
                    {2     , {0    , 2    , 10   , 1    , 1    , 0    , 1    , 4    , 0    , 2    , 3 }},
                    {3     , {0    , 3    , 10   , 1    , 0    , 1    , 0    , 5    , 3    , 2    , 3 }},
                    {4     , {0    , 4    , 10   , 1    , 1    , 0    , 1    , 6    , 2    , 4    , 5 }},
                    {5     , {0    , 5    , 10   , 0    , 1    , 1    , 0    , 5    , 3    , 4    , 5 }},
                    {6     , {0    , 6    , 10   , 0    , 1    , 0    , 0    , 6    , 4    , 6    , 6 }},
                },
            },
        },
    },
    /*
    *
    * af
    *
    */
    {
        1     ,  /// afEnable
        0     ,  /// afSourceSelYuv
        4     ,  /// afBackjumpCompStep
        1     ,  /// afMoveSkipFrame
        /*
        *
        * afRoi
        *
        */
        {
            1     ,  /// afManualRoiEnable
            {5   , 5   , 5   , 5   },  /// roi left top width height
        },
        5     ,  /// afRoiBlockNumX
        5     ,  /// afRoiBlockNumY
        20    ,  /// afNearRange
        70    ,  /// afFarRange
        4000  ,  /// afBloomingThr
        80    ,  /// afBloomingCntThr
        1023  ,  /// afBloomingGainThr
        65536 ,  /// afLowlightGainThr
        50    ,  /// afMacroSearchEndThr
        /*
        *
        * afWeight
        *
        */
        {
            1   , 1   , 1   , 1   , 1   ,
            1   , 2   , 2   , 2   , 1   ,
            1   , 2   , 2   , 2   , 1   ,
            1   , 2   , 2   , 2   , 1   ,
            1   , 1   , 1   , 1   , 1   ,
        },
        /*
        *
        * afGammaLut
        *
        */
        {
            0   , 794 , 1135, 1386, 1591, 1768, 1925, 2068, 2199, 2321,
            2435, 2543, 2645, 2743, 2836, 2925, 3011, 3094, 3174, 3251,
            3327, 3399, 3470, 3540, 3607, 3673, 3737, 3800, 3861, 3921,
            3980, 4038, 4095,
        },
#ifndef IMX415_FOCUS_REV_MODULE
        40    ,  /// afMotorZoomInit
        /*
        *
        * afZoomFocusMappingTab
        *
        */
        {
            7     ,  /// validSize
            {
                /// [0]afZoomVal
                /// [1]afNearEndPos
                /// [2]afFarEndPos
                /// [3]afNearMarginPercent
                /// [4]afFarMarginPercent
                /// [5]afMoveStep
                /// 0     1      2      3      4      5
                {20    , {340  , 400  , 30   , 50   , 1    }},
                {30    , {280  , 380  , 30   , 50   , 1    }},
                {40    , {220  , 320  , 30   , 50   , 1    }},
                {50    , {170  , 250  , 30   , 50   , 1    }},
                {60    , {140  , 200  , 45   , 35   , 1    }},
                {70    , {120  , 160  , 45   , 35   , 1    }},
                {80    , {70   , 150  , 45   , 35   , 1    }},
            },
        },
#else
        120 , /// afMotorZoomInit
        /*
        *
        * afZoomFocusMappingTab
        *
        */
        {
            6    ,  /// validSize
            {
                /// [0]afZoomVal
                /// [1]afNearEndPos
                /// [2]afFarEndPos
                /// [3]afNearMarginPercent
                /// [4]afFarMarginPercent
                /// [5]afMoveStep
                /// 0     1      2      3      4      5
                {40     , {360,    400,     30,     50,      1}},
                {60     , {340,    380,     30,     50,      1}},
                {70     , {340,    370,     30,     50,      1}},
                {80     , {330,    350,     45,     35,      1}},
                {100    , {290,    320,     45,     35,      1}},
                {120    , {250,    280,     45,     35,      1}},
            },
        },
#endif
        /*
        *
        * afParamByLux
        *
        */
        {
            2     ,  /// validSize
            {
                /// [0]lux index
                /// [1]default 15,[0:50] Manual, If current average luma is larger than Thr*Ref_Value,  change cnt + 1
                /// [2]default 6,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change
                /// [3]default 3,[0:50] Manual, If current (average luma - previous frame average luma) is smaller then StableThr, stable cnt +1
                /// [4]default 6,[0:50] Manual, stable cnt > StableCntThr, judge as scene stable
                /// [5]default 5,[0:100] Manual, exposure thange > Thr then judge as change and trigger AF
                /// [6]default 1,[0:1] Manual, 1 - scene change reference FV change
                /// [7]default 20,[0:50] Manual, curr FV > Thr*Ref_Value then change cnt + 1
                /// [8]default 2,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change
                /// [9]default 10,[0:50] Manual, curr fv - previous frame fv < StableThr then stable cnt +1
                /// [10]default 5,[0:50] Manual, stable cnt > StableCntThr, judge as scene stable
                /// [11]default 1060,[1000:1500] Manual, fv increase ratio > xxx/1000 judge as fv inc
                /// [12]default 980,[500:1000] Manual, fv decrease ratio < xxx/1000 judge as fv dec
                /// [13]default 86,[50:100] Manual, FVIncDecPeakRatio for find the peak, 100 base
                /// [14]default 86,[50:100] Manual, FVDecDecPeakRatio for find the peak, 100 base
                /// [15]default 100,[10:1000]Manual, lowlight scene could set large ROI to do contrast af, 100 base
                /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14     15
                {300   , {15   , 6    , 3    , 6    , 5    , 1    , 20   , 2    , 10   , 5    , 1060 , 980  , 86   , 86   , 100  }},
                {400   , {30   , 6    , 3    , 6    , 5    , 1    , 20   , 2    , 10   , 5    , 1060 , 980  , 92   , 90   , 200  }},
            },
        },
        /*
        *
        * faceAfRoiParam
        *
        */
        {
            1     ,  /// validSize
            {
                /// [0] lux index
                /// [1]default 15,[0:50] Manual, If current average luma is larger than Thr*Ref_Value,  change cnt + 1
                /// [2]default 6,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change
                /// [3]default 3,[0:50] Manual, If current (average luma - previous frame average luma) is smaller then StableThr, stable cnt +1
                /// [4]default 6,[0:50] Manual, stable cnt > StableCntThr, judge as scene stable
                /// [5]default 5,[0:100] Manual, exposure thange > Thr then judge as change and trigger AF
                /// [6]default 1,[0:1] Manual, 1 - scene change reference FV change
                /// [7]default 20,[0:50] Manual, curr FV > Thr*Ref_Value then change cnt + 1
                /// [8]default 2,[0:50] Manual, change cnt > ChangeCntThr, judge as scene change
                /// 0     1      2      3      4      5      6      7      8
                {200   , {130  , 140  , 300  , 60   , 60   , 4    , 8    , 20   }},
            },
        },
    },
  },
  /*
  *
  * sw3aParams1
  *
  */
  {
    /*
    *
    * sw3aAlgoVersion
    *
    */
    {
        0, 1, 0, 0, /// major, minor, debug, check
    },
    /*
    *
    * sw3aTuneVersion
    *
    */
    {
        0, 1, 0, 16212, /// major, minor, debug, check
    },
    /*
    *
    * sw3aAlgoAttr
    *
    */
    {
        "sample1", /// sw3aAlgoAttr.name
    },

  },
  /*
  *
  * sw3aParams2
  *
  */
  {
    /*
    *
    * sw3aAlgoVersion
    *
    */
    {
        0, 1, 0, 0, /// major, minor, debug, check
    },
    /*
    *
    * sw3aTuneVersion
    *
    */
    {
        0, 1, 0, 16212, /// major, minor, debug, check
    },
    /*
    *
    * sw3aAlgoAttr
    *
    */
    {
        "sample2", /// sw3aAlgoAttr.name
    },

  },
},
/*
*
* ispParams
*
*/
{
    /*
    *
    * ispTuneVersion
    *
    */
    {
        0, 1, 0, 48436, /// major, minor, debug, check
    },
    /*
    *
    * hotmode
    *
    */
    
    {
        
        1,//hotModeenable
        /*
        *
        * hotWeightLut
        *
        */
        {
             0,   5,  10,  15,  20,  30,  40,  50,  60,  70,  75,  80,  85,  90,  95, 100,
        },
    
    
    },
    /*
    *
    * gainRange
    *
    */
    {
        65536 ,  /// maxDigitalGain
        4096  ,  /// minDigitalGain
        1024  ,  /// maxRChannelGain
        256   ,  /// minRChannelGain
        1024  ,  /// maxGChannelGain
        256   ,  /// minGChannelGain
        1792  ,  /// maxBChannelGain
        256   ,  /// minBChannelGain
    },
    /*
    *
    * blc
    *
    */
    {   
        0     ,  /// blcBypass
        1     ,  /// blcTuneEnable
        0     ,  /// blcEn
        0     ,  ///optype

        ///manual
  //Manual Param
    {
        64,   /// [1]normalBlcR
        64,   /// [2]normalBlcGr
        64,   /// [3]normalBlcGb
        64,   /// [4]normalBlcB
        65535,   /// [5]lncBlcL
        65535,   /// [6]lncBlcM
        65535,   /// [7]lncBlcS
        65535,   /// [8]lncBlcVs
        65535,   /// [9]dolLBlcR
        65535,   /// [10]dolLBlcGr
        65535,   /// [11]dolLBlcGb
        65535,   /// [12]dolLBlcB
        65535,   /// [13]dolMBlcR
        65535,   /// [14]dolMBlcGr
        65535,   /// [15]dolMBlcGb
        65535,   /// [16]dolMBlcB
        65535,   /// [17]dolSBlcR
        65535,   /// [18]dolSBlcGr
        65535,   /// [19]dolSBlcGb
        65535,   /// [20]dolSBlcB  
    },
        /*
        *
        * auto param
        *
        */

        {
        {
                11    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]normalBlcR
                    /// [2]normalBlcGr
                    /// [3]normalBlcGb
                    /// [4]normalBlcB
                    /// [5]lncBlcL
                    /// [6]lncBlcM
                    /// [7]lncBlcS
                    /// [8]lncBlcVs
                    /// [9]dolLBlcR
                    /// [10]dolLBlcGr
                    /// [11]dolLBlcGb
                    /// [12]dolLBlcB
                    /// [13]dolMBlcR
                    /// [14]dolMBlcGr
                    /// [15]dolMBlcGb
                    /// [16]dolMBlcB
                    /// [17]dolSBlcR
                    /// [18]dolSBlcGr
                    /// [19]dolSBlcGb
                    /// [20]dolSBlcB
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20
                    {1024  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50084}},
                    {2048  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {4096  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {8192  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {16384 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {32768 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {65536 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {131072, {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {200143, {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {262144, {800, 800, 800, 800, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    //{524288, {64070, 62050, 62050, 63825, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {524288, {1200, 1200, 1200, 1200, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},

                },
            },
              {          ///blc hot
                11    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]normalBlcR
                    /// [2]normalBlcGr
                    /// [3]normalBlcGb
                    /// [4]normalBlcB
                    /// [5]lncBlcL
                    /// [6]lncBlcM
                    /// [7]lncBlcS
                    /// [8]lncBlcVs
                    /// [9]dolLBlcR
                    /// [10]dolLBlcGr
                    /// [11]dolLBlcGb
                    /// [12]dolLBlcB
                    /// [13]dolMBlcR
                    /// [14]dolMBlcGr
                    /// [15]dolMBlcGb
                    /// [16]dolMBlcB
                    /// [17]dolSBlcR
                    /// [18]dolSBlcGr
                    /// [19]dolSBlcGb
                    /// [20]dolSBlcB
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20
                    {1024  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50084}},
                    {2048  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {4096  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {8192  , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {16384 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {32768 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {65536 , {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {131072, {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {200143, {64, 64, 64, 64, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {262144, {800, 800, 800, 800, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    //{524288, {64070, 62050, 62050, 63825, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},
                    {524288, {1200, 1200, 1200, 1200, 0    , 0    , 0    , 0    , 50083, 50084, 50082, 50084, 50083, 50084, 50082, 50083, 50083, 50084, 50082, 50084}},

                },
            },
        },
    },

    /*
    *
    * lsc
    *
    */
    {
        0     ,  //lscBypass
        1     ,  /// lscTuneEnable
        0     ,  ///lscEn
        0     ,  ///opType

        {
          200,  ///lscManualStrength
        },
        /*
        *
        * auto
        *
        */
        {
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]lscStrength
                    /// 0          1
                    {   1 * 1024, {422  }},
                    {   2 * 1024, {256  }},
                    {   4 * 1024, {200  }},
                    {   8 * 1024, {128  }},
                    {  16 * 1024, {64  }},
                    {  32 * 1024, {0  }},
                    {  64 * 1024, {0  }},
                    { 128 * 1024, {0  }},
                    { 256 * 1024, {0  }},
                    { 512 * 1024, {0  }},
                },
            },
        },
    },
    /*
    *
    * ltm
    *
    */
    {
        1     ,  /// ltmTuneEnable
        20    ,  /// ltmSpatialFilterTime
        /*
        *
        * ltmRatioInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]ratio
                /// [1]ltmFilterTime
                /// 0     1
                {24576 , {3    }},
                {49152 , {3    }},
                {73728 , {5    }},
                {98304 , {5    }},
                {122880, {5    }},
                {147456, {5    }},
                {172032, {5    }},
                {237568, {10   }},
                {245760, {10   }},
                {270336, {10   }},
            },
        },
        /*
        *
        * ltmGainInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]gain
                /// [1]ltmAmplifyalpha
                /// 0          1
                {   1 * 1024, {1024 }},
                {   2 * 1024, {1024 }},
                {   4 * 1024, {1024 }},
                {   8 * 1024, {1024 }},
                {  16 * 1024, {800  }},
                {  32 * 1024, {800  }},
                {  64 * 1024, {600  }},
                { 128 * 1024, {364  }},
                { 256 * 1024, {64   }},
                { 512 * 1024, {0    }},
            },
        },
        /*
        *
        * ltmLuxInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]lux
                /// [1]ltmMaxGain
                /// [2]ltmAmplifyalpha
                /// [3]ltmDarkPrc
                /// [4]ltmBrightPrc
                /// [5]ltmDarkContrastMin
                /// [6]ltmDarkContrastMax
                /// [7]ltmMinLighten
                /// [8]ltmMaxLighten
                /// [9]ltmGdgEnable
                /// [10]ltmTargetLdr
                /// [11]ltmHiTargetPrc
                /// [12]ltmDarkLevel
                /// [13]ltmDarkMinPrc
                /// [14]ltmDarkMaxPrc
                /// [15]ltmDarkGainRatio
                /// [16]ltmAmplifyalphaMax
                /// [17]ltmHistOffsetMin
                /// [18]ltmHistOffsetMax
                /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18
                {50    , {256  , 2300 , 100  , 990  , 1    , 85   , 50   , 160  , 0    , 160  , 99   , 5    , 30   , 50   , 100  , 3000 , 0    , 0    }},
                {100   , {256  , 2200 , 100  , 990  , 1    , 85   , 50   , 160  , 0    , 150  , 99   , 5    , 30   , 50   , 100  , 3000 , 0    , 0    }},
                {150   , {256  , 2000 , 100  , 990  , 1    , 85   , 50   , 160  , 0    , 140  , 99   , 5    , 30   , 50   , 100  , 3000 , 0    , 0    }},
                {200   , {228  , 2000 , 100  , 990  , 1    , 85   , 50   , 160  , 0    , 130  , 99   , 5    , 30   , 50   , 100  , 3000 , 0    , 0    }},
                {250   , {200  , 2300 , 100  , 990  , 1    , 60   , 50   , 160  , 0    , 120  , 99   , 5    , 30   , 50   , 100  , 3000 , 0    , 0    }},
                {300   , {175  , 2000 , 100  , 990  , 1    , 60   , 50   , 160  , 0    , 100  , 99   , 5    , 30   , 50   , 100  , 2300 , 0    , 0    }},
                {350   , {125  , 1600 , 100  , 990  , 1    , 60   , 50   , 150  , 0    , 90   , 99   , 5    , 30   , 50   , 100  , 2000 , 0    , 0    }},
                {400   , {100  , 1500 , 100  , 990  , 1    , 60   , 50   , 150  , 0    , 80   , 99   , 5    , 30   , 50   , 100  , 2000 , 0    , 0    }},
                {450   , {100  , 1200 , 100  , 990  , 1    , 60   , 50   , 150  , 0    , 70   , 99   , 5    , 30   , 50   , 100  , 2000 , 0    , 0    }},
                {500   , {100  , 0    , 100  , 990  , 1    , 60   , 50   , 150  , 0    , 70   , 99   , 5    , 30   , 50   , 100  , 0    , 0    , 0    }},

            },
        },
        /*
        *
        * ltmHlSupLuxInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]lux
                /// [1]ltmMaxGain
                /// [2]ltmAmplifyalpha
                /// [3]ltmDarkPrc
                /// [4]ltmBrightPrc
                /// [5]ltmDarkContrastMin
                /// [6]ltmDarkContrastMax
                /// [7]ltmMinLighten
                /// [8]ltmMaxLighten
                /// [9]ltmGdgEnable
                /// [10]ltmTargetLdr
                /// [11]ltmHiTargetPrc
                /// [12]ltmDarkLevel
                /// [13]ltmDarkMinPrc
                /// [14]ltmDarkMaxPrc
                /// [15]ltmDarkGainRatio
                /// [16]ltmAmplifyalphaMax
                /// [17]ltmHistOffsetMin
                /// [18]ltmHistOffsetMax
                /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18
                {50    , {256  , 2048 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 160  , 99   , 5    , 30   , 50   , 100  , 2048 , 0    , 0    }},
                {100   , {256  , 2048 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 150  , 99   , 5    , 30   , 50   , 100  , 2048 , 0    , 0    }},
                {150   , {256  , 3072 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 140  , 99   , 5    , 30   , 50   , 100  , 3072 , 0    , 0    }},
                {200   , {228  , 3072 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 130  , 99   , 5    , 30   , 50   , 100  , 3072 , 0    , 0    }},
                {250   , {176  , 3072 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 120  , 99   , 5    , 30   , 50   , 100  , 3072 , 0    , 0    }},
                {300   , {100  , 1750 , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 100  , 99   , 5    , 30   , 50   , 100  , 1750 , 0    , 0    }},
                {350   , {100  , 875  , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 90   , 99   , 5    , 30   , 50   , 100  , 875  , 0    , 0    }},
                {400   , {100  , 0    , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 80   , 99   , 5    , 30   , 50   , 100  , 0    , 0    , 0    }},
                {450   , {100  , 0    , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 70   , 99   , 5    , 30   , 50   , 100  , 0    , 0    , 0    }},
                {500   , {100  , 0    , 100  , 990  , 1    , 85   , 50   , 120  , 0    , 70   , 99   , 5    , 30   , 50   , 100  , 0    , 0    , 0    }},
            },
        },
        /*
        *
        * ltmCurveInterpTab
        *
        */
        {
            2     ,  /// validSize
            {
                {
                    30    ,  /// region
                    {
                        {
                            0   , 14045, 21659, 26541, 30293, 33302, 35786, 37881, 39677, 41239, 42612, 43831, 44921, 45904, 46795, 47610,
                            48356, 49045, 49683, 50276, 50830, 51350, 51839, 52301, 52739, 53156, 53553, 53933, 54298, 54650, 54989, 55319,
                            55639, 55951, 56256, 56555, 56849, 57139, 57426, 57710, 57992, 58273, 58553, 58833, 59114, 59396, 59679, 59965,
                            60253, 60544, 60839, 61138, 61441, 61749, 62062, 62380, 62704, 63035, 63372, 63716, 64067, 64425, 64792, 65167,
                            65535,
                        },
                    },
                },
                {
                    50    ,  /// region
                    {
                        {
                            0   , 24045, 30659, 34541, 37293, 38502, 39786, 40681, 41577, 42439, 43512, 44431, 45221, 46084, 46885, 47610,
                            48356, 49045, 49683, 50276, 50830, 51350, 51839, 52301, 52739, 53156, 53553, 53933, 54298, 54650, 54989, 55319,
                            55639, 55951, 56256, 56555, 56849, 57139, 57426, 57710, 57992, 58273, 58553, 58833, 59114, 59396, 59679, 59965,
                            60253, 60544, 60839, 61138, 61441, 61749, 62062, 62380, 62704, 63035, 63372, 63716, 64067, 64425, 64792, 65167,
                            65535,
                        },
                    },
                },
            },
        },
    },
    /*
    *
    * ccm
    *
    */
    {
        0     ,  ///ccmBypass
        1     ,  /// ccmTuneEnable
        1     ,  /// ccmEn
        0     ,  /// opType
        0     ,  ///ccmIndex
        0     ,  ///intePrara

        //manual params
        {

            256,   ///manual saturation
                    
            /// manual ccm matrix
            {3213,10373,8200,9215,2966,9111,8434,9843,2917},
        
        },
        /*
        *
        * ccmGainInterpTab
        *
        */
        {
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]ccmSaturation
                    /// 0          1
                    {   1 * 1024, {275  }},
                    {   2 * 1024, {270  }},
                    {   4 * 1024, {270  }},
                    {   8 * 1024, {265  }},
                    {  16 * 1024, {265  }},
                    {  32 * 1024, {265  }},
                    {  64 * 1024, {265  }},
                    { 128 * 1024, {265  }},
                    { 256 * 1024, {246  }},
                    { 512 * 1024, {180  }},
                },
            },
            /*
            *
            * ccmGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]ccmSaturation
                    /// 0          1
                    {   1 * 1024, {285  }},
                    {   2 * 1024, {285  }},
                    {   4 * 1024, {285  }},
                    {   8 * 1024, {285  }},
                    {  16 * 1024, {280  }},
                    {  32 * 1024, {280  }},
                    {  64 * 1024, {260  }},
                    { 128 * 1024, {200  }},
                    { 256 * 1024, {200  }},
                    { 512 * 1024, {180  }},
                },
            },

            /*
            *
            * ccmLuxInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]lux
                    /// [1]ccmSaturation
                    /// 0     1
                    {50    , {300  }},
                    {100   , {290  }},
                    {150   , {280  }},
                    {200   , {280  }},
                    {250   , {270  }},
                    {300   , {270  }},
                    {350   , {256  }},
                    {400   , {256  }},
                    {450   , {240 }},
                    {500   , {180  }},
                },
            },
        },
    },
  // GGC
    {
        0,   //  ggcBypass
        1,   //  ggcTuneEnable
        0,   //  ggcContrastEnhanceMode
        20,   //  ggcBaseCurveConvergeSpeed
        1,   //  opBaseCurveType
        1,   //  opAdvCurveType
        {
           0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095      },
        {
            {
               0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095
               },
            30,   //  ggcAdvCurveContrastManualStr
            1,   //  ggcAdvCurveContrastAutoMode
            250,   //  ggcAdvCurveContrastAutoStr
            220,   //  ggcAdvCurveContrastSmoothRate
            0,   //  ggcAdvCurveDehazeStrLight
            0,   //  ggcAdvCurveDehazeStrDark
            128,   //  ggcAdvCurveGlobalLuminationAdj
            50,   //  ggcAdvCurveLocalAdaptiveNode0
            50,   //  ggcAdvCurveLocalAdaptiveNode1
            50,   //  ggcAdvCurveLocalAdaptiveNode2
            50,   //  ggcAdvCurveLocalAdaptiveNode3
            50,   //  ggcAdvCurveLocalAdaptiveNode4
            50,   //  ggcAdvCurveLocalAdaptiveNode5
            50,   //  ggcAdvCurveLocalAdaptiveNode6
            0,   //  ggcAdvCurveLocalLumAdjNode0
            0,   //  ggcAdvCurveLocalLumAdjNode1
            0,   //  ggcAdvCurveLocalLumAdjNode2
            0,   //  ggcAdvCurveLocalLumAdjNode3
            0,   //  ggcAdvCurveLocalLumAdjNode4
            0,   //  ggcAdvCurveLocalLumAdjNode5
            0,   //  ggcAdvCurveLocalLumAdjNode6
        },
        {
            {
                5,   //  validSize
                {
                    {50 , {{0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095},},},
                    {100 , {{0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095},},},
                    {150 , {{0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095},},},
                    {200 , {{0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095},},},
                    {250 , {{0, 335, 651, 887, 1083, 1243, 1368, 1468, 1557, 1634, 1705, 1773, 1838, 1899, 1955, 2008, 2059, 2108, 2156, 2206, 2258, 2308, 2359, 2409, 2456, 2500, 2541, 2579, 2614, 2648, 2681, 2712, 2744, 2776, 2807, 2838, 2869, 2900, 2929, 2959, 2987, 3016, 3044, 3072, 3100, 3126, 3152, 3176, 3197, 3217, 3235, 3252, 3268, 3284, 3300, 3316, 3333, 3349, 3365, 3381, 3397, 3412, 3426, 3440, 3454, 3467, 3480, 3494, 3507, 3520, 3534, 3547, 3560, 3573, 3585, 3597, 3609, 3620, 3631, 3642, 3652, 3663, 3673, 3683, 3693, 3703, 3713, 3724, 3735, 3746, 3757, 3769, 3780, 3790, 3800, 3808, 3815, 3822, 3829, 3836, 3844, 3852, 3861, 3872, 3883, 3894, 3906, 3917, 3928, 3938, 3947, 3957, 3967, 3976, 3985, 3993, 4002, 4010, 4018, 4025, 4033, 4041, 4048, 4056, 4064, 4071, 4079, 4087, 4095},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                },
            },
            {
                5,   //  validSize
                {
                    {1024 , {{ 0, 401, 630, 781, 894, 1000, 1118, 1227, 1314, 1396, 1486, 1572, 1651, 1718, 1784, 1870, 1941, 1989, 2030, 2073, 2118, 2164, 2210, 2255, 2300, 2344, 2387, 2429, 2470, 2510, 2549, 2587, 2624, 2660, 2693, 2726, 2757, 2788, 2817, 2846, 2873, 2900, 2925, 2950, 2974, 2997, 3020, 3043, 3064, 3085, 3106, 3126, 3146, 3165, 3185, 3204, 3223, 3241, 3260, 3278, 3295, 3313, 3330, 3346, 3363, 3379, 3395, 3410, 3426, 3441, 3456, 3471, 3485, 3499, 3513, 3527, 3541, 3554, 3567, 3580, 3593, 3606, 3618, 3631, 3644, 3657, 3670, 3682, 3695, 3708, 3720, 3733, 3746, 3758, 3771, 3783, 3795, 3806, 3818, 3830, 3841, 3852, 3863, 3875, 3886, 3896, 3907, 3918, 3928, 3938, 3948, 3957, 3967, 3976, 3985, 3994, 4002, 4010, 4018, 4025, 4033, 4041, 4049, 4056, 4064, 4072, 4079, 4087, 4095},},},
                    {2048 , {{0, 401, 630, 781, 894, 1000, 1118, 1227, 1314, 1396, 1486, 1572, 1651, 1718, 1784, 1870, 1941, 1989, 2030, 2073, 2118, 2164, 2210, 2255, 2300, 2344, 2387, 2429, 2470, 2510, 2549, 2587, 2624, 2660, 2693, 2726, 2757, 2788, 2817, 2846, 2873, 2900, 2925, 2950, 2974, 2997, 3020, 3043, 3064, 3085, 3106, 3126, 3146, 3165, 3185, 3204, 3223, 3241, 3260, 3278, 3295, 3313, 3330, 3346, 3363, 3379, 3395, 3410, 3426, 3441, 3456, 3471, 3485, 3499, 3513, 3527, 3541, 3554, 3567, 3580, 3593, 3606, 3618, 3631, 3644, 3657, 3670, 3682, 3695, 3708, 3720, 3733, 3746, 3758, 3771, 3783, 3795, 3806, 3818, 3830, 3841, 3852, 3863, 3875, 3886, 3896, 3907, 3918, 3928, 3938, 3948, 3957, 3967, 3976, 3985, 3994, 4002, 4010, 4018, 4025, 4033, 4041, 4049, 4056, 4064, 4072, 4079, 4087, 4095},},},
                    {4096 , {{0, 401, 630, 781, 894, 1000, 1118, 1227, 1314, 1396, 1486, 1572, 1651, 1718, 1784, 1870, 1941, 1989, 2030, 2073, 2118, 2164, 2210, 2255, 2300, 2344, 2387, 2429, 2470, 2510, 2549, 2587, 2624, 2660, 2693, 2726, 2757, 2788, 2817, 2846, 2873, 2900, 2925, 2950, 2974, 2997, 3020, 3043, 3064, 3085, 3106, 3126, 3146, 3165, 3185, 3204, 3223, 3241, 3260, 3278, 3295, 3313, 3330, 3346, 3363, 3379, 3395, 3410, 3426, 3441, 3456, 3471, 3485, 3499, 3513, 3527, 3541, 3554, 3567, 3580, 3593, 3606, 3618, 3631, 3644, 3657, 3670, 3682, 3695, 3708, 3720, 3733, 3746, 3758, 3771, 3783, 3795, 3806, 3818, 3830, 3841, 3852, 3863, 3875, 3886, 3896, 3907, 3918, 3928, 3938, 3948, 3957, 3967, 3976, 3985, 3994, 4002, 4010, 4018, 4025, 4033, 4041, 4049, 4056, 4064, 4072, 4079, 4087, 4095},},},
                    {8192 , {{0, 401, 630, 781, 894, 1000, 1118, 1227, 1314, 1396, 1486, 1572, 1651, 1718, 1784, 1870, 1941, 1989, 2030, 2073, 2118, 2164, 2210, 2255, 2300, 2344, 2387, 2429, 2470, 2510, 2549, 2587, 2624, 2660, 2693, 2726, 2757, 2788, 2817, 2846, 2873, 2900, 2925, 2950, 2974, 2997, 3020, 3043, 3064, 3085, 3106, 3126, 3146, 3165, 3185, 3204, 3223, 3241, 3260, 3278, 3295, 3313, 3330, 3346, 3363, 3379, 3395, 3410, 3426, 3441, 3456, 3471, 3485, 3499, 3513, 3527, 3541, 3554, 3567, 3580, 3593, 3606, 3618, 3631, 3644, 3657, 3670, 3682, 3695, 3708, 3720, 3733, 3746, 3758, 3771, 3783, 3795, 3806, 3818, 3830, 3841, 3852, 3863, 3875, 3886, 3896, 3907, 3918, 3928, 3938, 3948, 3957, 3967, 3976, 3985, 3994, 4002, 4010, 4018, 4025, 4033, 4041, 4049, 4056, 4064, 4072, 4079, 4087, 4095},},},
                    {16384 , {{ 0,348,540,681,796,896,984,1064,1138,1207,1271,1332,1389,1444,1496,1546,1595,1641,1686,1730,1772,1813,1853,1892,1930,1966,2003,2038,2072,2106,2139,2172,2204,2235,2266,2296,2326,2355,2384,2413,2441,2468,2495,2522,2549,2575,2600,2626,2651,2676,2700,2725,2749,2772,2796,2819,2842,2865,2887,2909,2931,2953,2975,2996,3017,3038,3059,3080,3100,3121,3141,3161,3180,3200,3220,3239,3258,3277,3296,3315,3333,3352,3370,3388,3406,3424,3442,3460,3477,3495,3512,3529,3547,3564,3581,3597,3614,3631,3647,3664,3680,3696,3712,3728,3744,3760,3776,3792,3807,3823,3838,3854,3869,3884,3899,3914,3929,3944,3959,3974,3988,4003,4017,4032,4046,4060,4075,4089,4095},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                    {0 , {{ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},},
                },
            },
            {
                5,   //  validSize
                {
                    {50 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {100 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {150 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {200 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {250 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                },
            },
            {
                5,   //  validSize
                {
                    {1024 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {2048 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {4096 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {8192 , {30,1,50,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {16384 , {30,1,80,220,0,0,135,50,50,50,50,50,50,50,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                    {0 , {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},},
                },
            },
        },
    },
    /*
    *
    * dpc
    *
    */
    {
        //Common Param
        0     ,  /// dpcBypass
        1     ,  /// dpcTuneEnable
        0     ,  ///dpcEn
        0     ,  /// opType

        ///manual param
        {
            0     , ///dpcByp          default 0, [0:1], DPC bypass mode enable/disable
            0     , //dpcGeEn;         /// default 0, [0:1], Green equalization tuning enable/disable
            0     , //dpcIntplAlpha;   /// default 0, [0:256], Alpha value from correction value to median value for defective pixel
            0     , //dpcDivSlp;       /// default 1, [0:4095], Deviation  adjust slope
            0     , //dpcDivThr;       /// default 0, [0:4095], Deviation  adjust threshold (This will be Manual in future version)
            0     , //dpcStdevMaskThr; /// default 10, [0:4095], Deviation  judgement threshold
            0     , //dpcDpDisThr;     /// default 200, [0:4095], Edge(not defective) judgement threshold
            0     , //dpcCurMedThr;    /// default 16, [0:4095], Current pixel ratio threshold to median value for judgement
            0     , //dpcGeStr;        /// default 100, [0:4095], Green equalization strength
            0     , //dpcGeThr;        /// default 0, [0:255], GE judgement mask threshold (This will be Manual in future version)
            0     , //dpcGeSen;        /// default 256, [0:4095], GE local deviation  sensitivity (This will be Manual in future version)
            0     , //dpcGeSlope;      /// default 256, [0:4095], GE judgement mask slope (This will be Manual in future version)
            0     , //dpcNpGain;       /// default 64, [0:4095], GE noise profile modulation gain
            0     , //dpcNpOffset;     /// default 0, [0:4095], GE noise profile modulation offset
        },

        ///autoParams
        {
            /*
            *
            * dpcGainSwitchTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]dpcByp
                    /// [2]dpcGeEn
                    /// 0          1      2
                    {   1 * 1024, {0    , 0    }},
                    {   2 * 1024, {0    , 0    }},
                    {   4 * 1024, {0    , 0    }},
                    {   8 * 1024, {0    , 0    }},
                    {  16 * 1024, {0    , 0    }},
                    {  32 * 1024, {0    , 0    }},
                    {  64 * 1024, {0    , 0    }},
                    { 128 * 1024, {0    , 0    }},
                    { 256 * 1024, {0    , 0    }},
                    { 512 * 1024, {0    , 0    }},
                },
            },
            /*
            *
            * dpcGainInterpTab
            *
            */

            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]dpcIntplAlpha
                    /// [2]dpcDivSlp
                    /// [3]dpcDivThr
                    /// [4]dpcStdevMaskThr
                    /// [5]dpcDpDisThr
                    /// [6]dpcCurMedThr
                    /// [7]dpcGeStr
                    /// [8]dpcGeThr
                    /// [9]dpcGeSen
                    /// [10]dpcGeSlope
                    /// [11]dpcNpGain
                    /// [12]dpcNpOffset
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12
                    {   1 * 1024, {0    , 0    , 0    , 10   , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {   2 * 1024, {0    , 0    , 0    , 10   , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {   4 * 1024, {0    , 0    , 0    , 10   , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {   8 * 1024, {0    , 0    , 0    , 8    , 200  , 10   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {  16 * 1024, {0    , 0    , 0    , 8    , 200  , 10   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {  32 * 1024, {0    , 0    , 0    , 8    , 200  , 10   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    {  64 * 1024, {0    , 0    , 0    , 8    , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    { 128 * 1024, {0    , 1    , 0    , 8    , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    { 256 * 1024, {0    , 1    , 0    , 8    , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                    { 512 * 1024, {0    , 2    , 0    , 8    , 200  , 16   , 100  , 0    , 256  , 256  , 64   , 0    }},
                },
            },
        },

    },
   /*
    *
    * rnr
    *
    */
    {
        0     ,  /// rnrBypass
        1     ,  /// rnrTuneEnable
        0     ,  /// optype

        ///manual 
        {
            8 ,  /// rnr_g_dns_str
            8 ,  /// rnr_rb_dns_str
            18,  /// rnr_ns_thr
            18,  /// rnr_ns_lvl
            8 ,  /// rnr_ns_slp
            1 ,  /// rnr_edge_th_en  
            63,  /// rnr_max_edge_thr    
        },
        ///auto param
        {
            /*
            *
            * rnrGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]rnr_g_dns_str
                    /// [2]rnr_rb_dns_str
                    /// [3]rnr_ns_thr
                    /// [4]rnr_ns_lvl
                    /// [5]rnr_ns_slp
                    /// [6]rnr_edge_th_en  
                    /// [7]rnr_max_edge_thr             
                    /// 0          1    2   3   4   5  6  7
                    {   1 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {   2 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {   4 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {   8 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {  16 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {  32 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    {  64 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    { 128 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    { 256 * 1024, {2,   2, 18,  18, 8, 1, 63}},
                    { 512 * 1024, {4,   4, 18,  18, 8, 1, 63}},
                },
            }, 
             /*
            *
            * rnrGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]rnr_g_dns_str
                    /// [2]rnr_rb_dns_str
                    /// [3]rnr_ns_thr
                    /// [4]rnr_ns_lvl
                    /// [5]rnr_ns_slp
                    /// [6]rnr_edge_th_en  
                    /// [7]rnr_max_edge_thr             
                    /// 0          1    2   3   4   5  6  7
                    {   1 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {   2 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {   4 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {   8 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {  16 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {  32 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    {  64 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    { 128 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    { 256 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                    { 512 * 1024, {8,   8, 18,  18, 8, 1, 63}},
                },
            },                         
        },
    },
    /*
    *
    * np
    *
    */
    {  
        0     ,  ///npBypass
        1     ,  /// npTuneEnable
        0     ,  ///npEn
        128   ,  /// npLGain
        182   ,  /// npMGain
        0     ,  /// npTransGain
        4     ,  /// npFitOrder
        0     ,  ///opType

        ///manual param
        {
            {
                1,   1,   1,   1,   3,   4,   5,   6,   7,   7,   8,   9,   9,  10,  10,  10,
                11,  11,  12,  12,  12,  13,  13,  14,  14,  14,  14,  15,  15,  15,  16,  16,
                16,  17,  17,  17,  17,  18,  18,  18,  18,  19,  19,  19,  19,  20,  20,  20,
                20,  20,  21,  21,  21,  21,  22,  22,  22,  22,  22,  23,  23,  23,  23,  23,
                24,  24,  24,  24,  24,  24,  25,  25,  25,  25,  25,  26,  26,  26,  26,  26,
                26,  27,  27,  27,  27,  27,  27,  28,  28,  28,  28,  28,  28,  29,  29,  29,
                29,  29,  29,  30,  30,  30,  30,  30,  30,  30,  31,  31,  31,  31,  31,  31,
                31,  32,  32,  32,  32,  32,  32,  32,  33,  33,  33,  33,  33,  33,  33,  34,
            },
        },
        
        ///auto param
        {
            /*
            *
            * npLutTab
            *
            */
            {
                10    ,  /// validSize
                {
                    {
                        1024  ,  /// region
                        {
                            {
                                1,   1,   1,   1,   3,   4,   5,   6,   7,   7,   8,   9,   9,  10,  10,  10,
                                11,  11,  12,  12,  12,  13,  13,  14,  14,  14,  14,  15,  15,  15,  16,  16,
                                16,  17,  17,  17,  17,  18,  18,  18,  18,  19,  19,  19,  19,  20,  20,  20,
                                20,  20,  21,  21,  21,  21,  22,  22,  22,  22,  22,  23,  23,  23,  23,  23,
                                24,  24,  24,  24,  24,  24,  25,  25,  25,  25,  25,  26,  26,  26,  26,  26,
                                26,  27,  27,  27,  27,  27,  27,  28,  28,  28,  28,  28,  28,  29,  29,  29,
                                29,  29,  29,  30,  30,  30,  30,  30,  30,  30,  31,  31,  31,  31,  31,  31,
                                31,  32,  32,  32,  32,  32,  32,  32,  33,  33,  33,  33,  33,  33,  33,  34,

                            },
                        },
                    },
                    {
                        2048  ,  /// region
                        {
                            {
                                3,   5,   7,   8,   9,  10,  11,  12,  12,  13,  14,  14,  15,  16,  16,  17,
                                17,  18,  18,  19,  19,  20,  20,  20,  21,  21,  22,  22,  22,  23,  23,  24,
                                24,  24,  25,  25,  25,  26,  26,  26,  27,  27,  27,  28,  28,  28,  29,  29,
                                29,  30,  30,  30,  30,  31,  31,  31,  32,  32,  32,  32,  33,  33,  33,  34,
                                34,  34,  34,  35,  35,  35,  35,  36,  36,  36,  36,  37,  37,  37,  37,  37,
                                38,  38,  38,  38,  39,  39,  39,  39,  40,  40,  40,  40,  40,  41,  41,  41,
                                41,  41,  42,  42,  42,  42,  43,  43,  43,  43,  43,  44,  44,  44,  44,  44,
                                45,  45,  45,  45,  45,  46,  46,  46,  46,  46,  46,  47,  47,  47,  47,  47,
                            },
                        },
                    },
                    {
                        4096  ,  /// region
                        {
                            {
                                5,   8,  10,  11,  13,  14,  15,  16,  17,  18,  19,  20,  21,  21,  22,  23,
                                24,  24,  25,  26,  26,  27,  28,  28,  29,  29,  30,  30,  31,  31,  32,  33,
                                33,  34,  34,  34,  35,  35,  36,  36,  37,  37,  38,  38,  39,  39,  39,  40,
                                40,  41,  41,  41,  42,  42,  43,  43,  43,  44,  44,  45,  45,  45,  46,  46,
                                46,  47,  47,  47,  48,  48,  48,  49,  49,  49,  50,  50,  50,  51,  51,  51,
                                52,  52,  52,  53,  53,  53,  54,  54,  54,  55,  55,  55,  55,  56,  56,  56,
                                57,  57,  57,  57,  58,  58,  58,  59,  59,  59,  59,  60,  60,  60,  61,  61,
                                61,  61,  62,  62,  62,  62,  63,  63,  63,  63,  64,  64,  64,  65,  65,  65
                            },
                        },
                    },
                    {
                        8192  ,  /// region
                        {
                            {
                                9,  12,  14,  16,  18,  19,  21,  22,  23,  24,  25,  27,  28,  29,  30,  31,
                                31,  32,  33,  34,  35,  36,  36,  37,  38,  39,  39,  40,  41,  41,  42,  43,
                                43,  44,  45,  45,  46,  47,  47,  48,  48,  49,  49,  50,  51,  51,  52,  52,
                                53,  53,  54,  54,  55,  55,  56,  56,  57,  57,  58,  58,  59,  59,  60,  60,
                                61,  61,  62,  62,  62,  63,  63,  64,  64,  65,  65,  66,  66,  66,  67,  67,
                                68,  68,  68,  69,  69,  70,  70,  70,  71,  71,  72,  72,  72,  73,  73,  74,
                                74,  74,  75,  75,  75,  76,  76,  77,  77,  77,  78,  78,  78,  79,  79,  79,
                                80,  80,  80,  81,  81,  81,  82,  82,  83,  83,  83,  84,  84,  84,  85,  85,
                            },
                        },
                    },
                    {
                        16384 ,  /// region
                        {
                            {
                                12,  16,  19,  21,  23,  25,  27,  29,  31,  32,  34,  35,  37,  38,  39,  41,
                                42,  43,  44,  45,  46,  48,  49,  50,  51,  52,  53,  54,  54,  55,  56,  57,
                                58,  59,  60,  61,  61,  62,  63,  64,  65,  65,  66,  67,  68,  68,  69,  70,
                                71,  71,  72,  73,  73,  74,  75,  75,  76,  77,  77,  78,  79,  79,  80,  81,
                                81,  82,  82,  83,  84,  84,  85,  85,  86,  87,  87,  88,  88,  89,  89,  90,
                                91,  91,  92,  92,  93,  93,  94,  94,  95,  95,  96,  96,  97,  97,  98,  98,
                                99,  99, 100, 100, 101, 101, 102, 102, 103, 103, 104, 104, 105, 105, 106, 106,
                                107, 107, 108, 108, 109, 109, 110, 110, 110, 111, 111, 112, 112, 113, 113, 114,
                            },
                        },
                    },
                    {
                        32768 ,  /// region
                        {
                            {
                                13,  19,  23,  27,  30,  33,  36,  38,  41,  43,  45,  47,  49,  51,  53,  55,
                                56,  58,  59,  61,  63,  64,  65,  67,  68,  70,  71,  72,  74,  75,  76,  77,
                                78,  80,  81,  82,  83,  84,  85,  86,  87,  89,  90,  91,  92,  93,  94,  95,
                                96,  97,  98,  99,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 108, 109,
                                110, 111, 112, 113, 113, 114, 115, 116, 117, 118, 118, 119, 120, 121, 121, 122,
                                123, 124, 124, 125, 126, 127, 127, 128, 129, 130, 130, 131, 132, 132, 133, 134,
                                135, 135, 136, 137, 137, 138, 139, 139, 140, 141, 141, 142, 143, 143, 144, 145,
                                145, 146, 147, 147, 148, 148, 149, 150, 150, 151, 152, 152, 153, 153, 154, 155,
                            },
                        },
                    },
                    {
                        65536 ,  /// region
                        {
                            {
                                20,  27,  33,  37,  42,  45,  49,  52,  55,  58,  61,  64,  66,  69,  71,  73,
                                75,  78,  80,  82,  84,  86,  88,  89,  91,  93,  95,  97,  98, 100, 102, 103,
                                105, 106, 108, 109, 111, 112, 114, 115, 117, 118, 119, 121, 122, 123, 125, 126,
                                127, 129, 130, 131, 132, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 146,
                                147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161, 162, 163,
                                164, 165, 166, 167, 168, 169, 170, 171, 171, 172, 173, 174, 175, 176, 177, 178,
                                179, 180, 181, 182, 183, 184, 184, 185, 186, 187, 188, 189, 190, 191, 191, 192,
                                193, 194, 195, 196, 197, 197, 198, 199, 200, 201, 201, 202, 203, 204, 205, 206,
                            },
                        },
                    },
                    {
                        131072,  /// region
                        {
                            {
                            #if 1
                                20,  32,  45,  49,  54,  57,  61,  64,  67,  70,  73,  76,  78,  81,  83, 86,
                                88,  90,  91,  92,  93,  94,  95,  95,  96,  96,  98, 100, 101, 103, 105, 106,
                            107, 108, 109, 110, 111, 112, 114, 115, 119, 123, 128, 133, 138, 142, 145, 150,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243
                            #else
                                        22,  29,  35,  39,  44,  47,  51,  54,  57,  60,  63,  66,  68,  71,  73,  76,
                            78,  80,  82,  84,  86,  88,  90,  92,  94,  96,  98, 100, 101, 103, 105, 106,
                            107, 108, 109, 110, 111, 112, 114, 115, 119, 123, 128, 133, 138, 142, 145, 150,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243
                                        #endif
                            },
                        },
                    },
                    {
                        262144,  /// region
                        {
                            {
                            #if 0
                                20,  27,  33,  37,  42,  45,  49,  52,  55,  58,  61,  64,  66,  69,  71,  73,
                                75,  78,  80,  82,  84,  86,  88,  89,  91,  93,  95,  97,  98, 100, 102, 103,
                                105, 106, 108, 109, 111, 112, 114, 115, 117, 118, 119, 121, 122, 123, 125, 126,
                                127, 129, 130, 131, 132, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 146,
                                147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161, 162, 163,
                                164, 165, 166, 167, 168, 169, 170, 171, 171, 172, 173, 174, 175, 176, 177, 178,
                                179, 180, 181, 182, 183, 184, 184, 185, 186, 187, 188, 189, 190, 191, 191, 192,
                                193, 194, 195, 196, 197, 197, 198, 199, 200, 201, 201, 202, 203, 204, 205, 206,
                            #else

                                20,  34,  45,  49,  54,  57,  61,  64,  67,  70,  73,  76,  78,  81,  83, 86,
                                88,  90,  91,  92,  93,  94,  95,  95,  96,  96,  98, 100, 101, 103, 105, 106,
                            107, 108, 109, 110, 111, 112, 114, 115, 119, 123, 128, 133, 138, 142, 145, 150,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243
                                        #endif
                            },
                        },
                    },
                    {
                        524288,  /// region
                        {
                            {

                            #if 1
                                        22,  34,  45,  49,  54,  57,  61,  64,  67,  70,  73,  76,  78,  81,  83, 86,
                            88,  90,  91,  92,  93,  94,  95,  95,  96,  96,  98, 100, 101, 103, 105, 106,
                            107, 108, 109, 110, 111, 112, 114, 115, 119, 123, 128, 133, 138, 142, 145, 150,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243

                            #else
                            20,  27,  33,  37,  42,  45,  49,  52,  55,  58,  61,  64,  66,  69,  71,  73,
                                75,  78,  80,  82,  84,  86,  88,  89,  91,  93,  95,  97,  98, 100, 102, 103,
                                105, 106, 108, 109, 111, 112, 114, 115, 117, 118, 119, 121, 122, 123, 125, 126,
                                127, 129, 130, 131, 132, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 146,
                                147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161, 162, 163,
                                164, 165, 166, 167, 168, 169, 170, 171, 171, 172, 173, 174, 175, 176, 177, 178,
                                179, 180, 181, 182, 183, 184, 184, 185, 186, 187, 188, 189, 190, 191, 191, 192,
                                193, 194, 195, 196, 197, 197, 198, 199, 200, 201, 201, 202, 203, 204, 205, 206,
                            /*22,  29,  35,  39,  44,  47,  51,  54,  57,  60,  63,  66,  68,  71,  73,  76,
                            78,  80,  82,  84,  86,  88,  90,  92,  94,  96,  98, 100, 101, 103, 105, 106,
                            108, 110, 111, 113, 114, 116, 117, 119, 120, 122, 123, 124, 126, 127, 129, 130,
                            131, 133, 134, 135, 136, 138, 139, 140, 141, 143, 144, 145, 146, 147, 149, 150,
                            151, 152, 153, 154, 155, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167,
                            168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183,
                            184, 185, 186, 187, 188, 189, 190, 191, 192, 192, 193, 194, 195, 196, 197, 198,
                            199, 199, 200, 201, 202, 203, 204, 205, 206, 206, 207, 208, 209, 210, 211, 211,*/

                            #endif

                            /* 20,  27,  33,  37,  42,  45,  49,  52,  55,  58,  61,  64,  66,  69,  71,  73,
                                75,  78,  80,  82,  84,  86,  88,  89,  91,  93,  95,  97,  98, 100, 102, 103,
                            105, 106, 108, 109, 111, 112, 114, 115, 119, 123, 128, 133, 138, 142, 145, 150,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243*/
                            /*38,  44,  49,  53,  57,  61,  65,  68,  71,  74,  77,  80,  83,  86,  88,  91,
                                93,  96,  98, 100, 102, 105, 107, 109, 111, 113, 115, 117, 119, 121, 123, 124,
                                126, 128, 130, 131, 133, 135, 137, 138, 140, 141, 143, 145, 146, 148, 149, 151,
                                152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                                174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                                194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                                212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                                228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243*/

                            },
                        },
                    },
                },
            },
        },
    },
    /*
    *
    * dms
    *
    */
    {
        0     ,   ///dmsBypass
        1     ,  /// dmsTuneEnable
        0     ,  ///dmsEn
        1     ,  /// dmsBdOption
        0     ,  ///opType
        0     ,  //  dmsDebugMode;             /// default 0, [0:4095]
        0     ,  //  dmsDpSlpSft;             /// default 0, [0:4095]
        0     ,  //  dmsDxSlpSft;             /// default 0, [0:4095]
        0     ,  //  dmsDpxSlpSft;             /// default 0, [0:4095]
        0     ,  //  dmsDuSlpSft;             /// default 0, [0:4095]
        0     ,  //  dmsFcSlpSft;             /// default 0, [0:4095]
        0     ,  // dmsDuShSlpSft
        0     ,  //  dmsFcStr;           /// default 0, [0:4095]
        0     ,  //  dmsDthThrMin;           /// default 0, [0:4095]
        0     ,  //  dmsDthThrMax;           /// default 0, [0:4095]
        0     ,  //  dmsDthSlp;           /// default 0, [0:4095]
        0     ,  //  dmsDthStr;           /// default 0, [0:4095]
        
        ///manual param
        {
           0,  // dmsNpOffAbs;            /// default 1, [0:1], Noise profile offset mode switch (This will be Manual in future version)
           0,  // dmsSharpenEn;           /// default 1, [0:1], DMS sharpen tuning enable/disable
           0,  // dmsHfDetailEnhEn;       /// default 1, [0:1], DMS high frequency detail information enhance tuning enable/disable
           0,  // dmsNpOff;              /// default 40, [0:255], Noise profile offset value
           0,  // dmsGreySmalliasSlp;    /// default 5000, [0:8191], Grey small alias slope value
           0,  // dmsGreenUseRbThr;      /// default 253, [0:4095], Green small alias threshold value (This will be Manual in future version)
           0,  // dmsGreenUseRbSlp;      /// default 1350, [0:8191], Green small alias slope value (This will be Manual in future version)
           0,  // dmsDxSlp;              /// default 235, [0:255], Diagonal direction interpolation strength slope value
           0,  // dmsDxThr;              /// default 100, [0:4095], Diagonal direction interpolation strength threshold value
           0,  // dmsDxOffset;           /// default 2048, [0:4095], Diagonal direction interpolation strength threshold value
           0,  // dmsDpSlp;              /// default 255, [0:255], Polaris direction interpolation strength slope value
           0,  // dmsDpThr;              /// default 200, [0:4095], Polaris direction interpolation strength threshold value
           0,  // dmsDpOffset;           /// default 2048, [0:4095], Polaris direction interpolation strength threshold value
           0,  // dmsDuSlp;              /// default 64, [0:255], Directional/Undirectional blending strength slope value
           0,  // dmsDuThr;              /// default 50, [0:256], Directional/Undirectional blending strength threshold value
           0,  // dmsDuOffset;           /// default 0, [0:256], Directional/Undirectional blending strength threshold value
           0,  // dmsDuShSlp;            /// default 100, [0:65535]
           0,  // dmsDuShThresh;         /// default 100, [0:65535]
           0,  // dmsDuShOffset;          /// default 32, [0:65535]
           0,  // dmsDpxSlp;             /// default 160, [0:255], Direction interpolation blending slope value
           0,  // dmsDpxThr;             /// default 20, [0:4095], Direction interpolation blending strength threshold value
           0,  // dmsDpxOffset;          /// default 2048, [0:4095], Direction interpolation blending strength threshold value
           0,  // dmsFcSlp;              /// default 255, [0:512], False Color Removal strength
           0,  // dmsAliasThresh;        /// default 90, [0:511]
           0,  // dmsAliasSlope;         /// default 150, [0:65535]
           0,  // dmsBldaliasThr;        /// default 435, [0:1024], Alias blending strength threshold value
           0,  // dmsBldaliasSlp;        /// default 201, [0:255], Alias blending strength slope value
           0,  // dmsSatThr;             /// default 369, [0:4095], sat threshold value (This will be Manual in future version)
           0,  // dmsSatSlp;             /// default 178, [0:255], sat slope value (This will be Manual in future version)
           0,  // dmsSharpenStr;         /// default 4096, [0:16384], DMS sharpen strength
           0,  // dmsHfDetailEnhStr;     /// default 96, [0:255], DMS high frequency detail information enhance strength
           0,  // dmsFcrateStr;          /// default 0, [0:3], False Color Rate Strength selection
           0,  // dmsSmallaliasDetThresh;  /// default 253,  [0:4095]
           0,  // dmsSmallaliasDetSlp;     /// default 5000,  [0:4095]
           {   //dmsNpLutTab
                1,   1,   1,   1,   3,   4,   5,   6,   7,   7,   8,   9,   9,  10,  10,  10,
                11,  11,  12,  12,  12,  13,  13,  14,  14,  14,  14,  15,  15,  15,  16,  16,
                16,  17,  17,  17,  17,  18,  18,  18,  18,  19,  19,  19,  19,  20,  20,  20,
                20,  20,  21,  21,  21,  21,  22,  22,  22,  22,  22,  23,  23,  23,  23,  23,
                24,  24,  24,  24,  24,  24,  25,  25,  25,  25,  25,  26,  26,  26,  26,  26,
                26,  27,  27,  27,  27,  27,  27,  28,  28,  28,  28,  28,  28,  29,  29,  29,
                29,  29,  29,  30,  30,  30,  30,  30,  30,  30,  31,  31,  31,  31,  31,  31,
                31,  32,  32,  32,  32,  32,  32,  32,  33,  33,  33,  33,  33,  33,  33,  34,
            },
        },
        ///auto param
        {
            /*
            *
            * dmsGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                    // [00]gain
                    // [01]dmsNpOffAbs;            /// default 1, [0:1], Noise profile offset mode switch (This will be Manual in future version)
                    // [02]dmsSharpenEn;           /// default 1, [0:1], DMS sharpen tuning enable/disable
                    // [03]dmsHfDetailEnhEn;       /// default 1, [0:1], DMS high frequency detail information enhance tuning enable/disable
                    // [04]dmsNpOff;              /// default 40, [0:255], Noise profile offset value
                    // [05]dmsGreySmalliasSlp;    /// default 5000, [0:8191], Grey small alias slope value
                    // [06]dmsGreenUseRbThr;      /// default 253, [0:4095], Green small alias threshold value (This will be Manual in future version)
                    // [07]dmsGreenUseRbSlp;      /// default 1350, [0:8191], Green small alias slope value (This will be Manual in future version)
                    // [08]dmsDxSlp;              /// default 235, [0:255], Diagonal direction interpolation strength slope value
                    // [09]dmsDxThr;              /// default 100, [0:4095], Diagonal direction interpolation strength threshold value
                    // [10]dmsDxOffset;           /// default 2048, [0:4095], Diagonal direction interpolation strength threshold value
                    // [11]dmsDpSlp;              /// default 255, [0:255], Polaris direction interpolation strength slope value
                    // [12]dmsDpThr;              /// default 200, [0:4095], Polaris direction interpolation strength threshold value
                    // [13]dmsDpOffset;           /// default 2048, [0:4095], Polaris direction interpolation strength threshold value
                    // [14]dmsDuSlp;              /// default 64, [0:255], Directional/Undirectional blending strength slope value
                    // [15]dmsDuThr;              /// default 50, [0:256], Directional/Undirectional blending strength threshold value
                    // [16]dmsDuOffset;           /// default 0, [0:256], Directional/Undirectional blending strength threshold value
                    // [17]dmsDuShSlp;            /// default 100, [0:65535]
                    // [18]dmsDuShThresh;         /// default 100, [0:65535]
                    // [19]dmsDuShOffset;          /// default 32, [0:65535]
                    // [20]dmsDpxSlp;             /// default 160, [0:255], Direction interpolation blending slope value
                    // [21]dmsDpxThr;             /// default 20, [0:4095], Direction interpolation blending strength threshold value
                    // [22]dmsDpxOffset;          /// default 2048, [0:4095], Direction interpolation blending strength threshold value
                    // [23]dmsFcSlp;              /// default 255, [0:512], False Color Removal strength
                    // [24]dmsAliasThresh;        /// default 90, [0:511]
                    // [25]dmsAliasSlope;         /// default 150, [0:65535]
                    // [26]dmsBldaliasThr;        /// default 435, [0:1024], Alias blending strength threshold value
                    // [27]dmsBldaliasSlp;        /// default 201, [0:255], Alias blending strength slope value
                    // [28]dmsSatThr;             /// default 369, [0:4095], sat threshold value (This will be Manual in future version)
                    // [29]dmsSatSlp;             /// default 178, [0:255], sat slope value (This will be Manual in future version)
                    // [30]dmsSharpenStr;         /// default 4096, [0:16384], DMS sharpen strength
                    // [31]dmsHfDetailEnhStr;     /// default 96, [0:255], DMS high frequency detail information enhance strength
                    // [32]dmsFcrateStr;          /// default 0, [0:3], False Color Rate Strength selection
                    // [33]dmsSmallaliasDetThresh;  /// default 253,  [0:4095]
                    // [34]dmsSmallaliasDetSlp;     /// default 5000,  [0:4095]
                    /// 0          1   2    3   4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23     24     25    26     27      28     29     30    31      32  33   34
                    {   1 * 1024, {1 , 1 ,  1 , 100  , 5000 , 253  , 1350 , 210  , 50   , 2048 , 200  , 50   , 2048 , 125  , 0    ,  0 ,   60   , 50   , 0 ,   150  , 50  ,  2048 ,  260  , 90   , 150  , 435  , 201  , 369  , 178  , 3500 , 96   , 2  , 0 , 5000 }},
                    {   2 * 1024, {1 , 1 ,  1 , 90   , 5000 , 253  , 1350 , 200  , 50   , 2048 , 230  , 50   , 2048 , 112  , 0    ,  0 ,   80   , 50   , 0 ,   150  , 50  ,  2048 ,  260  , 90   , 140  , 435  , 201  , 369  , 178  , 3200 , 96   , 2  , 0 , 5000 }},
                    {   4 * 1024, {1 , 1 ,  1 , 80   , 5000 , 253  , 1350 , 200  , 50   , 2048 , 230  , 50   , 2048 , 100  , 0    ,  0 ,   65   , 50   , 0 ,   150  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 3100 , 96   , 2  , 0 , 5000 }},
                    {   8 * 1024, {1 , 1 ,  1 , 30   , 5000 , 253  , 1350 , 200  , 50   , 2048 , 230  , 50   , 2048 , 100  , 0    ,  0 ,   50   , 50   , 0 ,   150  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 3000 , 96   , 2  , 0 , 5000 }},
                    {  16 * 1024, {1 , 1 ,  1 , 30   , 5000 , 253  , 1350 , 200  , 50   , 2048 , 230  , 50   , 2048 , 100  , 0    ,  0 ,   50   , 50   , 0 ,   160  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 3500 , 64   , 2  , 0 , 5000 }},
                    {  32 * 1024, {1 , 1 ,  1 , 30   , 5000 , 253  , 1350 , 200  , 40   , 2048 , 220  , 50   , 2048 , 100  , 0    ,  0 ,   52   , 50   , 0 ,   180  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 2096 , 64   , 2  , 0 , 5000 }},
                    {  64 * 1024, {1 , 1 ,  1 , 20   , 5000 , 253  , 1350 , 200  , 25   , 2048 , 200  , 50   , 2048 , 100  , 0    ,  0 ,   52   , 50   , 0 ,   180  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 1800 , 64   , 2  , 0 , 5000 }},
                    { 128 * 1024, {1 , 1 ,  1 , 20   , 5000 , 253  , 1350 , 180  , 25   , 2048 , 200  , 50   , 2048 , 100  , 0    ,  0 ,   52   , 50   , 0 ,   180  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 800  , 32   , 2  , 0 , 5000 }},
                    { 256 * 1024, {1 , 1 ,  1 , 10   , 2400 , 253  , 1350 , 140  , 0    , 2048 , 180  , 50   , 2048 , 80   , 0    ,  0 ,   42   , 50   , 0 ,   150  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 0    , 32   , 2  , 0 , 5000 }},
                    { 512 * 1024, {1 , 1 ,  1 , 10   , 2400 , 253  , 1350 , 140  , 0    , 2048 , 180  , 50   , 2048 , 80   , 0    ,  0 ,   42   , 50   , 0 ,   130  , 50  ,  2048 ,  255  , 90   , 150  , 435  , 201  , 369  , 178  , 0    , 32   , 2  , 0 , 5000 }},
                },
            },
        

            /*
            *
            * dmsNpLutTab
            *
            */
            {
                10    ,  /// validSize
                {
                    {
                        1024  ,  /// region
                        {
                            {
                                1,   1,   1,   1,   3,   4,   5,   6,   7,   7,   8,   9,   9,  10,  10,  10,
                                11,  11,  12,  12,  12,  13,  13,  14,  14,  14,  14,  15,  15,  15,  16,  16,
                                16,  17,  17,  17,  17,  18,  18,  18,  18,  19,  19,  19,  19,  20,  20,  20,
                                20,  20,  21,  21,  21,  21,  22,  22,  22,  22,  22,  23,  23,  23,  23,  23,
                                24,  24,  24,  24,  24,  24,  25,  25,  25,  25,  25,  26,  26,  26,  26,  26,
                                26,  27,  27,  27,  27,  27,  27,  28,  28,  28,  28,  28,  28,  29,  29,  29,
                                29,  29,  29,  30,  30,  30,  30,  30,  30,  30,  31,  31,  31,  31,  31,  31,
                                31,  32,  32,  32,  32,  32,  32,  32,  33,  33,  33,  33,  33,  33,  33,  34,

                            },
                        },
                    },
                    {
                        2048  ,  /// region
                        {
                            {
                                3,   5,   7,   8,   9,  10,  11,  12,  12,  13,  14,  14,  15,  16,  16,  17,
                                17,  18,  18,  19,  19,  20,  20,  20,  21,  21,  22,  22,  22,  23,  23,  24,
                                24,  24,  25,  25,  25,  26,  26,  26,  27,  27,  27,  28,  28,  28,  29,  29,
                                29,  30,  30,  30,  30,  31,  31,  31,  32,  32,  32,  32,  33,  33,  33,  34,
                                34,  34,  34,  35,  35,  35,  35,  36,  36,  36,  36,  37,  37,  37,  37,  37,
                                38,  38,  38,  38,  39,  39,  39,  39,  40,  40,  40,  40,  40,  41,  41,  41,
                                41,  41,  42,  42,  42,  42,  43,  43,  43,  43,  43,  44,  44,  44,  44,  44,
                                45,  45,  45,  45,  45,  46,  46,  46,  46,  46,  46,  47,  47,  47,  47,  47,
                            },
                        },
                    },
                    {
                        4096  ,  /// region
                        {
                            {
                                5,   8,  10,  11,  13,  14,  15,  16,  17,  18,  19,  20,  21,  21,  22,  23,
                                24,  24,  25,  26,  26,  27,  28,  28,  29,  29,  30,  30,  31,  31,  32,  33,
                                33,  34,  34,  34,  35,  35,  36,  36,  37,  37,  38,  38,  39,  39,  39,  40,
                                40,  41,  41,  41,  42,  42,  43,  43,  43,  44,  44,  45,  45,  45,  46,  46,
                                46,  47,  47,  47,  48,  48,  48,  49,  49,  49,  50,  50,  50,  51,  51,  51,
                                52,  52,  52,  53,  53,  53,  54,  54,  54,  55,  55,  55,  55,  56,  56,  56,
                                57,  57,  57,  57,  58,  58,  58,  59,  59,  59,  59,  60,  60,  60,  61,  61,
                                61,  61,  62,  62,  62,  62,  63,  63,  63,  63,  64,  64,  64,  65,  65,  65
                            },
                        },
                    },
                    {
                        8192  ,  /// region
                        {
                            {
                                9,  12,  14,  16,  18,  19,  21,  22,  23,  24,  25,  27,  28,  29,  30,  31,
                                31,  32,  33,  34,  35,  36,  36,  37,  38,  39,  39,  40,  41,  41,  42,  43,
                                43,  44,  45,  45,  46,  47,  47,  48,  48,  49,  49,  50,  51,  51,  52,  52,
                                53,  53,  54,  54,  55,  55,  56,  56,  57,  57,  58,  58,  59,  59,  60,  60,
                                61,  61,  62,  62,  62,  63,  63,  64,  64,  65,  65,  66,  66,  66,  67,  67,
                                68,  68,  68,  69,  69,  70,  70,  70,  71,  71,  72,  72,  72,  73,  73,  74,
                                74,  74,  75,  75,  75,  76,  76,  77,  77,  77,  78,  78,  78,  79,  79,  79,
                                80,  80,  80,  81,  81,  81,  82,  82,  83,  83,  83,  84,  84,  84,  85,  85,
                            },
                        },
                    },
                    {
                        16384 ,  /// region
                        {
                            {
                                12,  16,  19,  21,  23,  25,  27,  29,  31,  32,  34,  35,  37,  38,  39,  41,
                                42,  43,  44,  45,  46,  48,  49,  50,  51,  52,  53,  54,  54,  55,  56,  57,
                                58,  59,  60,  61,  61,  62,  63,  64,  65,  65,  66,  67,  68,  68,  69,  70,
                                71,  71,  72,  73,  73,  74,  75,  75,  76,  77,  77,  78,  79,  79,  80,  81,
                                81,  82,  82,  83,  84,  84,  85,  85,  86,  87,  87,  88,  88,  89,  89,  90,
                                91,  91,  92,  92,  93,  93,  94,  94,  95,  95,  96,  96,  97,  97,  98,  98,
                                99,  99, 100, 100, 101, 101, 102, 102, 103, 103, 104, 104, 105, 105, 106, 106,
                                107, 107, 108, 108, 109, 109, 110, 110, 110, 111, 111, 112, 112, 113, 113, 114,
                            },
                        },
                    },
                    {
                        32768 ,  /// region
                        {
                            {
                                13,  19,  23,  27,  30,  33,  36,  38,  41,  43,  45,  47,  49,  51,  53,  55,
                                56,  58,  59,  61,  63,  64,  65,  67,  68,  70,  71,  72,  74,  75,  76,  77,
                                78,  80,  81,  82,  83,  84,  85,  86,  87,  89,  90,  91,  92,  93,  94,  95,
                                96,  97,  98,  99,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 108, 109,
                                110, 111, 112, 113, 113, 114, 115, 116, 117, 118, 118, 119, 120, 121, 121, 122,
                                123, 124, 124, 125, 126, 127, 127, 128, 129, 130, 130, 131, 132, 132, 133, 134,
                                135, 135, 136, 137, 137, 138, 139, 139, 140, 141, 141, 142, 143, 143, 144, 145,
                                145, 146, 147, 147, 148, 148, 149, 150, 150, 151, 152, 152, 153, 153, 154, 155,
                            },
                        },
                    },
                    {
                        65536 ,  /// region
                        {
                            {
                                15,  24,  39,  48,  57,  61,  65,  68,  71,  74,  77,  80,  83,  86,  88,  91,
                                93,  96,  98, 100, 102, 105, 107, 109, 111, 113, 115, 117, 119, 121, 123, 124,
                            126, 128, 130, 131, 133, 135, 137, 138, 140, 141, 143, 145, 146, 148, 149, 151,
                            152, 154, 155, 157, 158, 159, 161, 162, 164, 165, 166, 168, 169, 170, 172, 173,
                            174, 176, 177, 178, 179, 181, 182, 183, 184, 186, 187, 188, 189, 190, 192, 193,
                            194, 195, 196, 197, 199, 200, 201, 202, 203, 204, 205, 206, 207, 209, 210, 211,
                            212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
                            228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243
                            },
                        },
                    },
                    {
                        131072,  /// region
                        {
                            {
                                30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                                88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                                116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                                137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                                156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                                172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                                186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                                200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                            },
                        },
                    },
                    {
                        262144,  /// region
                        {
                            {
                                30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                                88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                                116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                                137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                                156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                                172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                                186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                                200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                            },
                        },
                    },
                    {
                        524288,  /// region
                        {
                            {
                                30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                                88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                                116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                                137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                                156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                                172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                                186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                                200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                            },
                        },
                    },
                },
            },
        },
    },
    /*
    *
    * dpf
    *
    */
    {
        0     ,  ///dpfBypass
        1     ,  /// dpfTuneEnable
        0     ,  ///dpfEn
        4     ,  /// dpfOffCenMultS
        45252 ,  /// dpfOffCenMult
        960   ,  /// dpfCenX
        540   ,  /// dpfCenY
        0     ,  ///opType

        ///manual param
        {
            0     , ///dpfByp
            0     , //dpfSadThr
            0     , //dpfSadSlp
            0     , //dpfHue1Th
            0     , //dpfHue1Slope
            0     , //dpfHue2Th
            0     , //dpfHue2Slope
            0     , //dpfHueStr
            0     , //dpfSat1Th
            0     , //dpfSat1Slope
            0     , //dpfSatStr
            0     , //dpfLuma11Th
            0     , //dpfLuma11Slope
            0     , //dpfLuma12Th
            0     , //dpfLuma12Slope
            0     , //dpfLuma21Th
            0     , //dpfLuma21Slope
            0     , //dpfLuma22Th
            0     , //dpfLuma22Slope
            0     , //dpfLumaStr
            0     , //dpfHslTh
            0     , //dpfHslSlope
            0     , //dpfPurpleStr
            0     , //dpfSaturStr
            {   //dpfStrLutTab
                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                255 ,
            }
        },
        ///auto param
        {
            /*
            *
            * dpfGainSwitchTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]dpfByp(not used)
                    /// 0          1
                    {   1 * 1024, {1    }},
                    {   2 * 1024, {1    }},
                    {   4 * 1024, {1    }},
                    {   8 * 1024, {1    }},
                    {  16 * 1024, {1    }},
                    {  32 * 1024, {1    }},
                    {  64 * 1024, {1    }},
                    { 128 * 1024, {1    }},
                    { 256 * 1024, {1    }},
                    { 512 * 1024, {1    }},
                },
            },
            /*
            *
            * dpfGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]dpfSadThr
                    /// [2]dpfSadSlp
                    /// [3]dpfHue1Th
                    /// [4]dpfHue1Slope
                    /// [5]dpfHue2Th
                    /// [6]dpfHue2Slope
                    /// [7]dpfHueStr
                    /// [8]dpfSat1Th
                    /// [9]dpfSat1Slope
                    /// [10]dpfSatStr
                    /// [11]dpfLuma11Th
                    /// [12]dpfLuma11Slope
                    /// [13]dpfLuma12Th
                    /// [14]dpfLuma12Slope
                    /// [15]dpfLuma21Th
                    /// [16]dpfLuma21Slope
                    /// [17]dpfLuma22Th
                    /// [18]dpfLuma22Slope
                    /// [19]dpfLumaStr
                    /// [20]dpfHslTh
                    /// [21]dpfHslSlope
                    /// [22]dpfPurpleStr
                    /// [23]dpfSaturStr
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23
                    {   1 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 164  , 123  , 512  , 128  , 4095 , 1200 , 0    , 128  , 4095 , 3900 , 0    , 512  , 0    , 2048 , 1023 , 0    }},
                    {   2 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 164  , 123  , 512  , 128  , 4095 , 1200 , 0    , 128  , 4095 , 3900 , 0    , 512  , 0    , 2048 , 1023 , 16   }},
                    {   4 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 164  , 123  , 512  , 128  , 4095 , 1200 , 0    , 128  , 4095 , 3900 , 0    , 512  , 0    , 2048 , 1023 , 16   }},
                    {   8 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 164  , 123  , 512  , 128  , 4095 , 1200 , 0    , 128  , 4095 , 3900 , 0    , 512  , 0    , 2048 , 1023 , 32   }},
                    {  16 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 512  , 32   }},
                    {  32 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 256  , 32   }},
                    {  64 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 128  , 32   }},
                    { 128 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 0    , 32   }},
                    { 256 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 0    , 64   }},
                    { 512 * 1024, {1024 , 1000 , 2050 , 1024 , 2150 , 1024 , 768  , 2000 , 123  , 512  , 128  , 4095 , 1200 , 0    , 64   , 4095 , 3900 , 0    , 512  , 0    , 2048 , 0    , 64   }},
                },
            },
            /*
            *
            * dpfStrLutTab
            *
            */
            {
                10    ,  /// validSize
                {
                    {
                        1024  ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        2048  ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        4096  ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        8192  ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        16384 ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        32768 ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        65536 ,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        131072,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        262144,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                    {
                        524288,  /// region
                        {
                            {
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 , 255 ,
                                255 ,
                            },
                        },
                    },
                },
            },
        },
    },
    /*
    *
    * csp
    *
    */
    {
        1     ,  /// cspTuneEnable
        /*
        *
        * cspGainSwitchTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]gain
                /// [1]cspChsEn
                /// 0          1
                {   1 * 1024, {0    }},
                {   2 * 1024, {0    }},
                {   4 * 1024, {0    }},
                {   8 * 1024, {0    }},
                {  16 * 1024, {0    }},
                {  32 * 1024, {0    }},
                {  64 * 1024, {0    }},
                { 128 * 1024, {0    }},
                { 256 * 1024, {0    }},
                { 512 * 1024, {0    }},
            },
        },
        /*
        *
        * cspGainInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]gain
                /// [1]cspChsHiGain0
                /// [2]cspChsHiGain1
                /// [3]cspChsHiGain2
                /// [4]cspChsHiGain3
                /// [5]cspChsLoGain0
                /// [6]cspChsLoGain1
                /// [7]cspChsLoGain2
                /// [8]cspChsLoGain3
                /// [9]cspChsMaxGain
                /// [10]cspChsWeightU0
                /// [11]cspChsWeightU1
                /// [12]cspChsWeightU2
                /// [13]cspChsWeightV0
                /// [14]cspChsWeightV1
                /// [15]cspChsWeightV2
                /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15
                {   1 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {   2 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {   4 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {   8 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {  16 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {  32 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                {  64 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                { 128 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                { 256 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
                { 512 * 1024, {1536 , 1280 , 960  , 796  , 796  , 960  , 1280 , 1536 , 1536 , 0    , 468  , 227  , 179  , 421  , 0    }},
            },
        },
    },
    /*
    *
    * mvd
    *
    */
    {
        0     ,   ///mvdBypass
        1     ,  /// mvdTuneEnable
        12    ,  /// mvdPipeABSadBitdepth
        3     ,  /// mvdLosstCompMode
        77    ,  /// mvdPipeABRGB2YCR
        150   ,  /// mvdPipeABRGB2YCG
        29    ,  /// mvdPipeABRGB2YCB
        0     ,  ///opType

        ///manual param
        {
            0,       ///mvdPipeBErode1 default 0, [0:5]
            0,       ///mvdPipeBDilate default 15, [0:7]
            0,       ///mvdPipeBErode2 default 9, [0:7]
            2,       ///mvdPipeBMapRefineThr default 5, [0:8]
            1,       // mvdNpOffset
            0,       // mvdPipeaThr
            10,      // mvdNPCurveSlp1
            11,      // mvdNPCurveSlp2
            512,     // mvdNPCurveStage1
            0,       // mvdNPCurveStage2
            32,      // mvdNPCurveY1
            32,      // mvdNPCurveY2
            32,      // mvdNPCurveY3     
        },

        ///autoparam
        {
            /*
            *
            * mvdGainSwitchTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]mvdPipeBErode1
                    /// [2]mvdPipeBDilate
                    /// [3]mvdPipeBErode2
                    /// [4]mvdPipeBMapRefineThr
                    /// 0          1      2      3      4
                    {   1 * 1024, {1    , 4    , 0    , 2    }},
                    {   2 * 1024, {1    , 4    , 0    , 2    }},
                    {   4 * 1024, {2    , 4    , 0    , 2    }},
                    {   8 * 1024, {2    , 4    , 0    , 3    }},
                    {  16 * 1024, {2    , 4    , 0    , 3    }},
                    {  32 * 1024, {3    , 4    , 0    , 3    }},
                    {  64 * 1024, {3    , 4    , 0    , 3    }},
                    { 128 * 1024, {3    , 4    , 0    , 3    }},
                    { 256 * 1024, {3    , 4    , 0    , 3    }},
                    { 512 * 1024, {3    , 4    , 0    , 3    }},
                },
            },
                        /*
            *
            * mvdGainSwitchTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]mvdPipeBErode1
                    /// [2]mvdPipeBDilate
                    /// [3]mvdPipeBErode2
                    /// [4]mvdPipeBMapRefineThr
                    /// 0          1      2      3      4
                    {   1 * 1024, {1    , 4    , 0    , 2    }},
                    {   2 * 1024, {1    , 6    , 0    , 2    }},
                    {   4 * 1024, {2    , 5    , 2    , 2    }},
                    {   8 * 1024, {2    , 5    , 2    , 3    }},
                    {  16 * 1024, {2    , 7    , 0    , 3    }},
                    {  32 * 1024, {2    , 7    , 0    , 3    }},
                    {  64 * 1024, {2    , 6    , 0    , 4    }},
                    { 128 * 1024, {2    , 5    , 0    , 4    }},
                    { 256 * 1024, {3    , 5    , 0    , 4    }},
                    { 512 * 1024, {4    , 3    , 0    , 4    }},
                },
            },
             /*
            *
            * mvdGainSwitchTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]mvdPipeBErode1
                    /// [2]mvdPipeBDilate
                    /// [3]mvdPipeBErode2
                    /// [4]mvdPipeBMapRefineThr
                    /// 0          1      2      3      4
                    {   1 * 1024, {1    , 4    , 0    , 2    }},
                    {   2 * 1024, {1    , 6    , 0    , 2    }},
                    {   4 * 1024, {2    , 5    , 2    , 2    }},
                    {   8 * 1024, {2    , 5    , 2    , 3    }},
                    {  16 * 1024, {2    , 7    , 0    , 3    }},
                    {  32 * 1024, {2    , 7    , 0    , 3    }},
                    {  64 * 1024, {2    , 6    , 0    , 4    }},
                    { 128 * 1024, {2    , 5    , 0    , 4    }},
                    { 256 * 1024, {3    , 5    , 0    , 4    }},
                    { 512 * 1024, {4    , 3    , 0    , 4    }},
                },
            },
            /*
            *
            * mvdGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                    ///  [0]gain
                    ///  [1]mvdNpOffset
                    ///  [2]mvdPipeaThr
                    ///  [3]mvdNPCurveSlp1
                    ///  [4]mvdNPCurveSlp2
                    ///  [5]mvdNPCurveStage1
                    ///  [6]mvdNPCurveStage2
                    ///  [7]mvdNPCurveY1
                    ///  [8]mvdNPCurveY2
                    ///  [9]mvdNPCurveY3                                                
                    /// 0          1      2      3      4     5       6    7     8     9
                    {   1 * 1024, {8    , 3    , 10,   8,   256,     256,   15,   32,   60}},
                    {   2 * 1024, {8    , 3    , 10,   8,   256,     256,   15,   32,   60}},
                    {   4 * 1024, {7    , 3    , 10,   8,   256,     256,   20,   32,   52}},
                    {   8 * 1024, {6    , 3    , 10,   8,   256,     256,   20,   32,   42}},
                    {  16 * 1024, {5    , 3    , 10,   8,   256,     256,   15,   32,   32}},
                    {  32 * 1024, {10    , 3    , 10,   8,   256,     256,   15,   25,   30}},
                    {  64 * 1024, {15    , 6    , 9,   8,    256,     256,   20,   25,   32}},
                    { 128 * 1024, {15    , 6    , 8,   8,   256,     256,   15,   25,   32}},
                    { 256 * 1024, {20    , 8    , 3,   3,   256,     256,   10,   20,   32}},
                    { 512 * 1024, {20    , 8    , 2,   2,   32,     64,   10,   20,   32}},
                },
            },
                        /*
            *
            * mvdGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    ///  [0]gain
                    ///  [1]mvdNpOffset
                    ///  [2]mvdPipeaThr
                    ///  [3]mvdNPCurveSlp1
                    ///  [4]mvdNPCurveSlp2
                    ///  [5]mvdNPCurveStage1
                    ///  [6]mvdNPCurveStage2
                    ///  [7]mvdNPCurveY1
                    ///  [8]mvdNPCurveY2
                    ///  [9]mvdNPCurveY3                                                
                    /// 0          1      2      3      4     5       6    7     8     9
                    {   1 * 1024, {1    , 0    , 10,   11,   512,     0,   32,   32,   32}},
                    {   2 * 1024, {1    , 1    , 10,   11,   512,     0,   32,   32,   32}},
                    {   4 * 1024, {2    , 2    , 10,   11,   512,     0,   32,   32,   32}},
                    {   8 * 1024, {2    , 3    , 10,   11,   512,     0,   32,   32,   32}},
                    {  16 * 1024, {2    , 3    , 10,   11,   512,     0,   32,   32,   32}},
                    {  32 * 1024, {5    , 5    , 10,   11,   512,     0,   32,   32,   32}},
                    {  64 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 128 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 256 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 512 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                },
            },
              /*
            *
            * mvdGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    ///  [0]gain
                    ///  [1]mvdNpOffset
                    ///  [2]mvdPipeaThr
                    ///  [3]mvdNPCurveSlp1
                    ///  [4]mvdNPCurveSlp2
                    ///  [5]mvdNPCurveStage1
                    ///  [6]mvdNPCurveStage2
                    ///  [7]mvdNPCurveY1
                    ///  [8]mvdNPCurveY2
                    ///  [9]mvdNPCurveY3                                                
                    /// 0          1      2      3      4     5       6    7     8     9
                    {   1 * 1024, {1    , 0    , 10,   11,   512,     0,   32,   32,   32}},
                    {   2 * 1024, {1    , 1    , 10,   11,   512,     0,   32,   32,   32}},
                    {   4 * 1024, {2    , 2    , 10,   11,   512,     0,   32,   32,   32}},
                    {   8 * 1024, {2    , 3    , 10,   11,   512,     0,   32,   32,   32}},
                    {  16 * 1024, {2    , 3    , 10,   11,   512,     0,   32,   32,   32}},
                    {  32 * 1024, {5    , 5    , 10,   11,   512,     0,   32,   32,   32}},
                    {  64 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 128 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 256 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                    { 512 * 1024, {3    , 6    , 10,   11,   512,     0,   32,   32,   32}},
                },
            },
        },
    },

    /*
    *
    * tnr
    *
    */
    {
        0     ,  /// tnrBypass
        1     ,  /// tnrTuneEnable
        0     ,  /// opType

        ///manual Param
        {
           160, //  tnrGlobalNoiseThr     default 160, [0:1023], Adaptive noise threshold. Notes: [0] Disable, less adaptive noise threshold.
           32, //  tnrNr2dGradSlope      default 32, [0:1023], 2DNR edge gradient detection. Notes: smoother 2DNR edge.
           20, //  tnrNr2dYnoiseThr      default 20, [0:1023], 2DNR Y noise threshold. Notes: [0] Disable; Most blur, less Y noise.
           20, //  tnrNr2dUVnoiseThr     default 20, [0:1023], 2DNR UV noise threshold. Notes: [0] Disable; Most blur, less UV noise.
           40, //  tnrNr2dNoiseBackRatio default 40, [0:64], motion noise addback ratio Notes: [0] no noise addback
           4,  //  tnrMotionThr          default 4, [0:13], Make sure the motion area has less hole.
           6,  //  tnrMotionCurveMid     default 6, [0:11], Control motion tail.
           6,  //  tnrMotionCurveEnd     default 6, [0:11], Control motion tail.    
           0,  //  tnrMotionCurveOffset1 default 0, [0:1024], Control motion tail.
           0,  //  tnrMotionCurveOffset2 default 0, [0:1024], Control motion tail.
           20, //  tnrMotionCurveY1      default 20, [0:64], Blending ratio. Notes: less motion ghost tail.
           32, //  tnrMotionCurveY2      default 32, [0:64], Blending ratio. Notes: less motion ghost tail.
           64, //  tnrMotionCurveY3      default 64, [0:64], Blending ratio. Notes: less motion ghost tail.
           7,  //  tnrNr2dCurveMid       default 7, [0:9], 2DNR blending by motion.
           7,  //  tnrNr2dCurveEnd       default 7, [0:9], 2DNR blending by motion.    
           0,  //  tnrNr2dCurveOffset1   default 0, [0:256], 2DNR blending by motion.
           0,  //  tnrNr2dCurveOffset2   default 0, [0:256], 2DNR blending by motion.
           0,  //  tnrNr2dCurveY1        default 0, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
           16, //  tnrNr2dCurveY2        default 16, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
           32, //  tnrNr2dCurveY3        default 32, [0:64], 2DNR denoise strength for Y Notes: more detail and more noise.
           0,  //  tnrNr2dCurveC1        default 0, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
           16, //  tnrNr2dCurveC2        default 16, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
           32, //  tnrNr2dCurveC3        default 32, [0:64], 2DNR denoise strength for C Notes: more detail and more noise.
           7,  //  tnrNr3dCurveMid       default 7, [0:9], 3DNR blending by motion.
           7,  //  tnrNr3dCurveEnd       default 7, [0:9], 3DNR blending by motion.
           0,  //  tnrNr3dCurveOffset1   default 0, [0:256], 3DNR blending by motion.
           0,  //  tnrNr3dCurveOffset2   default 0, [0:256], 3DNR blending by motion.
           48, //  tnrNr3dCurveY1        default 48, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
           22, //  tnrNr3dCurveY2        default 22, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
           12, //  tnrNr3dCurveY3        default 12, [0:64], 3DNR denoise strength for Y Notes: less and stiller noise.
           44, //  tnrNr3dCurveC1        default 44, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
           22, //  tnrNr3dCurveC2        default 22, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
           0,  //  tnrNr3dCurveC3        default 0, [0:64], 3DNR denoise strength for C Notes: less and stiller noise.
           { 256, 0, 0, 0, 0, 0, },
        },

        ///auto param
        {
            /*
            *
            * tnrGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {

                    /// [00]gain
                    /// [01]tnrGlobalNoiseThr
                    /// [02]tnrNr2dGradSlope
                    /// [03]tnrNr2dYnoiseThr
                    /// [04]tnrNr2dUVnoiseThr
                    /// [05]tnrNr2dNoiseBackRatio
                    /// [06]tnrMotionThr
                    /// [07]tnrMotionCurveMid
                    /// [08]tnrMotionCurveEnd
                    /// [09]tnrMotionCurveOffset1
                    /// [10]tnrMotionCurveOffset2
                    /// [11]tnrMotionCurveY1
                    /// [12]tnrMotionCurveY2
                    /// [13]tnrMotionCurveY3
                    /// [14]tnrNr2dCurveMid
                    /// [15]tnrNr2dCurveEnd
                    /// [16]tnrNr2dCurveOffset1
                    /// [17]tnrNr2dCurveOffset2
                    /// [18]tnrNr2dCurveY1
                    /// [19]tnrNr2dCurveY2
                    /// [20]tnrNr2dCurveY3
                    /// [21]tnrNr2dCurveC1
                    /// [22]tnrNr2dCurveC2
                    /// [23]tnrNr2dCurveC3
                    /// [24]tnrNr3dCurveMid
                    /// [25]tnrNr3dCurveEnd
                    /// [26]tnrNr3dCurveOffset1
                    /// [27]tnrNr3dCurveOffset2
                    /// [28]tnrNr3dCurveY1
                    /// [29]tnrNr3dCurveY2
                    /// [30]tnrNr3dCurveY3
                    /// [31]tnrNr3dCurveC1
                    /// [32]tnrNr3dCurveC2
                    /// [33]tnrNr3dCurveC3
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23     24     25      26     27     28    29      30     31     32     33
                    {   1 * 1024, {160  , 32   , 30   , 30   , 10   , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 52   , 0    , 15   , 46   , 7 ,   7,      0    , 0  ,   58   , 20   , 0    , 28   , 8    , 0    }},
                    {   2 * 1024, {160  , 32   , 40   , 40   , 10   , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 53   , 0    , 18   , 48   , 7 ,   7,      0    , 0  ,   58   , 20   , 0    , 34   , 12   , 0    }},
                    {   4 * 1024, {160  , 32   , 50   , 50   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 52   , 0    , 23   , 50   , 7 ,   7,      0    , 0  ,   59   , 20   , 0    , 37   , 10   , 0    }},
                    {   8 * 1024, {160  , 32   , 88   , 88   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 28   , 54   , 0    , 20   , 50   , 7 ,   7,      0    , 0  ,   60   , 23   , 0    , 43   , 10   , 0    }},
                    {  16 * 1024, {160  , 32   , 95   , 95   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 28   , 58   , 0    , 22   , 56   , 7 ,   7,      0    , 0  ,   62   , 25   , 0    , 48   , 12   , 0    }},
                    {  32 * 1024, {160  , 32   , 110  , 110  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 30   , 60   , 0    , 30   , 58   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 48   , 18   , 0    }},
                    {  64 * 1024, {160  , 32   , 126  , 126  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 33   , 60   , 0    , 40   , 60   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 55   , 18   , 0    }},
                    { 128 * 1024, {160  , 32   , 150  , 150  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 35   , 60   , 0    , 35   , 60   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 56   , 30   , 0    }},
                    { 256 * 1024, {160  , 32   , 180  , 180  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     3    , 42   , 60   , 3    , 32   , 60   , 7 ,   7,      0    , 0  ,   62   , 35   , 0    , 58   , 35   , 0   }},
                    { 512 * 1024, {160  , 32   , 200  , 200  , 0    , 4    , 7 ,    7,     0,     0    , 30   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     3    , 40   , 60   , 3    , 35   , 60   , 7 ,   7,      0    , 0  ,   62   , 35   , 0    , 58   , 35   , 0   }},
                },
            },
            /*
            *
            * tnrGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {

                    /// [00]gain
                    /// [01]tnrGlobalNoiseThr
                    /// [02]tnrNr2dGradSlope
                    /// [03]tnrNr2dYnoiseThr
                    /// [04]tnrNr2dUVnoiseThr
                    /// [05]tnrNr2dNoiseBackRatio
                    /// [06]tnrMotionThr
                    /// [07]tnrMotionCurveMid
                    /// [08]tnrMotionCurveEnd
                    /// [09]tnrMotionCurveOffset1
                    /// [10]tnrMotionCurveOffset2
                    /// [11]tnrMotionCurveY1
                    /// [12]tnrMotionCurveY2
                    /// [13]tnrMotionCurveY3
                    /// [14]tnrNr2dCurveMid
                    /// [15]tnrNr2dCurveEnd
                    /// [16]tnrNr2dCurveOffset1
                    /// [17]tnrNr2dCurveOffset2
                    /// [18]tnrNr2dCurveY1
                    /// [19]tnrNr2dCurveY2
                    /// [20]tnrNr2dCurveY3
                    /// [21]tnrNr2dCurveC1
                    /// [22]tnrNr2dCurveC2
                    /// [23]tnrNr2dCurveC3
                    /// [24]tnrNr3dCurveMid
                    /// [25]tnrNr3dCurveEnd
                    /// [26]tnrNr3dCurveOffset1
                    /// [27]tnrNr3dCurveOffset2
                    /// [28]tnrNr3dCurveY1
                    /// [29]tnrNr3dCurveY2
                    /// [30]tnrNr3dCurveY3
                    /// [31]tnrNr3dCurveC1
                    /// [32]tnrNr3dCurveC2
                    /// [33]tnrNr3dCurveC3
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23     24     25      26     27     28    29      30     31     32     33
                    {   1 * 1024, {160  , 32   , 30   , 30   , 10   , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 52   , 0    , 15   , 46   , 7 ,   7,      0    , 0  ,   58   , 20   , 0    , 28   , 8    , 0    }},
                    {   2 * 1024, {160  , 32   , 40   , 40   , 10   , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 53   , 0    , 18   , 48   , 7 ,   7,      0    , 0  ,   58   , 20   , 0    , 34   , 12   , 0    }},
                    {   4 * 1024, {160  , 32   , 50   , 50   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 25   , 52   , 0    , 23   , 50   , 7 ,   7,      0    , 0  ,   59   , 20   , 0    , 37   , 10   , 0    }},
                    {   8 * 1024, {160  , 32   , 88   , 88   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 28   , 54   , 0    , 20   , 50   , 7 ,   7,      0    , 0  ,   60   , 23   , 0    , 43   , 10   , 0    }},
                    {  16 * 1024, {160  , 32   , 95   , 95   , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 28   , 58   , 0    , 22   , 56   , 7 ,   7,      0    , 0  ,   62   , 25   , 0    , 48   , 12   , 0    }},
                    {  32 * 1024, {160  , 32   , 110  , 110  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 30   , 60   , 0    , 30   , 58   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 48   , 18   , 0    }},
                    {  64 * 1024, {160  , 32   , 126  , 126  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 33   , 60   , 0    , 40   , 60   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 55   , 18   , 0    }},
                    { 128 * 1024, {160  , 32   , 150  , 150  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     0    , 35   , 60   , 0    , 35   , 60   , 7 ,   7,      0    , 0  ,   62   , 30   , 0    , 56   , 30   , 0    }},
                    { 256 * 1024, {160  , 32   , 180  , 180  , 0    , 4    , 7 ,    7,     0,     0    , 20   , 32   , 64   ,  7  ,  7  ,   0 ,    0 ,     3    , 42   , 60   , 3    , 32   , 60   , 7 ,   7,      0    , 0  ,   62   , 35   , 0    , 58   , 35   , 0   }},
                    { 512 * 1024, {160  , 32   , 200  , 200  , 0    , 4    , 7 ,    7,     0,     0    , 30   , 48   , 64   ,  7  ,  7  ,   0 ,    0 ,     3    , 40   , 60   , 3    , 35   , 60   , 7 ,   7,      0    , 0  ,   62   , 35   , 0    , 58   , 35   , 0   }},
                },
            },
            // * tnrGainInterpTab table
            {
                10,   //  validSize
                {
                    {   1 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {   2 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {   4 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {   8 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {  16 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {  32 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    {  64 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    { 128 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    { 256 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
                    { 512 * 1024, {{128, 64, 64, 0, 0,  0}, }, },
               
                },
            },

        },
    },
    /*
    *
    * lsh
    *
    */
    {
        0     ,  /// lshBypass
        1     ,  /// lshTuneEnable
        1     ,  /// for mv motion          
        0     ,  /// opType

        ///manual param
        {
            256,  // lshMotionR           ; /// default 256, [0:256
            0,    // lshDetailType        ; /// default 0, [0:1]
            256,  // lshEdgeNlmSlp        ; /// default 256, [0:4095]
            512,  // lshEdgeN2wNormR      ; /// default 512, [0:4095]
             70,  // lshDetailNwAlpha     ; /// default 70, [0:256] (This will be Manual in future version)
            100,  // lshDetailNrR         ; /// default 100, [0:256]  (This will be Manual in future version)
            6,  // lshLumMid            ; /// lshLumMid default 6, [0:11]
            6,  // lshLumEnd            ; /// default 6, [0:11]
            32,  // lshLumOffset1         ; /// default 32, [0:1024]
            32,  // lshLumOffset2         ; /// default 32, [0:1024]
            0,  // lshLumY1             ; /// default 0, [0:1023]
            0,  // lshLumY2             ; /// default 0, [0:1023]
            0,  // lshLumY3             ; /// default 0, [0:1023]    
            4,  // lshNrFreqMid         ; /// default 4, [0:11]
            4,  // lshNrFreqEnd         ; /// default 4, [0:11]    
            8,  // lshNrFreqOffset1      ; /// default 8, [0:1024]
            8,  // lshNrFreqOffset2      ; /// default 8, [0:1024]
            0,  // lshNrFreqY1          ; /// default 0, [0:256]
            0,  // lshNrFreqY2          ; /// default 0, [0:256]
            0,  // lshNrFreqY3          ; /// default 0, [0:256]    
            5,  // lshEdgeThinMid       ; /// default 5, [0:11]
            6,  // lshEdgeThinEnd       ; /// default 6, [0:11]
            0,  // lshEdgeThinOffset1    ; /// default 0, [0:1024]
            0,  // lshEdgeThinOffset2    ; /// default 0, [0:1024]
            150,  // lshEdgeThinY1        ; /// default 150, [0:256]
            100,  // lshEdgeThinY2        ; /// default 100, [0:256]
            0  ,  // lshEdgeThinY3        ; /// default 0, [0:256]
            256,  // lshNegStr1           ; /// default 256, [0:16383]
            256,  // lshPosStr1           ; /// default 256, [0:16383]
            0,  // lshNegMinOffset1     ; /// default 0, [0:1023]
            0,  // lshPosMaxOffset1     ; /// default 0, [0:1023]
            100,  // lshNegClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
            100,  // lshPosClipRatio1     ; /// default 100, [0:1023] (This will be Manual in future version)
            4,  // lshDetailFreqMid     ; /// default 4, [0:11]
            4,  // lshDetailFreqEnd     ; /// default 4, [0:11]
            0,  // lshDetailFreqOffset1  ; /// default 0, [0:1024]
            0,  // lshDetailFreqOffset2  ; /// default 0, [0:1024]
            256,  // lshDetailFreqY1      ; /// default 256, [0:4095]
            256,  // lshDetailFreqY2      ; /// default 256, [0:4095]
            256,  // lshDetailFreqY3      ; /// default 256, [0:4095]
            8,  // lshDetailLumMid      ; /// default 8, [0:11]
            8,  // lshDetailLumEnd      ; /// default 8, [0:11]
            128,  // lshDetailLumOffset1   ; /// default 128, [0:1024]
            128,  // lshDetailLumOffset2   ; /// default 128, [0:1024]
            256,  // lshDetailLumY1       ; /// default 256, [0:4095]
            256,  // lshDetailLumY2       ; /// default 256, [0:4095]
            256,  // lshDetailLumY3       ; /// default 256, [0:4095]
            500,  // lshNegStr2           ; /// default 500, [0:16383]
            500,  // lshPosStr2           ; /// default 500, [0:16383]
            1023,  // lshNegMinOffset2     ; /// default 1023, [0:1023]
            1023,  // lshPosMaxOffset2     ; /// default 1023, [0:1023]
            0,  // lshNegClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
            0,  // lshPosClipRatio2     ; /// default 0, [0:1023] (This will be Manual in future version)
            1,  // lshDltiEn            ; /// default 1, [0:1] (not used)
            6,  // lshDltiPosMid        ; /// default 7, [0:11]
            6,  // lshDltiPosEnd        ; /// default 6, [0:11]
            64,  // lshDltiPosOffset1     ; /// default 64, [0:1024]
            64,  // lshDltiPosOffset2     ; /// default 64, [0:1024]
            256,  // lshDltiFinalPosY1    ; /// default 256, [0:256]
            180,  // lshDltiFinalPosY2    ; /// default 180, [0:256]
            50,  // lshDltiFinalPosY3    ; /// default 50, [0:256]
            7,  // lshDltiNegMid        ; /// default 7, [0:11]
            7,  // lshDltiNegEnd        ; /// default 8, [0:11]   
            64,  // lshDltiNegOffset1     ; /// default 64, [0:1024]         
            64,  // lshDltiNegOffset2     ; /// default 64, [0:1024]
            256,  // lshDltiFinalNegY1    ; /// default 256, [0:256]
            200,  // lshDltiFinalNegY2    ; /// default 200, [0:256]
            150,  // lshDltiFinalNegY3    ; /// default 150, [0:256]
            {  ///lshEdgeNlmWeightTab[32]
                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
            },
        },
        ///auto param
        {
            /*
            *
            * lshGainInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                // [00]gain           
                // [01]lshMotionR           256, [0:256]
                // [02]lshDetailType         0, [0:1]
                // [03]lshEdgeNlmSlp         256, [0:4095]
                // [04]lshEdgeN2wNormR       512, [0:4095]
                // [05]lshDetailNwAlpha      70, [0:256] (This will be Manual in future version)
                // [06]lshDetailNrR          100, [0:256]  (This will be Manual in future version)
                // [07]lshLumMid            id default 6, [0:11]
                // [08]lshLumEnd             6, [0:11]
                // [09]lshLumOffset1         32, [0:1024]
                // [10]lshLumOffset2         32, [0:1024]
                // [11]lshLumY1              0, [0:1023]
                // [12]lshLumY2              0, [0:1023]
                // [13]lshLumY3              0, [0:1023]    
                // [14]lshNrFreqMid          4, [0:11]
                // [15]lshNrFreqEnd          4, [0:11]    
                // [16]lshNrFreqOffset1      8, [0:1024]
                // [17]lshNrFreqOffset2      8, [0:1024]
                // [18]lshNrFreqY1           0, [0:256]
                // [19]lshNrFreqY2           0, [0:256]
                // [20]lshNrFreqY3           0, [0:256]    
                // [21]lshEdgeThinMid        5, [0:11]
                // [22]lshEdgeThinEnd        6, [0:11]
                // [23]lshEdgeThinOffset1    0, [0:1024]
                // [24]lshEdgeThinOffset2    0, [0:1024]
                // [25]lshEdgeThinY1         150, [0:256]
                // [26]lshEdgeThinY2         100, [0:256]
                // [27]lshEdgeThinY3         0, [0:256]
                // [28]lshNegStr1            256, [0:16383]
                // [29]lshPosStr1            256, [0:16383]
                // [30]lshNegMinOffset1      0, [0:1023]
                // [31]lshPosMaxOffset1      0, [0:1023]
                // [32]lshNegClipRatio1      100, [0:1023] (This will be Manual in future version)
                // [33]lshPosClipRatio1      100, [0:1023] (This will be Manual in future version)
                // [34]lshDetailFreqMid      4, [0:11]
                // [35]lshDetailFreqEnd      4, [0:11]
                // [36]lshDetailFreqOffset1  0, [0:1024]
                // [37]lshDetailFreqOffset2  0, [0:1024]
                // [38]lshDetailFreqY1       256, [0:4095]
                // [39]lshDetailFreqY2       256, [0:4095]
                // [40]lshDetailFreqY3       256, [0:4095]
                // [41]lshDetailLumMid       8, [0:11]
                // [42]lshDetailLumEnd       8, [0:11]
                // [43]lshDetailLumOffset1   128, [0:1024]
                // [44]lshDetailLumOffset2   128, [0:1024]
                // [45]lshDetailLumY1        256, [0:4095]
                // [46]lshDetailLumY2        256, [0:4095]
                // [47]lshDetailLumY3        256, [0:4095]
                // [48]lshNegStr2            500, [0:16383]
                // [49]lshPosStr2            500, [0:16383]
                // [50]lshNegMinOffset2      1023, [0:1023]
                // [51]lshPosMaxOffset2      1023, [0:1023]
                // [52]lshNegClipRatio2      0, [0:1023] (This will be Manual in future version)
                // [53]lshPosClipRatio2      0, [0:1023] (This will be Manual in future version)
                // [54]lshDltiEn             1, [0:1] (not used)
                // [55]lshDltiPosMid         7, [0:11]
                // [56]lshDltiPosEnd         6, [0:11]
                // [57]lshDltiPosOffset1     64, [0:1024]
                // [58]lshDltiPosOffset2     64, [0:1024]
                // [59]lshDltiFinalPosY1     256, [0:256]
                // [60]lshDltiFinalPosY2     180, [0:256]
                // [61]lshDltiFinalPosY3     50, [0:256]
                // [62]lshDltiNegMid         7, [0:11]
                // [63]lshDltiNegEnd         8, [0:11]   
                // [64]lshDltiNegOffset1     64, [0:1024]         
                // [65]lshDltiNegOffset2     64, [0:1024]
                // [66]lshDltiFinalNegY1     256, [0:256]
                // [67]lshDltiFinalNegY2     200, [0:256]
                // [68]lshDltiFinalNegY3     150, [0:256]

                // 0        , 1   , 2, 3   , 4  , 5  , 6  , 7, 8, 9  , 10, 11 , 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25 , 26 , 27, 28 , 29 , 30, 31, 32 , 33 , 34, 35, 36, 37, 38 , 39  , 40  , 41, 42, 43 , 44 , 45 , 46 , 47  , 48 , 49 , 50 , 51 , 52, 53, 54, 55, 56, 57, 58, 59 , 60 , 61 , 62, 63, 64, 65 ， 66 ， 67 ，68,   
                {   1 * 1024, {230, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 756, 200, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1200, 320 , 8 , 8 , 128, 128, 256, 500, 320 , 604, 320, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 200, 6 , 7 , 64, 64 , 256, 256, 200  }},
                {   2 * 1024, {210, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 656, 306, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1100, 320 , 8 , 8 , 141, 141, 256, 450, 380 , 704, 320, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 210, 6 , 7 , 64, 64 , 256, 256, 210  }},
                {   4 * 1024, {180, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 656, 356, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1100, 320 , 8 , 8 , 141, 141, 256, 420, 410 , 704, 304, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 230, 6 , 7 , 64, 64 , 256, 256, 230  }},
                {   8 * 1024, {160, 0, 4000, 100, 256, 100, 6, 6, 150, 32, 50 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 180, 50, 656, 400, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 350, 1050, 420 , 8 , 8 , 187, 187, 300, 420, 420 , 704, 300, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 230, 6 , 7 , 64, 64 , 256, 256, 226  }},
                {  16 * 1024, {160, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 80 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 156, 50, 656, 550, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 306, 1100, 350 , 8 , 8 , 182, 182, 300, 500, 430 , 704, 320, 386, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 200, 6 , 7 , 64, 64 , 256, 256, 256  }},
                {  32 * 1024, {150, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 80 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 120, 50, 856, 800, 0 , 0 , 100, 100, 8 , 8 , 20, 20, 280, 1000, 380 , 8 , 8 , 195, 195, 300, 500, 520 , 680, 320, 356, 256, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 128, 6 , 7 , 64, 64 , 256, 256, 250  }},
                {  64 * 1024, {150, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 120, 50, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 20, 20, 250, 900 , 600 , 8 , 8 , 236, 236, 450, 500, 520 , 380, 250, 356, 256, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 128, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 128 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 230, 850 , 600 , 8 , 8 , 256, 256, 450, 600, 800 , 256, 200, 356, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 150, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 256 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 120, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 0  , 650 , 1000, 8 , 8 , 256, 256, 320, 800, 1500, 200, 150, 356, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 256, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 512 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 120, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 400, 400, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 0  , 500 , 1200, 8 , 8 , 156, 156, 200, 400, 2000, 200, 130, 256, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 256, 6 , 7 , 64, 64 , 256, 256, 256  }},

                },
            },
/*
            *
            * lshGainInterpTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                // [00]gain           
                // [01]lshMotionR           256, [0:256]
                // [02]lshDetailType         0, [0:1]
                // [03]lshEdgeNlmSlp         256, [0:4095]
                // [04]lshEdgeN2wNormR       512, [0:4095]
                // [05]lshDetailNwAlpha      70, [0:256] (This will be Manual in future version)
                // [06]lshDetailNrR          100, [0:256]  (This will be Manual in future version)
                // [07]lshLumMid            id default 6, [0:11]
                // [08]lshLumEnd             6, [0:11]
                // [09]lshLumOffset1         32, [0:1024]
                // [10]lshLumOffset2         32, [0:1024]
                // [11]lshLumY1              0, [0:1023]
                // [12]lshLumY2              0, [0:1023]
                // [13]lshLumY3              0, [0:1023]    
                // [14]lshNrFreqMid          4, [0:11]
                // [15]lshNrFreqEnd          4, [0:11]    
                // [16]lshNrFreqOffset1      8, [0:1024]
                // [17]lshNrFreqOffset2      8, [0:1024]
                // [18]lshNrFreqY1           0, [0:256]
                // [19]lshNrFreqY2           0, [0:256]
                // [20]lshNrFreqY3           0, [0:256]    
                // [21]lshEdgeThinMid        5, [0:11]
                // [22]lshEdgeThinEnd        6, [0:11]
                // [23]lshEdgeThinOffset1    0, [0:1024]
                // [24]lshEdgeThinOffset2    0, [0:1024]
                // [25]lshEdgeThinY1         150, [0:256]
                // [26]lshEdgeThinY2         100, [0:256]
                // [27]lshEdgeThinY3         0, [0:256]
                // [28]lshNegStr1            256, [0:16383]
                // [29]lshPosStr1            256, [0:16383]
                // [30]lshNegMinOffset1      0, [0:1023]
                // [31]lshPosMaxOffset1      0, [0:1023]
                // [32]lshNegClipRatio1      100, [0:1023] (This will be Manual in future version)
                // [33]lshPosClipRatio1      100, [0:1023] (This will be Manual in future version)
                // [34]lshDetailFreqMid      4, [0:11]
                // [35]lshDetailFreqEnd      4, [0:11]
                // [36]lshDetailFreqOffset1  0, [0:1024]
                // [37]lshDetailFreqOffset2  0, [0:1024]
                // [38]lshDetailFreqY1       256, [0:4095]
                // [39]lshDetailFreqY2       256, [0:4095]
                // [40]lshDetailFreqY3       256, [0:4095]
                // [41]lshDetailLumMid       8, [0:11]
                // [42]lshDetailLumEnd       8, [0:11]
                // [43]lshDetailLumOffset1   128, [0:1024]
                // [44]lshDetailLumOffset2   128, [0:1024]
                // [45]lshDetailLumY1        256, [0:4095]
                // [46]lshDetailLumY2        256, [0:4095]
                // [47]lshDetailLumY3        256, [0:4095]
                // [48]lshNegStr2            500, [0:16383]
                // [49]lshPosStr2            500, [0:16383]
                // [50]lshNegMinOffset2      1023, [0:1023]
                // [51]lshPosMaxOffset2      1023, [0:1023]
                // [52]lshNegClipRatio2      0, [0:1023] (This will be Manual in future version)
                // [53]lshPosClipRatio2      0, [0:1023] (This will be Manual in future version)
                // [54]lshDltiEn             1, [0:1] (not used)
                // [55]lshDltiPosMid         7, [0:11]
                // [56]lshDltiPosEnd         6, [0:11]
                // [57]lshDltiPosOffset1     64, [0:1024]
                // [58]lshDltiPosOffset2     64, [0:1024]
                // [59]lshDltiFinalPosY1     256, [0:256]
                // [60]lshDltiFinalPosY2     180, [0:256]
                // [61]lshDltiFinalPosY3     50, [0:256]
                // [62]lshDltiNegMid         7, [0:11]
                // [63]lshDltiNegEnd         8, [0:11]   
                // [64]lshDltiNegOffset1     64, [0:1024]         
                // [65]lshDltiNegOffset2     64, [0:1024]
                // [66]lshDltiFinalNegY1     256, [0:256]
                // [67]lshDltiFinalNegY2     200, [0:256]
                // [68]lshDltiFinalNegY3     150, [0:256]

                // 0        , 1   , 2, 3   , 4  , 5  , 6  , 7, 8, 9  , 10, 11 , 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25 , 26 , 27, 28 , 29 , 30, 31, 32 , 33 , 34, 35, 36, 37, 38 , 39  , 40  , 41, 42, 43 , 44 , 45 , 46 , 47  , 48 , 49 , 50 , 51 , 52, 53, 54, 55, 56, 57, 58, 59 , 60 , 61 , 62, 63, 64, 65 ， 66 ， 67 ，68,   
                {   1 * 1024, {230, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 756, 200, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1200, 320 , 8 , 8 , 128, 128, 256, 500, 320 , 604, 320, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 200, 6 , 7 , 64, 64 , 256, 256, 200  }},
                {   2 * 1024, {210, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 656, 306, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1100, 320 , 8 , 8 , 141, 141, 256, 450, 380 , 704, 320, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 210, 6 , 7 , 64, 64 , 256, 256, 210  }},
                {   4 * 1024, {180, 0, 4000, 100, 256, 100, 6, 6, 32 , 32, 0  , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 0  , 0 , 656, 356, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 356, 1100, 320 , 8 , 8 , 141, 141, 256, 420, 410 , 704, 304, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 230, 6 , 7 , 64, 64 , 256, 256, 230  }},
                {   8 * 1024, {160, 0, 4000, 100, 256, 100, 6, 6, 150, 32, 50 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 180, 50, 656, 400, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 350, 1050, 420 , 8 , 8 , 187, 187, 300, 420, 420 , 704, 300, 306, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 230, 6 , 7 , 64, 64 , 256, 256, 226  }},
                {  16 * 1024, {160, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 80 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 156, 50, 656, 550, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 306, 1100, 350 , 8 , 8 , 182, 182, 300, 500, 430 , 704, 320, 386, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 200, 6 , 7 , 64, 64 , 256, 256, 256  }},
                {  32 * 1024, {150, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 80 , 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 120, 50, 856, 800, 0 , 0 , 100, 100, 8 , 8 , 20, 20, 280, 1000, 380 , 8 , 8 , 195, 195, 300, 500, 520 , 680, 320, 356, 256, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 128, 6 , 7 , 64, 64 , 256, 256, 250  }},
                {  64 * 1024, {150, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 256, 120, 50, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 20, 20, 250, 900 , 600 , 8 , 8 , 236, 236, 450, 500, 520 , 380, 250, 356, 256, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 128, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 128 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 180, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 230, 850 , 600 , 8 , 8 , 256, 256, 450, 600, 800 , 256, 200, 356, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 150, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 256 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 120, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 600, 600, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 0  , 650 , 1000, 8 , 8 , 256, 256, 320, 800, 1500, 200, 150, 356, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 256, 6 , 7 , 64, 64 , 256, 256, 256  }},
                { 512 * 1024, {120, 0, 4000, 100, 256, 100, 6, 6, 120, 32, 200, 0 , 0 , 4 , 4 , 8 , 8 , 0 , 0 , 0 , 5 , 6 , 0 , 0 , 200, 80 , 30, 400, 400, 0 , 0 , 100, 100, 8 , 8 , 16, 16, 0  , 500 , 1200, 8 , 8 , 156, 156, 200, 400, 2000, 200, 130, 256, 200, 0 , 0 , 1 , 6 , 7 , 64, 64, 256, 256, 256, 6 , 7 , 64, 64 , 256, 256, 256  }},

                },
            },
            /*
            *
            * lshWeightLutTab
            *
            */
            {
                10    ,  /// validSize
                {
                    {
                        1024  ,  /// region
                        {
                            {
                                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                            },
                        },
                    },
                    {
                        2048  ,  /// region
                        {
                            {
                                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                            },
                        },
                    },
                    {
                        4096  ,  /// region
                        {
                            {
                                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                            },
                        },
                    },
                    {
                        8192  ,  /// region
                        {
                            {
                                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                            },
                        },
                    },
                    {
                        16384 ,  /// region
                        {
                            {
                                63  , 38  , 23  , 14  , 9   , 5   , 3   , 2   , 1   , 1   , 0   , 0   , 0   , 0   , 0   , 0   ,
                                0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   , 0   ,
                            },
                        },
                    },
                    {
                        32768 ,  /// region
                        {
                            {
                                63  , 62  , 61  , 59  , 58  , 57  , 56  , 55  , 54  , 53  , 52  , 51  , 50  , 49  , 48  , 47  ,
                                46  , 45  , 44  , 43  , 42  , 41  , 41  , 40  , 39  , 38  , 37  , 37  , 36  , 35  , 35  , 34  ,
                            },
                        },
                    },
                    {
                        65536 ,  /// region
                        {
                            {
                                63  , 62  , 61  , 59  , 58  , 57  , 56  , 55  , 54  , 53  , 52  , 51  , 50  , 49  , 48  , 47  ,
                                46  , 45  , 44  , 43  , 42  , 41  , 41  , 40  , 39  , 38  , 37  , 37  , 36  , 35  , 35  , 34  ,
                            },
                        },
                    },
                    {
                        131072,  /// region
                        {
                            {
                                63  , 62  , 61  , 59  , 58  , 57  , 56  , 55  , 54  , 53  , 52  , 51  , 50  , 49  , 48  , 47  ,
                                46  , 45  , 44  , 43  , 42  , 41  , 41  , 40  , 39  , 38  , 37  , 37  , 36  , 35  , 35  , 34  ,
                            },
                        },
                    },
                    {
                        262144,  /// region
                        {
                            {
                                63  , 62  , 61  , 59  , 58  , 57  , 56  , 55  , 54  , 53  , 52  , 51  , 50  , 49  , 48  , 47  ,
                                46  , 45  , 44  , 43  , 42  , 41  , 41  , 40  , 39  , 38  , 37  , 37  , 36  , 35  , 35  , 34  ,
                            },
                        },
                    },
                    {
                        524288,  /// region
                        {
                            {
                                63  , 62  , 61  , 59  , 58  , 57  , 56  , 55  , 54  , 53  , 52  , 51  , 50  , 49  , 48  , 47  ,
                                46  , 45  , 44  , 43  , 42  , 41  , 41  , 40  , 39  , 38  , 37  , 37  , 36  , 35  , 35  , 34  ,
                            },
                        },
                    },
                },
            },
            /*
            *
            * lshLuxInterpTab
            *
            */
            {
                10    ,  /// validSize
                {
                ///[00]lux
                 //[01]lshDetailType         ;
                 //[02]lshNegStr1           ; /// default 256, [0:16383]
                 //[03]lshPosStr1           ; /// default 256, [0:16383]
                 //[04]lshNegStr2           ; /// default 256, [0:16383]
                 //[05]lshPosStr2           ; /// default 256, [0:16383]
                 //[06]lshDetailFreqMid         ; /// default 4, [0:11]
                 //[07]lshDetailFreqEnd         ; /// default 4, [0:11]        
                 //[08]lshDetailFreqOffset1  ; /// default 0, [0:1024]
                 //[09]lshDetailFreqOffset2  ; /// default 0, [0:1024]
                 //[10]lshDetailFreqY1      ; /// default 256, [0:4095]
                 //[11]lshDetailFreqY2      ; /// default 256, [0:4095]
                 //[12]lshDetailFreqY3      ; /// default 256, [0:4095]
                 //[13]lshDetailLumMid         ; /// default 4, [0:11]
                 //[14]lshDetailLumEnd         ; /// default 4, [0:11]     
                 //[15]lshDetailLumOffset1   ; /// default 128, [0:1024]
                 //[16]lshDetailLumOffset2   ; /// default 128, [0:1024]
                 //[17]lshDetailLumY1       ; /// default 256, [0:4095]
                 //[18]lshDetailLumY2       ; /// default 256, [0:4095]
                 //[19]lshDetailLumY3       ; /// default 256, [0:4095]
                 //[20]lshDltiPosMid        ; /// default 7, [0:11]
                 //[21]lshDltiPosEnd        ; /// default 6, [0:11]    
                 //[22]lshDltiPosOffset1     ; /// default 64, [0:1024]
                 //[23]lshDltiPosOffset2     ; /// default 64, [0:1024]
                 //[24]lshDltiFinalPosY1    ; /// default 256, [0:256]
                 //[25]lshDltiFinalPosY2    ; /// default 180, [0:256]
                 //[26]lshDltiFinalPosY3    ; /// default 50, [0:256]
                 //[27]lshDltiNegMid        ; /// default 7, [0:11]
                 //[28]lshDltiNegEnd        ; /// default 6, [0:11]        
                 //[29]lshDltiNegOffset1     ; /// default 64, [0:1024]
                 //[30]lshDltiNegOffset2     ; /// default 64, [0:1024]
                 //[31]lshDltiFinalNegY1    ; /// default 256, [0:256]
                 //[32]lshDltiFinalNegY2    ; /// default 200, [0:256]
                 //[33]lshDltiFinalNegY3    ; /// default 150, [0:256]
                  /// 0     1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16      17     18     19    20      21     22    23     24      25    26    27   28  29     30   31      32    33
                  {10   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1250  ,300  ,  7 ,    7 ,    128 ,  128  , 356  , 526  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 200  , 100  , 7 , 7 , 64  ,  64 , 256  , 180  , 100  }},
                  {20   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1200  ,320  ,  7 ,    7 ,    128 ,  128  , 356  , 526  , 322  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 130  , 7 , 7 , 64  ,  64 , 256  , 180  , 130  }},
                  {30   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1200  ,320  ,  7 ,    7 ,    128 ,  128  , 356  , 526  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 145  , 7 , 7 , 64  ,  64 , 256  , 210  , 145  }},
                  {40   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1200  ,350  ,  7 ,    7 ,    128 ,  128  , 356  , 526  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 155  , 7 , 7 , 64  ,  64 , 256  , 230  , 155  }},
                  {50   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1200  ,350  ,  7 ,    7 ,    128 ,  128  , 356  , 520  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 200  , 7 , 7 , 64  ,  64 , 256  , 256  , 185  }},
                  {60   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 356  , 1200  ,350  ,  7 ,    7 ,    128 ,  128  , 256  , 526  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 210  , 7 , 7 , 64  ,  64 , 256  , 256  , 220  }},
                  {80   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 256  , 1100  ,356  ,  7 ,    7 ,    128 ,  128  , 256  , 456  , 326  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 230  , 7 , 7 , 64  ,  64 , 256  , 256  , 230  }},
                 {100   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 256  , 850  , 356  ,  7 ,    7 ,    128 ,  128  , 256  , 356  , 386  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 256  , 7 , 7 , 64  ,  64 , 256  , 256  , 256  }},
                 {150   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 256  , 800  , 356  ,  7 ,    7 ,    128 ,  128  , 256  , 356  , 386  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 256  , 7 , 7 , 64  ,  64 , 256  , 256  , 256  }},
                 {200   , {0,    600 ,   200 ,  600 ,  200 ,   7 ,    7 ,   16 ,   16   , 60   , 600  , 50   ,  7 ,    7 ,    128 ,  128  , 256  , 256  , 384  ,  7 ,    7 ,    64   , 64 ,  256  , 256  , 256  , 7 , 7 , 64  ,  64 , 256  , 256  , 256  }},

                },
            },
        },
    
    },
    /*
    *
    * cnr
    *
    */
    {
        0     ,  ///cnrBypass
        1     ,  /// cnrTuneEnable
        0     ,  ///dynamicType
        0     ,  ///opType

        ///manual param
        {
            10,     /// cnrLumaNoiseMid default 10, [0:11]
            10,     /// cnrLumaNoiseEnd default 10, [0:11]
            5,      /// cnrRfiltSatMid default 5, [0:10]
            5,      /// cnrRfiltSatEnd default 5, [0:10]
            5,      /// cnrRfiltDiffMid default 5, [0:11]
            5,      /// cnrRfiltDiffEnd default 5, [0:11]
            9,      /// cnrUvBlendMid default 9, [0:11]
            9,      /// cnrUvBlendEnd default 9, [0:11]
            5,      /// cnrFcSupMid default 5, [0:11]
            5,      /// cnrFcSupEnd default 5, [0:11]
            256,    /// cnrMotionNoiseGain default 256, [0:16383]
            0,      /// cnrLumaNoiseOffset default 0, [0:1024]
            10,     /// cnrLumaNoiseY1 default 10, [0:1023]
            10,     /// cnrLumaNoiseY2 default 10, [0:1023]
            10,     /// cnrLumaNoiseY3 default 10, [0:1023]
            0,      /// cnrRfiltSatOffset default 0, [0:512]
            256,    /// cnrRfiltSatY1 default 256, [0:256]
            128,    /// cnrRfiltSatY2 default 128, [0:256]
            0,      /// cnrRfiltSatY3 default 0, [0:256]
            0,      /// cnrRfiltDiffOffset default 0, [0:1024]
            200,    /// cnrRfiltDiffY1 default 200, [0:256]
            100,    /// cnrRfiltDiffY2 default 100, [0:256]
            0,      /// cnrRfiltDiffY3 default 0, [0:256]
            0,      /// cnrGaussNoiseOffset default 0, [0:128]
            256,    /// cnrGaussNoiseGain default 256, [0:16383]
            2,      /// cnrUvdiffSft default 2, [0:15]
            512,    /// cnrUvBlendOffset default 512, [0:1024]
            256,    /// cnrUvBlendY1 default 256, [0:256]
            230,    /// cnrUvBlendY2 default 230, [0:256]
            156,    /// cnrUvBlendY3 default 156, [0:256]
            32,     /// cnrFcSupOffset default 32, [0:1024]
            200,    /// cnrFcSupY1 default 200, [0:256]
            100,    /// cnrFcSupY2 default 100, [0:256]
            0,      /// cnrFcSupY3 default 0, [0:256]
            {
                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                255 ,
            },
        },
        ///suto param
        {
            /*
            *
            * cnrGainSwitchTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]cnrLumaNoiseMid
                    /// [2]cnrLumaNoiseEnd
                    /// [3]cnrRfiltSatMid
                    /// [4]cnrRfiltSatEnd
                    /// [5]cnrRfiltDiffMid
                    /// [6]cnrRfiltDiffEnd
                    /// [7]cnrUvBlendMid
                    /// [8]cnrUvBlendEnd
                    /// [9]cnrFcSupMid
                    /// [10]cnrFcSupEnd
                    /// 0          1      2      3      4      5      6      7      8      9      10
                    {   1 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {   2 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {   4 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {   8 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {  16 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {  32 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    {  64 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    { 128 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    { 256 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                    { 512 * 1024, {10   , 10   , 5    , 5    , 5    , 5    , 9    , 9    , 5    , 5    }},
                },
            },
            /*
            *
            * cnrGainInterpTab
            *
            */

            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]cnrMotionNoiseGain
                    /// [2]cnrLumaNoiseOffset
                    /// [3]cnrLumaNoiseY1
                    /// [4]cnrLumaNoiseY2
                    /// [5]cnrLumaNoiseY3
                    /// [6]cnrRfiltSatOffset
                    /// [7]cnrRfiltSatY1
                    /// [8]cnrRfiltSatY2
                    /// [9]cnrRfiltSatY3
                    /// [10]cnrRfiltDiffOffset
                    /// [11]cnrRfiltDiffY1
                    /// [12]cnrRfiltDiffY2
                    /// [13]cnrRfiltDiffY3
                    /// [14]cnrGaussNoiseOffset
                    /// [15]cnrGaussNoiseGain
                    /// [16]cnrUvdiffSft
                    /// [17]cnrUvBlendOffset
                    /// [18]cnrUvBlendY1
                    /// [19]cnrUvBlendY2
                    /// [20]cnrUvBlendY3
                    /// [21]cnrFcSupOffset
                    /// [22]cnrFcSupY1
                    /// [23]cnrFcSupY2
                    /// [24]cnrFcSupY3
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23     24
                    {   1 * 1024, {256  , 0    , 10   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   2 * 1024, {256  , 0    , 10   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   4 * 1024, {256  , 0    , 20   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   8 * 1024, {256  , 0    , 30   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  16 * 1024, {256  , 0    , 30   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  32 * 1024, {256  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 20   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  64 * 1024, {256  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    { 128 * 1024, {356  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                    { 256 * 1024, {550  , 0    , 60   , 30   , 30   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 128  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                    { 512 * 1024, {600  , 0    , 60   , 30   , 30   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 100  , 25   , 128  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                },
            },
            /*
            *
            * cnrGainInterpTabHot
            *
            */

            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]cnrMotionNoiseGain
                    /// [2]cnrLumaNoiseOffset
                    /// [3]cnrLumaNoiseY1
                    /// [4]cnrLumaNoiseY2
                    /// [5]cnrLumaNoiseY3
                    /// [6]cnrRfiltSatOffset
                    /// [7]cnrRfiltSatY1
                    /// [8]cnrRfiltSatY2
                    /// [9]cnrRfiltSatY3
                    /// [10]cnrRfiltDiffOffset
                    /// [11]cnrRfiltDiffY1
                    /// [12]cnrRfiltDiffY2
                    /// [13]cnrRfiltDiffY3
                    /// [14]cnrGaussNoiseOffset
                    /// [15]cnrGaussNoiseGain
                    /// [16]cnrUvdiffSft
                    /// [17]cnrUvBlendOffset
                    /// [18]cnrUvBlendY1
                    /// [19]cnrUvBlendY2
                    /// [20]cnrUvBlendY3
                    /// [21]cnrFcSupOffset
                    /// [22]cnrFcSupY1
                    /// [23]cnrFcSupY2
                    /// [24]cnrFcSupY3
                    /// 0          1      2      3      4      5      6      7      8      9      10     11     12     13     14     15     16     17     18     19     20     21     22     23     24
                    {   1 * 1024, {256  , 0    , 10   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   2 * 1024, {256  , 0    , 10   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   4 * 1024, {256  , 0    , 20   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {   8 * 1024, {256  , 0    , 30   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  16 * 1024, {256  , 0    , 30   , 10   , 10   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 0    , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  32 * 1024, {256  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 20   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    {  64 * 1024, {256  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 200  , 100  , 0    }},
                    { 128 * 1024, {356  , 0    , 30   , 20   , 20   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 256  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                    { 256 * 1024, {550  , 0    , 60   , 30   , 30   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 0    , 25   , 128  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                    { 512 * 1024, {600  , 0    , 60   , 30   , 30   , 0    , 256  , 128  , 0    , 0    , 200  , 100  , 100  , 25   , 128  , 2    , 512  , 256  , 230  , 156  , 32   , 256  , 256  , 256  }},
                },
            },
            /*
            *
            * cnrRadialLutTab
            *
            */
            {
                10    ,  /// validSize
                {
                    {
                        1024  ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        2048  ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        4096  ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        8192  ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        16384 ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        32768 ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        65536 ,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        131072,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        262144,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                    {
                        524288,  /// region
                        {
                            {
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 , 210 ,
                                210 , 210 , 210 , 210 , 210 , 210 , 210 , 212 , 214 , 216 , 218 , 220 , 225 , 230 , 235 , 240 ,
                                255 ,
                            },
                        },
                    },
                },
            },
        },
    },
     /*
    *
    * cmb
    *
    */
    {
        1     ,  /// cmbTuneEnable
        3072  ,  /// cmbThresh1Lm
        3840  ,  /// cmbThresh2Lm
        3072  ,  /// cmbThresh1Ms
        3840  ,  /// cmbThresh2Ms
        400   ,  /// cmbMovLmMult
        400   ,  /// cmbMovMsMult
        /*
        *
        * cmbGainInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]gain
                /// [1]cmbNpMultLm
                /// [2]cmbNpMultMs
                /// [3]cmbThresh1Lm
                /// [4]cmbThresh2Lm
                /// 0          1      2      3      4
                {   1 * 1024, {32   , 32   , 3072 , 3840 }},
                {   2 * 1024, {32   , 32   , 3072 , 3840 }},
                {   4 * 1024, {32   , 32   , 3072 , 3840 }},
                {   8 * 1024, {32   , 32   , 2048 , 3840 }},
                {  16 * 1024, {32   , 32   , 1024 , 3840 }},
                {  32 * 1024, {32   , 32   , 1024 , 3840 }},
                {  64 * 1024, {64   , 64   , 1024 , 3840 }},
                { 128 * 1024, {128  , 128  , 512  , 3840 }},
                { 256 * 1024, {128  , 128  , 512  , 3840 }},
                { 512 * 1024, {128  , 128  , 512  , 3840 }},
            },
        },
        /*
        *
        * cmbLuxInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]lux
                /// [1]cmbNpMultLm
                /// [2]cmbNpMultMs
                /// [3]cmbThresh1Lm
                /// [4]cmbThresh2Lm
                /// 0     1      2      3      4
                {50    , {32   , 32   , 3072 , 3840 }},
                {100   , {64   , 64   , 2048 , 3840 }},
                {150   , {128  , 128  , 1560 , 3840 }},
                {200   , {256  , 256  , 1024 , 3840 }},
                {250   , {384  , 384  , 768  , 3840 }},
                {300   , {512  , 512  , 512  , 3840 }},
                {350   , {2048 , 2048 , 512  , 3840 }},
                {400   , {9000 , 9000 , 512  , 3840 }},
                {450   , {12000, 12000, 512  , 3840 }},
                {500   , {16384, 16384, 512  , 3840 }},
            },
        },
        /*
        *
        * cmbLutTab
        *
        */
        {
            10    ,  /// validSize
            {
                {
                    1024  ,  /// region
                    {
                        {
                            2   , 3   , 3   , 4   , 4   , 5   , 5   , 5   , 5   , 6   , 6   , 6   , 7   , 7   , 7   , 7   ,
                            7   , 8   , 8   , 8   , 8   , 8   , 9   , 9   , 9   , 9   , 9   , 9   , 10  , 10  , 10  , 10  ,
                            10  , 10  , 10  , 11  , 11  , 11  , 11  , 11  , 11  , 11  , 12  , 12  , 12  , 12  , 12  , 12  ,
                            12  , 12  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 13  , 14  , 14  , 14  , 14  , 14  ,
                            14  , 14  , 14  , 14  , 14  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 15  , 16  ,
                            16  , 16  , 16  , 16  , 16  , 16  , 16  , 16  , 16  , 16  , 17  , 17  , 17  , 17  , 17  , 17  ,
                            17  , 17  , 17  , 17  , 17  , 17  , 18  , 18  , 18  , 18  , 18  , 18  , 18  , 18  , 18  , 18  ,
                            18  , 18  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 19  , 20  ,
                        },
                    },
                },
                {
                    2048  ,  /// region
                    {
                        {
                            2   , 3   , 4   , 5   , 5   , 6   , 6   , 7   , 7   , 8   , 8   , 8   , 9   , 9   , 9   , 10  ,
                            10  , 10  , 11  , 11  , 11  , 11  , 12  , 12  , 12  , 12  , 13  , 13  , 13  , 13  , 14  , 14  ,
                            14  , 14  , 14  , 15  , 15  , 15  , 15  , 15  , 16  , 16  , 16  , 16  , 16  , 17  , 17  , 17  ,
                            17  , 17  , 17  , 18  , 18  , 18  , 18  , 18  , 18  , 19  , 19  , 19  , 19  , 19  , 19  , 20  ,
                            20  , 20  , 20  , 20  , 20  , 20  , 21  , 21  , 21  , 21  , 21  , 21  , 21  , 22  , 22  , 22  ,
                            22  , 22  , 22  , 22  , 22  , 23  , 23  , 23  , 23  , 23  , 23  , 23  , 23  , 24  , 24  , 24  ,
                            24  , 24  , 24  , 24  , 24  , 25  , 25  , 25  , 25  , 25  , 25  , 25  , 25  , 26  , 26  , 26  ,
                            26  , 26  , 26  , 26  , 26  , 26  , 27  , 27  , 27  , 27  , 27  , 27  , 27  , 27  , 27  , 27  ,
                        },
                    },
                },
                {
                    4096  ,  /// region
                    {
                        {
                            3   , 4   , 6   , 7   , 7   , 8   , 9   , 10  , 10  , 11  , 11  , 12  , 12  , 13  , 13  , 14  ,
                            14  , 14  , 15  , 15  , 16  , 16  , 16  , 17  , 17  , 17  , 18  , 18  , 18  , 19  , 19  , 19  ,
                            19  , 20  , 20  , 20  , 21  , 21  , 21  , 21  , 22  , 22  , 22  , 22  , 23  , 23  , 23  , 23  ,
                            24  , 24  , 24  , 24  , 25  , 25  , 25  , 25  , 26  , 26  , 26  , 26  , 26  , 27  , 27  , 27  ,
                            27  , 27  , 28  , 28  , 28  , 28  , 28  , 29  , 29  , 29  , 29  , 29  , 30  , 30  , 30  , 30  ,
                            30  , 31  , 31  , 31  , 31  , 31  , 31  , 32  , 32  , 32  , 32  , 32  , 33  , 33  , 33  , 33  ,
                            33  , 33  , 34  , 34  , 34  , 34  , 34  , 34  , 35  , 35  , 35  , 35  , 35  , 35  , 36  , 36  ,
                            36  , 36  , 36  , 36  , 36  , 37  , 37  , 37  , 37  , 37  , 37  , 38  , 38  , 38  , 38  , 38  ,
                        },
                    },
                },
                {
                    8192  ,  /// region
                    {
                        {
                            1   , 4   , 6   , 8   , 9   , 10  , 11  , 13  , 14  , 15  , 15  , 16  , 17  , 18  , 19  , 19  ,
                            20  , 21  , 22  , 22  , 23  , 23  , 24  , 25  , 25  , 26  , 26  , 27  , 27  , 28  , 29  , 29  ,
                            30  , 30  , 31  , 31  , 32  , 32  , 32  , 33  , 33  , 34  , 34  , 35  , 35  , 36  , 36  , 36  ,
                            37  , 37  , 38  , 38  , 38  , 39  , 39  , 40  , 40  , 40  , 41  , 41  , 41  , 42  , 42  , 43  ,
                            43  , 43  , 44  , 44  , 44  , 45  , 45  , 45  , 46  , 46  , 46  , 47  , 47  , 47  , 48  , 48  ,
                            48  , 49  , 49  , 49  , 50  , 50  , 50  , 51  , 51  , 51  , 51  , 52  , 52  , 52  , 53  , 53  ,
                            53  , 54  , 54  , 54  , 54  , 55  , 55  , 55  , 56  , 56  , 56  , 56  , 57  , 57  , 57  , 57  ,
                            58  , 58  , 58  , 59  , 59  , 59  , 59  , 60  , 60  , 60  , 60  , 61  , 61  , 61  , 61  , 62  ,
                        },
                    },
                },
                {
                    16384 ,  /// region
                    {
                        {
                            5   , 9   , 11  , 13  , 15  , 17  , 18  , 19  , 20  , 22  , 23  , 24  , 25  , 26  , 27  , 27  ,
                            28  , 29  , 30  , 31  , 32  , 32  , 33  , 34  , 34  , 35  , 36  , 36  , 37  , 38  , 38  , 39  ,
                            40  , 40  , 41  , 41  , 42  , 43  , 43  , 44  , 44  , 45  , 45  , 46  , 46  , 47  , 47  , 48  ,
                            48  , 49  , 49  , 50  , 50  , 51  , 51  , 52  , 52  , 53  , 53  , 53  , 54  , 54  , 55  , 55  ,
                            56  , 56  , 56  , 57  , 57  , 58  , 58  , 59  , 59  , 59  , 60  , 60  , 61  , 61  , 61  , 62  ,
                            62  , 62  , 63  , 63  , 64  , 64  , 64  , 65  , 65  , 65  , 66  , 66  , 67  , 67  , 67  , 68  ,
                            68  , 68  , 69  , 69  , 69  , 70  , 70  , 70  , 71  , 71  , 71  , 72  , 72  , 72  , 73  , 73  ,
                            73  , 74  , 74  , 74  , 75  , 75  , 75  , 76  , 76  , 76  , 77  , 77  , 77  , 77  , 78  , 78  ,
                        },
                    },
                },
                {
                    32768 ,  /// region
                    {
                        {
                            7   , 12  , 16  , 18  , 21  , 23  , 25  , 27  , 28  , 30  , 32  , 33  , 34  , 36  , 37  , 38  ,
                            40  , 41  , 42  , 43  , 44  , 45  , 46  , 47  , 48  , 49  , 50  , 51  , 52  , 53  , 54  , 55  ,
                            56  , 56  , 57  , 58  , 59  , 60  , 60  , 61  , 62  , 63  , 63  , 64  , 65  , 66  , 66  , 67  ,
                            68  , 68  , 69  , 70  , 71  , 71  , 72  , 72  , 73  , 74  , 74  , 75  , 76  , 76  , 77  , 78  ,
                            78  , 79  , 79  , 80  , 81  , 81  , 82  , 82  , 83  , 83  , 84  , 85  , 85  , 86  , 86  , 87  ,
                            87  , 88  , 88  , 89  , 89  , 90  , 90  , 91  , 91  , 92  , 93  , 93  , 94  , 94  , 95  , 95  ,
                            96  , 96  , 97  , 97  , 97  , 98  , 98  , 99  , 99  , 100 , 100 , 101 , 101 , 102 , 102 , 103 ,
                            103 , 104 , 104 , 104 , 105 , 105 , 106 , 106 , 107 , 107 , 108 , 108 , 108 , 109 , 109 , 110 ,
                        },
                    },
                },
                {
                    65536 ,  /// region
                    {
                        {
                            13  , 20  , 25  , 29  , 32  , 35  , 37  , 40  , 42  , 44  , 46  , 48  , 50  , 52  , 54  , 55  ,
                            57  , 59  , 60  , 62  , 63  , 65  , 66  , 67  , 69  , 70  , 71  , 72  , 74  , 75  , 76  , 77  ,
                            78  , 79  , 81  , 82  , 83  , 84  , 85  , 86  , 87  , 88  , 89  , 90  , 91  , 92  , 93  , 94  ,
                            95  , 96  , 97  , 98  , 98  , 99  , 100 , 101 , 102 , 103 , 104 , 105 , 105 , 106 , 107 , 108 ,
                            109 , 109 , 110 , 111 , 112 , 113 , 113 , 114 , 115 , 116 , 116 , 117 , 118 , 119 , 119 , 120 ,
                            121 , 122 , 122 , 123 , 124 , 125 , 125 , 126 , 127 , 127 , 128 , 129 , 129 , 130 , 131 , 131 ,
                            132 , 133 , 133 , 134 , 135 , 135 , 136 , 137 , 137 , 138 , 138 , 139 , 140 , 140 , 141 , 142 ,
                            142 , 143 , 143 , 144 , 145 , 145 , 146 , 146 , 147 , 148 , 148 , 149 , 149 , 150 , 151 , 151 ,
                        },
                    },
                },
                {
                    131072,  /// region
                    {
                        {
                            30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                            88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                            116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                            137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                            156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                            172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                            186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                            200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                        },
                    },
                },
                {
                    262144,  /// region
                    {
                        {
                            30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                            88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                            116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                            137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                            156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                            172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                            186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                            200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                        },
                    },
                },
                {
                    524288,  /// region
                    {
                        {
                            30  , 39  , 45  , 50  , 55  , 58  , 62  , 65  , 68  , 71  , 74  , 76  , 79  , 81  , 83  , 86  ,
                            88  , 90  , 92  , 94  , 96  , 98  , 99  , 101 , 103 , 105 , 106 , 108 , 110 , 111 , 113 , 114 ,
                            116 , 117 , 119 , 120 , 122 , 123 , 124 , 126 , 127 , 129 , 130 , 131 , 132 , 134 , 135 , 136 ,
                            137 , 139 , 140 , 141 , 142 , 143 , 145 , 146 , 147 , 148 , 149 , 150 , 151 , 153 , 154 , 155 ,
                            156 , 157 , 158 , 159 , 160 , 161 , 162 , 163 , 164 , 165 , 166 , 167 , 168 , 169 , 170 , 171 ,
                            172 , 173 , 174 , 175 , 176 , 177 , 177 , 178 , 179 , 180 , 181 , 182 , 183 , 184 , 185 , 186 ,
                            186 , 187 , 188 , 189 , 190 , 191 , 192 , 192 , 193 , 194 , 195 , 196 , 197 , 197 , 198 , 199 ,
                            200 , 201 , 201 , 202 , 203 , 204 , 205 , 205 , 206 , 207 , 208 , 208 , 209 , 210 , 211 , 212 ,
                        },
                    },
                },
            },
        },
    },
    /*
    *
    * sde
    *
    */
    {
        0     ,  ///sdeBypass
        1     ,  /// sdeTuneEnable
        0     ,  /// sdeNegEn
        1024  ,  /// sdeBrightness
        1024  ,  /// sdeSaturation
        0     ,  /// sdeHue
        0     ,  /// sdeClipYLow
        0     ,  /// sdeClipYHigh
        // 1024  ,  /// sdeContrastY
        1024  ,  /// sdeContrastU
        1024  ,  /// sdeContrastV
        0     ,  /// optype

        ///manual 
        {
            0     ,  /// sdeContrastY
            0     ,  /// sdeSatRatioU
            0     ,  /// sdeSatRatioV
        },
        /*
        *
        * sdeLuxInterpTab
        *
        */
       {
            {
                10    ,  /// validSize
                {
                    /// [0]lux
                    /// [1]sdeContrastY
                    /// 0     1
                    {50    , {1080 }},
                    {100   , {1080 }},
                    {150   , {1080 }},
                    {200   , {1050 }},
                    {250   , {1050 }},
                    {300   , {1080 }},
                    {350   , {1080 }},
                    {400   , {1080 }},
                    {450   , {1080 }},
                    {500   , {1080 }},
                },
            },
            /*
            *
            * sdeGainSwitchTab
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]sdeSatRatioU
                    /// [2]sdeSatRatioV
                    /// 0          1      2
                    {   1 * 1024, {1024 , 1024 }},
                    {   2 * 1024, {1024 , 1024 }},
                    {   4 * 1024, {1024 , 1024 }},
                    {   8 * 1024, {1024 , 1024 }},
                    {  16 * 1024, {1024 , 1024 }},
                    {  32 * 1024, {1024 , 1024 }},
                    {  64 * 1024, {1024 , 1024 }},
                    { 128 * 1024, {1024 , 1024 }},
                    { 256 * 1024, {1024 , 1024 }},
                    { 512 * 1024, {1024 , 1024 }},
                },
            },
             /*
            *
            * sdeGainSwitchTabHot
            *
            */
            {
                10    ,  /// validSize
                {
                    /// [0]gain
                    /// [1]sdeSatRatioU
                    /// [2]sdeSatRatioV
                    /// 0          1      2
                    {   1 * 1024, {0 , 0 }},
                    {   2 * 1024, {0 , 0 }},
                    {   4 * 1024, {0 , 0 }},
                    {   8 * 1024, {0 , 0 }},
                    {  16 * 1024, {0 , 0 }},
                    {  32 * 1024, {0 , 0 }},
                    {  64 * 1024, {0 , 0 }},
                    { 128 * 1024, {0 , 0 }},
                    { 256 * 1024, {0 , 0 }},
                    { 512 * 1024, {0 , 0 }},
                },
            },
       },
    },
    /*
    *
    * rir
    *
    */
    {
        0     ,  /// rirTuneEnable
        0     ,  /// rirDirMeanEn
        0     ,  /// rirGradFilterEn
        0     ,  /// rirInArray
        0     ,  /// rirGradMeanThd1
        0     ,  /// rirGradMeanThd2
        0     ,  /// rirGradVarThd1
        0     ,  /// rirGradVarThd2
        0     ,  /// rirGradSimVar
        0     ,  /// rirOverExpEn
        0     ,  /// rirOverExpThd1
        0     ,  /// rirOverExpThd2
        0     ,  /// rirOverExpRGain
        0     ,  /// rirOverExpBGain
        0     ,  /// rirOverExpDesatStr
        0     ,  /// rirOverExpDifHueMin
        0     ,  /// rirBlcInEn
        0     ,  /// rirBlcOutEn
        0     ,  /// rirDebugMode
    },
    /*
    *
    * cac
    *
    */
    {
        /*
        *
        * cacGainInterpTab
        *
        */
        {
            10    ,  /// validSize
            {
                /// [0]gain
                /// [1]cacLutStr
                /// 0          1
                {   1 * 1024, {0    }},
                {   2 * 1024, {0    }},
                {   4 * 1024, {0    }},
                {   8 * 1024, {0    }},
                {  16 * 1024, {0    }},
                {  32 * 1024, {0    }},
                {  64 * 1024, {0    }},
                { 128 * 1024, {0    }},
                { 256 * 1024, {0    }},
                { 512 * 1024, {0    }},
            },
        },
    },
},
/*
*
* reserved
*
*/
{
    {
        2   , 0   , 2   , 1   , 0   , 6   , 0   , 1   , 0   , 0   ,
    },
},
#endif
