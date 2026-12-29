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

#ifndef __OS04L10_SENSOR_H__
#define __OS04L10_SENSOR_H__

#include "sensor_common.h"
#include "log_utils.h"
isp_ret_t os04l10_Fill_Hotlevel_Reg(drv_regs_array_info_t *, u32 *);
isp_ret_t os04l10_Fill_Exposure_Reg(sensor_apply_exp_param_t * pExpParam, drv_regs_array_info_t * pRegInfo);
//OS04L10 All-pixel scan CSI-2_2lane 24Mhz AD:10bit Output:10bit 704Mbps Master Mode 30.00fps Integration Time: Xx.xxms Gain:XdB vts = 1500 row time=22.22us
static drv_sensor_reg_info_t  os04l10_2560x1440_setting[] =
{
/*	{ .regAddr= 0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x36, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x36, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x20, .regData= 0x00, .delayUs=0 }, //enable soft reset

	{ .regAddr= 0xfd, .regData= 0x00, .delayUs=5000 }, //sleep 5  5
	{ .regAddr= 0x20, .regData= 0x01, .delayUs=0 },// disable soft reset
	{ .regAddr= 0x38, .regData= 0x15, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x31, .regData= 0x30, .delayUs=0 },

	{ .regAddr= 0x41, .regData= 0x14, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x2f, .regData= 0x02, .delayUs=0 },
	{ .regAddr= 0x37, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x39, .regData= 0x40, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x01, .delayUs=0 },

	{ .regAddr= 0x04, .regData= 0x02, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x01, .delayUs=0 },//VB-H
	{ .regAddr= 0x06, .regData= 0x24, .delayUs=0 },//VB-L
	{ .regAddr= 0x24, .regData= 0x30, .delayUs=0 },//ff
	{ .regAddr= 0x01, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x44, .regData= 0x81, .delayUs=0 },
	{ .regAddr= 0x47, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x48, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0xdb, .regData= 0x1f, .delayUs=0 },
	{ .regAddr= 0xdc, .regData= 0x1a, .delayUs=0 },

	{ .regAddr= 0xdf, .regData= 0xb5, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x50, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x51, .regData= 0x0a, .delayUs=0 },
	{ .regAddr= 0x52, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x53, .regData= 0x0e, .delayUs=0 },
	{ .regAddr= 0x54, .regData= 0x01, .delayUs=0 },

	{ .regAddr= 0x55, .regData= 0x0e, .delayUs=0 },
	{ .regAddr= 0x57, .regData= 0x10, .delayUs=0 },
	{ .regAddr= 0x5c, .regData= 0x3a, .delayUs=0 },
	{ .regAddr= 0x5e, .regData= 0x11, .delayUs=0 },
	{ .regAddr= 0x76, .regData= 0x1b, .delayUs=0 },
	{ .regAddr= 0x7c, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x7d, .regData= 0x3a, .delayUs=0 },
	{ .regAddr= 0x7f, .regData= 0x1a, .delayUs=0 },
	{ .regAddr= 0x90, .regData= 0xa1, .delayUs=0 },

	{ .regAddr= 0x91, .regData= 0x0f, .delayUs=0 },
	{ .regAddr= 0x92, .regData= 0x21, .delayUs=0 },
	{ .regAddr= 0x93, .regData= 0x24, .delayUs=0 },
	{ .regAddr= 0x94, .regData= 0x0f, .delayUs=0 },
	{ .regAddr= 0x95, .regData= 0x78, .delayUs=0 },
	{ .regAddr= 0x98, .regData= 0xa0, .delayUs=0 },
	{ .regAddr= 0xca, .regData= 0x42, .delayUs=0 },
	{ .regAddr= 0xcb, .regData= 0x48, .delayUs=0 },
	{ .regAddr= 0xcc, .regData= 0x42, .delayUs=0 },
	{ .regAddr= 0xcd, .regData= 0x52, .delayUs=0 },
	{ .regAddr= 0xce, .regData= 0x40, .delayUs=0 },

	{ .regAddr= 0xcf, .regData= 0x46, .delayUs=0 },
	{ .regAddr= 0xd0, .regData= 0x40, .delayUs=0 },
	{ .regAddr= 0xd1, .regData= 0x50, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x46, .regData= 0x77, .delayUs=0 },
	{ .regAddr= 0xdd, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xde, .regData= 0x3f, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x2b, .regData= 0x45, .delayUs=0 },
	{ .regAddr= 0x00, .regData= 0x0f, .delayUs=0 },
	{ .regAddr= 0x01, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x02, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x2a, .regData= 0xa2, .delayUs=0 },
	{ .regAddr= 0x29, .regData= 0x6f, .delayUs=0 },
	{ .regAddr= 0x1e, .regData= 0x11, .delayUs=0 },
	{ .regAddr= 0x1f, .regData= 0x11, .delayUs=0 },
	{ .regAddr= 0x1a, .regData= 0x15, .delayUs=0 },
	{ .regAddr= 0x1b, .regData= 0x2a, .delayUs=0 },
	{ .regAddr= 0x1c, .regData= 0x51, .delayUs=0 },
	{ .regAddr= 0x1d, .regData= 0x98, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x0c, .delayUs=0 },

	{ .regAddr= 0x08, .regData= 0x2c, .delayUs=0 },
	{ .regAddr= 0x12, .regData= 0xd8, .delayUs=0 },
	{ .regAddr= 0x13, .regData= 0x28, .delayUs=0 },
	{ .regAddr= 0x14, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x16, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x17, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x18, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x19, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x21, .regData= 0x86, .delayUs=0 },
	{ .regAddr= 0x22, .regData= 0x55, .delayUs=0 },
	{ .regAddr= 0x23, .regData= 0x77, .delayUs=0 },
	{ .regAddr= 0x2c, .regData= 0x99, .delayUs=0 },
	{ .regAddr= 0x2d, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0xc0, .regData= 0x04, .delayUs=0 },
	{ .regAddr= 0xc1, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0xc2, .regData= 0x02, .delayUs=0 },
	{ .regAddr= 0xc3, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0xc4, .regData= 0x69, .delayUs=0 },
	{ .regAddr= 0xc5, .regData= 0x6b, .delayUs=0 },
	{ .regAddr= 0xc6, .regData= 0x6c, .delayUs=0 },

	{ .regAddr= 0xc7, .regData= 0x6a, .delayUs=0 },
	{ .regAddr= 0xf0, .regData= 0x00, .delayUs=0 },//40
	{ .regAddr= 0xf1, .regData= 0x00, .delayUs=0 },//40
	{ .regAddr= 0xf2, .regData= 0x00, .delayUs=0 },//40
	{ .regAddr= 0xf3, .regData= 0x00, .delayUs=0 },//40
	{ .regAddr= 0xf4, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xf6, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xf7, .regData= 0xc0, .delayUs=0 },
	{ .regAddr= 0xfc, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xfe, .regData= 0xc0, .delayUs=0 },
	{ .regAddr= 0xff, .regData= 0xcc, .delayUs=0 },
	{ .regAddr= 0xfa, .regData= 0x5c, .delayUs=0 },
	{ .regAddr= 0xfb, .regData= 0x6b, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x02, .delayUs=0 },
	{ .regAddr= 0x34, .regData= 0x80, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x0b, .regData= 0x0c, .delayUs=0 },
	{ .regAddr= 0x0c, .regData= 0x0f, .delayUs=0 },

	{ .regAddr= 0x5e, .regData= 0x22, .delayUs=0 },
	{ .regAddr= 0xa1, .regData= 0x04, .delayUs=0 },
	{ .regAddr= 0xa3, .regData= 0xa0, .delayUs=0 },
	{ .regAddr= 0xa5, .regData= 0x04, .delayUs=0 },
	{ .regAddr= 0xa7, .regData= 0x00, .delayUs=0 },

	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x04, .delayUs=0 },
	{ .regAddr= 0x06, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x0c, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x0d, .regData= 0xbd, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x02, .delayUs=0 },

	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x8e, .regData= 0x0a, .delayUs=0 },
	{ .regAddr= 0x8f, .regData= 0x08, .delayUs=0 },
	{ .regAddr= 0x90, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x91, .regData= 0xa8, .delayUs=0 },
	{ .regAddr= 0x92, .regData= 0x19, .delayUs=0 },
	{ .regAddr= 0x9d, .regData= 0x03, .delayUs=0 },

	{ .regAddr= 0x9e, .regData= 0x5f, .delayUs=0 },
	{ .regAddr= 0xa1, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0xb1, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0xae, .regData= 0x65, .delayUs=0 },

//	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	//{ .regAddr= 0xb1, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x33, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x01, .regData= 0x02, .delayUs=0 },
*/

/*
@@OS04L10_2560X1440_mipi_2lane_raw10_mclk24M_pclk36M_15fps_v1.5

;Sensor name and revision: OS04L10
;Input clock frequency: 24MHz
;Image output size: 2560x1440
;Frame rate: 15fps
;Linear or HDR format and Bit depth: Linear Raw 10bit
;Interface, lane numbers and data rate: Mipi 2lane 360Mbps/lane
;HTS*VTS: 816x1468
;Tline:45.33us
Pclk(piexl clk):36M

100 99 2560 1440
100 98 1 0
110 20 0
102 81 0
102 3601  bb8

*/

#if 0
{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
{.regAddr=0x36,.regData= 0x01, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
{.regAddr=0x36,.regData= 0x00, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
{.regAddr=0x20,.regData= 0x00, .delayUs=0 },

{.regAddr=0xfd,.regData= 0x00, .delayUs=5000 },
{.regAddr=0x20,.regData= 0x01, .delayUs=0 },
//{.regAddr=0x2e,.regData= 0x0f, .delayUs=0 },
{.regAddr=0x38,.regData= 0x15, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
{.regAddr=0x31,.regData= 0x30, .delayUs=0 },
{.regAddr=0x41,.regData= 0x14, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
{.regAddr=0x2f,.regData= 0x02, .delayUs=0 },
{.regAddr=0x37,.regData= 0x00, .delayUs=0 },
{.regAddr=0x39,.regData= 0x40, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
{.regAddr=0x03,.regData= 0x02, .delayUs=0 },
{.regAddr=0x04,.regData= 0x02, .delayUs=0 },
{.regAddr=0x05,.regData= 0x00, .delayUs=0 },//;05;01;VB-H
{.regAddr=0x06,.regData= 0x00, .delayUs=0 },//;c2;24;VB-L
{.regAddr=0x24,.regData= 0x60, .delayUs=0 },//;10;ff
{.regAddr=0x01,.regData= 0x03, .delayUs=0 },
{.regAddr=0x44,.regData= 0x81, .delayUs=0 },
{.regAddr=0x47,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x48,.regData= 0x0c, .delayUs=0 },
{.regAddr=0xdb,.regData= 0x1f, .delayUs=0 },
{.regAddr=0xdc,.regData= 0x1a, .delayUs=0 },
{.regAddr=0xdf,.regData= 0xb5, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
{.regAddr=0x50,.regData= 0x01, .delayUs=0 },
{.regAddr=0x51,.regData= 0x0a, .delayUs=0 },
{.regAddr=0x52,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x53,.regData= 0x0e, .delayUs=0 },
{.regAddr=0x54,.regData= 0x01, .delayUs=0 },
{.regAddr=0x55,.regData= 0x0e, .delayUs=0 },
{.regAddr=0x57,.regData= 0x10, .delayUs=0 },
{.regAddr=0x5c,.regData= 0x3a, .delayUs=0 },
{.regAddr=0x5e,.regData= 0x11, .delayUs=0 },
{.regAddr=0x76,.regData= 0x1b, .delayUs=0 },
{.regAddr=0x7c,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x7d,.regData= 0x3a, .delayUs=0 },
{.regAddr=0x7f,.regData= 0x1a, .delayUs=0 },
{.regAddr=0x90,.regData= 0xa1, .delayUs=0 },
{.regAddr=0x91,.regData= 0x0f, .delayUs=0 },
{.regAddr=0x92,.regData= 0x21, .delayUs=0 },
{.regAddr=0x93,.regData= 0x24, .delayUs=0 },
{.regAddr=0x94,.regData= 0x0f, .delayUs=0 },
{.regAddr=0x95,.regData= 0x78, .delayUs=0 },
{.regAddr=0x98,.regData= 0xa0, .delayUs=0 },
{.regAddr=0xca,.regData= 0x42, .delayUs=0 },
{.regAddr=0xcb,.regData= 0x48, .delayUs=0 },
{.regAddr=0xcc,.regData= 0x42, .delayUs=0 },
{.regAddr=0xcd,.regData= 0x52, .delayUs=0 },
{.regAddr=0xce,.regData= 0x40, .delayUs=0 },
{.regAddr=0xcf,.regData= 0x46, .delayUs=0 },
{.regAddr=0xd0,.regData= 0x40, .delayUs=0 },
{.regAddr=0xd1,.regData= 0x50, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
{.regAddr=0x46,.regData= 0x77, .delayUs=0 },
{.regAddr=0xdd,.regData= 0x00, .delayUs=0 },
{.regAddr=0xde,.regData= 0x3f, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
{.regAddr=0x2b,.regData= 0x45, .delayUs=0 },
{.regAddr=0x00,.regData= 0x0f, .delayUs=0 },
{.regAddr=0x01,.regData= 0x01, .delayUs=0 },
{.regAddr=0x02,.regData= 0x03, .delayUs=0 },
{.regAddr=0x2a,.regData= 0xa2, .delayUs=0 },
{.regAddr=0x29,.regData= 0x6f, .delayUs=0 },
{.regAddr=0x1e,.regData= 0x11, .delayUs=0 },
{.regAddr=0x1f,.regData= 0x11, .delayUs=0 },
{.regAddr=0x1a,.regData= 0x15, .delayUs=0 },
{.regAddr=0x1b,.regData= 0x2a, .delayUs=0 },
{.regAddr=0x1c,.regData= 0x51, .delayUs=0 },
{.regAddr=0x1d,.regData= 0x98, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
{.regAddr=0x05,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x08,.regData= 0x2c, .delayUs=0 },
{.regAddr=0x12,.regData= 0xd8, .delayUs=0 },
{.regAddr=0x13,.regData= 0x28, .delayUs=0 },
{.regAddr=0x14,.regData= 0x03, .delayUs=0 },
{.regAddr=0x16,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x17,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x18,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x19,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x21,.regData= 0x86, .delayUs=0 },
{.regAddr=0x22,.regData= 0x55, .delayUs=0 },
{.regAddr=0x23,.regData= 0x77, .delayUs=0 },
{.regAddr=0x2c,.regData= 0x99, .delayUs=0 },
{.regAddr=0x2d,.regData= 0x03, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
{.regAddr=0xc0,.regData= 0x04, .delayUs=0 },
{.regAddr=0xc1,.regData= 0x03, .delayUs=0 },
{.regAddr=0xc2,.regData= 0x02, .delayUs=0 },
{.regAddr=0xc3,.regData= 0x01, .delayUs=0 },
{.regAddr=0xc4,.regData= 0x69, .delayUs=0 },
{.regAddr=0xc5,.regData= 0x6b, .delayUs=0 },
{.regAddr=0xc6,.regData= 0x6c, .delayUs=0 },
{.regAddr=0xc7,.regData= 0x6a, .delayUs=0 },
{.regAddr=0xf0,.regData= 0x00, .delayUs=0 },//;40
{.regAddr=0xf1,.regData= 0x00, .delayUs=0 },//;40
{.regAddr=0xf2,.regData= 0x00, .delayUs=0 },//;40
{.regAddr=0xf3,.regData= 0x00, .delayUs=0 },//;40
{.regAddr=0xf4,.regData= 0x00, .delayUs=0 },
{.regAddr=0xf6,.regData= 0x00, .delayUs=0 },
{.regAddr=0xf7,.regData= 0xc0, .delayUs=0 },
{.regAddr=0xfc,.regData= 0x00, .delayUs=0 },
{.regAddr=0xfe,.regData= 0xc0, .delayUs=0 },
{.regAddr=0xff,.regData= 0xcc, .delayUs=0 },
{.regAddr=0xfa,.regData= 0x5c, .delayUs=0 },
{.regAddr=0xfb,.regData= 0x6b, .delayUs=0 },
{.regAddr=0xfd,.regData= 0x02, .delayUs=0 },
{.regAddr=0x34,.regData= 0x80, .delayUs=0 },
{.regAddr=0x05,.regData= 0x01, .delayUs=0 },
{.regAddr=0x0b,.regData= 0x0c, .delayUs=0 },
{.regAddr=0x0c,.regData= 0x0f, .delayUs=0 },
{.regAddr=0x5e,.regData= 0x22, .delayUs=0 },
{.regAddr=0xa1,.regData= 0x04, .delayUs=0 },
{.regAddr=0xa3,.regData= 0xa0, .delayUs=0 },
{.regAddr=0xa5,.regData= 0x04, .delayUs=0 },
{.regAddr=0xa7,.regData= 0x00, .delayUs=0 },
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x07, .delayUs=0 },
	{ .regAddr= 0x06, .regData= 0xBC, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x00, .delayUs=0 },
	/*{ .regAddr= 0x0c, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x0d, .regData= 0xbd, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x02, .delayUs=0 },
*/
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x8e, .regData= 0x0a, .delayUs=0 },
	{ .regAddr= 0x8f, .regData= 0x08, .delayUs=0 },
	{ .regAddr= 0x90, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x91, .regData= 0xa8, .delayUs=0 },
{.regAddr=0x92,.regData= 0x19, .delayUs=0 },
{.regAddr=0x9d,.regData= 0x03, .delayUs=0 },
{.regAddr=0x9e,.regData= 0x5f, .delayUs=0 },
{.regAddr=0xa1,.regData= 0x03, .delayUs=0 },
{.regAddr=0xb1,.regData= 0x01, .delayUs=20000 },
{.regAddr=0xae,.regData= 0x65, .delayUs=0 },
//{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
//{.regAddr=0xb1,.regData= 0x03, .delayUs=0 },
// {.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
// {.regAddr=0x33,.regData= 0x03, .delayUs=0 },
// {.regAddr=0x01,.regData= 0x02, .delayUs=0 },
#else
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x00, .delayUs=5000 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x01, .delayUs=0 },
	//{.regAddr=0x2e,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x38,.regData= 0x15, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x31,.regData= 0x30, .delayUs=0 },
	{.regAddr=0x41,.regData= 0x14, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x2f,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x37,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x39,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x03,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x04,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x06,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x24,.regData= 0x60, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x44,.regData= 0x81, .delayUs=0 },
	{.regAddr=0x47,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x48,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0xdb,.regData= 0x1f, .delayUs=0 },
	{.regAddr=0xdc,.regData= 0x1a, .delayUs=0 },
	{.regAddr=0xdf,.regData= 0xb5, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x50,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x0a, .delayUs=0 },
	{.regAddr=0x52,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x0e, .delayUs=0 },
	{.regAddr=0x54,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x55,.regData= 0x0e, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x5c,.regData= 0x3a, .delayUs=0 },
	{.regAddr=0x5e,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x76,.regData= 0x1b, .delayUs=0 },
	{.regAddr=0x7c,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x7d,.regData= 0x3a, .delayUs=0 },
	{.regAddr=0x7f,.regData= 0x1a, .delayUs=0 },
	{.regAddr=0x90,.regData= 0xa1, .delayUs=0 },
	{.regAddr=0x91,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x92,.regData= 0x21, .delayUs=0 },
	{.regAddr=0x93,.regData= 0x24, .delayUs=0 },
	{.regAddr=0x94,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x95,.regData= 0x78, .delayUs=0 },
	{.regAddr=0x98,.regData= 0xa0, .delayUs=0 },
	{.regAddr=0xca,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xcb,.regData= 0x48, .delayUs=0 },
	{.regAddr=0xcc,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xcd,.regData= 0x52, .delayUs=0 },
	{.regAddr=0xce,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xcf,.regData= 0x46, .delayUs=0 },
	{.regAddr=0xd0,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xd1,.regData= 0x50, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x46,.regData= 0x77, .delayUs=0 },
	{.regAddr=0xdd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xde,.regData= 0x3f, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2b,.regData= 0x45, .delayUs=0 },
	{.regAddr=0x00,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x02,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2a,.regData= 0xa2, .delayUs=0 },
	{.regAddr=0x29,.regData= 0x6f, .delayUs=0 },
	{.regAddr=0x1e,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1f,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1a,.regData= 0x15, .delayUs=0 },
	{.regAddr=0x1b,.regData= 0x2a, .delayUs=0 },
	{.regAddr=0x1c,.regData= 0x51, .delayUs=0 },
	{.regAddr=0x1d,.regData= 0x98, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x08,.regData= 0x2c, .delayUs=0 },
	{.regAddr=0x12,.regData= 0xd8, .delayUs=0 },
	{.regAddr=0x13,.regData= 0x28, .delayUs=0 },
	{.regAddr=0x14,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x16,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x17,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x18,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x19,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x21,.regData= 0x86, .delayUs=0 },
	{.regAddr=0x22,.regData= 0x55, .delayUs=0 },
	{.regAddr=0x23,.regData= 0x77, .delayUs=0 },
	{.regAddr=0x2c,.regData= 0x99, .delayUs=0 },
	{.regAddr=0x2d,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0xc0,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xc1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xc2,.regData= 0x02, .delayUs=0 },
	{.regAddr=0xc3,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xc4,.regData= 0x69, .delayUs=0 },
	{.regAddr=0xc5,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0xc6,.regData= 0x6c, .delayUs=0 },
	{.regAddr=0xc7,.regData= 0x6a, .delayUs=0 },
	{.regAddr=0xf0,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf1,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf2,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf3,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf4,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf6,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf7,.regData= 0xc0, .delayUs=0 },
	{.regAddr=0xfc,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xfe,.regData= 0xc0, .delayUs=0 },
	{.regAddr=0xff,.regData= 0xcc, .delayUs=0 },
	{.regAddr=0xfa,.regData= 0x5c, .delayUs=0 },
	{.regAddr=0xfb,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x34,.regData= 0x80, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x0b,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x0c,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x5e,.regData= 0x22, .delayUs=0 },
	{.regAddr=0xa1,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xa3,.regData= 0xa0, .delayUs=0 },
	{.regAddr=0xa5,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xa7,.regData= 0x00, .delayUs=0 },
#if 1  //fix
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x07, .delayUs=0 },
	{ .regAddr= 0x06, .regData= 0xBC, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x00, .delayUs=0 },
	/*{ .regAddr= 0x0c, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x0d, .regData= 0xbd, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x02, .delayUs=0 },
	*/
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x8e, .regData= 0x0a, .delayUs=0 },
	{ .regAddr= 0x8f, .regData= 0x08, .delayUs=0 },
	{ .regAddr= 0x90, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x91, .regData= 0xa8, .delayUs=0 },
#else //default
	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x8e,.regData= 0x0a, .delayUs=0 },
	{.regAddr=0x8f,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x90,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x91,.regData= 0xa0, .delayUs=0 },
#endif
	{.regAddr=0x92,.regData= 0x19, .delayUs=0 },
	{.regAddr=0x9d,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x9e,.regData= 0x5f, .delayUs=0 },
	{.regAddr=0xa1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xb1,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xae,.regData= 0x65, .delayUs=0 },
	// {.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	// {.regAddr=0xb1,.regData= 0x03, .delayUs=0 },
	// {.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	// {.regAddr=0x33,.regData= 0x03, .delayUs=0 },
	// {.regAddr=0x01,.regData= 0x02, .delayUs=0 },
	//master
#if 1
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x40,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x1b,.regData= 0x00, .delayUs=0 },

	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x10,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x80, .delayUs=0 },

	{.regAddr=0x56,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x62,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x58,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0x59,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5a,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5b,.regData= 0x07, .delayUs=0 },
	{.regAddr=0x5c,.regData= 0x80, .delayUs=0 },
	{.regAddr=0x5d,.regData= 0x08, .delayUs=0 },
#else
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x40,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x1b,.regData= 0x00, .delayUs=0 },

	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x10,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x80, .delayUs=0 },

	{.regAddr=0x56,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x62,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x58,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0x59,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5a,.regData= 0x1b, .delayUs=0 },
	{.regAddr=0x5b,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5c,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5d,.regData= 0x00, .delayUs=0 },
#endif
#endif
};


static drv_sensor_reg_info_t  os04l10_2560x1440_25FPS_setting[] =
{
/*
;@@OS04L10_2560X1440_mipi_2lane_raw10_mclk24M_pclk60M_25fps_v1.5

;Sensor name and revision: OS04L10
;Input clock frequency: 24MHz
;Image output size: 2560x1440 
;Frame rate: 25fps
;Linear or HDR format and Bit depth: Linear Raw 10bit
;Interface, lane numbers and data rate: Mipi 2lane 600Mbps/lane
;HTS*VTS: 816x1468
;Tline:27.20us
;Pclk(piexl clk):60M


;100 99 2560 1440
;100 98 1 0
;110 20 0
;102 81 0
;102 3601  bb8

*/
	{.regAddr=0xFD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x2E,.regData= 0x19, .delayUs=0 },
	{.regAddr=0x38,.regData= 0x15, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x31,.regData= 0x30, .delayUs=0 },
	{.regAddr=0x41,.regData= 0x14, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x2F,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x37,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x39,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x03,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x04,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x06,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x24,.regData= 0x60, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x44,.regData= 0x81, .delayUs=0 },
	{.regAddr=0x47,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x48,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0xDB,.regData= 0x1F, .delayUs=0 },
	{.regAddr=0xDC,.regData= 0x1A, .delayUs=0 },
	{.regAddr=0xDF,.regData= 0xB5, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x50,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x0A, .delayUs=0 },
	{.regAddr=0x52,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x0E, .delayUs=0 },
	{.regAddr=0x54,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x55,.regData= 0x0E, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x5C,.regData= 0x3A, .delayUs=0 },
	{.regAddr=0x5E,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x76,.regData= 0x1B, .delayUs=0 },
	{.regAddr=0x7C,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x7D,.regData= 0x3A, .delayUs=0 },
	{.regAddr=0x7F,.regData= 0x1A, .delayUs=0 },
	{.regAddr=0x90,.regData= 0xA1, .delayUs=0 },
	{.regAddr=0x91,.regData= 0x0F, .delayUs=0 },
	{.regAddr=0x92,.regData= 0x21, .delayUs=0 },
	{.regAddr=0x93,.regData= 0x24, .delayUs=0 },
	{.regAddr=0x94,.regData= 0x0F, .delayUs=0 },
	{.regAddr=0x95,.regData= 0x78, .delayUs=0 },
	{.regAddr=0x98,.regData= 0xA0, .delayUs=0 },
	{.regAddr=0xCA,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xCB,.regData= 0x48, .delayUs=0 },
	{.regAddr=0xCC,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xCD,.regData= 0x52, .delayUs=0 },
	{.regAddr=0xCE,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xCF,.regData= 0x46, .delayUs=0 },
	{.regAddr=0xD0,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xD1,.regData= 0x50, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x46,.regData= 0x77, .delayUs=0 },
	{.regAddr=0xDD,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xDE,.regData= 0x3F, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2B,.regData= 0x45, .delayUs=0 },
	{.regAddr=0x00,.regData= 0x0F, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x02,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2A,.regData= 0xA2, .delayUs=0 },
	{.regAddr=0x29,.regData= 0x6F, .delayUs=0 },
	{.regAddr=0x1E,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1F,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1A,.regData= 0x15, .delayUs=0 },
	{.regAddr=0x1B,.regData= 0x2A, .delayUs=0 },
	{.regAddr=0x1C,.regData= 0x51, .delayUs=0 },
	{.regAddr=0x1D,.regData= 0x98, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x08,.regData= 0x2C, .delayUs=0 },
	{.regAddr=0x12,.regData= 0xD8, .delayUs=0 },
	{.regAddr=0x13,.regData= 0x28, .delayUs=0 },
	{.regAddr=0x14,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x16,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x17,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x18,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x19,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x21,.regData= 0x86, .delayUs=0 },
	{.regAddr=0x22,.regData= 0x55, .delayUs=0 },
	{.regAddr=0x23,.regData= 0x77, .delayUs=0 },
	{.regAddr=0x2C,.regData= 0x99, .delayUs=0 },
	{.regAddr=0x2D,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x05, .delayUs=0 },
	{.regAddr=0xC0,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xC1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xC2,.regData= 0x02, .delayUs=0 },
	{.regAddr=0xC3,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xC4,.regData= 0x69, .delayUs=0 },
	{.regAddr=0xC5,.regData= 0x6B, .delayUs=0 },
	{.regAddr=0xC6,.regData= 0x6C, .delayUs=0 },
	{.regAddr=0xC7,.regData= 0x6A, .delayUs=0 },
	{.regAddr=0xF0,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF1,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF2,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF3,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF4,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF6,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xF7,.regData= 0xC0, .delayUs=0 },
	{.regAddr=0xFC,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xFE,.regData= 0xC0, .delayUs=0 },
	{.regAddr=0xFF,.regData= 0xCC, .delayUs=0 },
	{.regAddr=0xFA,.regData= 0x5C, .delayUs=0 },
	{.regAddr=0xFB,.regData= 0x6B, .delayUs=0 },
	{.regAddr=0xFD,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x34,.regData= 0x80, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x0B,.regData= 0x0C, .delayUs=0 },
	{.regAddr=0x0C,.regData= 0x0F, .delayUs=0 },
	{.regAddr=0x5E,.regData= 0x22, .delayUs=0 },
	// {.regAddr=0xA1,.regData= 0x04, .delayUs=0 },
	// {.regAddr=0xA3,.regData= 0xA0, .delayUs=0 },
	// {.regAddr=0xA5,.regData= 0x04, .delayUs=0 },
	// {.regAddr=0xA7,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xA1,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xA3,.regData= 0xA8, .delayUs=0 },
	{.regAddr=0xA5,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xA7,.regData= 0x08, .delayUs=0 },
	//ADD
	{ .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	{ .regAddr= 0x05, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x06, .regData= 0x98, .delayUs=0 },
	{ .regAddr= 0x03, .regData= 0x03, .delayUs=0 },
	{ .regAddr= 0x04, .regData= 0x00, .delayUs=0 },
	// { .regAddr= 0x09, .regData= 0x00, .delayUs=0 },
	// { .regAddr= 0x0a, .regData= 0x20, .delayUs=0 },
	// {.regAddr=  0x01, .regData= 0x01, .delayUs=0 },
	//ADD
	{.regAddr=0xFD,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x8E,.regData= 0x0A, .delayUs=0 },
	{.regAddr=0x8F,.regData= 0x08, .delayUs=0 },
	{.regAddr=0x90,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x91,.regData= 0xA8, .delayUs=0 },
	{.regAddr=0x92,.regData= 0x19, .delayUs=0 },
	{.regAddr=0x9D,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x9E,.regData= 0x5F, .delayUs=0 },
	{.regAddr=0xA1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xB1,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xAE,.regData= 0x65, .delayUs=0 },
	// {.regAddr=0xFD,.regData= 0x05, .delayUs=0 },
	// {.regAddr=0xB1,.regData= 0x03, .delayUs=0 },
	// {.regAddr=0xFD,.regData= 0x01, .delayUs=0 },
	// {.regAddr=0x33,.regData= 0x03, .delayUs=0 },
	// {.regAddr=0x01,.regData= 0x02, .delayUs=0 },
};

static drv_sensor_reg_info_t  os04l10_2560x1440_fsin_setting[] =
{
/*
@@OS04L10_MIPI_2LANE_2560x1440_mclk24M_pclk158.4M_raw10_15fps_v1p51

;Sensor name and revision: OS04L10
;Input clock frequency: 24MHz
;Image output size: 2560x1440  
;Frame rate: 15fps
;Linear or HDR format and Bit depth:Linear Raw 10bit
;Interface, lane numbers and data rate: Mipi 2lane 792Mbps/lane
;HTS*VTS: 816x3235
;Tline:20.60us

;vts=1617, hts=816
;mclk=24M pclk=158.4M, timer_clk=79.2M, row_clk=39.6M, dac_clk=480M  mipi rate=792Mbps/lane

*/
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x36,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x00, .delayUs=5000 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x20,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x38,.regData= 0x15, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x2e,.regData= 0x21, .delayUs=0 },
	{.regAddr=0x31,.regData= 0x30, .delayUs=0 },
	{.regAddr=0x41,.regData= 0x14, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x2f,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x37,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x39,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x03,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x04,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x07, .delayUs=0 },
	{.regAddr=0x06,.regData= 0xe7, .delayUs=0 },
	{.regAddr=0x24,.regData= 0xff, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x44,.regData= 0x81, .delayUs=0 },
	{.regAddr=0x47,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x48,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0xdb,.regData= 0x1f, .delayUs=0 },
	{.regAddr=0xdc,.regData= 0x1a, .delayUs=0 },
	{.regAddr=0xdf,.regData= 0xb5, .delayUs=0 },
	{.regAddr=0xa7,.regData= 0x10, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x50,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x0a, .delayUs=0 },
	{.regAddr=0x52,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x0e, .delayUs=0 },
	{.regAddr=0x54,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x55,.regData= 0x0e, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x5c,.regData= 0x3a, .delayUs=0 },
	{.regAddr=0x5e,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x76,.regData= 0x1b, .delayUs=0 },
	{.regAddr=0x7c,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x7d,.regData= 0x3a, .delayUs=0 },
	{.regAddr=0x7f,.regData= 0x1a, .delayUs=0 },
	{.regAddr=0x90,.regData= 0xa1, .delayUs=0 },
	{.regAddr=0x91,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x92,.regData= 0x21, .delayUs=0 },
	{.regAddr=0x93,.regData= 0x24, .delayUs=0 },
	{.regAddr=0x94,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x95,.regData= 0x78, .delayUs=0 },
	{.regAddr=0x98,.regData= 0xa0, .delayUs=0 },
	{.regAddr=0xca,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xcb,.regData= 0x48, .delayUs=0 },
	{.regAddr=0xcc,.regData= 0x42, .delayUs=0 },
	{.regAddr=0xcd,.regData= 0x52, .delayUs=0 },
	{.regAddr=0xce,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xcf,.regData= 0x46, .delayUs=0 },
	{.regAddr=0xd0,.regData= 0x40, .delayUs=0 },
	{.regAddr=0xd1,.regData= 0x50, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x46,.regData= 0x77, .delayUs=0 },
	{.regAddr=0xdd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xde,.regData= 0x3f, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2b,.regData= 0x45, .delayUs=0 },
	{.regAddr=0x00,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x01,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x02,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x2a,.regData= 0xa2, .delayUs=0 },
	{.regAddr=0x29,.regData= 0x6f, .delayUs=0 },
	{.regAddr=0x1e,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1f,.regData= 0x11, .delayUs=0 },
	{.regAddr=0x1a,.regData= 0x15, .delayUs=0 },
	{.regAddr=0x1b,.regData= 0x2a, .delayUs=0 },
	{.regAddr=0x1c,.regData= 0x51, .delayUs=0 },
	{.regAddr=0x1d,.regData= 0x98, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x08,.regData= 0x2c, .delayUs=0 },
	{.regAddr=0x12,.regData= 0xd8, .delayUs=0 },
	{.regAddr=0x13,.regData= 0x28, .delayUs=0 },
	{.regAddr=0x14,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x16,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x17,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x18,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x19,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x21,.regData= 0x86, .delayUs=0 },
	{.regAddr=0x22,.regData= 0x55, .delayUs=0 },
	{.regAddr=0x23,.regData= 0x77, .delayUs=0 },
	{.regAddr=0x2c,.regData= 0x99, .delayUs=0 },
	{.regAddr=0x2d,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0xc0,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xc1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xc2,.regData= 0x02, .delayUs=0 },
	{.regAddr=0xc3,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xc4,.regData= 0x69, .delayUs=0 },
	{.regAddr=0xc5,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0xc6,.regData= 0x6c, .delayUs=0 },
	{.regAddr=0xc7,.regData= 0x6a, .delayUs=0 },
	{.regAddr=0xf0,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf1,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf2,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf3,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf4,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf6,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xf7,.regData= 0xc0, .delayUs=0 },
	{.regAddr=0xfc,.regData= 0x00, .delayUs=0 },
	{.regAddr=0xfe,.regData= 0xc0, .delayUs=0 },
	{.regAddr=0xff,.regData= 0xcc, .delayUs=0 },
	{.regAddr=0xfa,.regData= 0x5c, .delayUs=0 },
	{.regAddr=0xfb,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0xfd,.regData= 0x02, .delayUs=0 },
	{.regAddr=0x34,.regData= 0x80, .delayUs=0 },
	{.regAddr=0x05,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x0b,.regData= 0x0c, .delayUs=0 },
	{.regAddr=0x0c,.regData= 0x0f, .delayUs=0 },
	{.regAddr=0x5e,.regData= 0x22, .delayUs=0 },
	{.regAddr=0xa1,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xa3,.regData= 0xa0, .delayUs=0 },
	{.regAddr=0xa5,.regData= 0x04, .delayUs=0 },
	{.regAddr=0xa7,.regData= 0x00, .delayUs=0 },

	// { .regAddr= 0xfd, .regData= 0x01, .delayUs=0 },
	// { .regAddr= 0x05, .regData= 0x07, .delayUs=0 },
	// { .regAddr= 0x06, .regData= 0xBC, .delayUs=0 },
	// { .regAddr= 0x03, .regData= 0x05, .delayUs=0 },
	// { .regAddr= 0x04, .regData= 0x00, .delayUs=0 },

	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x8e, .regData= 0x0a, .delayUs=0 },
	{ .regAddr= 0x8f, .regData= 0x00, .delayUs=0 },
	{ .regAddr= 0x90, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0x91, .regData= 0xa0, .delayUs=0 },

	{.regAddr=0x92,.regData= 0x19, .delayUs=0 },
	{.regAddr=0x9d,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x9e,.regData= 0x5f, .delayUs=0 },
	{.regAddr=0xa1,.regData= 0x03, .delayUs=0 },
	{.regAddr=0xb1,.regData= 0x01, .delayUs=0 },
	{.regAddr=0xae,.regData= 0x65, .delayUs=0 },

	//master
	{.regAddr=0xfd,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x40,.regData= 0x03, .delayUs=0 },
	{.regAddr=0x1b,.regData= 0x00, .delayUs=0 },

	{.regAddr=0xfd,.regData= 0x05, .delayUs=0 },
	{.regAddr=0x10,.regData= 0x10, .delayUs=0 },
	{.regAddr=0x51,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x57,.regData= 0x80, .delayUs=0 },

	{.regAddr=0x56,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x53,.regData= 0x01, .delayUs=0 },
	{.regAddr=0x62,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x58,.regData= 0x6b, .delayUs=0 },
	{.regAddr=0x59,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5a,.regData= 0xb0, .delayUs=0 },
	{.regAddr=0x5b,.regData= 0x06, .delayUs=0 },
	{.regAddr=0x5c,.regData= 0x00, .delayUs=0 },
	{.regAddr=0x5d,.regData= 0x00, .delayUs=0 },
};
static drv_sensor_reg_info_t  os04l10_hotlevel_setting[] =
{
	{ .regAddr = 0x51, .regData = 0x00, .delayUs = 0 },
	{ .regAddr = 0x55, .regData = 0x00, .delayUs = 0,},
	//{ .regAddr=0x0100, .regData= 0x00, .delayUs=500000 }, //500ms
};

