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
 * ts panel driver
 ***************************************************************************/

#include <linux/backlight.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>

#include <drm/drmP.h>
#include <drm/drm_crtc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>

#include <video/display_timing.h>
#include <video/mipi_display.h>
#include <linux/of_device.h>
#include <video/of_display_timing.h>
#include <linux/of_graph.h>
#include <video/videomode.h>
#include <linux/fs.h>

#include <uapi/drm/ts_drm.h>
#include "../ts/ts_virt_enc_con.h"
#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
#include "../ts/nemadc_spi.h"
#endif

enum ts_panel_type {
	TS_PANEL_TYPE_MIPI = 0,
	TS_PANEL_TYPE_RGB,
	TS_PANEL_TYPE_SPI,
	TS_PANEL_TYPE_MCU,
	TS_PANEL_TYPE_MAX
};

char panel_name[TS_PANEL_TYPE_MAX][5] = {
	"mipi",
	"rgb",
	"spi",
	"mcu",
};

struct ts_panel;

struct cmd_ctrl_hdr {
	u8 dtype;	/* data type */
	u8 wait;	/* ms */
	u8 dlen;	/* payload len */
} __packed;

struct cmd_desc {
	struct cmd_ctrl_hdr dchdr;
	u8 *payload;
};

struct panel_cmds {
	u8 *buf;
	int blen;
	struct cmd_desc *cmds;
	int cmd_cnt;
};
struct panel_desc {
	const struct drm_display_mode *modes;
	unsigned int num_modes;
	const struct display_timing *timings;
	unsigned int num_timings;

	unsigned int bpc;

	/**
	 * @width: width (in millimeters) of the panel's active display area
	 * @height: height (in millimeters) of the panel's active display area
	 */
	struct {
		unsigned int width;
		unsigned int height;
	} size;

	/**
	 * @reset: the time (in milliseconds) indicates the delay time
	 *         after the panel to operate reset gpio
	 * @init: the time (in milliseconds) that it takes for the panel to
	 *           power on and dsi host can send command to panel
	 * @prepare: the time (in milliseconds) that it takes for the panel to
	 *           become ready and start receiving video data
	 * @enable: the time (in milliseconds) that it takes for the panel to
	 *          display the first valid frame after starting to receive
	 *          video data
	 * @disable: the time (in milliseconds) that it takes for the panel to
	 *           turn the display off (no content is visible)
	 * @unprepare: the time (in milliseconds) that it takes for the panel
	 *             to power itself down completely
	 */
	struct {
		unsigned int reset;
		unsigned int init;
		unsigned int prepare;
		unsigned int enable;
		unsigned int disable;
		unsigned int unprepare;
	} delay;

	u32 bus_format;
	u32 bus_flags;
	enum ts_panel_type type;
};

struct panel_simple {
	struct drm_panel base;
	struct mipi_dsi_device *dsi;
	bool prepared;
	bool enabled;
	bool power_invert;

	struct device *dev;
	struct panel_desc *desc;

	struct backlight_device *backlight;
	struct regulator *supply;
	struct i2c_adapter *ddc;

	struct gpio_desc *enable_gpio;
	struct gpio_desc *reset_gpio;
	int cmd_type;

	struct gpio_desc *spi_sdi_gpio;
	struct gpio_desc *spi_scl_gpio;
	struct gpio_desc *spi_cs_gpio;

	struct panel_cmds *on_cmds;
	struct panel_cmds *off_cmds;
	struct device_node *np_crtc;

	struct device* panel_dev;

	combo_dev_cfg_t combo_dev_cfg;
	cmd_info_t cmd_info;

	struct ts_panel *ts_panel;
#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
	struct nemadc_spi_cfg spicfg;
#endif
};

enum ts_cmd_type {
	CMD_TYPE_DEFAULT,
	CMD_TYPE_SPI,
	CMD_TYPE_MCU
};

enum MCU_IOCTL {
	MCU_WRCMD = 0,
	MCU_WRDATA,
	MCU_SETBYPASS,
};

struct ts_panel {
	dev_t devno;
	struct cdev cdev;
	struct class *class;
	struct panel_simple *panel[TS_PANEL_TYPE_MAX];
};

struct ts_panel g_ts_panel;

void __attribute__((unused)) osr_panel_hexdump(char *name, const char *buf, unsigned int len, bool flag)
{
	if (!flag)
		return;

	pr_err("***** %s begin *****\n", name);
	print_hex_dump(KERN_CONT, "", DUMP_PREFIX_OFFSET, 16, 1, buf, len, false);
	pr_err("***** %s end *****\n", name);
}

static void panel_simple_sleep(unsigned int msec)
{
	if (msec > 20)
		msleep(msec);
	else
		usleep_range(msec * 1000, (msec + 1) * 1000);
}

static inline int get_panel_type(const char *s)
{
	if (!s)
		return -EINVAL;

	if (strncmp(s, "mipi", 4) == 0)
		return TS_PANEL_TYPE_MIPI;
	else if (strncmp(s, "rgb", 3) == 0)
		return TS_PANEL_TYPE_RGB;
	else if (strncmp(s, "spi", 3) == 0)
		return TS_PANEL_TYPE_SPI;
	else if (strncmp(s, "mcu", 3) == 0)
		return TS_PANEL_TYPE_MCU;

	return -EINVAL;
}
static inline int get_panel_cmd_type(const char *s)
{
	if (!s)
		return -EINVAL;

	if (strncmp(s, "spi", 3) == 0)
		return CMD_TYPE_SPI;
	else if (strncmp(s, "mcu", 3) == 0)
		return CMD_TYPE_MCU;

	return CMD_TYPE_DEFAULT;
}

static inline struct panel_simple *to_panel_simple(struct drm_panel *panel)
{
	return container_of(panel, struct panel_simple, base);
}

static void panel_simple_cmds_cleanup(struct panel_simple *p)
{
	if (p->on_cmds) {
		kfree(p->on_cmds->buf);
		kfree(p->on_cmds->cmds);
	}

	if (p->off_cmds) {
		kfree(p->off_cmds->buf);
		kfree(p->off_cmds->cmds);
	}
}

static int panel_simple_parse_cmds(struct device *dev,
				   const u8 *data, int blen,
				   struct panel_cmds *pcmds)
{
	unsigned int len;
	char *buf, *bp;
	struct cmd_ctrl_hdr *dchdr;
	int i, cnt;

