// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2022-2022 Tsingmicro, Inc.
 */

// #define DEBUG
#include <errno.h>
#include <stdio.h>
#include <common.h>
#include <dm.h>
#include <clk.h>
#include <log.h>
#include <dm/pinctrl.h>
#include <dm/of_access.h>
#include <dm/ofnode.h>
#include <dm/devres.h>
#include <linux/bitops.h>
#include <asm/io.h>
#include <dt-bindings/pinctrl/pinctrl-ts-tx5110.h>

/*gpio 2-mA driver select*/
#define SCD_GPIO_R2R_REG		    0x00
/*gpio 4-mA driver select*/
#define SCD_GPIO_R4R_REG		    0x04
// /*gpio open drain select*/
// #define SCD_GPIO_ODR_REG		0x0c
/*gpio pull up select*/
#define SCD_GPIO_PUR_REG		    0x10
/*gpio pull down select*/
#define SCD_GPIO_PDR_REG		    0x14
#define SCD_GPIO_PCTL_REG			0x2c		/*gpio port control*/
#define SCD_GPIO_MSC_REG            0x48

#define PAD_GROUP_A		0x0
#define PAD_GROUP_B		0x100
#define PAD_GROUP_C		0x200
#define PAD_GROUP_D		0x300
#define PAD_GROUP_E		0x400

struct pinctrl_pin_desc {
	unsigned number;
	const char *name;
	void *drv_data;
};

struct ts_pctrl_group {
	const char *name;
	unsigned int *pins;
	unsigned int npins;
	unsigned int mux_val;
};

struct ts_pinmux_function {
	const char *name;
	const char **groups;
	unsigned int ngroups;
};

struct pinctrl_desc {
	const char *name;
	const struct pinctrl_pin_desc *pins;
	unsigned int npins;
	const struct pinctrl_ops *pctlops;
	const struct pinmux_ops *pmxops;
	const struct pinconf_ops *confops;
	struct module *owner;
#ifdef CONFIG_GENERIC_PINCONF
	unsigned int num_custom_params;
	const struct pinconf_generic_params *custom_params;
	const struct pin_config_item *custom_conf_items;
#endif
};

struct ts_pinctrl {
	void __iomem *reg_base;
	struct ts_pctrl_group *groups;
	unsigned int ngroups;
	struct ts_pinmux_function *funcs;
	unsigned int nfuncs;
	struct pinctrl_desc desc;
};

static const char * const ts_tx5110_pins[] = {
	"SCL",
	"SDA",
	"TX",
	"RX",
	"W1",
	"GPIO0",
	"GPIO1",
	"GPIO2",
	"GPIO3",
};

static const char * const ts_tx5110_pins_muxing[] = {
	"I2C SCL",
	"I2C SDA",
	"Uart TX",
	"Uart RX",
	"1-wire gpio",
	"gpio",
	"gpio",
	"gpio",
	"gpio",
};

static const struct pinconf_param ts_tx5110_conf_params[] = {
    { "voltage-1v8", PIN_CONFIG_VALTAGE, 1},
	{ "bias-disable", PIN_CONFIG_BIAS_DISABLE, 0 },
	{ "bias-high-impedance", PIN_CONFIG_BIAS_HIGH_IMPEDANCE, 0 },
	{ "bias-bus-hold", PIN_CONFIG_BIAS_BUS_HOLD, 0 },
	{ "bias-pull-up", PIN_CONFIG_BIAS_PULL_UP, 1 },
	{ "bias-pull-down", PIN_CONFIG_BIAS_PULL_DOWN, 1 },
	{ "bias-pull-pin-default", PIN_CONFIG_BIAS_PULL_PIN_DEFAULT, 1 },
	{ "drive-open-drain", PIN_CONFIG_DRIVE_OPEN_DRAIN, 0 },
	{ "drive-open-source", PIN_CONFIG_DRIVE_OPEN_SOURCE, 0 },
	{ "drive-strength", PIN_CONFIG_DRIVE_STRENGTH, 0 },
	{ "input-enable", PIN_CONFIG_INPUT_ENABLE, 1 },
	{ "input-disable", PIN_CONFIG_INPUT_ENABLE, 0 },
};
#if 0
static u32 ts_tx5110_pinctrl_get_pinconf(const void *blob, int node)
{
	const struct pinconf_param *params;
	u32 param, arg, conf = 0;
	u32 i;

	for (i = 0; i < ARRAY_SIZE(ts_tx5110_conf_params); i++) {
		params = &ts_tx5110_conf_params[i];
		if (!fdt_get_property(blob, node, params->property, NULL))
			continue;

		param = params->param;
		arg = params->default_value;
        printf("parm:%d property:%s default_value:%d \n", param, params->property, arg);
        switch (param) {
        case PIN_CONFIG_BIAS_DISABLE:
			break;
		default:
			printf("%s: Unsupported configuration parameter: %u\n",
			       __func__, param);
			break;
		}
	}

	return conf;
}
#endif 

