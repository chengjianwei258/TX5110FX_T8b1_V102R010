// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2014 - 2019 Xilinx, Inc.
 * Michal Simek <michal.simek@xilinx.com>
 */

#include <common.h>
#include <env.h>
#include <log.h>
#include <asm/sections.h>
#include <asm/io.h>
#include <asm/arch/hardware.h>
#include <dm/uclass.h>
#include <i2c.h>
#include <linux/sizes.h>
#include "board.h"
#include <phy.h>
#include <env_internal.h>
#include <tx51xx.h>
#include <dma-uclass.h>
#include <linux/io.h>
#include <fuse.h>
#include <asm/gpio.h>
#include <linux/delay.h>

#ifdef CONFIG_PHY_RMII1
#define MAC_RMII1 1
#else
#define MAC_RMII1 0
#endif

//gmac_base:0xf24a0000
//gpioa/b:0xf2448000-0xf244c000
#define CRGU_BASE				0xF1004000UL
#define IOMUX_BASE				0xF0000000UL
#define IOMUX_PUR				0x10
#define IOMUX_DOWN				0x14
#define IOMUX_FUNC				0x2c
#define GMAC_CFG0				0x0b0
#define GMAC_CFG1				0x0b4
#define GMAC_CFG2				0x0b8
#define GMAC_CFG3				0x0bc

#define GMAC_MAC_SPEED_UPD		BIT(15)
#define GMAC_TX_CLK_OE			BIT(14)
#define GMAC_EPHY_REF_CLK_EN	BIT(8)
#define GMAC_PTP_REF_CLK_EN		BIT(7)
#define GMAC_GMII_TX_CLK_EN		BIT(6)
#define GMAC_RMII_TX_CLK_EN		BIT(5)
#define GMAC_RMII_CLK_EN		BIT(4)
#define GMAC_MII_TXCLK_EN		BIT(3)
#define GMAC_MII_RXCLK_EN		BIT(2)
#define GMAC_WE_GMAC_CLK		BIT(0)

#define GMAC_SPEED_10M			0x0
#define GMAC_SPEED_100M			0x1
#define GMAC_SPEED_1G			0x2

#define SYS_BASE				0xF2440000UL

#define GMAC_MII				0x0
#define GMAC_RMII				0x1
#define GMAC_GMII				0x2
#define GMAC_RGMII				0x3
#define GMAC_CFG				0x4

typedef union
{
	struct
	{
		unsigned int reserved0	:					1;//[0:0]
		unsigned int gmac_ref_clk_sel:				1;//[1:1]
		unsigned int rmii_clk_from_ephy_pad_en:		1;//[2:2]
		unsigned int rmii_clk_from_pll_en:			1;//[3:3]
		unsigned int ptp_ref_clk_en:				1;//[4:4]
		unsigned int reserved1:						2;//[5:6]
		unsigned int ref_rmii_txrx_clk_en:			1;//[7:7]
		unsigned int ref_rmii_txrx_clk_div_num:		5;//[8:12]
		unsigned int ref_rmii_txrx_clk_div_sync:	1;//[13:13]
		unsigned int reserved2:						6;//[14:19]
		unsigned int gmac_ref_clki_dly:				4;//[20:23]
		unsigned int reserved3:						8;//[24:31]
	};
	unsigned int u32;
} GMAC_CFG1_U;

typedef union
{
	struct
	{
		unsigned int ephy_ref_clk_en	:			1;//[0:0]
		unsigned int reserved0:						3;//[1:3]
		unsigned int pll0_d4_ephy_ref_clk_div_num:	8;//[4:11]
		unsigned int pll0_d4_ephy_ref_clk_div_sync:	1;//[12:12]
		unsigned int reserved1:						3;//[13:15]
		unsigned int gmac_ref_cl0_dly:				8;//[16:23]
		unsigned int reserved2:						8;//[24:31]
	};
	unsigned int u32;
} GMAC_CFG2_U;

