/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#include <drm/connector.h>

void connector_enable(struct connector *connector)
{
	if (connector->funcs->enable)
		connector->funcs->enable(connector);
}

void connector_disable(struct connector *connector)
{
	if (connector->funcs->disable)
		connector->funcs->disable(connector);
}

void connector_init(struct connector *connector, const struct connector_funcs *funcs)
{
	connector->funcs = funcs;

	if (connector->funcs->init)
		connector->funcs->init(connector);
}

void panel_init(struct connector *connector)
{
	if (connector->panel && connector->panel->funcs->init) {
		connector->panel->funcs->init(connector->port, connector->panel);
	}
}

void panel_prepare(struct connector *connector)
{
	if (connector->panel && connector->panel->funcs->prepare) {
		connector->panel->funcs->prepare(connector->port, connector->panel);
	}

	if (connector->panel && connector->panel->init_seq && connector->funcs->send_cmds)
		connector->funcs->send_cmds(connector, connector->panel->init_seq);
}

void panel_enable(struct connector *connector)
{
	if (connector->panel && connector->panel->funcs->enable) {
		connector->panel->funcs->enable(connector->port, connector->panel);
	}
}

void panel_disable(struct connector *connector)
{
	if (connector->panel && connector->panel->funcs->disable) {
		connector->panel->funcs->disable(connector->port, connector->panel);
	}
}

void panel_unprepare(struct connector *connector)
{
	if (connector->panel && connector->panel->funcs->unprepare) {
		connector->panel->funcs->unprepare(connector->port, connector->panel);
	}
}
