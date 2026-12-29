/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Tsingmicro SoC TX5326 Firmware layer
 *
 *  Copyright (C) 2022-2022 Tsingmicro, Inc.
 *
 */
#ifndef _DT_BINDINGS_CLK_TS_TX5326_H
#define _DT_BINDINGS_CLK_TS_TX5326_H

/* clock id for dts */
#define TS_CLK_TX5326_OSC_24M					0
#define TS_CLK_TX5326_NONE					    0
#define TS_CLK_TX5326_PLL0					    1   //2000MHz
#define TS_CLK_TX5326_PLL1					    2   //2396.16MHz
#define TS_CLK_TX5326_PLL2					    3   //2133MHz

#define TS_CLK_TX5326_PLL0_D2					10  //1000MHz
#define TS_CLK_TX5326_PLL0_D4					11  //500MHz
#define TS_CLK_TX5326_PLL0_D8					13  //250MHz
#define TS_CLK_TX5326_PLL0_D20					14  //100MHz
#define TS_CLK_TX5326_PLL0_D40                  15  //50MHz

#define TS_CLK_TX5326_PLL1_D2					16  //1198.08MHz
#define TS_CLK_TX5326_PLL1_D4					17  //599.04MHz
#define TS_CLK_TX5326_PLL1_D8					18  //299.52MHz

#define TS_CLK_TX5326_PLL0_CLK_GATE			    20  //gate
#define TS_CLK_TX5326_PLL1_CLK_GATE			    21  //gate
#define TS_CLK_TX5326_PLL2_CLK_GATE			    22  //gate

#define TS_CLK_TX5326_CPU_CORE_CLK			    23  //mux
#define TS_CLK_TX5326_PLL1_CPU_CCLK             24  //comp_nomux
#define TS_CLK_TX5326_PLL0_CPU_CCLK             25  //comp_nomux

#define TS_CLK_TX5326_CPU_DBG_PCLK			    26  //divider
#define TS_CLK_TX5326_CPU_ACLK				    27  //divider

#define TS_CLK_TX5326_GIC_CLK				    28  //comp_nogate
#define TS_CLK_TX5326_TOPNOC_CLK                29  //comp_nogate

//APB ENABLE
#define TS_CLK_TX5326_PERI_APB_CLK              40  //comp
#define TS_CLK_TX5326_OTPC_APB_CLK              41  //gate
#define TS_CLK_TX5326_GPADC_APB_CLK             42  //gate
#define TS_CLK_TX5326_PADC_APB_CLK              43  //gate
#define TS_CLK_TX5326_SYSREG_APB_CLK            44  //gate
#define TS_CLK_TX5326_GPIO_APB_CLK              45  //gate
#define TS_CLK_TX5326_WDT_APB_CLK               46  //gate
#define TS_CLK_TX5326_PWM_APB_CLK               47  //gate
#define TS_CLK_TX5326_USI0_APB_CLK              48  //gate
#define TS_CLK_TX5326_USI1_APB_CLK              49  //gate

//AHB ENABLE
#define TS_CLK_TX5326_TOPAHB_CLK                50  //comp
#define TS_CLK_TX5326_HDMA0_AHB_CLK             51  //gate
#define TS_CLK_TX5326_HDMA1_AHB_CLK             52  //gate
#define TS_CLK_TX5326_CRYPTO_AHB_CLK            53  //comp
#define TS_CLK_TX5326_BOOTROM_CLK               54  //gate
#define TS_CLK_TX5326_SKE_CLK                   55  //gate

//OSPI
#define TS_CLK_TX5326_QSPI_APB_CLK              56  //gate
#define TS_CLK_TX5326_QSPI_AHB_CLK              57  //gate
#define TS_CLK_TX5326_QSPI_REF_CLK              58  //comp

