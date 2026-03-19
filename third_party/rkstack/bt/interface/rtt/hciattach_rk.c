
/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#define DBG_ENABLE
#define DBG_SECTION_NAME    "hciattach_rk"
#define DBG_LEVEL           DBG_LOG
#include <rtdbg.h>

#include <rtthread.h>
#include <fcntl.h>
#include <assert.h>
#include <poll.h>
#include <dirent.h>
#include <ctype.h>
#include <stdbool.h>
#include "hciattach_rk.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <board.h>
#include <unistd.h>

#ifdef RT_USING_RKSTACK_BT
#ifdef RT_RK_BT_UART
char h4_uart[] = RT_RK_BT_UART;
char h4_uart_dfs[] = "/dev/"RT_RK_BT_UART;
#else
#error "RT_RK_BT_UART defines the uart to transfer HCI between host and controller, must be configured!"
#endif

#ifdef RT_RK_BT_SETTING_BASE
char bt_setting_base[] = RT_RK_BT_SETTING_BASE;
#else
#error "RT_RK_BT_SETTING_BASE define the location of bt setting, must be configured!"
#endif

#define F_OK            0x1

#ifdef RT_USING_FPGA_BT
/* Reused RK960_D1 loader type for FPGA test */
static int loader_type = RK960_D1;
#else
static int loader_type = RK962_E1;
#endif
static fw_version_t rom_verison;
static int last_fragment = 0x0;
static int last_opcode = 0x0;
static struct termios pri_termios;
static const char *fw1_name;
static const char *fw2_name;
static char *bt_mac_dir = RT_RK_BT_MAC_BASE;
static char *bt_mac_file = RT_RK_BT_MAC_BASE "bt_mac.cfg";

struct buffer_tag
{
    // length of buffer
    uint8_t length;
    // data of 128 bytes length
    uint8_t data[128];
};

typedef struct hci_op_par_cmd
{
    //Parameter tag
    uint8_t param_tag;
    //Structure buffer
    struct buffer_tag buf;
} hci_op_par_cmd_t;

typedef struct
{
    const char *name;
    uint32_t svn_off;
    uint32_t svn_limit;
    uint8_t is_check_rom;
    uint8_t is_check_svn;
} fw_verify_t;

static fw_verify_t fw_verify_table[] =
{
    /*name offset limit rom svn*/
    {RK960_FW1, 0, 0, 0, 0},
    {RK960_FW2, 0, 0, 0, 0},
    {RK962_FW1, RK962_FW1_SVN_VERSION_ADDR_V1_1, RK962_FW1_SVN_VERSION_LIMIT_V1_1, 0, 1},
    {RK962_FW2, RK962_FW2_SVN_VERSION_ADDR_V1_1, RK962_FW2_SVN_VERSION_LIMIT_V1_1, 1, 1},
    {RK960_FW1_V2, RK960_FW1_SVN_VERSION_ADDR, RK960_FW1_SVN_VERSION_LIMIT, 0, 1},
    {RK960_FW2_V2, RK960_FW2_SVN_VERSION_ADDR, RK960_FW2_SVN_VERSION_LIMIT, 1, 1},
    {RK962_FW1_V2, RK962_FW1_SVN_VERSION_ADDR, RK962_FW1_SVN_VERSION_LIMIT, 0, 1},
    {RK962_FW2_V2, RK962_FW2_SVN_VERSION_ADDR, RK962_FW2_SVN_VERSION_LIMIT, 1, 1},
    { /* sentinel */ },
};

#define STREAM_TO_UINT16(u16, p) {u16 = ((uint16_t)(*(p)) + (((uint16_t)(*((p) + 1))) << 8)); (p) += 2;}
#define UINT8_TO_STREAM(p, u8)   {*(p)++ = (uint8_t)(u8);}
#define UINT16_TO_STREAM(p, u16) {*(p)++ = (uint8_t)(u16); *(p)++ = (uint8_t)((u16) >> 8);}
#define UINT32_TO_STREAM(p, u32) {*(p)++ = (uint8_t)(u32); *(p)++ = (uint8_t)((u32) >> 8); *(p)++ = (uint8_t)((u32) >> 16); *(p)++ = (uint8_t)((u32) >> 24);}

static int termios_init(int fd)
{
    if (tcgetattr(fd, &pri_termios) < 0)
    {
        BT_ERROR("%s error", __func__);
        return -1;
    }
    BT_DBG("pri_termios->c_cflag: %x", pri_termios.c_cflag);
    return 0;
}

static int termios_get(int fd, struct termios *tio)
{
    *tio = pri_termios;
    BT_DBG("pri_termios->c_cflag: %x", pri_termios.c_cflag);
    return 0;
}

static int termios_set(int fd, int act, const struct termios *tio)
{
    if (tcsetattr(fd, act, tio) < 0)
    {
        BT_ERROR("%s error", __func__);
        return -1;
    }
    pri_termios = *tio;
    BT_DBG("pri_termios->c_cflag: %x", pri_termios.c_cflag);
    return 0;
}

static unsigned int do_js_hash(unsigned int hash, unsigned char *buf, unsigned int len)
{
    unsigned int i  = 0;

    for (i = 0; i < len; i++)
    {
        hash ^= ((hash << 5) + buf[i] + (hash >> 2));
    }
    return hash;
}

//#define OSI_NO_INTR(fn)  do {} while ((fn) == -1 && errno == EINTR)
#define OSI_NO_INTR(fn)  do {} while ((fn) == -1)

static int UartWrite(int fd, void *data, uint32_t size)
{
    int ret;

    OSI_NO_INTR(ret = write(fd, data, size));
    return ret;
}
static int UartRead(int fd, void *data, uint32_t size)
{
    int ret;

    OSI_NO_INTR(ret = read(fd, data, size));
    return ret;
}

static int UartReadn(int fd, uint8_t *data, uint32_t size)
{
    uint32_t nleft = size;
    int32_t nread = 0;
    BT_DBG("%s toRead size :%ld,nleft is %ld", __func__, size, nleft);

    while (nleft > 0)
    {
        if ((nread = UartRead(fd, data, nleft)) < 0)
        {
            //BT_DBG("%s error:%d", __func__, errno);
            if (nleft == size)
                return (-1);
            else
                break;
        }
        else if (nread == 0)
        {
            break; /* EOF */
        }
        nleft -= nread;
        data += nread;
        BT_DBG("%s toRead left :%ld", __func__, nleft);
    }

    BT_DBG("%s return :%ld, nread = %ld", __func__, (size - nleft), nread);
    return (size - nleft);
}


