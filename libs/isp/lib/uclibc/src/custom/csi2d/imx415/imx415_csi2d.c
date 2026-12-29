#if defined(TARGET_CHIP_TX5110)
#include "imx415_csi2d_tx5215.h"
#else
#error undefined target chip
#endif

csi2d_drv_params_t *
load_imx415_csi2d_driver_434(void)
{
	return &imx415_csi2d_params;
}