//ACODEC
#define TS_CLK_TX5326_ACODEC_AHB_CLK            59  //gate
#define TS_CLK_TX5326_AUD_PRE_CLK               60  //comp_nomux
#define TS_CLK_TX5326_AUD_DAC_CCLK              61  //comp_nomux
#define TS_CLK_TX5326_AUD_DAC_PBCLK             62  //comp_nomux
#define TS_CLK_TX5326_AUD_ADC_CCLK              63  //comp_nomux
#define TS_CLK_TX5326_AUD_ED_TMR_STRB_CLK       64  //comp_nomux

//SPI
#define TS_CLK_TX5326_SPI0_APB_CLK              65  //gate
#define TS_CLK_TX5326_SPI0_CORE_CLK             66  //comp
#define TS_CLK_TX5326_SPI1_APB_CLK              67  //gate
#define TS_CLK_TX5326_SPI1_CORE_CLK             68  //comp

//TIMER
#define TS_CLK_TX5326_TIMER0_APB_CLK            69  //gate
#define TS_CLK_TX5326_TIMER0_3_CLK              70  //gate
#define TS_CLK_TX5326_TIMER0_4_CLK              71  //gate
#define TS_CLK_TX5326_TIMER0_5_CLK              72  //comp_nomux
#define TS_CLK_TX5326_TIMER0_6_CLK              73  //comp_nomux
#define TS_CLK_TX5326_TIMER0_7_CLK              74  //comp_nomux
#define TS_CLK_TX5326_TIMER0_8_CLK              75  //comp_nomux

#define TS_CLK_TX5326_TIMER1_APB_CLK            76  //gate
#define TS_CLK_TX5326_TIMER1_3_CLK              77  //gate
#define TS_CLK_TX5326_TIMER1_4_CLK              78  //gate
#define TS_CLK_TX5326_TIMER1_5_CLK              79  //comp_nomux
#define TS_CLK_TX5326_TIMER1_6_CLK              80  //comp_nomux
#define TS_CLK_TX5326_TIMER1_7_CLK              81  //comp_nomux
#define TS_CLK_TX5326_TIMER1_8_CLK              82  //comp_nomux

//I2C
#define TS_CLK_TX5326_I2C0_APB_CLK              83  //gate
#define TS_CLK_TX5326_I2C0_CORE_CLK             84  //comp
#define TS_CLK_TX5326_I2C1_APB_CLK              85  //gate
#define TS_CLK_TX5326_I2C1_CORE_CLK             86  //comp
#define TS_CLK_TX5326_I2C2_APB_CLK              87  //gate
#define TS_CLK_TX5326_I2C2_CORE_CLK             88  //comp
#define TS_CLK_TX5326_I2C3_APB_CLK              89  //gate
#define TS_CLK_TX5326_I2C3_CORE_CLK             90  //comp

//UART
#define TS_CLK_TX5326_UART0_APB_CLK             91  // gate
#define TS_CLK_TX5326_UART0_CORE_CLK            92  // comp
#define TS_CLK_TX5326_UART1_APB_CLK             93  // gate
#define TS_CLK_TX5326_UART1_CORE_CLK            94  // comp
#define TS_CLK_TX5326_UART2_APB_CLK             95  // gate
#define TS_CLK_TX5326_UART2_CORE_CLK            96  // comp

//I2S
#define TS_CLK_TX5326_I2S_APB_CLK 				97  //gate
#define TS_CLK_TX5326_I2S_O_CLK				    98  //comp_nomux
#define TS_CLK_TX5326_I2S_S_CLK				    99  //comp_nomux
#define TS_CLK_TX5326_I2S_O_CLK_O				100 //gate

//PDM
#define TS_CLK_TX5326_PDM0_APB_CLK              101 //gate
#define TS_CLK_TX5326_PDM0_CORE_CLK             102 //comp_nomux
#define TS_CLK_TX5326_PDM1_APB_CLK              103 //gate
#define TS_CLK_TX5326_PDM1_CORE_CLK             104 //comp_nomux

