#include "sc2331_aux1_sensor.h"

sensor_drv_params_t* load_sc2331_aux1_sensor_driver(void)
{
    return &sc2331_aux1_sensor_params;
}

/* RB rows {0x3230,0x3231} set by the mode 0 register table, unit: row, 0 if not set */
u32 SC2331_Aux1_Get_Rb_Rows(void)
{
    const drv_regs_array_info_t *pCfg = &sc2331_aux1_sensor_params.modeSettings[0].regConfig;
    u32 rbRows = 0;
    u32 i;

    for (i = 0; i < pCfg->settingSize; i++)
    {
        if (pCfg->settings[i].regAddr == 0x3230)
        {
            rbRows = (rbRows & 0x00FF) | ((pCfg->settings[i].regData & 0xFF) << 8);
        }
        else if (pCfg->settings[i].regAddr == 0x3231)
        {
            rbRows = (rbRows & 0xFF00) | (pCfg->settings[i].regData & 0xFF);
        }
    }

    return rbRows;
}
