// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2022-2022 Tsingmicro, Inc.
 */
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/clk.h>
#include <linux/clkdev.h>
#include <linux/clk-provider.h>
#include <dt-bindings/clock/ts-tx5326-clk.h>
#include <linux/syscore_ops.h>

#include "ts_pll.h"
#include "ts_clk.h"

/* TOP_CGU */
#define PLL0_CFG0			0x000
#define PLL0_CFG1			0x004
#define PLL1_CFG0			0x010
#define PLL1_CFG1			0x014
#define PLL2_CFG0			0x020
#define PLL2_CFG1			0x024
#define PLL_STATUS			0x02c
#define CPU_CFG0			0x030
#define CPU_CFG1			0x034
#define TOP_CLK_CFG			0x040
#define PERI_P_CFG0			0x044
#define PERI_P_CFG1			0x048
#define PERI_H_CFG0			0x04c
#define PERI_H_CFG1			0x050
#define CRYPTO_CFG0			0x054
#define OSPI_CFG			0x060
#define ACODEC_CFG0			0x064
#define ACODEC_CFG1			0x068
#define SPI_CFG				0x070
#define TIMER0_CFG0			0x074
#define TIMER0_CFG1			0x078
#define TIMER1_CFG0			0x07C
#define TIMER1_CFG1			0x080
#define I2C_CFG0			0x084
#define I2C_CFG1			0x088
#define UART_CFG0			0x08C
#define UART_CFG1			0x090
#define UART_CFG2			0x094
#define I2S_CFG				0x098
#define PDM_CFG				0x09C
#define PDM_I2S_PRE_CFG		0x0A0
#define SDIO_CFG0			0x0B0
#define	SDIO_CFG1			0x0B4
#define USB_CFG				0x0B8
#define GMAC_CFG0			0x0BC
#define GMAC_CFG1			0x0C0
#define GMAC_CFG2			0x0C4
#define GMAC_CFG3			0x0C8
#define UMCTL_CFG0			0x0E0
#define UMCTL_CFG1			0x0E4
#define UMCTL_CFG2			0x0E8
#define RNE_CFG0			0x0F0
#define RNE_CFG1			0x0F4
#define VI_CFG				0x100
#define ISP_CFG				0x104
#define VPE_CFG				0x108
#define MIPI2DMA_CFG		0x10C
#define MIPIRX_CFG			0x110
#define VPU_CFG0			0x120
#define VPU_CFG1			0x124
#define CVE_CFG				0x128
#define GDC_CFG				0x12C
#define DPU_CFG				0x130
#define ADMA_CFG			0x134
#define CHIP_OCLK0_CFG		0x140
#define CHIP_OCLK1_CFG		0x144
#define CHIP_OCLK2_CFG		0x148
#define CHIP_OCLK3_CFG		0x14C

#ifdef CONFIG_PM_SLEEP
static void *tx5326_clk_top_base = NULL;

struct ts_clk_saved {
	unsigned int offset;
	unsigned int value;
	unsigned int div_sync;
};

static struct ts_clk_saved tx5326_clks_saved[] = {
	{ .offset = PLL0_CFG0, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PLL0_CFG1, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PLL1_CFG0, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PLL1_CFG1, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PLL2_CFG0, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PLL2_CFG1, .value = 0x0, .div_sync = 0x0 },

	{ .offset = CPU_CFG0, .value = 0x0, .div_sync = BIT(28) | BIT(22) | BIT(15) | BIT(11) },
	{ .offset = CPU_CFG1, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = TOP_CLK_CFG, .value = 0x0, .div_sync = BIT(9) },
	{ .offset = PERI_P_CFG0, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = PERI_P_CFG1, .value = 0x0, .div_sync = 0x0 },
	{ .offset = PERI_H_CFG0, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = PERI_H_CFG1, .value = 0x0, .div_sync = 0x0 },

	{ .offset = CRYPTO_CFG0, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = OSPI_CFG, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = ACODEC_CFG0, .value = 0x0, .div_sync = BIT(30) | BIT(18) | BIT(16) },
	{ .offset = ACODEC_CFG1, .value = 0x0, .div_sync = BIT(26) | BIT(12) },
	{ .offset = SPI_CFG, .value = 0x0, .div_sync = BIT(24) | BIT(8) },

	{ .offset = TIMER0_CFG0, .value = 0x0, .div_sync = BIT(22) },
	{ .offset = TIMER0_CFG1, .value = 0x0, .div_sync = BIT(22) | BIT(14) | BIT(6) },
	{ .offset = TIMER1_CFG0, .value = 0x0, .div_sync = BIT(22) },
	{ .offset = TIMER1_CFG1, .value = 0x0, .div_sync = BIT(22) | BIT(14) | BIT(6) },

	{ .offset = I2C_CFG0, .value = 0x0, .div_sync = BIT(24) | BIT(8) },
	{ .offset = I2C_CFG1, .value = 0x0, .div_sync = BIT(24) | BIT(8) },
	{ .offset = UART_CFG0, .value = 0x0, .div_sync = BIT(3) },
	{ .offset = UART_CFG1, .value = 0x0, .div_sync = BIT(3) },
	{ .offset = UART_CFG2, .value = 0x0, .div_sync = BIT(3) },
	{ .offset = I2S_CFG, .value = 0x0, .div_sync = BIT(30) | BIT(16) },
	{ .offset = PDM_CFG, .value = 0x0, .div_sync = BIT(29) | BIT(13) },
	{ .offset = PDM_I2S_PRE_CFG, .value = 0x0, .div_sync = BIT(28) | BIT(20) | BIT(3) },
	
	{ .offset = SDIO_CFG0, .value = 0x0, .div_sync = BIT(14) },
	{ .offset = SDIO_CFG1, .value = 0x0, .div_sync = BIT(14) },
	{ .offset = USB_CFG, .value = 0x0, .div_sync = BIT(12) },
	{ .offset = GMAC_CFG0, .value = 0x0, .div_sync = 0x0 },
	{ .offset = GMAC_CFG1, .value = 0x0, .div_sync = BIT(13) },
	{ .offset = GMAC_CFG2, .value = 0x0, .div_sync = BIT(13) },
	{ .offset = GMAC_CFG3, .value = 0x0, .div_sync = BIT(13) },
	{ .offset = UMCTL_CFG0, .value = 0x0, .div_sync = BIT(21) | BIT(8) },
	{ .offset = UMCTL_CFG1, .value = 0x0, .div_sync = BIT(25) | BIT(9) },
	{ .offset = UMCTL_CFG2, .value = 0x0, .div_sync = BIT(25) | BIT(9) },

	{ .offset = RNE_CFG0, .value = 0x0, .div_sync = BIT(28) | BIT(20) | BIT(13) },
	{ .offset = RNE_CFG1, .value = 0x0, .div_sync = BIT(8) },
	{ .offset = VI_CFG, .value = 0x0, .div_sync = BIT(29) | BIT(22) | BIT(16) | BIT(9) },
	{ .offset = ISP_CFG, .value = 0x0, .div_sync = BIT(10) },
	{ .offset = VPE_CFG, .value = 0x0, .div_sync = BIT(13) },
	{ .offset = MIPI2DMA_CFG, .value = 0x0, .div_sync = 0x0 },
	{ .offset = MIPIRX_CFG, .value = 0x0, .div_sync = BIT(17) },
	{ .offset = VPU_CFG0, .value = 0x0, .div_sync = BIT(17) | BIT(8) },
	{ .offset = VPU_CFG1, .value = 0x0, .div_sync = BIT(9) },
	{ .offset = CVE_CFG, .value = 0x0, .div_sync = BIT(9) },
	{ .offset = GDC_CFG, .value = 0x0, .div_sync = BIT(9) },
	{ .offset = DPU_CFG, .value = 0x0, .div_sync = BIT(10) },
	{ .offset = ADMA_CFG, .value = 0x0, .div_sync = 0x0 },

	{ .offset = CHIP_OCLK0_CFG, .value = 0x0, .div_sync = BIT(26) | BIT(17) | BIT(8) },
	{ .offset = CHIP_OCLK1_CFG, .value = 0x0, .div_sync = BIT(26) | BIT(17) | BIT(8) },
	{ .offset = CHIP_OCLK2_CFG, .value = 0x0, .div_sync = BIT(26) | BIT(17) | BIT(8) },
	{ .offset = CHIP_OCLK3_CFG, .value = 0x0, .div_sync = BIT(26) | BIT(17) | BIT(8) }
};

static void tx5326_clk_dump(void __iomem *base,
				struct ts_clk_saved *clk_saved,
				unsigned int num_regs)
{
	return;
	for (; num_regs > 0; --num_regs, ++clk_saved)
		pr_info("[%p] 0x%08x\n", base + clk_saved->offset, clk_saved->value);
}

static void tx5326_clk_save(void __iomem *base,
				struct ts_clk_saved *clk_saved,
				unsigned int num_regs)
{
	for (; num_regs > 0; --num_regs, ++clk_saved)
		clk_saved->value = readl(base + clk_saved->offset);
}

static void tx5326_clk_restore(void __iomem *base,
				struct ts_clk_saved *clk_saved,
				unsigned int num_regs)
{
	for (; num_regs > 0; --num_regs, ++clk_saved)
		writel(clk_saved->value | clk_saved->div_sync, base + clk_saved->offset);
}

