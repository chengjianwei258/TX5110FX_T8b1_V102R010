#include "sc2331_aux2_sensor.h"

static int oldframelength = 2400;

static isp_ret_t SC2331_aux2_Fill_Quick_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
#define MAX_CAM_NUM           3
#define MAX_SENSOR_REG_NUM    16

    isp_ret_t ret = ISP_RET_SUCCESS;
    drv_isp_updt_sensor_t sen_param;
    sensor_cfg_t cfg_info[MAX_SENSOR_REG_NUM] = {0};
    int i;

    if (pExpParam->cameraId >= MAX_CAM_NUM ||
        pRegInfo->settingSize >= MAX_SENSOR_REG_NUM)
    {
        SENSOR_ERR("Invalid camera id %d or setting size %d\n", pExpParam->cameraId, pRegInfo->settingSize);
        ret = ISP_RET_INVALID;
    }

    if (ret == ISP_RET_SUCCESS)
    {
        for(i = 0; i < pRegInfo->settingSize; i++)
        {
            cfg_info[i].reg_off = pRegInfo->settings[i].regAddr;
            cfg_info[i].reg_val = pRegInfo->settings[i].regData;
        }
        sen_param.cam_id = pExpParam->cameraId;
        sen_param.cfg_num = pRegInfo->settingSize;
        sen_param.cfg_info = &cfg_info[0];
        ret = Isp_Set_Quick_Exp_Param(&sen_param);
    }

    return ret;
}
static isp_ret_t SC2331_aux2_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
    // According to sc2336p datasheet

    if(pExpParam->analogGain<1024)
      pExpParam->analogGain=1024;


    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320e; 
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x320f;
    pRegInfo->settings[pRegInfo->settingSize].regData = (pExpParam->frameLengthLines & 0xFF) - 3;
    pRegInfo->settingSize ++;

    u64 texpLineLong=((pExpParam->expLineLong) << 5) - 3;

  	// Hold register
    pRegInfo->regAddrType = DRV_ADDR_TYPE_WORD;
    pRegInfo->regDataType = DRV_DATA_TYPE_BYTE;

    // Step 1
    //Update frame length and exposure lines to register

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e00;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 16) & 0x0F;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e01;
    pRegInfo->settings[pRegInfo->settingSize].regData = (texpLineLong >> 8) & 0xFF;
    pRegInfo->settingSize ++;

    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e02;
    pRegInfo->settings[pRegInfo->settingSize].regData = texpLineLong & 0xf0;
    pRegInfo->settingSize ++;


    /// Step 2
    /// convert gain value to register value
    //printf("frameLengthLines:%d  pExpParam->expLineLong:%d  \n",pExpParam->frameLengthLines,pExpParam->expLineLong);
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
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e07;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e07;
    pRegInfo->settingSize ++;
    pRegInfo->settings[pRegInfo->settingSize].regAddr = 0x3e08;
    pRegInfo->settings[pRegInfo->settingSize].regData = gain_reg_0x3e08;
    pRegInfo->settingSize ++;

	//Release register modification

    /// Step 3
    /// Must update the real sensor gain to pExpParam
    pExpParam->analogGain = final_gain;

    pExpParam->lastAgain = pExpParam->analogGain;
    pExpParam->lastDgain = 1024;

    SC2331_aux2_Fill_Quick_Exposure_Reg(pExpParam, pRegInfo);
    return ret;
}

isp_ret_t SC2331_aux2_Fill_Hotlevel_Reg(drv_regs_array_info_t *pRegInfo, u32* Hotlevel)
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
    if (access("/tmp/hot", F_OK) != -1)  {
            FILE *file = fopen("/tmp/hot", "r");
            s32 tmp = 0;
            if (fscanf(file, "%d", &tmp) != 1) {
                if (feof(file)) {
                    fprintf(stderr, "File is empty or no integers found at the beginning.\n");
                } else if (ferror(file)) {
                    fprintf(stderr, "Error reading file: %s\n", strerror(errno));
                }
            }

            if(tmp == -1) {
                printf("use reg[%d %d] cal hotlevel:%d\n",reg1, reg2, *Hotlevel);
            } else {
                *Hotlevel = tmp;
                printf("use hot file param set hotlevel:%d\n", tmp);
            }
            fclose(file);
    }
    return ret;
}

isp_ret_t SC2331_aux2_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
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
            ret = SC2331_aux2_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}


sensor_drv_params_t* load_sc2331_aux2_sensor_driver(void)
{
    return &sc2331_aux2_sensor_params;
}
