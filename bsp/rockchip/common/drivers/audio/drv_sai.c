/**
  * Copyright (c) 2023 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_sai.c
  * @author  sugar zhang
  * @version V0.1
  * @date    1-Dec-2023
  * @brief   sai driver for rk soc
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>

#if defined(RT_USING_SAI) && \
    (defined(RT_USING_SAI0) || defined(RT_USING_SAI1) || defined(RT_USING_SAI2) || defined(RT_USING_SAI3) || \
     defined(RT_USING_SAI4) || defined(RT_USING_SAI5) || defined(RT_USING_SAI6) || defined(RT_USING_SAI7) || \
     defined(RT_USING_SAI8) || defined(RT_USING_SAI9) || defined(RT_USING_SAI10)|| defined(RT_USING_SAI11)|| \
     defined(RT_USING_SAI12)|| defined(RT_USING_SAI13)|| defined(RT_USING_SAI14)|| defined(RT_USING_SAI15))

#include "rk_audio.h"
#include "drv_clock.h"
#ifdef RT_USING_PM
#include <drivers/pm.h>
#endif

#include "hal_base.h"
#include "hal_bsp.h"

struct rk_sai_dev
{
    struct rt_device parent;
    struct audio_dai dai;
    struct HAL_SAI_DEV *hSai;
    struct clk_gate *mclk_gate;
#if defined(RT_USING_PMU)
    struct pd *pd;
#endif
    rt_isr_handler_t irq_handler;
};

static inline struct rk_sai_dev *to_sai(struct audio_dai *dai)
{
    return HAL_CONTAINER_OF(dai, struct rk_sai_dev, dai);
}

static rt_err_t rk_sai_init(struct audio_dai *dai,
                            struct AUDIO_INIT_CONFIG *config)
{
    struct rk_sai_dev *sai = to_sai(dai);

#if defined(RT_USING_PMU)
    if (sai->pd)
        pd_on(sai->pd);
#endif
    clk_enable(sai->mclk_gate);

    HAL_SAI_DevInit(sai->hSai, config);

    return RT_EOK;
}

static rt_err_t rk_sai_deinit(struct audio_dai *dai)
{
    struct rk_sai_dev *sai = to_sai(dai);

    HAL_SAI_DevDeInit(sai->hSai);

    clk_disable(sai->mclk_gate);

#if defined(RT_USING_PMU)
    if (sai->pd)
        pd_off(sai->pd);
#endif

    return RT_EOK;
}

static rt_err_t rk_sai_set_clk(struct audio_dai *dai,
                               eAUDIO_streamType stream,
                               uint32_t freq)
{
    struct rk_sai_dev *sai = to_sai(dai);

    clk_set_rate(sai->hSai->mclk, freq);

    return RT_EOK;
}

static rt_err_t rk_sai_config(struct audio_dai *dai,
                              eAUDIO_streamType stream,
                              struct AUDIO_PARAMS *params)
{
    struct rk_sai_dev *sai = to_sai(dai);

    HAL_SAI_DevConfig(sai->hSai, stream, params);

    return RT_EOK;
}

static rt_err_t rk_sai_start(struct audio_dai *dai, eAUDIO_streamType stream)
{
    struct rk_sai_dev *sai = to_sai(dai);

    HAL_SAI_DevEnable(sai->hSai, stream);

    return RT_EOK;
}

static rt_err_t rk_sai_stop(struct audio_dai *dai, eAUDIO_streamType stream)
{
    struct rk_sai_dev *sai = to_sai(dai);

    HAL_SAI_DevDisable(sai->hSai, stream);

    return RT_EOK;
}

#if defined(RT_USING_PM)
static int rk_sai_pm_suspend(const struct rt_device *device, rt_uint8_t mode)
{
    return RT_EOK;
}

static void rk_sai_pm_resume(const struct rt_device *device, rt_uint8_t mode)
{
}

static struct rt_device_pm_ops rk_sai_pm_ops =
{
    .suspend = rk_sai_pm_suspend,
    .resume = rk_sai_pm_resume,
};
#endif

static const struct audio_dai_ops rk_sai_ops =
{
    .init = rk_sai_init,
    .deinit = rk_sai_deinit,
    .set_clk = rk_sai_set_clk,
    .config = rk_sai_config,
    .start = rk_sai_start,
    .stop = rk_sai_stop,
};

static struct audio_dai *rk_sai_init_dai(struct rk_sai_dev *sai)
{
    struct HAL_SAI_DEV *hSai = sai->hSai;

    sai->dai.ops = &rk_sai_ops;
    sai->dai.id = (uintptr_t)hSai->pReg;
    sai->dai.dmaData[AUDIO_STREAM_PLAYBACK] = &hSai->txDmaData;
    sai->dai.dmaData[AUDIO_STREAM_CAPTURE] = &hSai->rxDmaData;
    sai->mclk_gate = get_clk_gate_from_id(hSai->mclkGate);
#if defined(RT_USING_PMU)
    sai->pd = get_pd_from_id(hSai->pd);
#endif
#if defined(RT_USING_PM)
    sai->parent.user_data = sai;
    rt_pm_device_register(&sai->parent, &rk_sai_pm_ops);
#endif
    rt_hw_interrupt_install(hSai->irqNum, sai->irq_handler, RT_NULL, RT_NULL);
    rt_hw_interrupt_umask(hSai->irqNum);

    return &sai->dai;
}

HAL_UNUSED static int rockchip_sai_irq(struct rk_sai_dev *sai)
{
    RT_ASSERT(sai);

    rt_interrupt_enter();

    HAL_SAI_DevIrqHandler(sai->hSai);

    rt_interrupt_leave();

    return 0;
}

#define DEFINE_ROCKCHIP_SAI(ID)                            \
static void rockchip_sai##ID##_irq(int irq, void *param);  \
static struct rk_sai_dev rk_sai##ID =                      \
{                                                          \
    .hSai = &g_sai##ID##Dev,                               \
    .irq_handler = rockchip_sai##ID##_irq,                 \
};                                                         \
static void rockchip_sai##ID##_irq(int irq, void *param)   \
{                                                          \
    rockchip_sai_irq(&rk_sai##ID);                         \
}                                                          \

#if defined(RT_USING_SAI0)
DEFINE_ROCKCHIP_SAI(0);
#endif /* RT_USING_SAI0 */

