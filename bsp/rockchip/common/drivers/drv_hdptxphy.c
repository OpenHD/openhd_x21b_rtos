/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_hdptxphy.c
  * @version V0.1
  * @brief   display hdptx phy driver
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-05-15     Damon Ding      first implementation
  *
  ******************************************************************************
  */

/** @addtogroup RKBSP_Driver_Reference
 *  @{
 */

/** @addtogroup HDPTXPHY
 *  @{
 */

/** @defgroup HDPTXPHY_How_To_Use How To Use
 *  @{

 @} */

#include <rthw.h>

#ifdef RT_USING_HDPTXPHY
#include "drv_hdptxphy.h"
#include "hal_bsp.h"

/********************* Private MACRO Definition ******************************/

/********************* Private Variable Definition ******************************/
#define DEFINE_ROCKCHIP_HDPTXPHY(ID)           \
static struct rockchip_hdptxphy hdptxphy##ID = \
{                                              \
    .hal_dev = &g_hdptxphy##ID##Dev,           \
    .name = "hdptxphy"#ID,                     \
    .id = ID,                                  \
};                                             \

#ifdef RT_USING_HDPTXPHY0
DEFINE_ROCKCHIP_HDPTXPHY(0)
#endif

#ifdef RT_USING_HDPTXPHY1
DEFINE_ROCKCHIP_HDPTXPHY(1)
#endif

static struct rockchip_hdptxphy *rockchip_hdptxphy_table[] =
{
#ifdef RT_USING_HDPTXPHY0
    &hdptxphy0,
#endif
#ifdef RT_USING_HDPTXPHY1
    &hdptxphy1,
#endif
};

/********************* Private Function Definition ***************************/
static int rockchip_hdptxphy_configure(struct phy *phy,
                                       union phy_configure_opts *opts)
{
    struct rockchip_hdptxphy *hdptx = phy->private;
    int ret;

    ret = HAL_HDPTXPHY_VerifyConfig(&hdptx->handle,
                                    opts->dp.set_rate, opts->dp.set_lanes, opts->dp.set_voltages,
                                    opts->dp.link_rate, opts->dp.lanes,
                                    opts->dp.voltage, opts->dp.pre);
    if (ret)
    {
        rt_kprintf("invalid params for phy configure\n");
        return ret;
    }

    if (opts->dp.set_rate)
    {
        ret = HAL_HDPTXPHY_SetRate(&hdptx->handle, opts->dp.link_rate, opts->dp.ssc);
        if (ret)
        {
            rt_kprintf("failed to set rate: %d\n", ret);
            return ret;
        }
    }

    if (opts->dp.set_lanes)
    {
        ret = HAL_HDPTXPHY_SetLanes(&hdptx->handle, opts->dp.lanes);
        if (ret)
        {
            rt_kprintf("failed to set lanes: %d\n", ret);
            return ret;
        }
    }

    if (opts->dp.set_voltages)
    {
        ret = HAL_HDPTXPHY_SetVoltages(&hdptx->handle, opts->dp.link_rate, opts->dp.lanes,
                                       opts->dp.voltage, opts->dp.pre, false);
        if (ret)
        {
            rt_kprintf("failed to set voltages: %d\n", ret);
            return ret;
        }
    }

    return 0;
}

static int rockchip_hdptxphy_power_on(struct phy *phy)
{
    struct rockchip_hdptxphy *hdptx = phy->private;

    HAL_HDPTXPHY_PowerOn(&hdptx->handle);

    return 0;
}

static int rockchip_hdptxphy_power_off(struct phy *phy)
{
    struct rockchip_hdptxphy *hdptx = phy->private;

    HAL_HDPTXPHY_PowerOff(&hdptx->handle);;

    return 0;
}

static int rockchip_hdptxphy_init(struct phy *phy)
{
    struct rockchip_hdptxphy *hdptxphy;
    int i;

    for (i = 0; i < HAL_ARRAY_SIZE(rockchip_hdptxphy_table); i++)
    {
        hdptxphy = rockchip_hdptxphy_table[i];
        if (phy->id == hdptxphy->id)
            HAL_HDPTXPHY_Init(&hdptxphy->handle, hdptxphy->hal_dev);
    }

    phy->private = hdptxphy;

    return 0;
}

/********************* Public Function Definition ****************************/
/**
 * @brief HDPTX phy control functions.
 * @param configure: Configurate the HDPTX phy.
 * @param power_on: Power on the HDPTX phy
 * @param power_off: Power off the HDPTX phy.
 */
const struct phy_funcs rockchip_hdptxphy_funcs =
{
    .configure = rockchip_hdptxphy_configure,
    .power_on = rockchip_hdptxphy_power_on,
    .power_off = rockchip_hdptxphy_power_off,
    .init = rockchip_hdptxphy_init,
};
#endif

/** @} */

/** @} */