static int tx5326_clk_suspend(void)
{
	void *top_base = tx5326_clk_top_base;
	struct ts_clk_saved *clk_saved = tx5326_clks_saved;
	unsigned int reg_nums = ARRAY_SIZE(tx5326_clks_saved);

	//pr_info("[%s] enter\n", __func__);
	tx5326_clk_save(top_base, clk_saved, reg_nums);
	tx5326_clk_dump(top_base, clk_saved, reg_nums);
	//pr_info("[%s] exit\n", __func__);

	return 0;
}

static void tx5326_clk_resume(void)
{
	void *top_base = tx5326_clk_top_base;
	struct ts_clk_saved *clk_saved = tx5326_clks_saved;
	unsigned int reg_nums = ARRAY_SIZE(tx5326_clks_saved);

	//pr_info("[%s] enter\n", __func__);
	tx5326_clk_restore(top_base, clk_saved, reg_nums);
	tx5326_clk_dump(top_base, clk_saved, reg_nums);
	//pr_info("[%s] exit\n", __func__);
}

static struct syscore_ops tx5326_clk_syscore_ops = {
	.suspend = tx5326_clk_suspend,
	.resume = tx5326_clk_resume,
};

static void tx5326_clk_sleep_init(struct ts_clk_params *paras)
{
	//pr_info("[%s]\n", __func__);
	tx5326_clk_top_base = paras->top_base;
	register_syscore_ops(&tx5326_clk_syscore_ops);
	return;
}
#else
static void tx5326_clk_sleep_init(struct ts_clk_params *paras) {}
#endif

/* All methods are delegated to CCF clocks */
/* Parents for muxed clocks */

static const char * const cpu_core_clk_sels[] = 	{ &osc_in[0], "pll0", "pll1" };
static const char * const gic_clk_sels[] = 			{  &osc_in[0], "pll0" };

static const char * const topnoc_clk_sels[] = 		{  &osc_in[0], "pll0"};
static const char * const peri_apb_clk_sels[] = 	{  &osc_in[0], "pll0_d2"};
static const char * const topahb_clk_sels[] = 		{  &osc_in[0], "pll0_d2"};
static const char * const crypto_ahb_clk_sels[] = 	{  &osc_in[0], "pll0"};
static const char * const ospi_ref_clk_sels[] = 	{  &osc_in[0], "pll0"};
static const char * const spi_core_clk_sels[] = 	{  &osc_in[0], "pll0_d2"};
//static const char * const spi1_core_clk_sels[] = {  &osc_in[0], "pll0_d2"};
static const char * const i2c_core_clk_sels[] = 	{  &osc_in[0], "pll0_d8"};
//static const char * const i2c1_core_clk_sels[] = {  &osc_in[0], "pll0_d8"};
//static const char * const i2c2_core_clk_sels[] = {  &osc_in[0], "pll0_d8"};
//static const char * const i2c3_core_clk_sels[] = {  &osc_in[0], "pll0_d8"};
static const char * const uart_core_clk_sels[] = 	{  &osc_in[0], "pll0_d8"};
//static const char * const uart1_core_clk_sels[] = {  &osc_in[0], "pll0_d8"};
//static const char * const uart2_core_clk_sels[] = {  &osc_in[0], "pll0_d8"};
static const char * const sdio0_card_clk_sels[] = 	{  &osc_in[0], "pll0"};
static const char * const sdio1_card_clk_sels[] = {  &osc_in[0], "pll0"};
static const char * const usb_ref_clk_sels[] = 		{  &osc_in[0], "pll0_d4"};
static const char * const rne_core_clk_sels[] = 	{  &osc_in[0], "pll1" };
static const char * const membuf_axi_clk_sels[] = 	{   &osc_in[0],"pll0"};
static const char * const chip_oclk_sels[] = {&osc_in[0], "chip_oclk0_osc","chip_oclk0_pll0_d4","chip_oclk0_pll1_d4"};
static const char * const chip_oclk1_sels[] = {&osc_in[0], "chip_oclk1_osc","chip_oclk1_pll0_d4","chip_oclk1_pll1_d4"};
static const char * const chip_oclk2_sels[] = {&osc_in[0], "chip_oclk2_osc","chip_oclk2_pll0_d4","chip_oclk2_pll1_d4"};
static const char * const chip_oclk3_sels[] = {&osc_in[0], "chip_oclk3_osc","chip_oclk3_pll0_d4","chip_oclk3_pll1_d4"};
//static const char * const gmac_ref_clk_sels[] = { "pll0_d2", "ephy_ref_pad" };

struct ts_mmc_clock {
	struct clk_hw	hw;
	void __iomem	*reg;
	int		id;
	int		shift;
    int     we;
    uint8_t width;
};

#define to_mmc_clock(_hw) container_of(_hw, struct ts_mmc_clock, hw)
#define PLL_CCLK_RATE     (2000000000UL)

#define __MTYMASK(length)                    \
    ({       \
        int i;                           \
        typeof(length) mask = 0;        \
        for (i = 0; i < (length); ++i) { \
            mask |= (1 << i);           \
        }                               \
        mask;                           \
    })

static int ts_mmc_set_phase(struct clk_hw *hw, int degrees)
{
	struct ts_mmc_clock *mmc_clock = to_mmc_clock(hw);
    unsigned long mmc_cclk_rate = clk_get_rate(hw->clk);

    uint32_t shift_reg_val;
    uint8_t bitoff = mmc_clock->shift;
    void __iomem *reg = mmc_clock->reg;
    uint8_t write_enable_bit = mmc_clock->we;
    uint8_t width = mmc_clock->width;

    uint32_t tmp;
    uint8_t DEGREES_PER_SHFITV;

    DEGREES_PER_SHFITV = (360) / (PLL_CCLK_RATE / mmc_cclk_rate);

    /* degrees = DEGREE_PER_SHIFTV(10) * shift_reg_val */
    shift_reg_val = DIV_ROUND_UP(degrees, DEGREES_PER_SHFITV);  

    tmp = readl(reg);
    /* spurious action that smpl feild should be cleard */
    tmp &= (~(__MTYMASK(width) << bitoff)); 
    tmp |= (1) << (write_enable_bit);
    tmp |= ((shift_reg_val & __MTYMASK(width)) << (bitoff));
    writel(tmp, reg);

    pr_debug("write:val:%u PER_SHFITV:%d we:%d tmp:%u\n", 
        shift_reg_val, DEGREES_PER_SHFITV, write_enable_bit, tmp);

	return 0;
}

static const struct clk_ops ts_mmc_clk_ops = {
	// .recalc_rate	= ts_mmc_recalc,
	// .get_phase	= ts_mmc_get_phase,
	.set_phase	= ts_mmc_set_phase,
};

/* phase tuning clocks */
#define SHIFT(id, off, shift, width, we, sync, flags) SHIFT_FLAGS(id, off, shift, width, we, sync, flags)
#define SHIFT_LIST \
    SHIFT(TS_CLK_TX5326_SDIO0_SMPL_CLK, SDIO_CFG0, 24, 6, 0, SYNC_INVALID, 0)

#define _SHIFTIFY(id) TS_CLK_SHIFT_##id
#define SHIFTIFY(id) _SHIFTIFY(id)

enum ts_shift_ids {
#define SHIFT_FLAGS(id, ...) SHIFTIFY(id),
	SHIFT_LIST
#undef SHIFT_FLAGS
	TS_CLK_SHIFT_NONE,
};

static const struct ts_shift_params ts_tx5326_shifts[] = {
#define SHIFT_FLAGS(id, _off, _shift, _width, _we, _sync, _flags) \
	[SHIFTIFY(id)] = { \
		.off = (_off), \
		.shift = (_shift), \
		.width = (_width), \
		.we = (_we), \
		.sync = (_sync), \
		.flags = (_flags), \
	},
	SHIFT_LIST
#undef SHIFT_FLAGS
};

#undef SHIFT
#undef SHIFT_LIST

/*
 * All parameters for different sub-clocks are collected into parameter arrays.
 * These parameters are then initialized by the clock which uses them during
 * probe. To save space, ids are automatically generated for each sub-clock by
 * using an enum. Instead of storing a parameter struct for each clock, even for
 * those clocks which don't use a particular type of sub-clock, we can just
 * store the parameters for the clocks which need them.
 *
 * So why do it like this? Arranging all the sub-clocks together makes it very
 * easy to find bugs in the code.
 */
