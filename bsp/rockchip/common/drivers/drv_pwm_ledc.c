/** * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <rthw.h>
#include <rtthread.h>
#include <rtdevice.h>

#ifdef RT_USING_PWM_LEDC

#include "hal_bsp.h"
#include "drv_clock.h"
#include "hal_base.h"

#include "drv_pwm_ledc.h"

//#define PWM_LEDC_TEST

#define RK_PWM_LEDC_DEBUG 0
#if RK_PWM_LEDC_DEBUG
#define rk_pwm_ledc_dbg(dev, fmt, ...) \
do { \
    rt_kprintf("%s:", ((struct rt_device *)dev)->parent.name); \
    rt_kprintf(fmt, ##__VA_ARGS__); \
} while(0)
#else
#define rk_pwm_ledc_dbg(dev, fmt, ...) \
do { \
} while(0)
#endif

#define INIT_DONE (1 << 0)
#define TXBUSY (1 << 1)

#ifdef RT_USING_PWM1_LEDC
static void rockchip_pwm_ledc_irq(struct rockchip_pwm_ledc *pwm_ledc);
#endif

#define DEFINE_ROCKCHIP_PWM_LEDC(ID)      \
static void rockchip_pwm_ledc_##ID##_irq(int irq, void *param);   \
static struct rockchip_pwm_ledc pwm_ledc##ID =                    \
{                                                                 \
    .hal_dev = &g_pwm##ID##Dev,                                   \
    .name = "ledc"#ID,                                        \
    .irq_handler = rockchip_pwm_ledc_##ID##_irq,                  \
};                                                                \
static void rockchip_pwm_ledc_##ID##_irq(int irq, void *param)    \
{                                                                 \
    rockchip_pwm_ledc_irq(&pwm_ledc##ID);                         \
}                                                                 \


#ifdef RT_USING_PWM1_LEDC
DEFINE_ROCKCHIP_PWM_LEDC(1)
#endif

static struct rockchip_pwm_ledc *const rockchip_pwm_ledc_table[] =
{
#ifdef RT_USING_PWM1_LEDC
    &pwm_ledc1,
#endif
    RT_NULL
};

#if defined(RT_USING_PWM1_LEDC)

static void rockchip_pwm_ledc_irq(struct rockchip_pwm_ledc *pwm_ledc)
{
    struct PWM_HANDLE *pPWM = RT_NULL;
    int i;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    rt_interrupt_enter();

    for (i = 0; i < pPWM->channelNum; i++)
    {
        HAL_PWM_ChannelIRQHandler(pPWM, i);
        if (pPWM->pChHandle[i].ledcWorkMode == HAL_PWM_LEDC_DMA_ONE_SHOT_MODE)
        {
            /*
             * In one shot mode, the completion of the transmission will trigger
             * an interrupt and automatically clear the enable. We only need to
             * release the corresponding DMA resources synchronously.
             */
            if (pPWM->pChHandle[i].ledcTxDone)
            {
                rt_completion_done(&pwm_ledc->channel[i].done);
            }
        }
    }

    rt_interrupt_leave();
}
#endif

static rt_err_t rockchip_pwm_ledc_irq_enable(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (channel >= pPWM->channelNum)
    {
        return -RT_EINVAL;
    }

    rt_hw_interrupt_install(pwm_ledc->hal_dev->irqNum[channel], pwm_ledc->irq_handler, NULL, "0" + channel);
    rt_hw_interrupt_umask(pwm_ledc->hal_dev->irqNum[channel]);

    return RT_EOK;
}

static rt_err_t rockchip_pwm_ledc_irq_disable(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (channel >= pPWM->channelNum)
    {
        return -RT_EINVAL;
    }

    rt_hw_interrupt_mask(pwm_ledc->hal_dev->irqNum[channel]);

    return RT_EOK;
}

static void rockchip_pwm_ledc_config_conversion(struct rk_pwm_ledc_config_request *drv_cfg, struct HAL_PWM_LEDC_CONFIG *hal_cfg)
{
    RT_ASSERT(drv_cfg != RT_NULL);
    RT_ASSERT(hal_cfg != RT_NULL);

    hal_cfg->bitNum = drv_cfg->bit_num;
    hal_cfg->frameNum = drv_cfg->frame_num;
    hal_cfg->workMode = drv_cfg->work_mode;

    hal_cfg->timing.t0hNs = drv_cfg->timing.t0h_ns;
    hal_cfg->timing.t0lNs = drv_cfg->timing.t0l_ns;
    hal_cfg->timing.t1hNs = drv_cfg->timing.t1h_ns;
    hal_cfg->timing.t1lNs = drv_cfg->timing.t1l_ns;
    hal_cfg->timing.resetNs = drv_cfg->timing.reset_ns;

    if (drv_cfg->pol == PWM_LEDC_POL_NORMAL)
    {
        hal_cfg->pol.idlePol = false;
        hal_cfg->pol.thPol = true;
        hal_cfg->pol.tlPol = false;
        hal_cfg->pol.resetPol = false;
    }
    else
    {
        hal_cfg->pol.idlePol = true;
        hal_cfg->pol.thPol = false;
        hal_cfg->pol.tlPol = true;
        hal_cfg->pol.resetPol = true;
    }
}

