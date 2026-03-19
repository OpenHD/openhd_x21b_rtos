/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_edptx.c
  * @version V0.1
  * @brief   edptx driver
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

/** @addtogroup EDPTX
 *  @{
 */

/** @defgroup EDPTX_How_To_Use How To Use
 *  @{

 @} */

#include <rthw.h>

#if defined(RT_USING_EDPTX)
#include <panel.h>

#include "drv_edptx.h"
#include "drv_hdptxphy.h"
#include "drv_vop2.h"
#include "hal_bsp.h"

/********************* Private MACRO Definition ******************************/
/* DP_MAX_LANE_COUNT */
#define DPCD_ENHANCED_FRAME_CAP(x)      (((x) >> 7) & 0x1)
#define DPCD_MAX_LANE_COUNT(x)          ((x) & 0x1f)

/* DP_LANE_COUNT_SET */
#define DPCD_LANE_COUNT_SET(x)          ((x) & 0x1f)

/* DP_TRAINING_LANE0_SET */
#define DPCD_PRE_EMPHASIS_SET(x)        (((x) & 0x3) << 3)
#define DPCD_PRE_EMPHASIS_GET(x)        (((x) >> 3) & 0x3)
#define DPCD_VOLTAGE_SWING_SET(x)       (((x) & 0x3) << 0)
#define DPCD_VOLTAGE_SWING_GET(x)       (((x) >> 0) & 0x3)

/********************* Private Variable Definition ******************************/
#define DEFINE_ROCKCHIP_EDPTX(ID)        \
static struct rockchip_edptx edptx##ID = \
{                                        \
    .hal_dev = &g_edptx##ID##Dev,        \
    .name = "edptx"#ID,                  \
    .id = ID,                            \
};                                       \

#ifdef RT_USING_EDPTX0
DEFINE_ROCKCHIP_EDPTX(0)
#endif

#ifdef RT_USING_EDPTX1
DEFINE_ROCKCHIP_EDPTX(1)
#endif

static struct rockchip_edptx *rockchip_edptx_table[] =
{
#ifdef RT_USING_EDPTX0
    &edptx0,
#endif
#ifdef RT_USING_EDPTX1
    &edptx1,
#endif
};

/********************* Private Function Definition ***************************/
static void edptx_init(struct rockchip_edptx *edptx)
{
    HAL_EDPTX_Reset(&edptx->handle);

    HAL_EDPTX_SwReset(&edptx->handle);

    HAL_EDPTX_InitAnalogParam(&edptx->handle);
    HAL_EDPTX_InitInterrupt(&edptx->handle);

    /* SW defined function Normal operation */
    HAL_EDPTX_EnableSwFunction(&edptx->handle);

    HAL_EDPTX_ConfigInterrupt(&edptx->handle, edptx->force_hpd);
    HAL_EDPTX_InitAnalogFunc(&edptx->handle);

    HAL_EDPTX_InitHpd(&edptx->handle);
    HAL_EDPTX_InitAux(&edptx->handle);
}

static void edptx_get_max_rx_bandwidth(struct rockchip_edptx *edptx, u8 *bandwidth)
{
    u8 data;

    /*
     * For DP rev.1.1, Maximum link rate of Main Link lanes
     * 0x06 = 1.62 Gbps, 0x0a = 2.7 Gbps
     * For DP rev.1.2, Maximum link rate of Main Link lanes
     * 0x06 = 1.62 Gbps, 0x0a = 2.7 Gbps, 0x14 = 5.4Gbps
     */
    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_MAX_LINK_RATE, &data);
    *bandwidth = data;
}

static void edptx_get_max_rx_lane_count(struct rockchip_edptx *edptx, u8 *lane_count)
{
    u8 data;

    /*
     * For DP rev.1.1, Maximum number of Main Link lanes
     * 0x01 = 1 lane, 0x02 = 2 lanes, 0x04 = 4 lanes
     */
    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_MAX_LANE_COUNT, &data);
    *lane_count = (u8)DPCD_MAX_LANE_COUNT(data);
}