	if (!pcmds)
		return -EINVAL;

	buf = kmemdup(data, blen, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	/* scan init commands */
	bp = buf;
	len = blen;
	cnt = 0;
	while (len > sizeof(*dchdr)) {
		dchdr = (struct cmd_ctrl_hdr *)bp;
		if (dchdr->dlen > len) {
			dev_err(dev, "%s: error, len=%d", __func__,
				dchdr->dlen);
			return -EINVAL;
		}

		bp += sizeof(*dchdr);
		len -= sizeof(*dchdr);
		bp += dchdr->dlen;
		len -= dchdr->dlen;
		cnt++;
	}

	if (len != 0) {
		dev_err(dev, "%s: dcs_cmd=%x len=%d error!",
			__func__, buf[0], blen);
		kfree(buf);
		return -EINVAL;
	}

	pcmds->cmds = kcalloc(cnt, sizeof(struct cmd_desc), GFP_KERNEL);
	if (!pcmds->cmds) {
		kfree(buf);
		return -ENOMEM;
	}

	pcmds->cmd_cnt = cnt;
	pcmds->buf = buf;
	pcmds->blen = blen;

	bp = buf;
	len = blen;
	for (i = 0; i < cnt; i++) {
		dchdr = (struct cmd_ctrl_hdr *)bp;
		len -= sizeof(*dchdr);
		bp += sizeof(*dchdr);
		pcmds->cmds[i].dchdr = *dchdr;
		pcmds->cmds[i].payload = bp;
		bp += dchdr->dlen;
		len -= dchdr->dlen;
	}

	return 0;
}

__attribute__((unused)) static void panel_simple_spi_write_cmd(
	struct panel_simple *panel, u8 type, int value)
{
	int i;

	gpiod_direction_output(panel->spi_cs_gpio, 0);

	if (type == 0)
		value &= (~(1 << 8));
	else
		value |= (1 << 8);

	for (i = 0; i < 9; i++) {
		if (value & 0x100)
			gpiod_direction_output(panel->spi_sdi_gpio, 1);
		else
			gpiod_direction_output(panel->spi_sdi_gpio, 0);

		gpiod_direction_output(panel->spi_scl_gpio, 0);
		udelay(10);
		gpiod_direction_output(panel->spi_scl_gpio, 1);
		value <<= 1;
		udelay(10);
	}

	gpiod_direction_output(panel->spi_cs_gpio, 1);
}

#if 0
static int panel_simple_mcu_send_cmds(struct panel_simple *panel,
				      struct panel_cmds *cmds)
{
	int i;

	if (!cmds)
		return -EINVAL;

	ts_drm_crtc_send_mcu_cmd(panel->base.drm,
				       panel->np_crtc, MCU_SETBYPASS, 1);
	for (i = 0; i < cmds->cmd_cnt; i++) {
		struct cmd_desc *cmd = &cmds->cmds[i];
		u32 value = 0;

		value = cmd->payload[0];
		ts_drm_crtc_send_mcu_cmd(panel->base.drm, panel->np_crtc,
					       cmd->dchdr.dtype, value);
		if (cmd->dchdr.wait)
			panel_simple_sleep(cmd->dchdr.wait);
	}
	ts_drm_crtc_send_mcu_cmd(panel->base.drm,
				       panel->np_crtc, MCU_SETBYPASS, 0);

	return 0;
}
#endif

 __attribute__((unused)) static int  panel_simple_spi_send_cmds(
	struct panel_simple *panel, struct panel_cmds *cmds)
{
	int i;

	if (!cmds)
		return -EINVAL;

	for (i = 0; i < cmds->cmd_cnt; i++) {
		struct cmd_desc *cmd = &cmds->cmds[i];
		int value = 0;

		if (cmd->dchdr.dlen == 2)
			value = (cmd->payload[0] << 8) | cmd->payload[1];
		else
			value = cmd->payload[0];
		panel_simple_spi_write_cmd(panel, cmd->dchdr.dtype, value);

		if (cmd->dchdr.wait)
			panel_simple_sleep(cmd->dchdr.wait);
	}

	return 0;
}

/*
 * dtype:01, write; 02, read(not support, reserve for future)
 * wait: delay ms
 * dlen: payload len
 * payload:
 * 		C/D: 0, command; 1, data
 * 		value: write value to spi
 * 		C/D:
 * 		value:
 * 		......
 */
static void panel_simple_spi_write_cmd_ts(struct panel_simple *panel,
				       struct cmd_desc *cmd)
{
	int i;
	struct cmd_ctrl_hdr *dchdr;
	u8 type;
	int byte;
	int value;

	dchdr = &cmd->dchdr;
	if (dchdr->dlen & 0x01) {
		pr_err("%s Invalid data length %d\n", __func__, dchdr->dlen);
		return;
	}

	gpiod_direction_output(panel->spi_cs_gpio, 0);

	for (byte = 0; byte < dchdr->dlen; byte += 2) {
		type = cmd->payload[byte];
		value = cmd->payload[byte + 1];
		if (type == 0)
			value &= (~(1 << 8));
		else
			value |= (1 << 8);

		for (i = 0; i < 9; i++) {
			if (value & 0x100)
				gpiod_direction_output(panel->spi_sdi_gpio, 1);
			else
				gpiod_direction_output(panel->spi_sdi_gpio, 0);

			gpiod_direction_output(panel->spi_scl_gpio, 0);
			udelay(10);
			gpiod_direction_output(panel->spi_scl_gpio, 1);
			value <<= 1;
			udelay(10);
		}
	}

	gpiod_direction_output(panel->spi_cs_gpio, 1);
}


static int panel_simple_spi_send_cmds_ts(struct panel_simple *panel,
				      struct panel_cmds *cmds)
{
	int i;

	if (!cmds)
		return -EINVAL;

	for (i = 0; i < cmds->cmd_cnt; i++) {
		struct cmd_desc *cmd = &cmds->cmds[i];

		panel_simple_spi_write_cmd_ts(panel, cmd);

		if (cmd->dchdr.wait)
			panel_simple_sleep(cmd->dchdr.wait);
	}

	return 0;
}

#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
static void panel_simple_spi_lcd_write_cmd(struct panel_simple *panel,
				       struct cmd_desc *cmd)
{
	struct cmd_ctrl_hdr *dchdr;
	u8 type;
	int byte;
	bool is_cmd;
	int value;

