/**
  * Copyright (c) 2024 Rockchip Electronic Co.,Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_mipi_dsidphy.c
  * @version V0.0.1
  * @brief   display mipi dsidphy driver for rocklchip
  *
  * Change Logs:
  * Date           Author            Notes
  * 2024-09-09     Homgming Zou      first implementation
  *
  ******************************************************************************
  */

/** @addtogroup RKBSP_Driver_Reference
 *  @{
 */

/** @addtogroup MIPI_DSIDPHY
 *  @{
 */

/** @defgroup MIPI_DSIDPHY_How_To_Use How To Use
 *  @{

 The MIPI DSIDPHY driver offers a set of APIs to configure the MIPI DSIDPHY, including the following functions:

    - 1) Initialize MIPI DSIDPHY hardware configuration using init_mipi_dsidphy().
    - 2) Power on the MIPI DSIDPHY with power_on_mipi_dsidphy().
    - 3) Power off the MIPI DSIDPHY with power_off_mipi_dsidphy().
    - 4) Set the PLL for the MIPI DSIDPHY using set_mipi_dsidphy_pll().

 @} */

#include <rthw.h>

#ifdef RT_USING_MIPI_DSIDPHY
#include "drv_display.h"
#include "drv_mipi_dsidphy.h"

static unsigned long mipi_dsidphy_pll_round_rate(unsigned long fin,
        unsigned long fout, uint8_t *prediv, uint16_t *fbdiv)
{
    unsigned long best_freq = 0;
    uint8_t min_prediv, max_prediv;
    uint8_t _prediv, best_prediv = 1;
    uint16_t _fbdiv, best_fbdiv = 1;
    uint32_t min_delta = 0xffffffff;
    uint32_t tmp;
    uint32_t delta;

    fout = fout * 2 / 1000000;
    fin = fin / 1000000;

    min_prediv = HAL_DIV_ROUND_UP(fin, 40);
    max_prediv = fin / 5;
    for (_prediv = min_prediv; _prediv <= max_prediv; _prediv++)
    {
        _fbdiv = fout * _prediv / fin;

        if ((_fbdiv == 15) || (_fbdiv < 12) || (_fbdiv > 511))
        {
            continue;
        }

        tmp = _fbdiv * fin / _prediv;
        delta = abs(fout - tmp);

        if (delta < min_delta)
        {
            best_prediv = _prediv;
            best_fbdiv = _fbdiv;
            min_delta = delta;
            best_freq = tmp * 1000000;
        }
    }

    if (best_freq)
    {
        *prediv = best_prediv;
        *fbdiv = best_fbdiv;
    }

    return best_freq / 2;
}

/********************* Private Function Definition ***************************/
/** @defgroup MIPI_DSIDPHY_Private_Function Private Function
 *  @{
 */

/**
 * @brief Powers on the MIPI DSIDPHY.
 * @param state: pointer to the display state structure
 * @return 0 on success
 */
static int rockchip_mipi_dsidphy_power_on(struct display_state *state)
{
    struct phy_state *phy_state = &state->phy_state;
    struct dphy_state *dphy_state = phy_state->private;

    HAL_MIPI_DSIDPHY_BgpdEnable(dphy_state->reg);
    HAL_MIPI_DSIDPHY_DaPwrokEnable(dphy_state->reg);
    HAL_MIPI_DSIDPHY_PllLdoEnable(dphy_state->reg);
    HAL_MIPI_DSIDPHY_LaneEnable(dphy_state->reg, dphy_state->lanes);
    HAL_MIPI_DSIDPHY_Reset(dphy_state->reg);
    HAL_MIPI_DSIDPHY_TimingInit(dphy_state->reg, dphy_state->lane_mbps,
                                dphy_state->lanes, dphy_state->soc_type);
    HAL_DelayUs(1);

    return 0;
}

/**
 * @brief Powers off the MIPI DSIDPHY.
 * @param state: Pointer to the display state structure
 * @return 0 on success
 */
static int rockchip_mipi_dsidphy_power_off(struct display_state *state)
{
    struct phy_state *phy_state = &state->phy_state;
    struct dphy_state *dphy_state = phy_state->private;

    HAL_MIPI_DSIDPHY_LaneDisable(dphy_state->reg, dphy_state->lanes);
    HAL_MIPI_DSIDPHY_PllLdoDisable(dphy_state->reg);
    HAL_MIPI_DSIDPHY_DaPwrokDisable(dphy_state->reg);
    HAL_MIPI_DSIDPHY_BgpdDisable(dphy_state->reg);

    return 0;
}

/**
 * @brief Sets the PLL for the MIPI DSIDPHY.
 * @param state: Pointer to the display state structure
 * @param rate: Desired PLL rate
 * @return output frequency after setting PLL
 */
static unsigned long rockchip_mipi_dsidphy_set_pll(struct display_state *state, unsigned long rate)
{
    struct phy_state *phy_state = &state->phy_state;
    struct dphy_state *dphy_state = phy_state->private;
    unsigned long fin, fout;
    uint16_t fbdiv = 0;
    uint8_t prediv = 0;

    fin = 24000000;
    fout = mipi_dsidphy_pll_round_rate(fin, rate, &prediv, &fbdiv);

    rt_kprintf("%s: fin=%lu, fout=%lu, prediv=%u, fbdiv=%u\n",
               __func__, fin, fout, prediv, fbdiv);
    HAL_MIPI_DSIDPHY_SetPll(dphy_state->reg, fbdiv, prediv, dphy_state->soc_type);
    dphy_state->lane_mbps = fout / 1000000;

    return fout;
}

/**
 * @brief Initializes the MIPI DSIDPHY.
 * @param state: Pointer to the display state structure
 * @return 0 on success
 */
static int rockchip_mipi_dsidphy_init(struct display_state *state)
{
    struct phy_state *phy_state = &state->phy_state;
    struct dphy_state *dphy_state;

    dphy_state = rt_calloc(1, sizeof(*dphy_state));
    dphy_state->hw_base = MIPI_TX_PHY_BASE;
    dphy_state->reg = MIPI_TX_PHY;
    dphy_state->lanes = RT_HW_LCD_DSI_LANES;
    dphy_state->lane_mbps = RT_HW_LCD_LANE_MBPS;
#if defined(SOC_RK3506)
    dphy_state->soc_type = RK3506_MIPI_DSIDPHY;
#endif
    phy_state->private = dphy_state;

    return 0;
}

/** @defgroup MIPI_DSIDPHY_Public_Functions Public Functions
 *  @{
 */

/**
 * @brief  MIPI DSIDPHY control functions.
 * @param  init: Init MIPI DSIDPHY hardware config.
 * @param  power_on: Power on MIPI DSIDPHY.
 * @param  power_off: Power off MIPI DSIDPHY.
 * @param  set_pll: Set MIPI DSIDPHY PLL.
 */
const struct rockchip_phy_funcs rockchip_dphy_funcs =
{
    .init = rockchip_mipi_dsidphy_init,
    .power_on = rockchip_mipi_dsidphy_power_on,
    .power_off = rockchip_mipi_dsidphy_power_off,
    .set_pll = rockchip_mipi_dsidphy_set_pll,
};

/** @} */

#endif

/** @} */

/** @} */