//-----------------------------------------------1 div----------------------------------------------------------------
#define DIV(id, off, shift, width, we, sync, flags) DIV_FLAGS(id, off, shift, width, we, sync, flags)
#define DIV_LIST \
	DIV(TS_CLK_TX5326_PLL0_CPU_CCLK, CPU_CFG0, 12, 3, WE_INVALID, 15, 0) \
	DIV(TS_CLK_TX5326_PLL1_CPU_CCLK, CPU_CFG0, 8, 3, WE_INVALID, 11, 0) \
	DIV(TS_CLK_TX5326_CPU_DBG_PCLK, CPU_CFG0, 16, 6, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_CPU_ACLK, CPU_CFG0, 24, 4, WE_INVALID, 28, 0) \
	DIV(TS_CLK_TX5326_GIC_CLK, CPU_CFG1, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_TOPNOC_CLK, TOP_CLK_CFG, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_PERI_APB_CLK, PERI_P_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_TOPAHB_CLK, PERI_H_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_CRYPTO_AHB_CLK, CRYPTO_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_QSPI_REF_CLK, OSPI_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_AUD_DAC_CCLK, ACODEC_CFG0, 4, 12, WE_INVALID, 16, 0) \
	DIV(TS_CLK_TX5326_AUD_PRE_CLK, ACODEC_CFG0, 19, 4, WE_INVALID, 18, 0) \
	DIV(TS_CLK_TX5326_AUD_DAC_PBCLK, ACODEC_CFG0, 24, 6, WE_INVALID, 30, 0) \
	DIV(TS_CLK_TX5326_AUD_ADC_CCLK, ACODEC_CFG1, 0, 12, WE_INVALID, 12, 0) \
	DIV(TS_CLK_TX5326_AUD_ED_TMR_STRB_CLK, ACODEC_CFG1, 16, 10, WE_INVALID, 26, 0) \
	DIV(TS_CLK_TX5326_SPI0_CORE_CLK, SPI_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_SPI1_CORE_CLK, SPI_CFG, 20, 4, WE_INVALID, 24, 0) \
	DIV(TS_CLK_TX5326_TIMER0_5_CLK, TIMER0_CFG0, 16, 6, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_TIMER0_6_CLK, TIMER0_CFG1, 0, 6, WE_INVALID, 6, 0) \
	DIV(TS_CLK_TX5326_TIMER0_7_CLK, TIMER0_CFG1, 8, 6, WE_INVALID, 14, 0) \
	DIV(TS_CLK_TX5326_TIMER0_8_CLK, TIMER0_CFG1, 16, 6, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_TIMER1_5_CLK, TIMER1_CFG0, 16, 6, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_TIMER1_6_CLK, TIMER1_CFG1, 0, 6, WE_INVALID, 6, 0) \
	DIV(TS_CLK_TX5326_TIMER1_7_CLK, TIMER1_CFG1, 8, 6, WE_INVALID, 14, 0) \
	DIV(TS_CLK_TX5326_TIMER1_8_CLK, TIMER1_CFG1, 16, 6, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_I2C0_CORE_CLK, I2C_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_I2C1_CORE_CLK, I2C_CFG0, 20, 4, WE_INVALID, 24, 0) \
	DIV(TS_CLK_TX5326_I2C2_CORE_CLK, I2C_CFG1, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_I2C3_CORE_CLK, I2C_CFG1, 20, 4, WE_INVALID, 24, 0) \
	DIV(TS_CLK_TX5326_I2S_O_CLK, I2S_CFG, 4, 12, WE_INVALID, 16, 0) \
	DIV(TS_CLK_TX5326_I2S_S_CLK, I2S_CFG, 18, 12, WE_INVALID, 30, 0) \
	DIV(TS_CLK_TX5326_PDM0_CORE_CLK, PDM_CFG, 4, 9, WE_INVALID, 13, 0) \
	DIV(TS_CLK_TX5326_PDM1_CORE_CLK, PDM_CFG, 20, 9, WE_INVALID, 29, 0) \
	DIV(TS_CLK_TX5326_I2S_PRE_CLK, PDM_I2S_PRE_CFG, 4, 4, WE_INVALID, 3, 0) \
	DIV(TS_CLK_TX5326_PDM0_PRE_CLK, PDM_I2S_PRE_CFG, 16, 4, WE_INVALID, 20, 0) \
	DIV(TS_CLK_TX5326_PDM1_PRE_CLK, PDM_I2S_PRE_CFG, 24, 4, WE_INVALID, 28, 0) \
	DIV(TS_CLK_TX5326_SDIO0_CARD_CLK, SDIO_CFG0, 8, 6, WE_INVALID, 14, 0) \
	DIV(TS_CLK_TX5326_SDIO1_CARD_CLK, SDIO_CFG1, 8, 6, WE_INVALID, 14, 0) \
	DIV(TS_CLK_TX5326_USB_REF_CLK, USB_CFG, 8, 4, WE_INVALID, 12, 0) \
	DIV(TS_CLK_TX5326_DDR_APB_CLK, UMCTL_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_DDR_CORE_CLK, UMCTL_CFG0, 16, 5, WE_INVALID, 21, 0) \
	DIV(TS_CLK_TX5326_UMCTL_P0_CLK, UMCTL_CFG1, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_UMCTL_P1_CLK, UMCTL_CFG1, 20, 5, WE_INVALID, 25, 0) \
	DIV(TS_CLK_TX5326_UMCTL_P2_CLK, UMCTL_CFG2, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_UMCTL_P3_CLK, UMCTL_CFG2, 20, 5, WE_INVALID, 25, 0) \
	DIV(TS_CLK_TX5326_RNE_CORE_CLK, RNE_CFG0, 8, 5, WE_INVALID, 13, 0) \
	DIV(TS_CLK_TX5326_RNE_AXI_CLK, RNE_CFG0, 16, 4, WE_INVALID, 20, 0) \
	DIV(TS_CLK_TX5326_RNE_AHB_CLK, RNE_CFG0, 24, 4, WE_INVALID, 28, 0) \
	DIV(TS_CLK_TX5326_MEMBUF_AXI_CLK, RNE_CFG1, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_VI_NOC_CLK, VI_CFG, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_VI_AHB_CLK, VI_CFG, 12, 4, WE_INVALID, 16, 0) \
	DIV(TS_CLK_TX5326_VI_APB_CLK, VI_CFG, 18, 4, WE_INVALID, 22, 0) \
	DIV(TS_CLK_TX5326_IMG_DRV_CLK, VI_CFG, 24, 5, WE_INVALID, 29, 0) \
	DIV(TS_CLK_TX5326_ISP_HALF_CORE_CLK, ISP_CFG, 4, 6, WE_INVALID, 10, 0) \
	DIV(TS_CLK_TX5326_VPE_CORE_CLK, VPE_CFG, 8, 5, WE_INVALID, 13, 0) \
	DIV(TS_CLK_TX5326_MIPI_TXCLKESC_CLK, MIPIRX_CFG, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_VPUCFG_AHB_CLK, VPU_CFG0, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_VPU_NOC_CLK, VPU_CFG0, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_VPU_CORE_CLK, VPU_CFG1, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_CVE_CORE_CLK, CVE_CFG, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_GDC_CORE_CLK, GDC_CFG, 4, 5, WE_INVALID, 9, 0) \
	DIV(TS_CLK_TX5326_DPU_CORE_CLK, DPU_CFG, 4, 6, WE_INVALID, 10, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK0_OSC_CLK, CHIP_OCLK0_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK0_pll0_d4_CLK, CHIP_OCLK0_CFG, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK0_pll1_d4_CLK, CHIP_OCLK0_CFG, 20, 5, WE_INVALID, 26, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK1_OSC_CLK, CHIP_OCLK1_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK1_pll0_d4_CLK, CHIP_OCLK1_CFG, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK1_pll1_d4_CLK, CHIP_OCLK1_CFG, 20, 5, WE_INVALID, 26, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK2_OSC_CLK, CHIP_OCLK2_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK2_pll0_d4_CLK, CHIP_OCLK2_CFG, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK2_pll1_d4_CLK, CHIP_OCLK2_CFG, 20, 5, WE_INVALID, 26, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK3_OSC_CLK, CHIP_OCLK3_CFG, 4, 4, WE_INVALID, 8, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK3_pll0_d4_CLK, CHIP_OCLK3_CFG, 12, 5, WE_INVALID, 17, 0) \
	DIV(TS_CLK_TX5326_CHIP_OCLK3_pll1_d4_CLK, CHIP_OCLK3_CFG, 20, 5, WE_INVALID, 26, 0) \


#define _DIVIFY(id) TS_CLK_DIV_##id
#define DIVIFY(id) _DIVIFY(id)

enum ts_div_ids {
#define DIV_FLAGS(id, ...) DIVIFY(id),
	DIV_LIST
#undef DIV_FLAGS
	TS_CLK_DIV_NONE,
};

static const struct ts_div_params ts_tx5326_divs[] = {
#define DIV_FLAGS(id, _off, _shift, _width, _we, _sync, _flags) \
	[DIVIFY(id)] = { \
		.off = (_off), \
		.shift = (_shift), \
		.width = (_width), \
		.we = (_we), \
		.sync = (_sync), \
		.flags = (_flags), \
	},
	DIV_LIST
#undef DIV_FLAGS
};

#undef DIV
#undef DIV_LIST

#define FRAC_DIV(id, off, shift, width, we, sync, flags, _mshift, _mwidth, _nshift, _nwidth) FRAC_DIV_FLAGS(id, off, shift, width, we, sync, flags, _mshift, _mwidth, _nshift, _nwidth)
#define FRAC_DIV_LIST \
	FRAC_DIV(TS_CLK_TX5326_UART0_CORE_CLK, UART_CFG0, 4, 28, WE_INVALID, 3, 0, 4, 12, 16, 16) \
	FRAC_DIV(TS_CLK_TX5326_UART1_CORE_CLK, UART_CFG1, 4, 28, WE_INVALID, 3, 0, 4, 12, 16, 16) \
	FRAC_DIV(TS_CLK_TX5326_UART2_CORE_CLK, UART_CFG2, 4, 28, WE_INVALID, 3, 0, 4, 12, 16, 16) \