	dchdr = &cmd->dchdr;
	if (dchdr->dlen & 0x01) {
		pr_err("%s Invalid data length %d\n", __func__, dchdr->dlen);
		return;
	}

	for (byte = 0; byte < dchdr->dlen; byte += 2) {
		type = cmd->payload[byte];
		value = cmd->payload[byte + 1];
		if (type == 0)
			is_cmd = true;
		else
			is_cmd = false;

		nemadc_spi_out(is_cmd, value);
	}
}

static int panel_simple_spi_lcd_send_cmds(struct panel_simple *panel,
				      struct panel_cmds *cmds)
{
	int i;

	if (!cmds)
		return -EINVAL;

	for (i = 0; i < cmds->cmd_cnt; i++) {
		struct cmd_desc *cmd = &cmds->cmds[i];

		panel_simple_spi_lcd_write_cmd(panel, cmd);

		if (cmd->dchdr.wait)
			panel_simple_sleep(cmd->dchdr.wait);
	}
	return 0;
}
#endif

#if IS_ENABLED(CONFIG_DRM_MIPI_DSI)
static int panel_simple_dsi_send_cmds(struct panel_simple *panel,
				      struct panel_cmds *cmds)
{
	struct mipi_dsi_device *dsi = panel->dsi;
	int i, err;

	ssize_t err1 __maybe_unused;
	char id[3] __maybe_unused;

	if (!cmds)
		return -EINVAL;

	for (i = 0; i < cmds->cmd_cnt; i++) {
		struct cmd_desc *cmd = &cmds->cmds[i];

		switch (cmd->dchdr.dtype) {
		case MIPI_DSI_GENERIC_SHORT_WRITE_0_PARAM:
		case MIPI_DSI_GENERIC_SHORT_WRITE_1_PARAM:
		case MIPI_DSI_GENERIC_SHORT_WRITE_2_PARAM:
		case MIPI_DSI_GENERIC_LONG_WRITE:
			err = mipi_dsi_generic_write(dsi, cmd->payload,
						     cmd->dchdr.dlen);
			break;
		case MIPI_DSI_DCS_SHORT_WRITE:
		case MIPI_DSI_DCS_SHORT_WRITE_PARAM:
		case MIPI_DSI_DCS_LONG_WRITE:
			err = mipi_dsi_dcs_write_buffer(dsi, cmd->payload,
							cmd->dchdr.dlen);
			break;
		default:
			return -EINVAL;
		}

		if (err < 0)
			dev_err(panel->dev, "failed to write dcs cmd: %d\n",
				err);

		if (cmd->dchdr.wait)
			panel_simple_sleep(cmd->dchdr.wait);
	}

	#if 0
	err1 = mipi_dsi_dcs_read(dsi, MIPI_DCS_GET_DISPLAY_ID, id,
				sizeof(id));
	if (err1 <= 0) {
		if (err1 == 0)
			pr_info("%s no data\n", __func__);
		else
			pr_info("%s read error\n", __func__);
	}
	pr_info("%s read id %x %x %x\n", __func__, id[0], id[1], id[2]);
	#endif

	return 0;
}
#else
static inline int panel_simple_dsi_send_cmds(struct panel_simple *panel,
					     struct panel_cmds *cmds)
{
	return -EINVAL;
}
#endif

static int panel_simple_get_cmds(struct panel_simple *panel)
{
	const void *data;
	int len;
	int err;

	data = of_get_property(panel->dev->of_node, "panel-init-sequence",
			       &len);
	if (data) {
		panel->on_cmds = devm_kzalloc(panel->dev,
					      sizeof(*panel->on_cmds),
					      GFP_KERNEL);
		if (!panel->on_cmds)
			return -ENOMEM;

		err = panel_simple_parse_cmds(panel->dev, data, len,
					      panel->on_cmds);
		if (err) {
			dev_err(panel->dev, "failed to parse panel init sequence\n");
			return err;
		}
	}

	data = of_get_property(panel->dev->of_node, "panel-exit-sequence",
			       &len);
	if (data) {
		panel->off_cmds = devm_kzalloc(panel->dev,
					       sizeof(*panel->off_cmds),
					       GFP_KERNEL);
		if (!panel->off_cmds)
			return -ENOMEM;

		err = panel_simple_parse_cmds(panel->dev, data, len,
					      panel->off_cmds);
		if (err) {
			dev_err(panel->dev, "failed to parse panel exit sequence\n");
			return err;
		}
	}
	return 0;
}

static int panel_simple_get_fixed_modes(struct panel_simple *panel)
{
	struct drm_connector *connector = panel->base.connector;
	struct drm_device *drm = panel->base.drm;
	struct drm_display_mode *mode;
	unsigned int i, num = 0;

	if (!panel->desc)
		return 0;

	for (i = 0; i < panel->desc->num_timings; i++) {
		const struct display_timing *dt = &panel->desc->timings[i];
		struct videomode vm;
		videomode_from_timing(dt, &vm);
		mode = drm_mode_create(drm);
		if (!mode) {
			dev_err(drm->dev, "failed to add mode %ux%u\n",
				dt->hactive.typ, dt->vactive.typ);
			continue;
		}

		drm_display_mode_from_videomode(&vm, mode);

		mode->type |= DRM_MODE_TYPE_DRIVER;

		if (panel->desc->num_timings == 1)
			mode->type |= DRM_MODE_TYPE_PREFERRED;

		drm_mode_probed_add(connector, mode);
		num++;
	}

	for (i = 0; i < panel->desc->num_modes; i++) {
		const struct drm_display_mode *m = &panel->desc->modes[i];

		mode = drm_mode_duplicate(drm, m);
		if (!mode) {
			dev_err(drm->dev, "failed to add mode %ux%u@%u\n",
				m->hdisplay, m->vdisplay, m->vrefresh);
			continue;
		}

		mode->type |= DRM_MODE_TYPE_DRIVER;

		if (panel->desc->num_modes == 1)
			mode->type |= DRM_MODE_TYPE_PREFERRED;

		drm_mode_set_name(mode);

		drm_mode_probed_add(connector, mode);
		num++;
	}

	connector->display_info.bpc = panel->desc->bpc;
	connector->display_info.width_mm = panel->desc->size.width;
	connector->display_info.height_mm = panel->desc->size.height;
	if (panel->desc->bus_format)
		drm_display_info_set_bus_formats(&connector->display_info,
						 &panel->desc->bus_format, 1);
	connector->display_info.bus_flags = panel->desc->bus_flags;

	return num;
}

static int panel_simple_of_get_native_mode(struct panel_simple *panel)
{
	struct drm_connector *connector = panel->base.connector;
	struct drm_device *drm = panel->base.drm;
	struct drm_display_mode *mode;
	struct device_node *timings_np;
	int ret;

	timings_np = of_get_child_by_name(panel->dev->of_node,
					  "display-timings");
	if (!timings_np) {
		dev_dbg(panel->dev, "failed to find display-timings node\n");
		return 0;
	}

	of_node_put(timings_np);
	mode = drm_mode_create(drm);
	if (!mode)
		return 0;

	ret = of_get_drm_display_mode(panel->dev->of_node, mode, NULL,
				      OF_USE_NATIVE_MODE);
	if (ret) {
		dev_dbg(panel->dev, "failed to find dts display timings\n");
		drm_mode_destroy(drm, mode);
		return 0;
	}

	drm_mode_set_name(mode);
	mode->type |= DRM_MODE_TYPE_PREFERRED;
	drm_mode_probed_add(connector, mode);

	return 1;
}

static int panel_simple_regulator_enable(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);
	int err = 0;