static void uart_set_hw_fctrl(int fd, uint8_t hw_fctrl)
{
    struct termios termios_old;

    if (fd == -1)
    {
        BT_ERROR("vnd_userial.fd is -1");
        return;
    }

    termios_get(fd, &termios_old);
    if (hw_fctrl)
    {
        if (termios_old.c_cflag & CRTSCTS)
        {
            BT_DBG("userial_vendor_set_hw_fctrl already hw flowcontrol on");
            return;
        }
        else
        {
            termios_old.c_cflag |= CRTSCTS;
            termios_set(fd, TCSANOW, &termios_old);
            BT_DBG("userial_vendor_set_hw_fctrl set hw flowcontrol on");
        }
    }
    else
    {
        if (termios_old.c_cflag & CRTSCTS)
        {
            termios_old.c_cflag &= ~CRTSCTS;
            termios_set(fd, TCSANOW, &termios_old);
            BT_DBG("userial_vendor_set_hw_fctrl set hw flowcontrol off");
            return;
        }
        else
        {
            BT_DBG("userial_vendor_set_hw_fctrl already hw flowcontrol off");
            return;
        }
    }
}
static int set_rom_verison(fw_version_t ver)
{
    rom_verison = ver;
    return 0;
}

static fw_version_t get_rom_verison(void)
{
    return rom_verison;
}

static int set_loader_type(int type)
{
    loader_type = type;
    return 0;
}

static int get_loader_type(void)
{
    return loader_type;
}

static int32_t hw_get_loader_load_addr(void)
{
    int loader_type = get_loader_type();
    if (loader_type == RK960_C1)
        return RK960_C1_LOADER_SRAM_BASE;
    else if (loader_type == RK960_D1)
        return RK960_D1_LOADER_SRAM_BASE;
    else if (loader_type == RK962_E1)
        return RK962_E1_LOADER_SRAM_BASE;
    else
        return RK962_E1_LOADER_SRAM_BASE;
}

static int rk_bt_boot(int fd, char *bin)
{
    struct _download_request
    {
        uint32_t tag;//'REQ '
        uint16_t cmd;//0x0471 or 0x0472
        uint32_t data_length;//byte unit
        uint16_t package_size;
        uint16_t timeout;     //ms
        uint32_t load_addr;//secotr unit
        uint32_t data_hash;
        uint8_t  reserved[6];
        uint32_t req_hash;
    } __attribute__((packed));

    struct _download_response
    {
        uint32_t tag;//'ACK '
        uint8_t reserved[6];
        uint8_t cause;
        uint8_t status;//0:ok,1:fail
    } __attribute__((packed));

    uint32_t read_buf[128];
    char fw_path[128] = {0};

    int i;
    uint32_t size, package_size;
    struct _download_request req;
    struct _download_response resp;
    uint8_t *pBuf;

    char fw_patchfile_path[128] = FIRMWARE_DIR;
    const char *READY_TAG = "RKUART";
    const uint8_t REQ_TAG[4] = {'R', 'E', 'Q', ' '};
    const uint8_t RESP_TAG[4] = {'A', 'C', 'K', ' '};

    tcflush(fd, TCIFLUSH);
    tcflush(fd, TCOFLUSH);
    tcflush(fd, TCIOFLUSH);

    sprintf(fw_path, "%s", fw_patchfile_path);
    if (fw_patchfile_path[strlen((const char *)fw_patchfile_path) - 1] != '/')
    {
        strcat((char *)fw_path, "/");
    }
    strcat((char *)fw_path, bin);

    BT_DBG("Updated Loader Target name = [%s]", (const char *)fw_path);


    package_size = 1024;
    pBuf = (uint8_t *)read_buf;
    size = strlen(READY_TAG) * 2 - 1;

    /*wait device ready*/
    int count = 0, len;
    do
    {
        len = UartReadn(fd, pBuf, size);

        for (i = 0; i < len; i++)
        {
            BT_DBG("recv=[%c],hex= [0x%02x], total: %d, cnt:%d", pBuf[i], pBuf[i], len, count);
        }

        if (strstr((const char *)pBuf, READY_TAG) != NULL)
            break;
    }
    while (++count);

    int fw_fd;
    pBuf = (uint8_t *) rt_malloc(package_size);
    if (!pBuf)
        return -1;
#if defined(RKMCU_RK2108)
    int timeout = INT32_MAX;
    rt_thread_mdelay(1000);//wait udisk
#else
    int timeout = 100;
#endif
    while (access(fw_path, F_OK) < 0)
    {
        rt_thread_mdelay(1);
        timeout--;
        if (timeout <= 0)
        {
            BT_ERROR("access [%s] failed", fw_path);
            break;
        }
    }

    if ((timeout <= 0) || ((fw_fd = open(fw_path, O_RDONLY)) == -1))
    {
        BT_ERROR("vendor lib preload failed to open [%s], reason:%s", fw_path, strerror(errno));
        rt_free(pBuf);
        pBuf = NULL;
        return (-1);
    }

    uint32_t fileSize = lseek(fw_fd, 0, SEEK_END);
    lseek(fw_fd, 0, SEEK_SET);
    /*download firmware*/
    memset(&req, 0, sizeof(req));
    req.tag = *((uint32_t *)REQ_TAG);
    req.cmd = 0x0471;
    req.data_length = fileSize;//sizeof(DownloadBin);
    req.package_size = package_size;
    req.timeout = 5000; // 5S
    req.load_addr = hw_get_loader_load_addr();
    //req.data_hash = do_js_hash(0, (unsigned char *)DownloadBin, sizeof(DownloadBin));
    //req.req_hash = do_js_hash(0, (unsigned char *)&req, sizeof(req)-4);
    req.data_hash = 0;

    while ((len = read(fw_fd, pBuf, package_size)) > 0)
    {
        req.data_hash = do_js_hash(req.data_hash, (unsigned char *)pBuf, len);
    }
    req.req_hash = do_js_hash(0, (unsigned char *)&req, sizeof(req) - 4);

    tcflush(fd, TCIFLUSH);
    tcflush(fd, TCOFLUSH);
    tcflush(fd, TCIOFLUSH);
    len = UartWrite(fd, &req, sizeof(req));

    BT_DBG("%s, to write REQ_TAG:%u, writed:%d, fileSize:%ld!", __func__, (unsigned int)sizeof(req), len, fileSize);

    do
    {
        /*read response*/
        len = UartReadn(fd, (uint8_t *)&resp, sizeof(struct _download_response));
        for (i = 0; i < len; i++)
        {
            BT_DBG("RESP_TAG=[%c],hex= [0x%02x], total: %d, cnt:%d", ((uint8_t *)&resp)[i], ((uint8_t *)&resp)[i], len, count);
        }

        BT_DBG("%s, to Read RESP_TAG:%u, readed:%d!", __func__, (unsigned int)sizeof(struct _download_response), len);

        if (resp.tag != *((uint32_t *)RESP_TAG) || (resp.status != 0))
        {
            BT_DBG("RESP0 Error:0x%lx!", resp.tag);
            //userial_vendor_close();
            while (1);
        }
    }
    while (0);

    lseek(fw_fd, 0, SEEK_SET);
    size = fileSize;
    BT_DBG("fw download size :%lu, start...", fileSize);
    while (size)
    {
        len = read(fw_fd, pBuf, package_size);

        i = UartWrite(fd, pBuf, len);
        BT_DBG("fw uart towrite:%u, done:%u", len, i);
        /*read response*/
        i = UartReadn(fd, (uint8_t *)&resp, sizeof(struct _download_response));
        BT_DBG("fw read RESP:%u, done:%u", (unsigned int)sizeof(struct _download_response), i);
        if (resp.tag != *((uint32_t *)RESP_TAG) || (resp.status != 0))
        {
            BT_DBG("!!!!!!!!RESP1 Error:0x%lx!, fileSize:%ld, left size:%ld, status:%d", resp.tag, fileSize, size, resp.status);
            rt_free(pBuf);
            pBuf = NULL;
            close(fw_fd);
            return -1;
        }

        size -= len;
    }

    if (pBuf != NULL)
    {
        pBuf = NULL;
        rt_free(pBuf);
    }

    close(fw_fd);
    BT_DBG("UARTBoot download OK!");
    return 0;
}