#define _FRAC_DIVIFY(id) TS_CLK_FRAC_DIV_##id
#define FRAC_DIVIFY(id) _FRAC_DIVIFY(id)

enum ts_frac_div_ids {
#define FRAC_DIV_FLAGS(id, ...) FRAC_DIVIFY(id),
	FRAC_DIV_LIST
#undef FRAC_DIV_FLAGS
	TS_CLK_FRAC_DIV_NONE,
};

static const struct ts_frac_div_params ts_tx5326_frac_divs[] = {
#define FRAC_DIV_FLAGS(id, _off, _shift, _width, _we, _sync, _flags, _mshift, _mwidth, _nshift, _nwidth) \
	[FRAC_DIVIFY(id)] = { \
		.off = (_off), \
		.shift = (_shift), \
		.width = (_width), \
		.we = (_we), \
		.sync = (_sync), \
		.flags = (_flags), \
		.mshift = (_mshift), \
		.mwidth = (_mwidth), \
		.nshift = (_nshift), \
		.nwidth = (_nwidth), \
	},
	FRAC_DIV_LIST
#undef FRAC_DIV_FLAGS
};

#undef FRAC_DIV
#undef FRAC_DIV_LIST

//-----------------------------------------------2 gate----------------------------------------------------------------
#define GATE_LIST \
	GATE(TS_CLK_TX5326_PLL0_CLK_GATE, PLL0_CFG1, 31, WE_INVALID) \
	GATE(TS_CLK_TX5326_PLL1_CLK_GATE, PLL1_CFG1, 31, WE_INVALID) \
	GATE(TS_CLK_TX5326_PLL2_CLK_GATE, PLL2_CFG1, 31, WE_INVALID) \
	GATE(TS_CLK_TX5326_PLL0_CPU_CCLK, CPU_CFG0, 5, WE_INVALID) \
	GATE(TS_CLK_TX5326_PLL1_CPU_CCLK, CPU_CFG0, 4, WE_INVALID) \
	GATE(TS_CLK_TX5326_PERI_APB_CLK, PERI_P_CFG0, 9, WE_INVALID) \
	GATE(TS_CLK_TX5326_OTPC_APB_CLK, PERI_P_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_GPADC_APB_CLK, PERI_P_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_PADC_APB_CLK, PERI_P_CFG1, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_SYSREG_APB_CLK, PERI_P_CFG1, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_GPIO_APB_CLK, PERI_P_CFG1, 5, WE_INVALID) \
	GATE(TS_CLK_TX5326_WDT_APB_CLK, PERI_P_CFG1, 6, WE_INVALID) \
	GATE(TS_CLK_TX5326_PWM_APB_CLK, PERI_P_CFG1, 7, WE_INVALID) \
	GATE(TS_CLK_TX5326_USI0_APB_CLK, PERI_P_CFG1, 8, WE_INVALID) \
	GATE(TS_CLK_TX5326_USI1_APB_CLK, PERI_P_CFG1, 9, WE_INVALID) \
	GATE(TS_CLK_TX5326_TOPAHB_CLK, PERI_H_CFG0, 9, WE_INVALID) \
	GATE(TS_CLK_TX5326_HDMA0_AHB_CLK, PERI_H_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_HDMA1_AHB_CLK, PERI_H_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_CRYPTO_AHB_CLK, CRYPTO_CFG0, 9, WE_INVALID) \
	GATE(TS_CLK_TX5326_BOOTROM_CLK, CRYPTO_CFG0, 10, WE_INVALID) \
	GATE(TS_CLK_TX5326_SKE_CLK, CRYPTO_CFG0, 11, WE_INVALID) \
	GATE(TS_CLK_TX5326_QSPI_APB_CLK, OSPI_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_QSPI_AHB_CLK, OSPI_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_QSPI_REF_CLK, OSPI_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_ACODEC_AHB_CLK, ACODEC_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_AUD_PRE_CLK, ACODEC_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_AUD_DAC_CCLK, ACODEC_CFG0, 17, WE_INVALID) \
	GATE(TS_CLK_TX5326_AUD_DAC_PBCLK, ACODEC_CFG0, 31, WE_INVALID) \
	GATE(TS_CLK_TX5326_AUD_ADC_CCLK, ACODEC_CFG1, 13, WE_INVALID) \
	GATE(TS_CLK_TX5326_AUD_ED_TMR_STRB_CLK, ACODEC_CFG1, 27, WE_INVALID) \
	GATE(TS_CLK_TX5326_SPI0_APB_CLK, SPI_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_SPI0_CORE_CLK, SPI_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_SPI1_APB_CLK, SPI_CFG, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_SPI1_CORE_CLK, SPI_CFG, 17, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_APB_CLK, TIMER0_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_3_CLK, TIMER0_CFG0, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_4_CLK, TIMER0_CFG0, 4, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_5_CLK, TIMER0_CFG0, 23, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_6_CLK, TIMER0_CFG1, 7, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_7_CLK, TIMER0_CFG1, 15, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER0_8_CLK, TIMER0_CFG1, 23, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_APB_CLK, TIMER1_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_3_CLK, TIMER1_CFG0, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_4_CLK, TIMER1_CFG0, 4, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_5_CLK, TIMER1_CFG0, 23, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_6_CLK, TIMER1_CFG1, 7, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_7_CLK, TIMER1_CFG1, 15, WE_INVALID) \
	GATE(TS_CLK_TX5326_TIMER1_8_CLK, TIMER1_CFG1, 23, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C0_APB_CLK, I2C_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C0_CORE_CLK, I2C_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C1_APB_CLK, I2C_CFG0, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C1_CORE_CLK, I2C_CFG0, 17, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C2_APB_CLK, I2C_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C2_CORE_CLK, I2C_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C3_APB_CLK, I2C_CFG1, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2C3_CORE_CLK, I2C_CFG1, 17, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART0_APB_CLK, UART_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART0_CORE_CLK, UART_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART1_APB_CLK, UART_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART1_CORE_CLK, UART_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART2_APB_CLK, UART_CFG2, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_UART2_CORE_CLK, UART_CFG2, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2S_APB_CLK, I2S_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2S_O_CLK, I2S_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2S_S_CLK, I2S_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM0_APB_CLK, PDM_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM0_CORE_CLK, PDM_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM1_APB_CLK, PDM_CFG, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM1_CORE_CLK, PDM_CFG, 17, WE_INVALID) \
	GATE(TS_CLK_TX5326_I2S_PRE_CLK, PDM_I2S_PRE_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM0_PRE_CLK, PDM_I2S_PRE_CFG, 21, WE_INVALID) \
	GATE(TS_CLK_TX5326_PDM1_PRE_CLK, PDM_I2S_PRE_CFG, 29, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO0_AHB_CLK, SDIO_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO0_CARD_CLK, SDIO_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO1_AHB_CLK, SDIO_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO1_CARD_CLK, SDIO_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_USB_AHB_CLK, USB_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_USB_REF_CLK, USB_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDR_APB_CLK, UMCTL_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDRC_APB_CLK, UMCTL_CFG0, 12, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDRPHY_APB_CLK, UMCTL_CFG0, 13, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDRC_CORE_CLK, UMCTL_CFG0, 14, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDRPHY_CORE_CLK, UMCTL_CFG0, 15, WE_INVALID) \
	GATE(TS_CLK_TX5326_DDR_CORE_CLK, UMCTL_CFG0, 22, WE_INVALID) \
	GATE(TS_CLK_TX5326_UMCTL_P0_CLK, UMCTL_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_UMCTL_P1_CLK, UMCTL_CFG1, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_UMCTL_P2_CLK, UMCTL_CFG2, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_UMCTL_P3_CLK, UMCTL_CFG2, 16, WE_INVALID) \
	GATE(TS_CLK_TX5326_RNE_AHB_CLK, RNE_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_RNE_AXI_CLK, RNE_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_RNE_CORE_CLK, RNE_CFG0, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_CGRA_CLK, RNE_CFG0, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_MEMBUF_AXI_CLK, RNE_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_VI_AHB_CLK, VI_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_VI_APB_CLK, VI_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_VI_NOC_CLK, VI_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_IMG_DRV_CLK, VI_CFG, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_ISP_AHB_CLK, ISP_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_ISP_CORE_CLK, ISP_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_ISP_AXI_CLK, ISP_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_ISP_HALF_CORE_CLK, ISP_CFG, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPE_AHB_CLK, VPE_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPE_AXI_CLK, VPE_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPE_ISP_CLK, VPE_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPE_CORE_CLK, VPE_CFG, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI2DMA_AHB_CLK, MIPI2DMA_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI2DMA_CORE_CLK, MIPI2DMA_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI2DMA_AXI_CLK, MIPI2DMA_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI0_APB_CLK, MIPIRX_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI1_APB_CLK, MIPIRX_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_SWITCH_APB_CLK, MIPIRX_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_RXPHY_APB_CLK, MIPIRX_CFG, 3, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI0_IPI0_CLK, MIPIRX_CFG, 4, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI0_IPI1_CLK, MIPIRX_CFG, 5, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI1_IPI0_CLK, MIPIRX_CFG, 6, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_CSI1_IPI1_CLK, MIPIRX_CFG, 7, WE_INVALID) \
	GATE(TS_CLK_TX5326_MIPI_TXCLKESC_CLK, MIPIRX_CFG, 8, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPUCFG_AHB_CLK, VPU_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPU_NOC_CLK, VPU_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_VPU_CORE_CLK, VPU_CFG1, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_CVE_AHB_CLK, CVE_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_CVE_AXI_CLK, CVE_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_CVE_CORE_CLK, CVE_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_GDC_APB_CLK, GDC_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_GDC_AXI_CLK, GDC_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_GDC_CORE_CLK, GDC_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_DPU_AHB_CLK, DPU_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_DPU_AXI_CLK, DPU_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_DPU_CORE_CLK, DPU_CFG, 2, WE_INVALID) \
	GATE(TS_CLK_TX5326_ADMA_AHB_CLK, ADMA_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_ADMA_AXI_CLK, ADMA_CFG, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_CHIP_OCLK0_CLK, CHIP_OCLK0_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_CHIP_OCLK1_CLK, CHIP_OCLK1_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_CHIP_OCLK2_CLK, CHIP_OCLK2_CFG, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_CHIP_OCLK3_CLK, CHIP_OCLK3_CFG, 0, WE_INVALID) \


