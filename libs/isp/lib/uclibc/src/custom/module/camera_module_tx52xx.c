#include "camera_module.h"


#if defined(TARGET_BOARD_EVB) || defined(TARGET_BOARD_EVB88FAST) || defined(TARGET_BOARD_EVB88_BATTERY_CAM)
//#define SENSOR_SC4336p
//#define SENSOR_OS02n10
//#define SENSOR_GC20c3
//#define SENSOR_SC2337P
#define SENSOR_OS04L10
#endif


extern sensor_drv_params_t *load_imx415_sensor_driver(void);
extern csi2d_drv_params_t *load_imx415_csi2d_driver_434(void);

extern sensor_drv_params_t *load_imx415_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_imx415_aux1_csi2d_driver(void);

extern sensor_drv_params_t *load_imx415_aux2_sensor_driver(void);
extern csi2d_drv_params_t *load_imx415_aux2_csi2d_driver(void);

extern calibration_params_t *load_imx415_calibration(const char8 *);
extern tune_params_t *load_imx415_normal_tuning(const char8 *);
extern tune_params_t* load_imx415_dol2_tuning(const char8 *);

extern calibration_params_t *load_imx415_ir_calibration(const char8 *);
extern tune_params_t *load_imx415_normal_ir_tuning(const char8 *);
extern tune_params_t* load_imx415_dol2_ir_tuning(const char8 *);

extern calibration_params_t *load_imx415_dual_calibration(const char8 *);
extern calibration_params_t *load_imx415_dual_ir_calibration(const char8 *);
extern tune_params_t *load_imx415_dual_linear_tuning(const char8 *);
extern tune_params_t* load_imx415_dual_linear_ir_tuning(const char8 *);

extern calibration_params_t *load_imx415_dual_aux1_calibration(const char8 *);
extern calibration_params_t *load_imx415_dual_aux1_ir_calibration(const char8 *);
extern tune_params_t *load_imx415_dual_linear_aux1_tuning(const char8 *);
extern tune_params_t* load_imx415_dual_linear_aux1_ir_tuning(const char8 *);

extern sensor_drv_params_t *load_gc4023_sensor_driver(void);
extern sensor_drv_params_t* load_gc4023_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_gc4023_csi2d_driver(void);
extern csi2d_drv_params_t *load_gc4023_aux1_csi2d_driver(void);
//gc4023
extern tune_params_t *load_gc4023_normal_tuning(const char8 *);
extern tune_params_t *load_gc4023_normal_ir_tuning(const char8 *);

extern tune_params_t *load_gc4023_tuning_linear_slave(const char8 *);
extern tune_params_t *load_gc4023_tuning_linear_master(const char8 *);
extern tune_params_t *load_gc4023_tuning_linear_dual_ir(const char8 *);

extern calibration_params_t *load_gc4023_calibration(const char8 *);
extern calibration_params_t *load_gc4023_calibration_ir(const char8 *);
extern calibration_params_t *load_gc4023_calibration_dual(const char8 *);
extern calibration_params_t *load_gc4023_calibration_dual_ir(const char8 *);
extern actuator_drv_params_t * load_normal_actuator_driver(void);
extern actuator_drv_params_t * load_normal_actuator_aux1_driver(void);

extern calibration_params_t *load_sc850sl_calibration(const char8 *);
extern tune_params_t *load_sc850sl_normal_tuning(const char8 *);
extern sensor_drv_params_t* load_sc850sl_sensor_driver(void);
extern csi2d_drv_params_t *load_sc850sl_csi2d_driver(void);
extern sensor_drv_params_t* load_sc850sl_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_sc850sl_aux1_csi2d_driver(void);

// extern sensor_drv_params_t *load_sc200ai_sensor_driver(void);
// extern sensor_drv_params_t* load_sc200ai_aux1_sensor_driver(void);
// extern csi2d_drv_params_t *load_sc200ai_csi2d_driver(void);
// extern csi2d_drv_params_t *load_sc200ai_aux1_csi2d_driver(void);

// extern tune_params_t *load_sc200ai_normal_tuning(const char8 *);
// extern calibration_params_t *load_sc200ai_calibration(const char8 *);
// extern calibration_params_t *load_sc200ai_ir_calibration(const char8 *);
// extern tune_params_t *load_sc200ai_normal_ir_tuning(const char8 *);

