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

#include "os04l10_sensor.h"

static u8 regValTable[26][7] = {
	 //2b3    2b4    2b8    2b9    515    519    2d9
    {0x00,  0x00,  0x01,  0x00,  0x30,  0x1e,  0x5C},  //0-1x

    {0x20,  0x00,  0x01,  0x0B,  0x30,  0x1e,  0x5C},
    {0x01,  0x00,  0x01,  0x19,  0x30,  0x1d,  0x5B},
    {0x21,  0x00,  0x01,  0x2A,  0x30,  0x1e,  0x5C},
    {0x02,  0x00,  0x02,  0x00,  0x30,  0x1e,  0x5C},  //4-2x

    {0x22,  0x00,  0x02,  0x17,  0x30,  0x1d,  0x5B},
    {0x03,  0x00,  0x02,  0x33,  0x20,  0x16,  0x54},
    {0x23,  0x00,  0x03,  0x14,  0x20,  0x17,  0x55},
    {0x04,  0x00,  0x04,  0x00,  0x20,  0x17,  0x55},  //8-4x

    {0x24,  0x00,  0x04,  0x2F,  0x20,  0x19,  0x57},
    {0x05,  0x00,  0x05,  0x26,  0x20,  0x19,  0x57},
    {0x25,  0x00,  0x06,  0x28,  0x20,  0x1b,  0x59},
    {0x0c,  0x00,  0x08,  0x00,  0x20,  0x1d,  0x5B},  //12-8x

    {0x2C,  0x00,  0x09,  0x1E,  0x20,  0x1f,  0x5D},
    {0x0D,  0x00,  0x0B,  0x0C,  0x20,  0x21,  0x5F},
    {0x2D,  0x00,  0x0D,  0x11,  0x20,  0x24,  0x62},
    {0x1C,  0x00,  0x10,  0x00,  0x20,  0x26,  0x64},  //16-16x

    {0x3C,  0x00,  0x12,  0x3D,  0x18,  0x2a,  0x68},
    {0x5C,  0x00,  0x16,  0x19,  0x18,  0x2c,  0x6A},
    {0x7C,  0x00,  0x1A,  0x22,  0x18,  0x2e,  0x6C},
    {0x9C,  0x00,  0x20,  0x00,  0x18,  0x32,  0x70},  //20-32x

    {0xBC,  0x00,  0x25,  0x3A,  0x18,  0x35,  0x73},
    {0xDC,  0x00,  0x2C,  0x33,  0x10,  0x36,  0x74},
    {0xFC,  0x00,  0x35,  0x05,  0x10,  0x38,  0x76},
    {0x1C,  0x01,  0x40,  0x00,  0x10,  0x3c,  0x7A},  //24-64x

    {0x3C,  0x01,  0x4B,  0x35,  0x10,  0x42,  0x80},
};

static u32 gainLevelTable[27] = {
		64, //0-1x

	75,
	89,
	106,
	128, //4-2x

	151,
	179,
	212,
	256,  //8-4x

	303,
	358,
	424,
	512,  //12-8x

	606,
	716,
	849,
	1024,  //16-16x

	1213,  //17-18.95x
	1433,  //18-22.39x
	1698,
	2048,  //20-32x

	2426,
	2867,
	3397,
	4096,  //24-64x

	4853,
	 0xffffffff,
};
/// This function is used to convert gain value to register value
static 	int total = sizeof(gainLevelTable) / sizeof(u32);

#define SENSOR_MAXGAIN      (32768*15750 /1024)//32XAGAIN 15XDGAIN

