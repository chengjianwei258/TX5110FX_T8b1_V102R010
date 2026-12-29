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

#ifndef __SC2331_AUX2_SENSOR_H__
#define __SC2331_AUX2_SENSOR_H__

#include "sensor_common.h"
#include "log_utils.h"
isp_ret_t SC2331_aux2_Fill_Hotlevel_Reg(drv_regs_array_info_t *pRegInfo, u32* Hotlevel);
isp_ret_t SC2331_aux2_Fill_Exposure_Reg(sensor_apply_exp_param_t * pExpParam, drv_regs_array_info_t * pRegInfo);
#define TRIPLE_CAM
//SC2331 All-pixel scan CSI-2_2lane 24Mhz AD:10bit Output:10bit 396Mbps Master Mode 15.00fps Integration Time: Xx.xxms Gain:XdB vts = 1125 row time=22.22us
static drv_sensor_reg_info_t  sc2331_1080p_setting[] =
{
    //{ .regAddr=0x0103, .regData=0x01, .delayUs=0 },
    { .regAddr=0x0100, .regData=0x00, .delayUs=0 },
    { .regAddr=0x36e9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x37f9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x300a, .regData=0x20, .delayUs=0 },
    { .regAddr=0x3018, .regData=0x3a, .delayUs=0 },
    { .regAddr=0x3019, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x301f, .regData=0x7c, .delayUs=0 },
    // { .regAddr=0x3032, .regData=0xa0, .delayUs=0 },
    { .regAddr=0x3200, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3201, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3202, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3203, .regData=0x32, .delayUs=0 },
    { .regAddr=0x3204, .regData=0x07, .delayUs=0 },
    { .regAddr=0x3205, .regData=0x37, .delayUs=0 },
    { .regAddr=0x3206, .regData=0x04, .delayUs=0 },
    { .regAddr=0x3207, .regData=0x0d, .delayUs=0 },
    { .regAddr=0x3208, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3209, .regData=0xe0, .delayUs=0 },
    { .regAddr=0x320a, .regData=0x03, .delayUs=0 },
    { .regAddr=0x320b, .regData=0xd4, .delayUs=0 },
    { .regAddr=0x320c, .regData=0x08, .delayUs=0 },
    { .regAddr=0x320d, .regData=0x98, .delayUs=0 },
#ifndef TRIPLE_CAM
    { .regAddr=0x320e, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x320f, .regData=0x57, .delayUs=0 },
#else
    { .regAddr=0x320e, .regData=0x0e, .delayUs=0 },
    { .regAddr=0x320f, .regData=0x31, .delayUs=0 },
#endif
    { .regAddr=0x3210, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3211, .regData=0x03, .delayUs=0 },
    { .regAddr=0x3212, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3213, .regData=0x03, .delayUs=0 },
    { .regAddr=0x3221, .regData=0x66, .delayUs=0 }, //mirror+flip
    { .regAddr=0x3222, .regData=0x01, .delayUs=0 },
    { .regAddr=0x322e, .regData=0x00, .delayUs=0 },
    { .regAddr=0x322f, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3258, .regData=0x0e, .delayUs=0 },
    { .regAddr=0x3301, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3302, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3304, .regData=0x68, .delayUs=0 },
    { .regAddr=0x3306, .regData=0x90, .delayUs=0 },
    { .regAddr=0x3308, .regData=0x18, .delayUs=0 },
    { .regAddr=0x3309, .regData=0x80, .delayUs=0 },
    { .regAddr=0x330a, .regData=0x01, .delayUs=0 },
    { .regAddr=0x330b, .regData=0x48, .delayUs=0 },
    { .regAddr=0x330d, .regData=0x18, .delayUs=0 },
    { .regAddr=0x331c, .regData=0x02, .delayUs=0 },
    { .regAddr=0x331e, .regData=0x59, .delayUs=0 },
    { .regAddr=0x331f, .regData=0x71, .delayUs=0 },
    { .regAddr=0x3333, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3334, .regData=0x40, .delayUs=0 },
    { .regAddr=0x3364, .regData=0x56, .delayUs=0 },
    { .regAddr=0x3390, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3391, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3392, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x3393, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x3394, .regData=0x2a, .delayUs=0 },
    { .regAddr=0x3395, .regData=0x2a, .delayUs=0 },
    { .regAddr=0x3396, .regData=0x48, .delayUs=0 },
    { .regAddr=0x3397, .regData=0x49, .delayUs=0 },
    { .regAddr=0x3398, .regData=0x4b, .delayUs=0 },
    { .regAddr=0x3399, .regData=0x06, .delayUs=0 },
    { .regAddr=0x339a, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x339b, .regData=0x30, .delayUs=0 },
    { .regAddr=0x339c, .regData=0x48, .delayUs=0 },
    { .regAddr=0x33ad, .regData=0x2c, .delayUs=0 },
    { .regAddr=0x33ae, .regData=0x38, .delayUs=0 },
    { .regAddr=0x33b3, .regData=0x40, .delayUs=0 },
    { .regAddr=0x349f, .regData=0x02, .delayUs=0 },
    { .regAddr=0x34a6, .regData=0x09, .delayUs=0 },
    { .regAddr=0x34a7, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x34a8, .regData=0x30, .delayUs=0 },
    { .regAddr=0x34a9, .regData=0x28, .delayUs=0 },
    { .regAddr=0x34f8, .regData=0x5f, .delayUs=0 },
    { .regAddr=0x34f9, .regData=0x28, .delayUs=0 },
    { .regAddr=0x3630, .regData=0xc6, .delayUs=0 },
    { .regAddr=0x3633, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3637, .regData=0x6b, .delayUs=0 },
    { .regAddr=0x363c, .regData=0xc1, .delayUs=0 },
    { .regAddr=0x363e, .regData=0xc2, .delayUs=0 },
    { .regAddr=0x3670, .regData=0x2e, .delayUs=0 },
    { .regAddr=0x3674, .regData=0xc5, .delayUs=0 },
    { .regAddr=0x3675, .regData=0xc7, .delayUs=0 },
    { .regAddr=0x3676, .regData=0xcb, .delayUs=0 },
    { .regAddr=0x3677, .regData=0x44, .delayUs=0 },
    { .regAddr=0x3678, .regData=0x48, .delayUs=0 },
    { .regAddr=0x3679, .regData=0x48, .delayUs=0 },
    { .regAddr=0x367c, .regData=0x08, .delayUs=0 },
    { .regAddr=0x367d, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x367e, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x367f, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x3690, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3691, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3692, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3693, .regData=0x84, .delayUs=0 },
    { .regAddr=0x3694, .regData=0x85, .delayUs=0 },
    { .regAddr=0x3695, .regData=0x8d, .delayUs=0 },
    { .regAddr=0x3696, .regData=0x9c, .delayUs=0 },
    { .regAddr=0x369c, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x369d, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x369e, .regData=0x09, .delayUs=0 },
    { .regAddr=0x369f, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x36a0, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x36ea, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x36eb, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x36ec, .regData=0x1c, .delayUs=0 },
    { .regAddr=0x36ed, .regData=0x08, .delayUs=0 },
    { .regAddr=0x370f, .regData=0x01, .delayUs=0 },
    { .regAddr=0x3722, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3724, .regData=0x20, .delayUs=0 },
    { .regAddr=0x3725, .regData=0x91, .delayUs=0 },
    { .regAddr=0x3771, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3772, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3773, .regData=0x05, .delayUs=0 },
    { .regAddr=0x377a, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x377b, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x37fa, .regData=0xcb, .delayUs=0 },
    { .regAddr=0x37fb, .regData=0x32, .delayUs=0 },
    { .regAddr=0x37fc, .regData=0x11, .delayUs=0 },
    { .regAddr=0x37fd, .regData=0x07, .delayUs=0 },
    { .regAddr=0x3900, .regData=0x19, .delayUs=0 },
    { .regAddr=0x3905, .regData=0xb8, .delayUs=0 },
    { .regAddr=0x391b, .regData=0x80, .delayUs=0 },
    { .regAddr=0x391c, .regData=0x04, .delayUs=0 },
    { .regAddr=0x391d, .regData=0x81, .delayUs=0 },
    { .regAddr=0x3933, .regData=0xc0, .delayUs=0 },
    { .regAddr=0x3934, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3940, .regData=0x72, .delayUs=0 },
    { .regAddr=0x3941, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3942, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3943, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3946, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3957, .regData=0x86, .delayUs=0 },
    { .regAddr=0x3e00, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3e01, .regData=0x95, .delayUs=0 },
    { .regAddr=0x3e02, .regData=0x30, .delayUs=0 },
    { .regAddr=0x3e08, .regData=0x00, .delayUs=0 },
    { .regAddr=0x440d, .regData=0x10, .delayUs=0 }, //396 new
    { .regAddr=0x440e, .regData=0x01, .delayUs=0 },
//    { .regAddr=0x4501, .regData=0xcc, .delayUs=0 }, //test pattern
    { .regAddr=0x4509, .regData=0x28, .delayUs=0 },
    { .regAddr=0x450d, .regData=0x10, .delayUs=0 },
    { .regAddr=0x4819, .regData=0x06, .delayUs=0 },
    { .regAddr=0x481b, .regData=0x03, .delayUs=0 },
    { .regAddr=0x481d, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x481f, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4821, .regData=0x08, .delayUs=0 },
    { .regAddr=0x4823, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4825, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4827, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4829, .regData=0x05, .delayUs=0 },
    { .regAddr=0x5780, .regData=0x66, .delayUs=0 },
    { .regAddr=0x578d, .regData=0x40, .delayUs=0 },
    { .regAddr=0x5799, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3230, .regData=0x04, .delayUs=0 }, //396 new
    { .regAddr=0x3231, .regData=0x78, .delayUs=0 }, //396 new
    { .regAddr=0x3650, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3651, .regData=0x7f, .delayUs=0 },
	{ .regAddr=0x3021, .regData=0x67, .delayUs=0 },
	{ .regAddr=0x3908, .regData=0x34, .delayUs=0 },
    { .regAddr=0x36e9, .regData=0x27, .delayUs=0 },
    { .regAddr=0x37f9, .regData=0x33, .delayUs=0 },
    // { .regAddr=0x3641, .regData=0x03, .delayUs=0 }
    { .regAddr=0x3224, .regData=0x92, .delayUs=0 }
    // { .regAddr=0x0100, .regData=0x00, .delayUs=0 },   
};

