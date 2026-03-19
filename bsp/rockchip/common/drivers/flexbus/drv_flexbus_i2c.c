/**
 * Copyright (c) 2025 rk Electronics Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 ******************************************************************************
 * @file    drv_flexbus_i2c.c
 * @author  Shengquan Zhong
 * @version V1.0
 * @date    2025-4-16
 * @brief   flexbus i2c master or slave mode driver
 *
 ******************************************************************************
 */

#include <rthw.h>
#include <rtdevice.h>

#if defined(RT_USING_FLEXBUS) && defined(RT_USING_FLEXBUS_I2C)
#include <rtdbg.h>
#include <rtdef.h>
#include <rtthread.h>
#include "dma.h"
#include "drv_flexbus.h"
#include "drv_flexbus_i2c.h"
#include "hal_base.h"
#include "hal_bsp.h"

#if defined(RT_USING_CRU)
#include "drv_clock.h"
#endif

static void rk_flexbus_i2c_irq(struct rk_flexbus_i2c *i2c)
{
    struct FLEXBUS_I2C_HANDLE *pI2C = &i2c->instance;
    int status;

    rt_interrupt_enter();

    status = HAL_FLEXBUS_I2C_IrqHandler(pI2C);
    if (status != HAL_BUSY)
    {
        i2c->error = status;
        if (i2c->error)
            LOG_E("irq handle error: %d.\n", i2c->error);
        if (i2c->config->mode == FLEXBUS_I2C_MASTER)
            rt_completion_done(&i2c->done);
    }

    rt_interrupt_leave();
}

static rt_err_t rk_flexbus_i2c_configure(struct rk_flexbus_i2c *i2c, struct rt_i2c_msg *msgs, int num)
{
    struct FLEXBUS_I2C_HANDLE *pI2C = &i2c->instance;
    uint32_t addr = (msgs[0].addr & 0x7f) << 1;
    struct rt_i2c_msg *message;
    uint32_t reg_addr = 0;
    rt_err_t ret = 0;

    if (num >= 2 && msgs[0].len == i2c->config->regLen && msgs[0].addr == msgs[1].addr &&
            !(msgs[0].flags & RT_I2C_RD) && (msgs[1].flags & RT_I2C_RD))
    {
        int i;

        for (i = 0; i < msgs[0].len; ++i)
            reg_addr |= msgs[0].buf[i] << (i * 8);

        HAL_FLEXBUS_I2C_ConfigureMode(pI2C, FLEXBUS_I2C_READ_REG, addr, reg_addr);

        message = &msgs[1];
        ret = 2;
    }
    else
    {
        if (msgs[0].flags & RT_I2C_RD)
        {
            addr |= 1; /* set read bit */
            HAL_FLEXBUS_I2C_ConfigureMode(pI2C, FLEXBUS_I2C_QUICK_READ, addr, 0);
        }
        else
        {
            HAL_FLEXBUS_I2C_ConfigureMode(pI2C, FLEXBUS_I2C_WRITE_REG, addr, 0);
        }

        message = &msgs[0];
        ret = 1;
    }

    HAL_FLEXBUS_I2C_Setup(pI2C, message->buf, message->len);

    return ret;
}

