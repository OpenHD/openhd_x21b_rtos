/**
  * Copyright (c) 2024 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    main.c
  * @version V0.1
  * @brief   application entry
  *
  * Change Logs:
  * Date           Author          Notes
  * 2024-11-08     Jason.Zhu       first implementation
  *
  ******************************************************************************
  */
#include <rtthread.h>
#include "hal_base.h"
#include "drv_flash_partition.h"

extern void rk_ota_set_boot_success(void);
extern uint32_t firmware_version;

#ifdef RT_USING_COREMARK
extern void coremark_main(void);
#endif
#ifdef RT_USING_LINPACK
extern void linpack_main(void);
#endif

static uint32_t loop = 0;

void stress_entry(void *param)
{
    rt_kprintf("CPU stress test %s\n", loop ? "start" : "stop");
    while (loop)
    {
#ifdef RT_USING_COREMARK
        coremark_main();
#endif
#ifdef RT_USING_LINPACK
        linpack_main();
#endif
    }
}

void cpu_stress(int argc, char **argv)
{
    rt_thread_t thread;

    if (!strcmp(argv[1], "start"))
    {
        loop = 1;
    }
    else if (!strcmp(argv[1], "stop"))
    {
        loop = 0;
        return;
    }
    else
    {
        rt_kprintf("Usage: cpu_stress start|stop\n");
        return;
    }

    thread = rt_thread_create("cpu",
                              stress_entry,
                              RT_NULL,
                              2048,
                              21, 20);
    if (thread != RT_NULL)
        rt_thread_startup(thread);
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(cpu_stress, cpu stress test);
#endif

#define CACHE_TEST_SIZE  (8 * 1024) // 8K

void mem_read(int size, int src)
{
    __asm volatile(
        " addi sp, sp, -8 * 4   \n"
        " sw t0, 0 * 4(sp)      \n"
        " sw t1, 1 * 4(sp)      \n"
        " sw t2, 2 * 4(sp)      \n"
        " sw a2, 3 * 4(sp)      \n"
        " sw a3, 4 * 4(sp)      \n"
        " sw a4, 5 * 4(sp)      \n"
        " sw a5, 6 * 4(sp)      \n"
        " add t0, zero, 0x0     \n"
        " add t2, zero, %[size] \n"
        " add t1, zero, %[addr] \n"
        " 1:                    \n"
        " lw a2, 0(t1)          \n"
        " lw a3, 4(t1)          \n"
        " lw a4, 8(t1)          \n"
        " lw a5, 0xc(t1)        \n"
        " add t0, t0, 0x10      \n"
        " add t1, t1, 0x10      \n"
        " bltu t0, t2, 1b       \n"
        " lw t0, 0 * 4(sp)      \n"
        " lw t1, 1 * 4(sp)      \n"
        " lw t2, 2 * 4(sp)      \n"
        " lw a2, 3 * 4(sp)      \n"
        " lw a3, 4 * 4(sp)      \n"
        " lw a4, 5 * 4(sp)      \n"
        " lw a5, 6 * 4(sp)      \n"
        " addi sp, sp, 8 * 4    \n"
        :
        : [addr] "r"(src), [size] "r"(size)
        : "cc", "memory"
    );
}

void mem_write(int size, int src)
{
    __asm volatile(
        " addi sp, sp, -8 * 4   \n"
        " sw t0, 0 * 4(sp)      \n"
        " sw t1, 1 * 4(sp)      \n"
        " sw a2, 2 * 4(sp)      \n"
        " add t0, zero, 0x0     \n"
        " add t1, zero, %[addr] \n"
        " 1:                    \n"
        " sw a2, 0(t1)          \n"
        " sw a2, 4(t1)          \n"
        " sw a2, 8(t1)          \n"
        " sw a2, 0xc(t1)        \n"
        " add t0, t0, 0x10      \n"
        " add t1, t1, 0x10      \n"
        " bltu t0, %[size], 1b  \n"
        " lw t0, 0 * 4(sp)      \n"
        " lw t1, 1 * 4(sp)      \n"
        " lw a2, 2 * 4(sp)      \n"
        " addi sp, sp, 8 * 4    \n"
        :
        : [addr] "r"(src), [size] "r"(size)
        : "cc", "memory"
    );
}

void mem_copy(int size, int src, int dst)
{
    __asm volatile(
        " addi sp, sp, -8 * 4   \n"
        " sw t0, 0 * 4(sp)      \n"
        " sw t1, 1 * 4(sp)      \n"
        " sw t3, 2 * 4(sp)      \n"
        " sw t2, 3 * 4(sp)      \n"
        " sw a2, 4 * 4(sp)      \n"
        " sw a3, 5 * 4(sp)      \n"
        " sw a4, 6 * 4(sp)      \n"
        " sw a5, 7 * 4(sp)      \n"
        " add t0, zero, 0x0     \n"
        " add t1, zero, %[src]  \n"
        " add t3, zero, %[dst]  \n"
        " add t2, zero, %[size] \n"
        " 1:                    \n"
        " lw a2, 0(t1)          \n"
        " sw a2, 0(t3)          \n"
        " lw a3, 4(t1)          \n"
        " sw a3, 4(t3)          \n"
        " lw a4, 8(t1)          \n"
        " sw a4, 8(t3)          \n"
        " lw a5, 0xc(t1)        \n"
        " sw a5, 0xc(t3)        \n"
        " add t1, t1, 0x10      \n"
        " add t3, t3, 0x10      \n"
        " add t0, t0, 0x10      \n"
        " bltu t0, t2, 1b       \n"
        " lw t0, 0 * 4(sp)      \n"
        " lw t1, 1 * 4(sp)      \n"
        " lw t3, 2 * 4(sp)      \n"
        " lw t2, 3 * 4(sp)      \n"
        " lw a2, 4 * 4(sp)      \n"
        " lw a3, 5 * 4(sp)      \n"
        " lw a4, 6 * 4(sp)      \n"
        " lw a5, 7 * 4(sp)      \n"
        " addi sp, sp, 8 * 4    \n"
        :
        : [src] "r"(src), [size] "r"(size), [dst] "r"(dst)
        : "cc", "memory"
    );
}

rt_tick_t gettime(void)
{
    return rt_tick_get();
}

void cache_test(int argc, char **argv)
{
    int i;
    int *data_src;
    int *data_dst;
    rt_tick_t t, t_before, t_after;

    data_src = rt_malloc_align(CACHE_TEST_SIZE, NUCLEI_CACHELINE);
    if (!data_src)
    {
        rt_kprintf("Memory allocation failed\n");
        return;
    }

    data_dst = rt_malloc_align(CACHE_TEST_SIZE, NUCLEI_CACHELINE);
    if (!data_dst)
    {
        rt_free_align(data_src);
        rt_kprintf("Memory allocation failed\n");
        return;
    }

    t_before = gettime();
    for (i = 0; i < 1048576; i++)
    {
        mem_read(CACHE_TEST_SIZE, (int)data_src);
    }
    t_after = gettime();
    t = t_after - t_before;
    rt_kprintf("Memory read speed: %dMB/s\n", CACHE_TEST_SIZE * 1000 / t);

    t_before = gettime();
    for (i = 0; i < 1048576; i++)
    {
        mem_write(CACHE_TEST_SIZE, (int)data_src);
    }
    t_after = gettime();
    t = t_after - t_before;
    rt_kprintf("Memory write speed: %dMB/s\n", CACHE_TEST_SIZE * 1000 / t);

    t_before = gettime();
    for (i = 0; i < 1048576; i++)
    {
        mem_copy(CACHE_TEST_SIZE, (int)data_src, (int)data_dst);
    }
    t_after = gettime();
    t = t_after - t_before;
    rt_kprintf("Memory copy speed: %dMB/s\n", CACHE_TEST_SIZE * 1000 / t);

    rt_free_align(data_src);
    rt_free_align(data_dst);
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(cache_test, cache test);
#endif

int main(void)
{
    int fw_ver = 0;

    rt_kprintf("Hello, RK2116 MCU!\n");

#ifdef RT_USING_SNOR
    fw_ver = get_rk_partition_fw_ver();
#ifdef RT_USING_FWANALYSIS
    if (!fw_ver)
        fw_ver = firmware_version;
#endif
#elif defined(RT_USING_FWANALYSIS)
    fw_ver = firmware_version;
#endif
    rt_kprintf("FIRMWARE_VER: %d.%d.%d\n", (uint8_t)(fw_ver >> 24),
               (uint8_t)(fw_ver >> 16), (uint16_t)(fw_ver));

#ifdef RT_USING_NEW_OTA
    rk_ota_set_boot_success();
#endif

    return 0;
}