// extern tune_params_t *load_gc2083_normal_tuning(const char8 *);
// extern calibration_params_t *load_gc2083_calibration(const char8 *);
// extern calibration_params_t *load_gc2083_ir_calibration(const char8 *);
// extern tune_params_t *load_gc2083_normal_ir_tuning(const char8 *);
// extern sensor_drv_params_t *load_gc2083_sensor_driver(void);
// extern sensor_drv_params_t* load_gc2083_aux1_sensor_driver(void);
// extern csi2d_drv_params_t *load_gc2083_csi2d_driver(void);
// extern csi2d_drv_params_t *load_gc2083_aux1_csi2d_driver(void);
// extern tune_params_t *load_gc2083_tuning_linear_slave(const char8 *);
// extern tune_params_t *load_gc2083_normal_ir_slave_tuning(const char8 *);


// extern sensor_drv_params_t *load_k17_sensor_driver(void);
// extern csi2d_drv_params_t *load_k17_csi2d_driver(void);
// extern tune_params_t *load_k17_normal_tuning(const char8 *);
// extern tune_params_t *load_k17_dol2_tuning(const char8 *);
// extern calibration_params_t *load_k17_calibration(const char8 *);
// extern calibration_params_t *load_k17_ir_calibration(const char8 *);
// extern tune_params_t *load_k17_normal_ir_tuning(const char8 *);

// extern sensor_drv_params_t *load_sc501ai_sensor_driver(void);
// extern csi2d_drv_params_t *load_sc501ai_csi2d_driver(void);
// extern tune_params_t *load_sc501ai_normal_tuning(const char8 *);
// extern calibration_params_t *load_sc501ai_calibration(const char8 *);
// extern calibration_params_t *load_sc501ai_ir_calibration(const char8 *);
// extern tune_params_t *load_sc501ai_normal_ir_tuning(const char8 *);

// extern sensor_drv_params_t *load_sc430ai_sensor_driver(void);
// extern csi2d_drv_params_t *load_sc430ai_csi2d_driver(void);
// extern tune_params_t *load_sc430ai_normal_tuning(const char8 *);
// extern calibration_params_t *load_sc430ai_calibration(const char8 *);
// extern calibration_params_t *load_sc430ai_ir_calibration(const char8 *);
// extern tune_params_t *load_sc430ai_normal_ir_tuning(const char8 *);

extern sensor_drv_params_t* load_sc450ai_dvp_fpga_sensor_driver(void);
extern csi2d_drv_params_t *load_sc450ai_dvp_csi2d_driver(void);
extern sensor_drv_params_t* load_sc450ai_dvp_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_sc450ai_dvp_aux1_csi2d_driver(void);

// extern sensor_drv_params_t *load_hi556_sensor_driver(void);
// extern sensor_drv_params_t* load_hi556_aux1_sensor_driver(void);
// extern csi2d_drv_params_t *load_hi556_csi2d_driver(void);
// extern csi2d_drv_params_t *load_hi556_aux1_csi2d_driver(void);
// extern tune_params_t *load_hi556_normal_tuning(const char8 *);
// extern calibration_params_t *load_hi556_calibration(const char8 *);
// extern calibration_params_t *load_hi556_ir_calibration(const char8 *);
// extern tune_params_t *load_hi556_normal_ir_tuning(const char8 *);

extern calibration_params_t *load_os04l10_calibration(const char8 *);
extern calibration_params_t *load_os04l10_ir_calibration(const char8 *);
extern tune_params_t *load_os04l10_normal_tuning(const char8 *);
extern tune_params_t *load_os04l10_normal_cam1_tuning(const char8 *);
extern tune_params_t *load_os04l10_normal_cam2_tuning(const char8 *);
extern tune_params_t *load_os04l10_ir_tuning(const char8 *);
extern sensor_drv_params_t* load_os04l10_sensor_driver(void);
extern csi2d_drv_params_t *load_os04l10_csi2d_driver(void);
extern sensor_drv_params_t* load_os04l10_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_os04l10_aux1_csi2d_driver(void);

