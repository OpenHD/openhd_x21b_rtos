
/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_rkdma.c
  * @author  sugar zhang
  * @version V0.1
  * @date    23-May-2025
  * @brief   rkdma driver
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>
#include <rthw.h>

#ifdef RT_USING_DMA_RKDMA

#include "dma.h"
#include "drv_clock.h"

#include "hal_base.h"
#include "hal_bsp.h"

#define WORK_QUEUE_STACK_SIZE       2048
#define WORK_QUEUE_PRIORITY         0
#define DMA_LLI_ALIGN       32
#define DMA_CMD_ALIGN       64

typedef enum
{
    DMA_STATE_RUNNING,
    DMA_STATE_STOP,
} dma_state_t;

/* dma device */
struct rt_dma_rkdma
{
    struct rt_dma_device dma;
    struct rt_workqueue *isr_workqueue;
    struct rt_work *isr_work;
    rt_isr_handler_t irq_handler;

    const struct HAL_RKDMA_DEV *rkdma;
    struct HAL_RKDMA_CHAN **pchan;
    int channels;
};

struct rt_rkdma_chan
{
    struct rt_dma_chan chan;
    dma_state_t state;

    struct rt_dma_rkdma *rt_rkdma;
    struct DMA_LLI *lli;
    struct HAL_RKDMA_CONFIG cfg;
    struct HAL_RKDMA_CHAN *pchan; /* hal layer */
};

static int rockchip_rkdma_irq(struct rt_dma_rkdma *rt_rkdma);

#define DEFINE_ROCKCHIP_RKDMA(ID)                            \
static void rockchip_rkdma##ID##_irq(int irq, void *param);  \
static struct rt_dma_rkdma rk_rkdma##ID =                    \
{                                                            \
    .rkdma = &g_rkdma##ID##Dev,                              \
    .irq_handler = rockchip_rkdma##ID##_irq,                 \
};                                                           \
static void rockchip_rkdma##ID##_irq(int irq, void *param)   \
{                                                            \
    rockchip_rkdma_irq(&rk_rkdma##ID);                       \
}                                                            \

#if defined(RT_USING_DMA0)
DEFINE_ROCKCHIP_RKDMA(0);
#endif /* RT_USING_DMA0 */

#if defined(RT_USING_DMA1)
DEFINE_ROCKCHIP_RKDMA(1);
#endif /* RT_USING_DMA1 */

#if defined(RT_USING_DMA2)
DEFINE_ROCKCHIP_RKDMA(2);
#endif /* RT_USING_DMA2 */

#if defined(RT_USING_DMA3)
DEFINE_ROCKCHIP_RKDMA(3);
#endif /* RT_USING_DMA3 */

#if defined(RT_USING_DMA4)
DEFINE_ROCKCHIP_RKDMA(4);
#endif /* RT_USING_DMA4 */

#if defined(RT_USING_DMA5)
DEFINE_ROCKCHIP_RKDMA(5);
#endif /* RT_USING_DMA5 */

#if defined(RT_USING_DMA6)
DEFINE_ROCKCHIP_RKDMA(6);
#endif /* RT_USING_DMA6 */

#if defined(RT_USING_DMA7)
DEFINE_ROCKCHIP_RKDMA(7);
#endif /* RT_USING_DMA7 */

static struct rt_dma_rkdma *rk_rkdma_table[] =
{
#if defined(RT_USING_DMA0)
    &rk_rkdma0,
#endif
#if defined(RT_USING_DMA1)
    &rk_rkdma1,
#endif
#if defined(RT_USING_DMA2)
    &rk_rkdma2,
#endif
#if defined(RT_USING_DMA3)
    &rk_rkdma3,
#endif
#if defined(RT_USING_DMA4)
    &rk_rkdma4,
#endif
#if defined(RT_USING_DMA5)
    &rk_rkdma5,
#endif
#if defined(RT_USING_DMA6)
    &rk_rkdma6,
#endif
#if defined(RT_USING_DMA7)
    &rk_rkdma7,
#endif
};

static inline struct rt_dma_rkdma *to_rkdma(struct rt_dma_device *dma)
{
    return rt_container_of(dma, struct rt_dma_rkdma, dma);
}

static inline struct rt_rkdma_chan *to_pchan(struct rt_dma_chan *chan)
{
    return rt_container_of(chan, struct rt_rkdma_chan, chan);
}

static int rkdma_start(struct rt_dma_chan *chan)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    int ret;

    if (rt_pchan->state == DMA_STATE_RUNNING)
        return RT_EOK;

    ret = HAL_RKDMA_Start(rt_pchan->pchan);
    if (!ret)
        rt_pchan->state = DMA_STATE_RUNNING;

    return ret;
}

static int rkdma_stop(struct rt_dma_chan *chan)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    int ret;

    if (rt_pchan->state == DMA_STATE_STOP)
        return RT_EOK;

    ret = HAL_RKDMA_Stop(rt_pchan->pchan);

    if (!ret)
        rt_pchan->state = DMA_STATE_STOP;

    return ret;
}

