/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#include <drm/phy.h>

struct phy *phy_create(const struct phy_funcs *funcs, uint32_t id)
{
	struct phy *phy;

	phy = dss_calloc(1, sizeof(*phy));
	if (!phy)
		return NULL;

	phy->funcs = funcs;
	phy->id = id;

	return phy;
}

void phy_destroy(struct phy *phy)
{
	dss_free(phy);
}

int phy_power_on(struct phy *phy)
{
	if (!phy)
		return 0;

	if (phy->funcs->power_on)
		return phy->funcs->power_on(phy);

	return 0;
}

int phy_power_off(struct phy *phy)
{
	if (!phy)
		return 0;

	if (phy->funcs->power_off)
		return phy->funcs->power_off(phy);

	return 0;
}

int phy_set_mode_ext(struct phy *phy, enum phy_mode mode, int submode)
{
	int ret;

	if (!phy || !phy->funcs->set_mode)
		return 0;

	ret = phy->funcs->set_mode(phy, mode, submode);
	if (!ret)
		phy->attrs.mode = mode;

	return ret;
}

int phy_configure(struct phy *phy, union phy_configure_opts *opts)
{
	if (!phy)
		return 0;

	if (phy->funcs->configure)
		phy->funcs->configure(phy, opts);

	return 0;
}

unsigned long phy_set_pll(struct phy *phy, unsigned long rate)
{
	if (!phy)
		return 0;

	if (phy->funcs->set_pll)
		phy->funcs->set_pll(phy, rate);

	return 0;
}

int phy_set_bus_width(struct phy *phy, u32 bus_width)
{
	if (!phy)
		return 0;

	if (phy->funcs->set_bus_width)
		phy->funcs->set_bus_width(phy, bus_width);

	return 0;
}

int phy_init(struct phy *phy)
{
	if (!phy)
		return 0;

	if (phy->funcs->init)
		return phy->funcs->init(phy);

	return 0;
}