static isp_ret_t os04l10_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;

    if(access("/tmp/exposure_dbg",F_OK) == 0)          //debug sensor drive capability
    {
		return ret;
    }

    if (pExpParam->expLineLong >= pExpParam->frameLengthLines - 32)
		pExpParam->expLineLong = pExpParam->frameLengthLines - 32;

    u32 gainRegValue = 0;
    u32 frameLengthLines = 0;
    if (pExpParam->frameLengthLines >= 1436)
		frameLengthLines = pExpParam->frameLengthLines - 1436;
	else
		frameLengthLines = 0;

    if(pExpParam->analogGain<1024)
      pExpParam->analogGain=1024;

    pExpParam->expLineLong=pExpParam->expLineLong-1;

  	// Hold register
    pRegInfo->regAddrType = DRV_ADDR_TYPE_BYTE;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;

    // Step 1
    //Update frame length and exposure lines to register
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0xfd;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01 ;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x05;
    pRegInfo->settings[pRegInfo->settingSize].regData = (frameLengthLines >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x06;
    pRegInfo->settings[pRegInfo->settingSize].regData = frameLengthLines & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x03;
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->expLineLong >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x04;
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->expLineLong >> 0) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x01;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01;
    pRegInfo->settingSize ++;

	//static int countExp =0;
	//if(200 == countExp++ % 201)
	//printf("###os04l10 pExpParam->frameLengthLines=%d, pExpParam->analogGain %d  pExpParam->expLineLong %d\n", pExpParam->frameLengthLines, pExpParam->analogGain, pExpParam->expLineLong);

    u64 gain = pExpParam->analogGain;
    u64 gain_factor;
    u64 gain_reg_page01_24,gain_reg_page05_37,gain_reg_page05_39,gain_reg_page01_24_H,gain_reg_page01_24_L,Again,Dgain_reg,Dgain;

    if (gain <= 1024) {
        gain = 1024;
    } else if (gain > SENSOR_MAXGAIN) {
        gain = SENSOR_MAXGAIN;
    }
    gain_factor = gain;
    // printf("--------------gainfactor:%lld-------------\n",gain_factor);
    // if(gain_factor < 1000*1024) gain_factor = 1000*1024;
	// if(gain_factor > 480*1000*1024) gain_factor =480*1000*1024;

    if (gain_factor < 15872)//15.5*1024
    {
		gain_reg_page01_24_H = gain_factor/1024  ;
        gain_reg_page01_24_L = (gain_factor-(gain_reg_page01_24_H*1024))/64 ;
        gain_reg_page01_24 =  ((gain_reg_page01_24_H&0xf)<<4) + (gain_reg_page01_24_L&0xf);
        Again = (gain_reg_page01_24_H*1024) + gain_reg_page01_24_L*64;
        Dgain_reg = gain_factor* 64 /Again;
		gain_reg_page05_37 = (Dgain_reg>>8)&0xff;
		gain_reg_page05_39 = Dgain_reg&0xff; ;//update fine dgain accuracy
        Dgain = (gain_reg_page05_37*0x100+gain_reg_page05_39)*16;
    }
   	else if( gain_factor < 504*1024)//32*15.5
	{
		gain_reg_page01_24 = 0xF8;
        Again = 15872;
        Dgain_reg = gain_factor* 64 /15872;
		gain_reg_page05_37 = (Dgain_reg>>8)&0xff;
		gain_reg_page05_39 = Dgain_reg&0x00ff; ;//update fine dgain accuracy
        Dgain = (gain_reg_page05_37*0x100+gain_reg_page05_39)*16;
	}
    else //max=15.5*32*1024
    {
        gain_reg_page01_24 = 0x1f;
        gain_reg_page05_37 = 0x07;
        gain_reg_page05_39 = 0xff;

	}

    pExpParam->analogGain = Again * Dgain / 1024;
    //printf("Gain:%lld Again:%lld Dgain:%lld \n", gain,Again,Dgain);
    //printf("gain_reg_page01_24:%lld gain_reg_page05_37:%lld gain_reg_page05_39:%lld \n",gain_reg_page01_24,gain_reg_page05_37,gain_reg_page05_39);
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0xfd;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01 ;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x24;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_page01_24;//0x80 ;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x01;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01 ;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0xfd;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x05 ;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x37;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_page05_37;//0x00 ;
    pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x39;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_page05_39;//0x80 ;
    pRegInfo->settingSize ++;

	pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x01;
    pRegInfo->settings[pRegInfo->settingSize].regData = 0x01 ;
    pRegInfo->settingSize ++;


	return ISP_RET_SUCCESS;


}
isp_ret_t os04l10_Fill_Hotlevel_Reg(drv_regs_array_info_t *pRegInfo, u32* Hotlevel)
{
    isp_ret_t ret = ISP_RET_SUCCESS;

   if ( pRegInfo == NULL)
    {
        SENSOR_ERR("Input param is NULL ! ");
        ret = ISP_RET_INVALID;
    }

    if (ret == ISP_RET_SUCCESS)
    {
        // for(int i=0;i< pRegInfo->settingSize;i++)
        // SENSOR_ERR("pRegInfo->setting[%d]----regaddr:%x----regval:%x",i,pRegInfo->settings[i].regAddr,pRegInfo->settings[i].regData);
    }

    return ret ;
}

isp_ret_t os04l10_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = os04l10_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}


sensor_drv_params_t* load_os04l10_sensor_driver(void)
{
    return &os04l10_sensor_params;
}
