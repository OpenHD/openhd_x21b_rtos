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
#include "drv_heap.h"
#include "drv_uart.h"
#include "drv_cache.h"
#include "drv_opp.h"
#include "hal_base.h"
#include "hal_bsp.h"
#include "iomux.h"

#ifdef RT_USING_GMAC
#include "drv_gmac.h"
#endif

#ifdef HAL_PWR_MODULE_ENABLED
#include "drv_regulator.h"
#endif

#ifdef RT_USING_CODEC_AW85805
#include "aw85805.h"
#endif

#ifdef RT_USING_CODEC_ES7210
#include "es7210.h"
#endif

#ifdef RT_USING_I2C
#include "drv_i2c.h"
#endif

#if defined(RT_USING_ICC)
#include "drv_icc.h"
#endif

#ifdef RT_USING_PWM_REMOTECTL
#include "drv_pwm_remotectl.h"
#endif

#ifdef RT_USING_RKPLAYER_APP
#include "rkplayer.h"
#endif

#ifdef RT_USING_SDIO
#include "drv_sdio.h"
#include <drivers/mmcsd_core.h>
#endif

#ifdef RT_USING_PM
#include "drv_pm.h"
#endif

extern const struct clk_init clk_inits[];

#if defined(RT_USING_ICC)
extern struct HAL_ICC_INIT icc_inits[];
#endif

#ifdef RT_USING_GMAC
const struct rockchip_eth_config rockchip_eth_config_table[] =
{
#ifdef RT_USING_GMAC0
    {
        .id = GMAC,
        .mode = RMII_MODE,
        .phy_addr = 0,
        .external_clk = false,
        .reset_gpio_bank = GPIO3,
        .reset_gpio_num = GPIO_PIN_A1,
        .reset_delay_ms = {1, 20, 100},
    },
#endif
};
#endif

#ifdef RT_USING_I2C
const struct rockchip_i2c_config rockchip_i2c_config_table[] =
{
    {
        .id = I2C1,
        .speed = I2C_400K,
    },
    { /* sentinel */ }
};
#endif

#ifdef RT_USING_SDIO
struct rk_mmc_platform_data rk_mmc_table[] =
{
#ifdef RT_USING_SDIO0
    {
        .flags = MMCSD_BUSWIDTH_4 | MMCSD_MUTBLKWRITE | MMCSD_SUP_SDIO_IRQ | MMCSD_SUP_HIGHSPEED,
        .irq = SDMMC_IRQn,
        .base = MMC_BASE,
        .clk_id = CCLK_SDMMC,
        .clk_gate = CCLK_SRC_SDMMC_GATE,
        .hclk_gate = HCLK_SDMMC_GATE,
        .freq_min = 100000,
        .freq_max = 50000000,
        .control_id = 0,
        .is_pwr_gpio = true, /* using gpio to control power */
        .pwr_gpio = GPIO0,
        .pwr_gpio_bank = GPIO_BANK0,
        .pwr_gpio_pin = GPIO_PIN_A3,
    },
#endif
    { /* sentinel */ },
};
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

#if defined(RT_USING_UART1)
const struct uart_board g_uart1_board =
{
    .baud_rate = UART_BR_1500000,
    .dev_flag = ROCKCHIP_UART_SUPPORT_FLAG_DEFAULT,
    .bufer_size = RT_SERIAL_RB_BUFSZ,
    .name = "uart1",
};
#endif /* RT_USING_UART1 */

#if defined(RT_USING_UART2)
const struct uart_board g_uart2_board =
{
    .baud_rate = UART_BR_1500000,
    .dev_flag = ROCKCHIP_UART_SUPPORT_FLAG_DEFAULT,
    .bufer_size = RT_SERIAL_RB_BUFSZ,
    .name = "uart2",
};
#endif /* RT_USING_UART2 */

#ifdef HAL_PWR_MODULE_ENABLED
#ifdef RT_USING_PWM_REGULATOR
struct pwr_pwm_info_desc pwm_pwr_desc[] =
{
    {
        .name = "pwm0",
        .chanel = 0,
        .invert = true,
    },
    { /* sentinel */ },
};
#endif /* RT_USING_PWM_REGULATOR */
struct regulator_desc regulators[] =
{
#ifdef RT_USING_PWM_REGULATOR
    {
        .flag = REGULATOR_FLG_PWM | REGULATOR_FLG_LOCK,
        .desc.pwm_desc = {
            .flag = DESC_FLAG_LINEAR(PWR_CTRL_VOLT_RUN | PWR_CTRL_PWR_EN),
            .info = {
                .pwrId = PWR_ID_DSP_CORE,
            },
            .pwrId = PWR_ID_DSP_CORE,
            .period = 25000,
            .minVolt = 807000,
            .maxVlot = 1110000,
            .voltage = 907000,
            .pwm = &pwm_pwr_desc[0],
        },
        .setup_fixed = 336,
    },
#endif /* RT_USING_PWM_REGULATOR */
    { /* sentinel */ },
};
const struct regulator_init regulator_inits[] =
{
#ifdef RT_USING_PWM_REGULATOR
    REGULATOR_INIT("vdd_dsp",        PWR_ID_DSP_CORE,       950000,   1, 950000,  1),
#endif /* RT_USING_PWM_REGULATOR */
    { /* sentinel */ },
};
#endif /* HAL_PWR_MODULE_ENABLED */