typedef union
{
	struct
	{
		unsigned int pll0_d4_gmac_tx_clk_en	:		1;//[0:0]
		unsigned int reserved0:						3;//[1:3]
		unsigned int pll0_d4_gmac_tx_clk_div_num:	8;//[4:11]
		unsigned int pll0_d4_gmac_tx_clk_div_sync:	1;//[12:12]
		unsigned int reserved1:						19;//[13:31]
	};
	unsigned int u32;
} GMAC_CFG3_U;

void cpu_secondary_init_r(void)
{
	pr_debug("%s: bypass\n", __func__);
	//return;
}

int board_early_init_f(void)
{
	return 0;
}

static int multi_boot(void)
{
	pr_debug("Multiboot bypass\n");
	return 0;
}

#ifdef CONFIG_TS_AUTO_BURN_BOOTCFG_FUSE
#define TS_BOOTCFG_FUSE_BANK	1
#define TS_BOOTCFG_FUSE_WORD	3
#define TS_BOOTCFG_FUSE_VAL	0x13

static void ts_bootcfg_fuse_auto_burn(void)
{
	u32 cur = 0;
	int ret;

	ret = fuse_read(TS_BOOTCFG_FUSE_BANK, TS_BOOTCFG_FUSE_WORD, &cur);
	if (ret) {
		printf("bootcfg-fuse: read bank%d word%d failed (ret=%d), skip\n",
		       TS_BOOTCFG_FUSE_BANK, TS_BOOTCFG_FUSE_WORD, ret);
		return;
	}
	printf("bootcfg-fuse: bank%d word%d current = 0x%08x\n",
	       TS_BOOTCFG_FUSE_BANK, TS_BOOTCFG_FUSE_WORD, cur);

	if ((cur & TS_BOOTCFG_FUSE_VAL) == TS_BOOTCFG_FUSE_VAL) {
		printf("bootcfg-fuse: bits 0x%x already set, skip\n",
		       TS_BOOTCFG_FUSE_VAL);
		return;
	}

	ret = fuse_prog(TS_BOOTCFG_FUSE_BANK, TS_BOOTCFG_FUSE_WORD,
			cur | TS_BOOTCFG_FUSE_VAL);
	if (ret) {
		printf("bootcfg-fuse: program 0x%08x failed (ret=%d)\n",
		       cur | TS_BOOTCFG_FUSE_VAL, ret);
		return;
	}
	printf("bootcfg-fuse: programmed 0x%08x -> 0x%08x, takes effect after reset\n",
	       cur, cur | TS_BOOTCFG_FUSE_VAL);
}
#endif

int board_init(void)
{
#if (CONFIG_TS_SKE)
	int ret = 0;
	struct udevice *dev;
#endif

	pr_debug("EL Level:\tEL%d\n", 0); //current_el()

	multi_boot();
	
#ifdef CONFIG_TS_AUTO_BURN_BOOTCFG_FUSE
	ts_bootcfg_fuse_auto_burn();
#endif

#if CONFIG_TS_SKE
	ret = uclass_get_device_by_driver(UCLASS_MISC,
					  DM_GET_DRIVER(ts_ske),
					  &dev);
	if (ret)
		pr_err("%s get ts ske err %d\n", __func__, ret);
#endif

	return 0;
}

#if CONFIG_IS_ENABLED(GPIO_HOG)
/*
 * TF_PWR_EN (GPIOA6, active low) drives the gate of the SD card 3V3 PMOS
 * switch Q3.  Power-cycle the rail on every boot so a warm reset or a
 * brownout cannot leave the card stuck.
 */
#define TF_PWR_OFF_MS		1000	/* power-off hold time */
#define TF_PWR_ON_MS		100	/* power-on settle time */
#define TF_PWR_PARK_MS		10	/* SDIO1 park settle time */

/*
 * Park SDIO1 signals (PE0..PE5) as GPIO outputs driven low before cutting
 * VDD_3V3_SD, so the card cannot be back-fed through its ESD diodes while
 * the rail is off.  hog nodes are looked up by DT node name because their
 * device name only becomes line-name once probed.
 */
