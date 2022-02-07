// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/mfd/syscon.h>
#include <linux/of_gpio.h>
#include <linux/of_graph.h>
#include <linux/phy/phy.h>
#include <linux/regmap.h>
#include <linux/component.h>
#include <linux/of_device.h>
#include <linux/extcon.h>
#include <linux/extcon-provider.h>
#include <linux/kthread.h>
#include <linux/errno.h>

#include <drm/drm_atomic_helper.h>
#include <drm/drm_bridge.h>
#include <drm/drm_crtc.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_edid.h>
#include <drm/drm_dp_helper.h>
#include <drm/drm_print.h>
#include <drm/drm_probe_helper.h>
#include <drm/mediatek_drm.h>
#include <drm/drm_of.h>
#include <drm/drm_panel.h>
#include <sound/hdmi-codec.h>
#include <video/videomode.h>

#include "mtk_dp_reg.h"
#include "mtk_drm_ddp_comp.h"
#include "mtk_drm_drv.h"

struct mtk_dp_driver_data {
        bool is_edp;
};

struct mtk_dp {
        struct device *dev;
        struct drm_connector conn;
        struct drm_bridge bridge;
        struct drm_bridge *next_bridge;
        const struct mtk_dp_driver_data *driver_data;
        struct drm_dp_aux aux;
        struct edid *edid;
        struct drm_display_mode mode;
};

static inline struct mtk_dp *dp_from_conn(struct drm_connector *c)
{
	return container_of(c, struct mtk_dp, conn);
}

static inline struct mtk_dp *dp_from_bridge(struct drm_bridge *b)
{
	return container_of(b, struct mtk_dp, bridge);
}

static irqreturn_t mtk_dp_hpd_event(int hpd, void *dev)
{
	return IRQ_HANDLED;
}

static inline struct mtk_dp *mtk_dp_ctx_from_conn(struct drm_connector *c)
{
	return container_of(c, struct mtk_dp, conn);
}

static enum drm_connector_status mtk_dp_conn_detect(struct drm_connector *conn,
	bool force)
{
	return connector_status_connected;
}

static enum drm_connector_status mtk_dp_bdg_detect(struct drm_bridge *bridge)
{
        return connector_status_connected;
}

static void mtk_dp_conn_destroy(struct drm_connector *conn)
{
	drm_connector_cleanup(conn);
}

