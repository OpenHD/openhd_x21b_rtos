/**
  * Copyright (c) 2019 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2019-05-15     Jay      first implementation.
  * 2019-05-31     Jay      optimize driver.
  */

#ifndef __DRV_GPIO_H__
#define __DRV_GPIO_H__

#include <hal_base.h>
#include "hal_gpio.h"

#if defined(RT_USING_PIN)

#if defined(RT_ROCKCHIP_MOS)
void gpio_share_pin_switch(rt_base_t pin, eGPIO_VirtualModel vmodel);
#endif
#endif

#endif /* __DRV_GPIO_H__ */