#define _GATEIFY(id) TS_CLK_GATE_##id
#define GATEIFY(id) _GATEIFY(id)

enum ts_gate_ids {
#define GATE(id, ...) GATEIFY(id),
	GATE_LIST
#undef GATE
	TS_CLK_GATE_NONE,
};

static const struct ts_gate_params ts_tx5326_gates[] = {
#define GATE(id, _off, _idx, _we) \
	[GATEIFY(id)] = { \
		.off = (_off), \
		.bit_idx = (_idx), \
		.we = (_we), \
	},
	GATE_LIST
#undef GATE
};

#undef GATE_LIST

//-----------------------------------------------3 mux----------------------------------------------------------------
#define MUX(id, reg, shift, width, we, sync) \
	MUX_PARENTS(id, generic_sels, reg, shift, width, we, sync)
#define MUX_LIST \
	MUX_PARENTS(TS_CLK_TX5326_CPU_CORE_CLK, cpu_core_clk_sels, CPU_CFG0, 0, 3, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_GIC_CLK, gic_clk_sels, CPU_CFG1, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_TOPNOC_CLK, topnoc_clk_sels, TOP_CLK_CFG, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_PERI_APB_CLK, peri_apb_clk_sels, PERI_P_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_TOPAHB_CLK, topahb_clk_sels, PERI_H_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CRYPTO_AHB_CLK, crypto_ahb_clk_sels, CRYPTO_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_QSPI_REF_CLK, ospi_ref_clk_sels, OSPI_CFG, 3, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SPI0_CORE_CLK, spi_core_clk_sels, SPI_CFG, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SPI1_CORE_CLK, spi_core_clk_sels, SPI_CFG, 18, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_I2C0_CORE_CLK, i2c_core_clk_sels, I2C_CFG0, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_I2C1_CORE_CLK, i2c_core_clk_sels, I2C_CFG0, 18, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_I2C2_CORE_CLK, i2c_core_clk_sels, I2C_CFG1, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_I2C3_CORE_CLK, i2c_core_clk_sels, I2C_CFG1, 18, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_UART0_CORE_CLK, uart_core_clk_sels, UART_CFG0, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_UART1_CORE_CLK, uart_core_clk_sels, UART_CFG1, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_UART2_CORE_CLK, uart_core_clk_sels, UART_CFG2, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SDIO0_CARD_CLK, sdio0_card_clk_sels, SDIO_CFG0, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SDIO1_CARD_CLK, sdio1_card_clk_sels, SDIO_CFG1, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_USB_REF_CLK, usb_ref_clk_sels, USB_CFG, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_RNE_CORE_CLK, rne_core_clk_sels, RNE_CFG0, 4, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_MEMBUF_AXI_CLK, membuf_axi_clk_sels, RNE_CFG1, 1, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CHIP_OCLK0_CLK, chip_oclk_sels, CHIP_OCLK0_CFG, 1, 2, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CHIP_OCLK1_CLK, chip_oclk1_sels, CHIP_OCLK1_CFG, 1, 2, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CHIP_OCLK2_CLK, chip_oclk2_sels, CHIP_OCLK2_CFG, 1, 2, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CHIP_OCLK3_CLK, chip_oclk3_sels, CHIP_OCLK3_CFG, 1, 2, WE_INVALID, SYNC_INVALID) \


#define _MUXIFY(id) TS_CLK_MUX_##id
#define MUXIFY(id) _MUXIFY(id)

enum ts_mux_ids {
#define MUX_PARENTS(id, ...) MUXIFY(id),
	MUX_LIST
#undef MUX_PARENTS
	TS_CLK_MUX_NONE,
};

static const struct ts_mux_params ts_tx5326_muxes[] = {
#define MUX_PARENTS(id, parents, _off, _shift, _width, _we, _sync) \
	[MUXIFY(id)] = { \
		.parent_names = (const char * const *)(parents), \
		.num_parents = ARRAY_SIZE(parents), \
		.off = (_off), \
		.shift = (_shift), \
		.width = (_width), \
		.we = (_we), \
		.sync = (_sync), \
	},
	MUX_LIST
#undef MUX_PARENTS
};

#undef MUX
#undef MUX_LIST

//-----------------------------------------------4 pll----------------------------------------------------------------
static struct ts_pll_params ts_tx5326_plls[] = {
#define PLL(_name, _id, _off, _shift, _width) { \
	.name = _name, \
	.id = _id, \
	.off = (_off), \
	.lock_off = PLL_STATUS, \
	.shift = (_shift), \
	.width = (_width), \
}
	[0] = PLL("pll0", TS_CLK_TX5326_PLL0, PLL0_CFG0, 0, 1),
	[1] = PLL("pll1", TS_CLK_TX5326_PLL1, PLL1_CFG0, 1, 1),
	[2] = PLL("pll2", TS_CLK_TX5326_PLL2, PLL2_CFG0, 2, 1),
#undef PLL
};

//-----------------------------------------------5 comp----------------------------------------------------------------
#define COMP(id) \
	COMP_FULL(id, MUXIFY(id), DIVIFY(id), GATEIFY(id))
#define COMP_FRAC_DIV(id) \
	COMP_FULL(id, MUXIFY(id), FRAC_DIVIFY(id), GATEIFY(id))
#define COMP_NOMUX(id) \
	COMP_FULL(id, TS_CLK_MUX_NONE, DIVIFY(id), GATEIFY(id))
#define COMP_NOGATE(id) \
	COMP_FULL(id, MUXIFY(id), DIVIFY(id), TS_CLK_GATE_NONE)
#define COMP_NODIV(id) \
	COMP_FULL(id, MUXIFY(id), TS_CLK_DIV_NONE, GATEIFY(id))
#define COMP_NODIV_NOGATE(id) \
	COMP_FULL(id, MUXIFY(id), TS_CLK_DIV_NONE, TS_CLK_GATE_NONE)
#define COMP_GATE_ONLY(id) \
	COMP_FULL(id, TS_CLK_MUX_NONE, TS_CLK_DIV_NONE, GATEIFY(id))

