/**
 * Copyright (c) 2025 rk Electronics Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 ******************************************************************************
 * @file    drv_flexbus_i2c.h
 * @author  Shengquan Zhong
 * @version V1.0
 * @date    2025-6-18
 * @brief   flexbus i2c master or slave mode driver
 *
 ******************************************************************************
 */

#ifndef __FLEXBUS_I2C_H__
#define __FLEXBUS_I2C_H__

#include <rtthread.h>

#define RK_FLEXBUS_I2C_TIMEOUT (1 * RT_TICK_PER_SECOND)
#define RK_FLEXBUS_I2C_SLAVE_SET_ADDR    0x0
#define RK_FLEXBUS_I2C_SLAVE_SET_BUF     0x1
#define RK_FLEXBUS_I2C_SLAVE_SET_RX_CB   0x2
#define RK_FLEXBUS_I2C_SLAVE_SET_TX_CB   0x3
#define RK_FLEXBUS_I2C_SLAVE_ENABLE      0x4
#define RK_FLEXBUS_I2C_SLAVE_DISABLE     0x5

struct rk_flexbus_i2c_slave_priv
{
    uint32_t slave_addr;
    uint8_t *slave_buf;
    uint32_t slave_buf_size;
    void (*rx_callback)(uint32_t reg_addr, uint32_t len);
    void (*tx_callback)(uint32_t reg_addr);
};

struct rk_flexbus_i2c
{
    struct rt_device parent;
    const char *name;
    struct rt_i2c_bus_device bus;
    rt_isr_handler_t irq_handler;
    int32_t error;
    struct rt_completion done;
    struct FLEXBUS_I2C_HANDLE instance;
    const struct HAL_FLEXBUS_I2C_DEV *hal_dev;
    const struct FLEXBUS_I2C_CONFIG *config;
};

#endif
