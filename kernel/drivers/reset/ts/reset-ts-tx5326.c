// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2022-2022 Tsingmicro, Inc.
 */
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/reset-controller.h>
#include <dt-bindings/reset/ts-tx5326-resets.h>

/* TOP_RGU*/
#define CPU_RST_CFG             0x150
#define TOP_RST_CFG				0x154
#define PERI_RST_CFG0			0x158
#define PERI_RST_CFG1			0x15c
#define OSPI_RST_CFG			0x160
#define SPI_RST_CFG				0x164
#define TMR_RST_CFG				0x168
#define PDM_RST_CFG				0x16c
#define I2C_RST_CFG			    0x170
#define UART_RST_CFG		    0x174
#define I2S_RST_CFG			    0x178
#define GMAC_RST_CFG		    0x17c
#define CRYPTO_RST_CFG		    0x180
#define UMCTL_RST_CFG		    0x190
#define RNE_RST_CFG			    0x1a0
#define VI_RST_CFG		 	    0x1b0
#define VPE_RST_CFG			    0x1c0

#define TOP_RGU			0

#define RESET_LIST \
	RESET(TS_CPU_DAP_DBG_RST, TOP_RGU, CPU_RST_CFG, 0x1) \
	RESET(TS_CPU_DAP_SYS_RST, TOP_RGU, CPU_RST_CFG, 0x2) \
	RESET(TS_GIC_RST, TOP_RGU, CPU_RST_CFG, 0x8) \
	RESET(TS_VI_SYS_ALL_RST, TOP_RGU, TOP_RST_CFG, 0x1) \
	RESET(TS_DDR_SYS_ALL_RST, TOP_RGU, TOP_RST_CFG, 0x2) \
	RESET(TS_RNE_SYS_ALL_RST, TOP_RGU, TOP_RST_CFG, 0x4) \
	RESET(TS_VPU_SYS_ALL_RST, TOP_RGU, TOP_RST_CFG, 0x8) \
	RESET(TS_PWM_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x1) \
	RESET(TS_USI0_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x2) \
	RESET(TS_USI1_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x4) \
	RESET(TS_OTPC_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x8) \
	RESET(TS_GPADC_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x10) \
	RESET(TS_PADC_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x20) \
	RESET(TS_SYSREG_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x40) \
	RESET(TS_GPIO_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x80) \
	RESET(TS_WDT_APB_RST, TOP_RGU, PERI_RST_CFG0, 0x100) \
	RESET(TS_WDT_T_RST, TOP_RGU, PERI_RST_CFG0, 0x200) \
	RESET(TS_AUD_CODEC_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x1) \
	RESET(TS_HDMA0_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x10) \
	RESET(TS_HDMA1_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x20) \
	RESET(TS_SDHCI0_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x100) \
	RESET(TS_SDHCI1_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x200) \
	RESET(TS_USB_AHB_RST, TOP_RGU, PERI_RST_CFG1, 0x1000) \
	RESET(TS_USB_PHY_RST, TOP_RGU, PERI_RST_CFG1, 0x2000) \
	RESET(TS_OSPI_APB_RST, TOP_RGU, OSPI_RST_CFG, 0x1) \
	RESET(TS_OSPI_AHB_RST, TOP_RGU, OSPI_RST_CFG, 0x2) \
	RESET(TS_OSPI_REF_RST, TOP_RGU, OSPI_RST_CFG, 0x4) \
	RESET(TS_SPI0_APB_RST, TOP_RGU, SPI_RST_CFG, 0x1) \
	RESET(TS_SPI0_CORE_RST, TOP_RGU, SPI_RST_CFG, 0x2) \
	RESET(TS_SPI1_APB_RST, TOP_RGU, SPI_RST_CFG, 0x10) \
	RESET(TS_SPI1_CORE_RST, TOP_RGU, SPI_RST_CFG, 0x20) \
	RESET(TS_TIMER0_APB_RST, TOP_RGU, TMR_RST_CFG, 0x1) \
	RESET(TS_TIMER0_1_RST, TOP_RGU, TMR_RST_CFG, 0x2) \
	RESET(TS_TIMER0_2_RST, TOP_RGU, TMR_RST_CFG, 0x4) \
	RESET(TS_TIMER0_3_RST, TOP_RGU, TMR_RST_CFG, 0x8) \
	RESET(TS_TIMER0_4_RST, TOP_RGU, TMR_RST_CFG, 0x10) \
	RESET(TS_TIMER0_5_RST, TOP_RGU, TMR_RST_CFG, 0x20) \
	RESET(TS_TIMER0_6_RST, TOP_RGU, TMR_RST_CFG, 0x40) \
	RESET(TS_TIMER0_7_RST, TOP_RGU, TMR_RST_CFG, 0x80) \
	RESET(TS_TIMER0_8_RST, TOP_RGU, TMR_RST_CFG, 0x100) \
	RESET(TS_TIMER1_APB_RST, TOP_RGU, TMR_RST_CFG, 0x10000) \
	RESET(TS_TIMER1_1_RST, TOP_RGU, TMR_RST_CFG, 0x20000) \
	RESET(TS_TIMER1_2_RST, TOP_RGU, TMR_RST_CFG, 0x40000) \
	RESET(TS_TIMER1_3_RST, TOP_RGU, TMR_RST_CFG, 0x80000) \
	RESET(TS_TIMER1_4_RST, TOP_RGU, TMR_RST_CFG, 0x100000) \
	RESET(TS_TIMER1_5_RST, TOP_RGU, TMR_RST_CFG, 0x200000) \
	RESET(TS_TIMER1_6_RST, TOP_RGU, TMR_RST_CFG, 0x400000) \
	RESET(TS_TIMER1_7_RST, TOP_RGU, TMR_RST_CFG, 0x800000) \
	RESET(TS_TIMER1_8_RST, TOP_RGU, TMR_RST_CFG, 0x1000000) \
	RESET(TS_PDM0_APB_RST, TOP_RGU, PDM_RST_CFG, 0x1) \
	RESET(TS_PDM0_CORE_RST, TOP_RGU, PDM_RST_CFG, 0x2) \
	RESET(TS_PDM1_APB_RST, TOP_RGU, PDM_RST_CFG, 0x10) \
	RESET(TS_PDM1_CORE_RST, TOP_RGU, PDM_RST_CFG, 0x20) \
	RESET(TS_I2C0_APB_RST, TOP_RGU, I2C_RST_CFG, 0x1) \
	RESET(TS_I2C0_CORE_RST, TOP_RGU, I2C_RST_CFG, 0x2) \
	RESET(TS_I2C1_APB_RST, TOP_RGU, I2C_RST_CFG, 0x10) \
	RESET(TS_I2C1_CORE_RST, TOP_RGU, I2C_RST_CFG, 0x20) \
	RESET(TS_I2C2_APB_RST, TOP_RGU, I2C_RST_CFG, 0x100) \
	RESET(TS_I2C2_CORE_RST, TOP_RGU, I2C_RST_CFG, 0x200) \
	RESET(TS_I2C3_APB_RST, TOP_RGU, I2C_RST_CFG, 0x1000) \
	RESET(TS_I2C3_CORE_RST, TOP_RGU, I2C_RST_CFG, 0x2000) \
	RESET(TS_UART0_APB_RST, TOP_RGU, UART_RST_CFG, 0x1) \
	RESET(TS_UART0_CORE_RST, TOP_RGU, UART_RST_CFG, 0x2) \
	RESET(TS_UART1_APB_RST, TOP_RGU, UART_RST_CFG, 0x10) \
	RESET(TS_UART1_CORE_RST, TOP_RGU, UART_RST_CFG, 0x20) \
	RESET(TS_UART2_APB_RST, TOP_RGU, UART_RST_CFG, 0x100) \
	RESET(TS_UART2_CORE_RST, TOP_RGU, UART_RST_CFG, 0x200) \
	RESET(TS_I2S_APB_RST, TOP_RGU, I2S_RST_CFG, 0x1) \
	RESET(TS_I2S_CORE_RST, TOP_RGU, I2S_RST_CFG, 0x2) \
	RESET(TS_GMAC_AHB_RST, TOP_RGU, GMAC_RST_CFG, 0x1) \
	RESET(TS_GMAC_AXI_RST, TOP_RGU, GMAC_RST_CFG, 0x2) \
	RESET(TS_SKE_RST, TOP_RGU, CRYPTO_RST_CFG, 0x2) \
	RESET(TS_BOOTROM_AHB_RST, TOP_RGU, CRYPTO_RST_CFG, 0x20) \
	RESET(TS_DDRC_APB_RST, TOP_RGU, UMCTL_RST_CFG, 0x1) \
	RESET(TS_DDRPHY_APB_RST, TOP_RGU, UMCTL_RST_CFG, 0x2) \
	RESET(TS_DDRC_CORE_RST, TOP_RGU, UMCTL_RST_CFG, 0x4) \
	RESET(TS_DDRPHY_RST, TOP_RGU, UMCTL_RST_CFG, 0x8) \
	RESET(TS_RNE_AHB_RST, TOP_RGU, RNE_RST_CFG, 0x1) \
	RESET(TS_RNE_AXI_RST, TOP_RGU, RNE_RST_CFG, 0x2) \
	RESET(TS_RNE_CORE_RST, TOP_RGU, RNE_RST_CFG, 0x4) \
	RESET(TS_RNE_MEMBUF_RST, TOP_RGU, RNE_RST_CFG, 0x8) \
	RESET(TS_VI_APB_BUS_RST, TOP_RGU, VI_RST_CFG, 0x1) \
	RESET(TS_ISP_AHB_RST, TOP_RGU, VI_RST_CFG, 0x10) \
	RESET(TS_ISP_AXI_RST, TOP_RGU, VI_RST_CFG, 0x20) \
	RESET(TS_ISP_CORE_RST, TOP_RGU, VI_RST_CFG, 0x40) \
	RESET(TS_ISP_HALF_CORE_RST, TOP_RGU, VI_RST_CFG, 0x80) \
	RESET(TS_VPE_AHB_RST, TOP_RGU, VI_RST_CFG, 0x100) \
	RESET(TS_VPE_AXI_RST, TOP_RGU, VI_RST_CFG, 0x200) \
	RESET(TS_VPE_ISP_RST, TOP_RGU, VI_RST_CFG, 0x400) \
	RESET(TS_VPE_CORE_RST, TOP_RGU, VI_RST_CFG, 0x800) \
	RESET(TS_MIPI2DMA_AHB_RST, TOP_RGU, VI_RST_CFG, 0x10000) \
	RESET(TS_MIPI2DMA_AXI_RST, TOP_RGU, VI_RST_CFG, 0x20000) \
	RESET(TS_MIPI2DMA_CORE_RST, TOP_RGU, VI_RST_CFG, 0x40000) \
	RESET(TS_MIPI_CSI0_APB_RST, TOP_RGU, VI_RST_CFG, 0x100000) \
	RESET(TS_MIPI_CSI1_APB_RST, TOP_RGU, VI_RST_CFG, 0x200000) \
	RESET(TS_MIPI_SWITCH_APB_RST, TOP_RGU, VI_RST_CFG, 0x400000) \
	RESET(TS_MIPI_RXPHY_APB_RST, TOP_RGU, VI_RST_CFG, 0x800000) \
	RESET(TS_MIPI_SWITCH_CORE_RST, TOP_RGU, VI_RST_CFG, 0x1000000) \
	RESET(TS_VPU_CORE_RST, TOP_RGU, VPE_RST_CFG, 0x1) \
	RESET(TS_GDC_APB_RST, TOP_RGU, VPE_RST_CFG, 0x10) \
	RESET(TS_GDC_AXI_RST, TOP_RGU, VPE_RST_CFG, 0x20) \
	RESET(TS_GDC_CORE_RST, TOP_RGU, VPE_RST_CFG, 0x40) \
	RESET(TS_CVE_AHB_RST, TOP_RGU, VPE_RST_CFG, 0x100) \
	RESET(TS_CVE_AXI_RST, TOP_RGU, VPE_RST_CFG, 0x200) \
	RESET(TS_CVE_CORE_RST, TOP_RGU, VPE_RST_CFG, 0x400) \
	RESET(TS_ADMA_AHB_RST, TOP_RGU, VPE_RST_CFG, 0x1000) \
	RESET(TS_ADMA_AXI_RST, TOP_RGU, VPE_RST_CFG, 0x2000) \
	RESET(TS_DPU_RST, TOP_RGU, VPE_RST_CFG, 0x10000) \

