/**
  * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_icc.c
  * @version V0.1
  * @brief   interconnect driver
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-06-26     Canyang He      first implementation
  *
  ******************************************************************************
  */

#include <getopt.h>
#include <rtdevice.h>
#include <rtthread.h>
#include <rtdbg.h>
#ifdef RT_USING_PM
#include <drivers/pm.h>
#endif

#if defined(RT_USING_ICC)
#include "drv_icc.h"
#include "hal_base.h"
#include "hal_bsp.h"

/** @addtogroup RKBSP_Driver_Reference
 *  @{
 */

/** @addtogroup ICC
 *  @{
 */

/** @defgroup ICC_How_To_Use How To Use
 *  @{

The interconnect driver use to configure master's Priority, shaping, work mode, bandwidth limit setting.
 it can be used as following:

- dev = rt_device_find("icc")
- **get all config of a master**:
    - union ICC_ARGS args;
    - args.cfg.id = ICC_DSP0;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_GET_CONFIG, &args)
    - all config result is at args.cfg.config

- **get a master's priority setting**:
    - union ICC_ARGS args;
    - args.prio.id = ICC_DSP0;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_GET_PRIO, &args)
    - priority result is at args.prio.p0 and args.prio.p1

- **get a master's shaping setting**:
    - union ICC_ARGS args;
    - struct HAL_ICC_CONFIG cfg;
    - args.shaping.id = ICC_DSP0;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_GET_SHAPING, &args)
    - shaping result is at args.shaping.shaping

- **set all config of a master**:
    - union ICC_ARGS args;
    - args.cfg.config.p0 = 1;
    - args.cfg.config.p1 = 1;
    - args.cfg.config.mode = ICC_LIMITER;
    - args.cfg.config.bandwidth = 100;
    - args.cfg.config.saturation = 100;
    - args.cfg.config.extPrio = 0;
    - args.cfg.config.shaping = 0xff;
    - args.cfg.id = ICC_DSP0;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_SET_CONFIG, &args)

- **only modify some config of a master**:
    - union ICC_ARGS args;
    - args.cfg.id = ICC_DSP0;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_GET_CONFIG, &args)
    - args.cfg.config.p0 = 1;
    - args.cfg.config.p1 = 1;
    - args.cfg.config.shaping = 0xff;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_SET_CONFIG, &args)

- **set a master's priority**:
    - union ICC_ARGS args;
    - args.prio.id = ICC_DSP0;
    - args.prio.p0 = 1;
    - args.prio.p1 = 1;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_SET_PRIO, &args)

- **set a master's shaping**:
    - union ICC_ARGS args;
    - struct HAL_ICC_CONFIG cfg;
    - args.shaping.id = ICC_DSP0;
    - args.shaping.shaping = 0x8;
    - rt_device_control(dev, RT_DEVICE_CTRL_ICC_SET_SHAPING, &args)

 @} */

/** @defgroup ICC_Private_Definition Private Definition
 *  @{
 */
/********************* Private MACRO Definition ******************************/

/********************* Private Structure Definition **************************/
struct rk_icc_dev
{
    struct rt_device dev;
    const struct HAL_ICC_DEV *iccs;
    rt_mutex_t lock[ICC_ID_MAX];
};

/********************* Private Variable Definition ***************************/
static struct rk_icc_dev *g_icc_dev = RT_NULL;

/********************* Private Function Definition ***************************/

/** @} */
/********************* Public Function Definition ****************************/
/** @defgroup ICC_Exported_Functions_Group1 Suspend and Resume Functions

 This section provides functions allowing to suspend and resume the module:
 *  @{
 */
#if defined(RT_USING_PM)
/**
 * @brief  suspend function for interconnect
 * @param  dev: rt_device_t for interconnect
 * @param  mode: sleep mode
 * @return rt_err_t
 */
static int rt_icc_pm_suspend(const struct rt_device *device, rt_uint8_t mode)
{
    rt_err_t ret = RT_EOK;

    if (HAL_OK != HAL_ICC_Suspend())
    {
        LOG_E("%s: icc suspend fail!\n", __func__);
        ret = -RT_ERROR;
    }

    return ret;
}

/**
 * @brief  resume function for interconnect
 * @param  dev: rt_device_t for interconnect
 * @param  mode: sleep mode
 * @return rt_err_t
 */
static void rt_icc_pm_resume(const struct rt_device *device, rt_uint8_t mode)
{

    HAL_ICC_Resume();
}

