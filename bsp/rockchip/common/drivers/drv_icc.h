/**
  * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_icc.h
  * @version V0.1
  * @brief   interconnect driver head file
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-06-26     Canyang He      first implementation
  *
  ******************************************************************************
  */

#ifndef _DRV_ICC_H_
#define _DRV_ICC_H_

#include <rtthread.h>
#include <soc.h>
#include "hal_base.h"

/**
 * @brief  used for struct HAL_ICC_INIT init
 */
#define INIT_ICC(ID, ...) \
    [ID] = { .id = ID, __VA_ARGS__ }
#define ICC_P0(P0) .init.p0 = P0, .valid.p0 = 1
#define ICC_P1(P1) .init.p1 = P1, .valid.p1 = 1
#define ICC_MODE(MODE) .init.mode = MODE, .valid.mode = 1
#define ICC_BW(BW) .init.bandwidth = BW, .valid.bandwidth = 1
#define ICC_SAT(SAT) .init.saturation = SAT, .valid.saturation = 1
#define ICC_EXTPRI(EXT) .init.extPrio = EXT, .valid.extPrio = 1
#define ICC_SHAP(SH) .init.shaping = SH, .valid.shaping = 1

/**
 * @brief  control command
 */
#define RT_DEVICE_CTRL_ICC_GET_CONFIG     (1)
#define RT_DEVICE_CTRL_ICC_SET_CONFIG     (2)
#define RT_DEVICE_CTRL_ICC_GET_PRIO       (3)
#define RT_DEVICE_CTRL_ICC_SET_PRIO       (4)
#define RT_DEVICE_CTRL_ICC_GET_SHAPING    (5)
#define RT_DEVICE_CTRL_ICC_SET_SHAPING    (6)

/**
 * @brief  control argument
 */
union ICC_ARGS
{
    struct
    {
        eICC_Id id;
        struct HAL_ICC_CONFIG config;
    } cfg;
    struct
    {
        eICC_Id id;
        uint32_t p0;
        uint32_t p1;
    } prio;
    struct
    {
        eICC_Id id;
        uint32_t shaping;
    } shaping;
};
void rt_hw_icc_config(struct HAL_ICC_INIT *icc_inits);

#endif // _DRV_ICC_H_