#if defined(RT_USING_SAI1)
DEFINE_ROCKCHIP_SAI(1);
#endif /* RT_USING_SAI1 */

#if defined(RT_USING_SAI2)
DEFINE_ROCKCHIP_SAI(2);
#endif /* RT_USING_SAI2 */

#if defined(RT_USING_SAI3)
DEFINE_ROCKCHIP_SAI(3);
#endif /* RT_USING_SAI3 */

#if defined(RT_USING_SAI4)
DEFINE_ROCKCHIP_SAI(4);
#endif /* RT_USING_SAI4 */

#if defined(RT_USING_SAI5)
DEFINE_ROCKCHIP_SAI(5);
#endif /* RT_USING_SAI5 */

#if defined(RT_USING_SAI6)
DEFINE_ROCKCHIP_SAI(6);
#endif /* RT_USING_SAI6 */

#if defined(RT_USING_SAI7)
DEFINE_ROCKCHIP_SAI(7);
#endif /* RT_USING_SAI7 */

#if defined(RT_USING_SAI8)
DEFINE_ROCKCHIP_SAI(8);
#endif /* RT_USING_SAI8 */

#if defined(RT_USING_SAI9)
DEFINE_ROCKCHIP_SAI(9);
#endif /* RT_USING_SAI9 */

#if defined(RT_USING_SAI10)
DEFINE_ROCKCHIP_SAI(10);
#endif /* RT_USING_SAI10 */

#if defined(RT_USING_SAI11)
DEFINE_ROCKCHIP_SAI(11);
#endif /* RT_USING_SAI11 */

#if defined(RT_USING_SAI12)
DEFINE_ROCKCHIP_SAI(12);
#endif /* RT_USING_SAI12 */

#if defined(RT_USING_SAI13)
DEFINE_ROCKCHIP_SAI(13);
#endif /* RT_USING_SAI13 */

#if defined(RT_USING_SAI14)
DEFINE_ROCKCHIP_SAI(14);
#endif /* RT_USING_SAI14 */

#if defined(RT_USING_SAI15)
DEFINE_ROCKCHIP_SAI(15);
#endif /* RT_USING_SAI15 */

static struct rk_sai_dev *rk_sai_table[] =
{
#if defined(RT_USING_SAI0)
    &rk_sai0,
#endif
#if defined(RT_USING_SAI1)
    &rk_sai1,
#endif
#if defined(RT_USING_SAI2)
    &rk_sai2,
#endif
#if defined(RT_USING_SAI3)
    &rk_sai3,
#endif
#if defined(RT_USING_SAI4)
    &rk_sai4,
#endif
#if defined(RT_USING_SAI5)
    &rk_sai5,
#endif
#if defined(RT_USING_SAI6)
    &rk_sai6,
#endif
#if defined(RT_USING_SAI7)
    &rk_sai7,
#endif
#if defined(RT_USING_SAI8)
    &rk_sai8,
#endif
#if defined(RT_USING_SAI9)
    &rk_sai9,
#endif
#if defined(RT_USING_SAI10)
    &rk_sai10,
#endif
#if defined(RT_USING_SAI11)
    &rk_sai11,
#endif
#if defined(RT_USING_SAI12)
    &rk_sai12,
#endif
#if defined(RT_USING_SAI13)
    &rk_sai13,
#endif
#if defined(RT_USING_SAI14)
    &rk_sai14,
#endif
#if defined(RT_USING_SAI15)
    &rk_sai15,
#endif
};

int rt_hw_sai_init(void)
{
    int i;

    for (i = 0; i < HAL_ARRAY_SIZE(rk_sai_table); i++)
    {
        rk_audio_register_dai(rk_sai_init_dai(rk_sai_table[i]));
    }

    return 0;
}

INIT_DEVICE_EXPORT(rt_hw_sai_init);
#endif
