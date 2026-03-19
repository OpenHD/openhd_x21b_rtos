/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_edptx.h
  * @version V0.1
  * @brief   edptx driver
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-05-15     Damon Ding      first implementation
  *
  ******************************************************************************
  */

#ifndef _DRV_EDPTX_H_
#define _DRV_EDPTX_H_

/*******************************************************************************
 * Included Files
 ******************************************************************************/

#include "hal_base.h"

#ifdef RT_USING_EDPTX

#include <drm/connector.h>
#include <drm/drm_dp_helper.h>
#include <drm/drm_util.h>
#include <drm/phy.h>

/*******************************************************************************
 * Pre-processor Definitions
 ******************************************************************************/

/*******************************************************************************
 * Public Types
 ******************************************************************************/

/*******************************************************************************
 * Public Data
 ******************************************************************************/
enum color_space
{
    COLOR_RGB,
    COLOR_YCBCR422,
    COLOR_YCBCR444
};

enum color_depth
{
    COLOR_6,
    COLOR_8,
    COLOR_10,
    COLOR_12
};

enum color_coefficient
{
    COLOR_YCBCR601,
    COLOR_YCBCR709
};

enum dynamic_range
{
    VESA,
    CEA
};

enum link_training_state
{
    START,
    CLOCK_RECOVERY,
    EQUALIZER_TRAINING,
    FINISHED,
    FAILED
};

enum link_lane_count_type
{
    LANE_COUNT1 = 1,
    LANE_COUNT2 = 2,
    LANE_COUNT4 = 4
};

struct video_info
{
    bool h_sync_polarity;
    bool v_sync_polarity;
    bool interlaced;

    enum color_space color_space;
    enum dynamic_range dynamic_range;
    enum color_coefficient ycbcr_coeff;
    enum color_depth color_depth;

    int max_link_rate;
    enum link_lane_count_type max_lane_count;
    u32 lane_map[4];

    bool video_bist_enable;
    bool force_stream_valid;
};

struct link_train
{
    int eq_loop;
    int cr_loop[4];

    u8 link_rate;
    u8 lane_count;
    u8 training_lane[4];
    bool ssc;

    enum link_training_state lt_state;
};

struct rockchip_edptx
{
    struct EDPTX_HANDLE handle;
    const struct HAL_EDPTX_DEV *hal_dev;
    const char *name;
    unsigned int id;
    struct phy *phy;
    bool force_hpd;
    struct video_info video_info;
    struct link_train link_train;
    u8 dpcd[DP_RECEIVER_CAP_SIZE];
    bool split_mode;
};

/*******************************************************************************
 * Inline Functions
 ******************************************************************************/

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

#endif
#endif /* _DRV_EDPTX_H_ */