#define COMP_LIST \
    COMP_GATE_ONLY(TS_CLK_TX5326_PLL0_CLK_GATE) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PLL1_CLK_GATE) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PLL2_CLK_GATE) \
	COMP_NOMUX(TS_CLK_TX5326_PLL0_CPU_CCLK) \
	COMP_NOMUX(TS_CLK_TX5326_PLL1_CPU_CCLK) \
	COMP_NODIV_NOGATE(TS_CLK_TX5326_CPU_CORE_CLK) \
	COMP_NOGATE(TS_CLK_TX5326_GIC_CLK) \
	COMP_NOGATE(TS_CLK_TX5326_TOPNOC_CLK) \
	COMP(TS_CLK_TX5326_PERI_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_OTPC_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_GPADC_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PADC_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SYSREG_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_GPIO_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_WDT_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PWM_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_USI0_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_USI1_APB_CLK) \
	COMP(TS_CLK_TX5326_TOPAHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_HDMA0_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_HDMA1_AHB_CLK) \
	COMP(TS_CLK_TX5326_CRYPTO_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_BOOTROM_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SKE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_QSPI_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_QSPI_AHB_CLK) \
	COMP(TS_CLK_TX5326_QSPI_REF_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ACODEC_AHB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_AUD_PRE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_AUD_DAC_CCLK) \
	COMP_NOMUX(TS_CLK_TX5326_AUD_DAC_PBCLK) \
	COMP_NOMUX(TS_CLK_TX5326_AUD_ADC_CCLK) \
	COMP_NOMUX(TS_CLK_TX5326_AUD_ED_TMR_STRB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SPI0_APB_CLK) \
	COMP(TS_CLK_TX5326_SPI0_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SPI1_APB_CLK) \
	COMP(TS_CLK_TX5326_SPI1_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER0_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER0_3_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER0_4_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER0_5_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER0_6_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER0_7_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER0_8_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER1_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER1_3_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_TIMER1_4_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER1_5_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER1_6_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER1_7_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_TIMER1_8_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_I2C0_APB_CLK) \
	COMP(TS_CLK_TX5326_I2C0_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_I2C1_APB_CLK) \
	COMP(TS_CLK_TX5326_I2C1_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_I2C2_APB_CLK) \
	COMP(TS_CLK_TX5326_I2C2_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_I2C3_APB_CLK) \
	COMP(TS_CLK_TX5326_I2C3_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_UART0_APB_CLK) \
	COMP_FRAC_DIV(TS_CLK_TX5326_UART0_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_UART1_APB_CLK) \
	COMP_FRAC_DIV(TS_CLK_TX5326_UART1_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_UART2_APB_CLK) \
	COMP_FRAC_DIV(TS_CLK_TX5326_UART2_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_I2S_APB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_I2S_O_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_I2S_S_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PDM0_APB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_PDM0_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PDM1_APB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_PDM1_CORE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_I2S_PRE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_PDM0_PRE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_PDM1_PRE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SDIO0_AHB_CLK) \
	COMP(TS_CLK_TX5326_SDIO0_CARD_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SDIO1_AHB_CLK) \
	COMP(TS_CLK_TX5326_SDIO1_CARD_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_USB_AHB_CLK) \
	COMP(TS_CLK_TX5326_USB_REF_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_DDR_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DDRC_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DDRPHY_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DDRC_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DDRPHY_CORE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_DDR_CORE_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_UMCTL_P0_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_UMCTL_P1_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_UMCTL_P2_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_UMCTL_P3_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_RNE_AHB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_RNE_AXI_CLK) \
	COMP(TS_CLK_TX5326_RNE_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_CGRA_CLK) \
	COMP(TS_CLK_TX5326_MEMBUF_AXI_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VI_AHB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VI_APB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VI_NOC_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_IMG_DRV_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ISP_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ISP_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ISP_AXI_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_ISP_HALF_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_VPE_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_VPE_AXI_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_VPE_ISP_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VPE_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI2DMA_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI2DMA_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI2DMA_AXI_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI0_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI1_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_SWITCH_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_RXPHY_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI0_IPI0_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI0_IPI1_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI1_IPI0_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_MIPI_CSI1_IPI1_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_MIPI_TXCLKESC_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VPUCFG_AHB_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VPU_NOC_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_VPU_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_CVE_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_CVE_AXI_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_CVE_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_GDC_APB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_GDC_AXI_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_GDC_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DPU_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_DPU_AXI_CLK) \
	COMP_NOMUX(TS_CLK_TX5326_DPU_CORE_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ADMA_AHB_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_ADMA_AXI_CLK) \
	COMP_NODIV(TS_CLK_TX5326_CHIP_OCLK0_CLK) \
	COMP_NODIV(TS_CLK_TX5326_CHIP_OCLK1_CLK) \
	COMP_NODIV(TS_CLK_TX5326_CHIP_OCLK2_CLK) \
	COMP_NODIV(TS_CLK_TX5326_CHIP_OCLK3_CLK) \


#define _COMPIFY(id) TS_CLK_COMP_##id
#define COMPIFY(id) _COMPIFY(id)

enum ts_comp_ids {
#define COMP_FULL(id, ...) COMPIFY(id),
	COMP_LIST
#undef COMP_FULL
};

static const struct ts_comp_params ts_tx5326_comps[] = {
#define COMP_FULL(id, _mux, _div, _gate) [COMPIFY(id)] = { .mux = (_mux), .div = (_div), .gate = (_gate), },
	COMP_LIST
#undef COMP_FULL
};

#undef COMP
#undef COMP_ID
#undef COMP_NOMUX
#undef COMP_NOMUX_ID
#undef COMP_LIST

static char *frac_div_arr[] = {"uart0_core_clk", "uart1_core_clk", "uart2_core_clk"};
static int clk_tx5326_is_frac_divider(const char *name)
{
	u32 i;

	for (i = 0; i < ARRAY_SIZE(frac_div_arr); i++) {
		if (!strncmp(frac_div_arr[i], name, strlen(frac_div_arr[i])))
			return true;
	}
	return false;
}

/* Create all sub-clocks, and then register the composite clock */
struct clk *clk_tx5326_register_comp(const struct ts_comp_params *params,
					void *base, const char *name,
					const char *parent)
{
	const char *const *parent_names;
	int num_parents;
	struct clk *comp;
	const struct clk_ops *mux_ops;
	const struct clk_ops *div_ops;
	const struct clk_ops *gate_ops;
	struct clk_mux *mux;
	struct clk_gate *gate;
	void *div;
	struct clk_hw *hw = NULL;
	u32 div_id;
	unsigned long flags = 0;

	// 1 mux
	if (params->mux == TS_CLK_MUX_NONE) {
		if (!parent) {
			pr_err("MUX_NONE with parent not NULL\n");
			return ERR_PTR(-EINVAL);
		}

		mux_ops = NULL;
		mux = NULL;
		parent_names = &parent;
		num_parents = 1;
	} else {
		mux_ops = &clk_mux_ops;
		mux = ts_create_mux(&ts_tx5326_muxes[params->mux], base);
		if (!mux) {
			pr_err("create clk %s mux %d failed\n",
				name, params->mux);
			return ERR_PTR(-ENOMEM);
		}

		if ((params->mux >= MUXIFY(TS_CLK_TX5326_UART0_CORE_CLK))
			&& (params->mux <= MUXIFY(TS_CLK_TX5326_UART2_CORE_CLK))) {
			flags = CLK_SET_RATE_NO_REPARENT;
		}

		parent_names = ts_tx5326_muxes[params->mux].parent_names;
		num_parents = ts_tx5326_muxes[params->mux].num_parents;
	}
	// 2 div
	if (params->div == TS_CLK_DIV_NONE) {
		div_ops = NULL;
		div = NULL;
		if ((params->mux == MUXIFY(TS_CLK_TX5326_CHIP_OCLK0_CLK))
			|| (params->mux == MUXIFY(TS_CLK_TX5326_CHIP_OCLK1_CLK))
			|| (params->mux == MUXIFY(TS_CLK_TX5326_CHIP_OCLK2_CLK))
			|| (params->mux == MUXIFY(TS_CLK_TX5326_CHIP_OCLK3_CLK))
		//	|| (params->mux == MUXIFY(TS_CLK_TX5326_ISP_AXI_CLK))
		//	|| (params->mux == MUXIFY(TS_CLK_TX5326_ISP_DRV_CLK))
		//	|| (params->mux == MUXIFY(TS_CLK_TX5326_VI_NOC_CLK))
		//	|| (params->mux == MUXIFY(TS_CLK_TX5326_DOF_AXI_CLK))
        //    || (params->mux == MUXIFY(TS_CLK_TX5326_VPU_NOC_CLK))
            || (params->mux == MUXIFY(TS_CLK_TX5326_CPU_CORE_CLK))
        //    || (params->mux == MUXIFY(TS_CLK_TX5326_PLL_MUX))
        	) {
			flags |= CLK_SET_RATE_PARENT;
		}
	} else {
		div_id = params->div;
		if (clk_tx5326_is_frac_divider(name)) {
			pr_debug("----div_id %d frac div\n----", div_id);
			div_ops = &clk_fractional_divider_ops;
			div = (struct clk_fractional_divider *)ts_create_fractional_div(&ts_tx5326_frac_divs[div_id], base);
			hw = &((struct clk_fractional_divider *)div)->hw;
		} else {
			div_ops = &clk_divider_ops;
			div = (struct clk_divider *)ts_create_div(&ts_tx5326_divs[div_id], base);
			hw = &((struct clk_divider *)div)->hw;
		}

		if (!div) {
			pr_err("create clk %s div %d failed\n",	name, div_id);
			comp = ERR_PTR(-ENOMEM);
			goto cleanup_mux;
		}
	}
	// 3 gate
	if (params->gate == TS_CLK_GATE_NONE) {
		gate_ops = NULL;
		gate = NULL;
	} else {
		gate_ops = &clk_gate_ops;
		gate = ts_create_gate(&ts_tx5326_gates[params->gate], base);
		if (!gate) {
			pr_err("create clk %s gate %d failed\n", name, params->gate);
			comp = ERR_PTR(-ENOMEM);
			goto cleanup_div;
		}
	}

	comp = clk_register_composite(NULL, name, parent_names, num_parents,
					(mux ? &mux->hw : NULL), mux_ops,
					(div ? hw : NULL), div_ops,
					(gate ? &gate->hw : NULL), gate_ops, flags);
	if (IS_ERR_OR_NULL(comp)) {
		pr_err("register composite %s failed\n", name);
		goto cleanup_gate;
	}
	return comp;

cleanup_gate:
	kfree(gate);
cleanup_div:
	kfree(div);
cleanup_mux:
	kfree(mux);
	return comp;
}


static struct clk *tx_tx5326_clks[TS_CLK_TX5326_MAX];

