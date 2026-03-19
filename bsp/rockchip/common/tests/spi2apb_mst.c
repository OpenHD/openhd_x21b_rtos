/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    .c
  * @author  Jon Lin
  * @version V1.0
  * @date    2025-07-10
  * @brief   spi2apb master drivesr
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>

#ifdef RT_USING_COMMON_TEST_SPI2APB_MST

#include <stdbool.h>
#include <drivers/spi.h>
#include "hal_base.h"

// #define MST_DEBUG

#ifdef MST_DEBUG
#define mst_dbg(...)     rt_kprintf(__VA_ARGS__)
#else
#define mst_dbg(...)
#endif

#define     SPI_ST_WRITE_ERR                    (1<<0)
#define     SPI_ST_WRITE_OVERFLOW               (1<<1)
#define     SPI_ST_UNFINISHED                   (1<<2)
#define     SPI_ST_TRANS_CONFLICT               (1<<3)

#define     SPI_ST_READ_ERR                     (1<<8)
#define     SPI_ST_READ_UNDERFLOW               (1<<9)
#define     SPI_ST_PRE_READ_ERR                 (1<<10)

struct spi2apb_mst_dev
{
    struct rt_spi_device *spi_device;
};

static struct spi2apb_mst_dev g_spi2apb_mst_dev;

static void spi2apb_mst_show_usage()
{
    rt_kprintf("1. spi2apb_mst write <spi_dev> <addr> <size> <loops> <val>\n");
    rt_kprintf("2. spi2apb_mst read <spi_dev> <addr> <size> <loops>\n");
    rt_kprintf("3. spi2apb_mst write_rand <spi_dev> <addr> <size> <loops>\n");
    rt_kprintf("like:\n");
    rt_kprintf("\tspi2apb_mst write spi2_0 0x100000 0x100 0x1 0x5a\n");
    rt_kprintf("\tspi2apb_mst read spi2_0 0x100000 0x100 0x1\n");
    rt_kprintf("\tspi2apb_mst write_rand spi2_0 0x100000 0x100 0x1\n");
}

static int32_t mst_dbg_hex(char *s, void *buf, uint32_t width, uint32_t len)
{
    uint32_t i, j;
    unsigned char *p8 = (unsigned char *)buf;
    unsigned short *p16 = (unsigned short *)buf;
    uint32_t *p32 = (uint32_t *)buf, next = width == 1 ? 16 : 4;

    j = 0;
    for (i = 0; i < len; i++)
    {
        if (j == 0)
        {
            rt_kprintf("[SPI TEST] %s 0x%p+0x%lx: ", s, buf, i * width);
        }

        if (width == 4)
            rt_kprintf("0x%08lx,", p32[i]);
        else if (width == 2)
            rt_kprintf("0x%04x,", p16[i]);
        else
            rt_kprintf("0x%02x,", p8[i]);

        if (++j >= next)
        {
            j = 0;
            rt_kprintf("\n");
        }
    }
    rt_kprintf("\n");

    return HAL_OK;
}

static int spi2apb_mst_spi_write(struct spi2apb_mst_dev *data, const void *txbuf, size_t n)
{
    struct rt_spi_device *spi_device = data->spi_device;
    int ret = -RT_ERROR;

    /* send data */
    ret = rt_spi_transfer(spi_device, txbuf, RT_NULL, n);
    if (ret != n)
    {
        rt_kprintf("%s ret_length=0x%x != len=0x%x\n", __func__, ret, n);
    }

    return (ret == n) ? RT_EOK : ret;
}

static int spi2apb_mst_spi_write_then_read(struct spi2apb_mst_dev *data, const void *txbuf, size_t tx_n,
        void *rxbuf, size_t rx_n)
{
    struct rt_spi_device *spi_device = data->spi_device;
    int ret = -RT_ERROR;

    ret = rt_spi_send_then_recv(spi_device, txbuf, tx_n, rxbuf, rx_n);

    return ret;
}