static drv_sensor_reg_info_t  sc2331_1760x980_setting[] =
{
    //{ .regAddr=0x0103, .regData=0x01, .delayUs=0 },
    { .regAddr=0x0100, .regData=0x00, .delayUs=0 },
    { .regAddr=0x36e9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x37f9, .regData=0x80, .delayUs=0 },
    { .regAddr=0x300a, .regData=0x20, .delayUs=0 },
    { .regAddr=0x3018, .regData=0x3a, .delayUs=0 },
    { .regAddr=0x3019, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x301f, .regData=0x7c, .delayUs=0 },
    // { .regAddr=0x3032, .regData=0xa0, .delayUs=0 },
    { .regAddr=0x3200, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3201, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3202, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3203, .regData=0x32, .delayUs=0 },
    { .regAddr=0x3204, .regData=0x07, .delayUs=0 },
    { .regAddr=0x3205, .regData=0x37, .delayUs=0 },
    { .regAddr=0x3206, .regData=0x04, .delayUs=0 },
    { .regAddr=0x3207, .regData=0x0d, .delayUs=0 },
    { .regAddr=0x3208, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3209, .regData=0xe0, .delayUs=0 },
    { .regAddr=0x320a, .regData=0x03, .delayUs=0 },
    { .regAddr=0x320b, .regData=0xd4, .delayUs=0 },
    { .regAddr=0x320c, .regData=0x08, .delayUs=0 },
    { .regAddr=0x320d, .regData=0x98, .delayUs=0 },
    { .regAddr=0x320e, .regData=0x0e, .delayUs=0 },
    { .regAddr=0x320f, .regData=0x31, .delayUs=0 },
    { .regAddr=0x3210, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3211, .regData=0x03, .delayUs=0 },
    { .regAddr=0x3212, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3213, .regData=0x03, .delayUs=0 },
    { .regAddr=0x3221, .regData=0x66, .delayUs=0 }, //mirror+flip
    { .regAddr=0x3222, .regData=0x01, .delayUs=0 },
    { .regAddr=0x322e, .regData=0x00, .delayUs=0 },
    { .regAddr=0x322f, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3258, .regData=0x0e, .delayUs=0 },
    { .regAddr=0x3301, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3302, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3304, .regData=0x68, .delayUs=0 },
    { .regAddr=0x3306, .regData=0x90, .delayUs=0 },
    { .regAddr=0x3308, .regData=0x18, .delayUs=0 },
    { .regAddr=0x3309, .regData=0x80, .delayUs=0 },
    { .regAddr=0x330a, .regData=0x01, .delayUs=0 },
    { .regAddr=0x330b, .regData=0x48, .delayUs=0 },
    { .regAddr=0x330d, .regData=0x18, .delayUs=0 },
    { .regAddr=0x331c, .regData=0x02, .delayUs=0 },
    { .regAddr=0x331e, .regData=0x59, .delayUs=0 },
    { .regAddr=0x331f, .regData=0x71, .delayUs=0 },
    { .regAddr=0x3333, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3334, .regData=0x40, .delayUs=0 },
    { .regAddr=0x3364, .regData=0x56, .delayUs=0 },
    { .regAddr=0x3390, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3391, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3392, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x3393, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x3394, .regData=0x2a, .delayUs=0 },
    { .regAddr=0x3395, .regData=0x2a, .delayUs=0 },
    { .regAddr=0x3396, .regData=0x48, .delayUs=0 },
    { .regAddr=0x3397, .regData=0x49, .delayUs=0 },
    { .regAddr=0x3398, .regData=0x4b, .delayUs=0 },
    { .regAddr=0x3399, .regData=0x06, .delayUs=0 },
    { .regAddr=0x339a, .regData=0x0a, .delayUs=0 },
    { .regAddr=0x339b, .regData=0x30, .delayUs=0 },
    { .regAddr=0x339c, .regData=0x48, .delayUs=0 },
    { .regAddr=0x33ad, .regData=0x2c, .delayUs=0 },
    { .regAddr=0x33ae, .regData=0x38, .delayUs=0 },
    { .regAddr=0x33b3, .regData=0x40, .delayUs=0 },
    { .regAddr=0x349f, .regData=0x02, .delayUs=0 },
    { .regAddr=0x34a6, .regData=0x09, .delayUs=0 },
    { .regAddr=0x34a7, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x34a8, .regData=0x30, .delayUs=0 },
    { .regAddr=0x34a9, .regData=0x28, .delayUs=0 },
    { .regAddr=0x34f8, .regData=0x5f, .delayUs=0 },
    { .regAddr=0x34f9, .regData=0x28, .delayUs=0 },
    { .regAddr=0x3630, .regData=0xc6, .delayUs=0 },
    { .regAddr=0x3633, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3637, .regData=0x6b, .delayUs=0 },
    { .regAddr=0x363c, .regData=0xc1, .delayUs=0 },
    { .regAddr=0x363e, .regData=0xc2, .delayUs=0 },
    { .regAddr=0x3670, .regData=0x2e, .delayUs=0 },
    { .regAddr=0x3674, .regData=0xc5, .delayUs=0 },
    { .regAddr=0x3675, .regData=0xc7, .delayUs=0 },
    { .regAddr=0x3676, .regData=0xcb, .delayUs=0 },
    { .regAddr=0x3677, .regData=0x44, .delayUs=0 },
    { .regAddr=0x3678, .regData=0x48, .delayUs=0 },
    { .regAddr=0x3679, .regData=0x48, .delayUs=0 },
    { .regAddr=0x367c, .regData=0x08, .delayUs=0 },
    { .regAddr=0x367d, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x367e, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x367f, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x3690, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3691, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3692, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3693, .regData=0x84, .delayUs=0 },
    { .regAddr=0x3694, .regData=0x85, .delayUs=0 },
    { .regAddr=0x3695, .regData=0x8d, .delayUs=0 },
    { .regAddr=0x3696, .regData=0x9c, .delayUs=0 },
    { .regAddr=0x369c, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x369d, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x369e, .regData=0x09, .delayUs=0 },
    { .regAddr=0x369f, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x36a0, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x36ea, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x36eb, .regData=0x0c, .delayUs=0 },
    { .regAddr=0x36ec, .regData=0x1c, .delayUs=0 },
    { .regAddr=0x36ed, .regData=0x08, .delayUs=0 },
    { .regAddr=0x370f, .regData=0x01, .delayUs=0 },
    { .regAddr=0x3722, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3724, .regData=0x20, .delayUs=0 },
    { .regAddr=0x3725, .regData=0x91, .delayUs=0 },
    { .regAddr=0x3771, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3772, .regData=0x05, .delayUs=0 },
    { .regAddr=0x3773, .regData=0x05, .delayUs=0 },
    { .regAddr=0x377a, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x377b, .regData=0x0f, .delayUs=0 },
    { .regAddr=0x37fa, .regData=0xcb, .delayUs=0 },
    { .regAddr=0x37fb, .regData=0x32, .delayUs=0 },
    { .regAddr=0x37fc, .regData=0x11, .delayUs=0 },
    { .regAddr=0x37fd, .regData=0x07, .delayUs=0 },
    { .regAddr=0x3900, .regData=0x19, .delayUs=0 },
    { .regAddr=0x3905, .regData=0xb8, .delayUs=0 },
    { .regAddr=0x391b, .regData=0x80, .delayUs=0 },
    { .regAddr=0x391c, .regData=0x04, .delayUs=0 },
    { .regAddr=0x391d, .regData=0x81, .delayUs=0 },
    { .regAddr=0x3933, .regData=0xc0, .delayUs=0 },
    { .regAddr=0x3934, .regData=0x08, .delayUs=0 },
    { .regAddr=0x3940, .regData=0x72, .delayUs=0 },
    { .regAddr=0x3941, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3942, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3943, .regData=0x09, .delayUs=0 },
    { .regAddr=0x3946, .regData=0x10, .delayUs=0 },
    { .regAddr=0x3957, .regData=0x86, .delayUs=0 },
    { .regAddr=0x3e00, .regData=0x00, .delayUs=0 },
    { .regAddr=0x3e01, .regData=0x95, .delayUs=0 },
    { .regAddr=0x3e02, .regData=0x30, .delayUs=0 },
    { .regAddr=0x3e08, .regData=0x00, .delayUs=0 },
    { .regAddr=0x440d, .regData=0x10, .delayUs=0 }, //396 new
    { .regAddr=0x440e, .regData=0x01, .delayUs=0 },
//    { .regAddr=0x4501, .regData=0xcc, .delayUs=0 }, //test pattern
    { .regAddr=0x4509, .regData=0x28, .delayUs=0 },
    { .regAddr=0x450d, .regData=0x10, .delayUs=0 },
    { .regAddr=0x4819, .regData=0x06, .delayUs=0 },
    { .regAddr=0x481b, .regData=0x03, .delayUs=0 },
    { .regAddr=0x481d, .regData=0x0b, .delayUs=0 },
    { .regAddr=0x481f, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4821, .regData=0x08, .delayUs=0 },
    { .regAddr=0x4823, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4825, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4827, .regData=0x03, .delayUs=0 },
    { .regAddr=0x4829, .regData=0x05, .delayUs=0 },
    { .regAddr=0x5780, .regData=0x66, .delayUs=0 },
    { .regAddr=0x578d, .regData=0x40, .delayUs=0 },
    { .regAddr=0x5799, .regData=0x06, .delayUs=0 },
    { .regAddr=0x3230, .regData=0x04, .delayUs=0 }, //396 new
    { .regAddr=0x3231, .regData=0x78, .delayUs=0 }, //396 new
    { .regAddr=0x3650, .regData=0x33, .delayUs=0 },
    { .regAddr=0x3651, .regData=0x7f, .delayUs=0 },
	{ .regAddr=0x3021, .regData=0x67, .delayUs=0 },
	{ .regAddr=0x3908, .regData=0x34, .delayUs=0 },
    { .regAddr=0x36e9, .regData=0x27, .delayUs=0 },
    { .regAddr=0x37f9, .regData=0x33, .delayUs=0 },
    // { .regAddr=0x3641, .regData=0x03, .delayUs=0 }
    { .regAddr=0x3224, .regData=0x92, .delayUs=0 }
    // { .regAddr=0x0100, .regData=0x00, .delayUs=0 },   
};


