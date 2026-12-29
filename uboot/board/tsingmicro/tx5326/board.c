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


#define CRGU_BASE				0xF038A000UL  /* clock generating unit */
#define GMAC_CFG0				0xbc
#define GMAC_CFG1				0xc0
#define GMAC_CFG2				0xc4
#define GMAC_CFG3				0xc8
#define TX5326_GMAC_RMII		0x4
#define TX5326_GMAC_RGMII		0x1
#define IOMUX_A_BASE			0xF0389000UL
#define IOMUX_B_BASE			0xF0389100UL
#define PHY_ID_YT8531           0x4f51e91b

typedef union
{
	struct
	{
		unsigned int gmac_rxclk_en:					1;//[0:0]
		unsigned int gmac_ref_clk_sel:				1;//[1:1]
		unsigned int rmii_clk_from_ephy_pad_en:		1;//[2:2]
		unsigned int rmii_clk_from_pll_en:			1;//[3:3]
		unsigned int ptp_ref_clk_en:				1;//[4:4]
		unsigned int reserved:						2;//[5:6]
		unsigned int ref_rmii_txrx_clk_en:			1;//[7:7]
		unsigned int ref_rmii_txrx_clk_div_num:		5;//[8:12]
		unsigned int ref_rmii_txrx_clk_div_sync:	1;//[13:13]
		unsigned int reserved0:						2;//[14:15]
		unsigned int gmac_rx_clk_dly:				4;//[16:19]
		unsigned int gmac_ref_clki_dly:				4;//[20:23]
		unsigned int reserved1:						8;//[24:31]
	};
	unsigned int u32;
} TX5326_GMAC_CFG1_U;

typedef union
{
	struct
	{
		unsigned int ephy_ref_clk_en:				1;//[0:0]
		unsigned int reserved:						3;//[1:3]
		unsigned int pll0_d2_ephy_ref_clk_div_num:	9;//[4:12]
		unsigned int pll0_d2_ephy_ref_clk_div_sync:	1;//[13:13]
		unsigned int reserved0:						2;//[14:15]
		unsigned int gmac_ref_clk0_dly:				9;//[16:24]
		unsigned int reserved1:						7;//[25:31]
	};
	unsigned int u32;
} TX5326_GMAC_CFG2_U;

typedef union
{
	struct
	{
		unsigned int pll0_d2_gmac_tx_clk_en:		1;//[0:0]
		unsigned int reserved:						3;//[1:3]
		unsigned int pll0_d2_gmac_tx_clk_div_num:	9;//[4:12]
		unsigned int pll0_d2_gmac_tx_clk_div_sync:	1;//[13:13]
		unsigned int reserved0:						2;//[14:15]
		unsigned int gmac_tx_clk_dly:				9;//[16:24]
		unsigned int reserved1:						7;//[25:31]
	};
	unsigned int u32;
} TX5326_GMAC_CFG3_U;


void cpu_secondary_init_r(void)
{
	printf("cpu_secondary_init_r bypass\n");
	return;
}

/* gmac: mac interface config and clk config, set mac speed */