#define _RESETIFY(id) TS_RST_##id
#define RESETIFY(id) _RESETIFY(id)

enum tsm_rst_ids {
#define RESET(id, ...) RESETIFY(id),
	RESET_LIST
#undef RESET
	TS_RST_NONE,
};

struct ts_rst_params {
	u32 id;
	u32 rgu;
	u32 off;
	u32 bit_idx;
};

static const struct ts_rst_params ts_resets[] = {
#define RESET(_id, _rgu, _off, _idx) \
	[RESETIFY(_id)] = { \
		.id = (_id), \
		.rgu = (_rgu), \
		.off = (_off), \
		.bit_idx = (_idx), \
	},
	RESET_LIST
#undef RESET
};

#undef RESET_LIST

struct tx5326_reset_controller {
	struct platform_device *pdev;

	struct reset_controller_dev rst;
	void __iomem *top_rgu_base;
};

#define to_tx5326_reset_controller(_rst) \
	container_of(_rst, struct tx5326_reset_controller, rst)

const struct ts_rst_params *ts_reset_search_by_id(u32 reset)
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

static int tx5326_reset_program_hw(struct reset_controller_dev *rcdev,
				   unsigned long idx, bool assert)
{
	struct tx5326_reset_controller *rc = to_tx5326_reset_controller(rcdev);
	unsigned long temp;
	u32 bit, index;
	const struct ts_rst_params *para = NULL;
	void __iomem *addr;

	//pr_info("--%s id %lu, flag %d--\n", __func__, idx, assert);
	para = ts_reset_search_by_id(idx);
	if (!para)
		return -ENOENT;

	addr = (para->rgu == TOP_RGU) ? rc->top_rgu_base : 0;
	addr += para->off;

	temp = readl(addr);

	//pr_info("--reg %p, off 0x%x, bit %d--\n", addr, para->off, para->bit_idx);
	//pr_info("--ori val 0x%lx--\n", temp);

	bit = para->bit_idx;
	index = 0;
	while (bit) {
		if (bit & 0x1) {
			if (assert)
				set_bit(index, &temp);
			else
				clear_bit(index, &temp);
		}
		index++;
		bit >>= 1;
	}

	//pr_info("--new val 0x%lx--\n", temp);
	writel(temp, addr);
	return 0;
}