static inline void clk_dm(ulong id, const char *name, struct clk *clk)
{
	int ret;

	if (id >= TS_CLK_TX5326_MAX) {
		pr_err("clk_register_clkdev %s failed\n", name);
		return;
	}

	if (IS_ERR_OR_NULL(clk)) {
		//pr_err("%s %lu failed\n", __func__, id);
		return;
	}

	ret = clk_register_clkdev(clk, name, NULL);
	if (ret) {
		pr_err("clk_register_clkdev %s failed\n", name);
		return;
	}

	tx_tx5326_clks[id] = clk;
}
// 3 register comps without mux
static int clk_tx5326_register_phases(struct ts_clk_params *paras)
{
    void *top_base = paras->top_base;

#define REGISTER_SHIFT(clk_id, clk_name, clk_parent_name) do {\
        struct clk_init_data init;  \
        struct ts_mmc_clock *mmc_clock; \
		const struct ts_shift_params *params = &ts_tx5326_shifts[SHIFTIFY(clk_id)]; \
        mmc_clock = kmalloc(sizeof(*mmc_clock), GFP_KERNEL);    \
		if (!mmc_clock) \
            return -ENOMEM; \
        init.name = (const char *)clk_name;   \
        init.flags = params->sync; \
        init.num_parents = 1;   \
        init.parent_names = clk_parent_name; \
        init.ops = &ts_mmc_clk_ops; \
        mmc_clock->id = clk_id; \
		mmc_clock->hw.init = &init; \
		mmc_clock->reg = top_base + (params->off);   \
        mmc_clock->shift = params->shift;   \
        mmc_clock->we = params->we;   \
        mmc_clock->width = params->width; \
		clk_dm(clk_id, clk_name, \
			clk_register(NULL, &mmc_clock->hw)); \
	} while (false)

	REGISTER_SHIFT(TS_CLK_TX5326_SDIO0_SMPL_CLK, "sdio0_smpl_clk", (const char* const []){"sdio0_cclk"});

#undef REGISTER_SHIFT
    return 0;
}

// 1 register pll ok
static int clk_tx5326_register_plls(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;
	void __iomem *reg;
	void __iomem *lock;
	int i;
	struct ts_pll_params *params;
	struct clk *pclk;

	for (i = 0; i < ARRAY_SIZE(ts_tx5326_plls); i++) {
		params = &ts_tx5326_plls[i];
		reg = top_base + params->off;
		lock = top_base + params->lock_off;

		clk_dm(params->id, params->name,
			ts_register_pll(params->name, &osc_in[0], reg, lock,
				params->shift, params->width, PLL_REG_MODE_COMPACT));
	}

	/* fix-frequency clocks for plls */
	clk_dm(TS_CLK_TX5326_PLL0_D2, "pll0_d2",
		ts_clk_fixed_divider("pll0_d2", "pll0", 2));
	clk_dm(TS_CLK_TX5326_PLL0_D4, "pll0_d4",
		ts_clk_fixed_divider("pll0_d4", "pll0", 4));
	clk_dm(TS_CLK_TX5326_PLL0_D8, "pll0_d8",
		ts_clk_fixed_divider("pll0_d8", "pll0", 8));
	clk_dm(TS_CLK_TX5326_PLL0_D20, "pll0_d20",
		ts_clk_fixed_divider("pll0_d20", "pll0", 20));
	clk_dm(TS_CLK_TX5326_PLL0_D40, "pll0_d40",
		ts_clk_fixed_divider("pll0_d40", "pll0", 40));


	clk_dm(TS_CLK_TX5326_PLL1_D2, "pll1_d2",
		ts_clk_fixed_divider("pll1_d2", "pll1", 2));
	clk_dm(TS_CLK_TX5326_PLL1_D4, "pll1_d4",
		ts_clk_fixed_divider("pll1_d4", "pll1", 4));
	clk_dm(TS_CLK_TX5326_PLL1_D8, "pll1_d8",
		ts_clk_fixed_divider("pll1_d8", "pll1", 8));

	pclk = clk_get(NULL, &osc_in[0]);
	if (IS_ERR_OR_NULL(pclk)) {
		pr_err("register get %s failed\n", &osc_in[0]);
		return -ENODEV;
	}

	tx_tx5326_clks[TS_CLK_TX5326_OSC_24M] = pclk;

	return 0;
}

// 2 register comps go on
static int clk_tx5326_register_comps(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;
#define REGISTER_COMP(id, name) \
		clk_dm(id, name, \
			   clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
						top_base, \
						name, NULL))
	REGISTER_COMP(TS_CLK_TX5326_CPU_CORE_CLK, "cpu_cclk");
	REGISTER_COMP(TS_CLK_TX5326_GIC_CLK, "gic_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPNOC_CLK, "topnoc_clk");
	REGISTER_COMP(TS_CLK_TX5326_PERI_APB_CLK, "peri_apb_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPAHB_CLK, "topahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_CRYPTO_AHB_CLK, "crypto_ahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_QSPI_REF_CLK, "qspi_ref_clk");
	REGISTER_COMP(TS_CLK_TX5326_SPI0_CORE_CLK, "spi0_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_SPI1_CORE_CLK, "spi1_core_clk");
    REGISTER_COMP(TS_CLK_TX5326_I2C0_CORE_CLK, "i2c0_core_clk");
    REGISTER_COMP(TS_CLK_TX5326_I2C1_CORE_CLK, "i2c1_core_clk");
    REGISTER_COMP(TS_CLK_TX5326_I2C2_CORE_CLK, "i2c2_core_clk");
    REGISTER_COMP(TS_CLK_TX5326_I2C3_CORE_CLK, "i2c3_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_UART0_CORE_CLK, "uart0_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_UART1_CORE_CLK, "uart1_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_UART2_CORE_CLK, "uart2_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO0_CARD_CLK, "sdio0_card_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO1_CARD_CLK, "sdio1_card_clk");
	REGISTER_COMP(TS_CLK_TX5326_USB_REF_CLK, "usb_ref_clk");
	REGISTER_COMP(TS_CLK_TX5326_RNE_CORE_CLK, "rne_core_clk");
	REGISTER_COMP(TS_CLK_TX5326_MEMBUF_AXI_CLK, "membuf_axi_clk");	
	REGISTER_COMP(TS_CLK_TX5326_CHIP_OCLK0_CLK, "chip_oclk0_clk");
	REGISTER_COMP(TS_CLK_TX5326_CHIP_OCLK1_CLK, "chip_oclk1_clk");
	REGISTER_COMP(TS_CLK_TX5326_CHIP_OCLK2_CLK, "chip_oclk2_clk");
	REGISTER_COMP(TS_CLK_TX5326_CHIP_OCLK3_CLK, "chip_oclk3_clk");

#undef REGISTER_COMP
	return 0;
}


// 3 register comps without mux
static int clk_tx5326_register_comps_without_mux(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;
		/* Dividing clocks, no mux */
#define REGISTER_COMP_NOMUX(id, name, parent) \
		clk_dm(id, name, \
			   clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
						top_base, name, parent))
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL0_CPU_CCLK, "cpu_cclk_pll0", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL1_CPU_CCLK, "cpu_cclk_pll1", "pll1");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_AUD_PRE_CLK, "aud_per_clk", "pll1");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_AUD_DAC_CCLK, "aud_dac_cclk", "aud_per_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_AUD_DAC_PBCLK, "aud_dac_pbclk", "aud_dac_cclk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_AUD_ADC_CCLK, "aud_adc_cclk", "aud_per_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_AUD_ED_TMR_STRB_CLK, "aud_ed_tmr_strb_clk", "aud_dac_cclk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER0_5_CLK, "tmr0_t5clk", &osc_in[0]);
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER0_6_CLK, "tmr0_t6clk", &osc_in[0]);
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER0_7_CLK, "tmr0_t7clk", "pll0_d4");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER0_8_CLK, "tmr0_t8clk", "pll0_d4");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER1_5_CLK, "tmr1_t5clk", &osc_in[0]);
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER1_6_CLK, "tmr1_t6clk", &osc_in[0]);
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER1_7_CLK, "tmr1_t7clk", "pll0_d4");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_TIMER1_8_CLK, "tmr1_t8clk", "pll0_d4");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_I2S_O_CLK, "i2s_oclk", "i2s_pre_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_I2S_S_CLK, "i2s_sclk", "i2s_pre_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PDM0_CORE_CLK, "pdm0_core_clk", "pdm0_pre_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PDM1_CORE_CLK, "pdm1_core_clk", "pdm1_pre_clk");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_I2S_PRE_CLK, "i2s_pre_clk", "pll1");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PDM0_PRE_CLK, "pdm0_pre_clk", "pll1");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PDM1_PRE_CLK, "pdm1_pre_clk", "pll1");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_DDR_APB_CLK, "ddr_apb_clk", "pll0_d2");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_DDR_CORE_CLK, "ddr_core_clk", "pll2");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_UMCTL_P0_CLK, "umctl_p0_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_UMCTL_P1_CLK, "umctl_p1_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_UMCTL_P2_CLK, "umctl_p2_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_UMCTL_P3_CLK, "umctl_p3_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_RNE_AHB_CLK, "rne_ahb_clk", "pll0_d2");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_RNE_AXI_CLK, "rne_axi_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VI_AHB_CLK, "vi_ahb_clk", "pll0_d2");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VI_APB_CLK, "vi_apb_clk", "pll0_d2");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VI_NOC_CLK, "vi_noc_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_IMG_DRV_CLK, "img_drv_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_ISP_HALF_CORE_CLK, "isp_half_core_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VPE_CORE_CLK, "vpe_core_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_MIPI_TXCLKESC_CLK, "mipi_txclkesc_clk", "pll0_d4");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VPUCFG_AHB_CLK, "vpucfg_ahb_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VPU_NOC_CLK, "vpu_noc_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_VPU_CORE_CLK, "vpu_core_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_CVE_CORE_CLK, "cve_core_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_GDC_CORE_CLK, "gdc_core_clk", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_DPU_CORE_CLK, "dpu_core_clk", "pll0");	