static int spi2apb_mst_spi_write_then_write(struct spi2apb_mst_dev *data, const void *txbuf, size_t tx_n,
        void *txbuf2, size_t tx_n2)
{
    struct rt_spi_device *spi_device = data->spi_device;
    int ret = -RT_ERROR;

    ret = rt_spi_send_then_send(spi_device, txbuf, tx_n, txbuf2, tx_n2);

    return ret;
}

/**
  * @brief  Query state abort last transmission.
  * @return uint32_t status.
  */
static uint32_t spi2apb_mst_spi2apb_querystatus(void)
{
    uint8_t cmd[4];
    uint32_t status = 0;

    cmd[0] = 0xff;
    cmd[1] = 0x00;
    cmd[2] = 0x00;
    cmd[3] = 0x00;

    spi2apb_mst_spi_write_then_read(&g_spi2apb_mst_dev, cmd, 4, (uint8_t *)&status, 4);

    return status;
}

/**
  * @brief  Query msg reg2 in spi2apb.
  * @return rt_err_t
  */
static uint32_t spi2apb_mst_spi2apb_querymsg(void)
{
    uint8_t cmd[4];
    uint32_t status = 0;

    cmd[0] = 0xff;
    cmd[1] = 0x01;
    cmd[2] = 0x00;
    cmd[3] = 0x00;

    spi2apb_mst_spi_write_then_read(&g_spi2apb_mst_dev, cmd, 4, (uint8_t *)&status, 4);

    return status;
}

/**
  * @brief  Write msg reg in spi2apb.
  * @param  index: reg index.
  * @param  val: reg value.
  * @param  status: if valid check write success.
  * @return rt_err_t
  */
static rt_err_t spi2apb_mst_spi2apb_writemsg(uint8_t index, uint32_t value, bool status)
{
    uint8_t cmd[8];
    uint32_t val;

    mst_dbg("spi2apb_writemsg reg%d val=0x%x\n", index, value);

    if (index > 2)
        return -RT_EINVAL;

    cmd[0] = 0x11;
    cmd[1] = 0x00;
    cmd[2] = index + 1;
    cmd[3] = 0x00;
    cmd[4] = (value >> 0) & 0xff;
    cmd[5] = (value >> 8) & 0xff;
    cmd[6] = (value >> 16) & 0xff;
    cmd[7] = (value >> 24) & 0xff;

    spi2apb_mst_spi_write(&g_spi2apb_mst_dev, cmd, 8);
    if (!status)
        return 0;

    val = spi2apb_mst_spi2apb_querystatus();
    if (val & (SPI_ST_WRITE_ERR | SPI_ST_WRITE_OVERFLOW | SPI_ST_UNFINISHED | SPI_ST_TRANS_CONFLICT))
    {
        rt_kprintf("writemsg err: 0x%x\n", val);
        return -RT_ERROR;
    }

    return 0;
}

/**
  * @brief  Write data to remote sram by spi2apb interface.
  * @param  addr: pointer to remote sram address.
  * @param  buffer: data buffer.
  * @param  size: data size.
  * @return rt_err_t
  */
static rt_err_t spi2apb_mst_spi2apb_progsram(uint32_t addr, uint8_t *buffer, uint32_t size)
{
    uint8_t cmd[16];
    uint32_t val;

    if (addr & 0x3 || size & 0x3)
    {
        rt_kprintf("%s failed, addr=%x size=%x should 4Bytes aligned!\n", __func__, addr, size);
        return -RT_EINVAL;
    }

    memset(cmd, 0xa5, 16);

    cmd[0] = 0x11;
    cmd[1] = 0x00;
    cmd[2] = 0x00;
    cmd[3] = 0x00;
    cmd[4] = (addr & 0xFF);
    cmd[5] = (addr >> 8) & 0xFF;
    cmd[6] = (addr >> 16) & 0xFF;
    cmd[7] = (addr >> 24) & 0xFF;

    spi2apb_mst_spi_write_then_write(&g_spi2apb_mst_dev, cmd, 8, buffer, size);
    HAL_DelayUs(10);

    val = spi2apb_mst_spi2apb_querystatus();
    if (val & (SPI_ST_WRITE_ERR | SPI_ST_WRITE_OVERFLOW | SPI_ST_UNFINISHED | SPI_ST_TRANS_CONFLICT))
    {
        rt_kprintf("progsram addr=0x%x err=0x%x\n", addr, val);
        return -RT_ERROR;
    }

    return 0;
}

