/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */
#include <rtdevice.h>
#include <rthw.h>
#include <rtthread.h>

#include <getopt.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "drv_cec.h"
#include "drv_heap.h"
#include "hal_base.h"

#define DBG_TAG "cec_app"
#define DBG_LVL DBG_INFO
#include <rtdbg.h>

#define CEC_APP_LOG_D LOG_D
#define CEC_APP_LOG_I LOG_I
#define CEC_APP_LOG_E LOG_E

/* Event define */
#define EVENT_CEC_HPD                     (0x01UL << 0)
#define EVENT_CEC_MSG_RECEIVE             (0x01UL << 1)
#define CEC_PHYS_ADDR_INVALID             0xffff

enum cec_device_type {
    CEC_DEVICE_INACTIVE = -1,
    CEC_DEVICE_TV = 0,
    CEC_DEVICE_RECORDER = 1,
    CEC_DEVICE_RESERVED = 2,
    CEC_DEVICE_TUNER = 3,
    CEC_DEVICE_PLAYBACK = 4,
    CEC_DEVICE_AUDIO_SYSTEM = 5,
    CEC_DEVICE_MAX = CEC_DEVICE_AUDIO_SYSTEM
};

enum cec_logical_address {
    CEC_ADDR_TV = 0,
    CEC_ADDR_RECORDER_1 = 1,
    CEC_ADDR_RECORDER_2 = 2,
    CEC_ADDR_TUNER_1 = 3,
    CEC_ADDR_PLAYBACK_1 = 4,
    CEC_ADDR_AUDIO_SYSTEM = 5,
    CEC_ADDR_TUNER_2 = 6,
    CEC_ADDR_TUNER_3 = 7,
    CEC_ADDR_PLAYBACK_2 = 8,
    CEC_ADDR_RECORDER_3 = 9,
    CEC_ADDR_TUNER_4 = 10,
    CEC_ADDR_PLAYBACK_3 = 11,
    CEC_ADDR_RESERVED_1 = 12,
    CEC_ADDR_RESERVED_2 = 13,
    CEC_ADDR_FREE_USE = 14,
    CEC_ADDR_UNREGISTERED = 15,
    CEC_ADDR_BROADCAST = 15
};

/*
 * HDMI CEC messages
 */