	if (p->power_invert) {
		if (regulator_is_enabled(p->supply) > 0)
			regulator_disable(p->supply);
	} else {
		err = regulator_enable(p->supply);
		if (err < 0) {
			dev_err(panel->dev, "failed to enable supply: %d\n",
				err);
			return err;
		}
	}

	return err;
}

static int panel_simple_regulator_disable(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);
	int err = 0;

	if (p->power_invert) {
		if (!regulator_is_enabled(p->supply)) {
			err = regulator_enable(p->supply);
			if (err < 0) {
				dev_err(panel->dev, "failed to enable supply: %d\n",
					err);
				return err;
			}
		}
	} else {
		regulator_disable(p->supply);
	}

	return err;
}

static int panel_simple_disable(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);

	if (!p->enabled)
		return 0;

	if (p->backlight) {
		p->backlight->props.power = FB_BLANK_POWERDOWN;
		p->backlight->props.state |= BL_CORE_FBBLANK;
		backlight_update_status(p->backlight);
	}

	if (p->desc && p->desc->delay.disable)
		panel_simple_sleep(p->desc->delay.disable);

	p->enabled = false;

	return 0;
}

static int panel_simple_unprepare(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);
	int err = 0;

	if (!p->prepared)
		return 0;

	if (p->off_cmds) {
		if (p->dsi)
			err = panel_simple_dsi_send_cmds(p, p->off_cmds);
		else if (p->cmd_type == CMD_TYPE_SPI)
			err = panel_simple_spi_send_cmds_ts(p, p->off_cmds);
		if (err)
			dev_err(p->dev, "failed to send off cmds\n");
	}

	if (p->reset_gpio)
		gpiod_direction_output(p->reset_gpio, 1);

	if (p->enable_gpio)
		gpiod_direction_output(p->enable_gpio, 0);

	panel_simple_regulator_disable(panel);

	if (p->desc && p->desc->delay.unprepare)
		panel_simple_sleep(p->desc->delay.unprepare);

	p->prepared = false;

	return 0;
}

static int panel_simple_prepare(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);
	cmd_info_t *cmd_info = &p->cmd_info;
	int err;

	if (p->prepared)
		return 0;

	p->desc->delay.prepare = p->combo_dev_cfg.delay.prepare;
	p->desc->delay.unprepare = p->combo_dev_cfg.delay.unprepare;
	p->desc->delay.enable = p->combo_dev_cfg.delay.enable;
	p->desc->delay.disable = p->combo_dev_cfg.delay.disable;
	p->desc->delay.init = p->combo_dev_cfg.delay.init;
	p->desc->delay.reset = p->combo_dev_cfg.delay.reset;
	p->desc->size.width = p->combo_dev_cfg.phy_size.width_mm;
	p->desc->size.height = p->combo_dev_cfg.phy_size.height_mm;

	if (cmd_info->init_len != 0) {
		p->on_cmds = devm_kzalloc(p->dev,sizeof(*p->on_cmds),GFP_KERNEL);
		if (!p->on_cmds)
			return -ENOMEM;
		err = panel_simple_parse_cmds(p->dev, cmd_info->init_sequence,
			cmd_info->init_len, p->on_cmds);
		if (err) {
			dev_err(p->dev, "failed to parse panel init sequence\n");
			return err;
		}
	}

	if (cmd_info->exit_len != 0) {
		p->off_cmds = devm_kzalloc(p->dev,sizeof(*p->off_cmds),GFP_KERNEL);
		if (!p->off_cmds)
			return -ENOMEM;
		err = panel_simple_parse_cmds(p->dev, cmd_info->exit_sequence,
			cmd_info->exit_len, p->off_cmds);
		if (err) {
			dev_err(p->dev, "failed to parse panel init sequence\n");
			return err;
		}
	}

	err = panel_simple_regulator_enable(panel);
	if (err < 0) {
		dev_err(panel->dev, "failed to enable supply: %d\n", err);
		return err;
	}

	if (p->enable_gpio)
		gpiod_direction_output(p->enable_gpio, 1);

	if (p->desc && p->desc->delay.prepare)
		panel_simple_sleep(p->desc->delay.prepare);

	if (p->reset_gpio)
		gpiod_direction_output(p->reset_gpio, 1);

	if (p->desc && p->desc->delay.reset)
		panel_simple_sleep(p->desc->delay.reset);

	if (p->reset_gpio)
		gpiod_direction_output(p->reset_gpio, 0);

	if (p->desc && p->desc->delay.init)
		panel_simple_sleep(p->desc->delay.init);

	if (p->on_cmds) {
		if (p->dsi) {
			err = panel_simple_dsi_send_cmds(p, p->on_cmds);
		} else if (p->cmd_type == CMD_TYPE_SPI) {
			/* rgb panel with spi config interface */
			pr_err("******%s %d\n", __func__, __LINE__);
			err = panel_simple_spi_send_cmds_ts(p, p->on_cmds);
#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
		} else if (p->desc->type == TS_PANEL_TYPE_SPI) {
			pr_err("******%s %d\n", __func__, __LINE__);
			/* spi lcd, use encoder spi interface to config and output image */
			nemadc_spi_config(&p->spicfg);
			err = panel_simple_spi_lcd_send_cmds(p, p->on_cmds);
#endif
		}
		if (err)
			dev_err(p->dev, "failed to send on cmds\n");
	}

	p->prepared = true;

	return 0;
}

