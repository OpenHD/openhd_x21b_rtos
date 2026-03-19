/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef K_TIME_H__
#define K_TIME_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MSEC_PER_SEC
#define MSEC_PER_SEC                    1000U
#endif
#define USEC_PER_MSEC                   1000U
#define USEC_PER_SEC                    ((USEC_PER_MSEC) * (MSEC_PER_SEC))

#define SYS_FOREVER_MS                  0

/**
 * Generate timeout delay from seconds.
 *
 * This macro generates a timeout delay that instructs a kernel API
 * to wait up to s seconds to perform the requested operation.
 *
 * @param   s   Duration in seconds.
 *
 * @return  Timeout delay value.
 */
//#define K_SECONDS(s)                    (s * OS_TICK_PER_SECOND)

/**
 * @brief Generate timeout delay from hours.
 *
 * This macro generates a timeout delay that instructs a kernel API
 * to wait up to @a h hours to perform the requested operation.
 *
 * @param h Duration in hours.
 *
 * @return Timeout delay value.
 */
#define K_HOURS(h)                      K_SECONDS((h) * 60 * 60)

/**
 * Generate timeout delay from milliseconds.
 *
 * This macro generates a timeout delay that instructs a kernel API
 * to wait up to ms milliseconds to perform the requested operation.
 *
 * @param   ms  Duration in milliseconds.
 *
 * @return  Timeout delay value.
 */
//#define K_MSEC(ms)                      (ms * (MSEC_PER_SEC / OS_TICK_PER_SECOND))

/**
 * Generate timeout delay from microseconds.
 *
 * This macro generates a timeout delay that instructs a kernel API
 * to wait up to t microseconds to perform the requested operation.
 * Note that timer precision is limited to the tick rate, not the
 * requested value.
 *
 * @param   t   Duration in microseconds.
 *
 * @return  Timeout delay value.
 */
#define K_USEC(us)                      K_MSEC((us) / USEC_PER_MSEC)

#define K_TIMEOUT_EQ(a, b)              ((a.ticks) == (b.ticks))

/** Convert ticks to milliseconds. 32 bits. Truncates.
 *
 * Converts time values in ticks to milliseconds.
 * Computes result in 32 bit precision.
 * Truncates to the next lowest output unit.
 *
 * @param   t   Source time in ticks. uint64_t
 *
 * @return  The converted time value in milliseconds. uint32_t
 */
#define k_ticks_to_ms_floor32(t)        (t * (MSEC_PER_SEC / OS_TICK_PER_SECOND))

/**
 * Get system uptime.
 *
 * This routine returns the elapsed time since the system booted, in milliseconds.
 *
 * @note
 *    While this function returns time in milliseconds, it does
 *    not mean it has millisecond resolution. The actual resolution depends on
 *    @kconfig{CONFIG_SYS_CLOCK_TICKS_PER_SEC} config option.
 *
 * @return      Current uptime in milliseconds.
 */
int64_t k_uptime_get(void);

int32_t k_uptime_get_32(void);

/**
 * Get system uptime, in system ticks.
 *
 * This routine returns the elapsed time since the system booted, in
 * ticks, which is the fundamental unit of resolution of kernel timekeeping.
 *
 * @return  Current uptime in ticks.
 */
int64_t k_uptime_ticks(void);

/**
 * @brief Get elapsed time.
 *
 * This routine computes the elapsed time between the current system uptime
 * and an earlier reference time, in milliseconds.
 *
 * @param reftime Pointer to a reference time, which is updated to the current
 *                uptime upon return.
 *
 * @return Elapsed time.
 */
int64_t k_uptime_delta(int64_t *reftime);


/**
 * Read the hardware clock.
 *
 * This routine returns the current time, as measured by the system's hardware
 * clock.
 *
 * @return  Current hardware clock up-counter (in cycles).
 */
uint32_t k_cycle_get_32(void);


/** Convert hardware cycles to nanoseconds. 64 bits. Truncates.
 *
 * Converts time values in hardware cycles to nanoseconds.
 * Computes result in 64 bit precision.
 * Truncates to the next lowest output unit.
 *
 * @param   cycles  Source time in hardware cycles. uint64_t
 *
 * @return  The converted time value in nanoseconds. uint64_t
 */
uint64_t k_cyc_to_ns_floor64(uint64_t cycles);

/** Convert ticks to microseconds. 64 bits. Round nearest.
 *
 * Converts time values in ticks to microseconds.
 * Computes result in 64 bit precision.
 * Rounds to the nearest output unit.
 *
 * @param   ticks   Source time in ticks. uint64_t
 *
 * @return  The converted time value in microseconds. uint64_t
 */
uint64_t  k_ticks_to_us_near64(uint64_t        ticks);

#if 0
/**
 * @brief Statically define and initialize a timer.
 *
 * The timer can be accessed outside the module where it is defined using:
 *
 * @code extern struct k_timer <name>; @endcode
 *
 * @param name Name of the timer variable.
 * @param expiry_fn Function to invoke each time the timer expires.
 * @param stop_fn   Function to invoke if the timer is stopped while running.
 */
extern void *timer_fn;
#define K_TIMER_DEFINE(name, expiry_fn, stop_fn)    \
    static struct k_timer name;                     \
    void *timer_fn = expiry_fn;

/**
 * @brief Start a timer.
 *
 * This routine starts a timer, and resets its status to zero. The timer
 * begins counting down using the specified duration and period values.
 *
 * Attempting to start a timer that is already running is permitted.
 * The timer's status is reset to zero and the timer begins counting down
 * using the new duration and period values.
 *
 * @param timer     Address of timer.
 * @param duration  Initial timer duration.
 * @param period    Timer period.
 */
void k_timer_start(struct k_timer *timer, k_timeout_t duration, k_timeout_t period);
#endif

#endif