static drv_sensor_reg_info_t  sc2331_aux2_hotlevel_setting[] =
{
	{ .regAddr = 0x3911, .regData = 0x00, .delayUs = 0 },
	{ .regAddr = 0x3912, .regData = 0x00, .delayUs = 0 },
	//{ .regAddr=0x0100, .regData= 0x00, .delayUs=500000 }, //500ms
};
static drv_sensor_reg_info_t  sc2331_streamOn_setting[] =
{
	{ .regAddr=0x0100, .regData= 0x01, .delayUs=0 },
};

static drv_sensor_reg_info_t  sc2331_streamOff_setting[] =
{
	{ .regAddr=0x0100, .regData= 0x00, .delayUs=0 }, //500ms
};

static drv_sensor_exp_param_t sc2331_30fps_exparams =
{
    .maxIntegrationTime = 1120,
    .minIntegrationTime = 8,
    .maxAnalogGain      = 128*1024,
    .minAnalogGain      = 1024,
    .lineTime           = 121362,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 1,
};
static drv_sensor_exp_param_t sc2331_20fps_exparams =
{
    .maxIntegrationTime = 1120,
    .minIntegrationTime = 8,
    .maxAnalogGain      = 128*1024,
    .minAnalogGain      = 1024,
    .lineTime           = 121362,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 1,
};
static drv_sensor_exp_param_t sc2331_15fps_exparams =
{
    .maxIntegrationTime = 4450,
    .minIntegrationTime = 2,
    .maxAnalogGain      = 128*1024,
    .minAnalogGain      = 1024,
    .lineTime           = 113778,
    .limitShortMid      = 0,
    .limitLong          = 0,
    .expLineMargin      = 7,
};