static int panel_simple_enable(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);

	if (p->enabled)
		return 0;

	if (p->desc && p->desc->delay.enable)
		panel_simple_sleep(p->desc->delay.enable);

	if (p->backlight) {
		p->backlight->props.state &= ~BL_CORE_FBBLANK;
		p->backlight->props.power = FB_BLANK_UNBLANK;
		backlight_update_status(p->backlight);
	}

	p->enabled = true;

	return 0;
}

static int panel_simple_get_modes(struct drm_panel *panel)
{
	struct panel_simple *p = to_panel_simple(panel);
	combo_dev_cfg_t *combo_dev_cfg = &p->combo_dev_cfg;
	struct ts_video_mode *video_mode = &combo_dev_cfg->video_mode;
	struct ts_mipi_cfg *mipi_cfg = &combo_dev_cfg->mipi;
	int num = 0;

	//dump_stack();
	/* add device node plane modes */
	num += panel_simple_of_get_native_mode(p);
	if(video_mode->hactive != 0 && video_mode->vactive)
	{
		struct drm_connector *connector = p->base.connector;
		struct drm_display_mode *mode;
		struct drm_device *drm = p->base.drm;
		struct videomode vm = {
			.pixelclock = 	video_mode->pixelclock,
			.hactive = 		video_mode->hactive,
			.hfront_porch = video_mode->hfront_porch,
			.hback_porch =  video_mode->hback_porch,
			.hsync_len = 	video_mode->hsync,

			.vactive = 		video_mode->vactive,
			.vfront_porch = video_mode->vfront_porch,
			.vback_porch = 	video_mode->vback_porch,
			.vsync_len = 	video_mode->vsync_len,
			.flags = DISPLAY_FLAGS_HSYNC_HIGH | DISPLAY_FLAGS_VSYNC_HIGH
					| DISPLAY_FLAGS_DE_HIGH,
		};
		if (video_mode->hsync_polarity == TS_POLARITY_ACTIVE_LOW) {
			vm.flags |= DISPLAY_FLAGS_HSYNC_LOW;
			vm.flags &= (~DISPLAY_FLAGS_HSYNC_HIGH);
		}
		if (video_mode->vsync_polarity == TS_POLARITY_ACTIVE_LOW) {
			vm.flags |= DISPLAY_FLAGS_VSYNC_LOW;
			vm.flags &= (~DISPLAY_FLAGS_VSYNC_HIGH);
		}
		/*  DE always high
		if (video_mode->de_polarity == TS_POLARITY_ACTIVE_LOW) {
			pr_err("*********%s %d\n", __func__, __LINE__);
			vm.flags |= DISPLAY_FLAGS_DE_LOW;
			vm.flags &= (~DISPLAY_FLAGS_DE_HIGH);
		}
		*/

		mode = drm_mode_create(drm);
		drm_display_mode_from_videomode(&vm, mode);
		drm_mode_set_name(mode);
		mode->type |= DRM_MODE_TYPE_PREFERRED;
		if (p->desc->type == TS_PANEL_TYPE_MIPI)
			mode->private_flags = mipi_cfg->force_lane_speed;
		if (connector != NULL)
			drm_mode_probed_add(connector, mode);
		num ++;
	}
	/* add hard-coded panel modes */
	num += panel_simple_get_fixed_modes(p);

	/* probe EDID if a DDC bus is available */
	if (p->ddc) {
		struct edid *edid = drm_get_edid(panel->connector, p->ddc);

		drm_mode_connector_update_edid_property(panel->connector, edid);
		if (edid) {
			num += drm_add_edid_modes(panel->connector, edid);
			kfree(edid);
		}
	}

	return num;
}

static int panel_simple_get_timings(struct drm_panel *panel,
				    unsigned int num_timings,
				    struct display_timing *timings)
{
	struct panel_simple *p = to_panel_simple(panel);
	unsigned int i;

	if (!p->desc)
		return 0;

	if (p->desc->num_timings < num_timings)
		num_timings = p->desc->num_timings;

	if (timings)
		for (i = 0; i < num_timings; i++)
			timings[i] = p->desc->timings[i];

	return p->desc->num_timings;
}

static const struct drm_panel_funcs panel_simple_funcs = {
	.disable = panel_simple_disable,
	.unprepare = panel_simple_unprepare,
	.prepare = panel_simple_prepare,
	.enable = panel_simple_enable,
	.get_modes = panel_simple_get_modes,
	.get_timings = panel_simple_get_timings,
};

