
/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#ifndef __HCIATTACH_RK_H__
#define __HCIATTACH_RK_H__

#include <rtthread.h>
#include <dfs_posix.h>
#include <termios.h>
#include <errno.h>
#include <rk_bt_config.h>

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
    RK960_C1 = 0,
    RK960_D1,
    RK960_E1,
    RK962_E1,
    RK960_E2,
    RK962_E2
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


#define RK960_C1_LOADER_SRAM_BASE 0x20100000
#define RK960_D1_LOADER_SRAM_BASE 0x00212000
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

#define RK960_FW1_BASE "rk960_bt_rf"

#ifdef RT_USING_FPGA_BT
#define RK960_FW2_BASE "rk925_bt" /* For FPGA test, bt fw name changed to rk925_bt.bin */
#else
#define RK960_FW2_BASE "rk960_bt"
#endif

#define RK962_FW1_BASE "rk962_bt_rf"
#define RK962_FW2_BASE "rk962_bt"
#define RK962_FW3_BASE "rk962_bt_mcu"

#define RK960_FW1 RK960_FW1_BASE".bin"
#define RK960_FW2 RK960_FW2_BASE".bin"
#define RK962_FW1 RK962_FW1_BASE".bin"
#define RK962_FW2 RK962_FW2_BASE".bin"
#define RK962_FW3 RK962_FW3_BASE".bin"

#define RK960_FW1_V2 RK960_FW1_BASE"_v2.bin"
#define RK960_FW2_V2 RK960_FW2_BASE"_v2.bin"
#define RK962_FW1_V2 RK962_FW1_BASE"_v2.bin"
#define RK962_FW2_V2 RK962_FW2_BASE"_v2.bin"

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

#define RK962_FW1_SVN_VERSION_ADDR_V1_1 0x140
#define RK962_FW2_SVN_VERSION_ADDR_V1_1 0x3A58

#define RK960_FW1_SVN_VERSION_ADDR 0xC0
#define RK960_FW2_SVN_VERSION_ADDR 0xC4
#define RK962_FW1_SVN_VERSION_ADDR 0xC0
#define RK962_FW2_SVN_VERSION_ADDR 0xC4
#define RK962_FW3_SVN_VERSION_ADDR 0xC0

#define RK962_FW1_SVN_VERSION_LIMIT_V1_1 10039
#define RK962_FW2_SVN_VERSION_LIMIT_V1_1 10039
#define RK960_FW1_SVN_VERSION_LIMIT 10963
#define RK960_FW2_SVN_VERSION_LIMIT 10963
#define RK962_FW1_SVN_VERSION_LIMIT 10963
#define RK962_FW2_SVN_VERSION_LIMIT 10963
#define RK962_FW3_SVN_VERSION_LIMIT 10573

#define RETRY_TIMES 3

#define BT_START_TASK_PRIO 10
#define BT_START_TASK_TICK 5000
#define BT_START_TASK_STACK 8192

#define BT_INFO  LOG_I
#define BT_DBG   LOG_D
#define BT_WARN  LOG_W
#define BT_ERROR  LOG_E

#endif
