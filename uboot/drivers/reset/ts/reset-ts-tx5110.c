// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2022-2022 Tsingmicro, Inc.
 */

#define LOG_CATEGORY UCLASS_RESET

#include <common.h>
#include <dm.h>
#include <dm/device_compat.h>
#include <reset-uclass.h>
#include <asm/io.h>
#include <dt-bindings/reset/ts-tx5110-resets.h>

/* TOP_RGU*/
#define CPU_RST				0x130
#define TOP_RST				0x134
#define PERI_RST0			0x138
#define PERI_RST1			0x13C
#define OSPI_RST			0x140
#define SPI_RST				0x144
#define TIMER_RST			0x148
#define PDM_RST				0x14C
#define I2C_RST				0x150
#define UART_RST			0x154
#define I2S_RST				0x158
#define GMAC_RST			0x15C
#define ADMA_RST			0x160
#define UMCTL_RST			0x170
#define AI_RST				0x180
#define VI_RST				0x190

#define RESET_LIST \
	RESET(TS_CPU_DEBUG_RST, 		CPU_RST, 		0x1) \
	RESET(TS_CPU_DAP_SYS_RST, 		CPU_RST, 		0x2) \
	RESET(TS_VI_SYS_ALL_RST, 		TOP_RST, 		0x1) \
	RESET(TS_DDR_SYS_ALL_RST, 		TOP_RST, 		0x2) \
	RESET(TS_RNE_SYS_ALL_RST, 		TOP_RST, 		0x4) \
	RESET(TS_PWM_APB_RST, 			PERI_RST0, 		0x1) \
	RESET(TS_USI0_APB_RST, 			PERI_RST0, 		0x2) \
	RESET(TS_USI1_APB_RST, 			PERI_RST0, 		0x4) \
	RESET(TS_OTPC_APB_RST, 			PERI_RST0, 		0x8) \
	RESET(TS_GPADC_APB_RST, 		PERI_RST0, 		0x10) \
	RESET(TS_PADC_APB_RST, 			PERI_RST0, 		0x20) \
	RESET(TS_SYSREG_APB_RST, 		PERI_RST0, 		0x40) \
	RESET(TS_GPIO_APB_RST, 			PERI_RST0, 		0x80) \
	RESET(TS_WDT_APB_RST, 			PERI_RST0, 		0x200) \
	RESET(TS_WDT_T_RST, 			PERI_RST0, 		0x400) \
	RESET(TS_AUD_CODEC_AHB_RST, 	PERI_RST1, 		0x1) \
	RESET(TS_HDMA0_AHB_RST, 		PERI_RST1, 		0x10) \
	RESET(TS_HDMA1_AHB_RST, 		PERI_RST1, 		0x20) \
	RESET(TS_SDIO0_AHB_RST, 		PERI_RST1, 		0x100) \
	RESET(TS_SDIO1_AHB_RST, 		PERI_RST1, 		0x200) \
	RESET(TS_USB_AHB_RST, 			PERI_RST1, 		0x1000) \
	RESET(TS_USB_PHY_RST, 			PERI_RST1, 		0x2000) \
	RESET(TS_BOOTROM_AHB_RST, 		PERI_RST1, 		0x10000) \
	RESET(TS_SKE_RST, 				PERI_RST1, 		0x20000) \
	RESET(TS_OSPI_APB_RST, 			OSPI_RST, 		0x1) \
	RESET(TS_OSPI_AHB_RST, 			OSPI_RST, 		0x2) \
	RESET(TS_OSPI_REF_RST, 			OSPI_RST, 		0x4) \
	RESET(TS_SPI_APB_RST, 			SPI_RST, 		0x1) \
	RESET(TS_SPI_CORE_RST, 			SPI_RST, 		0x2) \
	RESET(TS_TIMER0_APB_RST, 		TIMER_RST, 		0x1) \
	RESET(TS_TIMER0_1_RST, 			TIMER_RST, 		0x2) \
	RESET(TS_TIMER0_2_RST, 			TIMER_RST, 		0x4) \
	RESET(TS_TIMER0_3_RST, 			TIMER_RST, 		0x8) \
	RESET(TS_TIMER0_4_RST, 			TIMER_RST, 		0x10) \
	RESET(TS_TIMER0_5_RST, 			TIMER_RST, 		0x20) \
	RESET(TS_TIMER0_6_RST, 			TIMER_RST, 		0x40) \
	RESET(TS_TIMER0_7_RST, 			TIMER_RST, 		0x80) \
	RESET(TS_TIMER0_8_RST, 			TIMER_RST, 		0x100) \
	RESET(TS_TIMER1_APB_RST, 		TIMER_RST, 		0x10000) \
	RESET(TS_TIMER1_1_RST, 			TIMER_RST, 		0x20000) \
	RESET(TS_TIMER1_2_RST, 			TIMER_RST, 		0x40000) \
	RESET(TS_TIMER1_3_RST, 			TIMER_RST, 		0x80000) \
	RESET(TS_TIMER1_4_RST, 			TIMER_RST, 		0x100000) \
	RESET(TS_TIMER1_5_RST, 			TIMER_RST, 		0x200000) \
	RESET(TS_TIMER1_6_RST, 			TIMER_RST, 		0x400000) \
	RESET(TS_TIMER1_7_RST, 			TIMER_RST, 		0x800000) \
	RESET(TS_TIMER1_8_RST, 			TIMER_RST, 		0x1000000) \
	RESET(TS_PDM_APB_RST, 			PDM_RST, 		0x1) \
	RESET(TS_PDM_CORE_RST, 			PDM_RST, 		0x2) \
	RESET(TS_I2C0_APB_RST, 			I2C_RST, 		0x1) \
	RESET(TS_I2C0_CORE_RST, 		I2C_RST, 		0x2) \
	RESET(TS_I2C1_APB_RST, 			I2C_RST, 		0x10) \
	RESET(TS_I2C1_CORE_RST, 		I2C_RST, 		0x20) \
	RESET(TS_I2C2_APB_RST, 			I2C_RST, 		0x100) \
	RESET(TS_I2C2_CORE_RST, 		I2C_RST, 		0x200) \
	RESET(TS_UART0_APB_RST, 		UART_RST, 		0x1) \
	RESET(TS_UART0_CORE_RST, 		UART_RST, 		0x2) \
	RESET(TS_UART1_APB_RST, 		UART_RST, 		0x10) \
	RESET(TS_UART1_CORE_RST, 		UART_RST, 		0x20) \
	RESET(TS_I2S_APB_RST, 			I2S_RST, 		0x1) \
	RESET(TS_I2S_CORE_RST, 			I2S_RST, 		0x2) \
	RESET(TS_GMAC_AHB_RST, 			GMAC_RST, 		0x1) \
	RESET(TS_GMAC_AXI_RST,			GMAC_RST, 		0x2) \
	RESET(TS_ADMA_AHB_RST, 			ADMA_RST, 		0x1) \
	RESET(TS_ADMA_AXI_RST, 			ADMA_RST, 		0x2) \
	RESET(TS_DDRC_APB_RST, 			UMCTL_RST, 		0x1) \
	RESET(TS_DDRPHY_APB_RST, 		UMCTL_RST, 		0x2) \
	RESET(TS_DDRC_CORE_RST, 		UMCTL_RST, 		0x4) \
	RESET(TS_DDRPHY_RST, 			UMCTL_RST, 		0x8) \
	RESET(TS_DDR_APB_BUS_RST, 		UMCTL_RST, 		0x10) \
	RESET(TS_AI_APB_BUS_RST, 		AI_RST, 		0x1) \
	RESET(TS_AI_AHB_BUS_RST, 		AI_RST, 		0x2) \
	RESET(TS_AI_AXI_BUS_RST, 		AI_RST, 		0x4) \
	RESET(TS_RNE_AHB_RST, 			AI_RST, 		0x10) \
	RESET(TS_RNE_AXI_RST, 			AI_RST, 		0x20) \
	RESET(TS_RNE_CORE_RST, 			AI_RST, 		0x40) \
	RESET(TS_RNE_MEMBUF_RST, 		AI_RST, 		0x80) \
	RESET(TS_AMR_AHB_RST, 			AI_RST, 		0x100) \
	RESET(TS_AMR_AXI_RST, 			AI_RST, 		0x200) \
	RESET(TS_AMR_CORE_RST, 			AI_RST, 		0x400) \
	RESET(TS_H264_APB_RST, 			AI_RST, 		0x1000) \
	RESET(TS_H264_AXI_RST, 			AI_RST, 		0x2000) \
	RESET(TS_VI_APB_BUS_RST, 		VI_RST, 		0x1) \
	RESET(TS_VI_AHB_BUS_RST, 		VI_RST, 		0x2) \
	RESET(TS_VI_AXI_BUS_RST, 		VI_RST, 		0x4) \
	RESET(TS_ISP_AHB_RST, 			VI_RST, 		0x10) \
	RESET(TS_ISP_AXI_RST, 			VI_RST, 		0x20) \
	RESET(TS_ISP_CORE_RST, 			VI_RST, 		0x40) \
	RESET(TS_VPE_AHB_RST, 			VI_RST, 		0x100) \
	RESET(TS_VPE_AXI_RST, 			VI_RST, 		0x200) \
	RESET(TS_VPE_ISP_RST, 			VI_RST, 		0x400) \
	RESET(TS_VPE_CORE_RST, 			VI_RST, 		0x800) \
	RESET(TS_MIPI_CSI0_APB_RST, 	VI_RST, 		0x100000) \
	RESET(TS_MIPI_CSI1_APB_RST, 	VI_RST, 		0x200000) \
	RESET(TS_MIPI_SWITCH_APB_RST, 	VI_RST, 		0x400000) \
	RESET(TS_MIPI_RXPHY_APB_RST, 	VI_RST, 		0x800000) \
	RESET(TS_MIPI_SWITCH_CORE_RST, 	VI_RST, 		0x1000000)

