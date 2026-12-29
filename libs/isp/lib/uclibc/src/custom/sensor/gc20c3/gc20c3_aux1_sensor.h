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

#ifndef __GC20C3_AUX1_SENSOR_H__
#define __GC20C3_AUX1_SENSOR_H__

#include "sensor_common.h"
#include "log_utils.h"

isp_ret_t gc20c3_aux1_Fill_Exposure_Reg(sensor_apply_exp_param_t * pExpParam, drv_regs_array_info_t * pRegInfo);

static drv_sensor_reg_info_t  gc20c3_1080P_setting[] =
{
    { .regAddr=0x03fe , .regData= 0xff, .delayUs=0 },
    { .regAddr=0x03fe , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x03fe , .regData= 0x10, .delayUs=0 },
    { .regAddr=0x0b4d , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0190 , .regData= 0x03, .delayUs=0 },
    { .regAddr=0x0d40 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0x0087 , .regData= 0x50, .delayUs=0 },
    { .regAddr=0x0209 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x03b5 , .regData= 0x11, .delayUs=0 },
    { .regAddr=0x031c , .regData= 0x18, .delayUs=0 },
    { .regAddr=0x03b2 , .regData= 0x03, .delayUs=0 },
    { .regAddr=0x03bb , .regData= 0xff, .delayUs=0 },
    { .regAddr=0x03be , .regData= 0xff, .delayUs=0 },
    { .regAddr=0x0d10 , .regData= 0x06, .delayUs=0 },
    { .regAddr=0x0d11 , .regData= 0x0b, .delayUs=0 },
    { .regAddr=0x0d10 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0d1a , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0d15 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0d12 , .regData= 0x05, .delayUs=0 },
    { .regAddr=0x0d16 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0x0d17 , .regData= 0x13, .delayUs=0 },
    { .regAddr=0x0d18 , .regData= 0x22, .delayUs=0 },
    { .regAddr=0x0d19 , .regData= 0x28, .delayUs=0 },
    { .regAddr=0x0145 , .regData= 0x0d, .delayUs=0 },
    { .regAddr=0x0144 , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0142 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0143 , .regData= 0x1c, .delayUs=0 },
    { .regAddr=0x0146 , .regData= 0x08, .delayUs=0 },
    { .regAddr=0x0141 , .regData= 0x08, .delayUs=0 },
    { .regAddr=0x0149 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x014a , .regData= 0x0b, .delayUs=0 },
    { .regAddr=0x014b , .regData= 0x08, .delayUs=0 },
    { .regAddr=0x0b4e , .regData= 0x88, .delayUs=0 },
    { .regAddr=0x0e0c , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0e0f , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0e3a , .regData= 0x98, .delayUs=0 },
    { .regAddr=0x0b45 , .regData= 0x06, .delayUs=0 },
    { .regAddr=0x0b47 , .regData= 0xf0, .delayUs=0 },
    { .regAddr=0x0d30 , .regData= 0x06, .delayUs=0 },
    { .regAddr=0x0d2f , .regData= 0x05, .delayUs=0 },
    { .regAddr=0x0b40 , .regData= 0x57, .delayUs=0 },
    { .regAddr=0x0b43 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0b41 , .regData= 0x0c, .delayUs=0 },
    { .regAddr=0x0d31 , .regData= 0x03, .delayUs=0 },
    { .regAddr=0x0c23 , .regData= 0x40, .delayUs=0 },
    { .regAddr=0x0e23 , .regData= 0x1a, .delayUs=0 },
    { .regAddr=0x0e2a , .regData= 0x09, .delayUs=0 },
    { .regAddr=0x0e2b , .regData= 0xc9, .delayUs=0 },
    { .regAddr=0x0e41 , .regData= 0x87, .delayUs=0 },
    { .regAddr=0x0e3b , .regData= 0xb5, .delayUs=0 },
    { .regAddr=0x0e3a , .regData= 0x15, .delayUs=0 },
    { .regAddr=0x0e37 , .regData= 0x1f, .delayUs=0 },
    { .regAddr=0x0217 , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0212 , .regData= 0x14, .delayUs=0 },
    { .regAddr=0x0213 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0x0219 , .regData= 0xc2, .delayUs=0 },
    { .regAddr=0x0259 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0x025a , .regData= 0x5e, .delayUs=0 },
    { .regAddr=0x0211 , .regData= 0x01, .delayUs=0 },
    // { .regAddr=0x0340 , .regData= 0x04, .delayUs=0 }, //45fps
    // { .regAddr=0x0341 , .regData= 0xa4, .delayUs=0 },
    { .regAddr=0x0202 , .regData= 0x01, .delayUs=0 }, //exp H
    { .regAddr=0x0203 , .regData= 0x00, .delayUs=0 }, //exp L
    { .regAddr=0x0340 , .regData= 0x12, .delayUs=0 }, //45fps
    { .regAddr=0x0341 , .regData= 0x50, .delayUs=0 },
    { .regAddr=0x0342 , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0343 , .regData= 0xea, .delayUs=0 },
    { .regAddr=0x0350 , .regData= 0x06, .delayUs=0 },
    { .regAddr=0x0348 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0349 , .regData= 0x88, .delayUs=0 },
    { .regAddr=0x034a , .regData= 0x04, .delayUs=0 },
    { .regAddr=0x034b , .regData= 0x40, .delayUs=0 },
    { .regAddr=0x0347 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0b0c , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0b0d , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0b0e , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0b0f , .regData= 0x8a, .delayUs=0 },
    { .regAddr=0x034e , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x034f , .regData= 0xa8, .delayUs=0 },
    { .regAddr=0x0004 , .regData= 0x0f, .delayUs=0 },
    { .regAddr=0x0444 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0038 , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x0039 , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x003a , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x003b , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x0492 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0493 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0070 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0094 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0095 , .regData= 0x80, .delayUs=0 },
    { .regAddr=0x0096 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0x0097 , .regData= 0x38, .delayUs=0 },
    { .regAddr=0x0099 , .regData= 0x04, .delayUs=0 },
    { .regAddr=0x009b , .regData= 0x03, .delayUs=0 },
    { .regAddr=0x0438 , .regData= 0x0f, .delayUs=0 },
    { .regAddr=0x0439 , .regData= 0xf0, .delayUs=0 },
    { .regAddr=0x021a , .regData= 0x10, .delayUs=0 },
    { .regAddr=0x0476 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0x0430 , .regData= 0x23, .delayUs=0 },
    { .regAddr=0x0443 , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0038 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0039 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x003a , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x003b , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0070 , .regData= 0x80, .delayUs=0 },
    { .regAddr=0x0448 , .regData= 0x0d, .delayUs=0 },
    { .regAddr=0x0449 , .regData= 0x0d, .delayUs=0 },
    { .regAddr=0x044a , .regData= 0x0d, .delayUs=0 },
    { .regAddr=0x044b , .regData= 0x0d, .delayUs=0 },
    { .regAddr=0x044c , .regData= 0x74, .delayUs=0 },
    { .regAddr=0x044d , .regData= 0x74, .delayUs=0 },
    { .regAddr=0x044e , .regData= 0x74, .delayUs=0 },
    { .regAddr=0x044f , .regData= 0x74, .delayUs=0 },
    { .regAddr=0x0485 , .regData= 0x68, .delayUs=0 },
    { .regAddr=0x0d38 , .regData= 0x07, .delayUs=0 },
    { .regAddr=0x0d39 , .regData= 0x57, .delayUs=0 },
    { .regAddr=0x0e4e , .regData= 0xa9, .delayUs=0 },
    { .regAddr=0x0072 , .regData= 0x09, .delayUs=0 },
    { .regAddr=0x0073 , .regData= 0x05, .delayUs=0 },
    { .regAddr=0x0c20 , .regData= 0x09, .delayUs=0 },
    { .regAddr=0x0c1d , .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0c1e , .regData= 0x2c, .delayUs=0 },
    { .regAddr=0x0c1f , .regData= 0xe6, .delayUs=0 },
    { .regAddr=0x0c19 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0c1a , .regData= 0x11, .delayUs=0 },
    { .regAddr=0x0c1b , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0c1c , .regData= 0x80, .delayUs=0 },
    { .regAddr=0x0261 , .regData= 0x13, .delayUs=0 },
    { .regAddr=0x0004 , .regData= 0x0f, .delayUs=0 },
    { .regAddr=0x0052 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0053 , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x0055 , .regData= 0x20, .delayUs=0 },
    { .regAddr=0x0152 , .regData= 0x14, .delayUs=0 },
    { .regAddr=0x031c , .regData= 0x1f, .delayUs=0 },
    { .regAddr=0x0336 , .regData= 0x01, .delayUs=0 },
    { .regAddr=0x0336 , .regData= 0x00, .delayUs=0 },
    { .regAddr=0x03fe , .regData= 0x00, .delayUs=0 },

    // //slave
    // { .regAddr=0x0291, .regData= 0x90, .delayUs=0 },
    // { .regAddr=0x0252, .regData= 0x14, .delayUs=0 },
    // { .regAddr=0x0253, .regData= 0x00, .delayUs=0 },
    // { .regAddr=0x0254, .regData= 0x00, .delayUs=0 },
    // { .regAddr=0x0280, .regData= 0x02, .delayUs=0 },
    // { .regAddr=0x0290, .regData= 0x00, .delayUs=0 },
    // { .regAddr=0x027f, .regData= 0x03, .delayUs=0 },
    // { .regAddr=0x0295, .regData= 0x12, .delayUs=0 },
    // { .regAddr=0x0273, .regData= 0x03, .delayUs=0 },
    //slave
    { .regAddr=0x0291, .regData= 0x90, .delayUs=0 },
    { .regAddr=0x0252, .regData= 0x25, .delayUs=0 },
    { .regAddr=0x0253, .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0254, .regData= 0x00, .delayUs=0 },
    { .regAddr=0x0280, .regData= 0x02, .delayUs=0 },
    { .regAddr=0x0290, .regData= 0x00, .delayUs=0 },
    { .regAddr=0x027f, .regData= 0x03, .delayUs=0 },
    { .regAddr=0x0295, .regData= 0x12, .delayUs=0 },
    { .regAddr=0x0273, .regData= 0x03, .delayUs=0 },
};

