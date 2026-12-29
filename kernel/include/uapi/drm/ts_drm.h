/***************************************************************************
 * COPYRIGHT NOTICE
 * Copyright 2022 Tsingmicro, Inc.
 * All rights reserved.
 *
 * This program is free software and is provided to you under the terms of the
 * GNU General Public License version 2 as published by the Free Software
 * Foundation, and any use by you of this program is subject to the terms
 * of such GNU licence.
 *
 * Tsingmicro drm ioctl header file
 ***************************************************************************/
#ifndef DRM_TS_IOCTL_H
#define DRM_TS_IOCTL_H

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * ts panel ioctl command
 ******************************************************************************/
enum ts_panel_polarity {
	TS_POLARITY_ACTIVE_HIGH = 0,
	TS_POLARITY_ACTIVE_LOW
};

enum ts_mipi_dsi_pixel_format {
	TS_MIPI_DSI_FMT_RGB888,
	TS_MIPI_DSI_FMT_RGB666,
	TS_MIPI_DSI_FMT_RGB666_PACKED,
	TS_MIPI_DSI_FMT_RGB565,
};

/* DSI mode flags */
enum ts_mipi_dsi_mode_flag {
	/* video mode */
	TS_MIPI_DSI_MODE_VIDEO = (1 << 0),
	/* video burst mode */
	TS_MIPI_DSI_MODE_VIDEO_BURST =  (1 << 1),
	/* video pulse mode */
	TS_MIPI_DSI_MODE_VIDEO_SYNC_PULSE =  (1 << 2),
	/* enable auto vertical count mode */
	TS_MIPI_DSI_MODE_VIDEO_AUTO_VERT =  (1 << 3),
	/* enable hsync-end packets in vsync-pulse and v-porch area */
	TS_MIPI_DSI_MODE_VIDEO_HSE =  (1 << 4),
	/* disable hfront-porch area */
	TS_MIPI_DSI_MODE_VIDEO_HFP =  (1 << 5),
	/* disable hback-porch area */
	TS_MIPI_DSI_MODE_VIDEO_HBP =  (1 << 6),
	/* disable hsync-active area */
	TS_MIPI_DSI_MODE_VIDEO_HSA =  (1 << 7),
	/* flush display FIFO on vsync pulse */
	TS_MIPI_DSI_MODE_VSYNC_FLUSH =  (1 << 8),
	/* disable EoT packets in HS mode */
	TS_MIPI_DSI_MODE_EOT_PACKET =  (1 << 9),
	/* device supports non-continuous clock behavior (DSI spec 5.6.1) */
	TS_MIPI_DSI_CLOCK_NON_CONTINUOUS =  (1 << 10),
	/* transmit data in low power */
	TS_MIPI_DSI_MODE_LPM =  (1 << 11),
};

struct ts_video_mode {
	unsigned long pixelclock;		/* pixelclock in Hz */

	/* when using yuv420, the following must be true:
	 * hsync + hback_porch +  hfront_porch >= hactive / 4
	 */

    unsigned short hactive; 		/* hor. active video */
    unsigned short hfront_porch; 	/* hor. front porch */
    unsigned short hback_porch; 	/* hor. back porch */
	unsigned short hsync;			/* hor. sync len */

	unsigned short vactive;			/* ver. active video */
	unsigned short vfront_porch;	/* ver. front porch */
	unsigned short vback_porch;		/* ver. back porch */
	unsigned short vsync_len;		/* ver. sync len */

	enum ts_panel_polarity hsync_polarity;	/* hor. sync polarity */
	enum ts_panel_polarity vsync_polarity;	/* ver. sync polarity */
	enum ts_panel_polarity de_polarity;		/* data enable polarity, always high */
};

#define TS_PANEL_SET_LANE_SPEED(x) ((x) | 0xAA000000)
struct ts_mipi_cfg {
	unsigned int lane_num;
	enum ts_mipi_dsi_pixel_format format;
	/*
	 * force_lane_speed: force to set mipi lane rate(Mbps),
	 *     use macro TS_PANEL_SET_LANE_SPEED(),
	 *     this field is optional, if not set, the driver will
	 *     auto calculate the lane speed
	 */
	unsigned int force_lane_speed;
	/*
	 * mode_flags: mipi mode flags,
	 *     see enum ts_mipi_dsi_mode_flag
	 */
	unsigned int mode_flags;
};

typedef struct {
	struct ts_video_mode video_mode;

	/*
	 * delay in ms
	 * turn on sequence:
	 *     enable power ->
	 *         msleep(delay.prepare)
	 *     assert reset ->
	 *         msleep(delay.reset)
	 *     deassdrt reset ->
	 *         msleep(delay.init)
	 *     send panel init sequence ->
	 *         msleep(delay.enable)
	 *     turn on backlight
	 *
	 * turn off sequence:
	 * 	   turn off backlight ->
	 *         msleep(delay.disable)
	 *     send panel exit sequence ->
	 *     assert reset ->
	 *     disbale power ->
	 *         msleep(delay.unprepare)
	 */
	struct {
		unsigned int prepare;
		unsigned int reset;
		unsigned int init;
		unsigned int enable;

		unsigned int disable;
		unsigned int unprepare;
	} delay;

	/*
	 * phusical size in mm to caculate the DPI
	 */
	struct {
		unsigned int width_mm;
		unsigned int height_mm;
	} phy_size;

	/* only valid using mipi panel */
	struct ts_mipi_cfg mipi;
} combo_dev_cfg_t;

typedef struct {
	unsigned char init_sequence[2048];
	unsigned int init_len;
	unsigned char exit_sequence[128];
	unsigned int exit_len;
} cmd_info_t;


#define PANEL_MIPI_DEV	"/dev/panel_mipi"
#define PANEL_RGB_DEV	"/dev/panel_rgb"
#define PANEL_SPI_DEV	"/dev/panel_spi"
#define PANEL_MCU_DEV	"/dev/panel_mcu"

#define PANEL_IOC_MAGIC 'p'

#define TS_PANEL_SET_DEV_CFG	_IOW(PANEL_IOC_MAGIC, 0x01, combo_dev_cfg_t)
#define TS_PANEL_SET_CMD		_IOW(PANEL_IOC_MAGIC, 0x02, cmd_info_t)
#define TS_PANEL_ENABLE			_IO(PANEL_IOC_MAGIC, 0x03)
//#define TS_PANEL_GET_CMD		_IOWR(PANEL_IOC_MAGIC, 0x04, get_cmd_info_t)
//#define TS_PANEL_DISABLE      	_IO(PANEL_IOC_MAGIC, 0x05)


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

/* for spi panel, call this cmd before TS_PANEL_SET_CMD */
#define TS_PANEL_CFG_SPI	_IOW(PANEL_IOC_MAGIC, 0x20, struct panel_spi_cfg)


#if defined(__cplusplus)
}
#endif

#endif
