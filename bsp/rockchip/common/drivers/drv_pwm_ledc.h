/** * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __DRV_PWM_LEDC_H__
#define __DRV_PWM_LEDC_H__

#ifdef RT_USING_PWM_LEDC
#include <rtdevice.h>
#include <rtthread.h>
#include "hal_base.h"
#include "dma.h"

typedef enum
{
    /**
     * When the bus is idle, the level is low, when sending data,
     * logic high is high level, reset code is low level.
    */
    PWM_LEDC_POL_NORMAL,
    /**
     * When the bus is idle, the level is high, when sending data,
     * logic high is low level, reset code is high level.
     */
    PWM_LEDC_POL_REVERSAL,
} pwm_ledc_pol_t;

typedef enum
{
    PWM_LEDC_UNKNOW_MODE,
    /*
     * Oneshot mode: configure the number of bits per frame, the number of
     * frames, and the amount of data transferred by DMA (in words). An
     * interrupt will be triggered after the transfer is complete, and the
     * enable will be cleared.
     */
    PWM_LEDC_DMA_ONE_SHOT_MODE,
    /*
     * Continuous mode: only need to configure the number of bits per frame.
     * Ledc will keep sending data. There are two stop modes: one is to wait
     * for the current frame to finish after disabling, the other is to stop
     * immediately after disabling.
     */
    PWM_LEDC_DMA_CONTINOUS_MODE,
} pwm_ledc_mode_t;

/**
  * Typical timing diagram:
  *   code 0:
  *   ┌─────────────┐
  *   │  <--T0H-->  │     <--T0L-->     │
  *                 └───────────────────┘
  *
  *   code 1:
  *   ┌───────────────────┐
  *   │     <--T1H-->     │  <--T1L-->  │
  *                       └─────────────┘
  *
  *   reset code:
  *
  *   │       <------reset------>       │
  *   └─────────────────────────────────┘
  **/
struct rk_pwm_ledc_timing_config
{
    uint16_t t0h_ns;
    uint16_t t0l_ns;
    uint16_t t1h_ns;
    uint16_t t1l_ns;
    uint32_t reset_ns;
};

struct rk_pwm_ledc_config_request
{
    uint16_t channel;

    //bit num in one frame
    uint16_t bit_num;
    //transmitted frame num, use in one shot mode
    uint16_t frame_num;
    //timing config of output waveform
    struct rk_pwm_ledc_timing_config timing;
    //polarity config of output waveform
    pwm_ledc_pol_t pol;
    //Ledc working mode
    pwm_ledc_mode_t work_mode;
    //requset dma buffer's length
    uint32_t request_buff_len;
    //requseted dma buffer's addr
    uint8_t *requested_buff;
};

struct rk_pwm_ledc_dma
{
    struct rt_device *dma;
    struct rt_dma_transfer tx_dma_xfer;
    uint32_t dma_buff_len;
    uint8_t *dma_buff;
};

struct rockchip_pwm_ledc_channel
{
    rt_uint32_t state;

    struct rt_mutex mutex;
    struct rt_semaphore sem_lock;
    struct rt_completion done;
    pwm_ledc_mode_t work_mode;

    uint16_t bit_num;
    uint16_t frame_num;
    uint16_t stop;

    struct rk_pwm_ledc_dma dma;
};

struct rockchip_pwm_ledc
{
    struct rt_device parent;
    const char *name;
    /* Hal */
    struct PWM_HANDLE instance;
    const struct HAL_PWM_DEV *hal_dev;
    struct clk_gate *clk_gate;
    struct clk_gate *pclk_gate;

    /* irq handler */
    rt_isr_handler_t irq_handler;

    struct rockchip_pwm_ledc_channel channel[PWM_CHANNEL_MAX];
};

#define PWM_LEDC_CTL(a) (0x1000 + a)

#define PWM_CMD_LEDC_INIT               PWM_LEDC_CTL(0)
#define PWM_CMD_LEDC_DEINIT             PWM_LEDC_CTL(1)
#define PWM_CMD_LEDC_CONFIG             PWM_LEDC_CTL(2)
#define PWM_CMD_LEDC_TX_BUFF_PREPARE    PWM_LEDC_CTL(3)
#define PWM_CMD_LEDC_TX_BUFF_RELEASE    PWM_LEDC_CTL(4)
#define PWM_CMD_LEDC_TX_START           PWM_LEDC_CTL(5)
#define PWM_CMD_LEDC_TX_STOP            PWM_LEDC_CTL(6)

#endif
#endif
