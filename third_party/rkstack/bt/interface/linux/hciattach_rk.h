
/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#ifndef __HCIATTACH_RK_H__
#define __HCIATTACH_RK_H__

#include <termios.h>
#include <stdint.h>

#ifndef LOG_TAG
#define LOG_TAG "hciattach_rk"
#endif

#ifndef TRUE
#define TRUE   (!FALSE)
#endif

#ifndef FALSE
#define FALSE  0
#endif

#ifndef PATH_MAX
#define PATH_MAX	4096
#endif

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

enum {
    RK962_C1 = 0,
    RK962_D1,
    RK962_E1,
};

enum {
    STAGE_UPDATE_LOADER_BAUDRATE = 0,
    STAGE_UPDATE_FW_WORK_BAUDRATE,
};

typedef struct
{
    uint16_t patch;
    uint8_t minor;
    uint8_t major;
}fw_version_t;


#define RK962_C1_LOADER_SRAM_BASE 0x20100000
#define RK962_D1_LOADER_SRAM_BASE 0x00212000
#define RK962_E1_LOADER_SRAM_BASE 0x00212000

#define RK96X_FW_SRAM_BASE              0x00200000
#define RK962_FW1_EXECUTION_TIME        1000
#define FW_PATCH_SETTLEMENT_DELAY_MS    100

#ifdef RT_USING_FPGA_BT
#define LOADER_BAUDRATE                 1500000
#define FW_WORK_BAUDRATE                1500000
#else
#define LOADER_BAUDRATE                 3000000
#define FW_WORK_BAUDRATE                3000000
#endif

#define PARAM_ID_BD_ADDRESS             0x01
#define PARAM_ID_DEVICE_NAME            0x02

#define PARAM_LEN_BD_ADDRESS            6
#define PARAM_LEN_DEVICE_NAME           248

#define BD_ADDR_LEN 6

#define RK960_FW1 "rk960_bt_rf.bin"
#ifdef RT_USING_FPGA_BT
#define RK960_FW2 "rk925_bt.bin" /* For FPGA test, bt fw name changed to rk925_bt.bin */
#else
#define RK960_FW2 "rk960_bt.bin"
#endif
#define RK962_FW1 "rk962_bt_rf.bin"
#define RK962_FW2 "rk962_bt.bin"

#define SET_FW_RUN_ADDR_SIZE  4

#define FW_PATCHFILE_EXTENSION      ".bin"
#define FW_PATCHFILE_EXTENSION_LEN  4
#define FW_PATCHFILE_PATH_MAXLEN    248 /* Local_Name length of return of HCI_Read_Local_Name */

#ifndef FIRMWARE_DIR
#define FIRMWARE_DIR RT_RK_BT_FW_BASE
#endif

#ifdef RT_USING_FPGA_BT
#define RK96X_LOADER_NAME "rk925_bt_loader.bin" /* For FPGA test, loader name changed to rk925_bt_loader.bin */
#else
#define RK96X_LOADER_NAME "rk96x_bt_loader.bin"
#endif

#define RK96X_FW_VERSION_ADDR_V1_1 0x1000
#define RK96X_FW_VERSION_ADDR 0xC0

#define BT_START_TASK_PRIO 10
#define BT_START_TASK_TICK 5000
#define BT_START_TASK_STACK 8192

#define BT_INFO(fmt, arg...) do {  \
                                                            printf("TAG:%s:"fmt"\n", LOG_TAG, ##arg);\
                                                    }while(0)

#define BT_DBG(fmt, arg...) do {  \
                                                            printf("TAG:%s:"fmt"\n", LOG_TAG, ##arg);\
                                                    }while(0)

#define BT_WARN(fmt, arg...) do {  \
                                                                printf("TAG:%s:"fmt"\n", LOG_TAG, ##arg);\
                                                        }while(0)

#define BT_ERROR(fmt, arg...) do {  \
                                                                printf("TAG:%s:"fmt"\n", LOG_TAG, ##arg); \
                                                        }while(0)

//int stat(const char *pathname, struct stat *statbuf);
//int mkdir(const char *pathname, mode_t mode);
#endif
