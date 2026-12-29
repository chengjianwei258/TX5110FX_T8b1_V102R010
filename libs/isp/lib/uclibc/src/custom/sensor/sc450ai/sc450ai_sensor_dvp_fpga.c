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

#include "sc450ai_sensor_dvp_fpga.h"
#include "log_utils.h"

///add by dzz for  AUTO SWITCH AI MODEL

//th1,the lower threshold ,before th1 is normal mode,after th1 is using AI model 1
#define th11 55000
#define th12 68000
//th2,the higher threshold ,before th2 is using AI model 1,after th2 is using AI model 2
#define th21 700000
#define th22 900000
//the size of stable window
#define timestep 1
static int is_high = 0;
static int is_middle = 0;
static int is_low = 0;
static int count =0;
static int status = 100;//current_model stat

#define ALG_BYPASS 0
#define ALG_NFR 1
#define ALG_RFR 2
/// add end

static isp_ret_t SC450AI_Normal_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{

    isp_ret_t ret = ISP_RET_SUCCESS;
    return ret;
}
isp_ret_t SC450AI_DVP_FPGA_Fill_Exposure_Reg(sensor_apply_exp_param_t *pExpParam, drv_regs_array_info_t *pRegInfo)
{
    isp_ret_t ret = ISP_RET_SUCCESS;
	return ret;
    if (pExpParam == NULL || pRegInfo == NULL)
    {
        SENSOR_ERR("Input param is NULL ! ");
        ret = ISP_RET_INVALID;
    }

    if (ret == ISP_RET_SUCCESS)
    {
        if (pExpParam->hdrMode == SENSOR_NORMAL_MODE)
        {
            //printf("!!!AE!!!AE!!!AE!!!AE!!!AE!!!AE!!!AE\n");
            ret = SC450AI_Normal_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else if(pExpParam->hdrMode == SENSOR_DOL2_MODE)
        {
            //ret = SC450AI_DOL2_Fill_Exposure_Reg(pExpParam, pRegInfo);
        }
        else
        {
            SENSOR_ERR("Sensor driver don't support this hdr mode %d now", pExpParam->hdrMode);
        }
    }

    return ret ;
}

sensor_drv_params_t* load_sc450ai_dvp_fpga_sensor_driver(void)
{
    SC450AI_DVP_sensor_params.slaveInfo.channel = 0;
    SC450AI_DVP_sensor_params.powerUpSettings.powerSetting = SC450AI_sensor0_power_up_setting;
    SC450AI_DVP_sensor_params.powerUpSettings.size = sizeof(SC450AI_sensor0_power_up_setting) / sizeof(SC450AI_sensor0_power_up_setting[0]);
    SC450AI_DVP_sensor_params.powerDownSettings.powerSetting = SC450AI_sensor0_power_down_setting;
    SC450AI_DVP_sensor_params.powerDownSettings.size = sizeof(SC450AI_sensor0_power_down_setting) / sizeof(SC450AI_sensor0_power_down_setting[0]);
    
    return &SC450AI_DVP_sensor_params;
}

sensor_drv_params_t* load_sc450ai_dvp_fpga_sensor_aiisp_driver(void)
{
	int i;

    SC450AI_DVP_sensor_params.slaveInfo.channel = 0;
    SC450AI_DVP_sensor_params.powerUpSettings.powerSetting = SC450AI_sensor0_power_up_setting;
    SC450AI_DVP_sensor_params.powerUpSettings.size = sizeof(SC450AI_sensor0_power_up_setting) / sizeof(SC450AI_sensor0_power_up_setting[0]);
    SC450AI_DVP_sensor_params.powerDownSettings.powerSetting = SC450AI_sensor0_power_down_setting;
    SC450AI_DVP_sensor_params.powerDownSettings.size = sizeof(SC450AI_sensor0_power_down_setting) / sizeof(SC450AI_sensor0_power_down_setting[0]);

	//SC450AI_DVP_sensor_params.bayerPattern    = BAYER_RGGB;
    return &SC450AI_DVP_sensor_params;
}