static void tf_pwr_park_sdio1(void)
{
	static const char * const hogs[] = {
		"sdio1-park0-hog",
		"sdio1-park1-hog",
		"sdio1-park2-hog",
		"sdio1-park3-hog",
		"sdio1-park4-hog",
		"sdio1-park5-hog",
	};
	struct udevice *dev;
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(hogs); i++) {
		ret = uclass_get_device_by_name(UCLASS_NOP, hogs[i], &dev);
		if (ret)
			printf("tf-pwr-en: probe %s failed: %d\n", hogs[i], ret);
	}

	mdelay(TF_PWR_PARK_MS);
}

int power_init_board(void)
{
	struct gpio_desc *desc = NULL;
	int ret;

	tf_pwr_park_sdio1();

	ret = gpio_hog_lookup_name("tf-pwr-en", &desc);
	if (ret || !desc) {
		printf("tf-pwr-en: hog not found, skip power cycle\n");
		return 0;
	}

	printf("tf-pwr-en: power off, hold %d ms\n", TF_PWR_OFF_MS);
	/* GPIO_ACTIVE_LOW: logical 0 drives the gate high and cuts the rail */
	ret = dm_gpio_set_value(desc, 0);
	if (ret)
		printf("tf-pwr-en: power off failed: %d\n", ret);

	mdelay(TF_PWR_OFF_MS);

	printf("tf-pwr-en: power on, wait %d ms\n", TF_PWR_ON_MS);
	/* logical 1 drives the gate low and enables the rail */
	ret = dm_gpio_set_value(desc, 1);
	if (ret)
		printf("tf-pwr-en: power on failed: %d\n", ret);

	mdelay(TF_PWR_ON_MS);

	printf("tf-pwr-en: power cycle done\n");

	return 0;
}
#endif

int board_early_init_r(void)
{
	printf("%s bypass\n", __func__);
	return 0;
}

#if !defined(CONFIG_SYS_SDRAM_BASE) && !defined(CONFIG_SYS_SDRAM_SIZE)
int dram_init_banksize(void)
{
	int ret;

	ret = fdtdec_setup_memory_banksize();
	if (ret)
		return ret;

	mem_map_fill();

	return 0;
}
int dram_init(void)
{
	if (fdtdec_setup_mem_size_base() != 0)
		return -EINVAL;

	return 0;
}
#else
int dram_init_banksize(void)
{
#if defined(CONFIG_NR_DRAM_BANKS)
	gd->bd->bi_dram[0].start = CONFIG_SYS_SDRAM_BASE;
	gd->bd->bi_dram[0].size = get_effective_memsize();
#endif

	mem_map_fill();

	return 0;
}

int dram_init(void)
{
	gd->ram_size = get_ram_size((void *)CONFIG_SYS_SDRAM_BASE,
				    CONFIG_SYS_SDRAM_SIZE);

	return 0;
}
#endif

void reset_cpu(ulong addr)
{
}

int checkboard(void)
{
	puts("Board: Tsingmicro board\n");
	return 0;
}


int dev_eth_txclk_set_rate(int devid, u32 phyid, u32 rate)
{
	GMAC_CFG1_U cfg1;
	GMAC_CFG3_U cfg3;

	if (devid > 0)
		return -1;

	cfg1.u32 = readl(CRGU_BASE + GMAC_CFG1);
	cfg3.u32 = readl(CRGU_BASE + GMAC_CFG3);

	switch (rate) {
	case 125000000:
		break;
	case 25000000:
#ifdef 	MAC_RMII1
		cfg3.pll0_d4_gmac_tx_clk_div_num = 0x13;
		cfg3.pll0_d4_gmac_tx_clk_div_sync =	1;
#else
		cfg1.ref_rmii_txrx_clk_div_num = 0x1;
		cfg1.ref_rmii_txrx_clk_div_sync = 0x1;
#endif
		break;
	case 2500000:
#ifdef 	MAC_RMII1
		cfg3.pll0_d4_gmac_tx_clk_div_num = 0xc7;
		cfg3.pll0_d4_gmac_tx_clk_div_sync =	1;
#else
		cfg1.ref_rmii_txrx_clk_div_num = 0x13;
		cfg1.ref_rmii_txrx_clk_div_sync = 0x1;
#endif
		break;
	default:
		return -EINVAL;
	}
#ifdef 	MAC_RMII1
	writel(cfg3.u32, CRGU_BASE + GMAC_CFG3);
#else
	writel(cfg1.u32, CRGU_BASE + GMAC_CFG1);
#endif
	return 0;
}