/* bitfield used to save param and value of each pin/selector */
static unsigned int ts_tx5110_pins_param[ARRAY_SIZE(ts_tx5110_pins)];
static unsigned int ts_tx5110_pins_value[ARRAY_SIZE(ts_tx5110_pins)];

static int ts_tx5110_get_pins_count(struct udevice *dev)
{
	return ARRAY_SIZE(ts_tx5110_pins);
}

static const char *ts_tx5110_get_pin_name(struct udevice *dev, unsigned selector)
{
	return ts_tx5110_pins[selector];
}

static int ts_tx5110_get_pin_muxing(struct udevice *dev,
				  unsigned int selector,
				  char *buf, int size)
{
	const struct pinconf_param *p;
	int i;

	snprintf(buf, size, "%s", ts_tx5110_pins_muxing[selector]);

	if (ts_tx5110_pins_param[selector]) {
		for (i = 0, p = ts_tx5110_conf_params;
		     i < ARRAY_SIZE(ts_tx5110_conf_params);
		     i++, p++) {
			if ((ts_tx5110_pins_param[selector] & BIT(p->param)) &&
			    (!!(ts_tx5110_pins_value[selector] & BIT(p->param)) ==
			     p->default_value)) {
				strncat(buf, " ", size);
				strncat(buf, p->property, size);
			}
		}
	}
	strncat(buf, ".", size);

	return 0;
}

static int ts_tx5110_get_groups_count(struct udevice *dev)
{
	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	return pctrl->ngroups;
}

static const char *ts_tx5110_get_group_name(struct udevice *dev,
					  unsigned selector)
{
	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	debug(">>>get group[%d] %s\n", selector, pctrl->groups[selector].name);
	return pctrl->groups[selector].name;
}

static int ts_tx5110_get_functions_count(struct udevice *dev)
{
	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	return pctrl->nfuncs;
}

static const char *ts_tx5110_get_function_name(struct udevice *dev,
					     unsigned selector)
{
	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	//debug(">>>get function[%d] %s\n", selector, pctrl->funcs[selector].name);
	return pctrl->funcs[selector].name;
}

static int ts_tx5110_pinmux_set(struct udevice *dev, unsigned pin_selector,
			      unsigned func_selector)
{
	debug("ts_tx5110 pinmux: pin = %d (%s), function = %d (%s)\n",
	      pin_selector, ts_tx5110_get_pin_name(dev, pin_selector),
	      func_selector, ts_tx5110_get_function_name(dev, func_selector));

	ts_tx5110_pins_param[pin_selector] = 0;
	ts_tx5110_pins_value[pin_selector] = 0;

	return 0;
}

static void ts_tx5110_pin_to_offset(unsigned int pin,
	unsigned int *pad_offset, unsigned int *reg_offset) 
{
	switch (pin) {
	case PA0 ... PA7:
		*pad_offset = PAD_GROUP_A;
		*reg_offset = pin - PA0;
		break;
	case PB0 ... PB7:
		*pad_offset = PAD_GROUP_B;
		*reg_offset = pin - PB0;
		break;
	case PC0 ... PC7:
		*pad_offset = PAD_GROUP_C;
		*reg_offset = pin - PC0;
		break;
	case PD0 ... PD7:
		*pad_offset = PAD_GROUP_D;
		*reg_offset = pin - PD0;
		break;
	case PE0 ... PE5:
		*pad_offset = PAD_GROUP_E;
		*reg_offset = pin - PE0;
		break;
	default:
		printf("err: %s pin %d,failed\n", __func__, pin);
	}
    // printf("pinctrl pin:%d pad_offset:0x%x reg_offset:0x%x\n",pin, *pad_offset, *reg_offset);
}


