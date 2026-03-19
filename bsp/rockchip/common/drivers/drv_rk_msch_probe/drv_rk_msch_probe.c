/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  ******************************************************************************
  * @file    drv_rk_msch_probe.c
  * @author  Zhihuan He
  * @version V0.1
  * @date    2025-07-15
  * @brief   rockchip msch probe driver
  ******************************************************************************
  */

#include "hal_base.h"
#include "hal_bsp.h"

#ifdef RT_USING_RK_MSCH_PROBE

#include <getopt.h>

#include "rk_msch_probe.h"

#define RK_MSCH_PROBE_VERSION                         "V1.12_20250710"

static rt_thread_t g_rk_msch_probe_thread = RT_NULL;

static void print_help_info(void)
{
    rt_kprintf("Usage: [-m master] [-l log_level] [-t test_loop] [-d msecs] [-f freq] [-h]\n");
    rt_kprintf("-d msecs: mean the time of monitor, default 1000ms\n");
    rt_kprintf("-f freq: mean current dram frequency unit MHz, LP5 is WCK frequency(DQS frequency)\n");
    rt_kprintf("-t test_loop: means test loop, default forever\n");
    rt_kprintf("    -t 1: will test loop once.\n");
    rk_msch_probe_platform_help_info();
    rt_kprintf("-h for help.\n");
}

static void div_fineness_statist_loop(struct msch_probe *g_memMschProbeDev,
                                      struct mem_mon_prb_class *p_mem_handler)
{
    struct mem_mon_info *mem_monitor = &g_memMschProbeDev->mem_mon_prb.mem_monitor;

    rk_msch_probe_go_start(g_memMschProbeDev, p_mem_handler);

    rt_thread_delay(rt_tick_from_millisecond(20));

    rk_msch_probe_go_stop(g_memMschProbeDev, p_mem_handler);

    rk_msch_probe_get_probe_total(g_memMschProbeDev, mem_monitor->mem_info.max_chn);
    rk_msch_probe_get_monitor_total(g_memMschProbeDev, mem_monitor, mem_monitor->mem_info.max_chn);
}

static void div_fineness_statist(struct msch_probe *g_memMschProbeDev,
                                 struct mem_mon_prb_class *p_mem_handler, uint32_t msecs)
{
    uint32_t i, fineness_num;

    fineness_num = msecs / 20;

    for (i = 0; i < fineness_num; i++)
    {
        div_fineness_statist_loop(g_memMschProbeDev, p_mem_handler);
    }
    rk_msch_probe_result_correct(g_memMschProbeDev);
}

uint64_t rk_msch_probe_freq_to_bw(struct mem_cfg *mem_info, uint32_t usecs)
{
    uint32_t freq = mem_info->freq;
    uint32_t bitwidth = mem_info->bitwidth;

    return (freq * (1ULL << bitwidth) * usecs);
}

static int mem_result_show(struct msch_probe *g_memMschProbeDev,
                           uint32_t msecs, uint32_t after_print)
{
    struct mem_mon_info *mem_monitor = &g_memMschProbeDev->mem_mon_prb.mem_monitor;
    struct mem_mon_prb_class *p_mem_handler = &g_memMschProbeDev->mem_mon_prb;

    rk_msch_probe_clear_result(g_memMschProbeDev, &g_memMschProbeDev->mem_mon_prb, mem_monitor->mem_info.max_chn);
    if (after_print)
    {
        rk_msch_probe_go_stop(g_memMschProbeDev, p_mem_handler);
        rk_msch_probe_get_probe_total(g_memMschProbeDev, mem_monitor->mem_info.max_chn);
        rk_msch_probe_get_monitor_total(g_memMschProbeDev, mem_monitor, mem_monitor->mem_info.max_chn);
    }
    div_fineness_statist(g_memMschProbeDev, &g_memMschProbeDev->mem_mon_prb, msecs);

    rk_msch_probe_go_start(g_memMschProbeDev, p_mem_handler);
    rk_msch_probe_show_result(g_memMschProbeDev, p_mem_handler);

    return 0;
}

static void msch_probe_init(struct msch_probe *g_memMschProbeDev)
{
    uint32_t after_print = 0;
    uint32_t loop = 1;
    char *masters;
    uint32_t freq, msecs, test_loop;
    struct mem_cfg *mem_info = &g_memMschProbeDev->mem_mon_prb.mem_monitor.mem_info;

    masters = g_memMschProbeDev->masters;
    freq = g_memMschProbeDev->freq;
    msecs = g_memMschProbeDev->msecs;
    test_loop = g_memMschProbeDev->test_loop;

    if (rk_msch_probe_platform_mid_get(masters))
        return;

    rk_msch_probe_get_cfg(g_memMschProbeDev, freq);
    rk_msch_probe_monitor_init(g_memMschProbeDev);
    rk_msch_probe_init(g_memMschProbeDev);

    while (1)
    {

        if (test_loop)
        {
            rt_kprintf("loop %d/%d\n", loop, test_loop);
            loop++;
        }

        rt_kprintf("freq: %uMhz ", mem_info->freq);

        mem_result_show(g_memMschProbeDev, msecs, after_print);

        after_print = 1;
        if ((test_loop) && (loop > test_loop))
        {
            break;
        }
    }
}

