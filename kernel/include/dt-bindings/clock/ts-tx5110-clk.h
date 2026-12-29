/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Tsingmicro SoC tx5110 Firmware layer
 *
 *  Copyright (C) 2022-2022 Tsingmicro, Inc.
 *
 */
#ifndef _DT_BINDINGS_CLK_TS_TX5110_H
#define _DT_BINDINGS_CLK_TS_TX5110_H

/* clock id for dts */
#define TS_CLK_TX5110_OSC_24M				0
#define TS_CLK_TX5110_NONE					0
#define TS_CLK_TX5110_PLL0					1  //2GHz
#define TS_CLK_TX5110_PLL1					2  //2457.6MHz
#define TS_CLK_TX5110_PLL2					3  //1333MHz

#define TS_CLK_TX5110_PLL0_D2				10  //1GHz
#define TS_CLK_TX5110_PLL0_D4				11  //500MHz
#define TS_CLK_TX5110_PLL0_D5				12  //400MHz
#define TS_CLK_TX5110_PLL0_D8				13  //250MHz
#define TS_CLK_TX5110_PLL0_D10				14  //200MHz
#define TS_CLK_TX5110_PLL0_D27				15  //74.074MHz
#define TS_CLK_TX5110_PLL1_D3				16  //819.2MHz
#define TS_CLK_TX5110_PLL1_D4				17  //614.4MHz
#define TS_CLK_TX5110_PLL1_D6				18  //409.6MHz

#define TS_CLK_TX5110_PLL0_CLK_GATE			19  //gate
#define TS_CLK_TX5110_PLL1_CLK_GATE			20  //gate
#define TS_CLK_TX5110_PLL2_CLK_GATE			21  //gate

#define TS_CLK_TX5110_CPU_CCLK				22  //comp without gate
#define TS_CLK_TX5110_CPU_ACLK				23  //divider
#define TS_CLK_TX5110_CPU_DBG_PCLK			24  //divider

#define TS_CLK_TX5110_PERI_APB_CLK			25  //divider  mux
#define TS_CLK_TX5110_TOP_AHB_CLK			26  //divider

//APB ENBALE
#define TS_CLK_TX5110_OTPC_PCLK				30  //gate
#define TS_CLK_TX5110_GPADC_PCLK			31  //gate
#define TS_CLK_TX5110_PADC_PCLK			    32  //gate
#define TS_CLK_TX5110_SYSREG_PCLK			33  //gate
#define TS_CLK_TX5110_GPIO_PCLK			    34  //gate
#define TS_CLK_TX5110_WDT_PCLK			    35  //gate
#define TS_CLK_TX5110_PWM_PCLK			    36  //gate
#define TS_CLK_TX5110_USI0_PCLK			    37  //gate
#define TS_CLK_TX5110_USI1_PCLK			    38  //gate

//AHB ENBALE
#define TS_CLK_TX5110_HDMA0_HCLK			40  //gate
#define TS_CLK_TX5110_HDMA1_HCLK			41  //gate
#define TS_CLK_TX5110_BOOTROM_CLK			42  //gate
#define TS_CLK_TX5110_SKE_CLK				43  //comp

//ADMA
#define TS_CLK_TX5110_ADMA_HCLK			    44  //gate
#define TS_CLK_TX5110_ADMA_ACLK			    45  //gate

//OSPI
#define TS_CLK_TX5110_OSPI_PCLK			    46  //gate
#define TS_CLK_TX5110_OSPI_HCLK			    47  //gate
#define TS_CLK_TX5110_OSPI_REF_CLK			48  //comp

//ACODEC
#define TS_CLK_TX5110_ACODEC_HCLK			50  //gate
#define TS_CLK_TX5110_AUD_DAC_CCLK			51  //comp
#define TS_CLK_TX5110_AUD_DAC_PBCLK			52  //comp
#define TS_CLK_TX5110_AUD_ADC_CCLK			53  //comp
#define TS_CLK_TX5110_AUD_ED_TMR_STRBCLK	54  //comp

//SPI
#define TS_CLK_TX5110_SPI_PCLK				60  //gate
#define TS_CLK_TX5110_SPI_CORE_CLK			61  //comp

//TIMER
#define TS_CLK_TX5110_TIMER0_PCLK			70  //gate
#define TS_CLK_TX5110_TIMER0_3_CLK			71  //gate
#define TS_CLK_TX5110_TIMER0_4_CLK			72  //gate
#define TS_CLK_TX5110_TIMER0_5_CLK			73  //comp
#define TS_CLK_TX5110_TIMER0_6_CLK			74  //comp
#define TS_CLK_TX5110_TIMER0_7_CLK			75  //comp
#define TS_CLK_TX5110_TIMER0_8_CLK			76  //comp

#define TS_CLK_TX5110_TIMER1_PCLK			80  //gate
#define TS_CLK_TX5110_TIMER1_3_CLK			81  //gate
#define TS_CLK_TX5110_TIMER1_4_CLK			82  //gate
#define TS_CLK_TX5110_TIMER1_5_CLK			83  //comp
#define TS_CLK_TX5110_TIMER1_6_CLK			84  //comp
#define TS_CLK_TX5110_TIMER1_7_CLK			85  //comp
#define TS_CLK_TX5110_TIMER1_8_CLK			86  //comp

//I2C
#define TS_CLK_TX5110_I2C0_PCLK				90  //gate
#define TS_CLK_TX5110_I2C0_CORE_CLK			91  //comp
#define TS_CLK_TX5110_I2C1_PCLK				92  //gate
#define TS_CLK_TX5110_I2C1_CORE_CLK			93  //comp
#define TS_CLK_TX5110_I2C2_PCLK				94  //gate
#define TS_CLK_TX5110_I2C2_CORE_CLK			95  //comp