static void util_hexdump(const uint8_t *buf, size_t len)
{
    static const char hexdigits[] = "0123456789abcdef";
    char str[16 * 3];
    size_t i;

    if (!buf || !len)
        return;

    for (i = 0; i < len; i++)
    {
        str[((i % 16) * 3)] = hexdigits[buf[i] >> 4];
        str[((i % 16) * 3) + 1] = hexdigits[buf[i] & 0xf];
        str[((i % 16) * 3) + 2] = ' ';
        if ((i + 1) % 16 == 0)
        {
            str[16 * 3 - 1] = '\0';
            BT_INFO("%s", (char *)str);
        }
    }

    if (i % 16 > 0)
    {
        str[(i % 16) * 3 - 1] = '\0';
        BT_INFO("%s", (char *)str);
    }
}

int start_xfer_wait(int fd, uint8_t *cmd, uint16_t len, uint32_t msec,
                    int retry, uint8_t *resp, uint16_t *resp_len)
{
    uint8_t buf[255];
    int result;
    int state = 1;
    int count = 0;
    int params_len = 0;
    struct pollfd p[2];
    uint16_t opcode;

    if (fd == -1 || !cmd || len < 4)
    {
        BT_ERROR("%s: invalid parameter", __func__);
        return -1;
    }

    opcode = ((uint16_t)cmd[2] << 8) + cmd[1];

start_xfer:
    result = write(fd, cmd, len);
    if (result != len)
    {
        BT_ERROR("%s: Write cmd %04x error, %s", __func__, opcode,
                 strerror(errno));
        return -1;
    }

start_recv:
    memset(buf, 0, sizeof(buf));
    memset(p, 0, sizeof(p));
    state = 1;
    count = 0;
    p[0].fd = fd;
    p[0].events = POLLERR | POLLHUP | POLLIN;
    for (;;)
    {
        p[0].revents = 0;
        result = poll(p, 1, msec);
        if (result < 0)
        {
            BT_ERROR("Poll call error, %s", strerror(errno));
            result = -1;
            break;
        }

        if (result == 0)
        {
            BT_WARN("%s: Timeout", __func__);
            if (retry <= 0)
            {
                BT_ERROR("%s: Transfer exhausted", __func__);
                tcflush(fd, TCIOFLUSH);
                //exit(EXIT_FAILURE);
                return -1;
            }
            retry--;
            goto start_xfer;
        }

        if (p[0].revents & (POLLERR | POLLHUP))
        {
            BT_ERROR("POLLERR or POLLUP happens, %s",
                     strerror(errno));
            result = -1;
            break;
        }

        if (state == 1)
        {
            result = read(p[0].fd, buf, 1);
            if (result == -1 || result != 1)
            {
                BT_ERROR("%s: Read pkt type error, %s", __func__,
                         strerror(errno));
                result = -1;
                break;
            }
            if (result == 1 && buf[0] == 0x04)
            {
                count = 1;
                state = 2;
            }
        }
        else if (state == 2)
        {
            result = read(p[0].fd, buf + count, 2);
            if (result == -1 || result != 2)
            {
                BT_ERROR("%s: Read pkt header error, %s",
                         __func__, strerror(errno));
                break;
            }
            count += result;
            state = 3;
            params_len = buf[2];
            if (params_len + 3 > sizeof(buf))
            {
                result = -1;
                BT_ERROR("%s: hci event too long", __func__);
                break;
            }
        }
        else if (state == 3)
        {
            result = read(p[0].fd, buf + count, params_len);
            if (result == -1)
            {
                BT_ERROR("%s: Read pkt payload error, %s",
                         __func__, strerror(errno));
                break;
            }
            count += result;
            params_len -= result;
            if (!params_len)
                break;
        }
    }

    if (result >= 0)
    {
        if (buf[1] == 0x0e)
        {
            uint16_t tmp_opcode;

            tmp_opcode = (uint16_t)buf[4] | buf[5] << 8;
            if (tmp_opcode == opcode)
            {

                if (opcode != last_opcode)
                {
                    BT_DBG("Cmd complete event for cmd %04x",
                           opcode);
                    BT_DBG("Ongoing, please wait ... ");
                    last_opcode = opcode;
                }

                /* Status is not zero indicating command not
                 * succeeded */
                if (buf[6])
                    return -1;
                if (!resp)
                    return 0;
                if (*resp_len > count)
                    *resp_len = count;
                memcpy(resp, buf, *resp_len);
                return 0;
            }
            else
            {
                BT_WARN("Unexpected cmd complete event, %04x",
                        tmp_opcode);
                return -1;
            }
        }
        else
        {
            BT_WARN("%s: Unexpected hci event packet", __func__);
            util_hexdump(buf, count);
            /* Continue receiving */
        }
        goto start_recv;
    }
    return result;
}

