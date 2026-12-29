/***************************************************************************
 *                      COPYRIGHT NOTICE
 *               Copyright 2023 Tsingmicro, Inc.
 *                     All rights reserved.
 ***************************************************************************/

#include <linux/ioport.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/regmap.h>
#include <linux/suspend.h>
#include <asm/cacheflush.h>
#include <asm/tlbflush.h>
#include <asm/suspend.h>

#include "pm.h"

struct ts_pm g_tspm;


static int ts_suspend_sleep(unsigned long arg)
{
	flush_cache_all();

	/* real suspend */
	ts_suspend_hw(__pa_symbol(ts_resume),
		g_tspm.g_pm_ldr_pc | ARM_THUMB_FLAG, g_tspm.g_pm_ldr_sp);

	pr_err("%s: wakeup or not suspend\n", __func__);
	return 1;
}

static int ts_suspend_enter(suspend_state_t state)
{
	//pr_info("enter %s %d\n", __func__, __LINE__);
	local_fiq_disable();

	cpu_suspend(0, ts_suspend_sleep);

	//pr_info("enter %s %d\n", __func__, __LINE__);
	local_fiq_enable();

	return 0;
}

static int ts_suspend_prepare(void)
{
	//pr_info("enter %s\n", __func__);

	/* write ddr retetion flag for loader */
	*(u32 *)(g_tspm.g_ddr_la + g_tspm.g_ddr_sz - 0x4) = DDR_RETETION_FLG;
	*(u32 *)(g_tspm.g_ddr_la + g_tspm.g_ddr_sz - 0x8) = __pa_symbol(ts_resume);
	*(u32 *)(g_tspm.g_ddr_la + g_tspm.g_ddr_sz - 0xc) = g_tspm.g_pm_sleep_pin;
	return 0;
}

static void ts_suspend_finish(void)
{
	//pr_info("enter %s\n", __func__);
}


static const struct platform_suspend_ops ts_suspend_ops = {
	.enter   = ts_suspend_enter,
	.valid   = suspend_valid_only_mem,
	.prepare = ts_suspend_prepare,
	.finish  = ts_suspend_finish,
};

static const struct of_device_id pm_device_ids[] __initconst = {
	{
		.compatible = "ts,pm-v7",
	},
	{ /* sentinel */ },
};

int __init ts_suspend_init(void)
{
	struct device_node *np, *mem_node;
	int ret;
	struct resource res;

	np = of_find_matching_node(NULL, pm_device_ids);
	if (!np) {
		ret = -1; goto ERR;
	}
	ret = of_property_read_u32(np, "suspend-pc", &g_tspm.g_pm_ldr_pc);
	if (ret) {
		ret = -2; goto ERR;
	}
	ret = of_property_read_u32(np, "suspend-sp", &g_tspm.g_pm_ldr_sp);
	if (ret) {
		ret = -3; goto ERR;
	}
	ret = of_property_read_u32(np, "sleep-gpio", &g_tspm.g_pm_sleep_pin);
	if (ret) {
		ret = -4; goto ERR;
	}

	mem_node = of_parse_phandle(np, "memory-region", 0);
	if (!mem_node) {
		ret = -5; goto ERR;
	}
	ret = of_address_to_resource(mem_node, 0, &res);
	if (ret) {
		ret = -6; goto ERR;
	}
	g_tspm.g_ddr_la = ioremap(res.start, resource_size(&res));
	if (!g_tspm.g_ddr_la) {
		ret = -7; goto ERR;
	}
	g_tspm.g_ddr_pa = res.start;
	g_tspm.g_ddr_sz = resource_size(&res);

	pr_err("%s suspend-pc_%x sp_%x, sleep-pin %u. ddr pa_%x la_%p sz_%x\n", __func__, 
		g_tspm.g_pm_ldr_pc, g_tspm.g_pm_ldr_sp, g_tspm.g_pm_sleep_pin,
		g_tspm.g_ddr_pa, g_tspm.g_ddr_la, g_tspm.g_ddr_sz);

	suspend_set_ops(&ts_suspend_ops);

	return 0;
ERR:
	pr_err("%s %d err %d\n", __func__, __LINE__, ret);
	return ret;
}

subsys_initcall(ts_suspend_init);


