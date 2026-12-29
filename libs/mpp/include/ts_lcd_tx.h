/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: ts_mipi_tx.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */

#ifndef __TS_LCD_TX__
#define __TS_LCD_TX__

#define CMD_MAX_NUM    4
#define LANE_MAX_NUM   4

#define TS_LCD_TX_ERR(x...) \
    do { \
        osal_printk("%s(%d): ", __FUNCTION__, __LINE__); \
        osal_printk(x); \
    } while (0)

#define LCDTX_CHECK_NULL_PTR(ptr)\
    do {\
        if (ptr == NULL)\
        {\
            TS_LCD_TX_ERR("NULL point \r\n");\
            return -1;\
        }\
    } while (0)

typedef enum {
    OUTPUT_MODE_CSI            = 0x0,              /* csi mode */
    OUTPUT_MODE_DSI_VIDEO      = 0x1,              /* dsi video mode */
    OUTPUT_MODE_DSI_CMD        = 0x2,              /* dsi command mode */

    OUTPUT_MODE_BUTT
} output_mode_t;

typedef enum {
    BURST_MODE                      = 0x0,
    NON_BURST_MODE_SYNC_PULSES      = 0x1,
    NON_BURST_MODE_SYNC_EVENTS      = 0x2,
} video_mode_t;

typedef enum {
    OUT_FORMAT_RGB_16_BIT          = 0x0,
    OUT_FORMAT_RGB_18_BIT          = 0x1,
    OUT_FORMAT_RGB_24_BIT          = 0x2,
    OUT_FORMAT_YUV420_8_BIT_NORMAL = 0x3,
    OUT_FORMAT_YUV420_8_BIT_LEGACY = 0x4,
    OUT_FORMAT_YUV422_8_BIT        = 0x5,

    OUT_FORMAT_BUTT
} output_format_t;

typedef struct {
    unsigned short  vid_pkt_size;
    unsigned short  vid_hsa_pixels;
    unsigned short  vid_hbp_pixels;
    unsigned short  vid_hline_pixels;
    unsigned short  vid_vsa_lines;
    unsigned short  vid_vbp_lines;
    unsigned short  vid_vfp_lines;
    unsigned short  vid_active_lines;
    unsigned short  edpi_cmd_size;
} sync_info_t;

typedef struct {
    unsigned int        devno;                   /* device number */
    short               lane_id[LANE_MAX_NUM];   /* lane_id: -1 - disable */
    output_mode_t       output_mode;             /* output mode: CSI/DSI_VIDEO/DSI_CMD */
    video_mode_t        video_mode;
    output_format_t     output_format;
    sync_info_t         sync_info;
    unsigned int        phy_data_rate;           /* mbps */
    unsigned int        pixel_clk;               /* KHz */
} combo_dev_cfg_t;

typedef struct {
    unsigned int        devno;          /* device number */
    unsigned short      data_type;      /* DSI data type */
    unsigned short      data_param;     /* data param,low 8 bit:first param.high 8 bit:second param, set 0 if not use */
    unsigned short      get_data_size;  /* read data size */
    unsigned char       *get_data;      /* read data memery address, should  malloc by user */
} get_cmd_info_t;


typedef struct {
	unsigned char init_sequence[2048];
	unsigned int init_len;
	unsigned char exit_sequence[128];
	unsigned int exit_len;
} cmd_info_t;

enum panel_spi_inf {
    /* clk, cs, sd */
    PANEL_SPI_3_LINE = 0,
    /* clk, cs, sd, dc */
    PANEL_SPI_4_LINE = 1,
};

enum panel_spi_out_format {
    PANEL_SPI_OUT_RGB111_OPT0 = 0,
    PANEL_SPI_OUT_RGB111_OPT1,
    PANEL_SPI_OUT_RGB111_OPT2,
    PANEL_SPI_OUT_RGB111_OPT3,
    PANEL_SPI_OUT_RGB111_OPT4,
    PANEL_SPI_OUT_RGB332_OPT0,
    PANEL_SPI_OUT_RGB444_OPT0,
    PANEL_SPI_OUT_RGB565_OPT0,
    PANEL_SPI_OUT_RGB666_OPT0,
    PANEL_SPI_OUT_RGB888_OPT0,
};

struct panel_spi_cfg {
    enum panel_spi_inf inf;
    enum panel_spi_out_format fmt;
};


#define PANEL_MIPI_DEV	"/dev/panel_mipi"
#define PANEL_RGB_DEV	"/dev/panel_rgb"
#define PANEL_SPI_DEV	"/dev/panel_spi"
#define PANEL_MCU_DEV	"/dev/panel_mcu"

#define TS_LCD_TX_IOC_MAGIC 'p'

#define TS_LCD_TX_SET_DEV_CFG              _IOW(TS_LCD_TX_IOC_MAGIC, 0x20, struct panel_spi_cfg)
#define TS_LCD_TX_SET_CMD                  _IOW(TS_LCD_TX_IOC_MAGIC, 0x02, cmd_info_t)
#define TS_LCD_TX_ENABLE                   _IO(TS_LCD_TX_IOC_MAGIC, 0x03)
//#define TS_LCD_TX_GET_CMD                  _IOWR(TS_LCD_TX_IOC_MAGIC, 0x04, get_cmd_info_t)
#define TS_LCD_TX_DISABLE                  _IO(TS_LCD_TX_IOC_MAGIC, 0x05)


#endif