static int tx5326_reset_assert(struct reset_controller_dev *rcdev,
			       unsigned long idx)
{
	//pr_info("%s(rst=%p) (id=%lu)\n", __func__, rcdev, idx);
	return tx5326_reset_program_hw(rcdev, idx, true);
}

static int tx5326_reset_deassert(struct reset_controller_dev *rcdev,
				 unsigned long idx)
{
	//pr_info("%s(rst=%p) (id=%lu)\n", __func__, rcdev, idx);
	return tx5326_reset_program_hw(rcdev, idx, false);
}

static int tx5326_reset_dev(struct reset_controller_dev *rcdev,
			    unsigned long idx)
{
	int err;

	//pr_info("%s(rst=%p) (id=%lu)\n", __func__, rcdev, idx);
	err = tx5326_reset_assert(rcdev, idx);
	if (err)
		return err;

	return tx5326_reset_deassert(rcdev, idx);
}

static struct reset_control_ops tx5326_reset_ops = {
	.reset    = tx5326_reset_dev,
	.assert   = tx5326_reset_assert,
	.deassert = tx5326_reset_deassert,
};

static int tx5326_reset_probe(struct platform_device *pdev)
{
	struct tx5326_reset_controller *rc;
	struct device *dev = &pdev->dev;
	struct resource *mem;

	rc = devm_kzalloc(dev, sizeof(*rc), GFP_KERNEL);
	if (!rc)
		return -ENOMEM;

	mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	//pr_info("--mem0 start 0x%llx--\n", mem->start);
	rc->top_rgu_base = devm_ioremap_resource(&pdev->dev, mem);
	if (IS_ERR(rc->top_rgu_base))
		return PTR_ERR(rc->top_rgu_base);

	rc->rst.owner = THIS_MODULE;
	rc->rst.ops = &tx5326_reset_ops;
	rc->rst.of_node = pdev->dev.of_node;
	rc->rst.nr_resets = TS_RST_MAX;
	rc->rst.of_reset_n_cells = 1;

	rc->pdev = pdev;
	platform_set_drvdata(pdev, rc);

	return reset_controller_register(&rc->rst);
}