static int edptx_init_training(struct rockchip_edptx *edptx, u8 max_lane, u8 max_rate)
{
    u8 dpcd;

    /*
     * MACRO_RST must be applied after the PLL_LOCK to avoid
     * the DP inter pair skew issue for at least 10 us
     */
    HAL_EDPTX_ResetMacro(&edptx->handle);

    /* Initialize by reading RX's DPCD */
    edptx_get_max_rx_bandwidth(edptx, &edptx->link_train.link_rate);
    edptx_get_max_rx_lane_count(edptx, &edptx->link_train.lane_count);

    /* Setup TX lane count & rate */
    edptx->link_train.lane_count = min(edptx->link_train.lane_count, max_lane);
    edptx->link_train.link_rate = min(edptx->link_train.link_rate, max_rate);

    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_MAX_DOWNSPREAD, &dpcd);
    edptx->link_train.ssc = !!(dpcd & DP_MAX_DOWNSPREAD_0_5);

    /* All DP analog module power up */
    HAL_EDPTX_SetAnalogPowerUp(&edptx->handle, POWER_ALL);

    return 0;
}

bool edptx_ssc_supported(struct rockchip_edptx *edptx)
{
    /* Check if SSC is supported by both sides */
    return edptx->link_train.ssc;
}

void edptx_set_link_bandwidth(struct rockchip_edptx *edptx, u32 bwtype)
{
    union phy_configure_opts phy_cfg;
    eEDPTX_pllStatus status;
    int ret;

    HAL_EDPTX_SetLinkBandwidth(&edptx->handle, bwtype);

    phy_cfg.dp.lanes = edptx->link_train.lane_count;
    phy_cfg.dp.link_rate = (u32)drm_dp_bw_code_to_link_rate(edptx->link_train.link_rate) / 100;
    phy_cfg.dp.ssc = edptx_ssc_supported(edptx);
    phy_cfg.dp.set_lanes = false;
    phy_cfg.dp.set_rate = true;
    phy_cfg.dp.set_voltages = false;
    ret = phy_configure(edptx->phy, &phy_cfg);
    if (ret)
    {
        rt_kprintf("%s: phy_configure() failed: %d\n",
                   __func__, ret);
        return;
    }

    HAL_DelayMs(10);

    status = HAL_EDPTX_GetPllLockStatus(&edptx->handle);
    if (status == PLL_UNLOCKED)
    {
        HAL_DBG_ERR("Wait for pll lock failed\n");
    }
}

void edptx_set_lane_link_training(struct rockchip_edptx *edptx)
{
    union phy_configure_opts phy_cfg;
    u8 lane;
    int ret;

    for (lane = 0; lane < edptx->link_train.lane_count; lane++)
    {
        u8 training_lane = edptx->link_train.training_lane[lane];
        u8 vs, pe;

        HAL_EDPTX_SetLaneLinkTraining(&edptx->handle, lane, edptx->link_train.training_lane[lane]);

        vs = (training_lane & DP_TRAIN_VOLTAGE_SWING_MASK) >> DP_TRAIN_VOLTAGE_SWING_SHIFT;
        pe = (training_lane & DP_TRAIN_PRE_EMPHASIS_MASK) >> DP_TRAIN_PRE_EMPHASIS_SHIFT;
        phy_cfg.dp.voltage[lane] = vs;
        phy_cfg.dp.pre[lane] = pe;
    }

    phy_cfg.dp.lanes = edptx->link_train.lane_count;
    phy_cfg.dp.link_rate = (u32)drm_dp_bw_code_to_link_rate(edptx->link_train.link_rate) / 100;
    phy_cfg.dp.set_lanes = false;
    phy_cfg.dp.set_rate = false;
    phy_cfg.dp.set_voltages = true;
    ret = phy_configure(edptx->phy, &phy_cfg);
    if (ret)
    {
        rt_kprintf("%s: phy_configure() failed: %d\n",
                   __func__, ret);
        return;
    }
}

