/**
  * Copyright (c) 2024 Rockchip Electronic Co.,Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_remotectl.c
  * @version V0.1
  * @brief   remote control driver
  *
  * Change Logs:
  * Date           Author          Notes
  * 2024-02-25     Zhenke Fan     first implementation
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>
#include "hal_base.h"

#ifdef RT_USING_PWM_REMOTECTL
#include <string.h>
#include "drv_pwm_remotectl.h"
#include "hal_bsp.h"
#include "drv_clock.h"
#include "hal_base.h"

#define RK_PWM_REMOTECTL_DEBUG 0
#if RK_PWM_REMOTECTL_DEBUG
#define rk_pwm_remotectl_dbg(dev, fmt, ...) \
do { \
    rt_kprintf("%s:", ((struct rt_device *)dev)->parent.name); \
    rt_kprintf(fmt, ##__VA_ARGS__); \
} while(0)
#else
#define rk_pwm_remotectl_dbg(dev, fmt, ...) \
do { \
} while(0)
#endif

#define  RT_PWM_REMOTECTL_SRC_CLK     HAL_PWM_SELECT_CLK_PWM_OSC

struct rockchip_pwm_remotectl
{
    struct rt_device parent;
    struct rt_device_pwm dev;
    const char *name;
    /* Hal */
    struct PWM_HANDLE instance;
    const struct HAL_PWM_DEV *hal_dev;
    struct clk_gate *clk_gate;
    struct clk_gate *pclk_gate;
    struct PWM_MATCH *pMatch;

    rt_uint32_t freq;
    bool is_wake_up;
    rt_sem_t sem;
    struct rt_remotectl_drvdata *data;
    rt_timer_t timer;
    /* irq handler */
    rt_isr_handler_t irq_handler;
};

rt_uint32_t timeout = RT_TICK_PER_SECOND * 130 / 1000;

RT_WEAK const struct remotectl_pwm_info rtl_pwm_info_table[] = {0};

