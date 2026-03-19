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

extern const struct clk_init clk_inits[];

#if defined(RT_USING_ICC)
extern struct HAL_ICC_INIT icc_inits[];
#endif

#ifdef RT_USING_FLEXBUS_I2C
const struct FLEXBUS_I2C_CONFIG flexbus_i2c_config_table[] =
{
    {
        .pLsReg = FLEXBUS_LS_CH0,
        .mode = FLEXBUS_I2C_SLAVE,
        .dataMode = FLEXBUS_I2C_CPU,
        .dmaAddrMode = FLEXBUS_I2C_DMA_ADDR_OFFSET,
        .regLen = 1,
    },
    { /* sentinel */ }
};
#endif /* RT_USING_FLEXBUS_I2C */

#if defined(RT_USING_UART0)
const struct uart_board g_uart0_board =
{
    .baud_rate = UART_BR_1500000,
    .dev_flag = ROCKCHIP_UART_SUPPORT_FLAG_DEFAULT,
    .bufer_size = RT_SERIAL_RB_BUFSZ,
    .name = "uart0",
};
#endif /* RT_USING_UART0 */

/**
 * This function will initial Pisces board.
 */
void rt_hw_board_init()
{
    /* HAL_Init */
    HAL_Init();

    /* hal bsp init */
    BSP_Init();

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