static int uart_speed(int s)
{
    switch (s)
    {
    case 115200:
        return B115200;
    case 1500000:
        return B1500000;
    case 3000000:
        return B3000000;
    default:
        return B57600;
    }
}

static int set_speed(int fd, int speed)
{
    struct termios ti;
    termios_get(fd, &ti);

    if (cfsetospeed(&ti, uart_speed(speed)) < 0)
        return -errno;

    if (cfsetispeed(&ti, uart_speed(speed)) < 0)
        return -errno;

    if (termios_set(fd, TCSANOW, &ti) < 0)
        return -errno;

    if (tcflush(fd, TCIOFLUSH) < 0)
        return -errno;

    return 0;
}

static void dump_to_bda(const uint8_t *string, uint8_t *addr)
{
    RT_ASSERT(string != NULL);
    RT_ASSERT(addr != NULL);

    for (int i = 0; i < PARAM_LEN_BD_ADDRESS; i++)
    {
        addr[i] = string[i];
    }

    BT_DBG("bdaddr = %02x:%02x:%02x:%02x:%02x:%02x", addr[5], addr[4], addr[3], addr[2], addr[1], addr[0]);
}

//vendor cmd to change uart speed
//rk962 works in 115200 buad in default.
static int rk_bt_hci_change_stage_baudrate(int fd, int stage, int speed)
{
    uint8_t tx_buf[10];
    uint8_t resp[7];//min size.
    uint16_t rlen = sizeof(resp);
    uint8_t *p = tx_buf;
    int result;

    UINT8_TO_STREAM(p, 0x01);
    if (stage == STAGE_UPDATE_LOADER_BAUDRATE)
    {
        UINT16_TO_STREAM(p, 0xFC18);
    }
    else if (stage == STAGE_UPDATE_FW_WORK_BAUDRATE)
    {
        UINT16_TO_STREAM(p, 0xFC84);
    }
    else
    {
        UINT16_TO_STREAM(p, 0xFC18);
    }
    *p++ = 6;
    *p++ = 0;
    *p++ = 0;
    UINT32_TO_STREAM(p, speed);

    result = start_xfer_wait(fd, tx_buf, sizeof(tx_buf), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("rk_bt_hci_change_stage_baudrate failed:%d", result);
        return -1;
    }

    if (rlen != 7)
    {
        BT_ERROR("%s: rk_bt_hci_change_stage_baudrate length %u", __func__, rlen);
        return -1;
    }

    return 0;
}

static int rk_bt_change_stage_baudrate(int fd, int stage, int speed)
{
    if (get_loader_type() >= RK960_D1)
    {
        if (set_speed(fd, 115200) < 0)
        {
            BT_ERROR("Can't set baud rate: %d, %d", fd, speed);
            return -1;
        }
        rk_bt_hci_change_stage_baudrate(fd, stage, speed);
    }

    if (set_speed(fd, speed) < 0)
    {
        BT_ERROR("Can't set baud rate: %d, %d", fd, speed);
        return -1;
    }

    return 0;
}


static int rk_bt_read_local_name(int fd, char *name, int len)
{
    unsigned char cmd[] = { 0x01, 0x14, 0x0C, 0x00 };
    //local name max len is 248
    unsigned char resp[248 + 7];
    uint16_t rlen = sizeof(resp);
    unsigned int name_len;
    int result;

    result = start_xfer_wait(fd, cmd, sizeof(cmd), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("rk bt read local name failed:%d", result);
        goto fail;
    }

    //Num_HCI_Command_Packts(1B) + Command_Opcode(2B) + Status(1B)
    name_len = resp[2] - 4;

    memcpy(name, (char *) &resp[7], MIN(name_len, len));
    name[MIN(name_len, len) - 1] = 0;

    BT_INFO("chip name:%s", name);
    return 0;

fail:
    return -1;
}

static int rk_bt_read_bdaddr(int fd, char *bdaddr)
{
    unsigned char cmd[] = { 0x01, 0x09, 0x10, 0x00 };
    unsigned char resp[6 + 7];
    uint16_t rlen = sizeof(resp);
    int result;

    if (bdaddr == NULL)
    {
        goto fail;
    }

    result = start_xfer_wait(fd, cmd, sizeof(cmd), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("rk bt read local name failed:%d", result);
        goto fail;
    }

    memcpy(bdaddr, (char *) &resp[7], 6);
    BT_INFO("bdaddr = 0x%02x:%02x:%02x:%02x:%02x:%02x", bdaddr[5], bdaddr[4], bdaddr[3], bdaddr[2], bdaddr[1], bdaddr[0]);
    return 0;

fail:
    return -1;
}

static int hw_strncmp(const char *p_str1, const char *p_str2, const int len)
{
    int i;

    if (!p_str1 || !p_str2)
        return (1);

    for (i = 0; i < len; i++)
    {
        if (toupper(p_str1[i]) != toupper(p_str2[i]))
            return (i + 1);
    }

    return 0;
}

char *_strlow(char *str)
{
    char *orign = str;
    for (; *str != '\0'; str++)
        *str = tolower(*str);
    return orign;
}