int dev_eth_interface_init(int devid,
			     phy_interface_t interface_type)
{
	u32 val;

	if (devid > 0)
		return -1;

	switch (interface_type) {
	case PHY_INTERFACE_MODE_RMII:
		debug("%s: PHY_INTERFACE_MODE_RMII\n", __func__);
		break;
	default:
		debug("%s: Do not manage %d interface\n",
		      __func__, interface_type);
		/* Do not manage others interfaces */
		return -EINVAL;
	}

	//enable gmac axi && ahb clk
	writel(BIT(1) | BIT(0), CRGU_BASE + GMAC_CFG0);
	//mac_rxdv pull down
	val = readl(IOMUX_BASE + IOMUX_PUR);
	val &= ~(0x1 << 5);
	writel(val, IOMUX_BASE + IOMUX_PUR);
	val = readl(IOMUX_BASE + IOMUX_DOWN);
	val |= (0x1 << 5);
	writel(val, IOMUX_BASE + IOMUX_DOWN);
	return 0;
}

int dev_eth_start_clks_ts(int devid,
			     phy_interface_t interface_type)
{
	GMAC_CFG1_U cfg1;
	GMAC_CFG2_U cfg2;
	GMAC_CFG3_U cfg3;

	if (devid > 0)
		return -1;

	cfg1.u32 = readl(CRGU_BASE + GMAC_CFG1);
	cfg2.u32 = readl(CRGU_BASE + GMAC_CFG2);
	cfg3.u32 = readl(CRGU_BASE + GMAC_CFG3);

	switch (interface_type) {
	case PHY_INTERFACE_MODE_RMII:
#ifdef 	MAC_RMII1
		cfg1.ref_rmii_txrx_clk_en =  0;
		cfg1.ptp_ref_clk_en = 1;
		cfg1.rmii_clk_from_pll_en = 1;
		cfg1.rmii_clk_from_ephy_pad_en = 0;
		cfg1.gmac_ref_clk_sel = 0;

		cfg2.ephy_ref_clk_en = 1;
		cfg2.pll0_d4_ephy_ref_clk_div_num = 0x9;
		cfg2.pll0_d4_ephy_ref_clk_div_sync = 1;
		cfg3.pll0_d4_gmac_tx_clk_en = 1;
#else
		cfg1.ref_rmii_txrx_clk_en =  1;
		cfg1.ptp_ref_clk_en = 1;
		cfg1.rmii_clk_from_pll_en = 0;
		cfg1.rmii_clk_from_ephy_pad_en = 1;
		cfg1.gmac_ref_clk_sel = 1;

		cfg2.ephy_ref_clk_en= 0;
		cfg3.pll0_d4_gmac_tx_clk_en = 0;
#endif
		break;
	default:
		debug("%s: Do not manage %d interface\n",
		      __func__, interface_type);
		/* Do not manage others interfaces */
		return -EINVAL;
	}

	writel(cfg1.u32, CRGU_BASE + GMAC_CFG1);
	writel(cfg2.u32, CRGU_BASE + GMAC_CFG2);
	writel(cfg3.u32, CRGU_BASE + GMAC_CFG3);

	return 0;
}

