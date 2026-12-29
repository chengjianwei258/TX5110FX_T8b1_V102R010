// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2022-2022 Tsingmicro, Inc.
 */

#define DEBUG

#include <asm/io.h>
#include <dt-bindings/clock/ts-tx5326-clk.h>
#include <dm.h>
#include <log.h>
#include <mapmem.h>
#include "linux/clk-provider.h"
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

/* All methods are delegated to CCF clocks */

/* Parents for muxed clocks */
static const char * const cpu_core_clk_sels[] = 	{ &osc_in[0], "pll0", "pll1" };
static const char * const gic_clk_sels[] = 			{ &osc_in[0], "pll0" };
static const char * const topnoc_clk_sels[] = 		{ &osc_in[0], "pll0"};
static const char * const peri_apb_clk_sels[] = 	{ &osc_in[0], "pll0_d2"};
static const char * const topahb_clk_sels[] = 		{ &osc_in[0], "pll0_d2"};
static const char * const crypto_ahb_clk_sels[] = 	{ &osc_in[0], "pll0"};
static const char * const ospi_ref_clk_sels[] = 	{ &osc_in[0], "pll0"};
static const char * const sdio0_card_clk_sels[] = 	{ &osc_in[0], "pll0"};
static const char * const sdio1_card_clk_sels[] = 	{ &osc_in[0], "pll0"};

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

#define DIV(id, off, shift, width, we, sync) DIV_FLAGS(id, off, shift, width, we, sync, 0)
#define DIV_LIST \
	DIV(TS_CLK_TX5326_PLL0_CPU_CCLK, CPU_CFG0, 12, 3, WE_INVALID, 15) \
	DIV(TS_CLK_TX5326_PLL1_CPU_CCLK, CPU_CFG0, 8, 3, WE_INVALID, 11) \
	DIV(TS_CLK_TX5326_CPU_DBG_PCLK, CPU_CFG0, 16, 6, WE_INVALID, 22) \
	DIV(TS_CLK_TX5326_CPU_ACLK, CPU_CFG0, 24, 4, WE_INVALID, 28) \
	DIV(TS_CLK_TX5326_GIC_CLK, CPU_CFG1, 4, 4, WE_INVALID, 8) \
	DIV(TS_CLK_TX5326_TOPNOC_CLK, TOP_CLK_CFG, 4, 5, WE_INVALID, 9) \
	DIV(TS_CLK_TX5326_PERI_APB_CLK, PERI_P_CFG0, 4, 4, WE_INVALID, 8) \
	DIV(TS_CLK_TX5326_TOPAHB_CLK, PERI_H_CFG0, 4, 4, WE_INVALID, 8) \
	DIV(TS_CLK_TX5326_CRYPTO_AHB_CLK, CRYPTO_CFG0, 4, 4, WE_INVALID, 8) \
	DIV(TS_CLK_TX5326_QSPI_REF_CLK, OSPI_CFG, 4, 4, WE_INVALID, 8) \
	DIV(TS_CLK_TX5326_SDIO0_CARD_CLK, SDIO_CFG0, 8, 6, WE_INVALID, 14) \
	DIV(TS_CLK_TX5326_SDIO1_CARD_CLK, SDIO_CFG1, 8, 6, WE_INVALID, 14) \

#define _DIVIFY(id) TS_CLK_TX5326_DIV_##id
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
	GATE(TS_CLK_TX5326_SDIO0_AHB_CLK, SDIO_CFG0, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO0_CARD_CLK, SDIO_CFG0, 1, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO1_AHB_CLK, SDIO_CFG1, 0, WE_INVALID) \
	GATE(TS_CLK_TX5326_SDIO1_CARD_CLK, SDIO_CFG1, 1, WE_INVALID) \

#define _GATEIFY(id) TS_CLK_TX5326_GATE_##id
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

#define MUX(id, reg, shift, width, we, sync) \
	MUX_PARENTS(id, generic_sels, reg, shift, width, we, sync)