static const struct of_device_id tx5326_reset_match[] = {
	{ .compatible = "ts,tx5326-reset", },
	{},
};
MODULE_DEVICE_TABLE(of, tx5326_reset_match);

#ifdef CONFIG_PM_SLEEP
struct ts_reset_saved {
	unsigned int offset;
	unsigned int value;
};

static struct ts_reset_saved tx5326_resets_saved[] = {
	{ .offset = CPU_RST_CFG, .value = 0x0 },
	{ .offset = TOP_RST_CFG, .value = 0x0 },
	{ .offset = PERI_RST_CFG0, .value = 0x0 },
	{ .offset = PERI_RST_CFG1, .value = 0x0 },
	{ .offset = OSPI_RST_CFG, .value = 0x0 },
	{ .offset = SPI_RST_CFG, .value = 0x0 },
	{ .offset = TMR_RST_CFG, .value = 0x0 },
	{ .offset = PDM_RST_CFG, .value = 0x0 },
	{ .offset = I2C_RST_CFG, .value = 0x0 },
	{ .offset = UART_RST_CFG, .value = 0x0 },
	{ .offset = I2S_RST_CFG, .value = 0x0 },
	{ .offset = GMAC_RST_CFG, .value = 0x0 },
	{ .offset = CRYPTO_RST_CFG, .value = 0x0 },
	{ .offset = UMCTL_RST_CFG, .value = 0x0 },
	{ .offset = RNE_RST_CFG, .value = 0x0 },
	{ .offset = VI_RST_CFG, .value = 0x0 },
	{ .offset = VPE_RST_CFG, .value = 0x0 }
};