static struct rt_dma_chan *rkdma_request_channel(struct rt_dma_device *dma, uint16_t id)
{
    struct rt_dma_rkdma *rt_rkdma = to_rkdma(dma);
    struct rt_rkdma_chan *rt_pchan;
    struct HAL_RKDMA_CHAN *pchan;

    pchan = rt_rkdma->pchan[id];
    pchan->lch = &rt_rkdma->rkdma->pReg->LCH[id];

    rt_pchan = rt_calloc(1, sizeof(*rt_pchan));
    if (!rt_pchan)
        return RT_NULL;

    rt_pchan->pchan = pchan;
    rt_pchan->chan.device = dma;
    rt_pchan->state = DMA_STATE_STOP;

    return &rt_pchan->chan;
}

static int rkdma_release_channel(struct rt_dma_chan *chan)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);

    if (rt_pchan->pchan->lli)
    {
        rt_free_align(rt_pchan->pchan->lli);
        rt_pchan->pchan->lli = NULL;
    }

    rt_free(rt_pchan);

    return 0;
}

static int rkdma_config(struct rt_dma_chan *chan, struct dma_slave_config *config)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    struct HAL_RKDMA_CONFIG *cfg = &rt_pchan->cfg;

    cfg->dir = config->direction;

    if (config->direction == RT_DMA_MEM_TO_DEV)
    {
        cfg->dar = config->dst_addr;
        cfg->brstSz = config->dst_addr_width;
        cfg->brstLen = config->dst_maxburst;
    }
    else
    {
        cfg->sar = config->src_addr;
        cfg->brstSz = config->src_addr_width;
        cfg->brstLen = config->src_maxburst;
    }

    return 0;
}

static int rkdma_prep_dma_cyclic(struct rt_dma_chan *chan, uintptr_t dmaAddr,
                                 uint32_t len, uint32_t periodLen,
                                 dma_direction_t direction,
                                 dma_callback callback, void *cparam)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    struct HAL_RKDMA_CONFIG *cfg = &rt_pchan->cfg;

    if (rt_pchan->pchan->lli)
    {
        rt_free_align(rt_pchan->pchan->lli);
        rt_pchan->pchan->lli = NULL;
    }

    cfg->lliCnt = len / periodLen;
    cfg->lliBytes = periodLen;
    cfg->lli = rt_malloc_align(cfg->lliCnt * sizeof(*(cfg->lli)), DMA_LLI_ALIGN);
    if (!cfg->lli)
        return RT_ENOMEM;

    cfg->flag = DMA_XFER_CYCLIC;
    cfg->callback = callback;
    cfg->cparam = cparam;

    if (direction == RT_DMA_MEM_TO_DEV)
    {
        cfg->sar = dmaAddr;
    }
    else
    {
        cfg->dar = dmaAddr;
    }

    return HAL_RKDMA_Prepare(rt_pchan->pchan, cfg);
}

static int rkdma_prep_dma_single(struct rt_dma_chan *chan, uintptr_t dmaAddr,
                                 uint32_t len,
                                 dma_direction_t direction,
                                 dma_callback callback, void *cparam)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    struct HAL_RKDMA_CONFIG *cfg = &rt_pchan->cfg;

    if (rt_pchan->pchan->lli)
    {
        rt_free_align(rt_pchan->pchan->lli);
        rt_pchan->pchan->lli = NULL;
    }

    cfg->lliCnt = 1;
    cfg->lliBytes = len;
    cfg->lli = rt_malloc_align(cfg->lliCnt * sizeof(*(cfg->lli)), DMA_LLI_ALIGN);
    if (!cfg->lli)
        return RT_ENOMEM;

    cfg->flag = DMA_XFER_SINGLE;
    cfg->callback = callback;
    cfg->cparam = cparam;

    if (direction == RT_DMA_MEM_TO_DEV)
    {
        cfg->sar = dmaAddr;
    }
    else
    {
        cfg->dar = dmaAddr;
    }

    return HAL_RKDMA_Prepare(rt_pchan->pchan, cfg);
}

static int rkdma_prep_dma_memcpy(struct rt_dma_chan *chan, uintptr_t dst,
                                 uintptr_t src, uint32_t len,
                                 dma_callback callback, void *cparam)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);
    struct HAL_RKDMA_CONFIG *cfg = &rt_pchan->cfg;

    if (rt_pchan->pchan->lli)
    {
        rt_free_align(rt_pchan->pchan->lli);
        rt_pchan->pchan->lli = NULL;
    }

    cfg->lliCnt = 1;
    cfg->lliBytes = len;
    cfg->lli = rt_malloc_align(cfg->lliCnt * sizeof(*(cfg->lli)), DMA_LLI_ALIGN);
    if (!cfg->lli)
        return RT_ENOMEM;

    cfg->sar = src;
    cfg->dar = dst;
    cfg->flag = DMA_XFER_SINGLE;
    cfg->dir = DMA_MEM_TO_MEM;
    cfg->brstSz = DMA_SLAVE_BUSWIDTH_4_BYTES;
    cfg->brstLen = 16;
    cfg->callback = callback;
    cfg->cparam = cparam;

    return HAL_RKDMA_Prepare(rt_pchan->pchan, cfg);
}