#define _RESETIFY(id) TS_RST_##id
#define RESETIFY(id) _RESETIFY(id)

enum ts_rst_ids {
#define RESET(id, ...) RESETIFY(id),
	RESET_LIST
#undef RESET
	TS_RST_NONE,
};

struct ts_rst_params {
	u32 id;
	u32 off;
	u32 bit_idx;
};

static const struct ts_rst_params ts_resets[] = {
#define RESET(_id, _off, _idx) \
	[RESETIFY(_id)] = { \
		.id = (_id), \
		.off = (_off), \
		.bit_idx = (_idx), \
	},
	RESET_LIST
#undef RESET
};

#undef RESET_LIST

#define SET_BIT(data, bit)		((data) | (0x1 << (bit)))
#define CLEAR_BIT(data, bit)		((data) & (~(0x1 << (bit))))

enum ts_pm_reset_action {
	PM_RESET_ACTION_RELEASE = 0,
	PM_RESET_ACTION_ASSERT  = 1,
	PM_RESET_ACTION_PULSE   = 2,
};

struct tx5110_reset_priv {
	u32 nr_reset;
	void __iomem *top_rgu_base;
};

static const struct ts_rst_params *ts_reset_search_by_id(u32 reset)
{
	const struct ts_rst_params *para = NULL;
	u32 i;

	for (i = 0; i < ARRAY_SIZE(ts_resets); i++) {
		if (ts_resets[i].id == reset) {
			para = &ts_resets[i];
			break;
		}
	}
	return para;
}