/* TODO:*/
#define MUX_LIST \
	MUX_PARENTS(TS_CLK_TX5326_CPU_CORE_CLK, cpu_core_clk_sels, CPU_CFG0, 0, 3, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_GIC_CLK, gic_clk_sels, CPU_CFG1, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_TOPNOC_CLK, topnoc_clk_sels, TOP_CLK_CFG, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_PERI_APB_CLK, peri_apb_clk_sels, PERI_P_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_TOPAHB_CLK, topahb_clk_sels, PERI_H_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_CRYPTO_AHB_CLK, crypto_ahb_clk_sels, CRYPTO_CFG0, 0, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_QSPI_REF_CLK, ospi_ref_clk_sels, OSPI_CFG, 3, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SDIO0_CARD_CLK, sdio0_card_clk_sels, SDIO_CFG0, 2, 1, WE_INVALID, SYNC_INVALID) \
	MUX_PARENTS(TS_CLK_TX5326_SDIO1_CARD_CLK, sdio1_card_clk_sels, SDIO_CFG1, 2, 1, WE_INVALID, SYNC_INVALID) \

#define _MUXIFY(id) TS_CLK_TX5326_MUX_##id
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

#define COMP(id) \
	COMP_FULL(id, MUXIFY(id), DIVIFY(id), GATEIFY(id))
#define COMP_NOMUX(id) \
	COMP_FULL(id, TS_CLK_MUX_NONE, DIVIFY(id), GATEIFY(id))
#define COMP_NOGATE(id) \
	COMP_FULL(id, MUXIFY(id), DIVIFY(id), TS_CLK_GATE_NONE)
#define COMP_NODIV(id) \
	COMP_FULL(id, MUXIFY(id), TS_CLK_DIV_NONE, GATEIFY(id))
#define COMP_MUX_ONLY(id) \
	COMP_FULL(id, MUXIFY(id), TS_CLK_DIV_NONE, TS_CLK_GATE_NONE)
#define COMP_DIV_ONLY(id) \
	COMP_FULL(id, TS_CLK_MUX_NONE, DIVIFY(id), TS_CLK_GATE_NONE)
#define COMP_GATE_ONLY(id) \
	COMP_FULL(id, TS_CLK_MUX_NONE, TS_CLK_DIV_NONE, GATEIFY(id))
#define COMP_MUX_ONLY(id) \
	COMP_FULL(id, MUXIFY(id), TS_CLK_DIV_NONE, TS_CLK_GATE_NONE)
#define COMP_LIST \
    COMP_GATE_ONLY(TS_CLK_TX5326_PLL0_CLK_GATE) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PLL1_CLK_GATE) \
	COMP_GATE_ONLY(TS_CLK_TX5326_PLL2_CLK_GATE) \
	COMP_NOMUX(TS_CLK_TX5326_PLL0_CPU_CCLK) \
	COMP_NOMUX(TS_CLK_TX5326_PLL1_CPU_CCLK) \
	COMP_MUX_ONLY(TS_CLK_TX5326_CPU_CORE_CLK) \
	COMP_DIV_ONLY(TS_CLK_TX5326_CPU_DBG_PCLK) \
	COMP_DIV_ONLY(TS_CLK_TX5326_CPU_ACLK) \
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
	COMP_GATE_ONLY(TS_CLK_TX5326_SDIO0_AHB_CLK) \
	COMP(TS_CLK_TX5326_SDIO0_CARD_CLK) \
	COMP_GATE_ONLY(TS_CLK_TX5326_SDIO1_AHB_CLK) \
	COMP(TS_CLK_TX5326_SDIO1_CARD_CLK) \

#define _COMPIFY(id) TS_CLK_COMP_##id
#define COMPIFY(id) _COMPIFY(id)

enum ts_comp_ids {
#define COMP_FULL(id, ...) COMPIFY(id),
	COMP_LIST
#undef COMP_FULL
};

static const struct ts_comp_params ts_tx5326_comps[] = {
#define COMP_FULL(id, _mux, _div, _gate) \
	[COMPIFY(id)] = { \
		.mux = (_mux), \
		.div = (_div), \
		.gate = (_gate), \
	},
	COMP_LIST
#undef COMP_FULL
};