extern calibration_params_t *load_cv2003_calibration(const char8 *);
extern tune_params_t *load_cv2003_normal_tuning(const char8 *);
extern sensor_drv_params_t* load_cv2003_sensor_driver(void);
extern csi2d_drv_params_t *load_cv2003_csi2d_driver(void);
extern sensor_drv_params_t* load_cv2003_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_cv2003_aux1_csi2d_driver(void);

//sc4336p

extern sensor_drv_params_t *load_sc4336p_sensor_driver(void);
extern sensor_drv_params_t *load_sc4336p_aux1_sensor_driver(void);

extern csi2d_drv_params_t *load_sc4336p_csi2d_driver(void);
extern csi2d_drv_params_t *load_sc4336p_aux1_csi2d_driver(void);

// extern tune_params_t *load_sc4336p_dol2_tuning(const char8 *);
extern tune_params_t *load_sc4336p_normal_tuning(const char8 *);
extern tune_params_t *load_sc4336p_normal_ir_tuning(const char8 *);
extern tune_params_t *load_sc4336p_linear_dual_tuning(const char8 *);
extern tune_params_t *load_sc4336p_linear_dual_ir_tuning(const char8 *);

extern calibration_params_t *load_sc4336p_calibration(const char8 *);
extern calibration_params_t *load_sc4336p_ir_calibration(const char8 *);
extern calibration_params_t *load_sc4336p_dual_calibration(const char8 *);
extern calibration_params_t *load_sc4336p_dual_ir_calibration(const char8 *);


//os02n10
extern tune_params_t *load_os02n10_normal_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_slave1_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_slave2_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_qr_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_slave1_qr_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_slave2_qr_tuning(const char8 *);
extern calibration_params_t *load_os02n10_calibration(const char8 *);
extern calibration_params_t *load_os02n10_ir_calibration(const char8 *);
extern tune_params_t *load_os02n10_ir_tuning(const char8 *);
extern tune_params_t *load_os02n10_ir_slave1_tuning(const char8 *);
extern tune_params_t *load_os02n10_ir_slave2_tuning(const char8 *);
extern calibration_params_t *load_os02n10_wl_calibration(const char8 *);
extern tune_params_t *load_os02n10_wl_tuning(const char8 *);
extern tune_params_t *load_os02n10_wl_slave1_tuning(const char8 *);
extern tune_params_t *load_os02n10_wl_slave2_tuning(const char8 *);
extern sensor_drv_params_t *load_os02n10_sensor_driver(void);
extern sensor_drv_params_t* load_os02n10_aux1_sensor_driver(void);
extern sensor_drv_params_t* load_os02n10_aux2_sensor_driver(void);
extern csi2d_drv_params_t *load_os02n10_csi2d_driver(void);
extern csi2d_drv_params_t *load_os02n10_aux1_csi2d_driver(void);
extern csi2d_drv_params_t *load_os02n10_aux2_csi2d_driver(void);
extern tune_params_t *load_os02n10_tuning_linear_slave(const char8 *);
extern tune_params_t *load_os02n10_normal_ir_slave_tuning(const char8 *);
extern tune_params_t *load_os02n10_normal_wl_slave_tuning(const char8 *);

//sc2337p
extern sensor_drv_params_t *load_sc2337p_sensor_driver(void);
extern sensor_drv_params_t* load_sc2337p_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_sc2337p_csi2d_driver(void);
extern csi2d_drv_params_t *load_sc2337p_aux1_csi2d_driver(void);
extern tune_params_t *load_sc2337p_normal_tuning(const char8 *);
extern tune_params_t *load_sc2337p_normal_tuning_aux(const char8 *);
extern calibration_params_t *load_sc2337p_calibration(const char8 *);
extern calibration_params_t *load_sc2337p_ir_calibration(const char8 *);
extern tune_params_t *load_sc2337p_normal_ir_tuning(const char8 *);