enum cec_message_type {
    CEC_MESSAGE_FEATURE_ABORT = 0x00,
    CEC_MESSAGE_IMAGE_VIEW_ON = 0x04,
    CEC_MESSAGE_TUNER_STEP_INCREMENT = 0x05,
    CEC_MESSAGE_TUNER_STEP_DECREMENT = 0x06,
    CEC_MESSAGE_TUNER_DEVICE_STATUS = 0x07,
    CEC_MESSAGE_GIVE_TUNER_DEVICE_STATUS = 0x08,
    CEC_MESSAGE_RECORD_ON = 0x09,
    CEC_MESSAGE_RECORD_STATUS = 0x0A,
    CEC_MESSAGE_RECORD_OFF = 0x0B,
    CEC_MESSAGE_TEXT_VIEW_ON = 0x0D,
    CEC_MESSAGE_RECORD_TV_SCREEN = 0x0F,
    CEC_MESSAGE_GIVE_DECK_STATUS = 0x1A,
    CEC_MESSAGE_DECK_STATUS = 0x1B,
    CEC_MESSAGE_SET_MENU_LANGUAGE = 0x32,
    CEC_MESSAGE_CLEAR_ANALOG_TIMER = 0x33,
    CEC_MESSAGE_SET_ANALOG_TIMER = 0x34,
    CEC_MESSAGE_TIMER_STATUS = 0x35,
    CEC_MESSAGE_STANDBY = 0x36,
    CEC_MESSAGE_PLAY = 0x41,
    CEC_MESSAGE_DECK_CONTROL = 0x42,
    CEC_MESSAGE_TIMER_CLEARED_STATUS = 0x043,
    CEC_MESSAGE_USER_CONTROL_PRESSED = 0x44,
    CEC_MESSAGE_USER_CONTROL_RELEASED = 0x45,
    CEC_MESSAGE_GIVE_OSD_NAME = 0x46,
    CEC_MESSAGE_SET_OSD_NAME = 0x47,
    CEC_MESSAGE_SET_OSD_STRING = 0x64,
    CEC_MESSAGE_SET_TIMER_PROGRAM_TITLE = 0x67,
    CEC_MESSAGE_SYSTEM_AUDIO_MODE_REQUEST = 0x70,
    CEC_MESSAGE_GIVE_AUDIO_STATUS = 0x71,
    CEC_MESSAGE_SET_SYSTEM_AUDIO_MODE = 0x72,
    CEC_MESSAGE_REPORT_AUDIO_STATUS = 0x7A,
    CEC_MESSAGE_GIVE_SYSTEM_AUDIO_MODE_STATUS = 0x7D,
    CEC_MESSAGE_SYSTEM_AUDIO_MODE_STATUS = 0x7E,
    CEC_MESSAGE_ROUTING_CHANGE = 0x80,
    CEC_MESSAGE_ROUTING_INFORMATION = 0x81,
    CEC_MESSAGE_ACTIVE_SOURCE = 0x82,
    CEC_MESSAGE_GIVE_PHYSICAL_ADDRESS = 0x83,
    CEC_MESSAGE_REPORT_PHYSICAL_ADDRESS = 0x84,
    CEC_MESSAGE_REQUEST_ACTIVE_SOURCE = 0x85,
    CEC_MESSAGE_SET_STREAM_PATH = 0x86,
    CEC_MESSAGE_DEVICE_VENDOR_ID = 0x87,
    CEC_MESSAGE_VENDOR_COMMAND = 0x89,
    CEC_MESSAGE_VENDOR_REMOTE_BUTTON_DOWN = 0x8A,
    CEC_MESSAGE_VENDOR_REMOTE_BUTTON_UP = 0x8B,
    CEC_MESSAGE_GIVE_DEVICE_VENDOR_ID = 0x8C,
    CEC_MESSAGE_MENU_REQUEST = 0x8D,
    CEC_MESSAGE_MENU_STATUS = 0x8E,
    CEC_MESSAGE_GIVE_DEVICE_POWER_STATUS = 0x8F,
    CEC_MESSAGE_REPORT_POWER_STATUS = 0x90,
    CEC_MESSAGE_GET_MENU_LANGUAGE = 0x91,
    CEC_MESSAGE_SELECT_ANALOG_SERVICE = 0x92,
    CEC_MESSAGE_SELECT_DIGITAL_SERVICE = 0x93,
    CEC_MESSAGE_SET_DIGITAL_TIMER = 0x97,
    CEC_MESSAGE_CLEAR_DIGITAL_TIMER = 0x99,
    CEC_MESSAGE_SET_AUDIO_RATE = 0x9A,
    CEC_MESSAGE_INACTIVE_SOURCE = 0x9D,
    CEC_MESSAGE_CEC_VERSION = 0x9E,
    CEC_MESSAGE_GET_CEC_VERSION = 0x9F,
    CEC_MESSAGE_VENDOR_COMMAND_WITH_ID = 0xA0,
    CEC_MESSAGE_CLEAR_EXTERNAL_TIMER = 0xA1,
    CEC_MESSAGE_SET_EXTERNAL_TIMER = 0xA2,
    CEC_MESSAGE_REPORT_SHORT_AUDIO_DESCRIPTOR = 0xA3,
    CEC_MESSAGE_REQUEST_SHORT_AUDIO_DESCRIPTOR = 0xA4,
    CEC_MESSAGE_INITIATE_ARC = 0xC0,
    CEC_MESSAGE_REPORT_ARC_INITIATED = 0xC1,
    CEC_MESSAGE_REPORT_ARC_TERMINATED = 0xC2,
    CEC_MESSAGE_REQUEST_ARC_INITIATION = 0xC3,
    CEC_MESSAGE_REQUEST_ARC_TERMINATION = 0xC4,
    CEC_MESSAGE_TERMINATE_ARC = 0xC5,
    CEC_MESSAGE_ABORT = 0xFF
};

/*
 * Operand description [Abort Reason]
 */
enum abort_reason {
    ABORT_UNRECOGNIZED_MODE = 0,
    ABORT_NOT_IN_CORRECT_MODE = 1,
    ABORT_CANNOT_PROVIDE_SOURCE = 2,
    ABORT_INVALID_OPERAND = 3,
    ABORT_REFUSED = 4,
    ABORT_UNABLE_TO_DETERMINE = 5
};

struct rt_cec_data
{
    struct rt_device *cec_dev;
    uint32_t la;
    uint16_t phy_addr;
    rt_event_t cec_event;
    struct CEC_MSG cec_msg;
};

