/*
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-08     Jason Zhu    first implementation
 */

#ifndef __BOARD_BASE_H__
#define __BOARD_BASE_H__
#include <rtconfig.h>

#ifndef SMODE_RTOS
void arch_cpu_init(void);
#endif
void rt_hw_idle_hook_init(void);
void rt_hw_board_init(void);
void rt_memory_heap_init(void);
void spinlock_init(void);

#endif
