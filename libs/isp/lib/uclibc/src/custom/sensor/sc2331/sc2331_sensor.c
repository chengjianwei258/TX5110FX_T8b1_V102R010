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

#include "sc2331_sensor.h"

static int oldframelength = 2400;
static int hotLevelPre2331 = -1;
static isp_ret_t SC2331_Normal_Fill_Exposure_Reg1(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    sensor_cfg_t cfg_info[10] = {0};
    // According to sc2336p datasheet

    if(pExpParam->analogGain<1024)
      pExpParam->analogGain=1024;


    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320e; 
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines >> 8) & 0xFF;
    
    cfg_info[0].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[0].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320f;
    pRegInfo->settings[pRegInfo->settingSize].regData = pExpParam->frameLengthLines & 0xFF;
    
    cfg_info[1].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[1].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    if (pExpParam->expLineLong > pExpParam->frameLengthLines)
    {
        // printf("cam:%p,FLL:%d  ELL:%d  \n",pExpParam, pExpParam->frameLengthLines,pExpParam->expLineLong);
        pExpParam->expLineLong = pExpParam->frameLengthLines - 13;
    } 

    u64 texpLineLong=(pExpParam->expLineLong) << 5;

  	// Hold register
    pRegInfo->regAddrType = DRV_ADDR_TYPE_WORD;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;

    // Step 1
    //Update frame length and exposure lines to register

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e00;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 16) & 0x0F;
    
    cfg_info[2].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[2].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e01;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 8) & 0xFF;
    
    cfg_info[3].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[3].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e02;
    pRegInfo->settings[pRegInfo->settingSize].regData = texpLineLong & 0xf0;
    
    cfg_info[4].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[4].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;


    /// Step 2
    /// convert gain value to register value
    // printf("pExpParam:%p, frameLengthLines:%d  expLineLong:%d  \n",pExpParam, pExpParam->frameLengthLines,pExpParam->expLineLong);
    u64 gain_reg_0x3e08,gain_reg_0x3e06,gain_reg_0x3e07;
    u64 gain_factor = pExpParam->analogGain * 1000 / 1024;
    u64 final_gain = 1;
    if(gain_factor < 1000)
    {
        gain_factor = 1000;
    }
	if(gain_factor > 128*1000)
	{
	    gain_factor =128*1000;
	}

	if (gain_factor < 2000)
	{
		gain_reg_0x3e08 = 0x00;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 1000 / 4) * 4 ;
		final_gain = gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 4000)
	{
		gain_reg_0x3e08 = 0x08;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 2000 / 4) * 4 ;
		final_gain = 2 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 8000)
	{
		gain_reg_0x3e08 = 0x09;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 4000 / 4) * 4 ;
		final_gain = 4 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 16000)
	{
		gain_reg_0x3e08 = 0x0b;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 8000 / 4) * 4 ;
		final_gain = 8 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000)
	{
		gain_reg_0x3e08 = 0x0f;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 16000 / 4) * 4 ;
		final_gain = 16 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000*2)//open dgain begin  max digital gain 4X
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 4) * 4 ;
		final_gain = 32 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000*4)
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x01;
		gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 2 / 4) * 4 ;
		final_gain = 64 * gain_reg_0x3e07 * 8;
	}
	else
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x03;
		gain_reg_0x3e07 = 0x80;
		final_gain = 128 * 1024;
	}

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e06;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e06;
    
    cfg_info[5].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[5].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e07;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e07;
    
    cfg_info[6].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[6].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e08;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e08;
    
    cfg_info[7].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[7].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
    pRegInfo->settingSize ++;

    drv_isp_updt_sensor_t sen_param;
    sen_param.cam_id = 0;
	sen_param.cfg_num = 8;
	sen_param.cfg_info = &cfg_info[0];
	
	Isp_Set_Quick_Exp_Param(&sen_param);

	//Release register modification

    /// Step 3
    /// Must update the real sensor gain to pExpParam
    pExpParam->analogGain = final_gain;

    pExpParam->lastAgain = pExpParam->analogGain;
    pExpParam->lastDgain = 1024;
    
    return ret;
}

/*
 * Convert Q10 gain (1024 = 1x) to sc2331 gain registers 0x3e06/0x3e07/0x3e08,
 * same steps as Step 2 of SC2331_Normal_Fill_Exposure_Reg2().
 * Return the realized Q10 gain.
 */