void edptx_set_lane_count(struct rockchip_edptx *edptx, u8 count)
{
    union phy_configure_opts phy_cfg;
    int ret;

    HAL_EDPTX_SetLaneCount(&edptx->handle, count);

    phy_cfg.dp.lanes = edptx->link_train.lane_count;
    phy_cfg.dp.set_lanes = true;
    phy_cfg.dp.set_rate = false;
    phy_cfg.dp.set_voltages = false;
    ret = phy_configure(edptx->phy, &phy_cfg);
    if (ret)
    {
        rt_kprintf("%s: phy_configure() failed: %d\n",
                   __func__, ret);
        return;
    }
}

static int edptx_link_start(struct rockchip_edptx *edptx)
{
    u8 buf[4];
    u8 lane, lane_count;
    int retval;

    lane_count = edptx->link_train.lane_count;

    edptx->link_train.lt_state = CLOCK_RECOVERY;
    edptx->link_train.eq_loop = 0;

    for (lane = 0; lane < lane_count; lane++)
        edptx->link_train.cr_loop[lane] = 0;

    /* Set link rate and count as you want to establish*/
    edptx_set_link_bandwidth(edptx, edptx->link_train.link_rate);
    edptx_set_lane_count(edptx, edptx->link_train.lane_count);

    /* Setup RX configuration */
    buf[0] = edptx->link_train.link_rate;
    buf[1] = edptx->link_train.lane_count;
    retval = HAL_EDPTX_WriteBytesToDpcd(&edptx->handle, DP_LINK_BW_SET, 2, buf);
    if (retval)
        return retval;

    /* Spread AMP if required, enable 8b/10b coding */
    buf[0] = edptx_ssc_supported(edptx) ? DP_SPREAD_AMP_0_5 : 0;
    buf[1] = DP_SET_ANSI_8B10B;
    retval = HAL_EDPTX_WriteBytesToDpcd(&edptx->handle, DP_DOWNSPREAD_CTRL, 2, buf);
    if (retval < 0)
        return retval;

    /* Set TX voltage-swing and pre-emphasis to minimum */
    for (lane = 0; lane < lane_count; lane++)
        edptx->link_train.training_lane[lane] = DP_TRAIN_VOLTAGE_SWING_LEVEL_0 |
                                                DP_TRAIN_PRE_EMPH_LEVEL_0;
    edptx_set_lane_link_training(edptx);

    /* Set training pattern 1 */
    HAL_EDPTX_SetTrainingPattern(&edptx->handle, TRAINING_PTN1);

    /* Set RX training pattern */
    retval = HAL_EDPTX_WriteByteToDpcd(&edptx->handle,
                                       DP_TRAINING_PATTERN_SET,
                                       DP_LINK_SCRAMBLING_DISABLE | DP_TRAINING_PATTERN_1);
    if (retval)
        return retval;

    for (lane = 0; lane < lane_count; lane++)
        buf[lane] = DP_TRAIN_PRE_EMPH_LEVEL_0 | DP_TRAIN_VOLTAGE_SWING_LEVEL_0;

    retval = HAL_EDPTX_WriteBytesToDpcd(&edptx->handle, DP_TRAINING_LANE0_SET, lane_count, buf);

    return retval;
}

static unsigned char edptx_get_lane_status(u8 link_status[2], u8 lane)
{
    int shift = (lane & 1) * 4;
    u8 link_value = link_status[lane >> 1];

    return (link_value >> shift) & 0xf;
}

static int edptx_clock_recovery_ok(u8 link_status[2], u8 lane_count)
{
    u8 lane;
    u8 lane_status;

    for (lane = 0; lane < lane_count; lane++)
    {
        lane_status = edptx_get_lane_status(link_status, lane);
        if ((lane_status & DP_LANE_CR_DONE) == 0)
            return -EINVAL;
    }
    return 0;
}

