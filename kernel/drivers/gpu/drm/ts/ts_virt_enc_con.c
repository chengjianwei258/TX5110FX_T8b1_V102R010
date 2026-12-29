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
 * crtc connect ts_virt/spi/mcu panel directly, no real encoder and connector
 ***************************************************************************/

#include <drm/drmP.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_dp_helper.h>
#include <drm/drm_panel.h>
#include <drm/drm_of.h>

#include <linux/component.h>
#include <linux/of_device.h>
#include <linux/of_graph.h>
#include <linux/regmap.h>
#include <linux/mfd/syscon.h>
#include <linux/phy/phy.h>
#include <linux/gpio.h>

#include "ts_virt_enc_con.h"

struct ts_virt;

struct ts_virt_funcs {
	void (*enable)(struct ts_virt *ts_virt);
	void (*disable)(struct ts_virt *ts_virt);
};

struct ts_virt {
	struct device *dev;
	struct drm_panel *panel;
	struct drm_bridge *bridge;
	struct drm_connector connector;
	struct drm_encoder encoder;
	// struct phy *phy;
	// struct regmap *grf;
	// bool data_sync;
	const struct ts_virt_funcs *funcs;
};

struct ts_virt *g_ts_virt;

int ts_virt_attach_panel(struct drm_panel *panel)
{
	int ret = 0;

	if (!g_ts_virt || g_ts_virt->panel) {
		ret = -1; goto err;
	}

	g_ts_virt->panel = panel;

	ret = drm_panel_attach(g_ts_virt->panel, &g_ts_virt->connector);
	if (ret < 0) {
		DRM_ERROR("drm_panel_attach() err %d\n", ret);
		ret = -2; goto err;
	}

	return 0;
err:
	DRM_INFO("%s failed to attach panel: %d\n", __func__, ret);
	return ret;
}

int ts_virt_deattach_panel(void)
{

	if (!g_ts_virt)
		return -1;

	drm_panel_detach(g_ts_virt->panel);
	g_ts_virt->panel = NULL;
	return 0;
}

static inline struct ts_virt *connector_to_ts_virt(struct drm_connector *c)
{
	return container_of(c, struct ts_virt, connector);
}

static inline struct ts_virt *encoder_to_ts_virt(struct drm_encoder *e)
{
	return (struct ts_virt *)container_of(e, struct ts_virt, encoder);
}

static enum drm_connector_status
ts_virt_connector_detect(struct drm_connector *connector, bool force)
{
	return connector_status_connected;
}