//TODO:
static void ts_tx5110_gpio_func_sel(struct udevice *dev, unsigned pin, 
	unsigned func_selector)
{
	u32 pad_offset;
	u32 reg_offset;
	
    ts_tx5110_pin_to_offset(pin, &pad_offset, &reg_offset);

	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
    // printf("reg_base:%p pad_offset:%x reg_off:%x\n", (pctrl->reg_base), pad_offset, SCD_GPIO_PCTL_REG);
	void __iomem *addr = pctrl->reg_base + pad_offset + SCD_GPIO_PCTL_REG;
	u32 val;
	val = readl(addr);
	reg_offset *= 4;
	val &= ~(0xf << reg_offset);
	val |= (func_selector << reg_offset);
	writel(val, addr);
	// printf("pin%d, wr 0x%p, val 0x%x\n", pin, addr, val);
}

static int ts_tx5110_pinmux_group_set(struct udevice *dev,
				    unsigned group_selector,
				    unsigned func_selector)
{
	struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	const struct ts_pctrl_group *pgrp = &pctrl->groups[group_selector];
	const struct ts_pinmux_function *func = &pctrl->funcs[func_selector];

	debug("set_mux, function:%u, group:%u\n", func_selector,
		group_selector);
	debug("group name:%s, func name:%s ", pgrp->name, func->name);
	debug("mux_val:%x\n", pgrp->mux_val);

	for (u32 i = 0; i < pgrp->npins; i++) {
		ts_tx5110_gpio_func_sel(dev, pgrp->pins[i], pgrp->mux_val);
	}
	return 0;
}

/*
    table for electronic config
*/

static u8 elect2reg[4] = {
    0,1,2,3
};