static const struct drm_connector_funcs mtk_dp_connector_funcs = {
	.detect = mtk_dp_conn_detect,
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = mtk_dp_conn_destroy,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static int mtk_dp_conn_mode_valid(struct drm_connector *conn,
		struct drm_display_mode *mode)
{
	return MODE_OK;
}

static struct drm_encoder *mtk_dp_conn_best_enc(struct drm_connector *conn)
{
	struct mtk_dp *mtk_dp = dp_from_conn(conn);

	return mtk_dp->bridge.encoder;
}

static int mtk_dp_conn_get_modes(struct drm_connector *conn)
{
	struct mtk_dp *mtk_dp = dp_from_conn(conn);
	int ret;
	int num_modes = 0;

	if (mtk_dp->edid) {
		drm_connector_update_edid_property(&mtk_dp->conn,
			mtk_dp->edid);
		num_modes = drm_add_edid_modes(&mtk_dp->conn, mtk_dp->edid);
		dev_info(mtk_dp->dev, "%s modes = %d\n", __func__, num_modes);
		return num_modes;
	} else {
		mtk_dp->edid = drm_get_edid(conn, &mtk_dp->aux.ddc);
		if (!mtk_dp->edid) {
			DRM_ERROR("Failed to read EDID\n");
			goto error;
		}

		ret = drm_connector_update_edid_property(conn, mtk_dp->edid);
		if (ret) {
			DRM_ERROR("Failed to update EDID property: %d\n", ret);
			goto error;
		}

		num_modes = drm_add_edid_modes(conn, mtk_dp->edid);
		return num_modes;
	}

error:
	return num_modes;
}

static int mtk_dp_bdg_get_modes(struct drm_bridge *bridge, struct drm_connector *conn)
{
	struct mtk_dp *mtk_dp = dp_from_bridge(bridge);
	int ret;
	int num_modes = 0;

	if (mtk_dp->edid) {
		drm_connector_update_edid_property(&mtk_dp->conn,
			mtk_dp->edid);
		num_modes = drm_add_edid_modes(&mtk_dp->conn, mtk_dp->edid);
		dev_info(mtk_dp->dev, "%s modes = %d\n", __func__, num_modes);
		return num_modes;
	} else {
		mtk_dp->edid = drm_get_edid(conn, &mtk_dp->aux.ddc);
		if (!mtk_dp->edid) {
			DRM_ERROR("Failed to read EDID\n");
			goto error;
		}

		ret = drm_connector_update_edid_property(conn, mtk_dp->edid);
		if (ret) {
			DRM_ERROR("Failed to update EDID property: %d\n", ret);
			goto error;
		}

		num_modes = drm_add_edid_modes(conn, mtk_dp->edid);
		return num_modes;
	}

error:
	return num_modes;
}

static const struct drm_connector_helper_funcs
		mtk_dp_connector_helper_funcs = {
	.get_modes = mtk_dp_conn_get_modes,
	.mode_valid = mtk_dp_conn_mode_valid,
	.best_encoder = mtk_dp_conn_best_enc,
};

static struct edid *mtk_get_edid(struct drm_bridge *bridge,
			   struct drm_connector *connector)
{
	struct mtk_dp *mtk_dp = dp_from_bridge(bridge);
	struct edid *edid;

	drm_bridge_chain_pre_enable(bridge);

	edid = drm_get_edid(connector, &mtk_dp->aux.ddc);

	mtk_dp->edid = edid;

	return edid;
}


static ssize_t mtk_dp_aux_transfer(struct drm_dp_aux *mtk_aux,
	struct drm_dp_aux_msg *msg)
{
        return -EAGAIN;
}

static void mtk_dp_aux_init(struct mtk_dp *mtk_dp)
{
	drm_dp_aux_init(&mtk_dp->aux);

	mtk_dp->aux.name = kasprintf(GFP_KERNEL, "DPDDC-MTK");
	mtk_dp->aux.transfer = mtk_dp_aux_transfer;
}

static int mtk_dp_bridge_attach(struct drm_bridge *bridge,
			enum drm_bridge_attach_flags flags)
{
	struct mtk_dp *mtk_dp = dp_from_bridge(bridge);
	int ret;

	if (mtk_dp->next_bridge) {
		ret = drm_bridge_attach(bridge->encoder, mtk_dp->next_bridge, &mtk_dp->bridge, flags);
		if (ret) {
			dev_err(mtk_dp->dev,
				"Failed to attach external bridge: %d\n", ret);
			return ret;
		}
	}

	if (flags & DRM_BRIDGE_ATTACH_NO_CONNECTOR) {
		DRM_ERROR("Fix bridge driver to make connector optional!");
		return 0;
	}

	ret = drm_connector_init(bridge->dev, &mtk_dp->conn, &mtk_dp_connector_funcs,
				 DRM_MODE_CONNECTOR_DisplayPort);
	if (ret) {
		dev_info(mtk_dp->dev, "Failed to initialize connector: %d\n", ret);
		return ret;
	}
	drm_connector_helper_add(&mtk_dp->conn, &mtk_dp_connector_helper_funcs);

	mtk_dp->conn.polled = DRM_CONNECTOR_POLL_HPD;
	mtk_dp->conn.interlace_allowed = false;
	mtk_dp->conn.doublescan_allowed = false;

	ret = drm_connector_attach_encoder(&mtk_dp->conn,
						bridge->encoder);
	if (ret) {
		dev_info(mtk_dp->dev, "Failed to attach connector to encoder: %d\n", ret);
		return ret;
	}

	return 0;
}

static void mtk_dp_bridge_mode_set(struct drm_bridge *bridge,
				     const struct drm_display_mode *mode,
				     const struct drm_display_mode *adjusted_mode)
{
	struct mtk_dp *mtk_dp = dp_from_bridge(bridge);

	drm_mode_copy(&mtk_dp->mode, adjusted_mode);
}

static const struct drm_bridge_funcs mtk_dp_bridge_funcs = {
	.attach = mtk_dp_bridge_attach,
	.mode_set = mtk_dp_bridge_mode_set,
	.get_edid = mtk_get_edid,
	.detect = mtk_dp_bdg_detect,
	.get_modes = mtk_dp_bdg_get_modes,
};

static int mtk_drm_dp_probe(struct platform_device *pdev)
{
	struct mtk_dp *mtk_dp;
	struct device *dev = &pdev->dev;
	int ret, irq_num = 0;
	struct drm_panel *panel;

	mtk_dp = devm_kmalloc(dev, sizeof(*mtk_dp), GFP_KERNEL | __GFP_ZERO);
	if (!mtk_dp)
		return -ENOMEM;

	memset(mtk_dp, 0, sizeof(struct mtk_dp));
	mtk_dp->dev = dev;

	irq_num = platform_get_irq(pdev, 0);
	if (irq_num < 0) {
		dev_err(&pdev->dev, "failed to request dp irq resource\n");
		return -EPROBE_DEFER;
	}

	mtk_dp->driver_data = of_device_get_match_data(dev);

	if (mtk_dp->driver_data && mtk_dp->driver_data->is_edp) {
		ret = drm_of_find_panel_or_bridge(dev->of_node, 1, 0,
						  &panel, &mtk_dp->next_bridge);
		if (ret) {
			dev_err(dev, "failed to drm_of_find_panel_or_bridge!ret=%d\n", ret);
			return -EPROBE_DEFER;
		}

		if (panel) {
			mtk_dp->next_bridge = devm_drm_panel_bridge_add(dev, panel);
			if (IS_ERR(mtk_dp->next_bridge)) {
				ret = PTR_ERR(mtk_dp->next_bridge);
				dev_err(dev, "failed to devm_drm_panel_bridge_add!\n");
				return -EPROBE_DEFER;
			}
		}
	}
	mtk_dp_aux_init(mtk_dp);

	irq_set_status_flags(irq_num, IRQ_TYPE_LEVEL_HIGH);
	ret = devm_request_irq(&pdev->dev, irq_num, mtk_dp_hpd_event,
			IRQ_TYPE_LEVEL_HIGH, dev_name(&pdev->dev), mtk_dp);
	if (ret) {
		dev_err(&pdev->dev, "failed to request mediatek dptx irq\n");
		return -EPROBE_DEFER;
	}

	platform_set_drvdata(pdev, mtk_dp);

	mtk_dp->bridge.funcs = &mtk_dp_bridge_funcs;
	mtk_dp->bridge.of_node = pdev->dev.of_node;
	if (mtk_dp->driver_data && mtk_dp->driver_data->is_edp)
		mtk_dp->bridge.type = DRM_MODE_CONNECTOR_eDP;
	else
		mtk_dp->bridge.type = DRM_MODE_CONNECTOR_DisplayPort;

	mtk_dp->bridge.ops = DRM_BRIDGE_OP_DETECT | DRM_BRIDGE_OP_EDID
			| DRM_BRIDGE_OP_HPD | DRM_BRIDGE_OP_MODES;
	drm_bridge_add(&mtk_dp->bridge);

	pm_runtime_enable(dev);
	pm_runtime_get_sync(dev);

	platform_set_drvdata(pdev, mtk_dp);

	return 0;
}

static int mtk_drm_dp_remove(struct platform_device *pdev)
{
	struct mtk_dp *mtk_dp = platform_get_drvdata(pdev);

	drm_connector_cleanup(&mtk_dp->conn);

	pm_runtime_disable(&pdev->dev);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int mtk_dp_suspend(struct device *dev)
{
	struct mtk_dp *mtk_dp = dev_get_drvdata(dev);

	dev_info(mtk_dp->dev, "%s\n", __func__);

	pm_runtime_put_sync(dev);

	return 0;
}

static int mtk_dp_resume(struct device *dev)
{
	pm_runtime_get_sync(dev);

	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(mtk_dp_pm_ops,
		mtk_dp_suspend, mtk_dp_resume);

static const struct mtk_dp_driver_data mt8195_edp_driver_data = {
	.is_edp = true,
};

static const struct of_device_id mtk_dp_of_match[] = {
	{ .compatible = "mediatek,mt8195-dp_tx", },
	{ .compatible = "mediatek,mt8195-edp_tx",
	  .data = &mt8195_edp_driver_data },
	{ },
};


struct platform_driver mtk_dp_tx_driver = {
	.probe = mtk_drm_dp_probe,
	.remove = mtk_drm_dp_remove,
	.driver = {
		.name = "mediatek-drm-dp",
		.of_match_table = mtk_dp_of_match,
		.pm = &mtk_dp_pm_ops,
	},
};