static uint8_t rt_cec_la2dev(uint8_t la)
{
    switch (la)
    {
        case CEC_TV:
            return CEC_TV_DEVICE;
        case CEC_RECORDING_DEVICE_1:
        case CEC_RECORDING_DEVICE_2:
        case CEC_RECORDING_DEVICE_3:
            return CEC_RECORDING_DEVICE;
        case CEC_RESERVED_1:
        case CEC_RESERVED_2:
            return CEC_RESERVED_DEVICE;
        case CEC_PLAYBACK_DEVICE_1:
        case CEC_PLAYBACK_DEVICE_2:
        case CEC_PLAYBACK_DEVICE_3:
            return CEC_PLAYBACK_DEVICE;
        case CEC_TUNER_1:
        case CEC_TUNER_2:
        case CEC_TUNER_3:
        case CEC_TUNER_4:
            return CEC_TUNER_DEVICE;
        case CEC_AUDIO_SYSTEM:
            return CEC_AUDIO_SYSTEM_DEVICE;
        default:
            CEC_APP_LOG_E("don't support the logical addr\n");
            break;
    }

    return -RT_EINVAL;
}

static void rt_cec_msg_reply(struct rt_cec_data *cec)
{
    uint8_t dst, opcode;
    rt_err_t ret;

    opcode = cec->cec_msg.msg[1];

    switch (opcode)
    {
    /* standby */
    case CEC_MESSAGE_STANDBY:
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_STANDBY, NULL);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* give phy addr */
    case CEC_MESSAGE_GIVE_PHYSICAL_ADDRESS:
        cec->cec_msg.msg[0] = (cec->la << 4) | 0xf;
        cec->cec_msg.msg[1] = CEC_MESSAGE_REPORT_PHYSICAL_ADDRESS;
        cec->cec_msg.msg[2] = (cec->phy_addr >> 8) & 0xff;
        cec->cec_msg.msg[3] = cec->phy_addr & 0xff;
        cec->cec_msg.msg[4] = rt_cec_la2dev(cec->la);
        cec->cec_msg.len = 5;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* give power status */
    case CEC_MESSAGE_GIVE_DEVICE_POWER_STATUS:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_REPORT_POWER_STATUS;
        cec->cec_msg.msg[2] = 0;
        cec->cec_msg.len = 3;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* request short audio descriptor */
    case CEC_MESSAGE_REQUEST_SHORT_AUDIO_DESCRIPTOR:
        if (cec->cec_msg.msg[2] > 3) {
            dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
            cec->cec_msg.msg[0] = (cec->la << 4) | dst;
            cec->cec_msg.msg[1] = CEC_MESSAGE_FEATURE_ABORT;
            cec->cec_msg.msg[2] = opcode;
            cec->cec_msg.msg[3] = ABORT_INVALID_OPERAND;
            cec->cec_msg.len = 4;
        } else {
            dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
            cec->cec_msg.msg[0] = (cec->la << 4) | dst;
            cec->cec_msg.msg[1] = CEC_MESSAGE_REPORT_SHORT_AUDIO_DESCRIPTOR;
            cec->cec_msg.msg[2] = 0x09;
            cec->cec_msg.msg[3] = 0x03;
            cec->cec_msg.msg[4] = 0x01;
            cec->cec_msg.len = 5;
        }
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* request arc init */
    case CEC_MESSAGE_REQUEST_ARC_INITIATION:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_INITIATE_ARC;
        cec->cec_msg.len = 2;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* request arc terminate */
    case CEC_MESSAGE_REQUEST_ARC_TERMINATION:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_TERMINATE_ARC;
        cec->cec_msg.len = 2;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* system audio mode request */
    case CEC_MESSAGE_SYSTEM_AUDIO_MODE_REQUEST:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | 0xf;
        cec->cec_msg.msg[1] = CEC_MESSAGE_SET_SYSTEM_AUDIO_MODE;
        /* set audio system on */
        if (cec->cec_msg.len > 2)
            cec->cec_msg.msg[2] = 0x01;
        else
            cec->cec_msg.msg[2] = 0x00;
        cec->cec_msg.len = 3;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* give system audio mode status */
    case CEC_MESSAGE_GIVE_SYSTEM_AUDIO_MODE_STATUS:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_SYSTEM_AUDIO_MODE_STATUS;
        cec->cec_msg.msg[2] = 0x01;
        cec->cec_msg.len = 3;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* give audio status */
    case CEC_MESSAGE_GIVE_AUDIO_STATUS:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_REPORT_AUDIO_STATUS;
        cec->cec_msg.msg[2] = 0x50;
        cec->cec_msg.len = 3;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* give osd name */
    case CEC_MESSAGE_GIVE_OSD_NAME:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_SET_OSD_NAME;
        cec->cec_msg.msg[2] = 0x52;
        cec->cec_msg.msg[3] = 0x4b;
        cec->cec_msg.len = 4;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    /* send feature abort */
    case CEC_MESSAGE_GIVE_DEVICE_VENDOR_ID:
    case CEC_MESSAGE_VENDOR_COMMAND_WITH_ID:
        dst = (cec->cec_msg.msg[0] >> 4) & 0xf;
        cec->cec_msg.msg[0] = (cec->la << 4) | dst;
        cec->cec_msg.msg[1] = CEC_MESSAGE_FEATURE_ABORT;
        cec->cec_msg.msg[2] = opcode;
        cec->cec_msg.msg[3] = ABORT_UNRECOGNIZED_MODE;
        cec->cec_msg.len = 4;
        ret = rt_device_control(cec->cec_dev, RK_CEC_CTRL_SEND_MSG, &cec->cec_msg);
        RT_ASSERT(ret == RT_EOK);
        break;
    default:
        break;
    }
}