static int ts_tx5110_pinconf_set(struct udevice *dev, unsigned pin_selector,
			       unsigned param, unsigned argument)
{
    u32 pad_offset;
    u32 reg_offset;
    u32 val, mode_offset;

    struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
	debug("ts_tx5110 pinconf: pin = %d (%s), param = %d, arg = %d\n",
	      pin_selector, ts_tx5110_get_pin_name(dev, pin_selector),
	      param, argument);

	ts_tx5110_pins_param[pin_selector] |= BIT(param);
	if (argument)
		ts_tx5110_pins_value[pin_selector] |= BIT(param);
	else
		ts_tx5110_pins_value[pin_selector] &= ~BIT(param);

    debug("parm:%d property:%d \n", param, argument);

    ts_tx5110_pin_to_offset(pin_selector, &pad_offset, &reg_offset);
    // printf("pinconfig reg_base:%p pad_offset:%x reg_off:%x\n", (pctrl->reg_base), pad_offset, SCD_GPIO_PCTL_REG);
    switch (param) {
		case PIN_CONFIG_BIAS_PULL_UP:
			mode_offset = SCD_GPIO_PUR_REG;
			/*in order to config pull-up, pull-down should be cleared first*/
			val = readl(pctrl->reg_base + SCD_GPIO_PDR_REG + pad_offset);
			val &= ~(1 << reg_offset);
			writel(val, pctrl->reg_base + SCD_GPIO_PDR_REG + pad_offset);

			val = readl(pctrl->reg_base + mode_offset + pad_offset);
			val |= (1 << reg_offset);
			writel(val, pctrl->reg_base + mode_offset + pad_offset);
			break;

		case PIN_CONFIG_BIAS_PULL_DOWN:
			mode_offset = SCD_GPIO_PDR_REG;
			 /*in order to config pull-down, pull-up should be cleared first*/
			val = readl(pctrl->reg_base + SCD_GPIO_PUR_REG + pad_offset);
			val &= ~(1 << reg_offset);
			writel(val, pctrl->reg_base + SCD_GPIO_PUR_REG + pad_offset);
			 
			val = readl(pctrl->reg_base + mode_offset + pad_offset);
			val |= (1 << reg_offset);
			writel(val, pctrl->reg_base + mode_offset + pad_offset);
			break;

		case PIN_CONFIG_DRIVE_STRENGTH:
            if(argument > 3) {
                printf("err: invalid drive stength input\n");
                return 0;
            }

			if(BIT(0) & elect2reg[argument]){
				mode_offset = SCD_GPIO_R2R_REG;
				val = readl(pctrl->reg_base + mode_offset + pad_offset);
				val |= (1 << reg_offset);
				writel(val, pctrl->reg_base + mode_offset + pad_offset);
			}
			else{
				mode_offset = SCD_GPIO_R2R_REG;
				val = readl(pctrl->reg_base + mode_offset + pad_offset);
				val &= ~(1 << reg_offset);
				writel(val, pctrl->reg_base + mode_offset + pad_offset);
			}

			if(BIT(1) & elect2reg[argument]){
				mode_offset = SCD_GPIO_R4R_REG;
				val = readl(pctrl->reg_base + mode_offset + pad_offset);
				val |= (1 << reg_offset);
				writel(val, pctrl->reg_base + mode_offset + pad_offset);
			}
			else{
				mode_offset = SCD_GPIO_R4R_REG;
				val = readl(pctrl->reg_base + mode_offset + pad_offset);
				val &= ~(1 << reg_offset);
				writel(val, pctrl->reg_base + mode_offset + pad_offset);
			}

			debug("set_drive_strength, reg_base:%p, mode_offset:%d, pad_offset:%d, pin:%d, val:%x\n",\
				pctrl->reg_base, mode_offset, pad_offset, pin_selector, val);
            break;

        case PIN_CONFIG_VALTAGE:
            //printf("hello PIN_CONFIG_VALTAGE\n");
			val = readl(pctrl->reg_base + SCD_GPIO_MSC_REG + pad_offset);
			val |= 0x1;
			val &= ~(0x2);
			writel(val, pctrl->reg_base + SCD_GPIO_MSC_REG + pad_offset);
            debug(" PIN_CONFIG_VALTAGE set :0x%p  valtage:%s \n", (pctrl->reg_base + SCD_GPIO_MSC_REG + pad_offset), "1V8" );
            break;

		default:
			dev_warn(dev,
				 "unsupported configuration parameter '%u'\n",
				 param);
            return -ENOTSUPP;
	}

	return 0;
}

static int ts_tx5110_pinconf_group_set(struct udevice *dev,
				     unsigned group_selector,
				     unsigned param, unsigned argument)
{
    int i, ret;

	debug("ts_tx5110 pinconf: group = %d (%s), param = %d, arg = %d\n",
	      group_selector, ts_tx5110_get_group_name(dev, group_selector),
	      param, argument);

    struct ts_pinctrl *pctrl = (struct ts_pinctrl *)dev_get_driver_data(dev);
    const struct ts_pctrl_group *pgrp = &pctrl->groups[group_selector];

	for (i = 0; i < pgrp->npins; i++) {
		ret = ts_tx5110_pinconf_set(dev, pgrp->pins[i],param, argument);
        // printf(" == group_set pin:%d  parm:%d arg:%d", pgrp->pins[i], param, argument);
		if (ret)
			return ret;
	}

	return 0;
}

const struct pinctrl_ops ts_tx5110_pinctrl_ops = {
	.get_pins_count = ts_tx5110_get_pins_count,
	.get_pin_name = ts_tx5110_get_pin_name,
	.get_pin_muxing = ts_tx5110_get_pin_muxing,
	.get_groups_count = ts_tx5110_get_groups_count,
	.get_group_name = ts_tx5110_get_group_name,
	.get_functions_count = ts_tx5110_get_functions_count,
	.get_function_name = ts_tx5110_get_function_name,
	.pinmux_set = ts_tx5110_pinmux_set,
	.pinmux_group_set = ts_tx5110_pinmux_group_set,
	.pinconf_num_params = ARRAY_SIZE(ts_tx5110_conf_params),
	.pinconf_params = ts_tx5110_conf_params,
	.pinconf_set = ts_tx5110_pinconf_set,
	.pinconf_group_set = ts_tx5110_pinconf_group_set,
	.set_state = pinctrl_generic_set_state,
};

