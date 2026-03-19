/**
  * Copyright (c) 2023 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    i2c_cmd.c
  * @author  Jair Wu
  * @version V0.1
  * @date    3-April-2023
  * @brief   i2c cmds
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef RT_USING_I2C

enum parse_state {
    PARSE_GET_DESC,
    PARSE_GET_DATA
};

#define PRINT_STDERR    (1 << 0)
#define PRINT_READ_BUF  (1 << 1)
#define PRINT_WRITE_BUF (1 << 2)
#define PRINT_HEADER    (1 << 3)

static void list_i2c_bus(void)
{
    int start = 0, stop = 5;
    char name[8];

    for (int i = start; i <= stop; i++)
    {
        rt_snprintf(name, sizeof(name), "i2c%d", i);
        if (rt_device_find(name))
            rt_kprintf("%s\n", name);
    }
}

static struct rt_i2c_bus_device *get_i2c_bus(int no)
{
    char name[8];
    rt_snprintf(name, sizeof(name), "i2c%d", no);

    return rt_i2c_bus_device_find(name);
}

static int i2c_touch(struct rt_i2c_bus_device *i2c_bus, rt_uint16_t addr)
{
    struct rt_i2c_msg msgs[1];
    rt_uint8_t cmd_buf[1] = {0x0,};
    int ret;

    msgs[0].addr  = addr;
    msgs[0].flags = RT_I2C_WR;
    msgs[0].buf   = cmd_buf;
    msgs[0].len   = sizeof(cmd_buf);

    ret = rt_i2c_transfer(i2c_bus, msgs, 1);
    if (ret == 1)
        return RT_EOK;
    else
        return -RT_ERROR;
}

static int i2c_read(struct rt_i2c_bus_device *i2c_bus, rt_uint16_t addr,
                    void *cmd_buf, size_t cmd_len,
                    void *data_buf, size_t data_len)
{
    struct rt_i2c_msg msgs[2];
    int ret;

    msgs[0].addr  = addr;
    msgs[0].flags = RT_I2C_WR;
    msgs[0].buf   = cmd_buf;
    msgs[0].len   = cmd_len;

    msgs[1].addr  = addr;
    msgs[1].flags = RT_I2C_RD;
    msgs[1].buf   = data_buf;
    msgs[1].len   = data_len;

    ret = rt_i2c_transfer(i2c_bus, msgs, 2);
    if (ret != 2)
    {
        rt_kprintf("%s: 0x%x 0x%x failed: (%d)\n", __func__, addr,
                   *(rt_uint8_t *)cmd_buf, ret);

        return -RT_ERROR;
    }

    return RT_EOK;
}

static int i2c_write(struct rt_i2c_bus_device *i2c_bus, rt_uint16_t addr,
                     void *data_buf, size_t data_len)
{
    struct rt_i2c_msg msgs[1];
    int ret;

    msgs[0].addr  = addr;
    msgs[0].flags = RT_I2C_WR;
    msgs[0].buf   = data_buf;
    msgs[0].len   = data_len;

    ret = rt_i2c_transfer(i2c_bus, msgs, 1);
    if (ret != 1)
    {
        rt_kprintf("%s: 0x%x 0x%x failed: (%d)\n", __func__, addr,
                   *(rt_uint8_t *)data_buf, ret);

        return -RT_ERROR;
    }

    return RT_EOK;
}

static void scan_i2c_bus(struct rt_i2c_bus_device *i2c_bus)
{
    rt_kprintf("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\n");
    for (int i = 0; i < 128; i += 16)
    {
        rt_kprintf("%02x:", i);
        for (int j = 0; j < 16; j++)
        {
            if (RT_EOK == i2c_touch(i2c_bus, i + j))
                rt_kprintf(" %02x", i + j);
            else
                rt_kprintf(" --");
        }
        rt_kprintf("\n");
    }
}

static void i2cget_usage(void)
{
    rt_kprintf("i2cget I2CBUS ADDRESS <REG0>\n");
}

static void i2cget(int argc, char *argv[])
{
    struct rt_i2c_bus_device *i2c_bus;
    rt_uint8_t cmd_buf[1];
    rt_uint8_t buf[1];

    if (argc < 4)
    {
        i2cget_usage();
        return;
    }

    i2c_bus = get_i2c_bus(atoi(argv[1]));

    if (!i2c_bus)
    {
        rt_kprintf("Cannot get i2c-bus\n");
        return;
    }

    cmd_buf[0] = strtol(argv[3], NULL, 0);
    i2c_read(i2c_bus, strtol(argv[2], NULL, 0),
             cmd_buf, 1, buf, 1);
    rt_kprintf("%02x:%02x\n", cmd_buf[0], buf[0]);
}

static void i2cset_usage(void)
{
    rt_kprintf("i2cset I2CBUS ADDRESS <REG0> <DATA0> ...\n");
}

static void i2cset(int argc, char *argv[])
{
    struct rt_i2c_bus_device *i2c_bus;
    rt_uint8_t cmd_buf[1];
    rt_uint8_t buf[256];

    if (argc < 5)
    {
        i2cset_usage();
        return;
    }

    i2c_bus = get_i2c_bus(atoi(argv[1]));

    if (!i2c_bus)
    {
        rt_kprintf("Cannot get i2c-bus\n");
        return;
    }

    for (int i = 3; i < argc; i++)
        buf[i - 3] = strtol(argv[i], NULL, 0) & 0xff;

    i2c_write(i2c_bus, strtol(argv[2], NULL, 0),
              buf, argc - 3);
    cmd_buf[0] = buf[0];
    i2c_read(i2c_bus, strtol(argv[2], NULL, 0),
             cmd_buf, 1, buf, 1);
    rt_kprintf("%02x:%02x\n", cmd_buf[0], buf[0]);
}

static void i2cdump_usage(void)
{
    rt_kprintf("i2cdump I2CBUS ADDRESS\n");
}

static void i2cdump(int argc, char *argv[])
{
    struct rt_i2c_bus_device *i2c_bus;
    rt_uint8_t cmd_buf[2];
    rt_uint8_t buf[256];

    if (argc < 3)
    {
        i2cdump_usage();
        return;
    }

    i2c_bus = get_i2c_bus(atoi(argv[1]));

    if (!i2c_bus)
    {
        rt_kprintf("Cannot get i2c-bus\n");
        return;
    }

    rt_kprintf("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f"
               "  0123456789abcdef\n");
    for (int i = 0; i < sizeof(buf); i += 16)
    {
        rt_kprintf("%02x:", i);
        for (int j = 0; j < 16; j++)
        {
            cmd_buf[0] = i + j;
            if (RT_EOK == i2c_read(i2c_bus, strtol(argv[2], NULL, 0),
                                   cmd_buf, 1,
                                   &buf[i + j], 1))
            {
                rt_kprintf(" %02x", buf[i + j]);
            }
            else
            {
                buf[i + j] = 0xff;
                rt_kprintf(" er");
            }
        }
        rt_kprintf("  ");
        for (int j = 0; j < 16; j++)
        {
            if ((buf[i + j] >= 32) && (buf[i + j] <= 126))
                rt_kprintf("%c", buf[i + j]);
            else
                rt_kprintf(".");
        }
        rt_kprintf("\n");
    }
}

static void i2cdetect_usage(void)
{
    rt_kprintf("i2cdetect -l\n");
    rt_kprintf("i2cdetect I2CBUS\n");
}

static void i2cdetect(int argc, char *argv[])
{
    struct rt_i2c_bus_device *i2c_bus;
    int flags = 1, list = 0;

    if (argc == 1)
    {
        i2cdetect_usage();
        return;
    }

    while ((argc > flags) && (argv[flags][0] == '-'))
    {
        switch (argv[flags][1])
        {
        case 'l':
            list = RT_TRUE;
            break;
        default:
            rt_kprintf("Unsupported option %s\n", argv[flags]);
            i2cdetect_usage();
            return;
        }
        flags++;
    }

    if (list)
    {
        list_i2c_bus();
        return;
    }

    if (argc < flags)
    {
        rt_kprintf("No i2c-bus specified\n");
        i2cdetect_usage();
        return;
    }

    i2c_bus = get_i2c_bus(atoi(argv[flags]));

    if (!i2c_bus)
    {
        rt_kprintf("Cannot get i2c-bus\n");
        return;
    }

    scan_i2c_bus(i2c_bus);
}

static void print_msgs(struct rt_i2c_msg *msgs, rt_uint32_t nmsgs, unsigned flags)
{
    rt_uint32_t i, j;

    for (i = 0; i < nmsgs; i++) {
        int read = !!(msgs[i].flags & RT_I2C_RD);
        int newline = !!(flags & PRINT_HEADER);

        if (flags & PRINT_HEADER)
            rt_kprintf("Msg %u: addr 0x%02x, %s, len %u",
                i, msgs[i].addr, read ? "read" : "write", msgs[i].len);
        if (msgs[i].len &&
           (read == !!(flags & PRINT_READ_BUF) ||
           !read == !!(flags & PRINT_WRITE_BUF))) {
            if (flags & PRINT_HEADER)
                rt_kprintf(", buf ");
            for (j = 0; j < msgs[i].len; j++)
                rt_kprintf("0x%02x ", msgs[i].buf[j]);
            newline = 1;
        }
        if (newline)
            rt_kprintf("\n");
    }
}

static void i2ctransfer_usage(void)
{
    rt_kprintf("Usage: i2ctransfer I2CBUS DESC [DATA] [DESC [DATA]]...\n"
        "Example (bus 0, read 8 byte at offset 0x64 from eeprom at 0x50):\n"
        "  # i2ctransfer 0 w1@0x50 0x64 r8\n"
        "Example (same eeprom, at offset 0x42 write 0xff 0xfe .. 0x00 ):\n"
        "  # i2ctransfer 0 w257@0x50 0x42 0xff-\n"
        "\n");
}

/*
 * Parse a CHIP-ADDRESS command line argument and return the corresponding
 * chip address, or a negative value if the address is invalid.
 */
