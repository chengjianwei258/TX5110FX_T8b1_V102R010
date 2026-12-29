#ifndef  __NEMCDC_SPI_H__
#define  __NEMCDC_SPI_H__
#include "nemadc_hw.h"

typedef enum {
    NEMA_REG_DBIB_CFG         = 0x28,
    NEMA_REG_DBIB_CMD         = 0xe8,
    NEMA_REG_DBIB_RDAT        = 0xec,
    NEMA_REG_STATUS           = 0xfc,
    NEMA_REG_CLKCTRL_CG		  = 0x1A8,
} nemadc_regs_t;

//--------------------------------------------------------------------------
typedef enum {
    MIPICFG_DBI_EN             = (1 << 31),
    MIPICFG_FRC_CSX_0          = (1 << 30),
    MIPICFG_FRC_CSX_1          = (1 << 30) | (1 << 29),
    MIPICFG_SPI_CSX_V          = (1 << 29),
    MIPICFG_DIS_TE             = (1 << 28),
    MIPICFG_SPI_STORE_IDX      = (1 << 27),
    MIPICFG_RESX               = (1 << 25),
    MIPICFG_DMA                = (1 << 24),
    MIPICFG_SPI3               = (1 << 23),
    MIPICFG_SPI4               = (1 << 22),
    MIPICFG_EN_STALL           = (1 << 21),
    MIPICFG_SPI_CPHA           = (1 << 20),
    MIPICFG_SPI_CPOL           = (1 << 19),
    MIPICFG_SPI_JDI            = (1 << 18),
    MIPICFG_SPI_HOLD           = (1 << 17),
    MIPICFG_INV_ADDR           = (1 << 16),
    MIPICFG_LP_EN              = (1 << 11),
    MIPICFG_SINGLE_RD          = (1 << 9),

    MIPI_DBIB_CMD              = (1 << 30),
    MIPI_DBIB_READ             = (1 << 28),
    MIPI_DBIB_STORE_BASE_ADDR  = (1 << 27),
    MIPI_DBIB_NCSX             = (1 << 26),

    CG_LAYER0_BUS_BYPASS	   = (1 << 25)
} nemadc_spi_cfg_t;


enum nemadc_spi_inf {
    /* clk, cs, sd */
    NEMADC_SPI_3_LINE = 0,
    /* clk, cs, sd, dc */
    NEMADC_SPI_4_LINE = 1,
};

enum nemadc_spi_out_format {
    NEMADC_SPI_OUT_RGB111_OPT0 = 0xC1,
    NEMADC_SPI_OUT_RGB111_OPT1 = 0xC9,
    NEMADC_SPI_OUT_RGB111_OPT2 = 0xD1,
    NEMADC_SPI_OUT_RGB111_OPT3 = 0xD9,
    NEMADC_SPI_OUT_RGB111_OPT4 = 0xE1,
    NEMADC_SPI_OUT_RGB332_OPT0 = 0xC2,
    NEMADC_SPI_OUT_RGB444_OPT0 = 0xC3,
    NEMADC_SPI_OUT_RGB565_OPT0 = 0xC5,
    NEMADC_SPI_OUT_RGB666_OPT0 = 0xC6,
    NEMADC_SPI_OUT_RGB888_OPT0 = 0xC7,
};

struct nemadc_spi_cfg {
    enum nemadc_spi_inf inf;
    enum nemadc_spi_out_format fmt;
};

void nemadc_spi_init(struct nemadc_hw_device *hwdev);

void nemadc_spi_config(struct nemadc_spi_cfg *cfg);
void nemadc_spi_out(bool cmd, int data);

#endif // !1