static rt_err_t rockchip_pwm_ledc_tx_buff_prepare(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel, struct rk_pwm_ledc_config_request *request)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    RT_ASSERT(request != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (!(pwm_ledc->channel[channel].state & INIT_DONE))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not initialized, please init first\n", channel);
        return -RT_ERROR;
    }

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    if (request->request_buff_len == 0)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid buffer length: %d\n", request->request_buff_len);
        return -RT_EINVAL;
    }

    if (pwm_ledc->channel[channel].dma.dma == NULL)
    {
        pwm_ledc->channel[channel].dma.dma = rt_dma_get((uint32_t)(pwm_ledc->hal_dev->txDma[channel].dmac));
        if (pwm_ledc->channel[channel].dma.dma == NULL)
        {
            rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not support dma\n", channel);
            request->requested_buff = RT_NULL;
            return -RT_ERROR;
        }
    }

    rt_sem_take(&pwm_ledc->channel[channel].sem_lock, RT_WAITING_FOREVER);

    if (pwm_ledc->channel[request->channel].state & TXBUSY)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer in progress, cannot (re)request DMA buffer\n", channel);
        ret = -RT_EBUSY;
        goto out;
    }
    if (pwm_ledc->channel[channel].dma.dma_buff)
    {
        rt_dma_free(pwm_ledc->channel[channel].dma.dma_buff);
        pwm_ledc->channel[channel].dma.dma_buff = RT_NULL;
        pwm_ledc->channel[channel].dma.dma_buff_len = 0;
    }

    request->requested_buff = rt_dma_malloc(request->request_buff_len);
    if (request->requested_buff == RT_NULL)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d dma buff malloc failed, size: %d", channel, request->request_buff_len);
        ret = -RT_ENOMEM;
        goto out;
    }

    pwm_ledc->channel[channel].dma.dma_buff = request->requested_buff;
    pwm_ledc->channel[channel].dma.dma_buff_len = request->request_buff_len;

out:
    rt_sem_release(&pwm_ledc->channel[channel].sem_lock);

    return ret;
}

static rt_err_t rockchip_pwm_ledc_tx_buff_release(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (!(pwm_ledc->channel[channel].state & INIT_DONE))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not initialized, please init first\n", channel);
        return -RT_ERROR;
    }

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    rt_sem_take(&pwm_ledc->channel[channel].sem_lock, RT_WAITING_FOREVER);

    if (pwm_ledc->channel[channel].state & TXBUSY)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer in progress, cannot release DMA buffer\n", channel);
        ret = -RT_EBUSY;
        goto out;
    }

    if (pwm_ledc->channel[channel].dma.dma_buff)
    {
        rt_dma_free(pwm_ledc->channel[channel].dma.dma_buff);
        pwm_ledc->channel[channel].dma.dma_buff = RT_NULL;
        pwm_ledc->channel[channel].dma.dma_buff_len = 0;
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Channel %d DMA buffer released\n", channel);
    }
    else
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Channel %d no DMA buffer to release\n", channel);
    }

out:
    rt_sem_release(&pwm_ledc->channel[channel].sem_lock);

    return ret;
}

static void rockchip_pwm_ledc_dma_handle_err(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    struct PWM_HANDLE *pPWM = &pwm_ledc->instance;

    rt_sem_take(&pwm_ledc->channel[channel].sem_lock, RT_WAITING_FOREVER);

    if (pwm_ledc->channel[channel].state & TXBUSY)
    {
        HAL_PWM_DisableLedcXfer(pPWM, channel);

        if (pwm_ledc->channel[channel].dma.dma)
        {
            rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_STOP,
                              &pwm_ledc->channel[channel].dma.tx_dma_xfer);
            rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_RELEASE_CHANNEL,
                              &pwm_ledc->channel[channel].dma.tx_dma_xfer);
        }
    }

    pwm_ledc->channel[channel].state &= ~TXBUSY;

    rt_sem_release(&pwm_ledc->channel[channel].sem_lock);
}

/*
 * At the end of each frame transmission, a DMA transmission completion interrupt
 * will be generated. This DMA interrupt can be used as the basis for exiting the
 * continue mode. In the continue mode, we turn off the ledc enable, and the ledc
 * will exit after the current frame transmission is completed. Make sure to turn
 * off DMA after the current frame transmission is completed, otherwise the wrong
 * data will be transmitted, resulting in abnormal lighting.
 */
static void rockchip_pwm_dma_txcb(void *data)
{
    struct rockchip_pwm_ledc_channel *pwm_ledc_channel = (struct rockchip_pwm_ledc_channel *)data;

    if (pwm_ledc_channel->work_mode == PWM_LEDC_DMA_CONTINOUS_MODE && pwm_ledc_channel->stop)
    {
        rt_completion_done(&pwm_ledc_channel->done);
    }
}

