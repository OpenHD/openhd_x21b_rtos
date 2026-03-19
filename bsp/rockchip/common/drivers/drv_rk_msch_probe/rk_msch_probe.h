/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  ******************************************************************************
  * @file    rk_msch_probe.h
  * @author  Zhihuan He
  * @version V0.1
  * @date    2025-07-15
  * @brief   rockchip msch probe driver
  ******************************************************************************
  */

#ifndef _RK_MSCH_PROBE_H
#define _RK_MSCH_PROBE_H

#include "hal_base.h"
#include "hal_bsp.h"

#ifdef RT_USING_RK_MSCH_PROBE

enum
{
    DDR4 = 0,
    DDR = 1,
    DDR2 = 2,
    DDR3 = 3,
    LPDDR2_S2 = 4,
    LPDDR2_S4 = 5,
    LPDDR3 = 6,
    LPDDR4 = 7,
    LPDDR4X = 8,
    LPDDR5 = 9,
    DDR5 = 10,
    UNUSED = 0xFF
};

struct mem_cfg
{
    uint32_t freq; /* dram freq, MHz */
    uint32_t dram_type;
    uint32_t bl;
    uint32_t bitwidth; /* 0: 8bit, 1: 16bit, 2: 32bit, 6: 512bit */
    uint32_t max_chn;
    uint32_t rank_num;
    uint32_t lp5_bank_mode; /* 0: BG mode, 1: 16 Bank mode, 2: 8 bank mode */
    uint32_t lp5_ckr; /* 0: clk:dqs = 1:2, 1: clk:dqs = 1:4 */
};

struct plat_probe
{
    char *l_name;
    char *u_name;
    uint32_t mid;
    uint32_t port_id;
    uint32_t probe_id;

};

struct probe_result
{
    char *name;
    char *mid_name;
    uint32_t mid;
    float mb_s; /* master bw(MB/s) */
    float bw_pro; /* bw prorated(%) */
    float util; /* utilization(%) */
};

struct mst_rlt
{
    char *master;
    uint64_t master_byte;
};

struct mem_mon_info
{
    uint32_t version; /* 0 means disable mem monitor */
    uint32_t mon_enable; /* enable: write mon_enable to mon_ctrl_offset */
    uint32_t mon_disable; /* disable: write mon_disable to mon_ctrl_offset */
    uint32_t mon_ctrl_offset;
    uint32_t mode; /* 0: software, 1: hardware */
    uint32_t done_interrup_sup;
    uint32_t sample_time; /* us */
    uint32_t split;
    uint32_t test_cs_bank; /* [31:16]: cs, [15:0]: bank. for per bank monitor */
    struct mem_cfg mem_info;
};

struct mem_mon_prb_class
{
    uint32_t dfi_freq_div;/* for get dfi freq = mem_freq / dfi_freq_div */
    uint32_t mem_freq_mul;/* for get mem freq */
    uint32_t pctl_version;/* if 1, get mem freq from TOGCNT1U */
    uint32_t os_reg2_offset;
    uint32_t mon_clk_en_offset;/* cru base + affset */
    uint32_t mon_clk_en_value; /* en monitor clk value */
    struct mem_mon_info mem_monitor;
};

struct arguments
{
    int argc;
    char *argv[20];
};

struct param_entry
{
    char opt;
    int (*parser)(const char *optarg);
};

struct msch_probe
{
    struct mem_mon_prb_class mem_mon_prb;
    uint32_t log_level;
    char *masters;
    uint32_t freq;
    uint32_t msecs;
    uint32_t test_loop;
};

extern struct msch_probe g_memMschProbeDev;

void rk_msch_probe_clear_result(struct msch_probe *g_memMschProbeDev,
                                struct mem_mon_prb_class *p_mem_handler,
                                uint32_t chn);
uint64_t rk_msch_probe_freq_to_bw(struct mem_cfg *mem_info, uint32_t usecs);
int rk_msch_probe_get_cfg(struct msch_probe *g_memMschProbeDev,
                          uint32_t freq);
void rk_msch_probe_get_monitor_total(struct msch_probe *g_memMschProbeDev,
                                     struct mem_mon_info *p_mon_handler, uint32_t chn);
void rk_msch_probe_get_probe_total(struct msch_probe *g_memMschProbeDev,
                                   uint32_t chn);
void rk_msch_probe_go_start(struct msch_probe *g_memMschProbeDev,
                            struct mem_mon_prb_class *p_mem_handler);
void rk_msch_probe_go_stop(struct msch_probe *g_memMschProbeDev,
                           struct mem_mon_prb_class *p_mem_handler);
int rk_msch_probe_init(struct msch_probe *g_memMschProbeDev);
int rk_msch_probe_monitor_init(struct msch_probe *g_memMschProbeDev);
int rk_msch_probe_param_parse(void *parameter, char **platform_argv, int platform_argc);
void rk_msch_probe_platform_help_info(void);
int rk_msch_probe_platform_mid_get(char *masters);
int rk_msch_probe_release_source(void);
void rk_msch_probe_result_correct(struct msch_probe *g_Dev);
int rk_msch_probe_show_result(struct msch_probe *g_memMschProbeDev,
                              struct mem_mon_prb_class *p_mem_handler);

#endif

#endif
