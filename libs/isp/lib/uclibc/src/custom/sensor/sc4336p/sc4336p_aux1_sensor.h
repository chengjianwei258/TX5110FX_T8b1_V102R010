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

#ifndef __sc4336p_aux1_SENSOR_H__
#define __sc4336p_aux1_SENSOR_H__

#include "sensor_common.h"
#include "log_utils.h"

isp_ret_t sc4336p_Fill_Exposure_Reg(sensor_apply_exp_param_t * pExpParam, drv_regs_array_info_t * pRegInfo);

// center crop


static drv_sensor_reg_info_t  sc4336p_2560x1440_setting[] =
{
    { .regAddr=0x0103, .regData=0x01, .delayUs=0 },
    { .regAddr=0x36e9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x37f9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x301f, .regData=0x05, .delayUs=0 },
    { .regAddr=0x30b8, .regData=0x44, .delayUs=0 },//
    { .regAddr=0x320e, .regData=0x0B, .delayUs=0 },//  30fps  05
    { .regAddr=0x320f, .regData=0xB8, .delayUs=0 },//   30fps dc
    { .regAddr=0x3253, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3301, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x3302, .regData=0xff, .delayUs=0 },
    { .regAddr=0x3305, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3306, .regData=0x90, .delayUs=0 },//
    { .regAddr=0x3308, .regData=0x08, .delayUs=0 },
    { .regAddr=0x330a, .regData=0x01, .delayUs=0 },//
    { .regAddr=0x330b, .regData=0xb0, .delayUs=0 },
    { .regAddr=0x330d, .regData=0xf0, .delayUs=0 },//
    { .regAddr=0x3314, .regData=0x14, .delayUs=0 },
    { .regAddr=0x3333, .regData=0x10, .delayUs=0 },//
    { .regAddr=0x3334, .regData=0x40, .delayUs=0 },
    { .regAddr=0x335e, .regData=0x06, .delayUs=0 },
    { .regAddr=0x335f, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x3364, .regData=0x5e, .delayUs=0 },
    { .regAddr=0x337d, .regData=0x0e, .delayUs=0 },
    { .regAddr=0x338f, .regData=0x20, .delayUs=0 }, //
    { .regAddr=0x3390, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3391, .regData=0x09, .delayUs=0 },//
    { .regAddr=0x3392, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x3393, .regData=0x18, .delayUs=0 },
    { .regAddr=0x3394, .regData=0x60, .delayUs=0 },
    { .regAddr=0x3395, .regData=0xff, .delayUs=0 },
    { .regAddr=0x3396, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3397, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3398, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x3399, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x339a, .regData=0x18, .delayUs=0 },
    { .regAddr=0x339b, .regData=0x60, .delayUs=0 },
    { .regAddr=0x339c, .regData=0xff, .delayUs=0 },
    { .regAddr=0x33a2, .regData=0x04, .delayUs=0 },
    { .regAddr=0x33ad, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x33b2, .regData=0x40, .delayUs=0 },
    { .regAddr=0x33b3, .regData=0x30, .delayUs=0 },
    { .regAddr=0x33f8, .regData=0x00, .delayUs=0 },
    { .regAddr=0x33f9, .regData=0xb0, .delayUs=0 },
    { .regAddr=0x33fa, .regData=0x00, .delayUs=0 },
    { .regAddr=0x33fb, .regData=0xf8, .delayUs=0 },
    { .regAddr=0x33fc, .regData=0x09, .delayUs=0 },
    { .regAddr=0x33fd, .regData=0x1f, .delayUs=0 },
    { .regAddr=0x349f, .regData=0x03, .delayUs=0 },
    { .regAddr=0x34a6, .regData=0x09, .delayUs=0 },
    { .regAddr=0x34a7, .regData=0x1f, .delayUs=0 },
    { .regAddr=0x34a8, .regData=0x28, .delayUs=0 },
    { .regAddr=0x34a9, .regData=0x28, .delayUs=0 },
    { .regAddr=0x34aa, .regData=0x01, .delayUs=0 },
    { .regAddr=0x34ab, .regData=0xe0, .delayUs=0 },
    { .regAddr=0x34ac, .regData=0x02, .delayUs=0 },
    { .regAddr=0x34ad, .regData=0x28, .delayUs=0 },
    { .regAddr=0x34f8, .regData=0x1f, .delayUs=0 },
    { .regAddr=0x34f9, .regData=0x20, .delayUs=0 },
    { .regAddr=0x3630, .regData=0xc0, .delayUs=0 },
    { .regAddr=0x3631, .regData=0x84, .delayUs=0 },
    { .regAddr=0x3632, .regData=0x54, .delayUs=0 },
    { .regAddr=0x3633, .regData=0x44, .delayUs=0 },
    { .regAddr=0x3637, .regData=0x49, .delayUs=0 },
    { .regAddr=0x363f, .regData=0xc0, .delayUs=0 },
    { .regAddr=0x3641, .regData=0x28, .delayUs=0 },
    { .regAddr=0x3670, .regData=0x56, .delayUs=0 },
    { .regAddr=0x3674, .regData=0xb0, .delayUs=0 },
    { .regAddr=0x3675, .regData=0xa0, .delayUs=0 },
    { .regAddr=0x3676, .regData=0xa0, .delayUs=0 },
    { .regAddr=0x3677, .regData=0x84, .delayUs=0 },
    { .regAddr=0x3678, .regData=0x88, .delayUs=0 },
    { .regAddr=0x3679, .regData=0x8d, .delayUs=0 },
    { .regAddr=0x367c, .regData=0x09, .delayUs=0 },
    { .regAddr=0x367d, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x367e, .regData=0x08, .delayUs=0 },
    { .regAddr=0x367f, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x3696, .regData=0x24, .delayUs=0 },
    { .regAddr=0x3697, .regData=0x34, .delayUs=0 },
    { .regAddr=0x3698, .regData=0x34, .delayUs=0 },
    { .regAddr=0x36a0, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x36a1, .regData=0x1f, .delayUs=0 },
    { .regAddr=0x36b0, .regData=0x81, .delayUs=0 },
    { .regAddr=0x36b1, .regData=0x83, .delayUs=0 },
    { .regAddr=0x36b2, .regData=0x85, .delayUs=0 },
    { .regAddr=0x36b3, .regData=0x8b, .delayUs=0 },
    { .regAddr=0x36b4, .regData=0x09, .delayUs=0 },
    { .regAddr=0x36b5, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x36b6, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x370f, .regData=0x01, .delayUs=0 },
    { .regAddr=0x3722, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3724, .regData=0x21, .delayUs=0 },
    { .regAddr=0x3771, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3772, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3773, .regData=0x05, .delayUs=0 },
    { .regAddr=0x377a, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x377b, .regData=0x1f, .delayUs=0 },
    { .regAddr=0x3905, .regData=0x8c, .delayUs=0 },
    { .regAddr=0x391d, .regData=0x02, .delayUs=0 },
    { .regAddr=0x391f, .regData=0x49, .delayUs=0 },
    { .regAddr=0x3926, .regData=0x21, .delayUs=0 },
    { .regAddr=0x3933, .regData=0x80, .delayUs=0 },
    { .regAddr=0x3934, .regData=0x03, .delayUs=0 },
    { .regAddr=0x3937, .regData=0x7b, .delayUs=0 },
    { .regAddr=0x3939, .regData=0x00, .delayUs=0 },
    { .regAddr=0x393a, .regData=0x00, .delayUs=0 },
    { .regAddr=0x39dc, .regData=0x02, .delayUs=0 },
    { .regAddr=0x3e00, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3e01, .regData=0x5d, .delayUs=0 },
    { .regAddr=0x3e02, .regData=0x40, .delayUs=0 },
    { .regAddr=0x440d, .regData=0x10, .delayUs=0 },
    { .regAddr=0x440e, .regData=0x01, .delayUs=0 },
    { .regAddr=0x4509, .regData=0x28, .delayUs=0 },
    { .regAddr=0x450d, .regData=0x32, .delayUs=0 },
    { .regAddr=0x5000, .regData=0x06, .delayUs=0 },
    { .regAddr=0x5780, .regData=0x76, .delayUs=0 },
    { .regAddr=0x5784, .regData=0x10, .delayUs=0 },
    { .regAddr=0x5785, .regData=0x04, .delayUs=0 },
    { .regAddr=0x5787, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x5788, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x5789, .regData=0x08, .delayUs=0 },
    { .regAddr=0x578a, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x578b, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x578c, .regData=0x08, .delayUs=0 },
    { .regAddr=0x578d, .regData=0x40, .delayUs=0 },
    { .regAddr=0x5790, .regData=0x08, .delayUs=0 },
    { .regAddr=0x5791, .regData=0x04, .delayUs=0 },
    { .regAddr=0x5792, .regData=0x04, .delayUs=0 },
    { .regAddr=0x5793, .regData=0x08, .delayUs=0 },
    { .regAddr=0x5794, .regData=0x04, .delayUs=0 },
    { .regAddr=0x5795, .regData=0x04, .delayUs=0 },
    { .regAddr=0x5799, .regData=0x46, .delayUs=0 },
    { .regAddr=0x579a, .regData=0x77, .delayUs=0 },
    { .regAddr=0x57a1, .regData=0x04, .delayUs=0 },
    { .regAddr=0x57a8, .regData=0xd2, .delayUs=0 },
    { .regAddr=0x57aa, .regData=0x2a, .delayUs=0 },
    { .regAddr=0x57ab, .regData=0x7f, .delayUs=0 },
    { .regAddr=0x57ac, .regData=0x00, .delayUs=0 },
    { .regAddr=0x57ad, .regData=0x00, .delayUs=0 },
    { .regAddr=0x57d9, .regData=0x46, .delayUs=0 },
    { .regAddr=0x57da, .regData=0x77, .delayUs=0 },
    { .regAddr=0x59e2, .regData=0x08, .delayUs=0 },
    { .regAddr=0x59e3, .regData=0x03, .delayUs=0 },
    { .regAddr=0x59e4, .regData=0x00, .delayUs=0 },
    { .regAddr=0x59e5, .regData=0x10, .delayUs=0 },
    { .regAddr=0x59e6, .regData=0x06, .delayUs=0 },
    { .regAddr=0x59e7, .regData=0x00, .delayUs=0 },
    { .regAddr=0x59e8, .regData=0x08, .delayUs=0 },
    { .regAddr=0x59e9, .regData=0x02, .delayUs=0 },
    { .regAddr=0x59ea, .regData=0x00, .delayUs=0 },
    { .regAddr=0x59eb, .regData=0x10, .delayUs=0 },
    { .regAddr=0x59ec, .regData=0x04, .delayUs=0 },
    { .regAddr=0x59ed, .regData=0x00, .delayUs=0 },
    { .regAddr=0x5ae0, .regData=0xfe, .delayUs=0 },
    { .regAddr=0x5ae1, .regData=0x40, .delayUs=0 },
    { .regAddr=0x5ae2, .regData=0x38, .delayUs=0 },
    { .regAddr=0x5ae3, .regData=0x30, .delayUs=0 },
    { .regAddr=0x5ae4, .regData=0x28, .delayUs=0 },
    { .regAddr=0x5ae5, .regData=0x38, .delayUs=0 },
    { .regAddr=0x5ae6, .regData=0x30, .delayUs=0 },
	{ .regAddr=0x5ae7, .regData=0x28, .delayUs=0 },
	{ .regAddr=0x5ae8, .regData=0x3f, .delayUs=0 },
	{ .regAddr=0x5ae9, .regData=0x34, .delayUs=0 },
	{ .regAddr=0x5aea, .regData=0x2c, .delayUs=0 },
	{ .regAddr=0x5aeb, .regData=0x3f, .delayUs=0 },
	{ .regAddr=0x5aec, .regData=0x34, .delayUs=0 },
	{ .regAddr=0x5aed, .regData=0x2c, .delayUs=0 },
	{ .regAddr=0x3200, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3201, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3202, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3203, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3204, .regData=0x0a, .delayUs=0 },
	{ .regAddr=0x3205, .regData=0x07, .delayUs=0 },
	{ .regAddr=0x3206, .regData=0x05, .delayUs=0 },
	{ .regAddr=0x3207, .regData=0xa7, .delayUs=0 },
	{ .regAddr=0x3208, .regData=0x0a, .delayUs=0 },
	{ .regAddr=0x3209, .regData=0x08, .delayUs=0 },
	{ .regAddr=0x320a, .regData=0x05, .delayUs=0 },
	{ .regAddr=0x320b, .regData=0xa4, .delayUs=0 },
	{ .regAddr=0x3210, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3211, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3212, .regData=0x00, .delayUs=0 },
	{ .regAddr=0x3213, .regData=0x02, .delayUs=0 },
	{ .regAddr=0x36e9, .regData=0x53, .delayUs=0 },
	{ .regAddr=0x37f9, .regData=0x53, .delayUs=0 },
//	{ .regAddr=0x0100, .regData=0x01, .delayUs=0 },  序列不能加
	
};