#undef COMP
#undef COMP_ID
#undef COMP_NOMUX
#undef COMP_NOMUX_ID
#undef COMP_LIST

static int clk_tx5326_is_frac_divider(const char *name)
{
	u32 i;
	char *frac_div_arr[] = {"uart0_sclk", "uart1_sclk"};

	for (i = 0; i < ARRAY_SIZE(frac_div_arr); i++) {
		if (!strncmp(frac_div_arr[i], name, strlen(frac_div_arr[i])))
			return true;
	}
	return false;
}

static struct clk_div_table oclk_div_table[] = {
	{ 0, 1 }, { 1, 3 }, { 2, 5 }, { 3, 9 }
};
struct clk_div_table *clk_tx5326_get_div_table(const char *name)
{
	u32 i;
	char *selftable_div_arr[] = {"chip_oclk_i0", "chip_oclk_i1",
		"chip_oclk_i2", "chip_oclk_i3"};

	for (i = 0; i < ARRAY_SIZE(selftable_div_arr); i++) {
		if (!strncmp(selftable_div_arr[i], name, strlen(selftable_div_arr[i])))
			return oclk_div_table;
	}
	return NULL;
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
	struct clk *clk;
	u32 div_id = 0;
	struct clk_div_table *table;

	if (params->mux == TS_CLK_MUX_NONE) {
		if (!parent) {
			printf("params->mux:%d div:%d gate:%d \n",params->mux, params->div, params->gate);
			printf("MUX_NONE with parent not NULL\n");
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
			printf("create clk %s mux %d failed\n", name, params->mux);
			return ERR_PTR(-ENOMEM);
		}

		parent_names = mux->parent_names;
		num_parents = mux->num_parents;
	}

	if (params->div == TS_CLK_DIV_NONE) {
		div_ops = NULL;
		div = NULL;
	} else {
		div_id = params->div;
		if (clk_tx5326_is_frac_divider(name)) {
			div_ops = &clk_fractional_divider_ops;
			div = (struct clk_fractional_divider *)ts_create_fractional_div(&ts_tx5326_divs[div_id], base);
			clk = &((struct clk_fractional_divider *)div)->clk;
		} else {
			div_ops = &clk_divider_ops;
			table = clk_tx5326_get_div_table(name);
			div = (struct clk_divider *)ts_create_div(&ts_tx5326_divs[div_id], base, table);
			clk = &((struct clk_divider *)div)->clk;
		}

		if (!div) {
			printf("create clk %s div %d failed\n", name, div_id);
			comp = ERR_PTR(-ENOMEM);
			goto cleanup_mux;
		}
	}

	if (params->gate == TS_CLK_GATE_NONE) {
		gate_ops = NULL;
		gate = NULL;
	} else {
		gate_ops = &clk_gate_ops;
		gate = ts_create_gate(&ts_tx5326_gates[params->gate], base);

		if (!gate) {
			printf("create clk %s gate %d failed\n", name, params->gate);
			comp = ERR_PTR(-ENOMEM);
			goto cleanup_div;
		}
	}

	comp = clk_register_composite(NULL, name, parent_names, num_parents,
					(mux ? &mux->clk : NULL), mux_ops,
					(div ? clk : NULL), div_ops,
					(gate ? &gate->clk : NULL), gate_ops, CLK_GET_RATE_NOCACHE);
	if (IS_ERR(comp)) {
		printf("register composite %s failed\n", name);
		goto cleanup_gate;
	}
	return comp;

cleanup_gate:
	if (gate)
		free(gate);
cleanup_div:
	if (div)
		free(div);
cleanup_mux:
	if (mux)
		free(mux);
	return comp;
}

