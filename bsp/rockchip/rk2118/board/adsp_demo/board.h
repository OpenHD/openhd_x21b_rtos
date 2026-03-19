/*
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-02-07     Cliff Chen   first implementation
 */

#ifndef __BOARD_H__
#define __BOARD_H__

#include "board_base.h"

#ifdef RT_USING_RK_FSXN
#define FSXN_SAI_ID               DAI_ID_SAI0
#define FSXN_0_IRQ_PIN            BANK_PIN(GPIO_BANK4, 1)
#define FSXN_1_IRQ_PIN            BANK_PIN(GPIO_BANK3, 4)
#endif

#endif