int rk_bt_fetch_fw(const char *dir_name,
                   const char *chip_name, char *location)
{
    DIR *dirp;
    struct dirent *dp;
    int filenamelen;
    uint8_t retval = FALSE;
    // fw_auto_detection_entry_t *p_entry;
    char chip_id_fw[32] = {0};

    BT_DBG("Chip name = [%s]", chip_name);
    sprintf(chip_id_fw, "%s", chip_name);
    _strlow(chip_id_fw);


    BT_DBG("###ROCKCHIP FW Auto detection patch ###");
    //p_entry = (fw_auto_detection_entry_t *)fw_auto_detection_table;
    //while (p_entry->chip_id != NULL)
    //{
    //    if (strstr(chip_id_fw, p_entry->chip_id)!=NULL)
    //    {
    //        strcpy(chip_id_fw,p_entry->updated_chip_id);
    //        break;
    //    }
    //    p_entry++;
    //}
    // strcat(chip_id_fw, "_bt");
    //  strcat(chip_id_fw, FW_PATCHFILE_EXTENSION);

    BT_DBG("Updated Target name = %s, dir_name=%s", chip_id_fw, dir_name);

    if ((dirp = opendir(dir_name)) != NULL)
    {
        /* Fetch next filename in patchfile directory */
        while ((dp = readdir(dirp)) != NULL)
        {
            /* Check if filename starts with chip-id name */
            if ((hw_strncmp(dp->d_name, chip_id_fw, strlen(chip_id_fw)) \
                ) == 0)
            {
                /* Check if it has .bin extenstion */
                filenamelen = strlen(dp->d_name);
                if ((filenamelen >= FW_PATCHFILE_EXTENSION_LEN) &&
                        ((hw_strncmp(
                              &dp->d_name[filenamelen - FW_PATCHFILE_EXTENSION_LEN], \
                              FW_PATCHFILE_EXTENSION, \
                              FW_PATCHFILE_EXTENSION_LEN) \
                         ) == 0))
                {
                    BT_DBG("Found patchfile: %s/%s", \
                           dir_name, dp->d_name);

                    /* Make sure length does not exceed maximum */
                    if ((filenamelen + strlen(dir_name)) > \
                            FW_PATCHFILE_PATH_MAXLEN)
                    {
                        BT_ERROR("Invalid patchfile name (too long)");
                    }
                    else
                    {
                        memset(location, 0, FW_PATCHFILE_PATH_MAXLEN);
                        /* Found patchfile. Store location and name */
                        strcpy(location, dir_name);
                        if (dir_name[strlen(dir_name) - 1] != '/')
                        {
                            strcat(location, "/");
                        }
                        strcat(location, dp->d_name);
                        retval = TRUE;
                    }
                    break;
                }
            }
        }

        closedir(dirp);
    }
    else
    {
        BT_ERROR("Could not open %s", dir_name);
    }

    return (retval);
}


#define PACK_SIZE 255
#define MAX_SEGS 2
static int rk_bt_fw_probe(int fd, int fw_fd, int fwsize, int *position)
{
    uint32_t hash = 0;
    uint16_t length;
    // uint32_t count =0;
    uint32_t n_segs = 0;
    uint8_t tx_buf[1024];
    uint8_t resp[7];//min size.
    uint16_t rlen = sizeof(resp);
    uint8_t *p = tx_buf;
    int result;

    struct seg_t
    {
        uint32_t vmaddr;
        uint32_t length;
    } segs[MAX_SEGS];

    length = read(fw_fd, &n_segs, 4);

    for (int i = 0; i < n_segs && i < MAX_SEGS; i++)
    {
        read(fw_fd, &segs[i].vmaddr, 4);
        read(fw_fd, &segs[i].length, 4);
    }

    if (segs[0].length + segs[1].length + 20 != fwsize)
    {
        n_segs = 2;
        segs[0].vmaddr = RK96X_FW_SRAM_BASE;
        segs[0].length = fwsize / 2;
        segs[1].vmaddr = RK96X_FW_SRAM_BASE + segs[0].length;
        segs[1].length = fwsize - segs[0].length;

        *position = lseek(fw_fd, 0, SEEK_SET);
    }

    *position = lseek(fw_fd, 0, SEEK_CUR);

    while ((length = read(fw_fd, p, PACK_SIZE)) > 0)
    {
        hash = do_js_hash(hash, (unsigned char *)p, length);
        // BT_DBG("do_js_hash , count=%04d", count);
    }

    UINT8_TO_STREAM(p, 0x01);
    UINT16_TO_STREAM(p, 0xFC2D);
    *p++ = (4 + (n_segs) * (4 + 4) + 4); /* parameter length: segs + (segs) * (addr size) + hash*/
    UINT32_TO_STREAM(p, n_segs);

    for (uint32_t i = 0; i < n_segs && i < MAX_SEGS; i++)
    {
        UINT32_TO_STREAM(p, segs[i].vmaddr);
        UINT32_TO_STREAM(p, segs[i].length);
    }

    UINT32_TO_STREAM(p, hash);//hash

    tx_buf[3] = (4 + (n_segs) * (4 + 4) + 4); /* parameter length: segs + (segs) * (addr size) + hash*/

    result = start_xfer_wait(fd, tx_buf, 3 + 1 + (4 + (n_segs) * (4 + 4) + 4), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("probe patch failed");
        return -1;
    }

    if (rlen != 7)
    {
        BT_ERROR("%s: Unexpected length %u", __func__, rlen);
        return -1;
    }

    return 0;
}

static int rk_bt_fw_transfer(int fd, int fw_fd)
{
    uint8_t tx_buf[1024] = {0x01, 0x2e, 0xfc, 0x00};
    uint8_t resp[7];//min size.
    uint16_t rlen = sizeof(resp);
    uint8_t *p = tx_buf;
    uint8_t fragment;
    uint16_t index = 0;
    int result;

    while ((fragment = read(fw_fd, p + 4, PACK_SIZE)) > 0)
    {
        //UINT8_TO_STREAM(p, 0x01);
        //UINT16_TO_STREAM(p, 0xFC2E);
        //UINT8_TO_STREAM(p, fragment);
        tx_buf[0] = 0x01;
        tx_buf[1] = 0x2e;
        tx_buf[2] = 0xfc;
        tx_buf[3] = fragment;

        if (fragment != last_fragment)
        {
            BT_DBG("fragment = %d", fragment);
            BT_DBG("Ongoing, please wait ... ");
            last_fragment = fragment;
        }

        result = start_xfer_wait(fd, tx_buf, 4 + fragment, RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);
        if (result < 0)
        {
            BT_ERROR("Transfer fragment failed, index %d", index);
            return -1;
        }

        if (rlen != 7)
        {
            BT_ERROR("%s: Unexpected length %u", __func__, rlen);
            return -1;
        }
        index++;
    }

    BT_INFO("%s: fw download OK", __func__);
    return 0;
}