int dev_eth_txclk_set_rate(int devid, u32 phyid, u32 rate)
{
	//printf("%s: %d phyid 0x%x rate %d\n", __func__,__LINE__, phyid, rate);

	u32 mac_mode;
	TX5326_GMAC_CFG1_U cfg1;
	//TX5326_GMAC_CFG2_U cfg2;
	TX5326_GMAC_CFG3_U cfg3;

	mac_mode = readl(CRGU_BASE + GMAC_CFG0);
	cfg1.u32 = readl(CRGU_BASE + GMAC_CFG1);
	//cfg2.u32 = readl(CRGU_BASE + GMAC_CFG2);
	cfg3.u32 = readl(CRGU_BASE + GMAC_CFG3);

	/* disable the clock first */

	mac_mode = (mac_mode >> 16) & 0x7;
	if((TX5326_GMAC_RGMII != mac_mode) && (TX5326_GMAC_RMII != mac_mode)) {
		pr_err("[error]invalid mac_mode %d\n", mac_mode);
		return -EINVAL;
	}

	switch (rate) {
	case 125000000:
		if(TX5326_GMAC_RGMII == mac_mode) {
			cfg3.pll0_d2_gmac_tx_clk_div_num = 0x7;
			cfg3.pll0_d2_gmac_tx_clk_div_sync = 0x1;
			//cfg3.gmac_tx_clk_dly = 0x3;
		} else {
			;;
		}
		break;
	case 25000000:
		if(TX5326_GMAC_RGMII == mac_mode) {
			//cfg2.pll0_d2_ephy_ref_clk_div_num = 0x27;
			//cfg2.pll0_d2_ephy_ref_clk_div_sync = 0x1;
			cfg3.pll0_d2_gmac_tx_clk_div_num = 0x27;
			cfg3.pll0_d2_gmac_tx_clk_div_sync = 0x1;
			if((phyid == PHY_ID_YT8531) && (cfg3.gmac_tx_clk_dly == 0)) {
				cfg3.gmac_tx_clk_dly = 0x18;//0x0~0x26
			}
		} else if(TX5326_GMAC_RMII == mac_mode) {
			cfg1.ref_rmii_txrx_clk_div_num = 1;//100Mbps
			cfg1.ref_rmii_txrx_clk_div_sync = 1;
			//cfg2.pll0_d2_ephy_ref_clk_div_num = 0x13;
			//cfg2.pll0_d2_ephy_ref_clk_div_sync = 0x1;
		} else {
			;;
		}
		break;
	case 2500000:
		if(TX5326_GMAC_RGMII == mac_mode) {
			//cfg2.pll0_d2_ephy_ref_clk_div_num = 0x18f;
			//cfg2.pll0_d2_ephy_ref_clk_div_sync = 0x1;
			cfg3.pll0_d2_gmac_tx_clk_div_num = 0x18f;
			cfg3.pll0_d2_gmac_tx_clk_div_sync = 0x1;
			if((phyid == PHY_ID_YT8531) && (cfg3.gmac_tx_clk_dly == 0)) {
				cfg3.gmac_tx_clk_dly = 0x18;//0x0~0x26
			}
		} else if(TX5326_GMAC_RMII == mac_mode) {
			cfg1.ref_rmii_txrx_clk_div_num = 0x13; //10Mbps
			cfg1.ref_rmii_txrx_clk_div_sync = 1;
		} else {
			;;
		}
		break;
	default:
		return -EINVAL;
	}


	writel(cfg1.u32, CRGU_BASE + GMAC_CFG1);
	//writel(cfg2.u32, CRGU_BASE + GMAC_CFG2);
	writel(cfg3.u32, CRGU_BASE + GMAC_CFG3);

	return 0;
}

int dev_eth_interface_init(int devid,
			     phy_interface_t interface_type)
{
	u32 val = 0;
	u32 eth_mac_mode;

	switch (interface_type) {
	case PHY_INTERFACE_MODE_RMII:
		eth_mac_mode = TX5326_GMAC_RMII;
		debug("%s: PHY_INTERFACE_MODE_RMII\n", __func__);
		break;
	case PHY_INTERFACE_MODE_RGMII:
	case PHY_INTERFACE_MODE_RGMII_ID:
	case PHY_INTERFACE_MODE_RGMII_RXID:
	case PHY_INTERFACE_MODE_RGMII_TXID:
		eth_mac_mode = TX5326_GMAC_RGMII;
		debug("%s: PHY_INTERFACE_MODE_RGMII\n", __func__);
		break;
	default:
		debug("%s: Do not manage %d interface\n",
		      __func__, interface_type);
		/* Do not manage others interfaces */
		return -EINVAL;
	}
	val = (eth_mac_mode << 16);
	/*gmax axi clk pll0_d2/(4+ 1)*/
	//val |= (0x4 << 8);
	/*gmac axi & ahb enable */
	val |=  BIT(1) | BIT(0);
	writel(val , CRGU_BASE + GMAC_CFG0);

	/*improve io driver strength*/
	//writel(0xff, IOMUX_A_BASE + 0x4);
	//writel(0x7f, IOMUX_B_BASE + 0x4);
	//printf("%s: %d\n", __func__,__LINE__);

	return 0;
}