static struct rt_device_pm_ops rk_icc_pm_ops =
{
    .suspend = rt_icc_pm_suspend,
    .resume = rt_icc_pm_resume,
};
#endif
/** @} */

/** @defgroup ICC_Exported_Functions_Group3 IO Functions

 This section provides functions allowing to IO controlling:

 *  @{
 */

/**
 * @brief  interconnect control function, can set master's priority,mode,bandwidth,saturation,external prioriy,shaping
 * @param  dev: rt_device_t for interconnect
 * @param  cmd: control command
 * @param  args: control argument
 * @return rt_err_t
 */
static rt_err_t icc_control(rt_device_t dev, int cmd, void *args)
{
    union ICC_ARGS *icc_args = (union ICC_ARGS *)args;
    struct rk_icc_dev *icc_dev = (struct rk_icc_dev *)dev->user_data;

    RT_ASSERT(dev != RT_NULL);

    switch (cmd)
    {
    case RT_DEVICE_CTRL_ICC_GET_CONFIG:
    {
        HAL_ICC_GetConfig(icc_args->cfg.id, &icc_args->cfg.config);
    }
    break;

    case RT_DEVICE_CTRL_ICC_SET_CONFIG:
    {
        rt_mutex_take(icc_dev->lock[icc_args->cfg.id], RT_WAITING_FOREVER);
        HAL_ICC_SetConfig(icc_args->cfg.id, &icc_args->cfg.config);
        rt_mutex_release(icc_dev->lock[icc_args->cfg.id]);
    }
    break;

    case RT_DEVICE_CTRL_ICC_GET_PRIO:
    {
        HAL_ICC_GetPrio(icc_args->prio.id, &icc_args->prio.p0, &icc_args->prio.p1);
    }
    break;

    case RT_DEVICE_CTRL_ICC_SET_PRIO:
    {
        rt_mutex_take(icc_dev->lock[icc_args->cfg.id], RT_WAITING_FOREVER);
        HAL_ICC_SetPrio(icc_args->prio.id, icc_args->prio.p0, icc_args->prio.p1);
        rt_mutex_release(icc_dev->lock[icc_args->cfg.id]);
    }
    break;

    case RT_DEVICE_CTRL_ICC_GET_SHAPING:
    {
        HAL_ICC_GetShaping(icc_args->shaping.id, &icc_args->shaping.shaping);
    }
    break;

    case RT_DEVICE_CTRL_ICC_SET_SHAPING:
    {
        rt_mutex_take(icc_dev->lock[icc_args->cfg.id], RT_WAITING_FOREVER);
        HAL_ICC_SetShaping(icc_args->shaping.id, icc_args->shaping.shaping);
        rt_mutex_release(icc_dev->lock[icc_args->cfg.id]);
    }
    break;

    default:
        return -RT_EINVAL;
    }

    return RT_EOK;
}

#ifdef RT_USING_DEVICE_OPS
const static struct rt_device_ops icc_ops =
{
    .init = RT_NULL,
    .open = RT_NULL,
    .close = RT_NULL,
    .read = RT_NULL,
    .write = RT_NULL,
    .control = icc_control
};
#endif
/** @} */

/** @defgroup ICC_Exported_Functions_Group4 Init and DeInit Functions

 This section provides functions allowing to init and deinit the module:
 *  @{
 */
/**
 * @brief  interconnect init.
 * @return rt_err_t
 */
static int rt_hw_icc_init(void)
{
    const struct HAL_ICC_DEV *iccs = g_iccDev;
    char lockName[RT_NAME_MAX];
    uint32_t id;
    rt_err_t ret;

    g_icc_dev = (struct rk_icc_dev *)rt_calloc(1, sizeof(struct rk_icc_dev));
    if (g_icc_dev == RT_NULL)
    {
        return -RT_ENOMEM;
    }

    rt_memset(lockName, 0, RT_NAME_MAX);
    g_icc_dev->iccs = iccs;
    for (id = 0; id < ICC_ID_MAX; id++)
    {
        rt_snprintf(lockName, RT_NAME_MAX, "%s%d", "ilock", id);
        g_icc_dev->lock[id] = rt_mutex_create(lockName, RT_IPC_FLAG_FIFO);
        if (!g_icc_dev->lock[id])
        {
            LOG_E("create icc mutex failed!\n");
            ret = -RT_ENOMEM;
            goto delete_mutex;
        }
    }

    g_icc_dev->dev.type    = RT_Device_Class_Miscellaneous;
#ifdef RT_USING_DEVICE_OPS
    g_icc_dev->dev.ops     = &icc_ops;
#else
    g_icc_dev->dev.init    = RT_NULL;
    g_icc_dev->dev.open    = RT_NULL;
    g_icc_dev->dev.close   = RT_NULL;
    g_icc_dev->dev.read    = RT_NULL;
    g_icc_dev->dev.write   = RT_NULL;
    g_icc_dev->dev.control = icc_control;
#endif
    g_icc_dev->dev.user_data = (void *)g_icc_dev;

    ret = rt_device_register(&g_icc_dev->dev, "icc", RT_DEVICE_FLAG_RDWR);
    if (ret)
    {
        goto delete_mutex;
    }
#if defined(RT_USING_PM)
    rt_pm_device_register(&g_icc_dev->dev, &rk_icc_pm_ops);
#endif
    return RT_EOK;

delete_mutex:
    for (id = 0; id < ICC_ID_MAX; id++)
    {
        if (g_icc_dev->lock[id])
        {
            rt_mutex_delete(g_icc_dev->lock[id]);
        }
    }
    rt_free(g_icc_dev);
    return ret;
}
INIT_DEVICE_EXPORT(rt_hw_icc_init);
/** @} */

