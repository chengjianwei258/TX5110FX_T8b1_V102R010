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

#ifndef __OS02N10_SENSOR_H__
#define __OS02N10_SENSOR_H__

#include "sensor_common.h"
#include "log_utils.h"

isp_ret_t os02n10_Fill_Exposure_Reg(sensor_apply_exp_param_t * pExpParam, drv_regs_array_info_t * pRegInfo);


#define DATA_RATE        (720)    //720   186
#define FRAME_RATE		 (125)
//date_rate 改为186需要把\libs\isp\lin_i5_ts\system\src\custom\sensor\os02n10路径下aux1_csi2d.h 中hsd_time改为0xf00

#if DATA_RATE == 720
	#if FRAME_RATE == 15
	#define FRAME_LENTH             (2601)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (2601-9)//(2205 - 9)
	#elif FRAME_RATE == 14
	#define FRAME_LENTH             (2787)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (2787-9)//(2205 - 9)
	#elif FRAME_RATE == 13
	#define FRAME_LENTH             (3002)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (3002-9)//(2205 - 9)
	#elif FRAME_RATE == 125
    #define FRAME_LENTH             (2647)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (2647-9)//(2205 - 9)
	#elif FRAME_RATE == 12
    #define FRAME_LENTH             (3253)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (3253-9)//(2205 - 9)
	#elif FRAME_RATE == 10
	#define FRAME_LENTH             (3903)//(2205):15  (4136):8  (3308):10  (3903):852M 10
    #define MAX_INTEGRATION_TIME    (3903-9)//(2205 - 9)
	#endif
    #define LINE_TIME               (124362)//(123790)
	#define LINK_FREQ               (720.00f)
#elif DATA_RATE == 186
    #define FRAME_LENTH             (1140)
    #define MAX_INTEGRATION_TIME    (1140 - 8)
    #define LINE_TIME               (239532)
	#define LINK_FREQ               (186.00f)
#endif

#if DATA_RATE == 720
/*
@@ OS02N10_MCLK=24M_1920_1080_MIPI_2LANE_720Mbps lane_Linear_raw10_15fps_Darren.lai_20240905
;#1  DB版本：OS02N10_R1A_AE03
;#2  注释备注：I2C地址为0x78写入有效寄存器,;后面为注释，可忽略
;#3  更新内容：++更新帧率---Darren.lai+2024.09.05
;#4  Sensor info内容：
;customer name:
;Project MP date: 2024.09.05
;Sensor name: OS02N10
;Input clock frequency: 24MHz
;Image output size: 1920x1080
;Frame rate: 15fps
;Linear or HDR format and Bit depth: linear 10bit
;HDR mode: NA
;Interface, lane numbers and data rate: MIPI, 2lane, 720Mbps/lane
;Backend platform name and type:清微5112CV300
;Tline=272*2/18=30.222 ROW_CLK=18M HTS=272 VTS=2205 FPS=18*1000000/272/2/2205=15.006
*/