static bool edptx_tps3_supported(struct rockchip_edptx *edptx)
{
    bool source_tps3_supported, sink_tps3_supported;
    u8 dpcd = 0;

    source_tps3_supported =
        edptx->video_info.max_link_rate == DP_LINK_BW_5_4;
    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_MAX_LANE_COUNT, &dpcd);
    sink_tps3_supported = dpcd & DP_TPS3_SUPPORTED;

    return source_tps3_supported && sink_tps3_supported;
}

static u8 edptx_get_adjust_request_voltage(u8 adjust_request[2], u8 lane)
{
    int shift = (lane & 1) * 4;
    u8 link_value = adjust_request[lane >> 1];

    return (link_value >> shift) & 0x3;
}

static u8 edptx_get_adjust_request_pre_emphasis(
    u8 adjust_request[2],
    u8 lane)
{
    int shift = (lane & 1) * 4;
    u8 link_value = adjust_request[lane >> 1];

    return ((link_value >> shift) & 0xc) >> 2;
}

static void edptx_training_pattern_dis(struct rockchip_edptx *edptx)
{
    HAL_EDPTX_SetTrainingPattern(&edptx->handle, DP_NONE);

    HAL_EDPTX_WriteByteToDpcd(&edptx->handle, DP_TRAINING_PATTERN_SET,
                              DP_TRAINING_PATTERN_DISABLE);
}

static bool edptx_is_enhanced_mode_available(struct rockchip_edptx *edptx)
{
    u8 data;

    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_MAX_LANE_COUNT, &data);

    return DPCD_ENHANCED_FRAME_CAP(data);
}

static void edptx_enable_rx_to_enhanced_mode(struct rockchip_edptx *edptx, bool enable)
{
    u8 data;

    HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_LANE_COUNT_SET, &data);

    if (enable)
        HAL_EDPTX_WriteByteToDpcd(&edptx->handle, DP_LANE_COUNT_SET,
                                  (u8)(DP_LANE_COUNT_ENHANCED_FRAME_EN |
                                       DPCD_LANE_COUNT_SET(data)));
    else
        HAL_EDPTX_WriteByteToDpcd(&edptx->handle, DP_LANE_COUNT_SET, DPCD_LANE_COUNT_SET(data));
}

static void edptx_set_enhanced_mode(struct rockchip_edptx *edptx)
{
    bool enable;

    enable = edptx_is_enhanced_mode_available(edptx);
    edptx_enable_rx_to_enhanced_mode(edptx, enable);
    if (enable)
        HAL_EDPTX_EnableEnhancedMode(&edptx->handle);
    else
        HAL_EDPTX_DisableEnhancedMode(&edptx->handle);
}

static void edptx_reduce_link_rate(struct rockchip_edptx *edptx)
{
    edptx_training_pattern_dis(edptx);
    edptx_set_enhanced_mode(edptx);

    edptx->link_train.lt_state = FAILED;
}

static void edptx_get_adjust_training_lane(struct rockchip_edptx *edptx, u8 adjust_request[2])
{
    u8 lane, lane_count;
    u8 voltage_swing, pre_emphasis, training_lane;

    lane_count = edptx->link_train.lane_count;
    for (lane = 0; lane < lane_count; lane++)
    {
        voltage_swing = edptx_get_adjust_request_voltage(adjust_request, lane);
        pre_emphasis = edptx_get_adjust_request_pre_emphasis(adjust_request, lane);
        training_lane = (u8)(DPCD_VOLTAGE_SWING_SET(voltage_swing) |
                             DPCD_PRE_EMPHASIS_SET(pre_emphasis));

        if (voltage_swing == VOLTAGE_LEVEL_3)
            training_lane |= DP_TRAIN_MAX_SWING_REACHED;
        if (pre_emphasis == PRE_EMPHASIS_LEVEL_3)
            training_lane |= DP_TRAIN_MAX_PRE_EMPHASIS_REACHED;

        edptx->link_train.training_lane[lane] = training_lane;
    }
}