static rt_err_t rockchip_pwm_ledc_dma_prepare(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;

    RT_ASSERT(pwm_ledc != RT_NULL);

    rt_memset(&pwm_ledc->channel[channel].dma.tx_dma_xfer, 0, sizeof(struct rt_dma_transfer));

    pwm_ledc->channel[channel].dma.tx_dma_xfer.direction = pwm_ledc->hal_dev->txDma[channel].direction;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.dma_req_num = pwm_ledc->hal_dev->txDma[channel].channel;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.src_addr = (rt_uint32_t)pwm_ledc->channel[channel].dma.dma_buff;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.src_addr_width = RT_DMA_SLAVE_BUSWIDTH_4_BYTES;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.src_maxburst = 4;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.dst_addr = pwm_ledc->hal_dev->txDma[channel].addr;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.dst_addr_width = RT_DMA_SLAVE_BUSWIDTH_4_BYTES;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.dst_maxburst = 4;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.len = pwm_ledc->channel[channel].dma.dma_buff_len;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.callback = rockchip_pwm_dma_txcb;
    pwm_ledc->channel[channel].dma.tx_dma_xfer.cparam = &pwm_ledc->channel[channel];

    ret = rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_REQUEST_CHANNEL, &pwm_ledc->channel[channel].dma.tx_dma_xfer);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d RT_DEVICE_CTRL_DMA_REQUEST_CHANNEL failed: %d\n", channel, ret);
        goto out;
    }

    if (pwm_ledc->channel[channel].work_mode == PWM_LEDC_DMA_ONE_SHOT_MODE && pwm_ledc->channel[channel].frame_num == 1)
    {
        ret = rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_SINGLE_PREPARE, &pwm_ledc->channel[channel].dma.tx_dma_xfer);
        if (ret != RT_EOK)
        {
            rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d RT_DEVICE_CTRL_DMA_SINGLE_PREPARE failed: %d\n", channel, ret);
            goto tx_release;
        }
    }
    else
    {
        pwm_ledc->channel[channel].dma.tx_dma_xfer.period_len = pwm_ledc->channel[channel].dma.dma_buff_len;
        ret = rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_CYCLIC_PREPARE, &pwm_ledc->channel[channel].dma.tx_dma_xfer);
        if (ret != RT_EOK)
        {
            rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d RT_DEVICE_CTRL_DMA_CYCLIC_PREPARE failed: %d\n", channel, ret);
            goto tx_release;
        }
    }

#ifdef RT_USING_CACHE
    rt_hw_cpu_dcache_ops(RT_HW_CACHE_FLUSH, (void *)pwm_ledc->channel[channel].dma.dma_buff, pwm_ledc->channel[channel].dma.dma_buff_len);
#endif

    pwm_ledc->channel[channel].state |= TXBUSY;
    pwm_ledc->channel[channel].stop = 0;

    ret = rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_START, &pwm_ledc->channel[channel].dma.tx_dma_xfer);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d RT_DEVICE_CTRL_DMA_START failed: %d\n", channel, ret);
        pwm_ledc->channel[channel].state &= ~TXBUSY;
        goto tx_stop;
    }

    return ret;

tx_stop:
    rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_STOP, &pwm_ledc->channel[channel].dma.tx_dma_xfer);

tx_release:
    rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_RELEASE_CHANNEL, &pwm_ledc->channel[channel].dma.tx_dma_xfer);

out:
    return ret;
}

static rt_err_t rockchip_pwm_ledc_dma_complete(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;

    RT_ASSERT(pwm_ledc != RT_NULL);

    rt_sem_take(&pwm_ledc->channel[channel].sem_lock, RT_WAITING_FOREVER);

    if (pwm_ledc->channel[channel].work_mode == PWM_LEDC_DMA_CONTINOUS_MODE && !pwm_ledc->channel[channel].stop)
    {
        goto out;
    }

    if (pwm_ledc->channel[channel].state & TXBUSY)
    {
        if (pwm_ledc->channel[channel].dma.dma)
        {
            rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_STOP,
                              &pwm_ledc->channel[channel].dma.tx_dma_xfer);
            rt_device_control(pwm_ledc->channel[channel].dma.dma, RT_DEVICE_CTRL_DMA_RELEASE_CHANNEL,
                              &pwm_ledc->channel[channel].dma.tx_dma_xfer);
        }
    }

    pwm_ledc->channel[channel].state &= ~TXBUSY;

out:
    rt_sem_release(&pwm_ledc->channel[channel].sem_lock);

    return ret;
}

