/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_spi2apb.c
  * @author  David Wu
  * @version V0.1
  * @date    20-Mar-2019
  * @brief   spi2apb driver
  *
  ******************************************************************************
  */

#include <rthw.h>
#include <rtdevice.h>
#include <rtthread.h>
#include "hal_base.h"
#include "spi2apb.h"

#if defined(RT_USING_SPI2APB)

#define SPI2APB_DEBUG 0

#if SPI2APB_DEBUG
#define spi2apb_dbg(dev, fmt, ...) \
do { \
    rt_kprintf("%s:", ((struct rt_device *)dev)->parent.name); \
    rt_kprintf(fmt, ##__VA_ARGS__); \
} while(0)
#else
#define spi2apb_dbg(dev, fmt, ...) \
do { \
} while(0)
#endif

#define spi2apb_err(dev, fmt, ...) \
do { \
    rt_kprintf("%s:", ((struct rt_device *)dev)->parent.name); \
    rt_kprintf(fmt, ##__VA_ARGS__); \
} while(0)

struct rockchip_spi2apb
{
    /* SPI bus */
    struct rt_spi_bus bus;
    struct rt_spi_device dev;

    /* hardware related */
    struct SPI2APB_REG *base;
    rt_uint8_t irq;
    void (*isr)(void);
    spi2apb_callback callback;
    uint32_t regs_backup[3];
    uint32_t ctrl_basic;

    /* status */
    struct rt_completion done;
    int32_t xfer_status;
};

static void rockchip_spi2apb_irq(struct rockchip_spi2apb *spi2apb)
{
    int ret = RT_EOK;
#if (SPI2APB_VER >= 4)
    eSPI2APB_isrType result;
    uint32_t isr_val;
#endif

    /* enter interrupt */
    rt_interrupt_enter();

#if (SPI2APB_VER >= 4)
    result = HAL_SPI2APB_IrqHandler(spi2apb->base, &isr_val);

    if (result == SPI2APB_ISR_XFER_OK || result == SPI2APB_ISR_CS_INACTIVE)
    {
        ret = RT_EOK;
    }
    else
    {
        ret = -RT_EIO;
        spi2apb->xfer_status = -RT_EIO;
    }
    rt_completion_done(&spi2apb->done);
#else
    HAL_SPI2APB_CleanIrq(spi2apb->base);
#endif

    if (spi2apb->callback)
        spi2apb->callback(ret);

    /* leave interrupt */
    rt_interrupt_leave();
}

static rt_err_t rockchip_spi2apb_control(rt_device_t dev, int cmd, void *arg)
{
    struct rockchip_spi2apb *spi2apb = dev->user_data;
    struct SPI2APB_REG *pReg;
    rt_err_t ret = RT_EOK;

    RT_ASSERT(spi2apb != RT_NULL);
    RT_ASSERT(arg != RT_NULL);

    pReg = spi2apb->base;
    spi2apb_dbg(dev, "rt_spi2apb_control cmd: %d\n", cmd);

    switch (cmd)
    {
    case RT_DEVICE_CTRL_SPI2APB_QUERY_STATUS:
        *(rt_uint32_t *)arg = HAL_SPI2APB_ReadStatus(pReg);
        break;
    case RT_DEVICE_CTRL_SPI2APB_REGISTER_CB:
        /* Enable irq. */
        spi2apb->callback = (spi2apb_callback)arg;
        break;
    case RT_DEVICE_CTRL_SPI2APB_READ_REG0:
        *(rt_uint32_t *)arg = HAL_SPI2APB_ReadReg0(pReg);
        break;
    case RT_DEVICE_CTRL_SPI2APB_READ_REG1:
        *(rt_uint32_t *)arg = HAL_SPI2APB_ReadReg1(pReg);
        break;
    case RT_DEVICE_CTRL_SPI2APB_WRITE_REG2:
        HAL_SPI2APB_WriteReg2(pReg, *((rt_uint32_t *)arg));
        break;
    default:
        ret = RT_EINVAL;
        break;
    }

    return ret;
}

static rt_err_t rockchip_spi2apb_configure(struct rt_spi_device *device,
        struct rt_spi_configuration *cfg)
{
    struct rockchip_spi2apb *spi2apb = device->bus->parent.user_data;
    uint32_t ctrl = 0;

#if (SPI2APB_VER >= 4)
    ctrl |= (cfg->mode & 0x3) << SPI2APB_CTRL0_CKM_SHIFT;
#else
    if ((cfg->mode & 0x3) == 0)
        ctrl |= SPI2APB_TXCP_INVERT;
    else if ((cfg->mode & 0x3) == 2)
        ctrl |= SPI2APB_RXCP_INVERT;
    else
        return -RT_EINVAL;
#endif

    /* MSB or LSB */
    if (cfg->mode & RT_SPI_MSB)
        ctrl |= SPI2APB_MSB;

    if (cfg->reserved & RK_SPI_RESERVED_BIG_ENDIAN)
        ctrl |= SPI2APB_BIG_ENDIAN;

    spi2apb->ctrl_basic = ctrl;
    spi2apb_dbg("%s mode=%x reserved=%x", __func__, cfg->mode, cfg->reserved);
    HAL_SPI2APB_Configurate(spi2apb->base, ctrl);

    return RT_EOK;
}

#if (SPI2APB_VER >= 4)
static rt_uint32_t rockchip_spi2apb_xfer(struct rt_spi_device *device, struct rt_spi_message *message)
{
    struct rockchip_spi2apb *spi2apb = device->bus->parent.user_data;
    uintptr_t addr;
    uint32_t ctrl;

    if (message->send_buf && message->recv_buf)
    {
        spi2apb_err(&spi2apb->bus.parent, "spia2pb isn't support duplex mode\n");
        return -RT_EINVAL;
    }

    spi2apb->xfer_status = RT_EOK;
    ctrl = spi2apb->ctrl_basic | SPI2APB_CTRL0_BCAE_MASK;
    if (message->send_buf)
    {
        ctrl |= SPI2APB_CTRL0_WRE_MASK;
        addr = (uintptr_t)message->send_buf;
    }
    else
    {
        addr = (uintptr_t)message->recv_buf;
    }
    HAL_SPI2APB_Configurate(spi2apb->base, ctrl);

#ifdef RT_USING_CACHE
    rt_hw_cpu_dcache_ops(RT_HW_CACHE_FLUSH, (void *)addr, message->length);
#endif

    HAL_SPI2APB_Transfer(spi2apb->base, addr);

    rt_completion_wait(&spi2apb->done, RT_WAITING_FOREVER);

#ifdef RT_USING_CACHE
    if (message->recv_buf)
    {
        rt_hw_cpu_dcache_ops(RT_HW_CACHE_INVALIDATE, (void *)addr, message->length);
    }
#endif
    HAL_SPI2APB_Configurate(spi2apb->base, spi2apb->ctrl_basic);

    return message->length;
}
#endif

static struct rt_spi_ops rockchip_spi2apb_ops =
{
    rockchip_spi2apb_configure,
#if (SPI2APB_VER >= 4)
    rockchip_spi2apb_xfer,
#endif
};

#ifdef RT_USING_PM
/**
 * rockchip_spi_suspend - suspend function for SPI Controller
 * @device: spi device structure
 */
static int rockchip_spi2apb_suspend(const struct rt_device *device, rt_uint8_t mode)
{
    struct rockchip_spi2apb *spi2apb = (struct rockchip_spi2apb *)device;

    HAL_SPI2APB_Suspend(spi2apb->base, spi2apb->regs_backup);
    return RT_EOK;
}

/**
 * rockchip_spi_resume - resume function for SPI Controller
 * @device: spi device structure
 */
static void rockchip_spi2apb_resume(const struct rt_device *device, rt_uint8_t mode)
{
    struct rockchip_spi2apb *spi2apb = (struct rockchip_spi2apb *)device;

    HAL_SPI2APB_Resume(spi2apb->base, spi2apb->regs_backup);
}

static struct rt_device_pm_ops rockchip_spi2apb_pm_ops =
{
    .suspend = rockchip_spi2apb_suspend,
    .resume = rockchip_spi2apb_resume,
};
#endif

int rockchip_spi2apb_init(struct rockchip_spi2apb *spi2apb, char *bus_name, char *device_name)
{
    rt_err_t ret;

    /* default mode0, msb, big enadian */
#ifdef SPI2APB_TXCP_INVERT
    HAL_SPI2APB_Configurate(spi2apb->base, SPI2APB_BIG_ENDIAN | SPI2APB_MSB | SPI2APB_TXCP_INVERT);
#else
    HAL_SPI2APB_Configurate(spi2apb->base, SPI2APB_BIG_ENDIAN | SPI2APB_MSB);
#endif

    rt_completion_init(&spi2apb->done);

    /* register irq */
    rt_hw_interrupt_install(spi2apb->irq, (void *)spi2apb->isr, spi2apb, bus_name);
    rt_hw_interrupt_umask(spi2apb->irq);
    HAL_SPI2APB_UnmaskIrq(spi2apb->base, true);

    spi2apb->bus.parent.user_data = spi2apb;

#ifdef RT_USING_PM
    rt_pm_device_register((struct rt_device *)spi2apb, &rockchip_spi2apb_pm_ops);
#endif

    ret = rt_spi_bus_register(&spi2apb->bus, bus_name, &rockchip_spi2apb_ops);
    if (ret)
    {
        rt_kprintf("spi2apb bus register failed, ret=%d\n", ret);
    }

    ret = rt_spi_bus_attach_device(&spi2apb->dev, device_name, bus_name, RT_NULL);
    if (ret)
    {
        rt_kprintf("spi2apb dev register failed, ret=%d\n", ret);
    }

    spi2apb->bus.parent.control = rockchip_spi2apb_control;

    return ret;
}

#define DEFINE_ROCKCHIP_SPI2APB(ID)                                                                   \
                                                                                                      \
static void rockchip_spi2apb##ID##_irq(int irq, void *param);                                         \
                                                                                                      \
static struct rockchip_spi2apb s_spi2apb##ID =                                                        \
{                                                                                                     \
    .base = SPI2APB##ID,                                                                              \
    .irq = SPI2APB##ID##_IRQn,                                                                        \
    .isr = (void *)&rockchip_spi2apb##ID##_irq,                                                       \
};                                                                                                    \
                                                                                                      \
static void rockchip_spi2apb##ID##_irq(int irq, void *param)                                          \
{                                                                                                     \
    rockchip_spi2apb_irq(&s_spi2apb##ID);                                                             \
}                                                                                                     \

#ifdef SPI2APB0
DEFINE_ROCKCHIP_SPI2APB(0)
#else
static void rockchip_spi2apb0_irq(int irq, void *param);

static struct rockchip_spi2apb s_spi2apb0 =
{
    .base = SPI2APB,
    .irq = SPISLV0_IRQn,
    .isr = (void *) &rockchip_spi2apb0_irq,
};

static void rockchip_spi2apb0_irq(int irq, void *param)
{
    rockchip_spi2apb_irq(&s_spi2apb0);
}

#endif

#ifdef RT_USING_SPI2APB1
DEFINE_ROCKCHIP_SPI2APB(1)
#endif

int rt_hw_spi2apb_init(void)
{
    rockchip_spi2apb_init(&s_spi2apb0, "spislv", "spi2apb");

#ifdef RT_USING_SPI2APB1
    rockchip_spi2apb_init(&s_spi2apb1, "spislv1", "spi2apb1");
#endif

    return 0;
}

INIT_DEVICE_EXPORT(rt_hw_spi2apb_init);

#endif
