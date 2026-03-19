/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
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
#include <zephyr/sys/dlist.h>

#ifdef __cplusplus
extern "C" {
#endif

/* public - values for k_poll_event.state bitfield */
#define K_POLL_STATE_NOT_READY              (1 << 0)
#define K_POLL_STATE_SIGNALED               (1 << 1)
#define K_POLL_STATE_SEM_AVAILABLE          (1 << 2)
#define K_POLL_STATE_FIFO_DATA_AVAILABLE    (1 << 3)
#define K_POLL_STATE_CANCELLED              (1 << 4)

/* public - values for k_poll_event.type bitfield */
#define K_POLL_TYPE_IGNORE                  K_POLL_STATE_NOT_READY
#define K_POLL_TYPE_SIGNAL                  K_POLL_STATE_SIGNALED
#define K_POLL_TYPE_SEM_AVAILABLE           K_POLL_STATE_SEM_AVAILABLE
#define K_POLL_TYPE_FIFO_DATA_AVAILABLE     K_POLL_STATE_FIFO_DATA_AVAILABLE
#define K_POLL_TYPE_CANCELLED               K_POLL_STATE_CANCELLED

#define K_POLL_MODE_NOTIFY_ONLY             0

/* public - poll signal object */
struct k_poll_signal {
    /**
     * 1 if the event has been signaled, 0 otherwise. Stays set to 1 until
     * user resets it to 0.
     */
    unsigned int                        signaled;

    struct k_poll_event                 *signal_event;
};

#define K_POLL_SIGNAL_INITIALIZER(obj)                      \
        {                                                   \
            .signal_event = RT_NULL,                        \
            .signaled = 0,                                  \
        }

/**
 * Poll Event
 */
struct k_poll_event {
    /** optional user-specified tag, opaque, untouched by the API */
    uint32_t tag;

    /** bitfield of event types (bitwise-ORed K_POLL_TYPE_xxx values) */
    uint32_t type;

    /** bitfield of event states (bitwise-ORed K_POLL_STATE_xxx values) */
    uint32_t state;

    /** per-type data */
    union {
        void                    *obj;
        struct k_poll_signal    *signal;
        struct k_sem            *sem;
        struct k_fifo           *fifo;
    };
};

void k_send_event(rt_uint32_t type);

/**
 * Initialize one struct k_poll_event instance
 *
 * After this routine is called on a poll event, the event it ready to be
 * placed in an event array to be passed to k_poll().
 *
 * @param   event   The event to initialize.
 * @param   type    A bitfield of the types of event, from the K_POLL_TYPE_xxx
 *                  values. Only values that apply to the same object being polled
 *                  can be used together. Choosing K_POLL_TYPE_IGNORE disables the event.
 * @param   mode    Future. Use K_POLL_MODE_NOTIFY_ONLY.
 * @param   obj     Kernel object or poll signal.
 */
void k_poll_event_init(struct k_poll_event *event, uint32_t type, int mode, void *obj);

/**
 * Wait for one or many of multiple poll events to occur
 *
 * This routine allows a thread to wait concurrently for one or many of
 * multiple poll events to have occurred. Such events can be a kernel object
 * being available, like a semaphore, or a poll signal event.
 *
 * When an event notifies that a kernel object is available, the kernel object
 * is not "given" to the thread calling k_poll(): it merely signals the fact
 * that the object was available when the k_poll() call was in effect. Also,
 * all threads trying to acquire an object the regular way, i.e. by pending on
 * the object, have precedence over the thread polling on the object. This
 * means that the polling thread will never get the poll event on an object
 * until the object becomes available and its pend queue is empty. For this
 * reason, the k_poll() call is more effective when the objects being polled
 * only have one thread, the polling thread, trying to acquire them.
 *
 * When k_poll() returns 0, the caller should loop on all the events that were
 * passed to k_poll() and check the state field for the values that were
 * expected and take the associated actions.
 *
 * Before being reused for another call to k_poll(), the user has to reset the
 * state field to K_POLL_STATE_NOT_READY.
 *
 * @param   events      An array of events to be polled for.
 * @param   num_events  The number of events in the array.
 * @param   timeout     Waiting period for an event to be ready,
 *                      or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @retval  0           One or more events are ready.
 * @retval  -EAGAIN     Waiting period timed out.
 * @retval  -EINTR      Polling has been interrupted, e.g. with
 *                      k_queue_cancel_wait(). All output events are still set and valid,
 *                      cancelled event(s) will be set to K_POLL_STATE_CANCELLED. In other
 *                      words, -EINTR status means that at least one of output events is
 *                      K_POLL_STATE_CANCELLED.
 * @retval  -ENOMEM     Thread resource pool insufficient memory (user mode only)
 * @retval  -EINVAL     Bad parameters (user mode only)
 */
int k_poll(struct k_poll_event *events, int num_events, k_timeout_t timeout);

/**
 * Initialize a poll signal object.
 *
 * Ready a poll signal object to be signaled via k_poll_signal_raise().
 *
 * @param   sig         A poll signal.
 */
void k_poll_signal_init(struct k_poll_signal *sig);

/**
 * Signal a poll signal object.
 *
 * This routine makes ready a poll signal, which is basically a poll event of
 * type K_POLL_TYPE_SIGNAL. If a thread was polling on that event, it will be
 * made ready to run. A @a result value can be specified.
 *
 * The poll signal contains a 'signaled' field that, when set by
 * k_poll_signal_raise(), stays set until the user sets it back to 0 with
 * k_poll_signal_reset(). It thus has to be reset by the user before being
 * passed again to k_poll() or k_poll() will consider it being signaled, and
 * will return immediately.
 *
 * @note The result is stored and the 'signaled' field is set even if
 * this function returns an error indicating that an expiring poll was
 * not notified.  The next k_poll() will detect the missed raise.
 *
 * @param   sig         A poll signal.
 * @param   result      The value to store in the result field of the signal.
 *
 * @retval  0           The signal was delivered successfully.
 * @retval  -EAGAIN     The polling thread's timeout is in the process of expiring.
 */
int k_poll_signal_raise(struct k_poll_signal *sig, int result);

#endif