static void rockchip_pwm_remotectl_irq(struct rockchip_pwm_remotectl *pwm_remotectl);
#define DEFINE_ROCKCHIP_PWM_REMOTECTL(ID)      \
static void rockchip_pwm_remotectl_##ID##_irq(int irq, void *param);   \
static struct rockchip_pwm_remotectl pwm_remotectl##ID =                        \
{                                                           \
    .hal_dev = &g_pwm##ID##Dev,                             \
    .name = "remote"#ID,                                    \
    .irq_handler = rockchip_pwm_remotectl_##ID##_irq,                  \
};                                                          \
static void rockchip_pwm_remotectl_##ID##_irq(int irq, void *param)    \
{                                                           \
    rockchip_pwm_remotectl_irq(&pwm_remotectl##ID);                             \
}
DEFINE_ROCKCHIP_PWM_REMOTECTL(0)

static struct rockchip_pwm_remotectl *const rockchip_pwm_remotectl_table[] =
{
    &pwm_remotectl0,
    RT_NULL
};

static void rockchip_pwm_remotectl_timer(void *parameter)
{
    struct rockchip_pwm_remotectl *pwm_remotectl = (struct rockchip_pwm_remotectl *)parameter;
    pwm_remotectl->data->key.press = 0;
    rt_sem_release(pwm_remotectl->sem);
    pwm_remotectl->data->count = 0;
    pwm_remotectl->data->state = RMC_PRELOAD;
}

static void rockchip_pwm_remotectl_prase_data(struct rockchip_pwm_remotectl *pwm_remotectl, uint32_t data)
{
    switch (pwm_remotectl->data->state)
    {
    case RMC_PRELOAD:
        if (data > RT_PWM_TIME_HPRE_MIN && data < RT_PWM_TIME_HPRE_MAX)
        {
            pwm_remotectl->data->count = 0;
            pwm_remotectl->data->state = RMC_USERCODE;
            pwm_remotectl->data->code = 0;
        }
        else
        {
            pwm_remotectl->data->count = 0;
            pwm_remotectl->data->state = RMC_PRELOAD;
        }
        break;
    case RMC_USERCODE:
        if (pwm_remotectl->data->count <= 8)
        {
            if (data > RT_PWM_TIME_HDONE_MIN && data < RT_PWM_TIME_HDONE_MAX)
            {
                pwm_remotectl->data->code += (1 << (pwm_remotectl->data->count - 1));
            }
            if (pwm_remotectl->data->count == 8)
            {
                pwm_remotectl->data->usercode = pwm_remotectl->data->code;
                pwm_remotectl->data->code = 0;
            }
        }
        else if (pwm_remotectl->data->count <= 16)
        {
            if (data > RT_PWM_TIME_HDONE_MIN && data < RT_PWM_TIME_HDONE_MAX)
            {
                pwm_remotectl->data->code += (1 << (pwm_remotectl->data->count - 9));
            }
        }

        if (pwm_remotectl->data->count == 16)
        {
            pwm_remotectl->data->usercode = (pwm_remotectl->data->usercode << 8) | pwm_remotectl->data->code;
            if (pwm_remotectl->data->usercode == rtl_pwm_info_table[0].rtl_usercode)
            {
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_GETDATA;
                pwm_remotectl->data->code = 0;
            }
            else
            {
                if (rtl_pwm_info_table[0].usercode_chk)
                {
                    rt_kprintf("remotectl err usercode 0x%04x, expect 0x%04x\n", pwm_remotectl->data->usercode, rtl_pwm_info_table[0].rtl_usercode);
                    pwm_remotectl->data->count = 0;
                    pwm_remotectl->data->state = RMC_PRELOAD;
                }
                else
                {
                    pwm_remotectl->data->count = 0;
                    pwm_remotectl->data->state = RMC_GETDATA;
                    pwm_remotectl->data->code = 0;
                }
            }
        }
        break;
    case RMC_GETDATA:
        if (pwm_remotectl->data->count <= 8)
        {
            if (data > RT_PWM_TIME_HDONE_MIN && data < RT_PWM_TIME_HDONE_MAX)
            {
                pwm_remotectl->data->code += (1 << (pwm_remotectl->data->count - 1));
            }
            if (pwm_remotectl->data->count == 8)
            {
                pwm_remotectl->data->key.keycode = pwm_remotectl->data->code;
            }
        }
        else if (pwm_remotectl->data->count <= 16)
        {
            if (data > RT_PWM_TIME_HDONE_MIN && data < RT_PWM_TIME_HDONE_MAX)
            {
                pwm_remotectl->data->code += (1 << (pwm_remotectl->data->count - 9));
            }
        }

        if (pwm_remotectl->data->count == 16)
        {
            if (pwm_remotectl->data->code == 0xff)
            {
                rk_pwm_remotectl_dbg(pwm_remotectl, " get ir keycode 0x%0x down\n", pwm_remotectl->data->key.keycode);
                pwm_remotectl->data->key.press = 1;
                rt_sem_release(pwm_remotectl->sem);
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_SEQUENCE;
                if (pwm_remotectl->timer)
                    rt_timer_start(pwm_remotectl->timer);
            }
            else
            {
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_PRELOAD;
            }
        }
        break;
    case RMC_SEQUENCE:
        if (pwm_remotectl->timer)
        {
            rt_timer_stop(pwm_remotectl->timer);
            rt_timer_start(pwm_remotectl->timer);
        }
        if (pwm_remotectl->data->count == 1)
        {
            if (!(data > RT_PWM_TIME_DATA_OVER_MIN &&
                    data < RT_PWM_TIME_DATA_OVER_MAX))
            {
                if (pwm_remotectl->timer)
                {
                    rt_timer_stop(pwm_remotectl->timer);
                }
                pwm_remotectl->data->key.press = 0;
                rt_sem_release(pwm_remotectl->sem);
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_PRELOAD;
            }
        }
        else if ((pwm_remotectl->data->count) % 2 == 0)
        {
            if (!(data > RK_PWM_TIME_RPT_MIN && data < RK_PWM_TIME_RPT_MAX))
            {
                if (pwm_remotectl->timer)
                {
                    rt_timer_stop(pwm_remotectl->timer);
                }
                pwm_remotectl->data->key.press = 0;
                rt_sem_release(pwm_remotectl->sem);
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_PRELOAD;
            }
        }
        else
        {
            if (!(data > RT_PWM_TIME_SEQ1_MIN && data < RT_PWM_TIME_SEQ1_MAX))
            {
                if (pwm_remotectl->timer)
                {
                    rt_timer_stop(pwm_remotectl->timer);
                }
                pwm_remotectl->data->key.press = 0;
                rt_sem_release(pwm_remotectl->sem);
                pwm_remotectl->data->count = 0;
                pwm_remotectl->data->state = RMC_PRELOAD;
            }
            else
            {
                rk_pwm_remotectl_dbg(pwm_remotectl, " get ir repeat keycode %0x \n", pwm_remotectl->data->key.keycode);
                if (pwm_remotectl->data->key.press)
                    rt_sem_release(pwm_remotectl->sem);
            }
        }
        break;
    default:
        rk_pwm_remotectl_dbg(pwm_remotectl, " Unsupport remote_control state: 0x%lx\n", pwm_remotectl->data->state);
        break;
    }
}

static void rockchip_pwm_remotectl_irq(struct rockchip_pwm_remotectl *pwm_remotectl)
{
    struct PWM_HANDLE *pPWM = RT_NULL;
    int i;

    RT_ASSERT(pwm_remotectl != RT_NULL);
    pPWM = &pwm_remotectl->instance;

    rt_interrupt_enter();

#if (PWM_MAIN_VERSION(PWM_VERSION_ID) >= 4)
    for (i = 0; i < pPWM->channelNum; i++)
    {
        HAL_PWM_ChannelIRQHandler(pPWM, i);
        if (pPWM->pChHandle[i].mode == HAL_PWM_CAPTURE)
        {
            rk_pwm_remotectl_dbg(pwm_remotectl, " chanel%d pos cycles = %8ld and neg cycles = %8ld freq %8ld\n", i,
                                 pPWM->pChHandle[i].result.posCycles, pPWM->pChHandle[i].result.negCycles, pPWM->freq);
            if (!pwm_remotectl->is_wake_up)
            {
                pwm_remotectl->is_wake_up = true;
                rt_uint32_t keycode = HAL_PWM_GetPwrKeyCaptureValue(pPWM, rtl_pwm_info_table[0].channel);
                HAL_PWM_EnableCaptureInt(pPWM, rtl_pwm_info_table[0].channel, HAL_PWM_CAP_HPR_INT);
                pwm_remotectl->data->key.press = 0;
                pwm_remotectl->data->key.keycode = (keycode >> 16) & 0xff;
                rt_sem_release(pwm_remotectl->sem);
            }
            rockchip_pwm_remotectl_prase_data(pwm_remotectl, pPWM->pChHandle[i].result.posCycles * 1000000LL / pwm_remotectl->freq);
            pwm_remotectl->data->count++;
        }
    }
#else
    HAL_PWM_IRQHandler(pPWM);

    for (i = 0; i < HAL_PWM_NUM_CHANNELS; i++)
    {
        if (pPWM->mode[i] == HAL_PWM_CAPTURE)
        {
            rk_pwm_remotectl_dbg(pwm_remotectl, " chanel%d period cycles = %ld\n", i, pPWM->result[i].period);
            if (!pwm_remotectl->is_wake_up)
            {
                pwm_remotectl->is_wake_up = true;
                rt_uint32_t keycode = HAL_PWM_GetPwrKeyCaptureValue(pPWM, rtl_pwm_info_table[0].channel);
                HAL_PWM_EnableCaptureInt(pPWM, rtl_pwm_info_table[0].channel, HAL_PWM_CAP_HPR_INT);
                pwm_remotectl->data->key.press = 0;
                pwm_remotectl->data->key.keycode = (keycode >> 16) & 0xff;
                rt_sem_release(pwm_remotectl->sem);
            }
            rockchip_pwm_remotectl_prase_data(pwm_remotectl, pPWM->result[i].period * 1000000LL / pwm_remotectl->freq);
            pwm_remotectl->data->count++;
        }
    }
#endif

    rt_interrupt_leave();
}

static void rockchip_pwm_remotectl_irq_enable(struct rockchip_pwm_remotectl *pwm_remotectl, rt_uint8_t channel)
{
#if (PWM_MAIN_VERSION(PWM_VERSION_ID) >= 4)
    rt_hw_interrupt_install(pwm_remotectl->hal_dev->irqNum[channel], pwm_remotectl->irq_handler, NULL, "0" + channel);
    rt_hw_interrupt_umask(pwm_remotectl->hal_dev->irqNum[channel]);
#else
    rt_hw_interrupt_install(pwm_remotectl->hal_dev->irqNum[0], pwm_remotectl->irq_handler, NULL, NULL);
    rt_hw_interrupt_umask(pwm_remotectl->hal_dev->irqNum[0]);
#endif
}

static int rockchip_pwm_remotectl_set_pwrkeymatch(struct rockchip_pwm_remotectl *pwm_remotectl)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_remotectl != RT_NULL);
    pPWM = &pwm_remotectl->instance;

    pwm_remotectl->pMatch = rt_malloc(sizeof(struct PWM_MATCH));
    if (!pwm_remotectl->pMatch)
    {
        return -RT_ENOMEM;
    }

    pwm_remotectl->pMatch->match[0] = rtl_pwm_info_table[0].pwrmatch_value;
    pwm_remotectl->pMatch->matchCount = 1;
    pwm_remotectl->pMatch->lpreMin = RT_PWM_TIME_LPRE_MIN * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->lpreMax = RT_PWM_TIME_LPRE_MAX * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hpreMin = RT_PWM_TIME_HPRE_MIN * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hpreMax = RT_PWM_TIME_HPRE_MAX * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->ldMin = RT_PWM_TIME_LD_MIN * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->ldMax = RT_PWM_TIME_LD_MAX * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hdZeroMin = RT_PWM_TIME_HDZERO_MIN * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hdZeroMax = RT_PWM_TIME_HDZERO_MAX * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hdOneMin = RT_PWM_TIME_HDONE_MIN * 1LL * pwm_remotectl->freq / 1000000;
    pwm_remotectl->pMatch->hdOneMax = RT_PWM_TIME_HDONE_MAX * 1LL * pwm_remotectl->freq / 1000000;

    HAL_PWM_SetPwrKeyMatch(pPWM, rtl_pwm_info_table[0].channel, pwm_remotectl->pMatch);
    rt_free(pwm_remotectl->pMatch);

    return ret;
}