static rt_err_t rockchip_pwm_ledc_tx_start(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;
    uint32_t timeout;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (!(pwm_ledc->channel[channel].state & INIT_DONE))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not initialized, please init first\n", channel);
        return -RT_ERROR;
    }

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    if (!pwm_ledc->channel[channel].dma.dma_buff || !pwm_ledc->channel[channel].dma.dma_buff_len)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d DMA buffer not requested yet, operation aborted.", channel);
        return -RT_EINVAL;
    }

    rt_mutex_take(&pwm_ledc->channel[channel].mutex, RT_WAITING_FOREVER);

    if (pwm_ledc->channel[channel].state & TXBUSY)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer already in progress\n", channel);
        ret = -RT_EBUSY;
        goto complete;
    }

    HAL_PWM_EnableLedcXfer(pPWM, channel);

    ret = rockchip_pwm_ledc_dma_prepare(pwm_ledc, channel);
    if (RT_EOK != ret)
    {
        HAL_PWM_DisableLedcXfer(pPWM, channel);
        goto complete;
    }

    if (pwm_ledc->channel[channel].work_mode == PWM_LEDC_DMA_ONE_SHOT_MODE)
    {
        timeout = HAL_PWM_CalculateLedcXferTimeout(pPWM, channel);
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer timeout set %d ms\n", channel, timeout);
        ret = rt_completion_wait(&pwm_ledc->channel[channel].done, rt_tick_from_millisecond(timeout));
        if (ret != RT_EOK)
        {
            rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer timeout\n", channel);
            rockchip_pwm_ledc_dma_handle_err(pwm_ledc, channel);
        }
        else
        {
            rockchip_pwm_ledc_dma_complete(pwm_ledc, channel);
        }
    }

complete:
    rt_mutex_release(&pwm_ledc->channel[channel].mutex);
    return ret;
}

static rt_err_t rockchip_pwm_ledc_tx_stop(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;
    uint32_t timeout;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (!(pwm_ledc->channel[channel].state & INIT_DONE))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not initialized, please init first\n", channel);
        return -RT_ERROR;
    }

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    rt_mutex_take(&pwm_ledc->channel[channel].mutex, RT_WAITING_FOREVER);

    if (!(pwm_ledc->channel[channel].state & TXBUSY))
    {
        ret = RT_EOK;
        goto out;
    }

    if (pwm_ledc->channel[channel].work_mode == PWM_LEDC_DMA_CONTINOUS_MODE)
    {

        rt_sem_take(&pwm_ledc->channel[channel].sem_lock, RT_WAITING_FOREVER);
        HAL_PWM_DisableLedcXfer(pPWM, channel);

        pwm_ledc->channel[channel].stop = 1;
        rt_sem_release(&pwm_ledc->channel[channel].sem_lock);

        timeout = HAL_PWM_CalculateLedcXferTimeout(pPWM, channel);
        ret = rt_completion_wait(&pwm_ledc->channel[channel].done, rt_tick_from_millisecond(timeout));
        if (ret != RT_EOK)
        {
            rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer timeout\n", channel);
            rockchip_pwm_ledc_dma_handle_err(pwm_ledc, channel);
        }
        else
        {
            rockchip_pwm_ledc_dma_complete(pwm_ledc, channel);
        }
    }
out:
    rt_mutex_release(&pwm_ledc->channel[channel].mutex);
    return ret;
}

static rt_err_t rockchip_pwm_ledc_init(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;
    char str[16] = {0};

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    if (HAL_PWM_GetStatus(pPWM, channel) == HAL_TRUE)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "channel %d is using in pwm function now\n", channel);
        return RT_EBUSY;
    }

    if (pwm_ledc->channel[channel].state & INIT_DONE)
    {
        return RT_EOK;
    }

    clk_enable(pwm_ledc->pclk_gate);
    clk_enable(pwm_ledc->clk_gate);

    rt_completion_init(&pwm_ledc->channel[channel].done);

    rt_snprintf(str, sizeof(str), "ledc_m_%d", channel);
    ret = rt_mutex_init(&pwm_ledc->channel[channel].mutex, str, RT_IPC_FLAG_FIFO);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Failed to init mutex for channel %d: %d\n", channel, ret);
        goto cleanup_clocks;
    }

    rt_snprintf(str, sizeof(str), "ledc_s_%d", channel);
    ret = rt_sem_init(&pwm_ledc->channel[channel].sem_lock, str, 1, RT_IPC_FLAG_FIFO);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Failed to init semaphore for channel %d: %d\n", channel, ret);
        goto cleanup_mutex;
    }

    ret = rockchip_pwm_ledc_irq_enable(pwm_ledc, channel);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Failed to enable IRQ for channel %d: %d\n", channel, ret);
        goto cleanup_semaphore;
    }

    pwm_ledc->channel[channel].state |= INIT_DONE;

    return RT_EOK;

cleanup_semaphore:
    rt_sem_detach(&pwm_ledc->channel[channel].sem_lock);

cleanup_mutex:
    rt_mutex_detach(&pwm_ledc->channel[channel].mutex);

cleanup_clocks:
    clk_disable(pwm_ledc->clk_gate);
    clk_disable(pwm_ledc->pclk_gate);

    return ret;
}