static int rk_bt_verify_fw_version(const int fw_fd, const int begin)
{
    fw_version_t fw_ver;
    fw_version_t rom_ver;
    int fw_ver_offset = 0;

    rom_ver = get_rom_verison();
    if (rom_ver.major == 1 && rom_ver.minor == 1)
    {
        fw_ver_offset = begin + RK96X_FW_VERSION_ADDR_V1_1;
    }
    else
    {
        fw_ver_offset = begin + RK96X_FW_VERSION_ADDR;
    }
    lseek(fw_fd, fw_ver_offset, SEEK_SET);
    if (read(fw_fd, &fw_ver, sizeof(fw_ver)) < sizeof(fw_ver))
    {
        BT_ERROR("%s read fw_ver faild", __func__);
        return -1;
    }

    BT_INFO("fw_ver[%d.%d] rom_ver[%d.%d]", fw_ver.major, fw_ver.minor, rom_ver.major, rom_ver.minor);

    if ((fw_ver.major == rom_ver.major) && (fw_ver.minor == rom_ver.minor))
    {
        return 0;
    }
    else
    {
        BT_ERROR("error: rom version not match");
        exit(-1);
    }
}

static int rk_bt_verify_fw_svn(int fw_fd, int position, int svn_limit)
{
    char svn_str[8] = {0};
    int svn;
    lseek(fw_fd, position, SEEK_SET);
    if (read(fw_fd, svn_str, sizeof(svn_str)) == 0)
    {
        BT_ERROR("%s read svn_str faild", __func__);
        return -1;
    }

    if (svn_str[7] != '\0')
    {
        svn_str[7] = '\0';
        BT_ERROR("svn number too long");
    }

    svn = atoi(svn_str);
    if (svn >= svn_limit)
    {
        BT_INFO("%s svn [%d] is ok", __func__, svn);
        return 0;
    }
    else
    {
        BT_ERROR("svn [%d] too old, need update to [%d]", svn, svn_limit);
        return -1;
    }
}

static int rk_bt_check_fw_svn_version(int fw_fd, int begin, const char *fw_path)
{
    fw_verify_t *fw = fw_verify_table;
    while (fw->name)
    {
        if (!strstr(fw_path, fw->name))
        {
            fw++;
            continue;
        }

        if (fw->is_check_rom)
        {
            rk_bt_verify_fw_version(fw_fd, begin);
        }

        if (fw->is_check_svn)
        {
            return rk_bt_verify_fw_svn(fw_fd, begin + fw->svn_off, fw->svn_limit);
        }
        else
        {
            /* return 0 to avoid an infinite loop if there is no need to check the SVN version.*/
            return 0;
        }
    }

    BT_WARN("cannot verify svn number");
    return -1;
}

static int rk_bt_fw_download(int fd, const char *fw_whole)
{
    struct stat st;
    uint32_t fwSize;
    int position;
    int fwfd;

    if (stat(fw_whole, &st) < 0)
    {
        BT_ERROR("Can't access firmware:%s, errno:%s", fw_whole, strerror(errno));
    }

    fwSize = st.st_size;
    if ((fwfd = open(fw_whole, O_RDONLY)) == -1)
    {
        BT_ERROR("vendor lib preload failed to open [%s]", fw_whole);
    }
    else
    {
        rk_bt_fw_probe(fd, fwfd, fwSize, &position);
        BT_DBG("lseek position:%d", position);
        rk_bt_check_fw_svn_version(fwfd, position, fw_whole);
        lseek(fwfd, position, SEEK_SET);
        rk_bt_fw_transfer(fd, fwfd);
        close(fwfd);
        fwfd = -1;
    }

    return 0;
}

static int str_to_bda(const char *string, uint8_t *addr)
{
    int tmp[PARAM_LEN_BD_ADDRESS];
    int i;
    RT_ASSERT(string != NULL);
    RT_ASSERT(addr != NULL);

    BT_DBG("%s", string);
    int ret = sscanf(string, "%02x:%02x:%02x:%02x:%02x:%02x",
                     &tmp[5], &tmp[4], &tmp[3], &tmp[2], &tmp[1], &tmp[0]);

    for (i = 0; i < PARAM_LEN_BD_ADDRESS; i++)
    {
        addr[i] = tmp[i];
    }

    BT_DBG("%s %d bdaddr = %02x:%02x:%02x:%02x:%02x:%02x", __func__, ret, addr[5], addr[4], addr[3], addr[2], addr[1], addr[0]);
    return ret;
}

static int bda_to_str(char *string, const uint8_t *addr)
{
    RT_ASSERT(string != NULL);
    RT_ASSERT(addr != NULL);

    int ret = rt_sprintf(string, "%02x:%02x:%02x:%02x:%02x:%02x",
                         addr[5], addr[4], addr[3], addr[2], addr[1], addr[0]);

    BT_DBG("%s %d bdaddr = %s", __func__, ret, string);
    if (ret > 0)
    {
        ret ++;//\0
    }
    return ret;
}

static int rk_bt_set_launch_addr(int fd, uint32_t lunchAddr)
{
    uint8_t tx_buf[] = {0x01, 0x85, 0xfc, 0x04, 0x00, 0x00, 0x00, 0x00};
    uint8_t resp[7];//min size.
    uint16_t rlen = sizeof(resp);
    uint8_t *p = tx_buf;
    int result;

    UINT8_TO_STREAM(p, 0x01);
    UINT16_TO_STREAM(p, 0xFC85);
    *p++ = SET_FW_RUN_ADDR_SIZE;
    UINT32_TO_STREAM(p, lunchAddr);
    result = start_xfer_wait(fd, tx_buf, sizeof(tx_buf), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("set lunchaddr failed:%d", result);
        return -1;
    }

    if (rlen != 7)
    {
        BT_ERROR("%s: write bdaddr length %u", __func__, rlen);
        return -1;
    }

    return 0;
}
static int rk_bt_write_addr(int fd, const char *bdaddr)
{
    uint8_t tx_buf[4 + sizeof(hci_op_par_cmd_t)] = { 0x01, 0x0a, 0xfc, 130, 0x01, 0x06,
                                                     0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
                                                   };
    uint8_t resp[7];//min size.
    uint16_t rlen = sizeof(resp);
    uint8_t *p = tx_buf;
    int result;

    hci_op_par_cmd_t wr_nvds_paras;
    UINT8_TO_STREAM(p, 0x01);
    UINT16_TO_STREAM(p, 0xFC0A);
    *p++ = sizeof(hci_op_par_cmd_t);

    memset((uint8_t *)&wr_nvds_paras, 0x00, sizeof(hci_op_par_cmd_t));
    wr_nvds_paras.param_tag = PARAM_ID_BD_ADDRESS;
    wr_nvds_paras.buf.length = PARAM_LEN_BD_ADDRESS;

    if (bdaddr != NULL)
    {
        dump_to_bda((const uint8_t *)bdaddr, (uint8_t *)(wr_nvds_paras.buf.data));//&tx_buf[4]);
    }

    memcpy(p, (uint8_t *)&wr_nvds_paras, sizeof(hci_op_par_cmd_t));

    result = start_xfer_wait(fd, tx_buf, sizeof(tx_buf), RT_WAITING_FOREVER, RETRY_TIMES, resp, &rlen);

    if (result < 0)
    {
        BT_ERROR("write bdaddr failed:%d", result);

        return -1;
    }

    if (rlen != 7)
    {
        BT_ERROR("%s: write bdaddr length %u", __func__, rlen);
        return -1;
    }

    return 0;
}