static int rkdma_get_position(struct rt_dma_chan *chan)
{
    struct rt_rkdma_chan *rt_pchan = to_pchan(chan);

    return HAL_RKDMA_GetPosition(rt_pchan->pchan);
}

static void rkdma_work(struct rt_work *work, void *work_data)
{
    const struct HAL_RKDMA_CHAN *ch = (const struct HAL_RKDMA_CHAN *)work_data;

    RT_ASSERT(ch);

    if (ch->callback)
        ch->callback(ch->cparam);
}

HAL_UNUSED static int rockchip_rkdma_irq(struct rt_dma_rkdma *rt_rkdma)
{
    rt_uint64_t irqstatus;
    rt_uint32_t i;

    RT_ASSERT(rt_rkdma);

    rt_interrupt_enter();
    irqstatus = HAL_RKDMA_SharedIrqHandler(rt_rkdma->rkdma->pReg);
    for (i = 0; i < rt_rkdma->channels; i++)
    {
        if (irqstatus & HAL_BIT64(i))
            rt_workqueue_dowork(rt_rkdma->isr_workqueue, &rt_rkdma->isr_work[i]);
    }

    rt_interrupt_leave();

    return 0;
}

int rt_hw_rkdma_init(void)
{
    struct rt_dma_rkdma *rt_rkdma;
    struct rt_dma_device *dma;
    HAL_Status hal_ret;
    char name[RT_NAME_MAX];
    int i, j;

    for (i = 0; i < HAL_ARRAY_SIZE(rk_rkdma_table); i++)
    {
        rt_rkdma = rk_rkdma_table[i];

        hal_ret = HAL_RKDMA_Init(rt_rkdma->rkdma->pReg);
        RT_ASSERT(hal_ret == HAL_OK);

        rt_snprintf(name, RT_NAME_MAX, "rkdma-%d", i);
        rt_rkdma->isr_workqueue = rt_workqueue_create(name, WORK_QUEUE_STACK_SIZE,
                                  WORK_QUEUE_PRIORITY);
        RT_ASSERT(rt_rkdma->isr_workqueue);

        rt_rkdma->channels = HAL_ARRAY_SIZE(rt_rkdma->rkdma->pReg->LCH);
        rt_rkdma->isr_work = rt_calloc(rt_rkdma->channels, sizeof(*(rt_rkdma->isr_work)));
        RT_ASSERT(rt_rkdma->isr_work);

        rt_rkdma->pchan = rt_calloc(rt_rkdma->channels, sizeof(*(rt_rkdma->pchan)));
        RT_ASSERT(rt_rkdma->pchan);

        for (j = 0; j < rt_rkdma->channels; j++)
        {
            rt_rkdma->pchan[j] = rt_malloc_align(sizeof(**(rt_rkdma->pchan)), DMA_CMD_ALIGN);
            RT_ASSERT(rt_rkdma->pchan[j]);
            rt_memset(rt_rkdma->pchan[j], 0x0, sizeof(**(rt_rkdma->pchan)));
        }

        for (j = 0; j < rt_rkdma->channels; j++)
            rt_work_init(&rt_rkdma->isr_work[j], rkdma_work, rt_rkdma->pchan[j]);

        dma = &rt_rkdma->dma;
        dma->base = (rt_base_t)rt_rkdma->rkdma->pReg;
        dma->start = rkdma_start;
        dma->stop = rkdma_stop;
        dma->request_channel = rkdma_request_channel;
        dma->release_channel = rkdma_release_channel;
        dma->config = rkdma_config;
        dma->prep_dma_memcpy = rkdma_prep_dma_memcpy;
        dma->prep_dma_cyclic = rkdma_prep_dma_cyclic;
        dma->prep_dma_single = rkdma_prep_dma_single;
        dma->get_position = rkdma_get_position;

        HAL_RKDMA_EnableSharedIrq(rt_rkdma->rkdma->pReg, rt_rkdma->rkdma->irqMask);
        rt_hw_interrupt_install(rt_rkdma->rkdma->irqNum, rt_rkdma->irq_handler, RT_NULL, name);
        rt_hw_interrupt_umask(rt_rkdma->rkdma->irqNum);

        hal_ret = rt_hw_dma_register(&rt_rkdma->dma);
        RT_ASSERT(hal_ret == HAL_OK);
    }

    return 0;
}
INIT_PREV_EXPORT(rt_hw_rkdma_init);

#endif