static drv_sensor_reg_info_t  sc4336p_streamOn_setting[] =
{
  //  { .regAddr=0x3209, .regData=0x08,  .delayUs=22000 },//2568
	{ .regAddr=0x0100, .regData= 0x01, .delayUs=0 },
};

static drv_sensor_reg_info_t  sc4336p_streamOff_setting[] =
{
	{ .regAddr=0x0100, .regData= 0x00, .delayUs=500000 }, //500ms
};

static drv_sensor_exp_param_t sc4336p_25fps_exparams =
{
    //.maxIntegrationTime = 1464,
    #if 1
    .maxIntegrationTime = 2900,  //fps=15：3000-10  
    #else
    .maxIntegrationTime = 3055,//fps=20：1839-10  fps=12:3065
    #endif
    .minIntegrationTime = 1,
    .maxAnalogGain      = 65536, //266300, //65536,//133300,
    .minAnalogGain      = 1024,
    //.lineTime           = 111304,//91022,
    .lineTime           = 91022,//111304,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 8,
};

static drv_power_setting_t sc4336p_power_up_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0}, /// 100ms
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0}  /// APB2 SENSOR_CTRL_REG 0x83c40004
};

static drv_power_setting_t sc4336p_power_down_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0},
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0}
};

static sensor_drv_params_t sc4336p_aux1_sensor_params =
{
    .sensorId     = 0x00,
    .sensorIdAddr = 0x00,
    .name         = "sc4336p",
    .slaveInfo =
    {
        .hwType      = DRV_HW_I2C,
        .slaveAddr   = 0x32,
        .channel     = 1,
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
    },
    .powerUpSettings  =
    {
        .powerSetting = sc4336p_power_up_setting,
        .size = sizeof(sc4336p_power_up_setting) / sizeof(sc4336p_power_up_setting[0]),
    },
    .powerDownSettings =
    {
        .powerSetting  = sc4336p_power_down_setting,
        .size = sizeof(sc4336p_power_down_setting) / sizeof(sc4336p_power_down_setting[0]),
    },
    .activesize =
    {
        .width  = 2568,
        .height = 1444,
    },
    .initSettings =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        //.settings    = sc4336p_2560x1440_30fps_setting,
        //.settingSize = sizeof(sc4336p_2560x1440_30fps_setting) / sizeof (sc4336p_2560x1440_30fps_setting[0]),
        .settings    = sc4336p_2560x1440_setting,
        .settingSize = sizeof(sc4336p_2560x1440_setting) / sizeof (sc4336p_2560x1440_setting[0]),

    },
	.modeSettings[0] =
	{
		.maxFps = 15,
		.minFps = 15,
		.frameLength = 3000,
		.expLineMargin = 1,
		.dim =
		{
			 .width  = 2560,
			 .height = 1440,
            //.width  = 2688,
			//.height = 1512,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_WORD,
			.direction   = DRV_DIRECTION_WRITE,
			//.settings    = sc4336p_5MP_30fps_setting,
			//.settingSize = sizeof(sc4336p_5MP_30fps_setting) / sizeof (sc4336p_5MP_30fps_setting[0]),
            .settings    = sc4336p_2560x1440_setting,
			.settingSize = sizeof(sc4336p_2560x1440_setting) / sizeof (sc4336p_2560x1440_setting[0]),
		},
		.expParams   = &sc4336p_25fps_exparams,
        //.expParams   = &sc4336p_5MP_30fps_exparams,
		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 396.0f,
            //.link_freq = 432.0f,
		},
	},
    .streamOnSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = sc4336p_streamOn_setting,
        .settingSize = sizeof(sc4336p_streamOn_setting) / sizeof (sc4336p_streamOn_setting[0]),
    },

    .streamOffSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = sc4336p_streamOff_setting,
        .settingSize = sizeof(sc4336p_streamOff_setting) / sizeof (sc4336p_streamOff_setting[0]),
    },

    .fill_exposure_reg = sc4336p_Fill_Exposure_Reg,
};


sensor_drv_params_t* load_sc4336p_sensor_driver(void);

#endif
