#include <linux/clk.h>
#include <linux/types.h>
#include <linux/io.h>
#include <drm/drmP.h>
#include <linux/gpio.h>

#include "nemadc_spi.h"

struct nemadc_hw_device *g_hwdev = NULL;

//@function nemadc_spi_out
//@brief send command or data to MIPI Interface
//@param int cmd desc: command
//@return void desc:void
//-----------------------------------------------------------------------
void nemadc_spi_out(bool cmd, int data)
{
     u32 val;

    //make sure command is idle
    while (nemadc_hw_read(g_hwdev,NEMA_REG_STATUS) & 0x800) {
        ;
    }

    val = (data & 0xff) | (cmd ? MIPI_DBIB_CMD : 0);
    nemadc_hw_write(g_hwdev, val, NEMA_REG_DBIB_CMD);
}

//-----------------------------------------------------------------------
//@function nemadc_spi_CFG_out
//@brief send command or data to MIPI Interface
//@param int cfg desc: configuration mode
//@return void desc:void
//-----------------------------------------------------------------------
static void nemadc_spi_cfg_out(struct nemadc_hw_device *hwdev, int cfg)
{
    //make sure command is idle
    while (nemadc_hw_read(hwdev,NEMA_REG_STATUS) & 0x800) {
        ;
    }

    nemadc_hw_write(hwdev, cfg, NEMA_REG_DBIB_CFG);
}

//@function nemadc_spi_in
//@brief read data from MIPI Interface
//@param void desc:void
//@return void desc:void
//-----------------------------------------------------------------------
int nemadc_spi_in(struct nemadc_hw_device *hwdev)
{
    while (nemadc_hw_read(hwdev,NEMA_REG_STATUS) & 0x1c00);

    return nemadc_hw_read(hwdev,NEMA_REG_DBIB_RDAT);
}

void nemadc_spi_config(struct nemadc_spi_cfg *cfg)
{
    unsigned int mode = 0;
//    u32 val;

    if (!g_hwdev) {
        pr_err("nemadc_spi_config: nemadc device not init!\n");
        return;
    }

    if (cfg->inf == NEMADC_SPI_4_LINE) {
        mode |= MIPICFG_SPI4;
    } else if (cfg->inf == NEMADC_SPI_3_LINE) {
        mode |= MIPICFG_SPI3;
    } else {
        pr_err("nemadc_spi_config: invalid spi interface!\n");
        return;
    }

    mode |= MIPICFG_DBI_EN | cfg->fmt;
    nemadc_spi_cfg_out(g_hwdev,mode);

    /* layer0 bus clk always on for yuv + spi */
    nemadc_hw_setbits(g_hwdev, CG_LAYER0_BUS_BYPASS, NEMA_REG_CLKCTRL_CG);

    /* !!! */
    //nemadc_hw_setbits(g_hwdev, (1 << NM_MODE_DIS_DBI_SHF) , NEMADC_REG_MODE);
    nemadc_hw_clearbits(g_hwdev, (1 << NM_MODE_ENABLE_SHF) , NEMADC_REG_MODE);
}


void nemadc_spi_init(struct nemadc_hw_device *hwdev)
{
    g_hwdev = hwdev;
}