static int dcs_bl_update_status(struct backlight_device *bl)
{
	struct panel_simple *p = bl_get_data(bl);
	struct mipi_dsi_device *dsi = p->dsi;
	int ret;

	if (!p->prepared)
		return 0;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_set_display_brightness(dsi, bl->props.brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return 0;
}

static int dcs_bl_get_brightness(struct backlight_device *bl)
{
	struct panel_simple *p = bl_get_data(bl);
	struct mipi_dsi_device *dsi = p->dsi;
	u16 brightness = bl->props.brightness;
	int ret;

	if (!p->prepared)
		return 0;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_get_display_brightness(dsi, &brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return brightness & 0xff;
}

static const struct backlight_ops dcs_bl_ops = {
	.update_status = dcs_bl_update_status,
	.get_brightness = dcs_bl_get_brightness,
};

int panel_open(struct inode *inode, struct file *file)
{
	int ret = 0;
	int minor = iminor(inode);
	struct cdev *cdev = inode->i_cdev;
	struct ts_panel *ts_panel;
	struct panel_simple *panel;

	ts_panel = container_of(cdev, struct ts_panel, cdev);

	if (minor >= TS_PANEL_TYPE_MAX) {
		ret = -1; goto err;
	}
	panel = ts_panel->panel[minor];
	if (!panel) {
		ret = -2; goto err;
	}

	file->private_data = panel;

	return 0;
err:
	DRM_ERROR("%s failed %d\n", __func__, ret);
	return ret;
}


#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
static void panel_2_nemadc_spi(struct panel_spi_cfg *panel,
	struct nemadc_spi_cfg *nemadc)
{
	switch (panel->inf) {
	case PANEL_SPI_3_LINE:
	case PANEL_SPI_4_LINE:
		nemadc->inf = panel->inf;
		break;
	default:
		pr_err("%s panel inf %x error\n", __func__, panel->inf);
		break;
	}

	switch (panel->fmt) {
		case PANEL_SPI_OUT_RGB111_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB111_OPT0;
			break;
		case PANEL_SPI_OUT_RGB111_OPT1:
			nemadc->fmt = NEMADC_SPI_OUT_RGB111_OPT1;
			break;
		case PANEL_SPI_OUT_RGB111_OPT2:
			nemadc->fmt = NEMADC_SPI_OUT_RGB111_OPT2;
			break;
		case PANEL_SPI_OUT_RGB111_OPT3:
			nemadc->fmt = NEMADC_SPI_OUT_RGB111_OPT3;
			break;
		case PANEL_SPI_OUT_RGB111_OPT4:
			nemadc->fmt = NEMADC_SPI_OUT_RGB111_OPT4;
			break;
		case PANEL_SPI_OUT_RGB332_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB332_OPT0;
			break;
		case PANEL_SPI_OUT_RGB444_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB444_OPT0;
			break;
		case PANEL_SPI_OUT_RGB565_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB565_OPT0;
			break;
		case PANEL_SPI_OUT_RGB666_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB666_OPT0;
			break;
		case PANEL_SPI_OUT_RGB888_OPT0:
			nemadc->fmt = NEMADC_SPI_OUT_RGB888_OPT0;
			break;
	}
}
#endif

static long panel_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int ret = 0;
	struct panel_simple *panel = (struct panel_simple *)file->private_data;
#ifdef CONFIG_DRM_TS_DW_MIPI_DSI
	struct mipi_dsi_device *dsi = panel->dsi;
	struct ts_mipi_cfg *mipi;
#endif
#if defined(CONFIG_DRM_TS_DW_MIPI_DSI) || defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
	struct drm_connector *connector = panel->base.connector;
#endif
#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
	struct panel_spi_cfg panel_spi_cfg;
#endif

	if (!panel) {
		ret = -1; goto err;
	}
	switch (cmd) {
		case TS_PANEL_SET_DEV_CFG:
			ret = copy_from_user((void *)&panel->combo_dev_cfg,
				(int __user *)arg, sizeof(combo_dev_cfg_t));
			if (ret) {
					ret = -2; goto err;
			}
			break;
		case TS_PANEL_SET_CMD:
			ret = copy_from_user((void *)&panel->cmd_info, (int __user *)arg,
				sizeof(cmd_info_t));
			if (ret) {
					ret = -3; goto err;
			}
			break;
		case TS_PANEL_ENABLE:
#ifdef CONFIG_DRM_TS_DW_MIPI_DSI
			if ((panel->desc->type == TS_PANEL_TYPE_MIPI) &&
				(!connector)) {
				mipi = &panel->combo_dev_cfg.mipi;
				dsi->mode_flags = mipi->mode_flags;
				dsi->format = mipi->format;
				dsi->lanes = mipi->lane_num;
				dsi->force_lane_speed = mipi->force_lane_speed;
				ret = mipi_dsi_attach(dsi);
				if (ret) {
					drm_panel_remove(&panel->base);
					ret = -3; goto err;
				}
			}
#endif
#ifdef CONFIG_DRM_TS_VIRT_ENC_CONN
			if (((panel->desc->type == TS_PANEL_TYPE_RGB)
				|| (panel->desc->type == TS_PANEL_TYPE_SPI)
				|| (panel->desc->type == TS_PANEL_TYPE_MCU))
				&& (!connector)) {
				ret = ts_virt_attach_panel(&panel->base);
				if (ret) {
					drm_panel_remove(&panel->base);
					ret = -4; goto err;
				}
			}
#endif
			break;
#if defined(CONFIG_DRM_NEMADC_SPI) && defined(CONFIG_DRM_TS_VIRT_ENC_CONN)
		case TS_PANEL_CFG_SPI:
			ret = copy_from_user((void *)&panel_spi_cfg, (int __user *)arg,
				sizeof(struct panel_spi_cfg));
			if (ret) {
				ret = -5; goto err;
			}
			panel_2_nemadc_spi(&panel_spi_cfg, &panel->spicfg);
			break;
#endif
		default:
			ret = -6;
			DRM_ERROR("unkown cmd %x\n", cmd);
			break;
	}

	return 0;
err:
	DRM_ERROR("%s ioctl failed %d\n", __func__, ret);
	return ret;
}
static const struct file_operations panel_fops = {
	.owner = THIS_MODULE,
	.open = panel_open,
	.unlocked_ioctl = panel_ioctl,
	.compat_ioctl = panel_ioctl,
};

static int panel_simple_device_node_init(struct panel_simple *panel)
{
	char type_str[16];


	snprintf(type_str, sizeof(type_str), "panel_%s",
		panel_name[panel->desc->type]);
	panel->panel_dev = device_create(g_ts_panel.class, NULL,
		MKDEV(MAJOR(g_ts_panel.devno), panel->desc->type), NULL, type_str);
	if (IS_ERR(panel->panel_dev)) {
		DRM_ERROR("failed to create panel device\n");
		return -1;
	}

	return 0;
}

static int panel_simple_device_node_remove(struct panel_simple *panel)
{
	device_destroy(g_ts_panel.class,
		MKDEV(MAJOR(g_ts_panel.devno), panel->desc->type));
	return 0;
}


static int panel_simple_probe(struct device *dev, const struct panel_desc *desc)
{
	struct device_node *backlight, *ddc;
	struct panel_simple *panel;
	struct panel_desc *of_desc;
	const char *cmd_type;
	const char *str;
//	u32 val;
	int err;

	panel = devm_kzalloc(dev, sizeof(*panel), GFP_KERNEL);
	if (!panel) {
		dev_err(dev, "failed to alloc panel\n");
		return -ENOMEM;
	}

	if (!desc)
		of_desc = devm_kzalloc(dev, sizeof(*of_desc), GFP_KERNEL);
	else
		of_desc = devm_kmemdup(dev, desc, sizeof(*of_desc), GFP_KERNEL);
#if 0
	/* recommended to configure display parameters via ioctl, not dts */
	if (!of_property_read_u32(dev->of_node, "bus-format", &val))
		of_desc->bus_format = val;
	if (!of_property_read_u32(dev->of_node, "bpc", &val))
		of_desc->bpc = val;
	if (!of_property_read_u32(dev->of_node, "prepare-delay-ms", &val))
		of_desc->delay.prepare = val;
	if (!of_property_read_u32(dev->of_node, "enable-delay-ms", &val))
		of_desc->delay.enable = val;
	if (!of_property_read_u32(dev->of_node, "disable-delay-ms", &val))
		of_desc->delay.disable = val;
	if (!of_property_read_u32(dev->of_node, "unprepare-delay-ms", &val))
		of_desc->delay.unprepare = val;
	if (!of_property_read_u32(dev->of_node, "reset-delay-ms", &val))
		of_desc->delay.reset = val;
	if (!of_property_read_u32(dev->of_node, "init-delay-ms", &val))
		of_desc->delay.init = val;
	if (!of_property_read_u32(dev->of_node, "width-mm", &val))
		of_desc->size.width = val;
	if (!of_property_read_u32(dev->of_node, "height-mm", &val))
		of_desc->size.height = val;
#endif

	if (!of_property_read_string(dev->of_node, "type", &str)) {
		of_desc->type =  get_panel_type(str);
		if (of_desc->type < 0) {
			dev_err(dev, "failed to get panel type %s\n", str);
			return err;
		}
	}

	panel->enabled = false;
	panel->prepared = false;
	panel->desc = of_desc;
	panel->dev = dev;

	err = panel_simple_get_cmds(panel);
	if (err) {
		dev_err(dev, "failed to get init cmd: %d\n", err);
		return err;
	}
	panel->supply = devm_regulator_get(dev, "power");
	if (IS_ERR(panel->supply)) {
		err = PTR_ERR(panel->supply);
		dev_err(dev, "failed to get power regulator: %d\n", err);
		return err;
	}

	panel->enable_gpio = devm_gpiod_get_optional(dev, "enable", 0);
	if (IS_ERR(panel->enable_gpio)) {
		err = PTR_ERR(panel->enable_gpio);
		dev_err(dev, "failed to request enable GPIO: %d\n", err);
		return err;
	}

	panel->reset_gpio = devm_gpiod_get_optional(dev, "reset", 0);
	if (IS_ERR(panel->reset_gpio)) {
		err = PTR_ERR(panel->reset_gpio);
		dev_err(dev, "failed to request reset GPIO: %d\n", err);
		return err;
	}

	if (of_property_read_string(dev->of_node, "ts,cmd-type",
				    &cmd_type))
		panel->cmd_type = CMD_TYPE_DEFAULT;
	else
		panel->cmd_type = get_panel_cmd_type(cmd_type);

	if (panel->cmd_type == CMD_TYPE_SPI) {
		panel->spi_sdi_gpio =
				devm_gpiod_get_optional(dev, "spi-sdi", 0);
		if (IS_ERR(panel->spi_sdi_gpio)) {
			err = PTR_ERR(panel->spi_sdi_gpio);
			dev_err(dev, "failed to request spi_sdi: %d\n", err);
			return err;
		}

		panel->spi_scl_gpio =
				devm_gpiod_get_optional(dev, "spi-scl", 0);
		if (IS_ERR(panel->spi_scl_gpio)) {
			err = PTR_ERR(panel->spi_scl_gpio);
			dev_err(dev, "failed to request spi_scl: %d\n", err);
			return err;
		}

		panel->spi_cs_gpio = devm_gpiod_get_optional(dev, "spi-cs", 0);
		if (IS_ERR(panel->spi_cs_gpio)) {
			err = PTR_ERR(panel->spi_cs_gpio);
			dev_err(dev, "failed to request spi_cs: %d\n", err);
			return err;
		}
		gpiod_direction_output(panel->spi_cs_gpio, 1);
		gpiod_direction_output(panel->spi_sdi_gpio, 1);
		gpiod_direction_output(panel->spi_scl_gpio, 1);
	} else if (panel->cmd_type == CMD_TYPE_MCU) {
		#if 0
		struct device_node *port, *endpoint;
		struct device_node *np;

		port = of_graph_get_port_by_id(dev->of_node, 0);
		if (port) {
			endpoint = of_get_next_child(port, NULL);
			/* get connect device node */
			np = of_graph_get_remote_port_parent(endpoint);

			port = of_graph_get_port_by_id(np, 0);
			if (port) {
				endpoint = of_get_next_child(port, NULL);
				/* get crtc device node */
				np = of_graph_get_remote_port_parent(endpoint);
				panel->np_crtc = np;
			}
		}
		#endif
	}
	panel->power_invert =
			of_property_read_bool(dev->of_node, "power-invert");

	backlight = of_parse_phandle(dev->of_node, "backlight", 0);
	if (backlight) {
		panel->backlight = of_find_backlight_by_node(backlight);
		of_node_put(backlight);

		if (!panel->backlight) {
			err = -EPROBE_DEFER;
			dev_err(dev, "failed to find backlight: %d\n", err);
			return err;
		}
	}

	ddc = of_parse_phandle(dev->of_node, "ddc-i2c-bus", 0);
	if (ddc) {
		panel->ddc = of_find_i2c_adapter_by_node(ddc);
		of_node_put(ddc);

		if (!panel->ddc) {
			err = -EPROBE_DEFER;
			dev_err(dev, "failed to find ddc-i2c-bus: %d\n", err);
			goto free_backlight;
		}
	}

	// zhc add test
	err = panel_simple_device_node_init(panel);
	if (err) {
		dev_err(dev, "panel_simple_device_node_init() err %d\n", err);
		return err;
	}

	drm_panel_init(&panel->base);
	panel->base.dev = dev;
	panel->base.funcs = &panel_simple_funcs;

	err = drm_panel_add(&panel->base);
	if (err < 0) {
		dev_err(dev, "failed to add panel %d\n", err);
		goto free_ddc;
	}

	panel->ts_panel = &g_ts_panel;
	dev_set_drvdata(dev, panel);
	g_ts_panel.panel[panel->desc->type] = panel;

	pr_debug("%s done\n", __func__);
	return 0;

free_ddc:
	if (panel->ddc)
		put_device(&panel->ddc->dev);
free_backlight:
	if (panel->backlight)
		put_device(&panel->backlight->dev);

	return err;
}

static int panel_simple_remove(struct device *dev)
{
	struct panel_simple *panel = dev_get_drvdata(dev);

	panel_simple_device_node_remove(panel);

	drm_panel_detach(&panel->base);
	drm_panel_remove(&panel->base);

	panel_simple_disable(&panel->base);
	panel_simple_unprepare(&panel->base);

	if (panel->ddc)
		put_device(&panel->ddc->dev);

	if (panel->backlight)
		put_device(&panel->backlight->dev);

	panel_simple_cmds_cleanup(panel);

	return 0;
}

static void panel_simple_shutdown(struct device *dev)
{
	struct panel_simple *panel = dev_get_drvdata(dev);

	panel_simple_disable(&panel->base);

	if (panel->prepared) {
		if (panel->reset_gpio)
			gpiod_direction_output(panel->reset_gpio, 1);

		if (panel->enable_gpio)
			gpiod_direction_output(panel->enable_gpio, 0);

		panel_simple_regulator_disable(&panel->base);
	}
}

static const struct of_device_id platform_of_match[] = {
	{
		.compatible = "simple-panel",
		.data = NULL,
	}, {
		/* sentinel */
	}
};
MODULE_DEVICE_TABLE(of, platform_of_match);

static int panel_simple_platform_probe(struct platform_device *pdev)
{
	const struct of_device_id *id;

	id = of_match_node(platform_of_match, pdev->dev.of_node);
	if (!id)
		return -ENODEV;

	return panel_simple_probe(&pdev->dev, id->data);
}

static int panel_simple_platform_remove(struct platform_device *pdev)
{
	return panel_simple_remove(&pdev->dev);
}

static void panel_simple_platform_shutdown(struct platform_device *pdev)
{
	panel_simple_shutdown(&pdev->dev);
}

static struct platform_driver panel_simple_platform_driver = {
	.driver = {
		.name = "panel-simple",
		.of_match_table = platform_of_match,
	},
	.probe = panel_simple_platform_probe,
	.remove = panel_simple_platform_remove,
	.shutdown = panel_simple_platform_shutdown,
};

struct panel_desc_dsi {
	struct panel_desc desc;

	unsigned long flags;
	enum mipi_dsi_pixel_format format;
	unsigned int lanes;
};

static const struct of_device_id dsi_of_match[] = {
	{
		.compatible = "simple-panel-dsi-ts",
		.data = NULL
	}, {
		/* sentinel */
	}
};
MODULE_DEVICE_TABLE(of, dsi_of_match);

static int panel_simple_dsi_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct panel_simple *panel;
	const struct panel_desc_dsi *desc;
	const struct of_device_id *id;
	const struct panel_desc *pdesc;
	int err;

	id = of_match_node(dsi_of_match, dev->of_node);
	if (!id) {
		dev_err(dev, "%s %d  no match\n", __func__, __LINE__);
		return -ENODEV;
	}

	desc = id->data;

	if (desc) {
		dsi->mode_flags = desc->flags;
		dsi->format = desc->format;
		dsi->lanes = desc->lanes;
		pdesc = &desc->desc;
	} else {
		pdesc = NULL;
	}

	err = panel_simple_probe(dev, pdesc);
	if (err < 0) {
		dev_err(dev, "%s %d simple probe err%d\n", __func__, __LINE__, err);
		return err;
	}

	panel = dev_get_drvdata(dev);
	panel->dsi = dsi;

	if (!panel->backlight) {
		struct backlight_properties props;

		memset(&props, 0, sizeof(props));
		props.type = BACKLIGHT_RAW;
		props.brightness = 255;
		props.max_brightness = 255;

		panel->backlight =
			devm_backlight_device_register(dev, "dcs-backlight",
						       dev, panel, &dcs_bl_ops,
						       &props);
		if (IS_ERR(panel->backlight)) {
			err = PTR_ERR(panel->backlight);
			dev_err(dev, "failed to register dcs backlight: %d\n",
				err);
			return err;
		}
	}

	return err;
}