void edptx_link_train_clock_recovery_delay(const u8 dpcd[DP_RECEIVER_CAP_SIZE])
{
    unsigned int rd_interval = dpcd[DP_TRAINING_AUX_RD_INTERVAL] & DP_TRAINING_AUX_RD_MASK;

    /*
     * According to the description in DPCD reg TRAINING_AUX_RD_INTERVAL(0x0000Eh).
     */
    if (rd_interval > 4)
        rt_kprintf("AUX interval %d, out of range (max 4)\n", rd_interval);

    if (rd_interval == 0 || dpcd[DP_DPCD_REV] >= DP_DPCD_REV_14)
        HAL_DelayUs(100);
    else
        HAL_DelayMs((u32)rd_interval * 4);
}

static int edptx_process_clock_recovery(struct rockchip_edptx *edptx)
{
    u8 lane, lane_count;
    u8 voltage_swing, pre_emphasis;
    u32 training_lane;
    u8 link_status[2], adjust_request[2];
    u8 training_pattern = TRAINING_PTN2;
    int retval;

    edptx_link_train_clock_recovery_delay(edptx->dpcd);

    lane_count = edptx->link_train.lane_count;

    retval = HAL_EDPTX_ReadBytesFromDpcd(&edptx->handle, DP_LANE0_1_STATUS, 2, link_status);
    if (retval)
        return retval;

    if (edptx_clock_recovery_ok(link_status, lane_count) == 0)
    {
        if (edptx_tps3_supported(edptx))
            training_pattern = TRAINING_PTN3;

        /* set training pattern for EQ */
        HAL_EDPTX_SetTrainingPattern(&edptx->handle, training_pattern);

        retval = HAL_EDPTX_WriteByteToDpcd(&edptx->handle,
                                           DP_TRAINING_PATTERN_SET,
                                           (training_pattern == TRAINING_PTN3 ?
                                            DP_TRAINING_PATTERN_3 : DP_TRAINING_PATTERN_2));
        if (retval)
            return retval;

        rt_kprintf("Link Training Clock Recovery success\n");
        edptx->link_train.lt_state = EQUALIZER_TRAINING;

        return 0;
    }
    else
    {
        retval = HAL_EDPTX_ReadBytesFromDpcd(&edptx->handle,
                                             DP_ADJUST_REQUEST_LANE0_1, 2, adjust_request);
        if (retval)
            return retval;

        for (lane = 0; lane < lane_count; lane++)
        {
            training_lane = HAL_EDPTX_GetLaneLinkTraining(&edptx->handle, lane);
            voltage_swing = edptx_get_adjust_request_voltage(adjust_request, lane);
            pre_emphasis = edptx_get_adjust_request_pre_emphasis(adjust_request, lane);

            if (DPCD_VOLTAGE_SWING_GET(training_lane) == voltage_swing &&
                    DPCD_PRE_EMPHASIS_GET(training_lane) == pre_emphasis)
                edptx->link_train.cr_loop[lane]++;

            if (edptx->link_train.cr_loop[lane] == MAX_CR_LOOP ||
                    voltage_swing == VOLTAGE_LEVEL_3 ||
                    pre_emphasis == PRE_EMPHASIS_LEVEL_3)
            {
                rt_kprintf("CR Max reached (%d,%d,%d)\n",
                           edptx->link_train.cr_loop[lane], voltage_swing, pre_emphasis);
                edptx_reduce_link_rate(edptx);
                return -EIO;
            }
        }
    }

    edptx_get_adjust_training_lane(edptx, adjust_request);
    edptx_set_lane_link_training(edptx);

    retval = HAL_EDPTX_WriteBytesToDpcd(&edptx->handle,
                                        DP_TRAINING_LANE0_SET, lane_count,
                                        edptx->link_train.training_lane);
    if (retval)
        return retval;

    return retval;
}

static int edptx_channel_eq_ok(u8 link_status[2], u8 link_align, u8 lane_count)
{
    u8 lane;
    u8 lane_status;

    if ((link_align & DP_INTERLANE_ALIGN_DONE) == 0)
        return -EINVAL;

    for (lane = 0; lane < lane_count; lane++)
    {
        lane_status = edptx_get_lane_status(link_status, lane);
        lane_status &= DP_CHANNEL_EQ_BITS;
        if (lane_status != DP_CHANNEL_EQ_BITS)
            return -EINVAL;
    }

    return 0;
}