static drv_sensor_reg_info_t  os02n10_1080P_setting[] =
{	
	{ .regAddr=0xfc, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xba, .regData= 0x02, .delayUs=0 },
	{ .regAddr=0xfd, .regData= 0x00, .delayUs=0 },
	// { .regAddr=0x07, .regData= 0x00, .delayUs=0 }, //0x00 mpll-720m   0x00 mpll-852m
	// { .regAddr=0x08, .regData= 0x47, .delayUs=0 }, //0x1e             0x47 
	// { .regAddr=0x09, .regData= 0x01, .delayUs=0 }, //0x00             0x01
	{ .regAddr=0xb1, .regData= 0x14, .delayUs=0 }, //;0x14:dpll 480m  0x18:dpll 576m
	{ .regAddr=0xba, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x1a, .regData= 0x00, .delayUs=0 }, //;disable dvp
	{ .regAddr=0x1b, .regData= 0x03, .delayUs=0 },

	{ .regAddr=0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x0e, .regData= 0x04, .delayUs=0 }, //;exp_h
	{ .regAddr=0x0f, .regData= 0x40, .delayUs=0 }, //;exp_l
	#if FRAME_RATE == 15
	{ .regAddr=0x14, .regData= 0x05, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0xd4, .delayUs=0 },
	#elif FRAME_RATE == 14
	{ .regAddr=0x14, .regData= 0x06, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0x8e, .delayUs=0 },
	#elif FRAME_RATE == 13
	{ .regAddr=0x14, .regData= 0x07, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0x65, .delayUs=0 },
	#elif FRAME_RATE == 125
	{ .regAddr=0x14, .regData= 0x06, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0x02, .delayUs=0 },
	#elif FRAME_RATE == 12
	{ .regAddr=0x14, .regData= 0x08, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0x60, .delayUs=0 },
	#elif FRAME_RATE == 10
	{ .regAddr=0x14, .regData= 0x0a, .delayUs=0 }, //15f:0x0448, 10f:0x0897, 8f:0x0bd3 852M-10f:0x0aea
	{ .regAddr=0x15, .regData= 0xea, .delayUs=0 },
	#endif
	{ .regAddr=0x24, .regData= 0x10, .delayUs=0 }, //;again
	{ .regAddr=0x2f, .regData= 0x30, .delayUs=0 },
	{ .regAddr=0xfe, .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x2b, .regData= 0xff, .delayUs=0 }, //;col_cap
	{ .regAddr=0x30, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x31, .regData= 0x16, .delayUs=0 }, //;rowsg_toggle
	{ .regAddr=0x32, .regData= 0x25, .delayUs=0 },
	{ .regAddr=0x33, .regData= 0xfb, .delayUs=0 }, //;[5]cms
	{ .regAddr=0xfd, .regData= 0x01, .delayUs=0 }, //;timing
	{ .regAddr=0x50, .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x51, .regData= 0x07, .delayUs=0 },
	{ .regAddr=0x52, .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x53, .regData= 0x05, .delayUs=0 },
	{ .regAddr=0x57, .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x66, .regData= 0x04, .delayUs=0 }, //;0c
	{ .regAddr=0x6d, .regData= 0x58, .delayUs=0 }, //;sig_clamp start
	{ .regAddr=0x77, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x79, .regData= 0x32, .delayUs=0 },
	{ .regAddr=0x7c, .regData= 0x01, .delayUs=0 }, //;04
	{ .regAddr=0x90, .regData= 0x3b, .delayUs=0 },
	{ .regAddr=0x91, .regData= 0x0b, .delayUs=0 }, //;08
	{ .regAddr=0x92, .regData= 0x18, .delayUs=0 },
	{ .regAddr=0x95, .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x99, .regData= 0x05, .delayUs=0 }, //;dac-samp
	{ .regAddr=0xaa, .regData= 0x0e, .delayUs=0 }, //;0c
	{ .regAddr=0xab, .regData= 0x0c, .delayUs=0 },
	{ .regAddr=0xac, .regData= 0x10, .delayUs=0 }, //;0e
	{ .regAddr=0xad, .regData= 0x10, .delayUs=0 },
	{ .regAddr=0xae, .regData= 0x20, .delayUs=0 }, //;24
	{ .regAddr=0xb0, .regData= 0x0e, .delayUs=0 }, //;0d
	{ .regAddr=0xb1, .regData= 0x0f, .delayUs=0 },
	{ .regAddr=0xb2, .regData= 0x1a, .delayUs=0 }, //;1a
	{ .regAddr=0xb3, .regData= 0x1c, .delayUs=0 },

	{ .regAddr=0xfd, .regData= 0x00, .delayUs=0 }, //;fix reg bug
	{ .regAddr=0xb0, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xb1, .regData= 0x14, .delayUs=0 },
	{ .regAddr=0xb2, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xb3, .regData= 0x10, .delayUs=0 },

	{ .regAddr=0xfd, .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x08, .regData= 0x00, .delayUs=0 }, //;01
	{ .regAddr=0x09, .regData= 0x20, .delayUs=0 }, //;cc ob select col
	{ .regAddr=0x0a, .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x0b, .regData= 0x80, .delayUs=0 }, //;n2p
	{ .regAddr=0x11, .regData= 0x40, .delayUs=0 }, //;41 ;41 ;target
	{ .regAddr=0x12, .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x13, .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x14, .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x17, .regData= 0x72, .delayUs=0 }, //;68;60 ;blc exp coe
	{ .regAddr=0x18, .regData= 0x6f, .delayUs=0 }, //;68;60
	{ .regAddr=0x19, .regData= 0x70, .delayUs=0 }, //;68;60
	{ .regAddr=0x1a, .regData= 0x6f, .delayUs=0 }, //;68;60
	{ .regAddr=0x1b, .regData= 0xc0, .delayUs=0 }, //;blc dc limit lsb
	{ .regAddr=0x1d, .regData= 0x01, .delayUs=0 }, //;blc_dc_limit en
	{ .regAddr=0x1f, .regData= 0x80, .delayUs=0 },
	{ .regAddr=0x20, .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x21, .regData= 0x80, .delayUs=0 },
	{ .regAddr=0x22, .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x23, .regData= 0x88, .delayUs=0 },
	{ .regAddr=0x4b, .regData= 0x06, .delayUs=0 },
	{ .regAddr=0x0e, .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x58, .regData= 0x7b, .delayUs=0 }, //;79;59 ;blc en
	{ .regAddr=0x59, .regData= 0x97, .delayUs=0 }, //;17 ;08 ;auto
	{ .regAddr=0x5a, .regData= 0x32, .delayUs=0 }, //;blc dc limit msb
	//;;ble improve
	{ .regAddr=0xfd, .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x24, .regData= 0x00, .delayUs=0 }, //;03
	{ .regAddr=0x4c, .regData= 0x7a, .delayUs=0 }, //;7b ;00 ;01 ;b
	{ .regAddr=0x4d, .regData= 0x7a, .delayUs=0 }, //;00 ;00 ;r
	{ .regAddr=0x4e, .regData= 0x7d, .delayUs=0 }, //;7c ;00 ;01 ;gr
	{ .regAddr=0x4f, .regData= 0x7a, .delayUs=0 }, //;00 ;00 ;gb

	{ .regAddr=0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x5f, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x30, .regData= 0x10, .delayUs=0 },

	{ .regAddr=0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x13, .regData= 0xbe, .delayUs=0 },// ;icomp1 5.64u
	{ .regAddr=0x14, .regData= 0x02, .delayUs=0 },//;bitline current 
	{ .regAddr=0x4c, .regData= 0x24, .delayUs=0 }, //;bit3 osc off
	{ .regAddr=0xb6, .regData= 0x00, .delayUs=0 }, //;reg psnc on
	{ .regAddr=0xb7, .regData= 0x08, .delayUs=0 }, //;ncp lp op en 
	{ .regAddr=0xb9, .regData= 0xd6, .delayUs=0 },//;d5 ;[7]dac 8bit, [6]dac 2x current
	{ .regAddr=0xc6, .regData= 0x95, .delayUs=0 },//;a5;c5 ;vlow 1.3
	{ .regAddr=0xc7, .regData= 0x77, .delayUs=0 },//;aa;bsun sig 2x 1x
	{ .regAddr=0xc9, .regData= 0x22, .delayUs=0 },//;66 ;bsun rst 2x, 1x 1.92V
	{ .regAddr=0xca, .regData= 0x32, .delayUs=0 },//;22;66 ;bsun rst 2x, 1x 1.92V
	{ .regAddr=0xd7, .regData= 0xaa, .delayUs=0 },//;6a
	{ .regAddr=0xbc, .regData= 0x1f, .delayUs=0 }, //;bc~d1 psnc
	{ .regAddr=0xbd, .regData= 0x60, .delayUs=0 },
	{ .regAddr=0xbe, .regData= 0x78, .delayUs=0 },
	{ .regAddr=0xbf, .regData= 0xa5, .delayUs=0 },
	{ .regAddr=0xcb, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xcc, .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xce, .regData= 0x20, .delayUs=0 },
	{ .regAddr=0xcf, .regData= 0x3f, .delayUs=0 },
	{ .regAddr=0xd0, .regData= 0x76, .delayUs=0 },
	{ .regAddr=0xd1, .regData= 0xec, .delayUs=0 },

	{ .regAddr=0xfd, .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x1b, .regData= 0x01, .delayUs=0 }, //;00 ;[0]=0 dpc off, =1 dpc on

	{ .regAddr=0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x3c, .regData= 0x04, .delayUs=0 }, //;vb_psv_exp_h
	{ .regAddr=0x3d, .regData= 0x68, .delayUs=0 }, //vb_psv_exp_l
	{ .regAddr=0x3e, .regData= 0x04, .delayUs=0 }, //;0d;04; vb_psv_fl_h
	{ .regAddr=0x3f, .regData= 0x55, .delayUs=0 }, //;bb;80; vb_psv_fl_h

	//;;digital windowing
	{ .regAddr=0xfd , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x01 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x02 , .regData= 0x07, .delayUs=0 },
	{ .regAddr=0x03 , .regData= 0x88, .delayUs=0 },
	{ .regAddr=0x05 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x06 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x07 , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x1e , .regData= 0xff, .delayUs=0 }, //default:0x0f [7:6]d-lane emphasis ctrl [5:4]clk lane emphasis ctrl [3:2]d-lane vod [1:0]clk-lane vod
	{ .regAddr=0x1f , .regData= 0x05, .delayUs=0 }, //default:0x01 [2]LP_driver low power slew rate adjust 0:min 1:max [1:0]LP level 00:1.0v 01:1.18v 10:1.25v 11:1.33v
	{ .regAddr=0x1d , .regData= 0xa1, .delayUs=0 }, //;[5]mipi pwdn sel
	{ .regAddr=0x21 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x24 , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x27 , .regData= 0x07, .delayUs=0 }, //;mipi output size
	{ .regAddr=0x28 , .regData= 0x88, .delayUs=0 }, //88
	{ .regAddr=0x29 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x2a , .regData= 0x40, .delayUs=0 }, //40
	{ .regAddr=0x2d , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x2e , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x2f , .regData= 0x0c, .delayUs=0 },
	{ .regAddr=0x31 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x32 , .regData= 0x1a, .delayUs=0 },
	{ .regAddr=0x33 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x34 , .regData= 0x05, .delayUs=0 },//;02
	{ .regAddr=0x3f , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x40 , .regData= 0x94, .delayUs=0 },
	//{ .regAddr=0x23 , .regData= 0x01, .delayUs=0 }, //;mipi en

	//;;;;;
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0xfb , .regData= 0x03, .delayUs=0 }, //;fast exp mode

    //{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
    //{ .regAddr=0x12 , .regData= 0x03, .delayUs=0 }, //;mirror and flip
};