static int rockchip_pwm_remotectl_init(struct rockchip_pwm_remotectl *pwm_remotectl)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;
    RT_ASSERT(pwm_remotectl != RT_NULL);
    pPWM = &pwm_remotectl->instance;

    pwm_remotectl->timer = rt_timer_create("pwm_remotectl->timer", rockchip_pwm_remotectl_timer, pwm_remotectl, timeout, RT_TIMER_FLAG_ONE_SHOT);
    if (!pwm_remotectl->timer)
    {
        return -RT_ERROR;
    }

    pwm_remotectl->sem = rt_sem_create("dsem", 0, RT_IPC_FLAG_PRIO);
    if (!pwm_remotectl->sem)
    {
        rt_timer_delete(pwm_remotectl->timer);
        return -RT_ERROR;
    }

    pwm_remotectl->data = rt_malloc(sizeof(struct rt_remotectl_drvdata));
    if (!pwm_remotectl->data)
    {
        rt_timer_delete(pwm_remotectl->timer);
        rt_sem_delete(pwm_remotectl->sem);
        return -RT_ENOMEM;
    }
    memset(pwm_remotectl->data, 0x00, sizeof(struct rt_remotectl_drvdata));

    pwm_remotectl->is_wake_up = true;

    clk_enable(pwm_remotectl->pclk_gate);
    clk_enable(pwm_remotectl->clk_gate);

    rockchip_pwm_remotectl_irq_enable(pwm_remotectl, rtl_pwm_info_table[0].channel);

    HAL_PWM_EnableCaptureInt(pPWM, rtl_pwm_info_table[0].channel, HAL_PWM_CAP_HPR_INT);
    HAL_PWM_Enable(pPWM, rtl_pwm_info_table[0].channel, HAL_PWM_CAPTURE);

    if (RT_PWM_REMOTECTL_SRC_CLK == HAL_PWM_SELECT_CLK_PWM_RC)
    {
        pwm_remotectl->freq = 400000;           //400k
    }
    else
    {
        pwm_remotectl->freq = 1000000;          //1M
    }
    HAL_PWM_SetChannelClkFreq(pPWM, rtl_pwm_info_table[0].channel, RT_PWM_REMOTECTL_SRC_CLK, pwm_remotectl->freq);

    HAL_PWM_SetFilter(pPWM, rtl_pwm_info_table[0].channel, 63 * 1000);      //filter_number: bit4 - bit9  0x3f  63us

    ret = rockchip_pwm_remotectl_set_pwrkeymatch(pwm_remotectl);
    if (ret != RT_EOK)
    {
        rt_timer_delete(pwm_remotectl->timer);
        rt_sem_delete(pwm_remotectl->sem);
        rt_free(pwm_remotectl->data);
        clk_disable(pwm_remotectl->clk_gate);
        clk_disable(pwm_remotectl->pclk_gate);
    }

    return ret;
}