//PDM_I2S
#define TS_CLK_TX5326_I2S_PRE_CLK               105 //comp_nomux
#define TS_CLK_TX5326_PDM0_PRE_CLK              106 //comp_nomux
#define TS_CLK_TX5326_PDM1_PRE_CLK              107 //comp_nomux

//SDIO
#define TS_CLK_TX5326_SDIO0_AHB_CLK             108 // gate
#define TS_CLK_TX5326_SDIO0_CARD_CLK            109 // comp
#define TS_CLK_TX5326_SDIO1_AHB_CLK             110 // gate
#define TS_CLK_TX5326_SDIO1_CARD_CLK            111 // comp
#define TS_CLK_TX5326_SDIO0_SMPL_CLK            112
#define TS_CLK_TX5326_SDIO1_SMPL_CLK            113

//USB
#define TS_CLK_TX5326_USB_AHB_CLK               114 // gate
#define TS_CLK_TX5326_USB_REF_CLK               115 // comp
#define TS_CLK_TX5326_USB_REF_PLL0_D4_CLK       116

//GMAC
#if 0
#define TS_CLK_TX5326_GMAC_AHB_CLK				120 //gate
#define TS_CLK_TX5326_GMAC_AXI_CLK				121 //gate
#define TS_CLK_TX5326_EPHY_REF_CLK		        122 //comp_nomux
#define TS_CLK_TX5326_GMAC_RX_CLK		        123 //gate
#endif

//UMCTL
#define TS_CLK_TX5326_DDR_APB_CLK               130 //comp_nomux
#define TS_CLK_TX5326_DDRC_APB_CLK              131 //gate
#define TS_CLK_TX5326_DDRPHY_APB_CLK            132 //gate
#define TS_CLK_TX5326_DDRC_CORE_CLK             133 //gate
#define TS_CLK_TX5326_DDRPHY_CORE_CLK           134 //gate 
#define TS_CLK_TX5326_DDR_CORE_CLK              135 //comp_nomux

#define TS_CLK_TX5326_UMCTL_P0_CLK              136 //comp_nomux
#define TS_CLK_TX5326_UMCTL_P1_CLK              137 //comp_nomux
#define TS_CLK_TX5326_UMCTL_P2_CLK              138 //comp_nomux
#define TS_CLK_TX5326_UMCTL_P3_CLK              139 //comp_nomux

//RNE
#define TS_CLK_TX5326_RNE_AHB_CLK               140 //comp_nomux
#define TS_CLK_TX5326_RNE_AXI_CLK               141 //comp_nomux
#define TS_CLK_TX5326_RNE_CORE_CLK              142 //comp
#define TS_CLK_TX5326_CGRA_CLK                  143 //gate
#define TS_CLK_TX5326_MEMBUF_AXI_CLK            144 //comp

//VI
#define TS_CLK_TX5326_VI_AHB_CLK                145 //comp_nomux
#define TS_CLK_TX5326_VI_APB_CLK                146 //comp_nomux
#define TS_CLK_TX5326_VI_NOC_CLK                147 //comp_nomux
#define TS_CLK_TX5326_IMG_DRV_CLK               148 //comp_nomux

//ISP
#define TS_CLK_TX5326_ISP_AHB_CLK               149 //gate
#define TS_CLK_TX5326_ISP_CORE_CLK              150 //gate
#define TS_CLK_TX5326_ISP_AXI_CLK               151 //gate
#define TS_CLK_TX5326_ISP_HALF_CORE_CLK         152 //comp_nomux

//VPE
#define TS_CLK_TX5326_VPE_AHB_CLK               153 //gate
#define TS_CLK_TX5326_VPE_AXI_CLK               154 //gate
#define TS_CLK_TX5326_VPE_ISP_CLK               155 //gate
#define TS_CLK_TX5326_VPE_CORE_CLK              156 //comp_nomux