void edptx_link_train_channel_eq_delay(const u8 dpcd[DP_RECEIVER_CAP_SIZE])
{
    unsigned int rd_interval = dpcd[DP_TRAINING_AUX_RD_INTERVAL] & DP_TRAINING_AUX_RD_MASK;

    /*
     * According to the description in DPCD reg TRAINING_AUX_RD_INTERVAL(0x0000Eh).
     */
    if (rd_interval > 4)
        rt_kprintf("AUX interval %d, out of range (max 4)\n", rd_interval);

    if (rd_interval == 0)
        HAL_DelayUs(400);
    else
        HAL_DelayMs((u32)rd_interval * 4);
}

static int edptx_process_equalizer_training(struct rockchip_edptx *edptx)
{
    u8 lane_count;
    int retval;
    u8 link_align, link_status[2], adjust_request[2];

    edptx_link_train_channel_eq_delay(edptx->dpcd);

    lane_count = edptx->link_train.lane_count;

    retval = HAL_EDPTX_ReadBytesFromDpcd(&edptx->handle, DP_LANE0_1_STATUS, 2, link_status);
    if (retval)
        return retval;

    if (edptx_clock_recovery_ok(link_status, lane_count))
    {
        edptx_reduce_link_rate(edptx);
        return -EIO;
    }

    retval = HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_LANE_ALIGN_STATUS_UPDATED, &link_align);
    if (retval)
        return retval;

    if (!edptx_channel_eq_ok(link_status, link_align, lane_count))
    {
        /* traing pattern Set to Normal */
        edptx_training_pattern_dis(edptx);

        rt_kprintf("Link Training success!\n");

        HAL_EDPTX_GetLinkBandwidth(&edptx->handle, &edptx->link_train.link_rate);
        HAL_EDPTX_GetLaneCount(&edptx->handle, &edptx->link_train.lane_count);

        rt_kprintf("final link rate = 0x%.2x, lane count = 0x%.2x\n",
                   edptx->link_train.link_rate, edptx->link_train.lane_count);

        /* set enhanced mode if available */
        edptx_set_enhanced_mode(edptx);
        edptx->link_train.lt_state = FINISHED;

        return 0;
    }

    /* not all locked */
    edptx->link_train.eq_loop++;

    if (edptx->link_train.eq_loop > MAX_EQ_LOOP)
    {
        rt_kprintf("EQ Max loop\n");
        edptx_reduce_link_rate(edptx);
        return -EIO;
    }

    retval = HAL_EDPTX_ReadBytesFromDpcd(&edptx->handle,
                                         DP_ADJUST_REQUEST_LANE0_1, 2, adjust_request);
    if (retval)
        return retval;

    edptx_get_adjust_training_lane(edptx, adjust_request);
    edptx_set_lane_link_training(edptx);

    retval = HAL_EDPTX_WriteBytesToDpcd(&edptx->handle, DP_TRAINING_LANE0_SET,
                                        lane_count, edptx->link_train.training_lane);

    return retval;
}

static int edptx_sw_link_training(struct rockchip_edptx *edptx)
{
    int retval = 0, training_finished = 0;

    edptx->link_train.lt_state = START;

    /* Process here */
    while (!retval && !training_finished)
    {
        switch (edptx->link_train.lt_state)
        {
        case START:
            retval = edptx_link_start(edptx);
            if (retval)
                rt_kprintf("LT link start failed!\n");
            break;
        case CLOCK_RECOVERY:
            retval = edptx_process_clock_recovery(edptx);
            if (retval)
                rt_kprintf("LT CR failed!\n");
            break;
        case EQUALIZER_TRAINING:
            retval = edptx_process_equalizer_training(edptx);
            if (retval)
                rt_kprintf("LT EQ failed!\n");
            break;
        case FINISHED:
            training_finished = 1;
            break;
        case FAILED:
            return -EIO;
        }
    }

    return retval;
}

