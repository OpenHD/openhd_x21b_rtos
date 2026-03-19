/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        new work func from RTT 5.0.2
**/

#ifndef K_WORK_H__
#define K_WORK_H__

#ifdef __cplusplus
extern "C" {
#endif

extern struct k_work_q k_sys_work_q;

enum
{
    K_WORK_QUEUED   = (1 << 0),       /* Work item pending state */
    K_WORK_DELAYED  = (1 << 1),       /* Work item submitting state */
    K_WORK_RUNNING  = (1 << 2),       /* Work item running state */
};


/* workqueue implementation */
struct k_work_q
{
    rt_list_t      work_list;
    rt_list_t      delayed_list;
    struct k_work *work_current; /* current work */

    struct rt_semaphore     sem;
    struct rt_thread        thread;

    bool                    wq_inited;
    bool                    thread_start;
};

struct k_work
{
    rt_list_t list;

    void (*work_func)(struct k_work *work);
    rt_uint16_t flags;
    rt_uint16_t type;
    struct rt_timer timer;
    struct k_work_q *workqueue;
};

typedef void (*k_work_handler_t)(struct k_work *work);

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

/** Initialize a work queue structure.
 *
 * This must be invoked before starting a work queue structure for the first time.
 * It need not be invoked again on the same work queue structure.
 *
 * @param   queue   the queue structure to be initialized.
 */
void k_work_queue_init(struct k_work_q *queue);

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


struct k_work_sync
{
    char none;
};

#define Z_WORK_LIST_INIT(l)                             {l, l}
#define Z_WORK_INITIALIZER(work, work_handler)          \
        {                                               \
            .list      = Z_WORK_LIST_INIT(&work.list),  \
            .work_func = work_handler,                  \
            .workqueue = RT_NULL,                       \
            .flags     = 0,                             \
            .type      = 0                              \
        }

/**
 * Initialize a statically-defined work item.
 *
 * This macro can be used to initialize a statically-defined workqueue work
 * item, prior to its first use.
 *
 * @param   work            Symbol name for work item object
 * @param   work_handler    Function to invoke each time work item is processed.
 */
#define K_WORK_DEFINE(work, work_handler)               \
        struct k_work work = Z_WORK_INITIALIZER(work, work_handler)


/** Initialize a (non-delayable) work structure.
 *
 * This must be invoked before submitting a work structure for the first time.
 * It need not be invoked again on the same work structure.  It can be
 * re-invoked to change the associated handler, but this must be done when the
 * work item is idle.
 *
 * @param   work        the work structure to be initialized.
 * @param   handler     the handler to be invoked by the work item.
 */
void k_work_init(struct k_work *work, k_work_handler_t handler);

/** Submit a work item to a queue.
 *
 * @param   queue   pointer to the work queue on which the item should run. If
 *                  NULL the queue from the most recent submission will be used.
 * @param   work    pointer to the work item.
 *
 * @retval  0 if work was already submitted to a queue
 * @retval  1 if work was not submitted and has been queued to queue
 * @retval  2 if work was running and has been queued to the queue that was running it
 * @retval  -EBUSY if work submission was rejected because the work item is cancelling; or
 *                 queue is draining; or queue is plugged.
 * @retval  -EINVAL if queue is null and the work item has never been run.
 * @retval  -ENODEV if queue has not been started.
 */
int k_work_submit_to_queue(struct k_work_q *queue, struct k_work *work);

/** Submit a work item to the system queue.
 *
 * @param   work    pointer to the work item.
 *
 * @return  as with k_work_submit_to_queue().
 */
int k_work_submit(struct k_work *work);

/** Wait for last-submitted instance to complete.
 *
 * Resubmissions may occur while waiting, including chained submissions (from
 * within the handler).
 *
 * @note Be careful of caller and work queue thread relative priority.  If
 * this function sleeps it will not return until the work queue thread
 * completes the tasks that allow this thread to resume.
 *
 * @note Behavior is undefined if this function is invoked on work from a
 * work queue running work.
 *
 * @param   work    pointer to the work item.
 * @param   sync    pointer to an opaque item containing state related to the
 *                  pending cancellation. The object must persist until the call returns, and
 *                  be accessible from both the caller thread and the work queue thread.  The
 *                  object must not be used for any other flush or cancel operation until this
 *                  one completes.  On architectures with CONFIG_KERNEL_COHERENCE the object
 *                  must be allocated in coherent memory.
 *
 * @retval  true if call had to wait for completion
 * @retval  false if work was already idle
 */
bool k_work_flush(struct k_work *work, struct k_work_sync *sync);

/** @brief Cancel a work item.
 *
 * This attempts to prevent a pending (non-delayable) work item from being
 * processed by removing it from the work queue.  If the item is being
 * processed, the work item will continue to be processed, but resubmissions
 * are rejected until cancellation completes.
 *
 * If this returns zero cancellation is complete, otherwise something
 * (probably a work queue thread) is still referencing the item.
 *
 * See also k_work_cancel_sync().
 *
 * @param   work    pointer to the work item.
 *
 * @return  the k_work_busy_get() status indicating the state of the item after all
 * cancellation steps performed by this call are completed.
 */
int k_work_cancel(struct k_work *work);


/** A structure used to submit work after a delay. */
struct k_work_delayable 
{
    /* The work item. */
    struct k_work work;

    /* Timeout used to submit work after a delay. */
    k_timeout_t timeout;

    /* The queue to which the work should be submitted. */
    struct k_work_q *queue;
};

#define Z_WORK_DELAYABLE_INITIALIZER(work_del, work_handler)        \
        {                                                           \
            .work =                                                 \
            {                                                       \
                .list      = Z_WORK_LIST_INIT(&work_del.work.list), \
                .work_func = work_handler,                          \
                .workqueue = RT_NULL,                               \
                .flags     = 0,                                     \
                .type      = 0                                      \
            },                                                      \
        }

/**
 * Initialize a statically-defined delayable work item.
 *
 * This macro can be used to initialize a statically-defined delayable
 * work item, prior to its first use. For example, static K_WORK_DELAYABLE_DEFINE(<dwork>, <work_handler>);
 *
 * Note that if the runtime dependencies support initialization with
 * k_work_init_delayable() using that will eliminate the initialized
 * object in ROM that is produced by this macro and copied in at
 * system startup.
 *
 * @param   work            Symbol name for delayable work item object
 * @param   work_handler    Function to invoke each time work item is processed.
 */
#define K_WORK_DELAYABLE_DEFINE(work, work_handler)     \
        struct k_work_delayable work = Z_WORK_DELAYABLE_INITIALIZER(work, work_handler)

/** Cancel delayable work.
 *
 * Similar to k_work_cancel() but for delayable work.  If the work is
 * scheduled or submitted it is canceled.  This function does not wait for the
 * cancellation to complete.
 *
 * @note The work may still be running when this returns.  Use
 * k_work_flush_delayable() or k_work_cancel_delayable_sync() to ensure it is
 * not running.
 *
 * @note Canceling delayable work does not prevent rescheduling it.  It does
 * prevent submitting it until the cancellation completes.
 *
 * @param   dwork   pointer to the delayable work item.
 *
 * @return  the k_work_delayable_busy_get() status indicating the state of the
 *          item after all cancellation steps performed by this call are completed.
 */
int k_work_cancel_delayable(struct k_work_delayable *dwork);

/** Cancel delayable work and wait.
 *
 * Like k_work_cancel_delayable() but waits until the work becomes idle.
 *
 * @note Canceling delayable work does not prevent rescheduling it.  It does
 * prevent submitting it until the cancellation completes.
 *
 * @note Be careful of caller and work queue thread relative priority.  If
 * this function sleeps it will not return until the work queue thread
 * completes the tasks that allow this thread to resume.
 *
 * @note Behavior is undefined if this function is invoked on @p dwork from a
 * work queue running @p dwork.
 *
 * @param   dwork   pointer to the delayable work item.
 * @param   sync    pointer to an opaque item containing state related to the
 *                  pending cancellation.  The object must persist until the call returns, and
 *                  be accessible from both the caller thread and the work queue thread.  The
 *                  object must not be used for any other flush or cancel operation until this
 *                  one completes.  On architectures with CONFIG_KERNEL_COHERENCE the object
 *                  must be allocated in coherent memory.
 *
 * @retval  true if work was not idle (call had to wait for cancellation of a
 *              running handler to complete, or scheduled or submitted operations were
 *              cancelled);
 * @retval  false otherwise
 */
bool k_work_cancel_delayable_sync(struct k_work_delayable *dwork,
                                            struct k_work_sync *sync);

/** Reschedule a work item to a queue after a delay.
 *
 * Unlike k_work_schedule_for_queue() this function can change the deadline of
 * a scheduled work item, and will schedule a work item that is in any state
 * (e.g. is idle, submitted, or running).  This function does not affect
 * ("unsubmit") a work item that has been submitted to a queue.
 *
 * @param   queue   the queue on which the work item should be submitted after the
 * delay.
 * @param   dwork   pointer to the delayable work item.
 * @param   delay   the time to wait before submitting the work item. If
 *                  K_NO_WAIT this is equivalent to k_work_submit_to_queue() after canceling
 *                  any previous scheduled submission.
 *
 * @note If delay is K_NO_WAIT ("no delay") the return values are as with
 * k_work_submit_to_queue().
 *
 * @retval  0 if delay is K_NO_WAIT and work was already on a queue
 * @retval  1 if delay is K_NO_WAIT and work was not submitted but has now been queued
 *              to queue; or delay not K_NO_WAIT and work has been scheduled
 * @retval  2 if delay is K_NO_WAIT and work was running and has been queued
 *              to the queue that was running it
 * @retval  -EBUSY if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 * @retval  -EINVAL if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 * @retval  -ENODEV if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 */
int k_work_reschedule_for_queue(struct k_work_q *queue,
                                          struct k_work_delayable *dwork,
                                          k_timeout_t delay);

/** Reschedule a work item to the system work queue after a delay.
 *
 * This is a thin wrapper around k_work_reschedule_for_queue(), with all the
 * API characteristics of that function.
 *
 * @param   dwork   pointer to the delayable work item.
 * @param   delay   the time to wait before submitting the work item.
 *
 * @return  as with k_work_reschedule_for_queue().
 */
int k_work_reschedule(struct k_work_delayable *dwork, k_timeout_t delay);

/** Submit an idle work item to the system work queue after a delay.
 *
 * This is a thin wrapper around k_work_schedule_for_queue(), with all the API
 * characteristics of that function.
 *
 * @param   dwork   pointer to the delayable work item.
 * @param   delay   the time to wait before submitting the work item.  If
 *                  K_NO_WAIT this is equivalent to k_work_submit_to_queue().
 *
 * @return  as with k_work_schedule_for_queue().
 */
int k_work_schedule(struct k_work_delayable *dwork, k_timeout_t delay);

/** Submit an idle work item to a queue after a delay.
 *
 * Unlike k_work_reschedule_for_queue() this is a no-op if the work item is
 * already scheduled or submitted, even if delay is K_NO_WAIT.
 *
 * @param   queue   the queue on which the work item should be submitted after the delay.
 * @param   dwork   pointer to the delayable work item.
 * @param   delay   the time to wait before submitting the work item. If K_NO_WAIT and 
                    the work is not pending this is equivalent to k_work_submit_to_queue().
 *
 * @retval  0 if work was already scheduled or submitted.
 * @retval  1 if work has been scheduled.
 * @retval  -EBUSY if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 * @retval  -EINVAL if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 * @retval  -ENODEV if delay is K_NO_WAIT and k_work_submit_to_queue() fails with this code.
 */
int k_work_schedule_for_queue(struct k_work_q *queue,
                                       struct k_work_delayable *dwork,
                                       k_timeout_t delay);

/** Access the thread that animates a work queue.
 *
 * This is necessary to grant a work queue thread access to things the work
 * items it will process are expected to use.
 *
 * @param   queue   pointer to the queue structure.
 *
 * @return  the thread associated with the work queue.
 */
k_tid_t k_work_queue_thread_get(struct k_work_q *queue);

/** Initialize a delayable work structure.
 *
 * This must be invoked before scheduling a delayable work structure for the
 * first time.  It need not be invoked again on the same work structure.  It
 * can be re-invoked to change the associated handler, but this must be done
 * when the work item is idle.
 *
 * @param   dwork       the delayable work structure to be initialized.
 * @param   handler     the handler to be invoked by the work item.
 */
void k_work_init_delayable(struct k_work_delayable *dwork, k_work_handler_t handler);

/**
 * Get the parent delayable work structure from a work pointer.
 *
 * This function is necessary when a k_work_handler_t function is passed to
 * k_work_schedule_for_queue() and the handler needs to access data from the
 * container of the containing `k_work_delayable`.
 *
 * @param   work    Address passed to the work handler
 *
 * @return  Address of the containing k_work_delayable structure.
 */
struct k_work_delayable *k_work_delayable_from_work(struct k_work *work);

/** Get the number of ticks until a scheduled delayable work will be submitted.
 *
 * @note This is a live snapshot of state, which may change before the result
 * can be inspected.  Use locks where appropriate.
 *
 * @param   dwork   pointer to the delayable work item.
 *
 * @return  the number of ticks until the timer that will schedule the work
 *          item will expire, or zero if the item is not scheduled.
 */
uint32_t k_work_delayable_remaining_get(const struct k_work_delayable *dwork);

/** Test whether a delayed work item is currently pending.
 *
 * Wrapper to determine whether a delayed work item is in a non-idle state.
 *
 * @note This is a live snapshot of state, which may change before the result
 * can be inspected.  Use locks where appropriate.
 *
 * @param   dwork   pointer to the delayable work item.
 *
 * @return  true if and only if k_work_delayable_busy_get() returns a non-zero value.
 */
bool k_work_delayable_is_pending( const struct k_work_delayable *dwork);

bool k_work_is_pending(const struct k_work *work);

/** @brief Busy state flags from the work item.
 *
 * A zero return value indicates the work item appears to be idle.
 *
 * @note This is a live snapshot of state, which may change before the result
 * is checked.  Use locks where appropriate.
 *
 * @funcprops \isr_ok
 *
 * @param work pointer to the work item.
 *
 * @return a mask of flags K_WORK_DELAYED, K_WORK_QUEUED,
 * K_WORK_RUNNING, K_WORK_CANCELING, and K_WORK_FLUSHING.
 */
int k_work_busy_get(const struct k_work *work);


/** Busy state flags from the delayable work item.
 *
 * @note This is a live snapshot of state, which may change before the result
 * can be inspected.  Use locks where appropriate.
 *
 * @param   dwork   pointer to the delayable work item.
 *
 * @return  a mask of flags K_WORK_DELAYED, K_WORK_QUEUED, K_WORK_RUNNING,
 *          K_WORK_CANCELING, and K_WORK_FLUSHING.  A zero return value indicates the
 *          work item appears to be idle.
 */
int k_work_delayable_busy_get(const struct k_work_delayable *dwork);

//This function was added to modify the k_sys_work_q thread priority by zx in 20240926
void k_work_sys_thread_priority_set(rt_uint8_t priority);
#endif