static int panel_simple_dsi_remove(struct mipi_dsi_device *dsi)
{
	int err;

	err = mipi_dsi_detach(dsi);
	if (err < 0)
		dev_err(&dsi->dev, "failed to detach from DSI host: %d\n", err);

	return panel_simple_remove(&dsi->dev);
}

static void panel_simple_dsi_shutdown(struct mipi_dsi_device *dsi)
{
	panel_simple_shutdown(&dsi->dev);
}

static struct mipi_dsi_driver panel_simple_dsi_driver = {
	.driver = {
		.name = "panel-simple-dsi",
		.of_match_table = dsi_of_match,
	},
	.probe = panel_simple_dsi_probe,
	.remove = panel_simple_dsi_remove,
	.shutdown = panel_simple_dsi_shutdown,
};

static int __init panel_simple_init(void)
{
	int ret = 0;

	g_ts_panel.class = class_create(THIS_MODULE, "panel_class");
	if (IS_ERR(g_ts_panel.class)) {
		ret = -1; goto err;
	}

	ret = alloc_chrdev_region(&g_ts_panel.devno, 0, TS_PANEL_TYPE_MAX,
		"panel_dev");
	if (ret) {
		ret = -2; goto err;
	}

	cdev_init(&g_ts_panel.cdev, &panel_fops);
	g_ts_panel.cdev.owner = THIS_MODULE;
	ret = cdev_add(&g_ts_panel.cdev, g_ts_panel.devno,
		TS_PANEL_TYPE_MAX);
	if (ret) {
			ret = -4; goto err;
	}

	ret = platform_driver_register(&panel_simple_platform_driver);
	if (ret < 0) {
		ret = -2; goto err;
	}

	if (IS_ENABLED(CONFIG_DRM_MIPI_DSI)) {
		ret = mipi_dsi_driver_register(&panel_simple_dsi_driver);
		if (ret < 0){
			ret = -3; goto err;
		}
	}

	return 0;

err:
	DRM_ERROR("%s failed %d\n", __func__, ret);
	return ret;
}
module_init(panel_simple_init);

static void __exit panel_simple_exit(void)
{
	// 3 class
	class_destroy(g_ts_panel.class);
	// 2 cdev
	cdev_del(&g_ts_panel.cdev);
	// 1 devno
	unregister_chrdev_region(g_ts_panel.devno, TS_PANEL_TYPE_MAX);

	if (IS_ENABLED(CONFIG_DRM_MIPI_DSI))
		mipi_dsi_driver_unregister(&panel_simple_dsi_driver);

	platform_driver_unregister(&panel_simple_platform_driver);
}
module_exit(panel_simple_exit);

MODULE_AUTHOR("ts");
MODULE_DESCRIPTION("DRM Driver for Simple Panels");
MODULE_LICENSE("GPL and additional rights");