static int tx5110_pm_reset_assert(struct reset_ctl *rst,
				const enum ts_pm_reset_action assert_flag)
{
	struct tx5110_reset_priv *priv = dev_get_priv(rst->dev);
	const struct ts_rst_params *para = NULL;
	const u32 reset = rst->id;
	void __iomem *addr;
	u32 val, bit, index;

	debug("--%s id %d, flag %d--\n", __func__, reset, assert_flag);
	para = ts_reset_search_by_id(reset);
	if (!para)
		return -ENOENT;

	addr = priv->top_rgu_base + para->off;
	val = readl(addr);
	debug("--reg %p, bit %d--\n", addr, para->bit_idx);
	debug("--ori val 0x%x--\n", val);

	bit = para->bit_idx;
	index = 0;

	while (bit) {
		if (bit & 0x1) {
			if (assert_flag == PM_RESET_ACTION_ASSERT)
				val = SET_BIT(val, index);
			else if (assert_flag == PM_RESET_ACTION_RELEASE)
				val = CLEAR_BIT(val, index);
		}
		index++;
		bit >>= 1;
	}
	debug("--new val 0x%x--\n", val);
	writel(val, addr);
	return 0;
}

static int tx5110_reset_assert(struct reset_ctl *rst)
{
	dev_dbg(rst->dev, "%s(rst=%p) (id=%lu)\n", __func__, rst, rst->id);
	return tx5110_pm_reset_assert(rst, PM_RESET_ACTION_ASSERT);
}