static drv_sensor_reg_info_t  os04l10_streamOn_setting[] =
{
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0xb1, .regData= 0x03, .delayUs=0 },
	{.regAddr=  0xfd, .regData= 0x01, .delayUs=0 },
	{.regAddr=  0x33, .regData= 0x03, .delayUs=0 },
	{.regAddr=  0x01, .regData= 0x02, .delayUs=0 },
};

static drv_sensor_reg_info_t  os04l10_streamOff_setting[] =
{
	{ .regAddr= 0xfd, .regData= 0x05, .delayUs=0 },
	{ .regAddr= 0xb1, .regData= 0x00, .delayUs=0 },
};


static drv_sensor_exp_param_t os04l10_25fps_exparams =
{
    .maxIntegrationTime = 4100,
    .minIntegrationTime = 1,
    .maxAnalogGain      = 65536,
    .minAnalogGain      = 1024,
    .lineTime           = 66407,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 1,
};
static drv_sensor_exp_param_t os04l10_25fps_v2_exparams =
{
    .maxIntegrationTime = 1580,
    .minIntegrationTime = 1,
    .maxAnalogGain      = 65536,
    .minAnalogGain      = 1024,
    .lineTime           = 111411,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 16,
};
static drv_sensor_exp_param_t os04l10_15fps_exparams =
{
    .maxIntegrationTime = 1586,
    .minIntegrationTime = 1,
    .maxAnalogGain      = 65536,
    .minAnalogGain      = 1024,
    .lineTime           = 84377,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 32,
};

