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

#include "gc20c3_sensor.h"

static u8 regValTable[13][7] = {   
  //   0d04 0d05 0e36 0e39 04a8 04a9 0052        |  实际倍数  | Again dB|
     { 0x00,0x01,0x15,0x15,0x01,0x00,0x64},    //|  X1        | 0.00    |
     { 0x00,0x02,0x15,0x15,0x01,0x1b,0x64},    //|  X1.43     | 3.09    |
     { 0x00,0x03,0x16,0x16,0x02,0x00,0x64},    //|  X2.01     | 6.05    |
     { 0x00,0x04,0x17,0x17,0x02,0x37,0x64},    //|  X2.87     | 9.17    |
     { 0x00,0x05,0x17,0x17,0x04,0x02,0x84},    //|  X4.03     | 12.11   |
     { 0x00,0x06,0x18,0x18,0x05,0x32,0x84},    //|  X5.79     | 15.25   |
     { 0x00,0x07,0x19,0x19,0x08,0x05,0x84},    //|  X8.09     | 18.16   |
     { 0x04,0x97,0x1a,0x1a,0x0b,0x10,0x84},    //|  X11.25    | 21.03   |
     { 0x08,0x07,0x1b,0x1b,0x10,0x04,0x84},    //|  X16.07    | 24.12   |
     { 0x0a,0x4f,0x1c,0x1c,0x16,0x22,0x88},    //|  X22.54    | 27.06   |
     { 0x0c,0x07,0x1d,0x1d,0x20,0x06,0x88},    //|  X32.10    | 30.13   |
     { 0x0d,0x2f,0x1e,0x1e,0x2d,0x10,0x88},    //|  X45.26    | 33.11   |
     { 0x0e,0x07,0x20,0x20,0x3f,0x23,0x72},    //|  X63.56    | 36.06   |
	 };
static u32 gainLevelTable[14] = {
        64  ,
		91  ,
		128 ,
		183 ,
		257 ,
		370 ,
		517 ,
		720 ,
		1028,
		1442,
		2054,
		2896,
		4067,
		0xffffffff,
  };
/// This function is used to convert gain value to register value
static 	int total = sizeof(gainLevelTable) / sizeof(u32);
static isp_ret_t gc20c3_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    u32 gainRegValue = 0;
    if(pExpParam->analogGain<1024)
        pExpParam->analogGain=1024;
     
   ////// ////////expore//////////////////////////////////////////////////////////////
    pExpParam->expLineLong = pExpParam->expLineLong-1;
	if(pExpParam->expLineLong <2)
	{
      pExpParam->expLineLong = 2;
	}
	// return  0;
  	// Hold register
    pRegInfo->regAddrType = DRV_ADDR_TYPE_WORD;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;
    // Step 1/////////////////////////////////////////////////////////////////////
    //Update frame length and exposure lines to register
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x340; 
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines >> 8) & 0x3F;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x341;
    pRegInfo->settings[pRegInfo->settingSize].regData = pExpParam->frameLengthLines & 0xFF;
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x202;
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->expLineLong >> 8) & 0x3F;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x203;
    pRegInfo->settings[pRegInfo->settingSize].regData = pExpParam->expLineLong & 0xFF;
    pRegInfo->settingSize ++;

    ///////////////////// Step 2/////////////////////////////////////////////////////
    /// convert gain value to register value
	//printf("frameLengthLines0:%d , pExpParam->expLineLong:%d  \n",pExpParam->frameLengthLines,pExpParam->expLineLong);
    int i;
    u32 gain = pExpParam->analogGain/16;///////gain/1024*64,64为1gain
    //printf("TOTALgain=%d\n",gain);
	 u32 tol_dig_gain = 0;
    
	 for(i = 0; i < total; i++)
	 {
	   if((gainLevelTable[i] <= gain)&&(gain < gainLevelTable[i+1]))
	     break;
	 }
    //printf("i=%d\n",i);
    tol_dig_gain = gain*1024/gainLevelTable[i];	
    //printf("tol_dig_gain=%d\n",tol_dig_gain);
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0d04;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][0];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0d05;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][1];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0e36;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][2];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0e39;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][3];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x04a8;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][4];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x04a9;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][5];
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x0052;
    pRegInfo->settings[pRegInfo->settingSize].regData = regValTable[i][6];
    pRegInfo->settingSize ++;
    ///////////dgain/////////////////////////////
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x474;
    pRegInfo->settings[pRegInfo->settingSize].regData = (tol_dig_gain >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x475;
    pRegInfo->settings[pRegInfo->settingSize].regData = tol_dig_gain & 0xFF;
    pRegInfo->settingSize ++;

    /// Step 3
    /// Must update the real sensor gain to pExpParam
    pExpParam->analogGain = gain*16;/////////16haishi64
    return ret;
}


isp_ret_t gc20c3_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = gc20c3_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}


sensor_drv_params_t* load_gc20c3_sensor_driver(void)
{
    return &gc20c3_sensor_params;
}