static int of_property_count_elems_of_size(ofnode node,
				const char *propname, int elem_size)
{
	int len = 0;
	const void *tmp = ofnode_get_property(node, propname, &len);
	//debug("len %d\n", len);

	if (len % elem_size != 0) {
		pr_err("size of %s in node OF%d is not a multiple of %d\n",
		       propname, len, elem_size);
		return -EINVAL;
	}

	(void)tmp;
	return len / elem_size;
}

static int ts_pinctrl_parse_groups(struct udevice *dev,
				    ofnode node,
				    struct ts_pctrl_group *grp,
				    struct ts_pinctrl *pctrl, u32 index)
{
	int ret;

	/* Initialise group */
	ret = ofnode_read_u32(node, "mux,val", &grp->mux_val);
	if (ret) {
		debug("read mux,val error\n");
		return ret;
	}
	debug("mux_val: 0x%x\n", grp->mux_val);
	ret = of_property_count_elems_of_size(node, "ts,pins", sizeof(u32));
	if (ret < 0) {
		debug("failed to get the count of ts,pins in %pOF node\n", node.np);
		return ret;
	}
	grp->npins = ret;
	grp->pins = devm_kzalloc(dev, grp->npins * sizeof(unsigned int),
				 GFP_KERNEL);
	if (!grp->pins)
		return -ENOMEM;
	ret = ofnode_read_u32_array(node, "ts,pins", grp->pins, grp->npins);
	if (ret) {
		debug("read ts,pins error\n");
		return ret;
	}
	debug("npins: %u\n", grp->npins);

	for (int j = 0; j < grp->npins; j++) {
		debug("%u ", grp->pins[j]);
	}
	grp->name = ofnode_get_name(node);
	debug("\n");
	return 0;
}

static int ts_pinctrl_parse_functions(struct udevice *dev,
				       struct ts_pinctrl *pctrl,
				       ofnode node, u32 index)
{
	ofnode subnode;
	struct ts_pinmux_function *func;
	struct ts_pctrl_group *grp;
	int ret;
	static u32 grp_index = 0;

	func = &pctrl->funcs[index];

	/* Initialise function */
	func->name = ofnode_get_name(node);
	func->ngroups = ofnode_get_child_count(node);
	debug("\nfunc:%s, ngroups = %d\n", func->name, func->ngroups);
	debug("grp_index = %d\n", grp_index);
	if (func->ngroups <= 0)
		return 0;

	func->groups = devm_kzalloc(dev,
				    func->ngroups * sizeof(char *), GFP_KERNEL);
	if (!func->groups)
		return -ENOMEM;

	u32 i = 0;
	ofnode_for_each_subnode(subnode, node) {
		func->groups[i] = ofnode_get_name(subnode);
		debug("group[%d] name %s\n", i, func->groups[i]);
		grp = &pctrl->groups[grp_index++];
		ret = ts_pinctrl_parse_groups(dev, subnode, grp, pctrl, i++);
		if (ret) {
			debug("failed to parse groups\n");
			return ret;
		}
	}

	return 0;
}

static void ts_pinctrl_child_count(struct udevice *dev,
				struct ts_pinctrl *pctrl)
{
	ofnode subnode;
	ofnode_for_each_subnode(subnode, dev_ofnode(dev)) {
		pctrl->nfuncs++;
		pctrl->ngroups += ofnode_get_child_count(subnode);
	}
}

static int ts_pinctrl_parse_dt(struct udevice *dev,
				struct ts_pinctrl *pctrl)
{
	struct pinctrl_desc *ts_desc = &pctrl->desc;
	int ret;
	int i;

	ret = dev_read_u32(dev, "ts,npins", &ts_desc->npins);
	if (ret) {
		debug("read ts,npins error\n");
		return ret;
	}

	ts_pinctrl_child_count(dev, pctrl);

	debug("npins  : %u\n", ts_desc->npins);
	debug("nfuncs : %d\n", pctrl->nfuncs);
	debug("ngroups: %d\n", pctrl->ngroups);