static int clk_tx5326_register_plls(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;
	void __iomem *reg;
	void __iomem *lock;
	int i;

    //printf(" ======== %s pll register at %d \n", __func__, __LINE__);

	for (i = 0; i < ARRAY_SIZE(ts_tx5326_plls); i++) {
		struct ts_pll_params *params = &ts_tx5326_plls[i];
		reg = top_base + params->off;
		lock = top_base + params->lock_off;

		clk_dm(params->id,
			ts_register_pll(params->name, &osc_in[0], reg, lock,
				params->shift, params->width, PLL_REG_MODE_COMPACT));
	}

	/* fix-frequency clocks for plls */
	clk_dm(TS_CLK_TX5326_PLL0_D2,
		ts_clk_fixed_divider("pll0_d2", "pll0", 2));
	clk_dm(TS_CLK_TX5326_PLL0_D4,
		ts_clk_fixed_divider("pll0_d4", "pll0", 4));
	clk_dm(TS_CLK_TX5326_PLL0_D8,
		ts_clk_fixed_divider("pll0_d8", "pll0", 8));
	clk_dm(TS_CLK_TX5326_PLL0_D20,
		ts_clk_fixed_divider("pll0_d20", "pll0", 20));
	clk_dm(TS_CLK_TX5326_PLL0_D40,
		ts_clk_fixed_divider("pll0_d40", "pll0", 40));
	clk_dm(TS_CLK_TX5326_PLL1_D2,
		ts_clk_fixed_divider("pll1_d2", "pll1", 2));
	clk_dm(TS_CLK_TX5326_PLL1_D4,
		ts_clk_fixed_divider("pll1_d4", "pll1", 4));
	clk_dm(TS_CLK_TX5326_PLL1_D8,
		ts_clk_fixed_divider("pll1_d8", "pll1", 8));

#if 0
	/* divider "div0_codec_dac_cclk" is parent of comp "aud_dac_cclk"), register here */
	const struct ts_comp_params *params;
	params = &ts_tx5326_comps[DIVIFY(TS_CLK_TX5326_DIV0_CODEC_DAC_CCLK)];
	clk_dm(TS_CLK_TX5326_DIV0_CODEC_DAC_CCLK,
		clk_tx5326_register_comp(params, top_base, "div0_codec_dac_cclk", "pll1"));

	/* divider "div0_codec_adc_cclk" is parent of comp "aud_adc_cclk"), register here */
	params = &ts_tx5326_comps[DIVIFY(TS_CLK_TX5326_DIV0_CODEC_ADC_CCLK)];
	clk_dm(TS_CLK_TX5326_DIV0_CODEC_ADC_CCLK,
		clk_tx5326_register_comp(params, top_base, "div0_codec_adc_cclk", "pll1"));
#endif
	return 0;
}

static int clk_tx5326_register_comps(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

	//printf("--TS_CLK_MUX_NONE  %d--\n", TS_CLK_MUX_NONE);
	//printf("--TS_CLK_DIV_NONE  %d--\n", TS_CLK_DIV_NONE);
	//printf("--TS_CLK_GATE_NONE %d--\n", TS_CLK_GATE_NONE);

	#define REGISTER_COMP(id, name) \
		clk_dm(id, \
			clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
							top_base, name, NULL))
	REGISTER_COMP(TS_CLK_TX5326_CPU_CORE_CLK, "cpu_cclk");
	REGISTER_COMP(TS_CLK_TX5326_GIC_CLK, "gic_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPNOC_CLK, "topnoc_clk");
	REGISTER_COMP(TS_CLK_TX5326_PERI_APB_CLK, "peri_apb_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPAHB_CLK, "topahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_CRYPTO_AHB_CLK, "crypto_ahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_QSPI_REF_CLK, "qspi_ref_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO0_CARD_CLK, "sdio0_card_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO1_CARD_CLK, "sdio1_card_clk");

#undef REGISTER_COMP

	return 0;
}

static int clk_tx5326_register_comps_without_mux(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

	#define REGISTER_COMP_NOMUX(id, name, parent) \
		clk_dm(id, \
			   clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
						top_base, name, parent))
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL0_CPU_CCLK, "cpu_cclk_pll0", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL1_CPU_CCLK, "cpu_cclk_pll1", "pll1");

#undef REGISTER_COMP_NOMUX

	return 0;
}


static int clk_tx5326_register_dividers(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

	#define REGISTER_DIV(id, name, parent) \
		clk_dm(id, \
			clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
				top_base, name, parent))
	REGISTER_DIV(TS_CLK_TX5326_CPU_DBG_PCLK, "cpu_dbg_pclk", "cpu_cclk");
	REGISTER_DIV(TS_CLK_TX5326_CPU_ACLK, "cpu_aclk", "cpu_cclk");

