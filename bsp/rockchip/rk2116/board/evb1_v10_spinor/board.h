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

#ifdef RT_USING_CEC
#undef  CEC_HPD_IRQ_PIN
#define CEC_HPD_IRQ_PIN       BANK_PIN(GPIO_BANK0, 16)
#undef  CEC_I2C_DEV
#define CEC_I2C_DEV           "i2c3"
#endif

#define RT_USING_BVALID_IRQ
#define USB_OTG_HOST0_VBUS_PIN    BANK_PIN(GPIO_BANK0, 6)

#ifdef RT_USING_IT6632X

#define IT6632X_INT_GPIO_BANK     GPIO_BANK5
#define IT6632X_INT_GPIO          GPIO_PIN_A4
#define IT6632X_INT_PIN           BANK_PIN(GPIO_BANK5, 4)
#define IT6632X_INT_PIN_FUNC_GPIO PIN_CONFIG_MUX_FUNC0

#define IT6632X_USE_RXMUTE_PIN
#define IT6632X_RXMUTE_GPIO_BANK     GPIO_BANK5
#define IT6632X_RXMUTE_GPIO          GPIO_PIN_A3
#define IT6632X_RXMUTE_PIN           BANK_PIN(GPIO_BANK5, 3)
#define IT6632X_RXMUTE_PIN_FUNC_GPIO PIN_CONFIG_MUX_FUNC0
#define IT6632X_RXMUTE_UNMUTE        PIN_LOW

#define IT6632X_DEVICE_NAME       "it6632x"

#define IT6632X_I2C_ADDR          (0x58)
#define IT6632X_I2C_DEV           "i2c4"

#ifdef RT_IT6632X_FW_UPGRADE
/**
* In the hardware design of the evb1v20 + ite6632x ext
* board, the i2c used for upgrading is not actually
* connected. This is just an example. Please Config
* ONFIG_RT_IT6632X_FW_UPGRADE = y, make modifications
* based on the actual hardware design and configure
* the iomux in iomux.c at the same time.
*/
#define IT6632X_ISP_ADDR         0x5c
#define IT6632X_ISP_DEV         "i2c5"
#endif

#endif

#ifdef RT_USING_EP91A7P

#define EP91A7P_INT_GPIO_BANK     GPIO_BANK5
#define EP91A7P_INT_GPIO          GPIO_PIN_A4
#define EP91A7P_INT_PIN           BANK_PIN(GPIO_BANK5, 4)
#define EP91A7P_INT_PIN_FUNC_GPIO PIN_CONFIG_MUX_FUNC0

#define EP91A7P_USE_RXMUTE_PIN
#define EP91A7P_RXMUTE_GROP          GPIO5
#define EP91A7P_RXMUTE_GPIO_BANK     GPIO_BANK5
#define EP91A7P_RXMUTE_GPIO          GPIO_PIN_A3
#define EP91A7P_RXMUTE_PIN           BANK_PIN(GPIO_BANK5, 3)
#define EP91A7P_RXMUTE_PIN_FUNC_GPIO PIN_CONFIG_MUX_FUNC0
#define EP91A7P_RXMUTE_UNMUTE        PIN_LOW

#define EP91A7P_DEVICE_NAME        "ep91a7p"
#define EP91A7P_I2C_ADDR           (0x61)
#define EP91A7P_ISP_ADDR           (0x28)
#define EP91A7P_I2C_DEV            "i2c4"

#endif

#ifdef RT_USING_AIP1640
#define AIP1640_CLK_GPIO_BANKC       GPIO2
#define AIP1640_CLK_GPIO             GPIO_PIN_B4
#define AIP1640_DATA_GPIO_BANKC      GPIO2
#define AIP1640_DATA_GPIO            GPIO_PIN_B5
#define LED_PWR_GPIO_BANK            GPIO2
#define LED_PWR_GPIO                 GPIO_PIN_B6
#endif

#define ROTARY_A_GPIO_BANKC        GPIO_BANK4
#define ROTARY_A_GPIO              GPIO_PIN_B1
#define ROTARY_A_PIN               BANK_PIN(GPIO_BANK4, 9)

#define ROTARY_B_GPIO_BANKC        GPIO_BANK4
#define ROTARY_B_GPIO              GPIO_PIN_B2
#define ROTARY_B_PIN               BANK_PIN(GPIO_BANK4, 10)

#define ROTARY_KEY_GPIO_BANKC      GPIO_BANK0
#define ROTARY_KEY_GPIO            GPIO_PIN_A0
#define ROTARY_KEY_PIN             BANK_PIN(GPIO_BANK0, 0)

#ifdef RT_USING_USB_HOST
#define USB_PWR_GPIO_GROP          GPIO0
#define USB_PWR_GPIO               GPIO_PIN_A6
#endif

#endif