//20c3
extern tune_params_t *load_gc20c3_normal_tuning(const char8 *);
extern tune_params_t *load_gc20c3_normal_slave1_tuning(const char8 *);
extern tune_params_t *load_gc20c3_normal_slave2_tuning(const char8 *);
extern calibration_params_t *load_gc20c3_calibration(const char8 *);
extern calibration_params_t *load_gc20c3_ir_calibration(const char8 *);
extern tune_params_t *load_gc20c3_ir_tuning(const char8 *);
extern tune_params_t *load_gc20c3_ir_slave1_tuning(const char8 *);
extern tune_params_t *load_gc20c3_ir_slave2_tuning(const char8 *);
extern calibration_params_t *load_gc20c3_wl_calibration(const char8 *);
extern tune_params_t *load_gc20c3_wl_tuning(const char8 *);
extern tune_params_t *load_gc20c3_wl_slave1_tuning(const char8 *);
extern tune_params_t *load_gc20c3_wl_slave2_tuning(const char8 *);
extern sensor_drv_params_t *load_gc20c3_sensor_driver(void);
extern sensor_drv_params_t* load_gc20c3_aux1_sensor_driver(void);
extern sensor_drv_params_t* load_gc20c3_aux2_sensor_driver(void);
extern csi2d_drv_params_t *load_gc20c3_csi2d_driver(void);
extern csi2d_drv_params_t *load_gc20c3_aux1_csi2d_driver(void);
extern csi2d_drv_params_t *load_gc20c3_aux2_csi2d_driver(void);
extern tune_params_t *load_gc20c3_tuning_linear_slave(const char8 *);
extern tune_params_t *load_gc20c3_normal_ir_slave_tuning(const char8 *);
extern tune_params_t *load_gc20c3_normal_wl_slave_tuning(const char8 *);

extern calibration_params_t *load_sc2331_calibration(const char8 *);
extern calibration_params_t *load_sc2331_ir_calibration(const char8 *);
extern calibration_params_t *load_sc2331_wl_calibration(const char8 *);
extern tune_params_t *load_sc2331_normal_tuning(const char8 *);
extern tune_params_t *load_sc2331_normal_ir_tuning(const char8 *);
extern tune_params_t *load_sc2331_normal_wl_tuning(const char8 *);
extern sensor_drv_params_t* load_sc2331_sensor_driver(void);
extern csi2d_drv_params_t *load_sc2331_csi2d_driver(void);
extern sensor_drv_params_t* load_sc2331_aux1_sensor_driver(void);
extern csi2d_drv_params_t *load_sc2331_aux1_csi2d_driver(void);

dim_t supportedImageDim [] =
{
    // {3840, 2160},
    // {2688, 1860},
    // {2688, 1512},
    // {2688, 1520},
    // {2592, 1944},
    // {2592, 1536},
    {2560, 1440},
    {2560, 1438},
    {2560, 1432},
    {2550, 1440},
    {2552, 1438},
    {2000, 1440},
    {2304, 1296},
	  {1944, 1080},
    {1920, 1080},
    {1920, 1078},
    {1600, 900},
    {1280, 720},
    {800,  600},
    {640,  480},
};

u32 supportedImageDimNum = sizeof (supportedImageDim ) / sizeof(supportedImageDim [0]);
//#define SC450AI
//#define TARGET_BOARD_EVB132
// #define GC4023
// #define OS04L10
// #define SC850SL 1
//#define IMX415
// #define GC20C3