static rt_size_t rk_flexbus_i2c_xfer(struct rt_i2c_bus_device *bus, struct rt_i2c_msg msgs[], rt_uint32_t num)
{
    struct rk_flexbus_i2c *i2c = bus->priv;
    struct FLEXBUS_I2C_HANDLE *pI2C = &i2c->instance;
    int i, ret = 0;
    bool use_interrupt = true;
    const struct HAL_FLEXBUS_I2C_DEV *i2c_dev = i2c->hal_dev;

    if (use_interrupt)
        rt_hw_interrupt_umask(i2c_dev->irqNumLs);

    for (i = 0; i < num; i += ret)
    {
        uint32_t tmo = RK_FLEXBUS_I2C_TIMEOUT;

        ret = rk_flexbus_i2c_configure(i2c, msgs + i, num - i);
        if (ret <= 0)
        {
            LOG_E("flexbus i2c setup failed\n");
            break;
        }

        if (use_interrupt)
        {
            int timeout = 0;

            HAL_FLEXBUS_I2C_Transfer(pI2C);
            timeout = rt_completion_wait(&i2c->done, rt_tick_from_millisecond(tmo));
            if (timeout)
                tmo = 0;
        }
        else
        {
            HAL_FLEXBUS_I2C_Transfer(pI2C);
            do
            {
                rt_thread_delay(1);
                i2c->error = HAL_FLEXBUS_I2C_IrqHandler(pI2C);
                if (i2c->error != HAL_BUSY)
                    break;
            }
            while (tmo--);
        }

        if (tmo <= 0)
        {
            HAL_FLEXBUS_I2C_ForceStop(pI2C);
            ret = -RT_ETIMEOUT;
            LOG_E("flexbus i2c transfer timeout\n");
            break;
        }

        if (i2c->error)
        {
            ret = i2c->error;
            break;
        }
    }

    if (use_interrupt)
        rt_hw_interrupt_mask(i2c_dev->irqNumLs);

    return ret < 0 ? ret : num;
}

static struct rt_i2c_bus_device_ops bus_ops =
{
    .master_xfer = rk_flexbus_i2c_xfer,
};