static drv_sensor_reg_info_t  os02n10_1080P_syncSetting[] = {
    //master
    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x1a , .regData= 0x12, .delayUs=0 },
    { .regAddr=0x52 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xe7 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xd0 , .regData= 0x80, .delayUs=0 },
    { .regAddr=0xd3 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xd6 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd7 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd8 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd9 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xda , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xdb , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd0 , .regData= 0x76, .delayUs=0 },
    { .regAddr=0xd3 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd4 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd5 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd6 , .regData= 0xaa, .delayUs=0 },
    { .regAddr=0xd7 , .regData= 0xaa, .delayUs=0 },
    { .regAddr=0xd8 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd9 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xda , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xdb , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    //{ .regAddr=0x23 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xfb , .regData= 0x03, .delayUs=0 },
};

#elif 1 == 186
/*
@@ OS02N10_MCLK=24M_1924_1084_MIPI_2LANE_186Mbps lane_Linear_raw10_15fps_Darren.lai_20241210

;#1  DB版本：OS02N10_R1A_AE03_V13
;Sensor name: OS02N10
;Input clock frequency: 24MHz
;Image output size: 1924x1084
;Frame rate: 15fps
;Linear or HDR format and Bit depth: linear 10bit
;HDR mode: NA
;Interface, lane numbers and data rate: MIPI, 2lane, 186Mbps/lane
;Backend platform name and type:清微5112CV300
;Tline=272*2/18=30.222 ROW_CLK=9.3M HTS=272 VTS=1140 FPS=9.3*1000000/272/2/1140=14.996
*/
static drv_sensor_reg_info_t  os02n10_1080P_setting[] =
{	
	{ .regAddr=0xfc , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xba , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xb1 , .regData= 0x14, .delayUs=0 }, //;dpll 480m
	{ .regAddr=0xba , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x1a , .regData= 0x00, .delayUs=0 }, //;disable dvp
	{ .regAddr=0x1b , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x0e , .regData= 0x02, .delayUs=0 }, //;exp_h
	{ .regAddr=0x0f , .regData= 0x49, .delayUs=0 }, //;exp_l
	{ .regAddr=0x15 , .regData= 0x20, .delayUs=0 }, //;
	{ .regAddr=0x24 , .regData= 0x10, .delayUs=0 }, //;again
	{ .regAddr=0x2f , .regData= 0x30, .delayUs=0 },
	{ .regAddr=0xfe , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x2b , .regData= 0xff, .delayUs=0 }, //;col_cap
	{ .regAddr=0x30 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x31 , .regData= 0x16, .delayUs=0 },//;rowsg_toggle
	{ .regAddr=0x32 , .regData= 0x25, .delayUs=0 },
	{ .regAddr=0x33 , .regData= 0xfb, .delayUs=0 }, //;[5]cms
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 }, //;timing
	{ .regAddr=0x50 , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x51 , .regData= 0x07, .delayUs=0 },
	{ .regAddr=0x52 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x53 , .regData= 0x05, .delayUs=0 },
	{ .regAddr=0x57 , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x66 , .regData= 0x04, .delayUs=0 },//;0c
	{ .regAddr=0x6d , .regData= 0x58, .delayUs=0 }, //;sig_clamp start
	{ .regAddr=0x77 , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x79 , .regData= 0x32, .delayUs=0 },
	{ .regAddr=0x7c , .regData= 0x01, .delayUs=0 },//;04
	{ .regAddr=0x90 , .regData= 0x3b, .delayUs=0 },
	{ .regAddr=0x91 , .regData= 0x0b, .delayUs=0 },//;08
	{ .regAddr=0x92 , .regData= 0x18, .delayUs=0 },
	{ .regAddr=0x95 , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x99 , .regData= 0x05, .delayUs=0 },//;dac-samp
	{ .regAddr=0xaa , .regData= 0x0e, .delayUs=0 },//;0c
	{ .regAddr=0xab , .regData= 0x0c, .delayUs=0 },
	{ .regAddr=0xac , .regData= 0x10, .delayUs=0 },//;0e
	{ .regAddr=0xad , .regData= 0x10, .delayUs=0 },
	{ .regAddr=0xae , .regData= 0x20, .delayUs=0 },//;24
	{ .regAddr=0xb0 , .regData= 0x0e, .delayUs=0 },//;0d
	{ .regAddr=0xb1 , .regData= 0x0f, .delayUs=0 },
	{ .regAddr=0xb2 , .regData= 0x1a, .delayUs=0 },//;1a
	{ .regAddr=0xb3 , .regData= 0x1c, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 }, //;fix reg bug
	{ .regAddr=0xb0 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xb1 , .regData= 0x14, .delayUs=0 },
	{ .regAddr=0xb2 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xb3 , .regData= 0x10, .delayUs=0 },		 
	{ .regAddr=0xfd , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x08 , .regData= 0x00, .delayUs=0 },//;01
	{ .regAddr=0x09 , .regData= 0x20, .delayUs=0 },//;cc ob select col
	{ .regAddr=0x0a , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x0b , .regData= 0x80, .delayUs=0 }, //;n2p
	{ .regAddr=0x11 , .regData= 0x40, .delayUs=0 }, //;41 ;41 ;target
	{ .regAddr=0x12 , .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x13 , .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x14 , .regData= 0x40, .delayUs=0 }, //;41 ;41
	{ .regAddr=0x17 , .regData= 0x72, .delayUs=0 }, //;68;60 ;blc exp coe
	{ .regAddr=0x18 , .regData= 0x6f, .delayUs=0 }, //;68;60
	{ .regAddr=0x19 , .regData= 0x70, .delayUs=0 }, //;68;60
	{ .regAddr=0x1a , .regData= 0x6f, .delayUs=0 }, //;68;60
	{ .regAddr=0x1b , .regData= 0xc0, .delayUs=0 },//;blc dc limit lsb
	{ .regAddr=0x1d , .regData= 0x01, .delayUs=0 },//;blc_dc_limit en
	{ .regAddr=0x1f , .regData= 0x80, .delayUs=0 },
	{ .regAddr=0x20 , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x21 , .regData= 0x80, .delayUs=0 },
	{ .regAddr=0x22 , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x23 , .regData= 0x88, .delayUs=0 },
	{ .regAddr=0x4b , .regData= 0x06, .delayUs=0 },
	{ .regAddr=0x0e , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x58 , .regData= 0x7b, .delayUs=0 }, //;79;59 ;blc en
	{ .regAddr=0x59 , .regData= 0x97, .delayUs=0 }, //;08 ;auto
	{ .regAddr=0x5a , .regData= 0x32, .delayUs=0 }, //;blc dc limit msb
	//;;ble improve
	{ .regAddr=0xfd , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x24 , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x4c , .regData= 0x7a, .delayUs=0 }, //;7b ;00 ;01 ;b
	{ .regAddr=0x4d , .regData= 0x7a, .delayUs=0 }, //;00 ;00 ;r
	{ .regAddr=0x4e , .regData= 0x7d, .delayUs=0 }, //;7c ;00 ;01 ;gr
	{ .regAddr=0x4f , .regData= 0x7a, .delayUs=0 }, //;00 ;00 ;gb
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x5f , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x30 , .regData= 0x10, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x13 , .regData= 0xbe, .delayUs=0 }, //;icomp1 5.64u
	{ .regAddr=0x14 , .regData= 0x02, .delayUs=0 },//;bitline current 
	{ .regAddr=0x4c , .regData= 0x24, .delayUs=0 }, //;bit3 osc off
	{ .regAddr=0xb6 , .regData= 0x00, .delayUs=0 }, //;reg psnc on
	{ .regAddr=0xb7 , .regData= 0x08, .delayUs=0 }, //;ncp lp op en 
	{ .regAddr=0xb9 , .regData= 0xd6, .delayUs=0 },//;d5 ;[7]dac 8bit, [6]dac 2x current
	{ .regAddr=0xc6 , .regData= 0x95, .delayUs=0 },//;a5;c5 ;vlow 1.
	{ .regAddr=0xc7 , .regData= 0x77, .delayUs=0 },//;aa;bsun sig 2x 1x
	{ .regAddr=0xc9 , .regData= 0x22, .delayUs=0 },//;66 ;bsun rst 2x, 1x 1.92V
	{ .regAddr=0xca , .regData= 0x32, .delayUs=0 },//;22;66 ;bsun rst 2x, 1x 1.92V
	{ .regAddr=0xd7 , .regData= 0xaa, .delayUs=0 },//;6a
	{ .regAddr=0xbc , .regData= 0x1f, .delayUs=0 }, //;bc~d1 psnc
	{ .regAddr=0xbd , .regData= 0x60, .delayUs=0 },
	{ .regAddr=0xbe , .regData= 0x78, .delayUs=0 },
	{ .regAddr=0xbf , .regData= 0xa5, .delayUs=0 },
	{ .regAddr=0xcb , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xcc , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0xce , .regData= 0x20, .delayUs=0 },
	{ .regAddr=0xcf , .regData= 0x3f, .delayUs=0 },
	{ .regAddr=0xd0 , .regData= 0x76, .delayUs=0 },
	{ .regAddr=0xd1 , .regData= 0xec, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x08 , .regData= 0x1f, .delayUs=0 },
	{ .regAddr=0x09 , .regData= 0x01, .delayUs=0 },// ;00
	{ .regAddr=0xb1 , .regData= 0x0a, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x1b , .regData= 0x01, .delayUs=0 }, //;00 ;[0]=0 dpc off, =1 dpc on
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0x3c , .regData= 0x04, .delayUs=0 },// ;vb_psv_exp_h
	{ .regAddr=0x3d , .regData= 0x68, .delayUs=0 },//; vb_psv_exp_l
	{ .regAddr=0x3e , .regData= 0x04, .delayUs=0 },// ;0d;04; vb_psv_fl_h
	{ .regAddr=0x3f , .regData= 0x75, .delayUs=0 },// ;55 ;bb;80; vb_psv_fl_h
	//;;digital windowing
	{ .regAddr=0xfd , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x01 , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x02 , .regData= 0x07, .delayUs=0 },
	{ .regAddr=0x03 , .regData= 0x84, .delayUs=0 },
	{ .regAddr=0x05 , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x06 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x07 , .regData= 0x3c, .delayUs=0 },
	{ .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
	{ .regAddr=0x1e , .regData= 0x00, .delayUs=0 }, //default:0x0f [7:6]d-lane emphasis ctrl [5:4]clk lane emphasis ctrl [3:2]d-lane vod [1:0]clk-lane vod
	{ .regAddr=0x1f , .regData= 0x05, .delayUs=0 }, //default:0x01 [2]LP_driver low power slew rate adjust 0:min 1:max [1:0]LP level 00:1.0v 01:1.18v 10:1.25v 11:1.33v
	{ .regAddr=0x1d , .regData= 0xa1, .delayUs=0 },// ;[5]mipi pwdn sel
	{ .regAddr=0x21 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x24 , .regData= 0x02, .delayUs=0 },
	{ .regAddr=0x27 , .regData= 0x07, .delayUs=0 }, //;mipi output size
	{ .regAddr=0x28 , .regData= 0x84, .delayUs=0 }, //88
	{ .regAddr=0x29 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x2a , .regData= 0x3c, .delayUs=0 }, //40
	{ .regAddr=0x2d , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x2e , .regData= 0x03, .delayUs=0 },
	{ .regAddr=0x2f , .regData= 0x0c, .delayUs=0 },
	{ .regAddr=0x31 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x32 , .regData= 0x1a, .delayUs=0 },
	{ .regAddr=0x33 , .regData= 0x04, .delayUs=0 },
	{ .regAddr=0x34 , .regData= 0x05, .delayUs=0 },//;02
	{ .regAddr=0x3f , .regData= 0x40, .delayUs=0 },
	{ .regAddr=0x40 , .regData= 0x94, .delayUs=0 },
	//{ .regAddr=0x23 , .regData= 0x01, .delayUs=0 }, //;mipi en

    //;;;;;
	{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
	{ .regAddr=0xfb , .regData= 0x03, .delayUs=0 }, //;fast exp mode 

    //{ .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
    //{ .regAddr=0x12 , .regData= 0x03, .delayUs=0 }, //;mirror and flip

    //master
    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x1a , .regData= 0x12, .delayUs=0 },
    { .regAddr=0x52 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xe7 , .regData= 0x01, .delayUs=0 },
    
    { .regAddr=0xfd , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xd0 , .regData= 0x80, .delayUs=0 },
    { .regAddr=0xd3 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xd6 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd7 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd8 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd9 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xda , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xdb , .regData= 0x00, .delayUs=0 },
    
    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd0 , .regData= 0x76, .delayUs=0 },
    { .regAddr=0xd3 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd4 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd5 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0xd6 , .regData= 0xaa, .delayUs=0 },
    { .regAddr=0xd7 , .regData= 0xaa, .delayUs=0 },
    { .regAddr=0xd8 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xd9 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xda , .regData= 0x00, .delayUs=0 },
    { .regAddr=0xdb , .regData= 0x00, .delayUs=0 },

    { .regAddr=0xfd , .regData= 0x00, .delayUs=0 },
    //{ .regAddr=0x23 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0xfb , .regData= 0x03, .delayUs=0 },
};
#endif
static drv_sensor_reg_info_t  os02n10_streamOn_setting[] =
{
	{ .regAddr = 0xfd, .regData = 0x00, .delayUs = 0 },
    { .regAddr = 0x23, .regData = 0x01, .delayUs = 0,},
};