static drv_sensor_reg_info_t  gc20c3_1080P_syncSetting[] = {

};

static drv_sensor_reg_info_t  gc20c3_streamOn_setting[] =
{
	{ .regAddr = 0x0100, .regData = 0x03, .delayUs = 0 },
};

static drv_sensor_reg_info_t  gc20c3_streamOff_setting[] =
{
	{ .regAddr = 0x0100, .regData= 0x00, .delayUs=500000 }, //500ms
};


static drv_sensor_exp_param_t gc20c3_15fps_exparams =
{
    .maxIntegrationTime = 5346 - 8,//2205 - 9,  //1598,
    .minIntegrationTime = 2,
    .maxAnalogGain      = 64*1024,
    .minAnalogGain      = 1024,
    .lineTime           = 76618,//123790,//136533,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 1,
};
static drv_power_setting_t gc20c3_power_up_setting[] =
{
    // {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0}, /// 100ms
    // {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0},
};

static drv_power_setting_t gc20c3_power_down_setting[] =
{
	//{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 10000},
	//{.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 10000}
};

static sensor_drv_params_t gc20c3_aux1_sensor_params =
{
    .sensorId     = 0x20,
    .sensorIdAddr = 0x03f0,
    .name         = "gc20c3",
    .slaveInfo =
    {
        .hwType      = DRV_HW_I2C,
        .slaveAddr   = 0x31,//0x10,
        //.slaveAddr   = 0x10,//0x62 >> 2,
        .channel     = 1,
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_DATA_TYPE_WORD,
    },
    .powerUpSettings  =
    {
        .powerSetting = gc20c3_power_up_setting,
        .size = sizeof(gc20c3_power_up_setting) / sizeof(gc20c3_power_up_setting[0]),
    },
    .powerDownSettings =
    {
        .powerSetting  = gc20c3_power_down_setting,
        .size = sizeof(gc20c3_power_down_setting) / sizeof(gc20c3_power_down_setting[0]),
    },
    .activesize =
    {
        .width  = 1920,
        .height = 1080
    },
    .initSettings =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_DATA_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = NULL,
        .settingSize = 0,
    },
	.modeSettings[0] =
	{
		.maxFps = 10,
		.minFps = 10,
		.frameLength = 0x1250,//2812,afc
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
			.regAddrType = DRV_DATA_TYPE_WORD,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = gc20c3_1080P_setting,
			.settingSize = sizeof(gc20c3_1080P_setting) / sizeof (gc20c3_1080P_setting[0]),
		},
		.expParams   = &gc20c3_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 540.00f,//720.00f,
		},
	},

    .streamOnSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_DATA_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = gc20c3_streamOn_setting,
        .settingSize = sizeof(gc20c3_streamOn_setting) / sizeof (gc20c3_streamOn_setting[0]),
    },

    .streamOffSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_DATA_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = gc20c3_streamOff_setting,
        .settingSize = sizeof(gc20c3_streamOff_setting) / sizeof (gc20c3_streamOff_setting[0]),
    },

    .fill_exposure_reg = gc20c3_aux1_Fill_Exposure_Reg,
};


sensor_drv_params_t* load_gc20c3_sensor_driver(void);

#endif
