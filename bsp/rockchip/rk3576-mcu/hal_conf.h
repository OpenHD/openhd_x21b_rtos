/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Copyright (c) 2020 Fuzhou Rockchip Electronics Co., Ltd
 */

/**
 * @file  hal_conf_template.h
 */

#ifndef _HAL_CONF_H_
#define _HAL_CONF_H_

#include "rtconfig.h"

#define SOC_RK3576
#define HAL_MCU_CORE
#define HAL_BUS_MCU_CORE

/* Cache maintain need the decoded addr, it must be matched with pre-loader */
#if defined(RT_ROCKCHIP_MOS)
#define HAL_CACHE_DECODED_ADDR_BASE          0
#define MOS_SPINLOCK_OWNER_ID                11
#else
#define HAL_CACHE_DECODED_ADDR_BASE          0x47800000
#endif

#define SYS_TIMER TIMER11 /* System timer designation (RK TIMER) */

#if defined(RT_USING_CACHE)
#define HAL_DCACHE_MODULE_ENABLED
#define HAL_ICACHE_MODULE_ENABLED
#endif

#ifdef RT_USING_EDPTX
#define HAL_EDPTX_MODULE_ENABLED
#endif

#ifdef RT_USING_HDPTXPHY
#define HAL_HDPTXPHY_MODULE_ENABLED
#endif

#if defined(RT_USING_I2C)
#define HAL_I2C_MODULE_ENABLED
#endif

#ifdef RT_USING_TSADC
#define HAL_TSADC_MODULE_ENABLED
#define TSADC_NONLINEAR
#endif

#ifdef RT_USING_UART
#define HAL_UART_MODULE_ENABLED
#endif

#ifdef RT_USING_WDT
#define HAL_WDT_MODULE_ENABLED
#define HAL_WDT_DYNFREQ_FEATURE_ENABLED
#endif

#ifdef RT_USING_SPI
#define HAL_SPI_MODULE_ENABLED
#endif

#ifdef RT_USING_32K_TICK_SRC
#define SYSTICK_EXT_SRC      32768
#else
#define SYSTICK_EXT_SRC      PLL_INPUT_OSC_RATE
#endif

#ifdef RT_USING_PIN
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PINCTRL_MODULE_ENABLED
#define HAL_GPIO_VIRTUAL_MODEL_FEATURE_ENABLED
#if defined(RT_ROCKCHIP_MOS)
#define HAL_GPIO_VIRTUAL_GROUP_USED 1 /* EXP1 */
#else
#define HAL_GPIO_VIRTUAL_GROUP_USED 2 /* EXP2 */
#endif
#endif

#ifdef RT_USING_CRU
#define HAL_CRU_MODULE_ENABLED
#ifdef RT_ROCKCHIP_MOS
#define HAL_CRU_CLK_ALWAYS_ON
#endif
#endif

#ifdef RT_USING_PWM
#define HAL_PWM_MODULE_ENABLED
#endif

#ifdef RT_USING_SARADC
#define HAL_SARADC_MODULE_ENABLED
#endif

#ifdef RT_USING_VOP2
#define HAL_VOP2_MODULE_ENABLED
#endif

#define HAL_INTMUX_MODULE_ENABLED
#define HAL_IRQ_HANDLER_MODULE_ENABLED
#define HAL_NVIC_MODULE_ENABLED
#define HAL_SPINLOCK_MODULE_ENABLED
#define HAL_HWSPINLOCK_MODULE_ENABLED
#define HAL_SYSTICK_MODULE_ENABLED
#define HAL_TIMER_MODULE_ENABLED
#define HAL_MBOX_MODULE_ENABLED

#endif /* _HAL_CONF_H_ */

