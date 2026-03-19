/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-08-23     Liubo        new for RT-Thread RTOS
  * 2025-06-17     Liubo        Add Linux support
**/

#ifndef __OS_CONFIG_H__
#define __OS_CONFIG_H__

#ifdef RK_BT_IN_LINUX

// Linux adapt
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <sched.h>
#include <signal.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/types.h>

struct k_thread
{
    pthread_t id;
};


#define k_tid_t                         struct k_thread*

#define os_sem                          sem_t
#define os_mutex                        pthread_mutex_t

struct bt_device
{
    int32_t fd;
};

typedef unsigned int                    k_ticks_t;
typedef struct { k_ticks_t ticks; }     k_timeout_t;

#define K_MSEC(ms)                      ((k_timeout_t){ .ticks = (ms) })
#define K_SECONDS(s)                    K_MSEC((s)*1000)
#define K_NO_WAIT                       K_MSEC(0)
#define K_FOREVER                       K_MSEC(0xFFFFFFFF)
#define Z_FOREVER                       K_FOREVER

extern unsigned long linux_hw_interrupt_disable(void);
extern void linux_hw_interrupt_enable(unsigned long flags);

#define irq_lock                        linux_hw_interrupt_disable
#define irq_unlock                      linux_hw_interrupt_enable

#define os_out                          printf
#define os_int_disable                  linux_hw_interrupt_disable
#define os_int_enable                   linux_hw_interrupt_enable

#define os_malloc                       malloc
#define os_free                         free

extern uint32_t linux_get_tick();

#define os_get_tick                     linux_get_tick

#define OS_TICK_PER_SECOND              1000

#define MBEDTLS_SEED                    (unsigned int)time(NULL)

#define CONFIG_HW_INTERRUPT_INIT_PRIORITY               210
#define CONFIG_CRITICAL_INIT_PRIORITY                   220
#define CONFIG_SEM_INIT_PRIORITY                        230
#define CONFIG_MUTEX_INIT_PRIORITY                      240
#define CONFIG_TC_EVENT_INIT_PRIORITY                   250
#define CONFIG_THREAD_INIT_PRIORITY                     260
#define CONFIG_WORK_INIT_PRIORITY                       270
#define CONFIG_BT_LONG_WQ_INIT_PRIO                     280
#define CONFIG_BT_CONN_TX_NOTIFY_WQ_INIT_PRIORITY       290
#define CONFIG_APPLICATION_INIT_PRIORITY                300

#define SYS_INIT(fn, level, prio)                       \
        __attribute__((constructor(prio)))              \
        static void _sys_init_##fn(void)                \
        {                                               \
            fn();                                       \
        }


#define MSH_CMD_EXPORT(a, b)

#include <porting/linux/kernel/k_sem.h>
#include <porting/linux/kernel/k_work.h>
#include <porting/linux/kernel/k_poll.h>
#include <porting/linux/kernel/k_thread.h>
#include <porting/linux/kernel/k_queue.h>
#include <porting/linux/kernel/k_time.h>
#include <porting/linux/kernel/k_mem.h>

#else

// RT-Thread adapt
#include "rtdef.h"
#include "rthw.h"
#include "rtthread.h"
#include "rtdbg.h"

#define k_timeout_t                     rt_int32_t
#define k_thread                        rt_thread
#define k_tid_t                         struct rt_thread*
#define k_timer                         rt_timer

#define os_sem                          rt_semaphore
#define os_mutex                        rt_mutex

#define bt_device                       rt_device

#define K_NO_WAIT                       RT_WAITING_NO
#define K_FOREVER                       RT_WAITING_FOREVER
#define Z_FOREVER                       RT_WAITING_FOREVER

#define irq_lock                        rt_hw_interrupt_disable
#define irq_unlock                      rt_hw_interrupt_enable

#define os_out                          rt_kprintf
#define os_int_disable                  rt_hw_interrupt_disable
#define os_int_enable                   rt_hw_interrupt_enable

#define os_malloc                       rt_malloc
#define os_free                         rt_free

#define os_thread_suspend               rt_thread_suspend
#define os_thread_resume                rt_thread_resume
#define os_schedule                     rt_schedule

#define os_get_tick                     rt_tick_get
#define k_delay                         rt_thread_delay
#define OS_TICK_PER_SECOND              RT_TICK_PER_SECOND

#define MBEDTLS_SEED                    (unsigned int)HAL_GetSysTimerCount()

#define SYS_INIT(init_fn, level, prio)  INIT_COMPONENT_EXPORT(init_fn)

#include <porting/rtt/kernel/k_sem.h>
#include <porting/rtt/kernel/k_work.h>
#include <porting/rtt/kernel/k_poll.h>
#include <porting/rtt/kernel/k_thread.h>
#include <porting/rtt/kernel/k_queue.h>
#include <porting/rtt/kernel/k_time.h>
#include <porting/rtt/kernel/k_mem.h>

#endif

#endif