static int classify_arguments(int argc, char **argv,
                              char ***com_argv, int *com_argc,
                              char ***platform_argv, int *platform_argc)
{
    int i;

    *com_argv = rt_malloc((argc + 2) * sizeof(char *));
    *platform_argv = rt_malloc((argc + 2) * sizeof(char *));
    if (!*com_argv || !*platform_argv)
        return RT_ERROR;


    (*com_argv)[0] = rt_strdup("rk_msch_probe");
    (*platform_argv)[0] = rt_strdup("rk_msch_probe");
    *com_argc = *platform_argc = 1;

    for (i = 1; i < argc; i++)
    {
        if (argv[i][0] == '-' && argv[i][1] == '-' && argv[i][2] == '\0')
        {
            continue;
        }

        if (argv[i][0] == '-')
        {
            char opt = argv[i][1];
            if (strchr("dfmlth", opt))
            {
                (*com_argv)[(*com_argc)++] = rt_strdup(argv[i]);
                if (i + 1 < argc && argv[i + 1][0] != '-')
                {
                    (*com_argv)[(*com_argc)++] = rt_strdup(argv[++i]);
                }
            }
            else
            {
                (*platform_argv)[(*platform_argc)++] = rt_strdup(argv[i]);
                if (i + 1 < argc && argv[i + 1][0] != '-')
                {
                    (*platform_argv)[(*platform_argc)++] = rt_strdup(argv[++i]);
                }
            }
        }
    }

    (*com_argv)[*com_argc] = NULL;
    (*platform_argv)[*platform_argc] = NULL;

    return RT_EOK;
}

static void rk_msch_probe_entry(void *parameter)
{
    struct arguments *args = (struct arguments *)parameter;
    uint32_t msecs = 1000, freq = 0, log_level = 0, test_loop = 0;
    char *masters = "null";
    int opt, i;
    char **com_argv = NULL, **platform_argv = NULL;
    int com_argc = 0, platform_argc = 0;

    rt_kprintf(RK_MSCH_PROBE_VERSION"\n");

    if (args->argc == 1)
    {
        print_help_info();
        goto out;
    }

    if (classify_arguments(args->argc, args->argv, &com_argv, &com_argc,
                           &platform_argv, &platform_argc) != RT_EOK)
    {
        rt_kprintf("error: Memory allocation failed\n");
        goto out;
    }

    optind = 1;
    opterr = 0;
    while ((opt = getopt(com_argc, com_argv, "d:f:m:l:t:h")) != -1)
    {
        switch (opt)
        {
        case 'd':
            msecs = atoi(optarg);
            break;
        case 'f':
            freq = atoi(optarg);
            break;
        case 'm':
            masters = optarg;
            break;
        case 'l':
            log_level = atoi(optarg);
            if (log_level == 0)
                log_level = strtoul(optarg, NULL, 16);
            break;
        case 't':
            test_loop = atoi(optarg);
            break;
        case 'h':
            print_help_info();
            goto free;
        }
    }

    g_memMschProbeDev.freq = freq;
    g_memMschProbeDev.msecs = msecs;
    g_memMschProbeDev.masters = masters;
    g_memMschProbeDev.log_level = log_level;
    g_memMschProbeDev.test_loop = test_loop;

    if (rk_msch_probe_param_parse(parameter, platform_argv, platform_argc))
        goto free;

    msch_probe_init(&g_memMschProbeDev);

free:
    for (i = 0; i < com_argc; i++)
    {
        rt_free(com_argv[i]);
    }
    for (i = 0; i < platform_argc; i++)
    {
        rt_free(platform_argv[i]);
    }
    rt_free(com_argv);
    rt_free(platform_argv);

out:
    rk_msch_probe_release_source();

    if (g_rk_msch_probe_thread != RT_NULL)
    {
        rt_thread_t thread_to_delete = g_rk_msch_probe_thread;
        g_rk_msch_probe_thread = RT_NULL;
        if (rt_thread_delete(thread_to_delete) != RT_EOK)
        {
            rt_kprintf("[ERROR] Failed to delete thread!\n");
        }
    }
}

static void rk_msch_probe_stop(int argc, char *argv[])
{
    if (g_rk_msch_probe_thread != RT_NULL)
    {
        rt_thread_t thread_to_delete = g_rk_msch_probe_thread;
        g_rk_msch_probe_thread = RT_NULL;
        if (rt_thread_delete(thread_to_delete) != RT_EOK)
        {
            rt_kprintf("[ERROR] Thread deletion failed!\n");
        }
    }
}
#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(rk_msch_probe_stop, Stop rockchip msch probe tool);
#endif

static int rk_msch_probe(int argc, char *argv[])
{
    int i;
    void *parameter;
    struct arguments args;

    args.argc = argc;
    for (i = 0; i < argc && i < 20; i++)
    {
        args.argv[i] = argv[i];
    }

    if (g_rk_msch_probe_thread != RT_NULL)
    {
        rk_msch_probe_stop(0, NULL);
    }

    parameter = (void *)&args;

    g_rk_msch_probe_thread = rt_thread_create("rk_msch_probe_thread",
                             rk_msch_probe_entry, parameter,
                             16 * 1024,
                             1,
                             20);
    rt_thread_startup(g_rk_msch_probe_thread);

    return 0;
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(rk_msch_probe, Start rockchip msch probe tool);
#endif

#endif