int dev_eth_start_clks_ts(int index,
			     phy_interface_t interface_type)
{
	TX5326_GMAC_CFG1_U cfg1 = {0};
	TX5326_GMAC_CFG2_U cfg2 = {0};
	TX5326_GMAC_CFG3_U cfg3 = {0};

	cfg1.u32 = readl(CRGU_BASE + GMAC_CFG1);
	cfg2.u32 = readl(CRGU_BASE + GMAC_CFG2);
	cfg3.u32 = readl(CRGU_BASE + GMAC_CFG3);

	switch (interface_type) {
	case PHY_INTERFACE_MODE_RMII:
		cfg1.gmac_rxclk_en = 0;
		cfg1.gmac_ref_clk_sel = 1;
		cfg1.rmii_clk_from_ephy_pad_en = 1;
		cfg1.rmii_clk_from_pll_en = 0;
		cfg1.ptp_ref_clk_en = 1;
		cfg1.ref_rmii_txrx_clk_en = 1;
		cfg1.ref_rmii_txrx_clk_div_num = 1;
		cfg1.ref_rmii_txrx_clk_div_sync = 1;
		//cfg1.gmac_rx_clk_dly = 0;
		//cfg1.gmac_ref_clki_dly = 0;

		cfg2.ephy_ref_clk_en = 0;
		cfg2.pll0_d2_ephy_ref_clk_div_num = 0x13;
		cfg2.pll0_d2_ephy_ref_clk_div_sync = 1;
		//cfg2.gmac_ref_clk0_dly = 0x0;

		cfg3.pll0_d2_gmac_tx_clk_en = 1;
		cfg3.pll0_d2_gmac_tx_clk_div_num = 0x27;
		cfg3.pll0_d2_gmac_tx_clk_div_sync = 0x1;
		//cfg3.gmac_tx_clk_dly = 0;
		break;
	case PHY_INTERFACE_MODE_RGMII:
	case PHY_INTERFACE_MODE_RGMII_ID:
	case PHY_INTERFACE_MODE_RGMII_RXID:
	case PHY_INTERFACE_MODE_RGMII_TXID:
		cfg1.gmac_rxclk_en = 1;
		cfg1.gmac_ref_clk_sel = 0;
		cfg1.rmii_clk_from_ephy_pad_en = 0;
		cfg1.rmii_clk_from_pll_en = 0;
		cfg1.ptp_ref_clk_en = 1;
		cfg1.ref_rmii_txrx_clk_en = 0;
		cfg1.ref_rmii_txrx_clk_div_num = 1;
		cfg1.ref_rmii_txrx_clk_div_sync = 0;
		//cfg1.gmac_rx_clk_dly = 0;
		//cfg1.gmac_ref_clki_dly = 0;

		cfg2.ephy_ref_clk_en = 1;
		cfg2.pll0_d2_ephy_ref_clk_div_num = 0x27;
		cfg2.pll0_d2_ephy_ref_clk_div_sync = 0;
		//cfg2.gmac_ref_clk0_dly = 0x0;

		cfg3.pll0_d2_gmac_tx_clk_en = 1;
		cfg3.pll0_d2_gmac_tx_clk_div_num = 0x7;
		cfg3.pll0_d2_gmac_tx_clk_div_sync = 0x1;
		//cfg3.gmac_tx_clk_dly = 0;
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

void dev_eth_stop_clks_ts(int index,
			     phy_interface_t interface_type)
{
	printf("%s: %d\n", __func__,__LINE__);

//	writel(0, CRGU_BASE + GMAC_CFG1);

	return;
}