static int edptx_set_link_train(struct rockchip_edptx *edptx, u8 count, u8 bwtype)
{
    int i, ret;

    for (i = 0; i < 5; i++)
    {
        ret = edptx_init_training(edptx, count, bwtype);
        if (ret < 0)
        {
            rt_kprintf("failed to init training\n");
            return ret;
        }

        ret = edptx_sw_link_training(edptx);
        if (!ret)
            break;
    }

    return ret;
}

static void edptx_enable_scramble(struct rockchip_edptx *edptx, bool enable)
{
    u8 data;

    if (enable)
    {
        HAL_EDPTX_EnableScrambling(&edptx->handle);

        HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_TRAINING_PATTERN_SET, &data);
        HAL_EDPTX_WriteByteToDpcd(&edptx->handle, DP_TRAINING_PATTERN_SET,
                                  (u8)(data & ~DP_LINK_SCRAMBLING_DISABLE));
    }
    else
    {
        HAL_EDPTX_DisableScrambling(&edptx->handle);

        HAL_EDPTX_ReadByteFromDpcd(&edptx->handle, DP_TRAINING_PATTERN_SET, &data);
        HAL_EDPTX_WriteByteToDpcd(&edptx->handle,
                                  DP_TRAINING_PATTERN_SET,
                                  (u8)(data | DP_LINK_SCRAMBLING_DISABLE));
    }
}

static int edptx_config_video(struct rockchip_edptx *edptx)
{
    int timeout_loop = 0;
    int done_count = 0;

    HAL_EDPTX_ConfigVideoSlaveMode(&edptx->handle, edptx->video_info.interlaced,
                                   edptx->video_info.v_sync_polarity,
                                   edptx->video_info.h_sync_polarity);
    HAL_EDPTX_SetVideoColorFormat(&edptx->handle,
                                  edptx->video_info.dynamic_range, edptx->video_info.color_depth,
                                  edptx->video_info.color_space, edptx->video_info.ycbcr_coeff);

    if (HAL_EDPTX_GetPllLockStatus(&edptx->handle) == PLL_UNLOCKED)
    {
        rt_kprintf("PLL is not locked yet.\n");
        return -EINVAL;
    }

    for (;;)
    {
        timeout_loop++;
        if (HAL_EDPTX_IsSlaveVideoStreamClockOn(&edptx->handle) == 0)
            break;
        if (timeout_loop > DP_TIMEOUT_LOOP_COUNT)
        {
            rt_kprintf("Timeout of video streamclk ok\n");
            return -ETIMEDOUT;
        }

        HAL_DelayUs(1000);
    }

    /* Set to use the register calculated M/N video */
    HAL_EDPTX_SetVideoCrMn(&edptx->handle, CALCULATED_M, 0, 0);

    /* For video bist, Video timing must be generated by register */
    HAL_EDPTX_SetVideoTimingMode(&edptx->handle, VIDEO_TIMING_FROM_REGISTER);

    /* Disable video mute */
    HAL_EDPTX_DisableVideoMute(&edptx->handle);

    /* Enable video input */
    HAL_EDPTX_StartVideo(&edptx->handle);

    timeout_loop = 0;

    for (;;)
    {
        timeout_loop++;
        if (HAL_EDPTX_IsVideoStreamOn(&edptx->handle) == 0)
        {
            done_count++;
            if (done_count > 10)
                break;
        }
        else if (done_count)
        {
            done_count = 0;
        }
        if (timeout_loop > DP_TIMEOUT_LOOP_COUNT)
        {
            rt_kprintf("Ignoring timeout of video streamclk ok\n");
            break;
        }

        HAL_DelayUs(1000);
    }

    return 0;
}