static drv_sensor_reg_info_t  os02n10_streamOff_setting[] =
{
	{ .regAddr = 0xfd, .regData = 0x00, .delayUs = 0 },
	{ .regAddr = 0x23, .regData = 0x00, .delayUs = 0,},
	//{ .regAddr=0x0100, .regData= 0x00, .delayUs=500000 }, //500ms
};


static drv_sensor_exp_param_t os02n10_15fps_exparams =
{
    .maxIntegrationTime = MAX_INTEGRATION_TIME,//2205 - 9,  //1598,
    .minIntegrationTime = 32,
    .maxAnalogGain      = 64*1024,
    .minAnalogGain      = 1024,
    .lineTime           = LINE_TIME,//123790,//136533,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 1,
};
static drv_power_setting_t os02n10_power_up_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 50000}, /// 100ms
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 50000},
    //{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x04, .bitVal = 0x00, .delayUs = 50000}, /// 100ms
    //{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x04, .bitVal = 0x01, .delayUs = 50000}
};

static drv_power_setting_t os02n10_power_down_setting[] =
{
	{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 50000},
	{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 50000}
};

static sensor_drv_params_t os02n10_sensor_params =
{
    .sensorId     = 0x02,
    .sensorIdAddr = 0x03,
    .name         = "os02n10",
    .slaveInfo =
    {
        .hwType      = DRV_HW_I2C,
        .slaveAddr   = (0x7A >> 1),//(0x6C >> 1)
        .channel     = 0,
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
    },
    .powerUpSettings  =
    {
        .powerSetting = os02n10_power_up_setting,
        .size = sizeof(os02n10_power_up_setting) / sizeof(os02n10_power_up_setting[0]),
    },
    .powerDownSettings =
    {
        .powerSetting  = os02n10_power_down_setting,
        .size = sizeof(os02n10_power_down_setting) / sizeof(os02n10_power_down_setting[0]),
    },
    .activesize =
    {
        .width  = 1920,
        .height = 1080
    },
    .initSettings =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = NULL,
        .settingSize = 0,
    },
	.modeSettings[0] =
	{
		.maxFps = 15,
		.minFps = 5,
		.frameLength = FRAME_LENTH,//2205,
		.expLineMargin = 1,
		.dim =
		{
			.width  = 1920,
			.height = 1080,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_BYTE,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = os02n10_1080P_setting,
			.settingSize = sizeof(os02n10_1080P_setting) / sizeof (os02n10_1080P_setting[0]),
		},
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_BYTE,
			.direction   = DRV_DIRECTION_WRITE,
			.settings = os02n10_1080P_syncSetting,
			.settingSize = sizeof(os02n10_1080P_syncSetting) / sizeof (os02n10_1080P_syncSetting[0]),
		},
		.expParams   = &os02n10_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = LINK_FREQ,//720.00f,
		},
	},

    .streamOnSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = os02n10_streamOn_setting,
        .settingSize = sizeof(os02n10_streamOn_setting) / sizeof (os02n10_streamOn_setting[0]),
    },

    .streamOffSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE, 
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = os02n10_streamOff_setting,
        .settingSize = sizeof(os02n10_streamOff_setting) / sizeof (os02n10_streamOff_setting[0]),
    },

    .fill_exposure_reg = os02n10_Fill_Exposure_Reg,
};


sensor_drv_params_t* load_os02n10_sensor_driver(void);

#endif
