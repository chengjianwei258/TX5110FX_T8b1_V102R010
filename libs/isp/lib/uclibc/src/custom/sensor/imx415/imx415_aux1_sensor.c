#if defined(TARGET_CHIP_TX5110)
#include "imx415_aux1_sensor_tx5215.h"
#else
#error undefined target chip
#endif

sensor_drv_params_t* load_imx415_aux1_sensor_driver(void)
{
    return &imx415_aux1_sensor_params;
}