static const struct drm_connector_funcs ts_virt_connector_funcs = {
	.dpms = drm_helper_connector_dpms,
	.detect = ts_virt_connector_detect,
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = drm_connector_cleanup,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static int ts_virt_connector_get_modes(struct drm_connector *connector)
{
	struct ts_virt *tsvirt = connector_to_ts_virt(connector);
	struct drm_panel *panel = tsvirt->panel;
	struct drm_display_mode *mode;
	int ret = 0;

	if (panel) {
		ret = drm_panel_get_modes(panel);
	} else {	/* add fixed mode fot small cma size */
		mode = drm_mode_create(connector->dev);
		if (!mode) {
			DRM_ERROR("Failed to create custom display mode\n");
			return ret;
		}
		mode->clock = 34; // 像素时钟 (KHz)
		mode->hdisplay = 16; // 宽度
		mode->vdisplay = 16; // 高度
		mode->hsync_start = mode->hdisplay + 2; // 水平同步开始
		mode->hsync_end = mode->hsync_start + 2; // 水平同步结束
		mode->htotal = mode->hsync_end + 2; // 水平总周期
		mode->vsync_start = mode->vdisplay + 2; // 垂直同步开始
		mode->vsync_end = mode->vsync_start + 2; // 垂直同步结束
		mode->vtotal = mode->vsync_end + 2; // 垂直总周期
		mode->vrefresh = 60; // 刷新率
		mode->type |= DRM_MODE_TYPE_PREFERRED;

		snprintf(mode->name, DRM_DISPLAY_MODE_LEN, "ts-custom-%dx%d",
			mode->hdisplay, mode->vdisplay);
		drm_mode_probed_add(connector, mode);
		ret++;
	}

	return ret;
}

static struct drm_encoder *
ts_virt_connector_best_encoder(struct drm_connector *connector)
{
	struct ts_virt *tsvirt = connector_to_ts_virt(connector);

	return &tsvirt->encoder;
}

static const
struct drm_connector_helper_funcs ts_virt_connector_helper_funcs = {
	.get_modes = ts_virt_connector_get_modes,
	.best_encoder = ts_virt_connector_best_encoder,
};

static void ts_virt_encoder_enable(struct drm_encoder *encoder)
{
	struct ts_virt *tsvirt = encoder_to_ts_virt(encoder);


	pinctrl_pm_select_default_state(tsvirt->dev);

	// if (ts_virt->funcs && ts_virt->funcs->enable)
	// 	ts_virt->funcs->enable(ts_virt);

	if (tsvirt->panel) {
		drm_panel_prepare(tsvirt->panel);
		drm_panel_enable(tsvirt->panel);
	}
}

static void ts_virt_encoder_disable(struct drm_encoder *encoder)
{
	struct ts_virt *tsvirt = encoder_to_ts_virt(encoder);

	if (tsvirt->panel) {
		drm_panel_disable(tsvirt->panel);
		drm_panel_unprepare(tsvirt->panel);
	}

	// if (ts_virt->funcs && ts_virt->funcs->disable)
	// 	ts_virt->funcs->disable(ts_virt);

	pinctrl_pm_select_sleep_state(tsvirt->dev);
}

static int
ts_virt_encoder_atomic_check(struct drm_encoder *encoder,
				   struct drm_crtc_state *crtc_state,
				   struct drm_connector_state *conn_state)
{
	return 0;
}

static const
struct drm_encoder_helper_funcs ts_virt_encoder_helper_funcs = {
	.enable = ts_virt_encoder_enable,
	.disable = ts_virt_encoder_disable,
	.atomic_check = ts_virt_encoder_atomic_check,
};

static const struct drm_encoder_funcs ts_virt_encoder_funcs = {
	.destroy = drm_encoder_cleanup,
};

static int ts_virt_bind(struct device *dev, struct device *master,
			     void *data)
{
	struct ts_virt *tsvirt = dev_get_drvdata(dev);
	struct drm_device *drm_dev = data;
	struct drm_encoder *encoder = &tsvirt->encoder;
	struct drm_connector *connector;
	int ret;

	// encoder->port = dev->of_node;
	encoder->possible_crtcs = drm_of_find_possible_crtcs(drm_dev,
							     dev->of_node);

	ret = drm_encoder_init(drm_dev, encoder, &ts_virt_encoder_funcs,
			       DRM_MODE_ENCODER_DPI, NULL);
	if (ret < 0) {
		DRM_DEV_ERROR(dev, "failed to initialize encoder: %d\n", ret);
		return ret;
	}

	drm_encoder_helper_add(encoder, &ts_virt_encoder_helper_funcs);

	connector = &tsvirt->connector;
	ret = drm_connector_init(drm_dev, connector,
					&ts_virt_connector_funcs,
					DRM_MODE_CONNECTOR_DPI);
	if (ret < 0) {
		DRM_DEV_ERROR(dev,
					"failed to initialize connector: %d\n",
					ret);
		goto err_free_encoder;
	}

	drm_connector_helper_add(connector,
					&ts_virt_connector_helper_funcs);

	ret = drm_mode_connector_attach_encoder(connector, encoder);
	if (ret < 0) {
		DRM_DEV_ERROR(dev,
					"failed to attach encoder: %d\n", ret);
		goto err_free_connector;
	}

	return 0;

err_free_connector:
	drm_connector_cleanup(connector);
err_free_encoder:
	drm_encoder_cleanup(encoder);
	return ret;
}

static void ts_virt_unbind(struct device *dev, struct device *master,
				void *data)
{
	struct ts_virt *tsvirt = dev_get_drvdata(dev);

	if (tsvirt->panel) {
		drm_panel_detach(tsvirt->panel);
		drm_connector_cleanup(&tsvirt->connector);
	}

	drm_encoder_cleanup(&tsvirt->encoder);
}

static const struct component_ops ts_virt_component_ops = {
	.bind = ts_virt_bind,
	.unbind = ts_virt_unbind,
};

static int ts_virt_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct ts_virt *tsvirt;

	tsvirt = devm_kzalloc(&pdev->dev, sizeof(*tsvirt), GFP_KERNEL);
	if (!tsvirt)
		return -ENOMEM;

	tsvirt->dev = dev;
	// tsvirt->funcs = of_device_get_match_data(dev);
	platform_set_drvdata(pdev, tsvirt);
	g_ts_virt = tsvirt;

	return component_add(dev, &ts_virt_component_ops);
}

static int ts_virt_remove(struct platform_device *pdev)
{
	component_del(&pdev->dev, &ts_virt_component_ops);

	return 0;
}

static const struct of_device_id ts_virt_dt_ids[] = {
	{ .compatible = "ts,virt_enc_con", .data = NULL },
	{}
};
MODULE_DEVICE_TABLE(of, ts_virt_dt_ids);

static struct platform_driver ts_virt_driver = {
	.probe = ts_virt_probe,
	.remove = ts_virt_remove,
	.driver = {
		.name = "ts_virt_enc_con",
		.of_match_table = of_match_ptr(ts_virt_dt_ids),
	},
};

module_platform_driver(ts_virt_driver);

MODULE_AUTHOR("lwp");
MODULE_DESCRIPTION("tsingmicro virture encoder and connector driver");
MODULE_LICENSE("GPL v2");
