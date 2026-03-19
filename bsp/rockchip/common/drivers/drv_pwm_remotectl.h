/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    drv_remotectl.c
  * @author  Zhenke Fan
  * @version V0.1
  * @date    25-02-2024
  * @brief   remotectl driver
  *
  ******************************************************************************
  */
#ifndef __REMOTECTL_H__
#define __REMOTECTL_H__

#ifdef RT_USING_PWM_REMOTECTL
#include <rtdevice.h>
#include <rtthread.h>
#include "hal_base.h"

#define RT_PWM_TIME_HPRE_MIN                    3800
#define RT_PWM_TIME_HPRE_MAX                    5000

#define RT_PWM_TIME_LPRE_MIN                    7500
#define RT_PWM_TIME_LPRE_MAX                    10000

#define RT_PWM_TIME_LD_MIN                      400
#define RT_PWM_TIME_LD_MAX                      700

#define RT_PWM_TIME_HDZERO_MIN                  400
#define RT_PWM_TIME_HDZERO_MAX                  700

#define RT_PWM_TIME_HDONE_MIN                   1300
#define RT_PWM_TIME_HDONE_MAX                   1900

#define RT_PWM_TIME_DATA_OVER_MIN               32000
#define RT_PWM_TIME_DATA_OVER_MAX               42000

#define RK_PWM_TIME_RPT_MIN                     1800
#define RK_PWM_TIME_RPT_MAX                     3000

#define RT_PWM_TIME_SEQ1_MIN                    85000
#define RT_PWM_TIME_SEQ1_MAX                    98000

#define RT_REMOTECTL_INIT                       (1)
#define RT_REMOTECTL_GET_INFO                   (2)

struct remotectl_pwm_info
{
    char *name;
    uint32_t channel;
    uint32_t pwrmatch_value;
    uint32_t rtl_usercode;
    bool usercode_chk;
};

struct rt_remotectl_keycode
{
    rt_uint32_t keycode;
    rt_uint32_t press;
};

struct rt_remotectl_drvdata
{
    rt_uint32_t state;
    rt_uint32_t count;
    rt_uint32_t code;
    rt_uint32_t usercode;
    struct rt_remotectl_keycode key;
};

typedef enum _RMC_STATE
{
    RMC_IDLE,
    RMC_PRELOAD = 0,
    RMC_USERCODE,
    RMC_GETDATA,
    RMC_SEQUENCE,
} eRMC_STATE;

#endif
#endif