#if defined(SC2331)
//sc2331
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_sensor_driver,
        .csid = load_sc2331_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_tuning, "sc2331_nor.tun"},
        },
        .calib = {load_sc2331_calibration, "sc2331.cal"},
      },
	  
      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_sensor_driver,
        .csid = load_sc2331_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_ir_tuning, "sc2331_nor_ir.tun"},
        },
        .calib = {load_sc2331_ir_calibration, "sc2331_ir.cal"},
      },
      
      [CAMERA_SESSION_WHITELIGHT] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_sensor_driver,
        .csid = load_sc2331_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_wl_tuning, "sc2331_nor_ir.tun"},
        },
        .calib = {load_sc2331_wl_calibration, "sc2331_ir.cal"},
      },
    },
  },
  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_aux1_sensor_driver,
        .csid = load_sc2331_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_tuning, "sc2331_nor.tun"},
        },
        .calib = {load_sc2331_calibration, "sc2331.cal"},
      },
	  
      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_sensor_driver,
        .csid = load_sc2331_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_ir_tuning, "sc2331_nor_ir.tun"},
        },
        .calib = {load_sc2331_ir_calibration, "sc2331_ir.cal"},
      },
      
      [CAMERA_SESSION_WHITELIGHT] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc2331_sensor_driver,
        .csid = load_sc2331_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc2331_normal_wl_tuning, "sc2331_nor_ir.tun"},
        },
        .calib = {load_sc2331_wl_calibration, "sc2331_ir.cal"},
      },
    },
  },
  [CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif

#if defined(IMX415)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
		.session = CAMERA_SESSION_VISIBLE,
		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_imx415_sensor_driver,
				.csid = load_imx415_csi2d_driver_434,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_imx415_dual_linear_tuning, STORAGE_ROOT_DIR"cam0.sen0.hdr0.tun"},
					[CAMERA_HDR_MODE_DOL2] = {load_imx415_dol2_tuning, STORAGE_ROOT_DIR"cam0.sen0.hdr1.tun"},
				},
				.calib = {load_imx415_dual_calibration, STORAGE_ROOT_DIR"cam0.sen0.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_imx415_sensor_driver,
				.csid = load_imx415_csi2d_driver_434,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_imx415_dual_linear_ir_tuning, STORAGE_ROOT_DIR"cam0.sen1.hdr0.tun"},
					[CAMERA_HDR_MODE_DOL2] = {load_imx415_dol2_ir_tuning, STORAGE_ROOT_DIR"cam0.sen1.hdr1.tun"},
				},
				.calib = {load_imx415_dual_ir_calibration, STORAGE_ROOT_DIR"cam0.sen1.cal"},
			},
		},
	},

	[CAMERA_IDX1] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_imx415_aux1_sensor_driver,
				.csid = load_imx415_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_imx415_dual_linear_aux1_tuning, STORAGE_ROOT_DIR"cam1.sen0.hdr0.tun"},
				},
				.calib = {load_imx415_dual_aux1_calibration, STORAGE_ROOT_DIR"cam1.sen0.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_imx415_aux1_sensor_driver,
				.csid = load_imx415_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_imx415_dual_linear_ir_tuning, STORAGE_ROOT_DIR"cam1.sen1.hdr0.tun"},
				},
				.calib = {load_imx415_dual_ir_calibration, STORAGE_ROOT_DIR"cam1.sen1.cal"},
			},
		},
	},
	[CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
	[CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif

#ifdef GC4023
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_gc4023_sensor_driver,
				.csid = load_gc4023_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc4023_normal_tuning, "gc4023_nor.tun"},
				},
				.calib = {load_gc4023_calibration_dual, "gc4023.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_gc4023_sensor_driver,
				.csid = load_gc4023_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc4023_normal_ir_tuning, "gc4023_nor_ir.tun"},
				},
				.calib = {load_gc4023_calibration_dual_ir, "gc4023_ir.cal"},
			},
		},
	},
	[CAMERA_IDX1] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_gc4023_aux1_sensor_driver,
				.csid = load_gc4023_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc4023_normal_tuning, "gc4023_nor_slave.tun"},
				},
				.calib = {load_gc4023_calibration_dual, "gc4023.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_gc4023_aux1_sensor_driver,
				.csid = load_gc4023_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc4023_normal_ir_tuning, "gc4023_nor_ir.tun"},
				},
				.calib = {load_gc4023_calibration_dual_ir, "gc4023_ir.cal"},
			},
		},
	},

	[CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
	[CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif

#if defined(TARGET_BOARD_EVB88) || defined(TARGET_BOARD_AOVONEVB) || defined(TARGET_BOARD_AOV)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_cv2003_sensor_driver,
        .csid = load_cv2003_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_cv2003_normal_tuning, STORAGE_ROOT_DIR"cam0.sen0.hdr0.tun"},
        },
        .calib = {load_cv2003_calibration, "cv2003.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_cv2003_sensor_driver,
        .csid = load_cv2003_csi2d_driver,
        /*.tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc430ai_normal_ir_tuning, "sc430ai_nor_ir.tun"},
        },
        .calib = {load_sc430ai_ir_calibration, "sc430ai_ir.cal"},*/
      },
    },
  },
  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_cv2003_aux1_sensor_driver,
        .csid = load_cv2003_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_cv2003_normal_tuning, STORAGE_ROOT_DIR"cam1.sen0.hdr0.tun"},
        },
        .calib = {load_cv2003_calibration, STORAGE_ROOT_DIR"cam1.sen0.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_cv2003_aux1_sensor_driver,
        .csid = load_cv2003_aux1_csi2d_driver,
        /*.tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc430ai_normal_ir_tuning, "sc430ai_nor_ir.tun"},
        },
        .calib = {load_sc430ai_ir_calibration, "sc430ai_ir.cal"},*/
      },
    },
  },
  [CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },

};
#elif defined(TARGET_BOARD_EVB) || defined(TARGET_BOARD_EVB88FAST) || defined(TARGET_BOARD_EVB88_BATTERY_CAM)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_sensor_driver,
        .csid = load_os04l10_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_normal_tuning, "os04l10_nor.tun"},
        },
        .calib = {load_os04l10_calibration, "os04l10.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_sensor_driver,
        .csid = load_os04l10_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_ir_tuning, "sc430ai_nor_ir.tun"},
        },
        .calib = {load_os04l10_ir_calibration, "os04l10.cal"},
      },
    },
  },
  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_aux1_sensor_driver,
        .csid = load_os04l10_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_normal_cam1_tuning, "os04l10_nor_cam1.tun"},
        },
        .calib = {load_os04l10_calibration, "os04l10.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_aux1_sensor_driver,
        .csid = load_os04l10_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_ir_tuning, "sc430ai_nor_ir.tun"},
        },
        .calib = {load_os04l10_ir_calibration, "os04l10.cal"},
      },
    },
  },
  [CAMERA_IDX2] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_aux1_sensor_driver,
        .csid = load_os04l10_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_normal_cam2_tuning, "os04l10_nor_cam2.tun"},
        },
        .calib = {load_os04l10_calibration, "os04l10.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_os04l10_aux1_sensor_driver,
        .csid = load_os04l10_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_os04l10_ir_tuning, "sc430ai_nor_ir.tun"},
        },
        .calib = {load_os04l10_ir_calibration, "os04l10.cal"},
      },
    },
  },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif
#if defined(SENSOR_SC4336p)
static camera_module_params_t camera_module[CAMERA_NUM] = {
  [CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,

    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc4336p_sensor_driver,
        .csid = load_sc4336p_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc4336p_normal_tuning, "sc4336p.tun"},
        //   [CAMERA_HDR_MODE_DOL2] = {load_sc4336p_dol2_tuning, "sc4336p_dol2.tun"},
        },
        .calib = {load_sc4336p_calibration, "sc4336p.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc4336p_sensor_driver,
        .csid = load_sc4336p_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc4336p_normal_ir_tuning, "sc4336p_nor_ir.tun"},
        },
        .calib = {load_sc4336p_ir_calibration, "sc4336p_ir.cal"},
      },

	 [CAMERA_SESSION_WHITELIGHT] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc4336p_sensor_driver,
        .csid = load_sc4336p_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc4336p_normal_tuning, "sc4336p_nor_ir.tun"},
        },
        .calib = {load_sc4336p_calibration, "sc4336p_ir.cal"},
      },
    },
  },

  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,

    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_aux1_driver,
        .sensor = load_sc4336p_aux1_sensor_driver,
        .csid = load_sc4336p_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc4336p_linear_dual_tuning, "sc4336p.tun"},
        //   [CAMERA_HDR_MODE_DOL2] = {load_sc4336p_dol2_tuning, "sc4336p_dol2.tun"},
        },
        .calib = {load_sc4336p_dual_calibration, "sc4336p.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_aux1_driver,
        .sensor = load_sc4336p_aux1_sensor_driver,
        .csid = load_sc4336p_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc4336p_linear_dual_ir_tuning, "sc4336p_nor_ir.tun"},
        },
        .calib = {load_sc4336p_dual_ir_calibration, "sc4336p_ir.cal"},
      },
    },
  },

  [CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};