/**
  * @brief  Read data from remote sram by spi2apb interface.
  * @param  addr: pointer to remote sram address.
  * @param  buffer: data buffer.
  * @param  size: data size.
  * @param  trigger: if valid write spi2apb reg1 to trigger a interrupt.
  * @return rt_err_t
  */
static rt_err_t spi2apb_mst_spi2apb_readsram(uint32_t addr, uint8_t *buffer, uint32_t size)
{
    uint8_t cmd[16];
    uint32_t val, *cmd32;

    if (addr & 0x3 || size & 0x3)
    {
        rt_kprintf("%s failed, addr=%x size=%x should 4Bytes aligned!\n", __func__, addr, size);
        return -RT_EINVAL;
    }

    cmd32 = (uint32_t *)&cmd;

    *cmd32 = (size << 14 & 0xffff0000);
    cmd[0] = 0x77;

    cmd[4] = (addr & 0xFF);
    cmd[5] = (addr >> 8) & 0xFF;
    cmd[6] = (addr >> 16) & 0xFF;
    cmd[7] = (addr >> 24) & 0xFF;

    /*dummy*/
    cmd[8] = 0x00;
    cmd[9] = 0x00;
    cmd[10] = 0x00;
    cmd[11] = 0x00;

    /*read begin*/
    cmd[12] = 0xAA;
    cmd[13] = 0x00;
    cmd[14] = 0x00;
    cmd[15] = 0x00;

    spi2apb_mst_spi_write_then_read(&g_spi2apb_mst_dev, cmd, 16, buffer, size);
    HAL_DelayUs(10);

    val = spi2apb_mst_spi2apb_querystatus();
    if (val & (SPI_ST_READ_ERR | SPI_ST_READ_UNDERFLOW | SPI_ST_PRE_READ_ERR))
    {
        rt_kprintf("readsram addr=0x%x size=%x err=0x%x\n", addr, size, val);
        return -RT_ERROR;
    }

    return 0;
}


rt_err_t spi2apb_mst_init(struct rt_spi_device *spi_device)
{
    struct rt_spi_configuration cfg;

    cfg.data_width = 8;
    cfg.mode = RT_SPI_MASTER | RT_SPI_MODE_0 | RT_SPI_LSB;
    cfg.max_hz = 25000000;
    rt_spi_configure(spi_device, &cfg);

    rt_kprintf("spi master, mode0, lsb, %dHz speed, data_width=8\n", cfg.max_hz);

    return 0;
}

