/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    serdes_i2c.c
  * @author  Zitong Cai
  * @version V0.1
  * @date    12-Mar-2025
  * @brief   serdes driver
  *
  ******************************************************************************
  */

#include "core.h"

static HAL_LIST_HEAD(serdes_list);

HAL_LIST *rt_serdes_get_list()
{
    return &serdes_list;
}

int rt_serdes_probe(void)
{
    int ret;
    struct rt_serdes *serdes;
    const struct serdes_desc *desc;

    if (!rk_board_display_serdes[0].name)
    {
        rt_kprintf("rk_board_display_serdes is empty\n");
        return -RT_ERROR;
    }

    for (desc = rk_board_display_serdes; desc->name != RT_NULL; desc++)
    {
        serdes = rt_serdes_match(desc);
        if (!serdes)
            continue;

        ret = rt_serdes_device_init(serdes);
        if (ret != RT_EOK)
            continue;

        HAL_LIST_Init(&serdes->list);
        HAL_LIST_InsertBefore(&serdes_list, &serdes->list);
    }

    return RT_EOK;
}
INIT_DEVICE_EXPORT(rt_serdes_probe);

void rt_serdes_thread(void *parameter)
{
    int i, ret;
    rt_device_t dev;
    struct rt_serdes *serdes;

    HAL_LIST_FOR_EACH_ENTRY(serdes, &serdes_list, list)
    {
        dev = rt_device_find(serdes->dev_name);
        if (!serdes)
        {
            rt_kprintf("Can't find device: %s\n", serdes->dev_name);
            continue;
        }

        ret = rt_device_init(dev);
        if (ret != RT_EOK)
            continue;

        ret = rt_device_control(dev, RT_SERDES_DETECT, RT_NULL);
        if (ret != RT_EOK)
            continue;

        rt_kprintf("serdes %s init successful!\n", serdes->dev_name);
    }

    return;
}

int rt_serdes_start(void)
{
    int i, ret;
    rt_device_t dev;
    struct rt_serdes *serdes;
    rt_thread_t serdes_thread;
    rt_bool_t state = PIN_HIGH;

    if (HAL_LIST_IsEmpty(&serdes_list))
    {
        rt_kprintf("serdes_list is null\n");
        return -RT_ERROR;
    }

    HAL_LIST_FOR_EACH_ENTRY(serdes, &serdes_list, list)
    {
        dev = rt_device_find(serdes->dev_name);
        if (!dev)
        {
            rt_kprintf("Can't find device: %s\n", serdes->dev_name);
            continue;
        }

        ret = rt_device_control(dev, RT_SERDES_PWR_CONTROL, &state);
        if (ret != RT_EOK)
            continue;
    }

    serdes_thread = rt_thread_create("rt_serdes_work_thread",
                                     rt_serdes_thread, RT_NULL,
                                     1024, 16, 20);
    if (serdes_thread == RT_NULL)
    {
        rt_kprintf("failed to create serdes thread\n");
        return -RT_ERROR;
    }

    rt_thread_startup(serdes_thread);

    return RT_EOK;
}

INIT_COMPONENT_EXPORT(rt_serdes_start);