void dev_eth_stop_clks_ts(int devid,
			     phy_interface_t interface_type)
{
	if (devid > 0)
		return;
//	writel(0, CRGU_BASE + GMAC_MAC_CLK);
//	return;
}

enum boot_sel ts_get_boot_sel(void)
{
	return (uint8_t)(readl(SMU_CHIP_STATUS) & BOOT_MODE_MASK);
}

int boot_select_is_emmc(void)
{
	uint32_t boot_sel = ts_get_boot_sel();

	switch (boot_sel) {

	case BOOT_SEL_QSPI_FLASH_18:
	case BOOT_SEL_QSPI_FLASH_33:
	case BOOT_SEL_QSPI_FLASH_1L_XIP:
	case BOOT_SEL_QSPI_FLASH_4L_XIP:
	case BOOT_SEL_QSPI_NAND_18:
	case BOOT_SEL_QSPI_NAND_33:
	break;

	case BOOT_SEL_EMMC:
		return 1;
	break;

	case BOOT_SEL_UART:
	break;
	}

	//return 0;
	return 2; //alwys init mmc
}


int boot_select_is_ospi(void)
{
	uint32_t boot_sel = ts_get_boot_sel();

	switch (boot_sel) {

	case BOOT_SEL_QSPI_FLASH_18:
	case BOOT_SEL_QSPI_FLASH_33:
	case BOOT_SEL_QSPI_FLASH_1L_XIP:
	case BOOT_SEL_QSPI_FLASH_4L_XIP:
	case BOOT_SEL_QSPI_NAND_18:
	case BOOT_SEL_QSPI_NAND_33:
		return 1;
	break;

	case BOOT_SEL_EMMC:
	break;

	case BOOT_SEL_UART:
	break;
	}

	return 0;
}


enum env_location env_get_location(enum env_operation op, int prio)
{
	uint32_t boot_sel = ts_get_boot_sel();

	if (prio)
		return ENVL_UNKNOWN;

	switch (boot_sel) {

	case BOOT_SEL_QSPI_FLASH_18:
	case BOOT_SEL_QSPI_FLASH_33:
	case BOOT_SEL_QSPI_FLASH_1L_XIP:
	case BOOT_SEL_QSPI_FLASH_4L_XIP:
	if (CONFIG_IS_ENABLED(ENV_IS_IN_SPI_FLASH))
		return ENVL_SPI_FLASH;
	else
		return ENVL_NOWHERE;
	break;

	case BOOT_SEL_QSPI_NAND_18:
	case BOOT_SEL_QSPI_NAND_33:
	if (CONFIG_IS_ENABLED(ENV_IS_IN_UBI))
		return ENVL_UBI;
	else
		return ENVL_NAND;
		//return ENVL_NOWHERE; //todo...
	break;

	case BOOT_SEL_EMMC:
	if (CONFIG_IS_ENABLED(ENV_IS_IN_MMC))
		return ENVL_MMC;
	else if (CONFIG_IS_ENABLED(ENV_IS_IN_EXT4))
		return ENVL_EXT4;
	else
		return ENVL_NOWHERE;

	break;

	case BOOT_SEL_UART:
	default:
		return ENVL_NOWHERE;
	break;
	}

	return ENVL_NOWHERE;
}

#if 0
int mmc_get_env_dev(void)
{
	uint32_t boot_sel = ts_get_boot_sel();

	switch (boot_sel) {
	case BOOT_SEL_EMMC:
		return 0;
	break;

	case BOOT_SEL_QSPI_FLASH_18:
	case BOOT_SEL_QSPI_FLASH_33:
	case BOOT_SEL_QSPI_FLASH_1L_XIP:
	case BOOT_SEL_QSPI_FLASH_4L_XIP:
	case BOOT_SEL_QSPI_NAND_18:
	case BOOT_SEL_QSPI_NAND_33:
	case BOOT_SEL_UART:
	default:
		return CONFIG_SYS_MMC_ENV_DEV;
	break;
	}

	return CONFIG_SYS_MMC_ENV_DEV;
}
#endif