/*
 **************************************************************************************************
 *
 * rt cec thread.
 *
 **************************************************************************************************
 */
/**
 * rt cec thread.
 */
static void rt_cec_thread(void *p)
{
    rt_err_t ret;
    struct rt_cec_data *cec_data = (struct rt_cec_data *)p;
    uint32_t event;

    cec_data->cec_event = rt_event_create("cec_event", RT_IPC_FLAG_FIFO);
    RT_ASSERT(cec_data->cec_event != RT_NULL);

    ret = rt_device_control(cec_data->cec_dev, RK_CEC_CTRL_SET_EVENT, cec_data->cec_event);
    RT_ASSERT(ret == RT_EOK);

    while (1)
    {
        ret = rt_event_recv(cec_data->cec_event, EVENT_CEC_MSG_RECEIVE | EVENT_CEC_HPD,
                            RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                            RT_WAITING_FOREVER, &event);
        if (ret != RT_EOK)
        {
            /* Reserved... */
        }

        if (event & EVENT_CEC_HPD)
        {
            ret = rt_device_control(cec_data->cec_dev, RK_CEC_CTRL_GET_PHY_ADDR, &cec_data->phy_addr);
            RT_ASSERT(ret == RT_EOK);

            if (cec_data->phy_addr != CEC_PHYS_ADDR_INVALID) {
                cec_data->la = CEC_DEVICE_AUDIO_SYSTEM;
                ret = rt_device_control(cec_data->cec_dev, RK_CEC_CTRL_SET_LOGIC_ADDR, &cec_data->la);
                RT_ASSERT(ret == RT_EOK);
            } else {
                cec_data->la = 0xff;
            }
        }

        if (event & EVENT_CEC_MSG_RECEIVE)
        {
                ret = rt_device_control(cec_data->cec_dev, RK_CEC_CTRL_READ_MSG, &cec_data->cec_msg);
                RT_ASSERT(ret == RT_EOK);
                rt_cec_msg_reply(cec_data);
        }
    }
}

/**
 * cec application init.
 */
int rt_cec_thread_init(void)
{
    static struct rt_cec_data *cec_data;
    rt_thread_t rtt_cec;
    rt_err_t ret;

    cec_data = (struct rt_cec_data *)rt_malloc(sizeof(struct rt_cec_data));
    RT_ASSERT(cec_data != RT_NULL);
    rt_memset((void *)cec_data, 0, sizeof(struct rt_cec_data));

    cec_data->cec_dev = rt_device_find("cec");
    RT_ASSERT(cec_data->cec_dev != RT_NULL);

    ret = rt_device_open(cec_data->cec_dev, RT_DEVICE_FLAG_RDWR);
    RT_ASSERT(ret == RT_EOK);

    rtt_cec = rt_thread_create("cec_app", rt_cec_thread, (void *)cec_data, 2048, 3, 10);
    RT_ASSERT(rtt_cec != RT_NULL);

    rt_thread_startup(rtt_cec);

    return RT_EOK;
}
INIT_APP_EXPORT(rt_cec_thread_init);
