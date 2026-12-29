#include "csi2d_common.h"

extern csi2d_drv_params_t sc450ai_dvp_csi2d_params;
csi2d_drv_params_t sc450ai_dvp_aux1_csi2d_params;

csi2d_drv_params_t *load_sc450ai_dvp_aux1_csi2d_driver(void)
{
	memcpy(&sc450ai_dvp_aux1_csi2d_params, &sc450ai_dvp_csi2d_params, sizeof(csi2d_drv_params_t));
	sc450ai_dvp_aux1_csi2d_params.type = CSI2D_HW_TYPE_TX5215_21;
	return &sc450ai_dvp_aux1_csi2d_params;
}