#undef REGISTER_COMP_NOMUX
	return 0;
}

static DEFINE_SPINLOCK(ts_clk_lock);
// 4 register divider
static int clk_tx5326_register_dividers(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;
#define REGISTER_DIV(id, name, parent) do {\
		const struct ts_div_params *params = &ts_tx5326_divs[DIVIFY(id)]; \
		clk_dm(id, name, \
			clk_register_divider_with_sync(NULL, name, parent, 0, \
					top_base + params->off, \
					params->shift, params->width, \
					params->we, params->sync, 0, &ts_clk_lock)); \
	} while (false)

	REGISTER_DIV(TS_CLK_TX5326_CPU_DBG_PCLK, "cpu_dbg_pclk", "cpu_cclk");
	REGISTER_DIV(TS_CLK_TX5326_CPU_ACLK, "cpu_aclk", "cpu_cclk");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK0_OSC_CLK, "chip_oclk0_osc", &osc_in[0]);
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK0_pll0_d4_CLK, "chip_oclk0_pll0_d4", "pll0_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK0_pll1_d4_CLK, "chip_oclk0_pll1_d4", "pll1_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK1_OSC_CLK, "chip_oclk1_osc", &osc_in[0]);
 	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK1_pll0_d4_CLK, "chip_oclk1_pll0_d4", "pll0_d4");
 	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK1_pll1_d4_CLK, "chip_oclk1_pll1_d4", "pll1_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK2_OSC_CLK, "chip_oclk2_osc", &osc_in[0]);
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK2_pll0_d4_CLK, "chip_oclk2_pll0_d4", "pll0_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK2_pll1_d4_CLK, "chip_oclk2_pll0_d4", "pll0_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK3_OSC_CLK, "chip_oclk3_osc", &osc_in[0]);
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK3_pll0_d4_CLK, "chip_oclk3_pll0_d4", "pll0_d4");
	REGISTER_DIV(TS_CLK_TX5326_CHIP_OCLK3_pll1_d4_CLK, "chip_oclk3_pll1_d4", "pll1_d4");

#undef REGISTER_DIV
	return 0;
}

// 5 register gate
static int clk_tx5326_register_gates(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

#define REGISTER_GATE(id, name, parent) do { \
		const struct ts_gate_params *params = &ts_tx5326_gates[GATEIFY(id)]; \
		clk_dm(id, name, \
			clk_register_gate(NULL, name, parent, 0, \
				top_base + params->off, \
				params->bit_idx, params->we, NULL)); \
	} while (false)

	REGISTER_GATE(TS_CLK_TX5326_PLL0_CLK_GATE, "pll0_clk", "core_clk");
	REGISTER_GATE(TS_CLK_TX5326_PLL1_CLK_GATE, "pll1_clk", "core_clk");
	REGISTER_GATE(TS_CLK_TX5326_PLL2_CLK_GATE, "pll2_clk", "core_clk");
	REGISTER_GATE(TS_CLK_TX5326_OTPC_APB_CLK, "otpc_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_GPADC_APB_CLK, "gpadc_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_PADC_APB_CLK, "padc_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SYSREG_APB_CLK, "sysreg_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_GPIO_APB_CLK, "gpio_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_WDT_APB_CLK, "wdt_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_PWM_APB_CLK, "pwm_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_USI0_APB_CLK, "usi0_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_USI1_APB_CLK, "usi1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_HDMA0_AHB_CLK, "hdma0_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_HDMA1_AHB_CLK, "hdma1_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_BOOTROM_CLK, "bootrom_clk", "crypto_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SKE_CLK, "ske_clk", "crypto_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_QSPI_APB_CLK, "ospi_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_QSPI_AHB_CLK, "ospi_ahb_clk", "crypto_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_ACODEC_AHB_CLK, "acodec_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SPI0_APB_CLK, "spi_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SPI1_APB_CLK, "spi_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_TIMER0_APB_CLK, "tmr0_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_TIMER0_3_CLK, "tmr0_t3clk", &osc_in[0]);
	REGISTER_GATE(TS_CLK_TX5326_TIMER0_4_CLK, "tmr0_t4clk", &osc_in[0]);
	REGISTER_GATE(TS_CLK_TX5326_TIMER1_APB_CLK, "tmr1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_TIMER1_3_CLK, "tmr1_t3clk", &osc_in[0]);
	REGISTER_GATE(TS_CLK_TX5326_TIMER1_4_CLK, "tmr1_t4clk", &osc_in[0]);
	REGISTER_GATE(TS_CLK_TX5326_I2C0_APB_CLK, "i2c0_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_I2C1_APB_CLK, "i2c1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_I2C2_APB_CLK, "i2c2_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_I2C3_APB_CLK, "i2c3_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_UART0_APB_CLK, "uart0_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_UART1_APB_CLK, "uart1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_UART2_APB_CLK, "uart1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_I2S_APB_CLK, "i2s_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_PDM0_APB_CLK, "pdm0_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_PDM1_APB_CLK, "pdm1_apb_clk", "peri_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SDIO0_AHB_CLK, "sdio0_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SDIO1_AHB_CLK, "sdio1_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_USB_AHB_CLK, "usb_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_DDRC_APB_CLK, "ddrc_apb_clk", "ddr_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_DDRPHY_APB_CLK, "ddrphy_apb_clk", "ddr_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_DDRC_CORE_CLK, "ddrc_core_clk", "ddr_core_clk");
	REGISTER_GATE(TS_CLK_TX5326_DDRPHY_CORE_CLK, "ddrphy_core_clk", "ddr_core_clk");
	REGISTER_GATE(TS_CLK_TX5326_CGRA_CLK, "cgra_clk", "rne_core_clk");
	REGISTER_GATE(TS_CLK_TX5326_ISP_AHB_CLK, "isp_ahb_clk", "vi_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_ISP_CORE_CLK, "isp_core_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_ISP_AXI_CLK, "isp_axi_clk", "vi_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_VPE_AHB_CLK, "vpe_ahb_clk", "vi_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_VPE_AXI_CLK, "vpe_axi_clk", "vi_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_VPE_ISP_CLK, "vpe_isp_clk", "isp_half_core_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI2DMA_AHB_CLK, "mipi2dma_ahb_clk", "vi_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI2DMA_CORE_CLK, "mipi2dma_core_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI2DMA_AXI_CLK, "mipi2dma_axi_clk", "vi_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI0_APB_CLK, "mipi_csi0_apb_clk", "vi_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI1_APB_CLK, "mipi_csi1_apb_clk", "vi_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_SWITCH_APB_CLK, "mipi_switch_apb_clk", "vi_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_RXPHY_APB_CLK, "mipi_rxphy_apb_clk", "vi_apb_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI0_IPI0_CLK, "mipi_csi0_ipi0_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI0_IPI1_CLK, "mipi_csi0_ipi1_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI1_IPI0_CLK, "mipi_csi1_ipi0_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_MIPI_CSI1_IPI1_CLK, "mipi_csi1_ipi1_clk", "img_drv_clk");
	REGISTER_GATE(TS_CLK_TX5326_CVE_AHB_CLK, "cve_ahb_clk", "vpucfg_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_CVE_AXI_CLK, "cve_axi_cclk", "vpu_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_GDC_APB_CLK, "gdc_apb_clk", "vpucfg_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_GDC_AXI_CLK, "gdc_axi_clk", "vpu_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_DPU_AHB_CLK, "dpu_ahb_clk", "vpucfg_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_DPU_AXI_CLK, "dpu_axi_cclk", "vpu_noc_clk");
	REGISTER_GATE(TS_CLK_TX5326_ADMA_AHB_CLK, "adma_ahb_clk", "vpucfg_ahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_ADMA_AXI_CLK, "adma_axi_clk", "vpu_noc_clk");

#undef REGISTER_GATE

	return 0;
}

// 6 init clk data
static void clk_tx5326_init_clk_data(struct ts_clk_params *paras)
{
	struct clk_onecell_data *clk_data = &paras->clk_data;
	pr_debug("%s \r\n",__func__);

	clk_data->clks = &tx_tx5326_clks[0];
	clk_data->clk_num = ARRAY_SIZE(tx_tx5326_clks);

}

int ts_clk_init_funcs(struct ts_clk_reg_funcs *pfuncs)
{
	if (!pfuncs)
		return -EINVAL;

	pfuncs->register_plls = clk_tx5326_register_plls;
	pfuncs->register_comps = clk_tx5326_register_comps;
	pfuncs->register_comps_without_mux = clk_tx5326_register_comps_without_mux;
	pfuncs->register_dividers = clk_tx5326_register_dividers;
	pfuncs->register_gates = clk_tx5326_register_gates;
    pfuncs->register_phases = clk_tx5326_register_phases;
	pfuncs->init_pm_ops = tx5326_clk_sleep_init;
	pfuncs->init_clk_data = clk_tx5326_init_clk_data;
	return 0;
}


