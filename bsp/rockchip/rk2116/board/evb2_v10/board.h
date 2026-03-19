/*
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-08     Jason Zhu    first implementation
 */

#ifndef __BOARD_H__
#define __BOARD_H__

#include "board_base.h"

#define USB_OTG_HOST0_VBUS_PIN    BANK_PIN(GPIO_BANK5, 9)

#ifdef RT_USING_RK_FSXN
#define FSXN_SAI_ID               DAI_ID_SAI0
#define FSXN_0_IRQ_PIN            BANK_PIN(GPIO_BANK1, 10)
#define FSXN_1_IRQ_PIN            BANK_PIN(GPIO_BANK1, 9)
#endif

#endif
