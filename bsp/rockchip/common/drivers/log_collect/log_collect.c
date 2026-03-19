/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-04-24     tom.song     the first version
 */

#include "log_collect.h"

static char log_buf[SECTOR_SIZE];
static rt_device_t flash = RT_NULL;

static volatile uint8_t *const sram_flash = (volatile uint8_t *)LOG_MEM_BASE;

static rt_size_t ramdisk_write(rt_off_t offset,
                               const void *buffer,
                               rt_size_t size)
{
    if (offset + size > RAMDISK_SIZE)
    {
        rt_kprintf("read out of range!\n");
        return 0;
    }
    rt_memcpy((void *)&sram_flash[offset], buffer, size);
#ifndef HAL_AP_CORE
    HAL_DCACHE_CleanByRange(LOG_MEM_BASE, LOG_LEN);
    MEM_BARRIER();
#endif
    return size;
}

static int write_log_to_ram(const char *str, int flush)
{
    static int log_buf_offset = 0, ram_pos = 0, ram_size = 0;
    rt_size_t length, len, writes, secs;
    rt_err_t ret;
    int cnt, i;
    console_hook hook;

    hook = rt_console_set_output_hook(NULL);

    length = rt_strlen(str);

    rt_memset(log_buf, 0, SECTOR_SIZE);
    if (length <= sizeof(log_buf))
    {
        rt_memcpy(log_buf, str, length);
        if ((ram_pos + length) > LOG_LEN)
        {
            goto exit;
        }
        writes = ramdisk_write(ram_pos, log_buf, length);
        ram_pos += writes;
    }
    else
    {
        cnt = length / sizeof(log_buf);
        len = length % sizeof(log_buf);
        for (i = 0; i < cnt; i++)
        {
            rt_memcpy(log_buf, &str[i * SECTOR_SIZE], SECTOR_SIZE);
            if ((ram_pos + SECTOR_SIZE) > LOG_LEN)
            {
                goto exit;
            }
            writes = ramdisk_write(ram_pos, log_buf, SECTOR_SIZE);
            ram_pos += writes;
        }
        rt_memcpy(log_buf, &str[i * SECTOR_SIZE], len);
        if ((ram_pos + SECTOR_SIZE) > LOG_LEN)
        {
            goto exit;
        }
        writes = ramdisk_write(ram_pos, log_buf, SECTOR_SIZE);
        ram_pos += writes;
    }

exit:
    rt_console_set_output_hook(hook);
    return 0;
}


int ram_log_init(void)
{
    rt_console_set_output_hook(write_log_to_ram);
    return 0;
}
INIT_DEVICE_EXPORT(ram_log_init);