void spi2apb_mst(int argc, char **argv)
{
    struct spi2apb_mst_dev *data = &g_spi2apb_mst_dev;
    char *cmd, *txbuf = NULL, *rxbuf = NULL;

    if (argc < 3)
        goto out;

    if (data->spi_device == RT_NULL)
    {
        data->spi_device = (struct rt_spi_device *)rt_device_find(argv[2]);
        if (data->spi_device ==  RT_NULL)
        {
            rt_kprintf("Did not find device: %s....\n", argv[2]);
            return;
        }
        spi2apb_mst_init(data->spi_device);
    }

    cmd = argv[1];
    if (!rt_strcmp(cmd, "spi2apb_writemsg"))
    {
        uint8_t index;
        uint32_t val;
        int32_t ret;

        if (argc != 5)
            goto out;

        index = atoi(argv[3]) & 0xff;
        val = atoi(argv[4]);
        ret = spi2apb_mst_spi2apb_writemsg(index, val, 0);
        if (ret)
        {
            rt_kprintf("spi2apb_writemsg failed, ret=%d\n", ret);
        }
    }
    else if (!rt_strcmp(cmd, "spi2apb_querymsg"))
    {
        uint32_t val;

        val = spi2apb_mst_spi2apb_querymsg();
        rt_kprintf("spi2apb_querymsg val=0x%x\n", val);
    }
    else if (!rt_strcmp(cmd, "spi2apb_querystatus"))
    {
        uint32_t val;

        val = spi2apb_mst_spi2apb_querystatus();
        rt_kprintf("spi2apb_querystatus val=0x%x\n", val);
    }
    else if (!rt_strcmp(cmd, "write"))
    {
        uint32_t addr, val, loops;
        uint32_t i, size;
        int32_t ret;

        if (argc != 7)
            goto out;

        addr = strtol(argv[3], NULL, 16);
        size = strtol(argv[4], NULL, 16);
        loops = strtol(argv[5], NULL, 16);
        val = strtol(argv[6], NULL, 16);
        txbuf = (char *)rt_malloc_align(size, CACHE_LINE_SIZE);
        if (!txbuf)
        {
            rt_kprintf("spi2apb_progsram alloc buf size %d fail\n", size);
            return;
        }

        for (i = 0; i < size; i++)
            txbuf[i] = val & 0xff;

        while (loops--)
        {
            ret = spi2apb_mst_spi2apb_progsram(addr, (uint8_t *)txbuf, size);
            if (ret)
            {
                rt_kprintf("spi2apb_progsram failed, ret=%d\n", ret);
            }
        }
        rt_free_align(txbuf);
    }
    else if (!rt_strcmp(cmd, "write_rand"))
    {
        uint32_t addr, loops;
        uint32_t i, size;
        int32_t ret;

        if (argc != 6)
            goto out;

        addr = strtol(argv[3], NULL, 16);
        size = strtol(argv[4], NULL, 16);
        loops = strtol(argv[5], NULL, 16);
        txbuf = (char *)rt_malloc_align(size, CACHE_LINE_SIZE);
        if (!txbuf)
        {
            rt_kprintf("spi2apb_progsram alloc buf size %d fail\n", size);
            return;
        }

        while (loops--)
        {
            for (i = 0; i < size; i++)
                txbuf[i] = rand() & 0xFF;
            ret = spi2apb_mst_spi2apb_progsram(addr, (uint8_t *)txbuf, size);
            if (ret)
            {
                rt_kprintf("spi2apb_progsram failed, ret=%d\n", ret);
            }
        }
        rt_free_align(txbuf);
    }
    else if (!rt_strcmp(cmd, "read"))
    {
        uint32_t addr, loops;
        uint32_t size;
        int32_t ret;

        if (argc != 6)
            goto out;

        addr = strtol(argv[3], NULL, 16);
        size = strtol(argv[4], NULL, 16);
        loops = strtol(argv[5], NULL, 16);
        rxbuf = (char *)rt_malloc_align(size, CACHE_LINE_SIZE);
        if (!rxbuf)
        {
            rt_kprintf("spi2apb_readsram alloc buf size %d fail\n", size);
            return;
        }

        rt_memset(rxbuf, 0, size);

        while (loops--)
        {
            ret = spi2apb_mst_spi2apb_readsram(addr, (uint8_t *)rxbuf, size);
            if (ret)
            {
                rt_kprintf("spi2apb_readsram failed, ret=%d\n", ret);
            }
        }
        mst_dbg_hex("spi2apb_readsram rx", rxbuf, 4, size > 0x20 ? 0x20 : size / 4);

        rt_free_align(rxbuf);
    }
    else
    {
        goto out;
    }

    return;
out:
    spi2apb_mst_show_usage();
    return;
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(spi2apb_mst, spi2apb master test cmd);
#endif

#endif