static rt_err_t rockchip_pwm_remotectl_control(rt_device_t dev, int cmd, void *args)
{
    rt_err_t ret = RT_EOK;
    struct rockchip_pwm_remotectl *pwm_remotectl = (struct rockchip_pwm_remotectl *)dev->user_data;

    switch (cmd)
    {
    case RT_REMOTECTL_INIT:
        ret = rockchip_pwm_remotectl_init(pwm_remotectl);
        break;
    case RT_REMOTECTL_GET_INFO:
        if (rt_sem_take(pwm_remotectl->sem, RT_WAITING_FOREVER) == RT_EOK)
        {
            if (!pwm_remotectl->data->key.press)
                rk_pwm_remotectl_dbg(pwm_remotectl, " get ir keycode 0x%0x up\n", pwm_remotectl->data->key.keycode);
            *(struct rt_remotectl_keycode *)args = pwm_remotectl->data->key;
        }
        break;
    default:
        ret = -RT_ERROR;
        rk_pwm_remotectl_dbg(pwm_remotectl, " Unsupport remote_control cmd: 0x%x\n", cmd);
        break;
    }

    return ret;
}

#ifdef RT_USING_DEVICE_OPS
const static struct rt_device_ops remotectl_ops =
{
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    rockchip_pwm_remotectl_control,
};
#endif