static rt_err_t rk_flexbus_i2c_set_slave_addr(struct rk_flexbus_i2c *i2c, uint32_t addr)
{
    HAL_FLEXBUS_I2C_SetSlaveAddr(&i2c->instance, addr);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_set_slave_buf(struct rk_flexbus_i2c *i2c, uint8_t *buf, uint32_t size)
{
    HAL_FLEXBUS_I2C_SetSlaveBuf(&i2c->instance, buf, size);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_set_rx_callback(struct rk_flexbus_i2c *i2c, void (*cb)(uint32_t reg_addr, uint32_t len))
{
    HAL_FLEXBUS_I2C_SetSlaveRxCb(&i2c->instance, cb);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_set_tx_callback(struct rk_flexbus_i2c *i2c, void (*cb)(uint32_t reg_addr))
{
    HAL_FLEXBUS_I2C_SetSlaveTxCb(&i2c->instance, cb);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_enable_slave(struct rk_flexbus_i2c *i2c)
{
    HAL_FLEXBUS_I2C_EnableSlave(&i2c->instance);
    rt_hw_interrupt_umask(i2c->hal_dev->irqNumLs);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_disable_slave(struct rk_flexbus_i2c *i2c)
{
    rt_hw_interrupt_mask(i2c->hal_dev->irqNumLs);
    HAL_FLEXBUS_I2C_DisableSlave(&i2c->instance);

    return RT_EOK;
}

static rt_err_t rk_flexbus_i2c_slave_control(rt_device_t dev, int cmd, void *args)
{
    struct rk_flexbus_i2c *i2c = (struct rk_flexbus_i2c *)dev->user_data;
    struct rk_flexbus_i2c_slave_priv *priv = (struct rk_flexbus_i2c_slave_priv *)args;

    RT_ASSERT(i2c != RT_NULL);

    switch (cmd)
    {
    case RK_FLEXBUS_I2C_SLAVE_SET_ADDR:
        if (priv)
            rk_flexbus_i2c_set_slave_addr(i2c, priv->slave_addr);
        break;
    case RK_FLEXBUS_I2C_SLAVE_SET_BUF:
        if (priv)
            rk_flexbus_i2c_set_slave_buf(i2c, priv->slave_buf, priv->slave_buf_size);
        break;
    case RK_FLEXBUS_I2C_SLAVE_SET_RX_CB:
        if (priv)
            rk_flexbus_i2c_set_rx_callback(i2c, priv->rx_callback);
        break;
    case RK_FLEXBUS_I2C_SLAVE_SET_TX_CB:
        if (priv)
            rk_flexbus_i2c_set_tx_callback(i2c, priv->tx_callback);
        break;
    case RK_FLEXBUS_I2C_SLAVE_ENABLE:
        rk_flexbus_i2c_enable_slave(i2c);
        break;
    case RK_FLEXBUS_I2C_SLAVE_DISABLE:
        rk_flexbus_i2c_disable_slave(i2c);
        break;
    default:
        break;
    }

    return RT_EOK;
}

#ifdef RT_USING_DEVICE_OPS
const static struct rt_device_ops flexbus_i2c_slave_ops =
{
    RT_NULL,
    RT_NULL,
    RT_NULL,
    RT_NULL,
    RT_NULL,
    rk_flexbus_i2c_slave_control
};
#endif

static rt_err_t rt_rk_flexbus_i2c_probe(struct rk_flexbus_i2c *i2c)
{
    struct flexbus_dev *flexbus;
    const struct HAL_FLEXBUS_I2C_DEV *i2c_dev = i2c->hal_dev;

    flexbus = (struct flexbus_dev *)rt_device_find("flexbus");
    if (flexbus == RT_NULL)
    {
        LOG_E("%s failed! Can't find flexbus device!\n", __func__);
        return -RT_ERROR;
    }

    i2c->instance.fb = &flexbus->instance;
    i2c->instance.config = i2c->config;

    rt_hw_interrupt_install(i2c_dev->irqNumLs, i2c->irq_handler, i2c, i2c->name);
    rt_hw_interrupt_mask(i2c_dev->irqNumLs);

    HAL_FLEXBUS_I2C_Init(&i2c->instance, i2c_dev);

    if (i2c->config->mode == FLEXBUS_I2C_SLAVE)
    {
        /* register i2c slave device to RT-Thread */
        struct rt_device *device = &i2c->parent;

        device->user_data = i2c;
        device->type    = RT_Device_Class_I2CBUS;

#ifdef RT_USING_DEVICE_OPS
        device->ops     = &flexbus_i2c_slave_ops;
#else
        device->init    = RT_NULL;
        device->open    = RT_NULL;
        device->close   = RT_NULL;
        device->read    = RT_NULL;
        device->write   = RT_NULL;
        device->control = rk_flexbus_i2c_slave_control;
#endif

        if (rt_device_register(device, i2c->name, RT_DEVICE_FLAG_RDWR))
        {
            LOG_E("%s failed! register i2c slave device failed!\n", __func__);
            return -RT_ERROR;
        }

        return RT_EOK;
    }

    i2c->bus.parent.user_data = i2c;

    rt_completion_init(&i2c->done);

    return rt_i2c_bus_device_register(&i2c->bus, i2c->name);
}

RT_WEAK const struct FLEXBUS_I2C_CONFIG flexbus_i2c_config_table[] =
{
    {
        .pLsReg = FLEXBUS_LS_CH0,
        .mode = FLEXBUS_I2C_MASTER,
        .dataMode = FLEXBUS_I2C_CPU,
        .speed = FLEXBUS_I2C_100K,
        .regLen = 1,
    },
    { /* sentinel */ }
};

static struct rk_flexbus_i2c flexbus_i2c0;

static void rk_flexbus_i2c0_irq(int irq, void *param)
{
    rk_flexbus_i2c_irq(&flexbus_i2c0);
}

static struct rk_flexbus_i2c flexbus_i2c0 =
{
    .bus.priv = &flexbus_i2c0,
    .bus.ops = &bus_ops,
    .bus.timeout = RK_FLEXBUS_I2C_TIMEOUT,
    .name = "flx-i2c0",
    .hal_dev = &g_flexbusI2CDev,
    .irq_handler = rk_flexbus_i2c0_irq,
};

static struct rk_flexbus_i2c *const flexbus_i2c_table[] =
{
    &flexbus_i2c0,
    RT_NULL,
};

static int rk_rt_hw_flexbus_i2c_init(void)
{
    struct rk_flexbus_i2c *const *i2c;
    const struct FLEXBUS_I2C_CONFIG *cfg;

    for (i2c = flexbus_i2c_table; *i2c != RT_NULL; i2c++)
    {
        for (cfg = flexbus_i2c_config_table; cfg->pLsReg != 0; cfg++)
        {
            if ((*i2c)->hal_dev->pLsReg == cfg->pLsReg)
            {
                (*i2c)->config = cfg;
            }
        }
        rt_rk_flexbus_i2c_probe(*i2c);
    }

    return 0;
}

INIT_DEVICE_EXPORT(rk_rt_hw_flexbus_i2c_init);

#endif