#elif defined(SENSOR_OS02n10)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_os02n10_sensor_driver,
				.csid = load_os02n10_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_os02n10_sensor_driver,
				.csid = load_os02n10_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_ir_tuning, "os02n10_nor_ir.tun"},
				},
				.calib = {load_os02n10_ir_calibration, "os02n10_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_os02n10_sensor_driver,
				.csid = load_os02n10_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_wl_tuning, "os02n10_nor_wl.tun"},
				},
				.calib = {load_os02n10_wl_calibration, "os02n10_wl.cal"},
			},
			
			[CAMERA_SESSION_DUMMY0] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_os02n10_sensor_driver,
				.csid = load_os02n10_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_qr_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},
		},
	},

	[CAMERA_IDX1] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_os02n10_aux1_sensor_driver,
				.csid = load_os02n10_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_slave1_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_os02n10_aux1_sensor_driver,
				.csid = load_os02n10_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_ir_slave1_tuning, "os02n10_nor_ir.tun"},
				},
				.calib = {load_os02n10_ir_calibration, "os02n10_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_os02n10_aux1_sensor_driver,
				.csid = load_os02n10_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_wl_slave1_tuning, "os02n10_nor_wl.tun"},
				},
				.calib = {load_os02n10_wl_calibration, "os02n10_ir.cal"},
			},
			
			[CAMERA_SESSION_DUMMY0] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_os02n10_aux1_sensor_driver,
				.csid = load_os02n10_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_slave1_qr_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},
		},
	},

	[CAMERA_IDX2] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_os02n10_aux2_sensor_driver,
				.csid = load_os02n10_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_slave2_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},

			[CAMERA_SESSION_IR] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_os02n10_aux2_sensor_driver,
				.csid = load_os02n10_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_ir_slave2_tuning, "os02n10_nor_ir.tun"},
				},
				.calib = {load_os02n10_ir_calibration, "os02n10_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_os02n10_aux2_sensor_driver,
				.csid = load_os02n10_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_wl_slave2_tuning, "os02n10_nor_wl.tun"},
				},
				.calib = {load_os02n10_wl_calibration, "os02n10_wl.cal"},
			},

			[CAMERA_SESSION_DUMMY0] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_os02n10_aux2_sensor_driver,
				.csid = load_os02n10_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_os02n10_normal_slave2_qr_tuning, "os02n10_nor.tun"},
				},
				.calib = {load_os02n10_calibration, "os02n10.cal"},
			},
		},
	},
	[CAMERA_IDX3] = { .session = CAMERA_SESSION_NUM, },
};
#elif defined(SENSOR_GC20c3)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_gc20c3_sensor_driver,
				.csid = load_gc20c3_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_tuning, "gc20c3_nor.tun"},
				},
				.calib = {load_gc20c3_calibration, "gc20c3.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_gc20c3_sensor_driver,
				.csid = load_gc20c3_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_tuning, "gc20c3_nor_ir.tun"},
				},
				.calib = {load_gc20c3_ir_calibration, "gc20c3_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_gc20c3_sensor_driver,
				.csid = load_gc20c3_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_wl_tuning, "gc20c3_nor_wl.tun"},
				},
				.calib = {load_gc20c3_wl_calibration, "gc20c3_wl.cal"},
			},

		},
	},
	[CAMERA_IDX1] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_gc20c3_aux1_sensor_driver,
				.csid = load_gc20c3_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_slave1_tuning, "gc20c3_nor.tun"},
				},
				.calib = {load_gc20c3_calibration, "gc20c3.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_gc20c3_aux1_sensor_driver,
				.csid = load_gc20c3_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_slave1_tuning, "gc20c3_nor_ir.tun"},
				},
				.calib = {load_gc20c3_ir_calibration, "gc20c3_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				.actuator = load_normal_actuator_aux1_driver,
				.sensor = load_gc20c3_aux1_sensor_driver,
				.csid = load_gc20c3_aux1_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_wl_slave1_tuning, "gc20c3_nor_wl.tun"},
				},
				.calib = {load_gc20c3_wl_calibration, "gc20c3_ir.cal"},
			},

		},
	},
	[CAMERA_IDX2] = {
		.session = CAMERA_SESSION_VISIBLE,
		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_gc20c3_aux2_sensor_driver,
				.csid = load_gc20c3_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_slave2_tuning, "gc20c3_nor.tun"},
				},
				.calib = {load_gc20c3_calibration, "gc20c3.cal"},
			},

			[CAMERA_SESSION_IR] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_gc20c3_aux2_sensor_driver,
				.csid = load_gc20c3_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_slave2_tuning, "gc20c3_nor_ir.tun"},
				},
				.calib = {load_gc20c3_ir_calibration, "gc20c3_ir.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				//.actuator = load_normal_actuator_aux2_driver,
				.sensor = load_gc20c3_aux2_sensor_driver,
				.csid = load_gc20c3_aux2_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_wl_slave2_tuning, "gc20c3_nor_wl.tun"},
				},
				.calib = {load_gc20c3_wl_calibration, "gc20c3_wl.cal"},
			},

		},
	},
	[CAMERA_IDX3] = { .session = CAMERA_SESSION_NUM, },
};