/** @defgroup ICC_Exported_Functions_Group5 Other Functions
 *  @{
 */
void rt_hw_icc_config(struct HAL_ICC_INIT *icc_inits)
{
    HAL_ICC_Init(icc_inits);
}

#if defined(RT_USING_ICC_DBG) && defined(RT_USING_FINSH)
/**
 * @brief  icc command usage
 */
static void usage(void)
{
    rt_kprintf("dump or modify interconnect setting$\n\n");
    rt_kprintf("dump all interconnect setting:\n");
    rt_kprintf("icc -d\n\n");
    rt_kprintf("modify interconnect setting:\n");
    rt_kprintf("icc -n name [-0 priority0] [-1 priority1] [-m mode] [-b bandwidth] [-s saturation] [-e extPrio] [-p shaping] [-h]\n\n");
    rt_kprintf("    -n name:           master's name, see 'Name' in icc -d result (case-sensitive)\n");
    rt_kprintf("    -0 priority0:      Priority 0 to set, see 'P0' in icc -d result\n");
    rt_kprintf("                       in Fixed/Limiter mode, it's write priority\n");
    rt_kprintf("                       in Regulator mode, it's low priority\n");
    rt_kprintf("    -1 priority1:      Priority 1 to set, see 'P1' in icc -d result\n");
    rt_kprintf("                       in Fixed/Limiter mode, it's read priority\n");
    rt_kprintf("                       in Regulator mode, it's high priority\n");
    rt_kprintf("    -m mode:           mode to set, see 'mode' in icc -d result\n");
    rt_kprintf("                       0, Fixed mode\n");
    rt_kprintf("                       1, Limiter mode\n");
    rt_kprintf("                       2, Regulator mode\n");
    rt_kprintf("    -b bandwidth:      bandwidth to set, see 'bandwidth' in icc -d result\n");
    rt_kprintf("    -s saturation:     saturation to set, see 'saturation' in icc -d result\n");
    rt_kprintf("    -e extPrio:        ext priority to set, see 'extPrio' in icc -d result\n");
    rt_kprintf("                       0, disable ext priority\n");
    rt_kprintf("                       1, enable ext priority\n");
    rt_kprintf("    -p shaping:        shaping to set, see 'shaping' in icc -d result\n");
    rt_kprintf("    -h                 for help\n\n");
    rt_kprintf("Examples:\n");
    rt_kprintf("    icc -d                            dump all interconnect setting\n");
    rt_kprintf("    icc -n USB -0 5 -1 5              set USB priority 0 and priority 1 to 5\n");
    rt_kprintf("    icc -n USB -p 8                   set USB shaping to 8\n");
    rt_kprintf("    icc -n USB -0 5 -1 1 -m 0         set USB to Fixed mode\n");
    rt_kprintf("                                      and write priority = 5\n");
    rt_kprintf("                                      read priority = 3\n");
}

/**
 * @brief  dump all interconnect setting.
 */