static drv_power_setting_t sc2331_power_up_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0}, /// 100ms
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0}  /// APB2 SENSOR_CTRL_REG 0x83c40004
};

static drv_power_setting_t sc2331_power_down_setting[] =
{
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x00, .delayUs = 0},
    {.type = DRV_POWER_REG, .regAddr = 0x83c40004, .bitMask  = 0x01, .bitVal = 0x01, .delayUs = 0}
};

static sensor_drv_params_t sc2331_aux2_sensor_params =
{
    .sensorId     = 0x5c,
    .sensorIdAddr = 0x3108,
    .name         = "sc2331",
    .slaveInfo =
    {
        .hwType      = DRV_HW_I2C,
        .slaveAddr   = (0x30),
        .channel     = 2,
        .regDataType = DRV_ADDR_TYPE_BYTE,
        .regAddrType = DRV_DATA_TYPE_WORD,
    },
    .powerUpSettings  =
    {
        .powerSetting = sc2331_power_up_setting,
        .size = sizeof(sc2331_power_up_setting) / sizeof(sc2331_power_up_setting[0]),
    },
    .powerDownSettings =
    {
        .powerSetting  = sc2331_power_down_setting,
        .size = sizeof(sc2331_power_down_setting) / sizeof(sc2331_power_down_setting[0]),
    },
    .activesize =
    {
        .width  = 1920,
        .height = 1080
    },
    .initSettings =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = NULL,
        .settingSize = 0,
    },
	.modeSettings[0] =
	{
		.maxFps = 11.5,
		.minFps = 8,
		.frameLength = 0xc57,
		.expLineMargin = 7,
		.dim =
		{
			.width  = 1920,
			.height = 1080,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_WORD,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = sc2331_1080p_setting,
			.settingSize = sizeof(sc2331_1080p_setting) / sizeof (sc2331_1080p_setting[0]),
		},
		.expParams   = &sc2331_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 396.00f,
		},
	},
	.modeSettings[1] =
	{
		.maxFps = 10,
		.minFps = 10,
		.frameLength = 0xe31,
		.expLineMargin = 7,
		.dim =
		{
			.width  = 1760,
			.height = 980,
		},
		.hdrMode   = SENSOR_NORMAL_MODE,
		.regConfig =
		{
			.regDataType = DRV_DATA_TYPE_BYTE,
			.regAddrType = DRV_ADDR_TYPE_WORD,
			.direction   = DRV_DIRECTION_WRITE,
			.settings    = sc2331_1760x980_setting,
			.settingSize = sizeof(sc2331_1760x980_setting) / sizeof (sc2331_1760x980_setting[0]),
		},
		.expParams   = &sc2331_15fps_exparams,

		.intf = {
			.ln_cfg = {
				.dat_num = 2,
			},
			.link_freq = 396.00f,
		},
	},

    .streamOnSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = sc2331_streamOn_setting,
        .settingSize = sizeof(sc2331_streamOn_setting) / sizeof (sc2331_streamOn_setting[0]),
    },

    .streamOffSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD,
        .direction   = DRV_DIRECTION_WRITE,
        .settings    = sc2331_streamOff_setting,
        .settingSize = sizeof(sc2331_streamOff_setting) / sizeof (sc2331_streamOff_setting[0]),
    },
    .hotlevelSetting =
    {
        .regDataType = DRV_DATA_TYPE_BYTE,
        .regAddrType = DRV_ADDR_TYPE_WORD, 
        .direction   = DRV_DIRECTION_READ,
        .settings    = sc2331_aux2_hotlevel_setting,
        .settingSize = sizeof(sc2331_aux2_hotlevel_setting) / sizeof (sc2331_aux2_hotlevel_setting[0]),
    },
    .fill_hotlevel_reg = SC2331_aux2_Fill_Hotlevel_Reg,

    .fill_exposure_reg = SC2331_aux2_Fill_Exposure_Reg,
};


sensor_drv_params_t* load_sc2331_sensor_driver(void);

#endif
