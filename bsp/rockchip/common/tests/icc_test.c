/**
  * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    icc_test.c
  * @version V0.1
  * @brief   interconnect test
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-06-26     Canyang He      first implementation
  *
  ******************************************************************************
  */

#include <stdint.h>
#include <rtthread.h>
#include <rthw.h>

#include "hal_base.h"
#include "hal_bsp.h"

#if defined(RT_USING_COMMON_TEST_ICC)
int qos_test(eICC_Id id)
{
    rt_uint32_t j;
    rt_uint32_t p0;
    rt_uint32_t p1;
    int ret = RT_EOK;
    int aret = RT_EOK;
    struct HAL_ICC_CONFIG cfg;
    const struct HAL_ICC_DEV *icc = &g_iccDev[id];
    uintptr_t addr = (uintptr_t)icc->reg.pQos;

    if (addr == (uintptr_t)NULL)
    {
        return RT_EOK;
    }

    rt_kprintf("%s: qos base=0x%" PRIxPTR "\n", icc->name, addr);
    /* check default priority */
    if (HAL_OK != HAL_ICC_GetPrio(id, &p0, &p1))
    {
        rt_kprintf("%s: get %s icc config fail!\n", __func__, icc->name);
        return RT_ERROR;
    }
    if ((p0 != icc->defP0) || (p1 != icc->defP1))
    {
        rt_kprintf("%s default priority not correct!\n", icc->name);
        rt_kprintf("document default pri=%d, but readout P0=%d, P1=%d\n",
                   icc->defP0, p0, p1);
        ret = RT_ERROR;
        aret = RT_ERROR;
    }
    if (ret == RT_EOK)
        rt_kprintf("\tdefault priority       --- PASS\n");
    else
        rt_kprintf("\tdefault priority       --- FAIL\n");
    /* check priority writeable */
    ret = RT_EOK;
    for (j = 0; j < ICC_PRIO_MAX; j++)
    {
        if (HAL_OK != HAL_ICC_SetPrio(id, j, j))
        {
            rt_kprintf("%s: set %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (HAL_OK != HAL_ICC_GetPrio(id, &p0, &p1))
        {
            rt_kprintf("%s: get %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if ((p0 != j) || (p1 != j))
        {
            rt_kprintf("%s qos priority write 0x%lx, but readout P0=0x%lx, P1=0x%lx\n",
                       icc->name, j, p0, p1);
            ret = RT_ERROR;
            aret = RT_ERROR;
        }
    }
    if (ret == RT_EOK)
        rt_kprintf("\tpriority writeable     --- PASS\n");
    else
        rt_kprintf("\tpriority writeable     --- FAIL\n");
    /* check mode writeable */
    if (HAL_OK != HAL_ICC_GetConfig(id, &cfg))
    {
        rt_kprintf("%s: get %s icc config fail!\n", __func__, icc->name);
        return RT_ERROR;
    }
    ret = RT_EOK;
    for (j = 0; j < ICC_MODE_MAX; j++)
    {
        cfg.mode = j;
        if (HAL_OK != HAL_ICC_SetConfig(id, &cfg))
        {
            rt_kprintf("%s: set %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (HAL_OK != HAL_ICC_GetConfig(id, &cfg))
        {
            rt_kprintf("%s: get %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (cfg.mode != j)
        {
            rt_kprintf("%s qos mode write 0x%lx, but readout=0x%lx\n",
                       icc->name, j, cfg.mode);
            ret = RT_ERROR;
            aret = RT_ERROR;
        }
    }
    if (ret == RT_EOK)
        rt_kprintf("\tMode writeable         --- PASS\n");
    else
        rt_kprintf("\tMode writeable         --- FAIL\n");
    /* check ext priority writeable */
    ret = RT_EOK;
    for (j = 0; j < 2; j++)
    {
        cfg.extPrio = j;
        if (HAL_OK != HAL_ICC_SetConfig(id, &cfg))
        {
            rt_kprintf("%s: set %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (HAL_OK != HAL_ICC_GetConfig(id, &cfg))
        {
            rt_kprintf("%s: get %s icc config fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (cfg.extPrio != j)
        {
            rt_kprintf("%s ext priority write 0x%lx, but readout=0x%lx\n",
                       icc->name, j, cfg.extPrio);
            ret = RT_ERROR;
            aret = RT_ERROR;
        }
    }
    if (ret == RT_EOK)
        rt_kprintf("\text priority writeable --- PASS\n");
    else
        rt_kprintf("\text priority writeable --- FAIL\n");
    return aret;
}

int shaping_test(eICC_Id id)
{
    int ret = RT_EOK;
    rt_uint32_t j;
    rt_uint32_t val;
    const struct HAL_ICC_DEV *icc = &g_iccDev[id];
    uintptr_t addr = (uintptr_t)icc->reg.pShaping;

    if (addr == (uintptr_t)NULL)
    {
        return RT_EOK;
    }

    rt_kprintf("%s: shaping base=0x%" PRIxPTR "\n", icc->name, addr);
    /* check shaping writeable */
    for (j = 0; j < 0x100; j++)
    {
        if (HAL_OK != HAL_ICC_SetShaping(id, j))
        {
            rt_kprintf("%s: set %s icc shaping fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if (HAL_OK != HAL_ICC_GetShaping(id, &val))
        {
            rt_kprintf("%s: get %s icc shaping fail!\n", __func__, icc->name);
            return RT_ERROR;
        }
        if ((val & 0xff) != j)
        {
            rt_kprintf("%s shaping write 0x%lx, but readout=0x%lx\n",
                       icc->name, j, val & 0xff);
            ret = RT_ERROR;
        }
    }
    if (ret == RT_EOK)
        rt_kprintf("\tShaping writeable      --- PASS\n");
    else
        rt_kprintf("\tShaping writeable      --- FAIL\n");
    return ret;
}

void icc_test(void)
{
    int ret = RT_EOK;
    uint32_t id;

    for (id = 0; id < ICC_ID_MAX; id++)
    {
        ret |= qos_test(id);
        ret |= shaping_test(id);
    }
    if (ret != RT_EOK)
    {
        rt_kprintf("FAIL!!!\n");
    }
    else
    {
        rt_kprintf("PASS!\n");
    }
    rt_kprintf("Finish!\n");
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(icc_test, interconnect test);
#endif
#endif