static drv_power_setting_t os04l10_power_up_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 100000}, /// 100ms
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 100000}  /// APB2 SENSOR_CTRL_REG 0x83c40004
};

static drv_power_setting_t os04l10_power_down_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0},
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0}
};

static sensor_drv_params_t os04l10_sensor_params =
{
    .sensorId     = 0x04,
    .sensorIdAddr = 0x03,
    .name         = "os04l10",
    .slaveInfo =
    {
        .hwType      = DRV_HW_I2C,
        .slaveAddr   = 0X3C,
        .channel     = 0,
        .regDataType = DRV_ADDR_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
    },
    .powerUpSettings  =
    {
        .powerSetting = os04l10_power_up_setting,
        .size = sizeof(os04l10_power_up_setting) / sizeof(os04l10_power_up_setting[0]),
    },
    .powerDownSettings =
    {
        .powerSetting  = os04l10_power_down_setting,
        .size = sizeof(os04l10_power_down_setting) / sizeof(os04l10_power_down_setting[0]),
    },
    .activesize =
    {
        .width  = 2568,
        .height = 1448,
    },
    .initSettings =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = NULL,
        .settingSize = sizeof(os04l10_2560x1440_setting) / sizeof (os04l10_2560x1440_setting[0]),//0,
	},
	.modeSettings[0] =
	{
		.maxFps = 13,
		.minFps = 10,
		.frameLength = 3246,//0xBB8,
		.expLineMargin = 32,
		.dim =
		{
			.width  = 2560,
			.height = 1440,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_BYTE,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = os04l10_2560x1440_setting,
			.settingSize = sizeof(os04l10_2560x1440_setting) / sizeof (os04l10_2560x1440_setting[0]),
		},
		.expParams   = &os04l10_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 360.0f,
		},
	},
	.modeSettings[1] =
	{
		//13:3735
		.maxFps = 13,
		.minFps = 8,
		.frameLength = 3735,
		.expLineMargin = 32,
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
			.settings    = os04l10_2560x1440_fsin_setting,
			.settingSize = sizeof(os04l10_2560x1440_fsin_setting) / sizeof (os04l10_2560x1440_fsin_setting[0]),
		},
		.expParams   = &os04l10_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 792.0f,
		},
	},
	.modeSettings[2] =
	{
		.maxFps = 25,
		.minFps = 10,
		.frameLength = 1470,
		.expLineMargin = 16,
		.dim =
		{
			.width  = 2560,
			.height = 1440,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_BYTE,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = os04l10_2560x1440_25FPS_setting,
			.settingSize = sizeof(os04l10_2560x1440_25FPS_setting) / sizeof (os04l10_2560x1440_25FPS_setting[0]),
		},
		.expParams   = &os04l10_25fps_v2_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 600.0f,
		},
	},
	.modeSettings[3] =
	{
		.maxFps = 25,
		.minFps = 10,
		.frameLength = 1470,
		.expLineMargin = 16,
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
			.settings    = os04l10_2560x1440_25FPS_setting,
			.settingSize = sizeof(os04l10_2560x1440_25FPS_setting) / sizeof (os04l10_2560x1440_25FPS_setting[0]),
		},
		.expParams   = &os04l10_25fps_v2_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 600.0f,
		},
	},
    .streamOnSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = os04l10_streamOn_setting,
        .settingSize = sizeof(os04l10_streamOn_setting) / sizeof (os04l10_streamOn_setting[0]),
    },

    .streamOffSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = os04l10_streamOff_setting,
        .settingSize = sizeof(os04l10_streamOff_setting) / sizeof (os04l10_streamOff_setting[0]),
    },

    .hotlevelSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_BYTE, 
        .direction   = DRV_DIRECTION_READ,
        .settings    = os04l10_hotlevel_setting,
        .settingSize = sizeof(os04l10_hotlevel_setting) / sizeof (os04l10_hotlevel_setting[0]),
    },
    .fill_exposure_reg = os04l10_Fill_Exposure_Reg,
	.fill_hotlevel_reg = NULL, //os04l10_Fill_Hotlevel_Reg,
};


sensor_drv_params_t* load_os04l10_sensor_driver(void);

#endif