static int tx5110_reset_deassert(struct reset_ctl *rst)
{
	debug("%s(rst=%p) (id=%lu)\n", __func__, rst, rst->id);
	return tx5110_pm_reset_assert(rst, PM_RESET_ACTION_RELEASE);
}

static int tx5110_reset_request(struct reset_ctl *rst)
{
	struct tx5110_reset_priv *priv = dev_get_priv(rst->dev);

	debug("%s(rst=%p) (id=%lu) (nr_reset=%d)\n", __func__,
		rst, rst->id, priv->nr_reset);

	if (rst->id >= priv->nr_reset)
		return -EINVAL;

	return 0;
}

static int tx5110_reset_free(struct reset_ctl *rst)
{
	struct tx5110_reset_priv *priv = dev_get_priv(rst->dev);

	debug("%s(rst=%p) (id=%lu) (nr_reset=%d)\n", __func__,
		rst, rst->id, priv->nr_reset);
	return 0;
}

static bool probed;
static int tx5110_reset_probe(struct udevice *dev)
{
	struct tx5110_reset_priv *priv = dev_get_priv(dev);
	fdt_addr_t addr;

	debug("---%s enter---\n", __func__);

	if (probed)
		return -ENOTSUPP;

	addr = dev_read_addr_index(dev, 0);
	if (addr == FDT_ADDR_T_NONE) {
		printf("%s get addr0 failed", __func__);
		return -EINVAL;
	}
	priv->top_rgu_base = (void *)addr;

	pr_debug("--top_rgu %p--\n", priv->top_rgu_base);

	priv->nr_reset = TS_RST_MAX;
	probed = true;
	return 0;
}

const struct reset_ops tx5110_reset_ops = {
	.request = tx5110_reset_request,
	.rfree = tx5110_reset_free,
	.rst_assert = tx5110_reset_assert,
	.rst_deassert = tx5110_reset_deassert,
};

static const struct udevice_id tx5110_reset_ids[] = {
	{ .compatible = "ts,tx5110-reset" },
	{ }
};

U_BOOT_DRIVER(ts_tx5110_reset) = {
	.name		= "ts_tx5110_reset",
	.id		= UCLASS_RESET,
	.of_match	= tx5110_reset_ids,
	.ops		= &tx5110_reset_ops,
	.probe		= tx5110_reset_probe,
	.priv_auto_alloc_size	= sizeof(struct tx5110_reset_priv),
};
