/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef K_THREAD_H__
#define K_THREAD_H__

#include <zephyr/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*k_thread_entry_t)(void *p1, void *p2, void *p3);

/**
 * Define a toplevel kernel stack memory region
 *
 * This defines a region of memory for use as a thread stack, for threads
 * that exclusively run in supervisor mode. This is also suitable for
 * declaring special stacks for interrupt or exception handling.
 *
 * @param   sym     Thread stack symbol name
 * @param   size    Size of the stack memory region
 */
#define K_KERNEL_STACK_DEFINE(sym, size)    char sym[size]
#define K_KERNEL_STACK_SIZEOF(sym)          sizeof(sym)

#define K_THREAD_STACK_DEFINE               K_KERNEL_STACK_DEFINE
#define K_THREAD_STACK_SIZEOF               K_KERNEL_STACK_SIZEOF

#define K_KERNEL_STACK_MEMBER               K_KERNEL_STACK_DEFINE

// adjust according to linux thread priority, for linux, big prio with higher priority
#define BT_PRIO_BASE                        90
#define CONFIG_BT_SYS_WORKQ_PRIO            12
#define K_PRIO_COOP(x)                      (BT_PRIO_BASE - x)
#define K_PRIO_PREEMPT(x)                   (BT_PRIO_BASE - x)

#define THREAD_CTRL_CHANGE_PRIORITY         0x02    //Change thread priority.

typedef enum {
    K_THREAD_RUNNING      = 'R',  // TASK_RUNNING
    K_THREAD_INTERRUPTIBLE = 'S',  // TASK_INTERRUPTIBLE
    K_THREAD_UNINTERRUPTIBLE = 'D', // TASK_UNINTERRUPTIBLE
    K_THREAD_STOPPED      = 'T',  // __TASK_STOPPED
    K_THREAD_TRACED       = 'T',  // __TASK_TRACED
    K_THREAD_ZOMBIE       = 'Z',  // EXIT_ZOMBIE
    K_THREAD_DEAD         = 'X',  // EXIT_DEAD
    K_THREAD_WAKEKILL     = 'K',  // TASK_WAKEKILL
    K_THREAD_WAKING       = 'W',  // TASK_WAKING
    K_THREAD_PARKED       = 'P',  // TASK_PARKED
    K_THREAD_UNKNOWN      = '?',  // TASK_UNKNOWN
} k_thread_state_t;


/**
 * Create a thread.
 *
 * This routine initializes a thread, then schedules it for execution.
 *
 * The new thread may be scheduled for immediate execution or a delayed start.
 * If the newly spawned thread does not have a delayed start the kernel
 * scheduler may preempt the current thread to allow the new thread to
 * execute.
 *
 * Thread options are architecture-specific, and can include K_ESSENTIAL,
 * K_FP_REGS, and K_SSE_REGS. Multiple options may be specified by separating
 * them using "|" (the logical OR operator).
 *
 * Stack objects passed to this function must be originally defined with
 * either of these macros in order to be portable:
 *
 * - K_THREAD_STACK_DEFINE() - For stacks that may support either user or
 *   supervisor threads.
 * - K_KERNEL_STACK_DEFINE() - For stacks that may support supervisor
 *   threads only. These stacks use less memory if CONFIG_USERSPACE is
 *   enabled.
 *
 * The stack_size parameter has constraints. It must either be:
 *
 * - The original size value passed to K_THREAD_STACK_DEFINE() or
 *   K_KERNEL_STACK_DEFINE()
 * - The return value of K_THREAD_STACK_SIZEOF(stack) if the stack was
 *   defined with K_THREAD_STACK_DEFINE()
 * - The return value of K_KERNEL_STACK_SIZEOF(stack) if the stack was
 *   defined with K_KERNEL_STACK_DEFINE().
 *
 * Using other values, or sizeof(stack) may produce undefined behavior.
 *
 * @param   new_thread  Pointer to uninitialized struct k_thread
 * @param   stack       Pointer to the stack space.
 * @param   stack_size  Stack size in bytes.
 * @param   entry       Thread entry function.
 * @param   p1 1st      entry point parameter.
 * @param   p2 2nd      entry point parameter.
 * @param   p3 3rd      entry point parameter.
 * @param   prio T      hread priority.
 * @param   options     Thread options.
 * @param   delay       Scheduling delay, or K_NO_WAIT (for no delay).
 *
 * @return  ID of new thread.
 */
k_tid_t k_thread_create(struct k_thread *new_thread,
                            char *stack,
                            size_t stack_size,
                            k_thread_entry_t entry,
                            void *p1, void *p2, void *p3,
                            int prio, uint32_t options, k_timeout_t delay);