static u64 SC2331_Gain_To_Reg(u64 gain, u32 *pReg3e06, u32 *pReg3e07, u32 *pReg3e08)
{
    u64 gain_reg_0x3e08, gain_reg_0x3e06, gain_reg_0x3e07;
    u64 gain_factor = gain * 1000 / 1024;
    u64 final_gain = 1;

    if (gain_factor < 1000)
    {
        gain_factor = 1000;
    }
    if (gain_factor > 128 * 1000)
    {
        gain_factor = 128 * 1000;
    }

    if (gain_factor < 2000)
    {
        gain_reg_0x3e08 = 0x00;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 1000 / 4) * 4;
        final_gain = gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 4000)
    {
        gain_reg_0x3e08 = 0x08;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 2000 / 4) * 4;
        final_gain = 2 * gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 8000)
    {
        gain_reg_0x3e08 = 0x09;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 4000 / 4) * 4;
        final_gain = 4 * gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 16000)
    {
        gain_reg_0x3e08 = 0x0b;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 8000 / 4) * 4;
        final_gain = 8 * gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 32000)
    {
        gain_reg_0x3e08 = 0x0f;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 16000 / 4) * 4;
        final_gain = 16 * gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 32000 * 2)
    {
        gain_reg_0x3e08 = 0x1f;
        gain_reg_0x3e06 = 0x00;
        gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 4) * 4;
        final_gain = 32 * gain_reg_0x3e07 * 8;
    }
    else if (gain_factor < 32000 * 4)
    {
        gain_reg_0x3e08 = 0x1f;
        gain_reg_0x3e06 = 0x01;
        gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 2 / 4) * 4;
        final_gain = 64 * gain_reg_0x3e07 * 8;
    }
    else
    {
        gain_reg_0x3e08 = 0x1f;
        gain_reg_0x3e06 = 0x03;
        gain_reg_0x3e07 = 0x80;
        final_gain = 128 * 1024;
    }

    *pReg3e06 = gain_reg_0x3e06;
    *pReg3e07 = gain_reg_0x3e07;
    *pReg3e08 = gain_reg_0x3e08;

    return final_gain;
}

static isp_ret_t SC2331_Normal_Fill_Exposure_Reg2(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    sensor_cfg_t cfg_info[10] = {0};
    // According to sc2336p datasheet

    if(pExpParam->analogGain<1024)
      pExpParam->analogGain=1024;


    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320e; 
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines >> 8) & 0xFF;
    
    cfg_info[0].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[0].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320f;
    pRegInfo->settings[pRegInfo->settingSize].regData = pExpParam->frameLengthLines & 0xFF;
    
    cfg_info[1].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[1].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    if (pExpParam->expLineLong > pExpParam->frameLengthLines)
    {
        // printf("cam:%p,FLL:%d  ELL:%d  \n",pExpParam, pExpParam->frameLengthLines,pExpParam->expLineLong);
        pExpParam->expLineLong = pExpParam->frameLengthLines - 36;
    } 

    u64 texpLineLong=(pExpParam->expLineLong) << 5;

  	// Hold register
    pRegInfo->regAddrType = DRV_ADDR_TYPE_WORD;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;

    // Step 1
    //Update frame length and exposure lines to register

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e00;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 16) & 0x0F;
    
    cfg_info[2].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[2].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e01;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 8) & 0xFF;
    
    cfg_info[3].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[3].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e02;
    pRegInfo->settings[pRegInfo->settingSize].regData = texpLineLong & 0xf0;
    
    cfg_info[4].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[4].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    /*
     * cfg_info (quick exp) is written to the sensor on every AOV resume. In slave
     * mode the frame is uniform only when RB rows {0x3230,0x3231} > exposure
     * (datasheet 2.1 note 4), so cap the exposure to RB rows - 1 (c708dbdf67,
     * green frame). The cut exposure is moved into the cfg_info gain after
     * Step 2, so the resume frame keeps the AE brightness.
     */
    u64 aovRbRows = SC2331_Aux1_Get_Rb_Rows(); /* row */
    u64 aovExpReq = pExpParam->expLineLong;    /* row */
    u64 aovExpCap = aovExpReq;                 /* row */
    if ((aovRbRows > 1) && (aovExpReq > aovRbRows - 1))
    {
        aovExpCap = aovRbRows - 1;
        texpLineLong = aovExpCap << 5;         /* same encoding as P1 */
        cfg_info[2].reg_val = (texpLineLong >> 16) & 0x0F;
        cfg_info[3].reg_val = (texpLineLong >> 8) & 0xFF;
        cfg_info[4].reg_val = texpLineLong & 0xF0;
    }


    /// Step 2
    /// convert gain value to register value
    // printf("pExpParam:%p, frameLengthLines:%d  expLineLong:%d  \n",pExpParam, pExpParam->frameLengthLines,pExpParam->expLineLong);
    u64 gain_reg_0x3e08,gain_reg_0x3e06,gain_reg_0x3e07;
    u64 gain_factor = pExpParam->analogGain * 1000 / 1024;
    u64 final_gain = 1;
    if(gain_factor < 1000)
    {
        gain_factor = 1000;
    }
	if(gain_factor > 128*1000)
	{
	    gain_factor =128*1000;
	}

	if (gain_factor < 2000)
	{
		gain_reg_0x3e08 = 0x00;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 1000 / 4) * 4 ;
		final_gain = gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 4000)
	{
		gain_reg_0x3e08 = 0x08;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 2000 / 4) * 4 ;
		final_gain = 2 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 8000)
	{
		gain_reg_0x3e08 = 0x09;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 4000 / 4) * 4 ;
		final_gain = 4 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 16000)
	{
		gain_reg_0x3e08 = 0x0b;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 8000 / 4) * 4 ;
		final_gain = 8 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000)
	{
		gain_reg_0x3e08 = 0x0f;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 16000 / 4) * 4 ;
		final_gain = 16 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000*2)//open dgain begin  max digital gain 4X
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x00;
		gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 4) * 4 ;
		final_gain = 32 * gain_reg_0x3e07 * 8;
	}
	else if( gain_factor < 32000*4)
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x01;
		gain_reg_0x3e07 = (gain_factor * 128 / 32000 / 2 / 4) * 4 ;
		final_gain = 64 * gain_reg_0x3e07 * 8;
	}
	else
	{
		gain_reg_0x3e08 = 0x1f;
		gain_reg_0x3e06 = 0x03;
		gain_reg_0x3e07 = 0x80;
		final_gain = 128 * 1024;
	}

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e06;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e06;
    
    cfg_info[5].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[5].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e07;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e07;
    
    cfg_info[6].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[6].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e08;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e08;
    
    cfg_info[7].reg_off = pRegInfo->settings[pRegInfo->settingSize].regAddr;
	cfg_info[7].reg_val = pRegInfo->settings[pRegInfo->settingSize].regData;
	pRegInfo->settingSize ++;

    /* Exposure capped above: scale the cfg_info gain by req/cap, max 128x */
    if (aovExpReq > aovExpCap)
    {
        u32 aovReg3e06 = 0, aovReg3e07 = 0, aovReg3e08 = 0;

        SC2331_Gain_To_Reg(final_gain * aovExpReq / aovExpCap,
                           &aovReg3e06, &aovReg3e07, &aovReg3e08);
        cfg_info[5].reg_val = aovReg3e06;
        cfg_info[6].reg_val = aovReg3e07;
        cfg_info[7].reg_val = aovReg3e08;
    }

    drv_isp_updt_sensor_t sen_param;
    sen_param.cam_id = 1;
	sen_param.cfg_num = 8;
	sen_param.cfg_info = &cfg_info[0];
	Isp_Set_Quick_Exp_Param(&sen_param);

	//Release register modification

    /// Step 3
    /// Must update the real sensor gain to pExpParam
    pExpParam->analogGain = final_gain;

    pExpParam->lastAgain = pExpParam->analogGain;
    pExpParam->lastDgain = 1024;
    
    return ret;
}