#undef REGISTER_DIV

	return 0;
}

static int clk_tx5326_register_gates(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

	#define REGISTER_GATE(id, name, parent) \
        clk_dm(id, \
            clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
                top_base, name, parent))
	//REGISTER_GATE(TS_CLK_TX5326_PLL0_CLK_GATE, "pll0_clk", "core_clk");
	//REGISTER_GATE(TS_CLK_TX5326_PLL1_CLK_GATE, "pll1_clk", "core_clk");
	//REGISTER_GATE(TS_CLK_TX5326_PLL2_CLK_GATE, "pll2_clk", "core_clk");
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
	REGISTER_GATE(TS_CLK_TX5326_SDIO0_AHB_CLK, "sdio0_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SDIO1_AHB_CLK, "sdio1_ahb_clk", "topahb_clk");

#undef REGISTER_GATE

	return 0;
}
#if 0
static int clk_tx5326_register_all(struct ts_clk_params *paras)
{
	void *top_base = paras->top_base;

#define REGISTER_GATE(id, name, parent) \
        clk_dm(id, \
            clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
                top_base, name, parent))

#define REGISTER_DIV(id, name, parent) \
		clk_dm(id, \
			clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
				top_base, name, parent))

#define REGISTER_COMP_NOMUX(id, name, parent) \
		clk_dm(id, \
			   clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
						top_base, name, parent))

#define REGISTER_COMP(id, name) \
		clk_dm(id, \
			clk_tx5326_register_comp(&ts_tx5326_comps[COMPIFY(id)], \
							top_base, name, NULL))
	REGISTER_COMP(TS_CLK_TX5326_CPU_CORE_CLK, "cpu_cclk");
	REGISTER_COMP(TS_CLK_TX5326_GIC_CLK, "gic_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPNOC_CLK, "topnoc_clk");
	REGISTER_COMP(TS_CLK_TX5326_PERI_APB_CLK, "peri_apb_clk");
	REGISTER_COMP(TS_CLK_TX5326_TOPAHB_CLK, "topahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_CRYPTO_AHB_CLK, "crypto_ahb_clk");
	REGISTER_COMP(TS_CLK_TX5326_QSPI_REF_CLK, "qspi_ref_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO0_CARD_CLK, "sdio0_card_clk");
	REGISTER_COMP(TS_CLK_TX5326_SDIO1_CARD_CLK, "sdio1_card_clk");

	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL0_CPU_CCLK, "cpu_cclk_pll0", "pll0");
	REGISTER_COMP_NOMUX(TS_CLK_TX5326_PLL1_CPU_CCLK, "cpu_cclk_pll1", "pll1");

	REGISTER_DIV(TS_CLK_TX5326_CPU_DBG_PCLK, "cpu_dbg_pclk", "cpu_cclk");
	REGISTER_DIV(TS_CLK_TX5326_CPU_ACLK, "cpu_aclk", "cpu_cclk");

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
	REGISTER_GATE(TS_CLK_TX5326_SDIO0_AHB_CLK, "sdio0_ahb_clk", "topahb_clk");
	REGISTER_GATE(TS_CLK_TX5326_SDIO1_AHB_CLK, "sdio1_ahb_clk", "topahb_clk");



#undef REGISTER_DIV
#undef REGISTER_GATE
#undef REGISTER_COMP
#undef REGISTER_COMP_NOMUX

    return 0;
}
#endif

int ts_clk_init_funcs(struct ts_clk_reg_funcs *pfuncs)
{
	if (!pfuncs)
		return -EINVAL;

	pfuncs->register_plls = clk_tx5326_register_plls;
	pfuncs->register_comps = clk_tx5326_register_comps;
	pfuncs->register_comps_without_mux = clk_tx5326_register_comps_without_mux;
	pfuncs->register_dividers = clk_tx5326_register_dividers;
	pfuncs->register_gates = clk_tx5326_register_gates;
    //pfuncs->register_all = clk_tx5326_register_all;
	return 0;
}