int i2c_parse_i2c_address(const char *address_arg)
{
    long address;
    char *end;

    address = strtol(address_arg, &end, 0);
    if (*end || !*address_arg) {
        rt_kprintf("Error: Chip address is not a number!\n");
        return -1;
    }
    if (address < 0x03 || address > 0x77) {
        rt_kprintf("Error: Chip address out of range "
               "(0x03-0x77)!\n");
        return -2;
    }

    return address;
}

static void i2ctransfer(int argc, char *argv[])
{
    rt_int32_t address = -1, arg_idx = 2, nmsgs = 0, nmsgs_sent, i;
    enum parse_state state = PARSE_GET_DESC;
    struct rt_i2c_bus_device *i2c_bus;
    unsigned long len, raw_data;
    struct rt_i2c_msg msgs[2];
    rt_uint16_t flags = 0;
    unsigned buf_idx = 0;
    rt_uint32_t data;
    rt_uint8_t *buf;
    char *end;

    if (argc < 4)
    {
        i2ctransfer_usage();
        return;
    }

    i2c_bus = get_i2c_bus(atoi(argv[1]));
    if (!i2c_bus)
    {
        rt_kprintf("Cannot get i2c-bus\n");
        return;
    }

    while (arg_idx < argc) {
        char *arg_ptr = argv[arg_idx];

        switch (state) {
        case PARSE_GET_DESC:
            flags = 0;

            switch (*arg_ptr++) {
            case 'r': flags |= RT_I2C_RD; break;
            case 'w': break;
            default:
                rt_kprintf("Error: Invalid direction\n");
                goto err_out_with_arg;
            }

            len = strtoul(arg_ptr, &end, 0);
            if (len > 65535) {
                rt_kprintf("Error: Length invalid\n");
                goto err_out_with_arg;
            }

            arg_ptr = end;
            if (*arg_ptr) {
                if (*arg_ptr++ != '@') {
                    rt_kprintf("Error: No '@' after length\n");
                    goto err_out_with_arg;
                }

                /* We skip 10-bit support for now. If we want it, it
                 * should be marked with a 't' flag before the address
                 * here.
                 */

                address = i2c_parse_i2c_address(arg_ptr);
                if (address < 0)
                    goto err_out_with_arg;
            } else {
                /* Reuse last address if possible */
                if (address < 0) {
                    rt_kprintf("Error: No address given\n");
                    goto err_out_with_arg;
                }
            }
            msgs[nmsgs].addr = address;
            msgs[nmsgs].flags = flags;
            msgs[nmsgs].len = len;

            if (len) {
                buf = (rt_uint8_t *)rt_malloc(len);
                if (!buf) {
                    rt_kprintf("Error: No memory for buffer\n");
                    goto err_out_with_arg;
                }
                rt_memset(buf, 0, len);
                msgs[nmsgs].buf = buf;
            }

            if ((flags & RT_I2C_RD) || len == 0) {
                nmsgs++;
            } else {
                buf_idx = 0;
                state = PARSE_GET_DATA;
            }
            break;

        case PARSE_GET_DATA:
            raw_data = strtoul(arg_ptr, &end, 0);
            if (raw_data > 255) {
                rt_kprintf("Error: Data byte invalid\n");
                goto err_out_with_arg;
            }
            data = raw_data;
            len = msgs[nmsgs].len;

            while (buf_idx < len) {
            msgs[nmsgs].buf[buf_idx++] = data;

            if (!*end)
                break;

            switch (*end) {
            case '+': data++; break;
            case '-': data--; break;
            case '=': break;
            default:
                rt_kprintf("Error: Invalid data byte suffix\n");
                goto err_out_with_arg;
            }
        }

        if (buf_idx == len) {
            nmsgs++;
            state = PARSE_GET_DESC;
        }
        break;

        default:
            rt_kprintf("Error: Unnkown state in state machine!\n");
            goto err_out_with_arg;
        }

        arg_idx++;
    }

    if (state != PARSE_GET_DESC || nmsgs == 0) {
        rt_kprintf("Error: Incomplete message\n");
        goto err_out;
    }

    if (nmsgs == 2 || nmsgs == 1) {
        nmsgs_sent = rt_i2c_transfer(i2c_bus, msgs, nmsgs);
    } else {
        rt_kprintf("Error num msgs: %d\n", nmsgs);
        goto err_out;
    }

    if (nmsgs_sent < 0) {
        rt_kprintf("Error: Sending messages failed: %d\n", nmsgs_sent);
        goto err_out;
    } else if (nmsgs_sent < nmsgs) {
        rt_kprintf("Warning: only %d/%d messages were sent\n", nmsgs_sent, nmsgs);
    }

    print_msgs(msgs, nmsgs_sent, PRINT_READ_BUF);

    if (nmsgs > 0) {
        for (i = 0; i < nmsgs; i++)
            rt_free(msgs[i].buf);
    }

    return;

err_out_with_arg:
    rt_kprintf("Error: faulty argument is '%s'\n", argv[arg_idx]);
err_out:
    if (nmsgs > 0) {
        for (i = 0; i < nmsgs; i++)
            rt_free(msgs[i].buf);
    }
    i2ctransfer_usage();
}

MSH_CMD_EXPORT(i2cdump, i2c dump);
MSH_CMD_EXPORT(i2cdetect, i2c detect);
MSH_CMD_EXPORT(i2cset, i2c set);
MSH_CMD_EXPORT(i2cget, i2c get);
MSH_CMD_EXPORT(i2ctransfer, i2c transfer);
#endif