//MIPI2DMA
#define TS_CLK_TX5326_MIPI2DMA_AHB_CLK          157 //gate
#define TS_CLK_TX5326_MIPI2DMA_CORE_CLK         158 //gate
#define TS_CLK_TX5326_MIPI2DMA_AXI_CLK          159 //gate

//MIPIRX
#define TS_CLK_TX5326_MIPI_CSI0_APB_CLK         160 //gate
#define TS_CLK_TX5326_MIPI_CSI1_APB_CLK         161 //gate
#define TS_CLK_TX5326_MIPI_SWITCH_APB_CLK       162 //gate
#define TS_CLK_TX5326_MIPI_RXPHY_APB_CLK        163 //gate
#define TS_CLK_TX5326_MIPI_CSI0_IPI0_CLK        164 //gate
#define TS_CLK_TX5326_MIPI_CSI0_IPI1_CLK        165 //gate
#define TS_CLK_TX5326_MIPI_CSI1_IPI0_CLK        166 //gate
#define TS_CLK_TX5326_MIPI_CSI1_IPI1_CLK        167 //gate
#define TS_CLK_TX5326_MIPI_TXCLKESC_CLK         169 //comp_nomux

//VPE
#define TS_CLK_TX5326_VPUCFG_AHB_CLK            170 //comp_nomux
#define TS_CLK_TX5326_VPU_NOC_CLK               171 //comp_nomux
#define TS_CLK_TX5326_VPU_CORE_CLK              172 //comp_nomux

//CVE
#define TS_CLK_TX5326_CVE_AHB_CLK                173 //gate
#define TS_CLK_TX5326_CVE_AXI_CLK                174 //gate
#define TS_CLK_TX5326_CVE_CORE_CLK               175 //comp_nomux

//GDC
#define TS_CLK_TX5326_GDC_APB_CLK               176 //gate
#define TS_CLK_TX5326_GDC_AXI_CLK               177 //gate
#define TS_CLK_TX5326_GDC_CORE_CLK              178 //comp_nomux

//DPU
#define TS_CLK_TX5326_DPU_AHB_CLK               179 //gate
#define TS_CLK_TX5326_DPU_AXI_CLK               180 //gate
#define TS_CLK_TX5326_DPU_CORE_CLK              181 //comp_nomux

//ADMA
#define TS_CLK_TX5326_ADMA_AHB_CLK              182 //gate
#define TS_CLK_TX5326_ADMA_AXI_CLK              183 //gate

//CHIP OCLK0
#define TS_CLK_TX5326_CHIP_OCLK0_OSC_CLK        190
#define TS_CLK_TX5326_CHIP_OCLK0_pll0_d4_CLK    191
#define TS_CLK_TX5326_CHIP_OCLK0_pll1_d4_CLK    192
#define TS_CLK_TX5326_CHIP_OCLK0_CLK            193 //comp
#define TS_CLK_TX5326_CHIP_OCLK1_OSC_CLK        194
#define TS_CLK_TX5326_CHIP_OCLK1_pll0_d4_CLK    195
#define TS_CLK_TX5326_CHIP_OCLK1_pll1_d4_CLK    196
#define TS_CLK_TX5326_CHIP_OCLK1_CLK            197 //comp
#define TS_CLK_TX5326_CHIP_OCLK2_OSC_CLK        198
#define TS_CLK_TX5326_CHIP_OCLK2_pll0_d4_CLK    199
#define TS_CLK_TX5326_CHIP_OCLK2_pll1_d4_CLK    200
#define TS_CLK_TX5326_CHIP_OCLK2_CLK            201 //comp
#define TS_CLK_TX5326_CHIP_OCLK3_OSC_CLK        202
#define TS_CLK_TX5326_CHIP_OCLK3_pll0_d4_CLK    203
#define TS_CLK_TX5326_CHIP_OCLK3_pll1_d4_CLK    204
#define TS_CLK_TX5326_CHIP_OCLK3_CLK            205 //comp

#define TS_CLK_TX5326_MAX                       210
#endif