static void rockchip_edptx_connector_enable(struct connector *connector)
{
    struct rockchip_edptx *edptx = connector->private;
    struct wfd_port *port = connector->port;
    struct wfdmode_timing *timing = &port->pending.mode->timing;
    struct video_info *video = &edptx->video_info;
    struct drm_display_mode mode;
    struct DISPLAY_MODE_INFO mode_info;
    int ret;

    panel_init(connector);

    switch (connector->bpc)
    {
    case 12:
        video->color_depth = COLOR_12;
        break;
    case 10:
        video->color_depth = COLOR_10;
        break;
    case 6:
        video->color_depth = COLOR_6;
        break;
    case 8:
    default:
        video->color_depth = COLOR_8;
        break;
    }

    phy_power_on(edptx->phy);
    edptx_init(edptx);

    panel_prepare(connector);

    ret = HAL_EDPTX_ReadBytesFromDpcd(&edptx->handle,
                                      DP_DPCD_REV, DP_RECEIVER_CAP_SIZE, edptx->dpcd);
    if (ret)
    {
        rt_kprintf("failed to read dpcd caps: %d\n", ret);
        return;
    }

    ret = edptx_set_link_train(edptx, edptx->video_info.max_lane_count,
                               edptx->video_info.max_link_rate);
    if (ret)
    {
        rt_kprintf("unable to do link train\n");
        return;
    }

    edptx_enable_scramble(edptx, 1);
    edptx_enable_rx_to_enhanced_mode(edptx, 1);
    HAL_EDPTX_EnableEnhancedMode(&edptx->handle);

    HAL_EDPTX_InitVideo(&edptx->handle, video->force_stream_valid);

    drm_mode_from_timing(timing, &mode);
    drm_mode_to_display_mode(&mode, &mode_info);

    video->interlaced = !!(mode_info.flags & VIDEO_MODE_FLAG_INTERLACE);
    video->h_sync_polarity = !!(mode_info.flags & VIDEO_MODE_FLAG_NVSYNC);
    video->v_sync_polarity = !!(mode_info.flags & VIDEO_MODE_FLAG_NHSYNC);
    HAL_EDPTX_SetVideoFormat(&edptx->handle, &mode_info, video->interlaced,
                             video->v_sync_polarity, video->h_sync_polarity);

    if (video->video_bist_enable)
        HAL_EDPTX_VideoBistEnable(&edptx->handle);

    ret = edptx_config_video(edptx);
    if (ret)
    {
        rt_kprintf("unable to config video\n");
        return;
    }

    panel_enable(connector);
}

static void rockchip_edptx_connector_disable(struct connector *connector)
{
    panel_disable(connector);

    panel_unprepare(connector);
}

static void rockchip_edptx_connector_init(struct connector *connector)
{
    struct rockchip_edptx *edptx;
    int i;

    for (i = 0; i < HAL_ARRAY_SIZE(rockchip_edptx_table); i++)
    {
        edptx = rockchip_edptx_table[i];
        if (connector->id == edptx->id)
            HAL_EDPTX_Init(&edptx->handle, edptx->hal_dev);
    }

    edptx->id = connector->id;
    edptx->video_info.max_link_rate = DP_LINK_BW_5_4;
    edptx->video_info.max_lane_count = 4;
    edptx->force_hpd = true;
    edptx->split_mode = connector->split_mode;

    connector->connector_type = DRM_MODE_CONNECTOR_eDP;
    connector->output_mode = ROCKCHIP_OUT_MODE_AAAA;
    connector->private = edptx;

    edptx->phy = phy_create(&rockchip_hdptxphy_funcs, edptx->id);
    phy_init(edptx->phy);
}

/********************* Public Function Definition ****************************/
/**
 * @brief  EDPTX control functions.
 * @param  enable: Enable eDP.
 * @param  disable: Disable eDP.
 * @param  init: Initialize eDP.
 */
const struct connector_funcs edp_connector_funcs =
{
    .enable = rockchip_edptx_connector_enable,
    .disable = rockchip_edptx_connector_disable,
    .init = rockchip_edptx_connector_init,
};

#endif

/** @} */

/** @} */