static void tx5326_reset_dump(void __iomem *base,
				struct ts_reset_saved *rst_saved,
				unsigned int num_regs)
{
	return;
	for (; num_regs > 0; --num_regs, ++rst_saved)
		pr_info("[%p] 0x%08x\n", base + rst_saved->offset, rst_saved->value);
}

static void tx5326_reset_save(void __iomem *base,
				struct ts_reset_saved *rst_saved,
				unsigned int num_regs)
{
	for (; num_regs > 0; --num_regs, ++rst_saved)
		rst_saved->value = readl(base + rst_saved->offset);
}

static void tx5326_reset_restore(void __iomem *base,
				struct ts_reset_saved *rst_saved,
				unsigned int num_regs)
{
	for (; num_regs > 0; --num_regs, ++rst_saved)
		writel(rst_saved->value, base + rst_saved->offset);
}

static int tx5326_reset_suspend_late(struct device *dev)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	struct tx5326_reset_controller *rc = platform_get_drvdata(pdev);

	void *top_base = rc->top_rgu_base;
	struct ts_reset_saved *rst_saved = tx5326_resets_saved;
	unsigned int reg_nums = ARRAY_SIZE(tx5326_resets_saved);

	//pr_info("[%s] enter\n", __func__);
	tx5326_reset_save(top_base, rst_saved, reg_nums);
	tx5326_reset_dump(top_base, rst_saved, reg_nums);
	///pr_info("[%s] exit\n", __func__);
	return 0;
}

static int tx5326_reset_resume_early(struct device *dev)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	struct tx5326_reset_controller *rc = platform_get_drvdata(pdev);

	void *top_base = rc->top_rgu_base;
	struct ts_reset_saved *rst_saved = tx5326_resets_saved;
	unsigned int reg_nums = ARRAY_SIZE(tx5326_resets_saved);

	//pr_info("[%s] enter\n", __func__);
	tx5326_reset_restore(top_base, rst_saved, reg_nums);
	tx5326_reset_dump(top_base, rst_saved, reg_nums);
	//pr_info("[%s] exit\n", __func__);
	return 0;
}

static const struct dev_pm_ops tx5326_reset_pm_ops = {
	SET_LATE_SYSTEM_SLEEP_PM_OPS(tx5326_reset_suspend_late, tx5326_reset_resume_early)
};
#endif /* CONFIG_PM_SLEEP */

static struct platform_driver tx5326_reset_driver = {
	.probe = tx5326_reset_probe,
	.driver = {
		.name = "tx5326-reset",
#ifdef CONFIG_PM_SLEEP
		.pm = &tx5326_reset_pm_ops,
#endif
		.of_match_table = tx5326_reset_match,
	},
};

static int __init tx5326_reset_init(void)
{
	return platform_driver_register(&tx5326_reset_driver);
}
arch_initcall(tx5326_reset_init);

MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:tx5326-reset");
MODULE_DESCRIPTION("TS tx5326 Reset Driver");
