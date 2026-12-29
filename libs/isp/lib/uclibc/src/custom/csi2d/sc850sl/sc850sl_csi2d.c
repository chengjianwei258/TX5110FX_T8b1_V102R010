#include "csi2d_common.h"
#include "log_utils.h"

static csi2d_drv_params_t sc850sl_csi2d_params_434 = {
	/* .cam_id = 0, */
	.type = CSI2D_HW_TYPE_TX5215_42,
	.inits = {
		.enable = 0,
	},
	.params[0] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},

	.params[1] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},

	.params[2] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},
	.params[3] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},
	.params[4] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},
	.params[5] = {
		.code = CSI2D_MBUS_FMT_SRGGB10_1x10,
		.u = {
			.s = {
				.fcfg_clk = 24.0f,
				.ipi[0] = {
					.active = 1,
					.vcid = 0,
					.embedded_data_en = 0,
					.hsd_time = 100,
					.line_event_selection = 1,
					.en_video = 1,
					.en_line_start = 0,
					.en_null = 0,
					.en_blanking = 0,
					.en_embedded = 1,
					.ipi_sync_event_mode = 1,
				},
			},
		},
	},
};

csi2d_drv_params_t *load_sc850sl_csi2d_driver(void)
{
	return &sc850sl_csi2d_params_434;
}

csi2d_drv_params_t sc850sl_aux1_csi2d_params;

csi2d_drv_params_t *load_sc850sl_aux1_csi2d_driver(void)
{
	memcpy(&sc850sl_aux1_csi2d_params, &sc850sl_csi2d_params_434, sizeof(csi2d_drv_params_t));
	sc850sl_aux1_csi2d_params.type = CSI2D_HW_TYPE_TX5215_21;

	return &sc850sl_aux1_csi2d_params;
}