static int rk_bt_hci_reset(int fd)
{
    int result;
    uint8_t cmd[4] = { 0x01, 0x03, 0x0c, 0x00};

    BT_DBG("%s: send hci reset cmd", __func__);

    result = start_xfer_wait(fd, cmd, sizeof(cmd), RT_WAITING_FOREVER, RETRY_TIMES, NULL, 0);
    if (result < 0)
    {
        BT_ERROR("%s: Failed to send reset cmd", __func__);
        return -1;
    }

    return 0;
}
static int rk_bt_parse_rom_version(const char *chip_name, fw_version_t *prom_ver)
{
    const char *p = chip_name;
    if (chip_name == RT_NULL)
    {
        return -1;
    }
    //RK960 V1.1
    while (*p != 'V')
    {
        if (*p == '\0')
        {
            goto no_ver;
        }
        p++;
    }
    p++;//skip 'V'
    prom_ver->major = 0;
    while (*p != '.')
    {
        if (*p == '\0')
        {
            goto no_ver;
        }
        prom_ver->major *= 10;
        prom_ver->major += *p - '0';
        p++;
    }
    p++; //skip '.'
    prom_ver->minor = 0;
    while (*p != '\0')
    {
        prom_ver->minor *= 10;
        prom_ver->minor += *p - '0';
        p++;
    }
    prom_ver->patch = 0;
    return 0;
no_ver:
    prom_ver->minor = 0;
    prom_ver->major = 0;
    prom_ver->patch = 0;
    return -1;
}

static void rk_bt_update_fw_name_and_type(const char *chip_name)
{
    fw_version_t rom_ver;

    if (rk_bt_parse_rom_version(chip_name, &rom_ver) < 0)
    {
        BT_ERROR("No valid version read from loader!");
        return;
    }
    set_rom_verison(rom_ver);
    if (hw_strncmp(chip_name, "rk960", strlen("rk960")) == 0)
    {
        if (rom_ver.major == 1 && rom_ver.minor == 1)
        {
            fw1_name = RK960_FW1;
            fw2_name = RK960_FW2;
            if (hw_strncmp(fw2_name, "rk925", strlen("rk925")) == 0)
            {
                set_loader_type(RK960_D1);
            }
            else
            {
                set_loader_type(RK960_E1);
            }
        }
        else
        {
            fw1_name = RK960_FW1_V2;
            fw2_name = RK960_FW2_V2;
            set_loader_type(RK960_E2);
        }
    }
    else
    {
        if (rom_ver.major == 1 && rom_ver.minor == 1)
        {
            fw1_name = RK962_FW1;
            fw2_name = RK962_FW2;
            set_loader_type(RK962_E1);
        }
        else
        {
            fw1_name = RK962_FW1_V2;
            fw2_name = RK962_FW2_V2;
            set_loader_type(RK962_E2);
        }
    }
}

static int bt_mac_dir_init(char *dir)
{
    DIR *dirp = opendir(dir);
    if (dirp == NULL)
    {
        int ret = mkdir(dir, 0x777);
        if (ret < 0)
        {
            LOG_E("mkdir %s error", dir);
            return ret;
        }
    }
    else
    {
        closedir(dirp);
    }

    return RT_EOK;
}

static int bt_mac_read(char *file, void *buff)
{
    int read_len = 0;
    struct stat finfo;
    char *tmp = RT_NULL;
    int fd ;

    if (stat(file, &finfo) != 0)
    {
        LOG_W("bt mac not exist\n");
        return -RT_EEMPTY;
    }

    tmp = rt_malloc(finfo.st_size);
    if (!tmp)
    {
        LOG_E("%s %d alloc memory failed", __func__, __LINE__);
        return -RT_ERROR;
    }

    fd = open(file, O_RDONLY);
    if (fd < 0)
    {
        LOG_E("Open mac for read failed: %d\n", fd);
        goto err;
    }

    read_len = read(fd, tmp, finfo.st_size);
    close(fd);
    if (read_len != finfo.st_size)
    {
        LOG_E("Read mac failed: %d\n", read_len);
        goto err;
    }
    read_len = str_to_bda(tmp, buff);
    rt_free(tmp);
    return read_len;

err:
    rt_free(tmp);
    return -RT_ERROR;
}