#ifdef RT_USING_PWM_REMOTECTL
const struct remotectl_pwm_info rtl_pwm_info_table[] =
{
    {
        .name = "pwm0",
        .channel = 3,
        .pwrmatch_value = 0xdf20fb04,
        .rtl_usercode = 0x04fb,
        .usercode_chk = false,
    },
    { /* sentinel */ }
};
#endif

#ifdef RT_USING_CODEC_AW85805
const struct aw85805_board_cfg aw85805_devices[] =
{
    {
        .id = 0,
        .i2c_bus_name = "i2c1",
        .i2c_addr = 0x34,
        .pdn_gpio_bank = GPIO_BANK3,
        .pdn_gpio_grp = GPIO3,
        .pdn_gpio_pin = GPIO_PIN_A2,
        .adr_gpio_bank = GPIO_BANK3,
        .adr_gpio_grp = GPIO3,
        .adr_gpio_pin = GPIO_PIN_A3,
    },
    { .id = 1, .i2c_bus_name = "i2c1", .i2c_addr = 0x35 },
    { .id = 2, .i2c_bus_name = "i2c1", .i2c_addr = 0x36, .pbtl = 1 },
    { .id = -1 },
};
#endif

#ifdef RT_USING_CODEC_ES7210
struct es7210_priv es7210_privs[] =
{
    {
        .name = "es7210_0",
        .i2c_bus = "i2c1",
        .i2c_addr = 0x40,
        .mclk_fs = RATIO_256,
        .mode = NORMAL_I2S,
        .mic_type = ANALOG_MIC,
        .gain = GAIN_21db,
        .bit_width = BIT_WIDTH_32,
    }
};

struct es7210_devices es7210_devs =
{
    .dev_num = 1,
    .devs = es7210_privs,
};
#endif

#ifdef RT_USING_RKPLAYER_APP
const struct rkplayer_config_info config_info_table[] =
{
    {
        .uart_port = "uart1",
        .spidif_in = "spdif0",
        .i2s_in = "sai1",
        .aux_in = "sai4",
        .opt_in = "spdif0",
        .bt_in = "sai0",
        .bt_slave = false,
        .led_name = "aip1640",
    },
};
#endif

#if defined(RT_USING_OPP)
static struct rk_opp dsp_opps[] =
{
    {.rate = 700000000, .volt = 962500, .volt_min = 950000, .len = 29},
};

static const struct rk_pvtm_config dsp_pvtm_cfg =
{
    .base = DSP_GRF_BASE,
    .offset = 0x1b8,
    .freq = 700000000,
    .volt = 950000,
    .volt_step = 12500,
    .len_step = 1,
    .tsadc_ch = 0,
    .ref_temp = 35,
    .temp_prop = {163, 289},
};

static const struct rk_pvtm_table dsp_pvtm_tbl[] =
{
    {.value = 0,    .sel = 0},
    {.value = 745,  .sel = 1},
    {.value = 785,  .sel = 2},
    {.value = 800,  .sel = 3},
    {.value = 815,  .sel = 4},
    {.value = 830,  .sel = 5},
    {.value = 845,  .sel = 6},
    {.value = 860,  .sel = 7},
    {.value = UINT_MAX},
};

struct rk_opp_table g_opp_table[] =
{
    {
        .name = "dsp_opp_table",
        .opps = dsp_opps,
        .num_opps = HAL_ARRAY_SIZE(dsp_opps),
        .pvtm_cfg = &dsp_pvtm_cfg,
        .pvtm_tbl = dsp_pvtm_tbl,
        .clk_id = CLK_DSP,
        .pvtm_sel = UINT_MAX,
        .pwr_id = PWR_ID_DSP_CORE,
        .init_freq = 700000000,
    },
    { /* sentinel */ },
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

#ifdef RT_USING_PM
    rk_rt_pm_init();
#endif
    /* Initial usart deriver, and set console device */
    rt_hw_usart_init();

    clk_init(clk_inits, true);

#if defined(RT_USING_ICC)
    rt_hw_icc_config(icc_inits);
#endif

#ifdef HAL_PWR_MODULE_ENABLED
    regulator_desc_init(regulators);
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