	pctrl->funcs = devm_kzalloc(dev, pctrl->nfuncs *
				    sizeof(struct ts_pinmux_function),
				    GFP_KERNEL);
	if (!pctrl->funcs) {
		debug("failed to allocate memory for function list\n");
		return -ENOMEM;
	}

	pctrl->groups = devm_kzalloc(dev, pctrl->ngroups *
				     sizeof(struct ts_pctrl_group),
				     GFP_KERNEL);
	if (!pctrl->groups) {
		debug("failed allocate memory for pin group list\n");
		return -ENOMEM;
	}

	i = 0;
	ofnode subnode;
	ofnode_for_each_subnode(subnode, dev_ofnode(dev)) {
		ret = ts_pinctrl_parse_functions(dev, pctrl, subnode, i++);
		if (ret) {
			debug("failed to parse function\n");
			return ret;
		}
	}
	printf("ts_pinctrl_parse_dt done\n");
	return 0;
}

static int ts_pinctrl_register(struct udevice *dev,
				struct ts_pinctrl *pctrl)
{

	int ret = ts_pinctrl_parse_dt(dev, pctrl);
	if (ret)
		return ret;

#if 0
	struct pinctrl_desc *ts_desc = &pctrl->desc;
	struct pinctrl_pin_desc *pindesc, *pdesc;
	int pin, ret;

	pindesc = devm_kzalloc(&pdev->dev, sizeof(*pindesc) * ts_desc->npins,
				   GFP_KERNEL);
	if (!pindesc)
		return -ENOMEM;

	pdesc = pindesc;

	for (pin = 0; pin < ts_desc->npins; pin++) {
		pdesc->number = pin;
		pdesc->name =
			devm_kasprintf(&pdev->dev, GFP_KERNEL, "PIN%d", pin);
		pdesc++;
	}

	ts_desc->pins = pindesc;
	ts_desc->name = "ts_pinctrl";
	ts_desc->owner = THIS_MODULE;
	ts_desc->pctlops = &ts_pctrl_ops;
	ts_desc->pmxops = &ts_pinmux_ops;
	ts_desc->confops = &ts_pinconf_ops;

	pctrl->pctrl = devm_pinctrl_register(&pdev->dev, ts_desc, pctrl);
	if (IS_ERR(pctrl->pctrl)) {
		dev_err(&pdev->dev, "could not register pinctrl driver\n");
		return PTR_ERR(pctrl->pctrl);
	}
#endif
	return 0;
}

static bool ts_pinctrl_init_flag = false;
static int ts_pinctrl_probe(struct udevice *dev)
{
	int ret;
	struct ts_pinctrl *pctrl;
	fdt_addr_t addr;

	if (ts_pinctrl_init_flag) {
		return 0;
	}
    

	printf("pinctrl_probe\n");
	pctrl = devm_kzalloc(dev, sizeof(*pctrl), GFP_KERNEL);
	if (!pctrl)
		return -ENOMEM;

	addr = dev_read_addr(dev);
	if (addr == FDT_ADDR_T_NONE) {
		printf("%s get addr0 failed", __func__);
		return -EINVAL;
	}
	pctrl->reg_base = (void *)addr;
	if (IS_ERR(pctrl->reg_base))
		return PTR_ERR(pctrl->reg_base);

	debug("reg_base:%08x\n", (u32)addr);

	ret = ts_pinctrl_register(dev, pctrl);
	if (ret)
		return ret;

	dev->driver_data = (ulong)pctrl;

	dev_info(dev, "ts pinctrl initialized\n");
	ts_pinctrl_init_flag = true;

	return 0;
}

static const struct udevice_id ts_tx5110_pinctrl_match[] = {
	{ .compatible = "ts_tx5110,pinctrl" },
	{ /* sentinel */ }
};

U_BOOT_DRIVER(ts_tx5110_pinctrl) = {
	.name = "ts_tx5110_pinctrl",
	.id = UCLASS_PINCTRL,
	.of_match = ts_tx5110_pinctrl_match,
	.ops = &ts_tx5110_pinctrl_ops,
	.probe = ts_pinctrl_probe,
};