static int bt_mac_write(char *file, void *buff)
{
    int write_len = 0;
    char *tmp = RT_NULL;

    int fd = open(file, O_WRONLY | O_CREAT | O_TRUNC);
    LOG_D("Open mac for write: %d\n", fd);
    if (fd < 0)
    {
        LOG_E("Open mac for write failed: %d\n", fd);
        return -RT_ERROR;
    }

    tmp = rt_malloc(PARAM_LEN_BD_ADDRESS * 3); //xx:xx:xx:xx:xx:xx\0
    if (!tmp)
    {
        LOG_E("%s %d alloc memory failed", __func__, __LINE__);
        return -RT_ERROR;
    }

    write_len = bda_to_str(tmp, buff);
    write(fd, tmp, write_len);

    fsync(fd);
    close(fd);
    rt_free(tmp);
    return RT_EOK;
}
static bool is_valid_ether_addr(const char *addr)
{
    const char null_bdaddr[BD_ADDR_LEN] = {0, 0, 0, 0, 0, 0};
    const char multicast_bdaddr[BD_ADDR_LEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    if (memcmp(addr, null_bdaddr, sizeof(null_bdaddr)) && memcmp(addr, multicast_bdaddr, sizeof(multicast_bdaddr)))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static void bt_mac_generate(char *mac_address)
{
    int i;
    srand((unsigned int)HAL_GetSysTimerCount());

    for (i = 0; i < PARAM_LEN_BD_ADDRESS; i++)
    {
        int random_num = rand() % 255;
        mac_address[i] = random_num;
    }

    BT_DBG("Random Bluetooth Address: %02x:%02x:%02x:%02x:%02x:%02x", mac_address[5], mac_address[4], mac_address[3], mac_address[2], mac_address[1], mac_address[0]);
}

static int rk_read_bt_mac(int fd)
{
    char tmp_bdaddr[BD_ADDR_LEN] = {0};

    rk_bt_read_bdaddr(fd, tmp_bdaddr);
    if (!is_valid_ether_addr(tmp_bdaddr))
    {
        bt_mac_dir_init(bt_mac_dir);
        if (bt_mac_read(bt_mac_file, tmp_bdaddr) < BD_ADDR_LEN)
        {
            bt_mac_generate(tmp_bdaddr);
            if (bt_mac_write(bt_mac_file, tmp_bdaddr) < 0)
            {
                return -RT_ERROR;
            }
        }
    }
    rk_bt_write_addr(fd, tmp_bdaddr);
    return RT_EOK;
}

static void rk_bt_loader(void *parameter)
{
    int serial;
    char chip_name[248] = {0};
    char fw_path[PATH_MAX];

    serial = open(h4_uart_dfs, O_RDWR);
    if (serial < 0)
    {
        BT_ERROR("find BT_HCI_DEV fiailed!");
        return ;
    }
    termios_init(serial);
    rk_bt_boot(serial, RK96X_LOADER_NAME);
    rk_bt_change_stage_baudrate(serial, STAGE_UPDATE_LOADER_BAUDRATE, LOADER_BAUDRATE);
    rk_bt_read_local_name(serial, chip_name, sizeof(chip_name));
    rk_bt_update_fw_name_and_type(chip_name);
    rk_read_bt_mac(serial);
    if (get_loader_type() > RK960_D1)
    {
        // rk_bt_write_nvds_addr(serial, bdaddr);
        rk_bt_set_launch_addr(serial, RK96X_FW_SRAM_BASE);

        if (rk_bt_fetch_fw(FIRMWARE_DIR, fw1_name, fw_path) == -1)
        {
            BT_ERROR("fw fetch failed , path [%s]", fw_path);
        }
        else
        {
            BT_DBG("%s load success!!", fw_path);
            rk_bt_fw_download(serial, fw_path);
        }

        rt_thread_mdelay(RK962_FW1_EXECUTION_TIME);
        rk_bt_change_stage_baudrate(serial, STAGE_UPDATE_LOADER_BAUDRATE, LOADER_BAUDRATE);
        rk_bt_set_launch_addr(serial, RK96X_FW_SRAM_BASE);
    }

    if (rk_bt_fetch_fw(FIRMWARE_DIR, fw2_name, fw_path) == FALSE)
    {
        BT_ERROR("fw fetch failed , path [%s]", fw_path);
    }
    else
    {
        BT_DBG("%s load success!!", fw_path);
        rk_bt_fw_download(serial, fw_path);
    }

    rt_thread_mdelay(FW_PATCH_SETTLEMENT_DELAY_MS);
    uart_set_hw_fctrl(serial, 1);
    rk_bt_change_stage_baudrate(serial, STAGE_UPDATE_FW_WORK_BAUDRATE, FW_WORK_BAUDRATE);
    rk_bt_hci_reset(serial);
    BT_INFO("rk960 init sucess!!");
    close(serial);

#ifdef CONFIG_BT_MONITOR
    extern int bt_monitor_open(void);
    //bt_monitor_open();
#endif

    extern int bt_app_start(void);
    bt_app_start();
}

void bt(int argc, char **argv)
{
    rt_thread_t thread;
    rk_bt_init();
    thread = rt_thread_create("rk_bt_start", rk_bt_loader, RT_NULL, BT_START_TASK_STACK, BT_START_TASK_PRIO, BT_START_TASK_TICK);
    if (thread != RT_NULL)
    {
        rt_thread_startup(thread);
    }
    else
    {
        BT_ERROR("rt_thread_create serial error");
    }
}
MSH_CMD_EXPORT(bt, loader rk96x fw);

int bt_autorun(void)
{
    char *argv[] = {"bt"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    bt(argc, argv);
    return 0;
}
INIT_ENV_EXPORT(bt_autorun);

static void rk_bt_start_evb(int argc, char **argv)
{
    rt_thread_t thread;

    thread = rt_thread_create("rk_bt_start", rk_bt_loader, RT_NULL, BT_START_TASK_STACK, BT_START_TASK_PRIO, BT_START_TASK_TICK);
    if (thread != RT_NULL)
    {
        rt_thread_startup(thread);
    }
    else
    {
        BT_ERROR("rt_thread_create serial error");
    }
}
MSH_CMD_EXPORT(rk_bt_start_evb, loader fw to E1 evb);

static int rk_bt_hci_write_loacal_name(int fd)
{
    int result;
    uint8_t cmd[252] = { 0x01, 0x13, 0x0C, 0xF8, 0x7E, 0xDD, 0x57, 0x30, 0x63, 0x16, 0x63, 0x98, 0x67, 0x3A, 0x00};

    BT_DBG("%s: send hci write loacal name cmd", __func__);

    result = start_xfer_wait(fd, cmd, sizeof(cmd), RT_WAITING_FOREVER, RETRY_TIMES, NULL, 0);
    if (result < 0)
    {
        BT_ERROR("%s: Failed to send reset cmd", __func__);
        return -1;
    }

    return 0;
}

static void rk_bt_cmd_test(int argc, char **argv)
{
    int test_count = 10000;
    int serial;
    if (argc > 2)
    {
        BT_WARN("usage: rk_bt_cmd_test [test_count],  test_count defualt is 10000");
        return ;
    }
    else if (argc == 2)
    {
        test_count = atoi(argv[1]);
    }

    serial = open(h4_uart_dfs, O_RDWR);
    if (serial < 0)
    {
        BT_ERROR("find BT_HCI_DEV fiailed!");
        return ;
    }

    while (test_count--)
    {
        BT_DBG("[%d]", test_count);
        rk_bt_hci_write_loacal_name(serial);
        rt_thread_mdelay(100);
    }

}
MSH_CMD_EXPORT(rk_bt_cmd_test, test hci write loacal name cmd);

#endif