#if defined(RT_USING_PM)
static int rt_remotectl_pm_suspend(const struct rt_device *device, rt_uint8_t mode)
{
    struct rockchip_pwm_remotectl *pwm_remotectl = (struct rockchip_pwm_remotectl *)device->user_data;
    rk_pwm_remotectl_dbg(pwm_remotectl, " %s\n", __FUNCTION__);
    pwm_remotectl->is_wake_up = false;
#ifndef RKMCU_RK2118
    /* Workaround: rk2118 do not need disable CaptureInt when sleep */
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_remotectl != RT_NULL);
    pPWM = &pwm_remotectl->instance;

    HAL_PWM_DisableCaptureInt(pPWM, rtl_pwm_info_table[0].channel);
#endif

    return RT_EOK;
}

static void rt_remotectl_pm_resume(const struct rt_device *device, rt_uint8_t mode)
{
    return;
}

static struct rt_device_pm_ops rk_remotectl_pm_ops =
{
    .suspend = rt_remotectl_pm_suspend,
    .resume = rt_remotectl_pm_resume,
};
#endif

static int rt_pwm_remotectl_register(struct rt_device *device, const char *name, const void *user_data)
{
    rt_err_t ret = RT_EOK;

    /* init rt_device structure */
    device->type = RT_Device_Class_Miscellaneous;
#ifdef RT_USING_DEVICE_OPS
    device->ops = &remotectl_ops;
#else
    device->init = NULL;
    device->open = NULL;
    device->close = NULL;
    device->read = NULL;
    device->write = NULL;
    device->control = rockchip_pwm_remotectl_control;
#endif
    device->user_data = (void *)user_data;

#if defined(RT_USING_PM)
    rt_pm_device_register(device, &rk_remotectl_pm_ops);
#endif

    /* register rt_remote device to RT-Thread */
    ret = rt_device_register(device, name, RT_DEVICE_FLAG_RDWR | RT_DEVICE_FLAG_INT_RX);

    return ret;
}

