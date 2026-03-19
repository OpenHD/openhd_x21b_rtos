/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2025-05-28     zhangxing    Initial version
**/

#ifndef K_WORK_H__
#define K_WORK_H__

#include <zephyr/kernel.h>

#include <pthread.h>
#include <stdbool.h>
#include <sys/queue.h>
#include <time.h>
#include <errno.h>


typedef struct k_work_sync { void *sync; }          k_work_sync_t;

typedef enum
{
    K_WORK_IDLE,
    K_WORK_QUEUED,
    K_WORK_DELAYED,
    K_WORK_RUNNING,
    K_WORK_CANCELED
} work_state_t;

// 工作队列结构
struct k_work_q
{
    struct k_thread thread;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    bool running;
    LIST_HEAD(work_list, k_work) queue;
    LIST_HEAD(delayed_list, k_work) delayed_queue;
    char name[32];
};


struct k_work
{
    void (*work_func)(struct k_work *work);
    work_state_t state;
    struct k_work_q *queue;
    LIST_ENTRY(k_work) link;
    int count;
};


struct k_work_delayable
{
    struct k_work work;
    struct timespec expiry;
    struct timespec period;
    k_timeout_t last_delay; // 上次设置的延迟时间
    struct k_work_q *queue;
};

/** A structure holding optional configuration items for a work queue.
 *
 * This structure, and values it references, are not retained by
 * k_work_queue_start().
 */
struct k_work_queue_config {
    /** The name to be given to the work queue thread.
     *
     * If left null the thread will not have a name.
     */
    const char *name;
};

#define work_to_delayable(work_ptr)                 \
    ((struct k_work_delayable *)((char *)(work_ptr) - offsetof(struct k_work_delayable, work)))

#define Z_WORK_LIST_INIT(l)                             {l, l}
#define Z_WORK_INITIALIZER(work, work_handler)              \
    {                                                       \
        .work_func = (work_handler),                        \
        .state = K_WORK_IDLE,                               \
        .queue = NULL,                                      \
        .link = Z_WORK_LIST_INIT(&work.link)                \
    }

#define K_WORK_INITIALIZER(work_handler)                    \
    {                                                       \
        .work_func = (work_handler),                        \
        .state = K_WORK_IDLE,                               \
        .queue = NULL,                                      \
        .link = { NULL, NULL }                              \
    }

#define K_WORK_DEFINE(name, handler)                        \
    struct k_work name;                                     \
    static void name##__init__(void)                        \
    {                                                       \
        k_work_init(&name, handler);                        \
    }                                                       \
    SYS_INIT(name##__init__, 0, CONFIG_WORK_INIT_PRIORITY);

#define Z_WORK_DELAYABLE_INITIALIZER(work_del, work_handler)    \
    {                                                           \
        .work = K_WORK_INITIALIZER(work_handler),               \
        .queue = NULL,                                          \
        .expiry = {0},                                          \
        .period = {0},                                          \
        .last_delay = K_NO_WAIT                                 \
    }

#define K_WORK_DELAYABLE_DEFINE(name, handler)                  \
    struct k_work_delayable name;                               \
    static void name##__init__(void)                            \
    {                                                           \
        k_work_init_delayable(&name, handler);                  \
    }                                                           \
    SYS_INIT(name##__init__, 0, CONFIG_WORK_INIT_PRIORITY);

void k_work_init(struct k_work *work, void (*handler)(struct k_work *work));
void k_work_init_delayable(struct k_work_delayable *dwork, void (*handler)(struct k_work *work));
void k_work_queue_init(struct k_work_q *work_q);

/** Initialize a work queue.
 *
 * This configures the work queue thread and starts it running. The function
 * should not be re-invoked on a queue.
 *
 * @param   queue       pointer to the queue structure. It must be initialized in
                        zeroed/bss memory or with k_work_queue_init before use.
 * @param   stack       pointer to the work thread stack area.
 * @param   stack_size  size of the the work thread stack area, in bytes.
 * @param   prio        initial thread priority
 * @param   cfg         optional additional configuration parameters.  Pass
 *                      NULL if not required, to use the defaults documented in
 *                      k_work_queue_config.
 */
void k_work_queue_start(struct k_work_q *queue,
            char *stack, size_t stack_size,
            int prio, const struct k_work_queue_config *cfg);


int k_work_submit_to_queue(struct k_work_q *work_q, struct k_work *work);
int k_work_submit(struct k_work *work);

bool k_work_is_pending(const struct k_work *work);
work_state_t k_work_busy_get(const struct k_work *work);
work_state_t k_work_delayable_busy_get(const struct k_work_delayable *dwork);

struct k_work_delayable *k_work_delayable_from_work(struct k_work *work);

int k_work_schedule_for_queue(struct k_work_q *work_q, struct k_work_delayable *dwork, k_timeout_t delay);
int k_work_schedule(struct k_work_delayable *dwork, k_timeout_t delay);

int k_work_reschedule_for_queue(struct k_work_q *work_q, struct k_work_delayable *dwork, k_timeout_t delay);
int k_work_reschedule(struct k_work_delayable *dwork, k_timeout_t delay);

int k_work_cancel_delayable(struct k_work_delayable *dwork);
int k_work_cancel_delayable_sync(struct k_work_delayable *dwork, struct k_work_sync *sync);
int k_work_cancel(struct k_work *work);

int k_work_flush(struct k_work *work, struct k_work_sync *sync);
int k_work_flush_delayable(struct k_work_delayable *dwork, struct k_work_sync *sync);

k_tid_t k_work_queue_thread_get(struct k_work_q *work_q);
uint32_t k_work_delayable_remaining_get(const struct k_work_delayable *dwork);
bool k_work_delayable_is_pending(const struct k_work_delayable *dwork);

extern struct k_work_q k_sys_work_q;

#endif
