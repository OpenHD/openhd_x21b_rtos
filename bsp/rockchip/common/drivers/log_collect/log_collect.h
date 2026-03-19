/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-12-5      SummerGift   first version
 */

#ifndef _LOG_COLLECT_H_
#define _LOG_COLLECT_H_

#include <rtthread.h>
#include <board.h>
#include <rtdevice.h>
#include <hal_base.h>

extern uint32_t __log_share_mem_start__[];
extern uint32_t __log_share_mem_end__[];

#define LOG_MEM_BASE ((uint32_t)&__log_share_mem_start__)
#define LOG_MEM_END  ((uint32_t)&__log_share_mem_end__)
#define LOG_LEN      (LOG_MEM_END - LOG_MEM_BASE)

#define FS_PARTITION_NAME   "mcu_log"

#define RAMDISK_SIZE        LOG_LEN
#define SECTOR_SIZE         512

#define MEM_BARRIER() __asm__ volatile("dsb" : : : "memory")

#endif