int rockchip_rt_hw_pwm_remotectl_init(void)
{
    struct rockchip_pwm_remotectl *const *pwm_remotectl;
    rt_uint32_t freq;
    const struct HAL_PWM_DEV *hal_dev;
    rt_err_t ret = RT_EOK;

    for (pwm_remotectl = rockchip_pwm_remotectl_table; *pwm_remotectl != RT_NULL; pwm_remotectl++)
    {
        hal_dev = (*pwm_remotectl)->hal_dev;

        if (hal_dev == RT_NULL)
        {
            rt_kprintf("PWM REMOTECTL: HAL device is NULL\n");
            continue;
        }

        (*pwm_remotectl)->clk_gate = get_clk_gate_from_id(hal_dev->clkGateID);
        (*pwm_remotectl)->pclk_gate = get_clk_gate_from_id(hal_dev->pclkGateID);

        if ((*pwm_remotectl)->clk_gate == RT_NULL)
        {
            rt_kprintf("PWM REMOTECTL: Failed to get clock gate for clkGateID: %d\n", hal_dev->clkGateID);
            continue;
        }

        if ((*pwm_remotectl)->pclk_gate == RT_NULL)
        {
            rt_kprintf("PWM REMOTECTL: Failed to get pclock gate for pclkGateID: %d\n", hal_dev->pclkGateID);
            continue;
        }

        clk_enable((*pwm_remotectl)->pclk_gate);

        /* Get clock rate. */
        freq = clk_get_rate(hal_dev->clkID);
        if (freq == 0)
        {
            rt_kprintf("PWM REMOTECTL: Failed to get clock rate for clkID: %d\n", hal_dev->clkID);
            clk_disable((*pwm_remotectl)->pclk_gate);
            continue;
        }
        ret = HAL_PWM_Init(&(*pwm_remotectl)->instance, hal_dev, freq);
        if (ret != RT_EOK)
        {
            rt_kprintf("PWM REMOTECTL: HAL_PWM_Init failed: %d\n", ret);
            clk_disable((*pwm_remotectl)->pclk_gate);
            continue;
        }

        clk_disable((*pwm_remotectl)->pclk_gate);

        ret = rt_pwm_remotectl_register(&(*pwm_remotectl)->parent, (*pwm_remotectl)->name, *pwm_remotectl);
        if (ret != RT_EOK)
        {
            rt_kprintf("PWM REMOTECTL: Failed to register device %s: %d\n", (*pwm_remotectl)->name, ret);
            continue;
        }

        rt_kprintf("PWM REMOTECTL: Device %s registered successfully\n", (*pwm_remotectl)->name);
    }

    return 0;
}

INIT_PREV_EXPORT(rockchip_rt_hw_pwm_remotectl_init);
#endif