//UART
#define TS_CLK_TX5110_UART0_PCLK			100  //gate
#define TS_CLK_TX5110_UART0_CORE_CLK		101  //comp
#define TS_CLK_TX5110_UART1_PCLK			102  //gate
#define TS_CLK_TX5110_UART1_CORE_CLK		103  //comp

//I2S
#define TS_CLK_TX5110_I2S_PCLK				110  //gate
#define TS_CLK_TX5110_I2S_OCLK				111  //comp without mux
#define TS_CLK_TX5110_I2S_SCLK				112  //comp without mux
#define TS_CLK_TX5110_I2S_OCLK_O			113  //gate

//PDM
#define TS_CLK_TX5110_PDM_PCLK				120  //gate
#define TS_CLK_TX5110_PDM_CORE_CLK			121  //gate

//SDIO
#define TS_CLK_TX5110_SDIO0_HCLK			130  //gate
#define TS_CLK_TX5110_SDIO0_CARD_CLK		131  //comp
#define TS_CLK_TX5110_SDIO1_HCLK			132  //gate
#define TS_CLK_TX5110_SDIO1_CARD_CLK		133  //comp
#define TS_CLK_TX5110_SDIO0_SMPL_CLK        134
#define TS_CLK_TX5110_SDIO1_SMPL_CLK        135

//USB
#define TS_CLK_TX5110_USB_HCLK			    140  //gate
#define TS_CLK_TX5110_USB_REF_CLK			141  //gate

//GMAC
#if 0
#define TS_CLK_TX5110_GMAC_HCLK				150  //gate
#define TS_CLK_TX5110_GMAC_ACLK				151  //gate
#define TS_CLK_TX5110_RMII_EPHY_PAD_CLK		152  //gate
#define TS_CLK_TX5110_RMII_PLL_CLK		    153  //gate
#define TS_CLK_TX5110_GMAC_PTP_REF_CLK		154  //gate
#define TS_CLK_TX5110_REF_RMII_TXRX_CLK		155  //comp
#define TS_CLK_TX5110_EPHY_REF_CLK		    156  //comp
#define TS_CLK_TX5110_GMAC_TX_CLK		    157  //comp
#endif
//UMCTL
#define TS_CLK_TX5110_DDR_PCLK              160  //comp
#define TS_CLK_TX5110_DDRC_PCLK             161  //gate
#define TS_CLK_TX5110_DDRPHY_PCLK           162  //gate
#define TS_CLK_TX5110_DDRC_CORE_CLK         163  //gate
#define TS_CLK_TX5110_DDRPHY_CORE_CLK       164  //gate
#define TS_CLK_TX5110_DDR_CORE_CLK          165  //comp

//AI
#define TS_CLK_TX5110_AI_ACLK               170  //comp
#define TS_CLK_TX5110_AI_HCLK               171  //comp

//RNE
#define TS_CLK_TX5110_RNE_HCLK              180  //gate
#define TS_CLK_TX5110_RNE_ACLK              181  //gate
#define TS_CLK_TX5110_RNE_CORE_CLK          182  //comp
#define TS_CLK_TX5110_CGRA_CLK              183  //gate
#define TS_CLK_TX5110_MEMBUF_ACLK           184  //comp

//AMR
#define TS_CLK_TX5110_AMR_HCLK              190  //gate
#define TS_CLK_TX5110_AMR_ACLK              191  //gate
#define TS_CLK_TX5110_AMR_CORE_CLK          192  //comp

//H264
#define TS_CLK_TX5110_H264_ACLK             200  //gate
#define TS_CLK_TX5110_H264_PCLK             201  //gate

//VI
#define TS_CLK_TX5110_VI_HCLK               210  //comp
#define TS_CLK_TX5110_VI_PCLK               211  //comp
#define TS_CLK_TX5110_VI_ACLK               212  //comp

//ISP
#define TS_CLK_TX5110_ISP_CORE_CLK          220  //gate
#define TS_CLK_TX5110_ISP_ACLK              221  //gate

//VPE
#define TS_CLK_TX5110_VPE_HCLK              230  //gate
#define TS_CLK_TX5110_VPE_ACLK              231  //gate
#define TS_CLK_TX5110_VPE_ISP_CLK           232  //gate
#define TS_CLK_TX5110_VPE_CORE_CLK          233  //comp

//MIPIRX
#define TS_CLK_TX5110_MIPI_CSI0_PCLK        240  //gate
#define TS_CLK_TX5110_MIPI_CSI1_PCLK        241  //gate
#define TS_CLK_TX5110_MIPI_SWITCH_PCLK      242  //gate
#define TS_CLK_TX5110_MIPI_RXPHY_PCLK       243  //gate
#define TS_CLK_TX5110_MIPI_CSI0_IPI0_CLK    244  //gate
#define TS_CLK_TX5110_MIPI_CSI1_IPI0_CLK    245  //gate
#define TS_CLK_TX5110_MIPI_SWITCH_CORE_CLK  246  //gate
#define TS_CLK_TX5110_MIPI_TXCLKESC_CLK     247  //comp

//CHIP OCLK0
#define TS_CLK_TX5110_CHIP_OCLK0_CLK        250  //comp
#define TS_CLK_TX5110_CHIP_OCLK1_CLK        251  //comp
#define TS_CLK_TX5110_CHIP_OCLK2_CLK        252  //comp
#define TS_CLK_TX5110_CHIP_OCLK3_CLK        253  //comp

#define TS_CLK_TX5110_MAX                   254
#endif
