/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef K_POLL_H__
#define K_POLL_H__

#include <zephyr/kernel.h>
#include <sys/eventfd.h>

// 事件状态定义
#define K_POLL_STATE_NOT_READY              (1 << 0)
#define K_POLL_STATE_FIFO_DATA_AVAILABLE    (1 << 1)
#define K_POLL_STATE_CANCELLED              (1 << 2)

// 事件类型定义
#define K_POLL_TYPE_IGNORE                  K_POLL_STATE_NOT_READY
#define K_POLL_TYPE_FIFO_DATA_AVAILABLE     K_POLL_STATE_FIFO_DATA_AVAILABLE
#define K_POLL_TYPE_CANCELLED               K_POLL_STATE_CANCELLED

#define K_POLL_MODE_NOTIFY_ONLY             0

// 事件结构体
struct k_poll_event
{ 
    int type;   // 事件类型
    int state;  // 事件状态
    struct k_fifo *fifo; // 关联的FIFO
};

// 事件初始化函数
void k_poll_event_init(struct k_poll_event *event,uint32_t type, int mode, void *obj);

// 轮询函数
int k_poll(struct k_poll_event *events, int num_events, k_timeout_t timeout);

#endif // K_POLL_H