#elif defined(SENSOR_SC2337P)
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
		.session = CAMERA_SESSION_VISIBLE,

		.params = {
			[CAMERA_SESSION_VISIBLE] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_sc2337p_sensor_driver,
				.csid = load_sc2337p_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_sc2337p_normal_tuning, "sc2337p_nor.tun"},
				},
				.calib = {load_sc2337p_calibration, "sc2337p.cal"},
			},

			[CAMERA_SESSION_IR] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_sc2337p_sensor_driver,
				.csid = load_sc2337p_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_sc2337p_normal_ir_tuning, "sc2337p_nor_ir.tun"},
				},
				.calib = {load_sc2337p_ir_calibration, "sc2337p.cal"},
			},

			[CAMERA_SESSION_WHITELIGHT] = {
				.actuator = load_normal_actuator_driver,
				.sensor = load_sc2337p_sensor_driver,
				.csid = load_sc2337p_csi2d_driver,
				.tune = {
					[CAMERA_HDR_MODE_NORMAL] = {load_sc2337p_normal_tuning, "sc2337p_nor_wl.tun"},
				},
				.calib = {load_sc2337p_calibration, "sc2337p.cal"},
			},
		},
	},
	[CAMERA_IDX1] = { .session = CAMERA_SESSION_INV, },
	[CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
	[CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif
#if defined(TARGET_BOARD_EVBTRIP)
static camera_module_params_t camera_module[CAMERA_NUM] = {
  [CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_sensor_driver,
        .csid = load_gc20c3_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_tuning, "gc20c3_nor.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_sensor_driver,
        .csid = load_gc20c3_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_tuning, "gc20c3_nor_ir.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },
    },
  },
  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_aux1_sensor_driver,
        .csid = load_gc20c3_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_slave1_tuning, "gc20c3_nor.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_aux1_sensor_driver,
        .csid = load_gc20c3_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_tuning, "gc20c3_nor_ir.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },
    },
  },
  [CAMERA_IDX2] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_aux2_sensor_driver,
        .csid = load_gc20c3_aux2_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_normal_slave2_tuning, "gc20c3_nor.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },

      [CAMERA_SESSION_IR] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_gc20c3_aux2_sensor_driver,
        .csid = load_gc20c3_aux2_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_gc20c3_ir_tuning, "gc20c3_nor_ir.tun"},
        },
        .calib = {load_gc20c3_calibration, "gc20c3.cal"},
      },
    },
  },
  // [CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif

#ifdef SC850SL
static camera_module_params_t camera_module[CAMERA_NUM] = {
	[CAMERA_IDX0] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc850sl_sensor_driver,
        .csid = load_sc850sl_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc850sl_normal_tuning, "sc850sl_nor.tun"},
        },
        .calib = {load_sc850sl_calibration, "sc850sl.cal"},
      },
    },
  },
  [CAMERA_IDX1] = {
    .session = CAMERA_SESSION_VISIBLE,
    .params = {
      [CAMERA_SESSION_VISIBLE] = {
        .actuator = load_normal_actuator_driver,
        .sensor = load_sc850sl_aux1_sensor_driver,
        .csid = load_sc850sl_aux1_csi2d_driver,
        .tune = {
          [CAMERA_HDR_MODE_NORMAL] = {load_sc850sl_normal_tuning, "sc850sl_nor.tun"},
        },
        .calib = {load_sc850sl_calibration, "sc850sl.cal"},
      },
    },
  },
  [CAMERA_IDX2] = { .session = CAMERA_SESSION_INV, },
  [CAMERA_IDX3] = { .session = CAMERA_SESSION_INV, },
};
#endif

camera_module_params_t *get_camera_modules_inst(void)
{
	return camera_module;
}
