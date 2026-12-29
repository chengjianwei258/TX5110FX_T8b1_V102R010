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

#include "sc850sl_sensor.h"
#include "log_utils.h"

struct gain_tbl_info_s {
	u16 gainMin;
	u16 gainMax;
	u16 idxBase;
	u16 idxEnd;
	u8  regGain;
	u8  regGainFineBase;
	u8  regGainFineStep;
};

static struct gain_tbl_info_s AgainInfo[6] = {
	{
		.gainMin = 1024,
		.gainMax = 2047,
		.idxBase = 0,
		.idxEnd = 62,
		.regGain = 0x03,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
	{
		.gainMin = 2048,
		.gainMax = 3199,
		.idxBase = 63,
		.idxEnd = 98,
		.regGain = 0x07,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
	{
		.gainMin = 3200,
		.gainMax = 6399,
		.idxBase = 99,
		.idxEnd = 163,
		.regGain = 0x23,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
	{
		.gainMin = 6400,
		.gainMax = 12799,
		.idxBase = 164,
		.idxEnd = 227,
		.regGain = 0x27,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
	{
		.gainMin = 12800,
		.gainMax = 25599,
		.idxBase = 228,
		.idxEnd = 291,
		.regGain = 0x2f,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
	{
		.gainMin = 25600,
		.gainMax = 50799,
		.idxBase = 292,
		.idxEnd = 355,
		.regGain = 0x3f,
		.regGainFineBase = 0x40,
		.regGainFineStep = 1,
	},
};
static int match_again_idx(u32 gain, u16 *idx, u16 *fine_idx, u32 *real_gain)
{
	u8 tbl_num = sizeof(AgainInfo)/sizeof(struct gain_tbl_info_s);
	u8 i;
	int ratio;
	float fine_offset;

	for (i = 0; i < tbl_num; i++) {
		if (gain <= AgainInfo[i].gainMax)
			break;
	}

	if (i >= tbl_num) {
		*idx = 5;
		*fine_idx = (0x7f -0x40);
		//SENSOR_WARN("error.\n");
		*real_gain = 50799;
		return -1;
	}

	*idx = i;

	ratio = AgainInfo[i].idxEnd - AgainInfo[i].idxBase +1;
	fine_offset = (float)(AgainInfo[i].gainMax - AgainInfo[i].gainMin)/ratio;
	*fine_idx = (gain - AgainInfo[i].gainMin) / fine_offset -1;

	*real_gain = (u32)(AgainInfo[*idx].gainMin + fine_offset * (*fine_idx));

	return 0;
}

static struct gain_tbl_info_s DgainInfo[4] = {
	{
		.gainMin = 1024,
		.gainMax = 2047,
		.idxBase = 0,
		.idxEnd = 62,
		.regGain = 0x00,
		.regGainFineBase = 0x80,
		.regGainFineStep = 2,
	},
	{
		.gainMin = 2048,
		.gainMax = 4095,
		.idxBase = 63,
		.idxEnd = 126,
		.regGain = 0x01,
		.regGainFineBase = 0x80,
		.regGainFineStep = 2,
	},
	{
		.gainMin = 4096,
		.gainMax = 8191,
		.idxBase = 127,
		.idxEnd = 190,
		.regGain = 0x03,
		.regGainFineBase = 0x80,
		.regGainFineStep = 2,
	},
	{
		.gainMin = 8192,
		.gainMax = 8192,
		.idxBase = 191,
		.idxEnd = 191,
		.regGain = 0x07,
		.regGainFineBase = 0x80,
		.regGainFineStep = 2,
	},

};
static int match_dgain_idx(u32 gain, u16 *idx, u16 *fine_idx, u32 *real_gain)
{
	u8 tbl_num = sizeof(DgainInfo)/sizeof(struct gain_tbl_info_s);
	u8 i;
	int ratio;
	float fine_offset;

	for (i = 0; i < tbl_num; i++) {
		if (gain <= DgainInfo[i].gainMax)
			break;
	}

	if (i >= tbl_num) {
		*idx = 3;
		*fine_idx = 0;
		*real_gain = 8192;
		//SENSOR_WARN("error.\n");
		return -1;
	}

	*idx = i;

	ratio = DgainInfo[i].idxEnd - DgainInfo[i].idxBase +1;
	fine_offset = (float)(DgainInfo[i].gainMax - DgainInfo[i].gainMin)/ratio;
	*fine_idx = (gain - DgainInfo[i].gainMin) / fine_offset;

	*real_gain = (u32)(DgainInfo[*idx].gainMin + fine_offset * (*fine_idx));

	return 0;
}

static isp_ret_t SC850SL_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{

	isp_ret_t ret = ISP_RET_SUCCESS;
	if(pExpParam->expLineLong > pExpParam->frameLengthLines-4)//2 to frameLengthLines-4
		pExpParam->expLineLong = pExpParam->frameLengthLines-4;


	u32 lines = pExpParam->expLineLong;

	pRegInfo->regAddrType = DRV_ADDR_TYPE_WORD;
	pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;

	//frameLengthLines VTS
	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320e;
	pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines >> 8) & 0xFF;
	pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320f;
	pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines) & 0xFF;
	pRegInfo->settingSize ++;

	// Step 1 exp update
	//exp
	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e00;
	pRegInfo->settings[pRegInfo->settingSize].regData = (lines>>12) & 0x0f;
	pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e01;
	pRegInfo->settings[pRegInfo->settingSize].regData = (lines>>4) & 0xff;
	pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e02;
	pRegInfo->settings[pRegInfo->settingSize].regData = (lines>>0) & 0xf0;;
	pRegInfo->settingSize ++;

	// Step 2 gain update
	// convert gain value to register value
	if(pExpParam->analogGain < 1024)
		pExpParam->analogGain = 1024;

    u32 gain = pExpParam->analogGain;
    u32 again = 0, ret_again;
    u32 dgain = 0, ret_dgain;

    SENSOR_INFO("VTS:%d lines:%d  Gain:%d\n", pExpParam->frameLengthLines,lines ,gain);

    if (gain <= 1024)
		gain = 1024;

	if (gain > 50799) {//use dgain
		dgain = gain *1024 / 50799;
		again = 50799;
	} else
		again = gain;

	u16 again_idx, fine_again_idx;
	u16 reg_again, reg_fine_again;

	/* find Again register setting. */
	match_again_idx(again, &again_idx, &fine_again_idx, &ret_again);

	reg_again = AgainInfo[again_idx].regGain;
	reg_fine_again = (AgainInfo[again_idx].regGainFineBase + fine_again_idx) * AgainInfo[again_idx].regGainFineStep;
	if (reg_fine_again > 0x7f)
		reg_fine_again = 0x7f;

	SENSOR_INFO("regagain:%#x, reg_fine_again:%#x\n", reg_again, reg_fine_again);

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e08;
	pRegInfo->settings[pRegInfo->settingSize].regData = reg_again;
	pRegInfo->settingSize ++;
	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e09;
	pRegInfo->settings[pRegInfo->settingSize].regData = reg_fine_again;
	pRegInfo->settingSize ++;

	if (dgain) {
		/* find Dgain register setting. */
		u16 dgain_idx, fine_dgain_idx;
		u16 reg_dgain, reg_fine_dgain;

		if (dgain > 8192) {
			dgain = 8192;
		}

		match_dgain_idx(dgain, &dgain_idx, &fine_dgain_idx, &ret_dgain);
		reg_dgain = DgainInfo[dgain_idx].regGain;
		if (dgain < 8192)
			reg_fine_dgain = DgainInfo[dgain_idx].regGainFineBase + fine_dgain_idx * DgainInfo[dgain_idx].regGainFineStep;
		else
			reg_fine_dgain = 0x80;

		if (reg_fine_again > 0xfe)
			reg_fine_again = 0xfe;

		SENSOR_INFO("regdgain:%#x, reg_fine_dgain:%#x\n", reg_dgain, reg_fine_dgain);

		pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e06;
		pRegInfo->settings[pRegInfo->settingSize].regData = reg_dgain;
		pRegInfo->settingSize ++;
		pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e07;
		pRegInfo->settings[pRegInfo->settingSize].regData = reg_fine_dgain;
		pRegInfo->settingSize ++;
	}

	gain = dgain ? ret_again * ret_dgain / 1024 : ret_again;

	// Step 3
	// Must update the real sensor gain to pExpParam
	pExpParam->analogGain = gain;

	return ret;
}

isp_ret_t SC850SL_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;

    if (pExpParam == NULL || pRegInfo == NULL)
    {
        SENSOR_ERR("Input param is NULL ! ");
        ret = ISP_RET_INVALID;
    }

    if (ret == ISP_RET_SUCCESS)
    {
        if (pExpParam->hdrMode == SENSOR_NORMAL_MODE)
        {
            ret = SC850SL_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}

sensor_drv_params_t* load_sc850sl_sensor_driver(void)
{
	// sc850sl_sensor_params.slaveInfo.slaveAddr = (0x60 >> 1);
	// sc850sl_sensor_params.slaveInfo.channel = 1;
    return &sc850sl_sensor_params;
}

static sensor_drv_params_t sc850sl_aux1_sensor_params;

sensor_drv_params_t* load_sc850sl_aux1_sensor_driver(void)
{
	memcpy(&sc850sl_aux1_sensor_params, &sc850sl_sensor_params, sizeof(sensor_drv_params_t));

	sc850sl_aux1_sensor_params.name = "sc850sl_aux1";
	sc850sl_aux1_sensor_params.slaveInfo.slaveAddr = (0x64 >> 1);
	sc850sl_aux1_sensor_params.slaveInfo.channel = 1;
    return &sc850sl_aux1_sensor_params;
}