#define K_THREAD_DEFINE(name, stack_size, entry,                            \
                        p1, p2, p3, prio, options, delay)                   \
        static k_tid_t name;                                                \
        static void name##__init__(void)                                    \
        {                                                                   \
            return k_thread_create(name, NULL, stack_size, entry, p1, p2,   \
                                   p3, prio, options, delay)                \
        }                                                                   \
        SYS_INIT(name##__init__, 0, CONFIG_THREAD_INIT_PRIORITY);

/**
 * Start an inactive thread
 *
 * If a thread was created with K_FOREVER in the delay parameter, it will
 * not be added to the scheduling queue until this function is called
 * on it.
 *
 * @param thread thread to start
 */
void k_thread_start(k_tid_t thread);


/**
 * Query thread ID of the current thread.
 *
 * This unconditionally queries the kernel via a system call.
 *
 * @note Use k_current_get() unless absolutely sure this is necessary.
 *       This should only be used directly where the thread local
 *       variable cannot be used or may contain invalid values
 *       if thread local storage (TLS) is enabled. If TLS is not
 *       enabled, this is the same as k_current_get().
 *
 * @return  ID of current thread.
 */
k_tid_t k_current_get(void);

/**
 * Set current thread name
 *
 * Set the name of the thread to be used when @kconfig{CONFIG_THREAD_MONITOR}
 * is enabled for tracing and debugging.
 *
 * @param   thread  Thread to set name, or NULL to set the current thread
 * @param   str     Name string
 * @retval  0       on success
 * @retval  -EFAULT Memory access error with supplied string
 * @retval  -ENOSYS Thread name configuration option not enabled
 * @retval  -EINVAL Thread name too long
 */
int k_thread_name_set(k_tid_t thread, const char *str);

/**
 * Abort a thread.
 *
 * This routine permanently stops execution of @a thread. The thread is taken
 * off all kernel queues it is part of (i.e. the ready queue, the timeout
 * queue, or a kernel object wait queue). However, any kernel resources the
 * thread might currently own (such as mutexes or memory blocks) are not
 * released. It is the responsibility of the caller of this routine to ensure
 * all necessary cleanup is performed.
 *
 * After k_thread_abort() returns, the thread is guaranteed not to be
 * running or to become runnable anywhere on the system.  Normally
 * this is done via blocking the caller (in the same manner as
 * k_thread_join()), but in interrupt context on SMP systems the
 * implementation is required to spin for threads that are running on
 * other CPUs.
 *
 * @param   thread  ID of thread to abort.
 */
void k_thread_abort(k_tid_t thread);

/**
 * Yield the current thread.
 *
 * This routine causes the current thread to yield execution to another
 * thread of the same or higher priority. If there are no other ready threads
 * of the same or higher priority, the routine returns immediately.
 */
void k_yield(void);

/**
 * Put the current thread to sleep.
 *
 * This routine puts the current thread to sleep for duration,
 * specified as a k_timeout_t object.
 *
 * @note if timeout is set to K_FOREVER then the thread is suspended.
 *
 * @param   timeout     Desired duration of sleep.
 *
 * @return  Zero if the requested time has elapsed or if the thread was woken up
 *              by the k_wakeup call, the time left to sleep rounded up to the nearest
 *              millisecond.
 */
void k_sleep(k_timeout_t timeout);
void k_delay(k_timeout_t timeout);

/**
 * Determine if code is running at interrupt level.
 *
 * This routine allows the caller to customize its actions, depending on
 * whether it is a thread or an ISR.
 *
 * @return  false if invoked by a thread.
 * @return  true if invoked by an ISR.
 */
bool k_is_in_isr(void);

/**
 * Lock the scheduler.
 *
 * This routine prevents the current thread from being preempted by another
 * thread by instructing the scheduler to treat it as a cooperative thread.
 * If the thread subsequently performs an operation that makes it unready,
 * it will be context switched out in the normal manner. When the thread
 * again becomes the current thread, its non-preemptible status is maintained.
 *
 * This routine can be called recursively.
 *
 * Owing to clever implementation details, scheduler locks are
 * extremely fast for non-userspace threads (just one byte
 * inc/decrement in the thread struct).
 *
 * @note This works by elevating the thread priority temporarily to a
 * cooperative priority, allowing cheap synchronization vs. other
 * preemptible or cooperative threads running on the current CPU.  It
 * does not prevent preemption or asynchrony of other types.  It does
 * not prevent threads from running on other CPUs when CONFIG_SMP=y.
 * It does not prevent interrupts from happening, nor does it prevent
 * threads with MetaIRQ priorities from preempting the current thread.
 * In general this is a historical API not well-suited to modern
 * applications, use with care.
 */
void k_sched_lock(void);

/**
 * Unlock the scheduler.
 *
 * This routine reverses the effect of a previous call to k_sched_lock().
 * A thread must call the routine once for each time it called k_sched_lock()
 * before the thread becomes preemptible.
 */
void k_sched_unlock(void);

/**
 * Control a thread's behavior or state.
 *
 * This routine allows modifying various properties of a thread at runtime,
 * such as changing its priority, suspending/resuming execution, or querying
 * its current state. The specific action depends on the provided command.
 *
 * @param thread   Thread ID (k_tid_t) of the target thread to control.
 *                 Use NULL to refer to the current thread in some cases.
 * @param cmd      Control command specifying the operation to perform.
 *                 Common values include:
 *                 - THREAD_CTRL_CHANGE_PRIORITY: Change thread priority.
 * @param arg      Command-specific argument. For example:
 *                 - For THREAD_CTRL_CHANGE_PRIORITY: Pointer to int.
 *
 * @return 0 on success, negative error code on failure.
 *         Possible error codes include:
 *         - -EINVAL: Invalid command or argument.
 *         - -ESRCH:  Thread not found.
 *         - -EPERM:  Permission denied to control the thread.
 *         - -EBUSY:  Thread cannot be modified in its current state.
 *
 * @note Each command may have specific requirements for the 'arg' parameter.
 *       Refer to the documentation for individual commands for details.
 * @note Thread state changes (e.g., suspension) may not take effect immediately
 *       if the thread is in a critical section protected by locks.
 */
int k_thread_control(k_tid_t thread, int cmd, void *arg);

k_thread_state_t k_thread_get_state(struct k_thread* thread);


extern int pthread_setname_np(pthread_t thread, const char *name);

#endif