static rt_err_t rockchip_pwm_ledc_channel_cleanup(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (channel >= pPWM->channelNum)
    {
        return -RT_EINVAL;
    }

    if (pwm_ledc->channel[channel].dma.dma_buff)
    {
        rt_dma_free(pwm_ledc->channel[channel].dma.dma_buff);
        pwm_ledc->channel[channel].dma.dma_buff = RT_NULL;
        pwm_ledc->channel[channel].dma.dma_buff_len = 0;
    }

    rt_mutex_detach(&pwm_ledc->channel[channel].mutex);

    rt_sem_detach(&pwm_ledc->channel[channel].sem_lock);

    rt_memset(&pwm_ledc->channel[channel].done, 0, sizeof(struct rt_completion));

    return ret;
}

static rt_err_t rockchip_pwm_ledc_deinit(struct rockchip_pwm_ledc *pwm_ledc, uint8_t channel)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;

    RT_ASSERT(pwm_ledc != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    if (!(pwm_ledc->channel[channel].state & INIT_DONE))
    {
        return RT_EOK;
    }
    rockchip_pwm_ledc_tx_stop(pwm_ledc, channel);

    rockchip_pwm_ledc_irq_disable(pwm_ledc, channel);

    rockchip_pwm_ledc_tx_buff_release(pwm_ledc, channel);

    ret = rockchip_pwm_ledc_channel_cleanup(pwm_ledc, channel);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Failed to cleanup channel %d: %d\n", channel, ret);
    }

    clk_disable(pwm_ledc->clk_gate);
    clk_disable(pwm_ledc->pclk_gate);

    pwm_ledc->channel[channel].state &= ~INIT_DONE;

    rk_pwm_ledc_dbg(&pwm_ledc->parent, "Channel %d deinitialized successfully\n", channel);

    return ret;
}

static rt_err_t rockchip_pwm_ledc_config(struct rockchip_pwm_ledc *pwm_ledc, struct rk_pwm_ledc_config_request *request)
{
    rt_err_t ret = RT_EOK;
    struct PWM_HANDLE *pPWM = RT_NULL;
    struct HAL_PWM_LEDC_CONFIG ledc_cfg = {};

    RT_ASSERT(pwm_ledc != RT_NULL);
    RT_ASSERT(request != RT_NULL);
    pPWM = &pwm_ledc->instance;

    if (request->channel >= pPWM->channelNum)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid channel: %d, max: %d\n", request->channel, pPWM->channelNum - 1);
        return -RT_EINVAL;
    }

    rt_mutex_take(&pwm_ledc->channel[request->channel].mutex, RT_WAITING_FOREVER);

    if (!(pwm_ledc->channel[request->channel].state & INIT_DONE))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d not initialized, please init first\n", request->channel);
        ret = -RT_EINVAL;
        goto out;
    }

    if (pwm_ledc->channel[request->channel].state & TXBUSY)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "ch %d transfer in progress, cannot configure\n", request->channel);
        ret = -RT_EBUSY;
        goto out;
    }

    if (request->bit_num == 0 || (request->work_mode != PWM_LEDC_DMA_CONTINOUS_MODE && request->frame_num == 0))
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid bit_num: %d or frame_num: %d\n", request->bit_num, request->frame_num);
        ret = -RT_EINVAL;
        goto out;
    }

    if (request->timing.t0h_ns == 0 || request->timing.t0l_ns == 0 ||
            request->timing.t1h_ns == 0 || request->timing.t1l_ns == 0)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "Invalid timing configuration\n");
        ret = -RT_EINVAL;
        goto out;
    }

    rockchip_pwm_ledc_config_conversion(request, &ledc_cfg);

    ret = HAL_PWM_SetLedc(pPWM, request->channel, &ledc_cfg);
    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(&pwm_ledc->parent, "HAL_PWM_SetLedc failed for channel %d: %d\n", request->channel, ret);
        goto out;
    }
    pwm_ledc->channel[request->channel].work_mode = request->work_mode;
    pwm_ledc->channel[request->channel].bit_num = request->bit_num;
    pwm_ledc->channel[request->channel].frame_num = request->frame_num;

out:
    rt_mutex_release(&pwm_ledc->channel[request->channel].mutex);
    return ret;
}

static rt_err_t rockchip_pwm_ledc_control(rt_device_t dev, int cmd, void *args)
{
    rt_err_t ret = RT_EOK;
    struct rockchip_pwm_ledc *pwm_ledc = (struct rockchip_pwm_ledc *)dev->user_data;
    struct rk_pwm_ledc_config_request *request = (struct rk_pwm_ledc_config_request *)args;

    switch (cmd)
    {
    case PWM_CMD_LEDC_INIT:
        ret = rockchip_pwm_ledc_init(pwm_ledc, request->channel);
        break;
    case PWM_CMD_LEDC_DEINIT:
        ret = rockchip_pwm_ledc_deinit(pwm_ledc, request->channel);
        break;
    case PWM_CMD_LEDC_CONFIG:
        ret = rockchip_pwm_ledc_config(pwm_ledc, request);
        break;
    case PWM_CMD_LEDC_TX_BUFF_PREPARE:
        ret = rockchip_pwm_ledc_tx_buff_prepare(pwm_ledc, request->channel, request);
        break;
    case PWM_CMD_LEDC_TX_BUFF_RELEASE:
        ret = rockchip_pwm_ledc_tx_buff_release(pwm_ledc, request->channel);
        break;
    case PWM_CMD_LEDC_TX_START:
        ret = rockchip_pwm_ledc_tx_start(pwm_ledc, request->channel);
        break;
    case PWM_CMD_LEDC_TX_STOP:
        ret = rockchip_pwm_ledc_tx_stop(pwm_ledc, request->channel);
        break;
    default:
        ret = -RT_ENOSYS;
        break;
    }

    if (ret != RT_EOK)
    {
        rk_pwm_ledc_dbg(dev, "Command %d failed: %d\n", cmd, ret);
    }

    return ret;
}