isp_ret_t SC2331_Fill_Hotlevel_Reg(drv_regs_array_info_t *pRegInfo, u32* Hotlevel)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    u8 reg1 = 0;  
    u8 reg2 = 0;  
    if (pRegInfo == NULL) {
        SENSOR_ERR("Input param is NULL!");
        return ISP_RET_INVALID;
    }

    // 遍历寄存器设置数组，查找目标寄存器
    if(ret == ISP_RET_SUCCESS){
        for (int i = 0; i < pRegInfo->settingSize; i++) {
            if (pRegInfo->settings[i].regAddr == 0x3911) {
                reg1 = pRegInfo->settings[i].regData;
            } else if (pRegInfo->settings[i].regAddr == 0x3912) {
                reg2 = pRegInfo->settings[i].regData;
            }
        }

        // 根据reg1的值设置Hotlevel
        if (reg1 >= 18) {
            *Hotlevel = 15;
        } else if (reg1 > 10) { 
            *Hotlevel = (reg1 - 10) * 2 + (reg2 / 127) - 1;
        } else {
            *Hotlevel = 0;
        }
    //  for(int i=0;i< pRegInfo->settingSize;i++)
    //     printf("pRegInfo->setting[%d]----regaddr:%x----regval:%x\n",i,pRegInfo->settings[i].regAddr,pRegInfo->settings[i].regData);
     }
    if(access("/tmp/hot",F_OK) != -1){
        printf("hotlevel:%d\n",*Hotlevel);
    }
    return ret;
}

isp_ret_t SC2331_Fill_Exposure_Reg1(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = SC2331_Normal_Fill_Exposure_Reg1(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}

isp_ret_t SC2331_Fill_Exposure_Reg2(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = SC2331_Normal_Fill_Exposure_Reg2(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}


sensor_drv_params_t* load_sc2331_sensor_driver(void)
{
    return &sc2331_sensor_params;
}
