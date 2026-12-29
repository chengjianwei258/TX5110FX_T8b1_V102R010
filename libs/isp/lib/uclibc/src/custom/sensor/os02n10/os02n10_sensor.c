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

#include "os02n10_sensor.h"

static isp_ret_t os02n10_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    if(access("/tmp/exposure_dbg",F_OK) == 0)          //debug sensor drive capability
    {
		return ret;
    }

    if(pExpParam->analogGain<1024)
	{
      pExpParam->analogGain=1024;
	}
    pRegInfo->regAddrType = DRV_DATA_TYPE_BYTE;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;
    u32 exlinelong=pExpParam->expLineLong;

    if(exlinelong <2)
	{
      exlinelong = 2;
	}
    else if(exlinelong >pExpParam->frameLengthLines - 9)
	{
      exlinelong = pExpParam->frameLengthLines - 9;
	}

    // int a = 0xB;
    // int b = 0x60;

    // if (access("/tmp/sensor", F_OK) != -1)  {
    //     FILE *file = fopen("/tmp/sensor", "r");

    //     if (fscanf(file, "%d %d", &a, &b) != 2) {
    //         if (feof(file)) {
    //             fprintf(stderr, "File is empty or no integers found at the beginning.\n");
    //         } else if (ferror(file)) {
    //             fprintf(stderr, "Error reading file: %s\n", strerror(errno));
    //         }
    //     }
    //     fclose(file);
    // }

    // printf("exlinelong = %d, frameLengthLines = %d, analogGain = %d\n", exlinelong, pExpParam->frameLengthLines, pExpParam->analogGain);

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0xfd;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01;
    pRegInfo->settingSize ++;

	//framelength update for auto fps update
    //not work  we modify 0x14 0x15 vb to change frameRate
	// pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x14;
    // pRegInfo->settings[pRegInfo->settingSize].regData = a;
    // pRegInfo->settingSize ++;

    // pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x15;
    // pRegInfo->settings[pRegInfo->settingSize].regData = b;
    // pRegInfo->settingSize ++;
	
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0e;
    pRegInfo->settings[pRegInfo->settingSize].regData = (exlinelong >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0f;
    pRegInfo->settings[pRegInfo->settingSize].regData = (exlinelong >> 0) & 0xFF;
    pRegInfo->settingSize ++;
	
    /// Step 2
    /// convert gain value to register value
    
    u32 again = 16;
	u32 dgainh = 0, dgainl = 0, dgaintotal = 64;
    if (pExpParam->analogGain >= 63488)
	{
		again = 248;
		dgainh = 0x01;//4x
		dgainl = 0x00;
		dgaintotal=256;
    }
	else if(pExpParam->analogGain >= 15872)
	{
		again = 248;
		dgaintotal = ((pExpParam->analogGain << 6) / 15872) ;
		dgainh = (dgaintotal >> 8) & 0xff;
		dgainl = dgaintotal & 0xff;
	}
	else
	{
		again = pExpParam->analogGain >> 6;
		dgaintotal = pExpParam->analogGain / again;
		dgainh = (dgaintotal >> 8) & 0xff;
		dgainl = dgaintotal & 0xff;
	}

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x24;
	pRegInfo->settings[pRegInfo->settingSize].regData = again;//Again共计9位，5整数，4小数，分别存于3508，3509
	pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x1F;
	pRegInfo->settings[pRegInfo->settingSize].regData = dgainh;//Dgain共计9位，5整数，4小数，分别存于3508，3509
	pRegInfo->settingSize ++;
		
	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x20;
	pRegInfo->settings[pRegInfo->settingSize].regData = dgainl;//Dgain共计9位，5整数，4小数，分别存于3508，3509
	pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0xfe;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x02;
    pRegInfo->settingSize ++;

    /// Step 3
    /// Must update the real sensor gain to pExpParam
    pExpParam->analogGain = again * dgaintotal;
	pExpParam->lastAgain = pExpParam->analogGain;
	pExpParam->lastDgain = 1024;

    return ret;
}


isp_ret_t os02n10_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = os02n10_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}


sensor_drv_params_t* load_os02n10_sensor_driver(void)
{
    return &os02n10_sensor_params;
}