#ifdef RT_USING_DEVICE_OPS
const static struct rt_device_ops rockchip_pwm_ledc_ops =
{
    .control = rockchip_pwm_ledc_control,
};
#endif

static rt_err_t rt_pwm_ledc_register(struct rt_device *device, const char *name, const void *user_data)
{
    rt_err_t ret = RT_EOK;

    device->type = RT_Device_Class_Miscellaneous;

#ifdef RT_USING_DEVICE_OPS
    device->ops = &rockchip_pwm_ledc_ops;
#else
    device->init = RT_NULL;
    device->open = RT_NULL;
    device->close = RT_NULL;
    device->read = RT_NULL;
    device->write = RT_NULL;
    device->control = rockchip_pwm_ledc_control;
#endif
    device->user_data = (void *)user_data;

    ret = rt_device_register(device, name, RT_DEVICE_FLAG_RDWR);

    return ret;
}

int rockchip_rt_hw_pwm_ledc_init(void)
{
    struct rockchip_pwm_ledc *const *pwm_ledc;
    rt_uint32_t freq;
    const struct HAL_PWM_DEV *hal_dev;
    rt_err_t ret = RT_EOK;

    for (pwm_ledc = rockchip_pwm_ledc_table; *pwm_ledc != RT_NULL; pwm_ledc++)
    {
        hal_dev = (*pwm_ledc)->hal_dev;

        if (hal_dev == RT_NULL)
        {
            rt_kprintf("PWM LEDC: HAL device is NULL\n");
            continue;
        }

        (*pwm_ledc)->clk_gate = get_clk_gate_from_id(hal_dev->clkGateID);
        (*pwm_ledc)->pclk_gate = get_clk_gate_from_id(hal_dev->pclkGateID);

        if ((*pwm_ledc)->clk_gate == RT_NULL)
        {
            rt_kprintf("PWM LEDC: Failed to get clock gate for clkGateID: %d\n", hal_dev->clkGateID);
            continue;
        }

        if ((*pwm_ledc)->pclk_gate == RT_NULL)
        {
            rt_kprintf("PWM LEDC: Failed to get pclock gate for pclkGateID: %d\n", hal_dev->pclkGateID);
            continue;
        }

        clk_enable((*pwm_ledc)->pclk_gate);

        /* Get clock rate. */
        freq = clk_get_rate(hal_dev->clkID);
        if (freq == 0)
        {
            rt_kprintf("PWM LEDC: Failed to get clock rate for clkID: %d\n", hal_dev->clkID);
            clk_disable((*pwm_ledc)->pclk_gate);
            continue;
        }

        ret = HAL_PWM_Init(&(*pwm_ledc)->instance, hal_dev, freq);
        if (ret != RT_EOK)
        {
            rt_kprintf("PWM LEDC: HAL_PWM_Init failed: %d\n", ret);
            clk_disable((*pwm_ledc)->pclk_gate);
            continue;
        }

        clk_disable((*pwm_ledc)->pclk_gate);

        /* register pwm_ledc ledc */
        ret = rt_pwm_ledc_register(&(*pwm_ledc)->parent, (*pwm_ledc)->name, *pwm_ledc);
        if (ret != RT_EOK)
        {
            rt_kprintf("PWM LEDC: Failed to register device %s: %d\n", (*pwm_ledc)->name, ret);
            continue;
        }

        rt_kprintf("PWM LEDC: Device %s registered successfully\n", (*pwm_ledc)->name);
    }

    return 0;
}

INIT_PREV_EXPORT(rockchip_rt_hw_pwm_ledc_init);

#if defined(RT_USING_FINSH) && defined(PWM_LEDC_TEST)
#include <stdlib.h>
#include <string.h>
#include <finsh.h>

