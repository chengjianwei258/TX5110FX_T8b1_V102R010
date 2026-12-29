
#ifndef __SC450AI_DVP_AUX1_MODULE_H__
#define __SC450AI_DVP_AUX1_MODULE_H__

#include "camera_module.h"

extern tune_params_t *load_sc450ai_normal_tuning(const char8 *);
extern calibration_params_t *load_sc450ai_calibration(const char8 *);
extern csi2d_drv_params_t *load_sc450ai_dvp_aux1_csi2d_driver(void);
extern sensor_drv_params_t *load_sc450ai_dvp_aux1_sensor_driver(void);
extern sensor_drv_params_t* load_sc450ai_dvp_aux1_fpga_sensor_aiisp_driver(void);

static camera_module_params_t camera_module_sc450ai_dvp_aux1 = 
{
	.name = "SC450AI_DVP_AUX1",
    .camid = 1,
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
        [CAMERA_SESSION_VISIBLE] = {
            .actuator = NULL,
            .sensor = load_sc450ai_dvp_aux1_sensor_driver,
            .csid = load_sc450ai_dvp_aux1_csi2d_driver,
            .tune = {
                [CAMERA_HDR_MODE_NORMAL] = {load_sc450ai_normal_tuning, "sc450ai_dvp_aux1_nor.tun"},
            },
            .calib = {load_sc450ai_calibration, "sc450ai_dvp_aux1.cal"},
        },
    },
};

#endif
