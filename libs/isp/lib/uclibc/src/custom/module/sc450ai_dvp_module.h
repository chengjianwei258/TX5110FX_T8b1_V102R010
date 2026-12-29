#ifndef __SC450AI_DVP_MODULE_H__
#define __SC450AI_DVP_MODULE_H__

#include "camera_module.h"

extern sensor_drv_params_t *load_sc450ai_dvp_fpga_sensor_driver(void);
extern csi2d_drv_params_t *load_sc450ai_dvp_csi2d_driver(void);
extern tune_params_t *load_sc450ai_normal_tuning(const char8 *);
extern calibration_params_t *load_sc450ai_calibration(const char8 *);
extern tune_params_t *load_sc450ai_normal_ir_tuning(const char8 *);
extern calibration_params_t *load_sc450ai_ir_calibration(const char8 *);

static camera_module_params_t
camera_module_sc450ai_dvp = {
  .name = "SC450AI_DVP",
  .camid = 0,
  .session = CAMERA_SESSION_VISIBLE,
  .params = {
    [CAMERA_SESSION_VISIBLE] = {
      .actuator = NULL,
      .sensor = load_sc450ai_dvp_fpga_sensor_driver,
      .csid = load_sc450ai_dvp_csi2d_driver,
      .tune = {
        [CAMERA_HDR_MODE_NORMAL] = {load_sc450ai_normal_tuning, "SC450AI_NOR_VS.tun"},
      },
      .calib = {load_sc450ai_calibration, "SC450AI_VS.cal"},
    },
    [CAMERA_SESSION_IR] = {
      .actuator = NULL,
      .sensor = load_sc450ai_dvp_fpga_sensor_driver,
      .csid = load_sc450ai_dvp_csi2d_driver,
      .tune = {
        [CAMERA_HDR_MODE_NORMAL] = {load_sc450ai_normal_ir_tuning, "SC450AI_NOR_IR.tun"},
      },
      .calib = {load_sc450ai_ir_calibration, "SC450AI_IR.cal"},
    },
    [CAMERA_SESSION_WHITELIGHT] = {
      .actuator = NULL,
      .sensor = load_sc450ai_dvp_fpga_sensor_driver,
      .csid = load_sc450ai_dvp_csi2d_driver,
      .tune = {
        [CAMERA_HDR_MODE_NORMAL] = {load_sc450ai_normal_tuning, "SC450AI_NOR_WL.tun"},
      },
      .calib = {load_sc450ai_calibration, "SC450AI_WL.cal"},
    },
  },
};
#endif