static inline uint8_t reverse_bits(uint8_t b)
{
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

static void show_config(const struct rk_pwm_ledc_config_request *request)
{
    if (request == RT_NULL)
    {
        rt_kprintf("Configuration request is NULL\n");
        return;
    }

    rt_kprintf("==============================\n");
    rt_kprintf("PWM LEDC channel %d Configuration\n", request->channel);

    rt_kprintf("Timing Configuration:\n");
    rt_kprintf("  T0H: %d ns\n", request->timing.t0h_ns);
    rt_kprintf("  T0L: %d ns\n", request->timing.t0l_ns);
    rt_kprintf("  T1H: %d ns\n", request->timing.t1h_ns);
    rt_kprintf("  T1L: %d ns\n", request->timing.t1l_ns);
    rt_kprintf("  Reset Time: %d ns\n", request->timing.reset_ns);

    rt_kprintf("Polarity Mode: %s\n",
               (request->pol == PWM_LEDC_POL_NORMAL) ? "Normal Mode" : "Reversal Mode");

    rt_kprintf("Work Mode: ");
    switch (request->work_mode)
    {
    case PWM_LEDC_DMA_ONE_SHOT_MODE:
        rt_kprintf("DMA One Shot Mode\n");
        rt_kprintf("Bit per frame: %d\n", request->bit_num);
        rt_kprintf("Frame Number: %d\n", request->frame_num);
        break;
    case PWM_LEDC_DMA_CONTINOUS_MODE:
        rt_kprintf("DMA Continuous Mode\n");
        rt_kprintf("Bit per frame: %d\n", request->bit_num);
        break;
    case PWM_LEDC_UNKNOW_MODE:
    default:
        rt_kprintf("Unknown Mode\n");
        break;
    }

    rt_kprintf("DMA buff addr:%p length:%d\n", request->requested_buff, request->request_buff_len);

    rt_kprintf("==============================\n");
}

static int ledc(int argc, char **argv)
{
    rt_err_t result = -RT_ERROR;
    char *result_str;
    static rt_device_t ledc_device = RT_NULL;
    static struct rk_pwm_ledc_config_request request;
    static uint8_t *buff = RT_NULL;
    uint8_t r, g, b, need_areverse_bits;
    int i;

    if (argc > 1)
    {
        if (!strcmp(argv[1], "probe"))
        {
            if (argc == 3)
            {
                ledc_device = rt_device_find(argv[2]);
                result_str = (ledc_device == RT_NULL) ? "failure" : "success";
                rt_kprintf("probe %s %s\n", argv[2], result_str);
            }
            else
            {
                rt_kprintf("ledc probe <device name>                           - probe ledc by name\n");
            }
        }
        else
        {
            if (ledc_device == RT_NULL)
            {
                rt_kprintf("Please using 'ledc probe <device name>' first.\n");
                return -RT_ERROR;
            }
            if (!strcmp(argv[1], "init"))
            {
                if (argc == 3)
                {
                    request.channel = atoi(argv[2]);
                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_INIT, &request);
                    result_str = (result == RT_EOK) ? "success" : "failure";
                    rt_kprintf("Init ledc channel %d %s\n", request.channel, result_str);
                }
                else
                {
                    rt_kprintf("ledc init <ch>                                     - init ledc channel\n");
                }
            }
            else if (!strcmp(argv[1], "deinit"))
            {
                if (argc == 3)
                {
                    request.channel = atoi(argv[2]);
                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_DEINIT, &request);
                    result_str = (result == RT_EOK) ? "success" : "failure";
                    rt_kprintf("Deinit ledc channel %s\n", result_str);
                }
                else
                {
                    rt_kprintf("ledc deinit <ch>                                   - deinit ledc channel\n");
                }
            }
            else if (!strcmp(argv[1], "cfg"))
            {
                if (argc == 16)
                {
                    request.channel = atoi(argv[2]);
                    request.timing.t0h_ns = atoi(argv[3]);
                    request.timing.t0l_ns = atoi(argv[4]);
                    request.timing.t1h_ns = atoi(argv[5]);
                    request.timing.t1l_ns = atoi(argv[6]);
                    request.timing.reset_ns = atoi(argv[7]);
                    request.pol = atoi(argv[8]);
                    request.work_mode = atoi(argv[9]);

                    request.request_buff_len = atoi(argv[11]);

                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_TX_BUFF_PREPARE, &request);
                    if (result != RT_EOK)
                    {
                        rt_kprintf("request dma buff failed\n");
                        return -RT_ERROR;
                    }

                    if (request.requested_buff && request.request_buff_len)
                    {
                        g = atoi(argv[12]);
                        r = atoi(argv[13]);
                        b = atoi(argv[14]);
                        buff = request.requested_buff;
                        for (i = 0; i < request.request_buff_len; i++)
                        {
                            if (i % 3 == 0)
                            {
                                buff[i] = g;
                            }
                            else if (i % 3 == 1)
                            {
                                buff[i] = r;
                            }
                            else if (i % 3 == 2)
                            {
                                buff[i] = b;
                            }
                        }
                        need_areverse_bits = atoi(argv[15]);
                        if (need_areverse_bits)
                        {
                            for (i = 0; i < request.request_buff_len; i++)
                            {
                                buff[i] = reverse_bits(buff[i]);
                            }
                        }

                    }

                    if (request.work_mode == PWM_LEDC_DMA_ONE_SHOT_MODE)
                    {
                        request.bit_num = request.request_buff_len * 8;
                        request.frame_num = atoi(argv[10]);
                        request.frame_num == 0 ? request.frame_num = 1 : request.frame_num;
                    }
                    else if (request.work_mode == PWM_LEDC_DMA_CONTINOUS_MODE)
                    {
                        request.bit_num = request.request_buff_len * 8;
                    }
                    else
                    {
                        rt_kprintf("Unknown work mode, please check your parameter\n");
                        rt_device_control(ledc_device, PWM_CMD_LEDC_TX_BUFF_PREPARE, &request);
                        return -RT_ERROR;
                    }

                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_CONFIG, &request);
                    result_str = (result == RT_EOK) ? "success" : "failure";
                    rt_kprintf("Configuration update %s to ch %d\n", result_str, request.channel);

                    if (result == RT_EOK)
                    {
                        show_config(&request);
                    }
                }
                else
                {
                    rt_kprintf("ledc cfg <ch> <t0h> <t0l> <t1h> <t1l> <trest> <pol> <workmode> <frame> <byte> <g> <r> <b> <reverse_bits>\n");
                    rt_kprintf("      - configuration Timing(ns),pol mode(0:nornal,1:reversal) and workmode(1:one shot,2:continue)\n");
                    rt_kprintf("        and frame (only using in one shot mode) and dmabuff size(byte) and buff's data\n");
                    rt_kprintf("        if reverse_bits = 1,LSB t0 MSB or MSB t0 LSB\n");
                }
            }
            else if (!strcmp(argv[1], "data-update"))
            {
                if (argc == 6)
                {
                    if (request.requested_buff && request.request_buff_len)
                    {
                        g = atoi(argv[2]);
                        r = atoi(argv[3]);
                        b = atoi(argv[4]);
                        buff = request.requested_buff;
                        for (i = 0; i < request.request_buff_len; i++)
                        {
                            if (i % 3 == 0)
                            {
                                buff[i] = g;
                            }
                            else if (i % 3 == 1)
                            {
                                buff[i] = r;
                            }
                            else if (i % 3 == 2)
                            {
                                buff[i] = b;
                            }
                        }
                        need_areverse_bits = atoi(argv[5]);
                        if (need_areverse_bits)
                        {
                            for (i = 0; i < request.request_buff_len; i++)
                            {
                                buff[i] = reverse_bits(buff[i]);
                            }
                        }

                    }
                    else
                    {
                        rt_kprintf("no dma buff, need run 'ledc dmabuffprepare' first\n");
                    }
                }
                else
                {
                    rt_kprintf("ledc data-update  <g> <r> <b> <reverse_bits>\n");
                    rt_kprintf("      - update dma buff data, if reverse_bits = 1,LSB t0 MSB or MSB t0 LSB\n");
                }
            }
            else if (!strcmp(argv[1], "start"))
            {
                if (argc == 3)
                {
                    request.channel = atoi(argv[2]);
                    rt_kprintf("Start transfer, channel: %d\n", request.channel);
                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_TX_START, &request);
                    result_str = (result == RT_EOK) ? "success" : "failure";
                    rt_kprintf("Start transfer %s\n", result_str);
                }
                else
                {
                    rt_kprintf("ledc start <ch>                                    - start transfer\n");
                }
            }
            else if (!strcmp(argv[1], "stop"))
            {
                if (argc == 3)
                {
                    request.channel = atoi(argv[2]);
                    result = rt_device_control(ledc_device, PWM_CMD_LEDC_TX_STOP, &request);
                    result_str = (result == RT_EOK) ? "success" : "failure";
                    rt_kprintf("Stop transfer %s\n", result_str);
                }
                else
                {
                    rt_kprintf("ledc stop <ch>                                     - stop transfer\n");
                }
            }
        }
    }
    else
    {
        rt_kprintf("Usage: \n");
        rt_kprintf("ledc probe <device name>                           - probe ledc by name\n");
        rt_kprintf("ledc init <ch>                                     - init ledc channel\n");
        rt_kprintf("ledc deinit <ch>                                   - deinit ledc channel\n");
        rt_kprintf("ledc cfg <ch> <t0h> <t0l> <t1h> <t1l> <trest> <pol> <workmode> <frame> <byte> <g> <r> <b> <reverse_bits>\n");
        rt_kprintf("      - configuration Timing(ns),pol mode(0:nornal,1:reversal) and workmode(1:one shot,2:continue)\n");
        rt_kprintf("        and frame (only using in one shot mode) and dmabuff size(byte) and buff's data\n");
        rt_kprintf("        if reverse_bits = 1,LSB t0 MSB or MSB t0 LSB\n");
        rt_kprintf("ledc data-update  <g> <r> <b> <reverse_bits>\n");
        rt_kprintf("      - update dma buff data, if reverse_bits = 1,LSB t0 MSB or MSB t0 LSB\n");
        rt_kprintf("ledc start <ch>                                    - start transfer\n");
        rt_kprintf("ledc stop <ch>                                     - stop transfer\n");

        result = - RT_ERROR;
    }

    return RT_EOK;
}
MSH_CMD_EXPORT(ledc, ledc [option]);

#endif /* RT_USING_FINSH */
#endif
