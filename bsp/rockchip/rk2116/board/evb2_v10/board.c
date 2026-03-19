/*
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-08     Jason Zhu    first implementation
 */

#include <rthw.h>
#include <rtthread.h>

#include "board.h"
#include "cpuport.h"
#include "drv_clock.h"
#if defined(RT_USING_ICC)
#include "drv_icc.h"
#endif
#include "drv_uart.h"
#include "drv_cache.h"
#include "hal_base.h"
#include "hal_bsp.h"
#include "iomux.h"

#ifdef RT_USING_CODEC_RK751
#include "rk751.h"
#endif

extern const struct clk_init clk_inits[];

#if defined(RT_USING_ICC)
extern struct HAL_ICC_INIT icc_inits[];
#endif

#if defined(RT_USING_UART0)
const struct uart_board g_uart0_board =
{
    .baud_rate = UART_BR_1500000,
    .dev_flag = ROCKCHIP_UART_SUPPORT_FLAG_DEFAULT,
    .bufer_size = RT_SERIAL_RB_BUFSZ,
    .name = "uart0",
};
#endif /* RT_USING_UART0 */

#if defined(RT_USING_UART2)
const struct uart_board g_uart2_board =
{
    .baud_rate = UART_BR_1500000,
    .dev_flag = ROCKCHIP_UART_SUPPORT_FLAG_DEFAULT,
    .bufer_size = RT_SERIAL_RB_BUFSZ,
    .name = "uart2",
};
#endif /* RT_USING_UART2 */

#ifdef RT_USING_CODEC_RK751
const struct rk751_board_cfg rk751_devices[] =
{
    {
        .id = 0,
        .i2c_bus_name = "i2c1",
        .i2c_addr = 0x6a,
        .stb_gpio_bank = GPIO_BANK5,
        .stb_gpio_grp =  GPIO5,
        .stb_gpio_pin =  GPIO_PIN_B2,
        .mute_gpio_bank = GPIO_BANK5,
        .mute_gpio_grp =  GPIO5,
        .mute_gpio_pin =  GPIO_PIN_B3,
        .fault_gpio_pin = GPIO_BANK3,
        .fault_gpio_grp = GPIO3,
        .fault_gpio_pin = GPIO_PIN_B0,
        .warn_gpio_pin = GPIO_BANK3,
        .warn_gpio_grp = GPIO3,
        .warn_gpio_pin = GPIO_PIN_B1,
    },
    {
        .id = 1,
        .i2c_bus_name = "i2c1",
        .i2c_addr = 0x6b,
        .fault_gpio_pin = GPIO_BANK3,
        .fault_gpio_grp = GPIO3,
        .fault_gpio_pin = GPIO_PIN_B2,
        .warn_gpio_pin = GPIO_BANK3,
        .warn_gpio_grp = GPIO3,
        .warn_gpio_pin = GPIO_PIN_B3,
    },
    {
        .id = 2,
        .i2c_bus_name = "i2c1",
        .i2c_addr = 0x6c,
        .fault_gpio_pin = GPIO_BANK3,
        .fault_gpio_grp = GPIO3,
        .fault_gpio_pin = GPIO_PIN_B4,
        .warn_gpio_pin = GPIO_BANK3,
        .warn_gpio_grp = GPIO3,
        .warn_gpio_pin = GPIO_PIN_B5,
    },
    {
        .id = 3,
        .i2c_bus_name = "i2c1",
        .i2c_addr = 0x6d,
        .fault_gpio_pin = GPIO_BANK3,
        .fault_gpio_grp = GPIO3,
        .fault_gpio_pin = GPIO_PIN_B6,
        .warn_gpio_pin = GPIO_BANK3,
        .warn_gpio_grp = GPIO3,
        .warn_gpio_pin = GPIO_PIN_B7,
    },
    { .id = -1 },
};
#endif

/**
 * This function will initial Pisces board.
 */
void rt_hw_board_init()
{
    /* HAL_Init */
    HAL_Init();

    /* spinlock init */
    spinlock_init();

    /* hal bsp init */
    BSP_Init();

#ifndef SMODE_RTOS
    arch_cpu_init();
#endif

    rt_memory_heap_init();
#ifdef RT_USING_PIN
    rt_hw_iomux_config();
#endif
    /* Initial usart deriver, and set console device */
    rt_hw_usart_init();

    clk_init(clk_inits, true);

#if defined(RT_USING_ICC)
    rt_hw_icc_config(icc_inits);
#endif

#ifdef RT_USING_CONSOLE
    rt_console_set_device(RT_CONSOLE_DEVICE_NAME);
#endif

    rt_hw_idle_hook_init();
    /* Call components board initial (use INIT_BOARD_EXPORT()) */
#ifdef RT_USING_COMPONENTS_INIT
    rt_components_board_init();
#endif
    rt_hw_ticksetup();
}
