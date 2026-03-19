/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    core.h
  * @author  Zitong Cai
  * @version V0.1
  * @date    12-Mar-2025
  * @brief   serdes driver
  *
  ******************************************************************************
  */

#ifndef CORE_H
#define CORE_H

#include <rtthread.h>
#include <rtdevice.h>
#include <rtdbg.h>
#include "gpio.h"
#include "hal_base.h"

//#define SERDES_DEBUG_MFD
//#define SERDES_DEBUG_I2C
//#define SERDES_DEBUG_CHIP

#ifdef SERDES_DEBUG_MFD
#define SERDES_DBG_MFD(x...) rt_kprintf(x)
#else
#define SERDES_DBG_MFD(x...)
#endif

#ifdef SERDES_DEBUG_I2C
#define SERDES_DBG_I2C(x...) rt_kprintf(x)
#else
#define SERDES_DBG_I2C(x...)
#endif

#ifdef SERDES_DEBUG_CHIP
#define SERDES_DBG_CHIP(x...) rt_kprintf(x)
#else
#define SERDES_DBG_CHIP(x...)
#endif

#define RT_I2C_ERROR_TIMES   3
#define RT_SERDES_DEV_MAX    20

#define BIT(nr)             (1 << (nr))
#define __bf_shf(x) (__builtin_ffsll(x) - 1)

#define FIELD_GET(_mask, _reg)                      \
    ({                              \
        (typeof(_mask))(((_reg) & (_mask)) >> __bf_shf(_mask)); \
    })


#define RT_SERDES_PWR_CONTROL                   0
#define RT_SERDES_RST_CONTROL                   1
#define RT_SERDES_DETECT                        2

#define ARRAY_SIZE(x)   (sizeof(x) / sizeof(x[0]))

enum ser_link_mode
{
    SER_DUAL_LINK,
    SER_LINKA,
    SER_LINKB,
    SER_SPLITTER_MODE,
};

struct serdes_reg_config
{
    rt_uint16_t reg;
    rt_uint16_t def;
    rt_uint8_t mask;
};

struct rt_serdes_config
{
    rt_uint8_t reg_config_cnt;
    const struct serdes_reg_config *reg_config;
};

struct rt_serdes_gpio
{
    char *name;
    enum control_type type;
    uint32_t bank_id;
    uint32_t pin_id;
    uint32_t func_id;
    uint32_t bank_pin;
    uint8_t  active_state;
};

struct serdes_desc
{
    char *name;
    char *i2c_bus;
    rt_uint16_t i2c_addr;

    struct rt_serdes_gpio *reset_gpio;
    struct rt_serdes_gpio *enable_gpio;
    struct rt_serdes_config serdes_init_seq;
    struct rt_serdes_config serdes_init_iomux;
};

struct serdes_chip_data
{
    const char *name;
    enum serdes_id serdes_id;
    enum serdes_type serdes_type;
    const struct rt_serdes_chip_iomux_ops *iomux_ops;
    const struct rt_serdes_chip_bridge_ops *bridge_ops;
};

struct rt_serdes
{
    struct rt_device parent;
    struct HAL_LIST_NODE list;
    char dev_name[RT_NAME_MAX];
    struct rt_i2c_client *serdes_client;
    const struct serdes_desc *serdes_desc;
    const struct serdes_chip_data *chip_data;
};
typedef struct rt_serdes *rt_serdes_t;

struct serdes_id_data
{
    const char *name;
    const void *data;
};

struct rt_serdes_chip_iomux_ops
{
    int (*set_mux)(struct rt_serdes *serdes);
};

struct rt_serdes_chip_bridge_ops
{
    int (*detect)(struct rt_serdes *serdes, rt_uint8_t link);
};

HAL_LIST *rt_serdes_get_list();
rt_err_t rt_serdes_device_init(struct rt_serdes *serdes);
int serdes_i2c_set_iomux(struct rt_serdes *serdes);
int serdes_i2c_set_sequence(struct rt_serdes *serdes);
rt_serdes_t rt_serdes_match(const struct serdes_desc *serdes_desc);
int rt_serdes_reset_control(struct rt_serdes *serdes, rt_bool_t state);
int rt_serdes_enable_control(struct rt_serdes *serdes, rt_bool_t state);
rt_err_t serdes_reg_write(struct rt_serdes *serdes, rt_uint16_t reg, rt_uint8_t val);
rt_err_t serdes_reg_read(struct rt_serdes *serdes, rt_uint16_t reg, rt_uint8_t *val);
rt_err_t serdes_set_bits(struct rt_serdes *serdes, rt_uint16_t reg,
                         rt_uint8_t mask, rt_uint8_t val);

extern struct serdes_chip_data serdes_max96752_data;
extern struct serdes_chip_data serdes_max96789_data;
extern const struct serdes_desc rk_board_display_serdes[];
#endif