static void icc_dump(void)
{
    const struct HAL_ICC_DEV *iccs = g_iccDev;
    struct HAL_ICC_CONFIG cfg;
    uint32_t id;

    rt_kprintf("%s: Name\t\tP0\tP1\tmode\tbandwidth\tsaturation\textPrio\tShaping\n", __func__);
    for (id = 0; id < ICC_ID_MAX; id++)
    {
        if (HAL_OK != HAL_ICC_GetConfig(id, &cfg))
        {
            LOG_E("%s: get %s icc config fail!\n", __func__, iccs[id].name);
            continue;
        }
        rt_kprintf("%s: %-12s\t%d\t%d\t%d\t0x%x\t\t0x%x\t\t0x%x\t%d\n", __func__, iccs[id].name,
                   cfg.p0, cfg.p1, cfg.mode, cfg.bandwidth,
                   cfg.saturation, cfg.extPrio, cfg.shaping);
    }
}

/**
 * @brief  icc command function
 */
static void icc(int argc, char **argv)
{
    union ICC_ARGS args;
    struct HAL_ICC_CONFIG valid;
    eICC_Id id = 0;
    uint32_t p0 = 0;
    uint32_t p1 = 0;
    eICC_Mode mode = 0;
    uint32_t bandwidth = 0;
    uint32_t saturation = 0;
    uint32_t extPrio = 0;
    uint32_t shaping = 0;
    char *endptr;
    int opt;

    if (argc == 1)
    {
        usage();
        return;
    }

    opterr = 0;
    optind = 0;
    rt_memset(&valid, 0x0, sizeof(struct HAL_ICC_CONFIG));

    while ((opt = getopt(argc, argv, "hdn:0:1:m:b:s:e:p:")) > 0)
    {
        switch (opt)
        {
        case 'h':
            usage();
            return;
        case 'd':
            icc_dump();
            return;
        case 'n':
            id = HAL_ICC_NameToId(optarg);
            if (id == ICC_ID_MAX)
            {
                rt_kprintf("invalid master name '%s'\n", optarg);
                return;
            }
            break;
        case '0':
            p0 = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad P0 value '%s'\n", optarg);
                return;
            }
            if (p0 >= ICC_PRIO_MAX)
            {
                rt_kprintf("P0 must < %d\n", ICC_PRIO_MAX);
            }
            valid.p0 = 1;
            break;
        case '1':
            p1 = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad P1 value '%s'\n", optarg);
                return;
            }
            if (p1 >= ICC_PRIO_MAX)
            {
                rt_kprintf("P1 must < %d\n", ICC_PRIO_MAX);
            }
            valid.p1 = 1;
            break;
        case 'm':
            mode = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad mode value '%s'\n", optarg);
                return;
            }
            if (mode >= ICC_MODE_MAX)
            {
                rt_kprintf("mode %d must < %d\n", mode, ICC_MODE_MAX);
            }
            valid.mode = 1;
            break;
        case 'b':
            bandwidth = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad bandwidth value '%s'\n", optarg);
                return;
            }
            valid.bandwidth = 1;
            break;
        case 's':
            saturation = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad saturation value '%s'\n", optarg);
                return;
            }
            valid.saturation = 1;
            break;
        case 'e':
            extPrio = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad extPrio value '%s'\n", optarg);
                return;
            }
            if ((extPrio != 0) && (extPrio != 1))
            {
                rt_kprintf("extPrio only support 0,1\n");
                return;
            }
            valid.extPrio = 1;
            break;
        case 'p':
            shaping = strtoul(optarg, &endptr, 0);
            if (*endptr)
            {
                rt_kprintf("Bad shaping value '%s'\n", optarg);
                return;
            }
            valid.shaping = 1;
            break;
        default:
            rt_kprintf("Unknown option: %c\n", opt);
            usage();
        }
    }
    args.cfg.id = id;
    rt_device_control(&g_icc_dev->dev, RT_DEVICE_CTRL_ICC_GET_CONFIG, &args);
    if (valid.p0 == 1)
    {
        args.cfg.config.p0 = p0;
    }
    if (valid.p1 == 1)
    {
        args.cfg.config.p1 = p1;
    }
    if (valid.mode == 1)
    {
        args.cfg.config.mode = mode;
    }
    if (valid.bandwidth == 1)
    {
        args.cfg.config.bandwidth = bandwidth;
    }
    if (valid.saturation == 1)
    {
        args.cfg.config.saturation = saturation;
    }
    if (valid.extPrio == 1)
    {
        args.cfg.config.extPrio = extPrio;
    }
    if (valid.shaping == 1)
    {
        args.cfg.config.shaping = shaping;
    }
    rt_device_control(&g_icc_dev->dev, RT_DEVICE_CTRL_ICC_SET_CONFIG, &args);
}

#include <finsh.h>
MSH_CMD_EXPORT(icc, dump or set interconnect setting);
#endif
/** @} */

/** @} */

/** @} */
#endif
