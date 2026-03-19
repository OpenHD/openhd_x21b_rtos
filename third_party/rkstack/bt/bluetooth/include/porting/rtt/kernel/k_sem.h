/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef K_SEM_H__
#define K_SEM_H__

#include <zephyr/kernel.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SEM_INIITED_FLAG                0x1234ABCD
#define MUTEX_INIITED_FLAG              0x1

struct k_sem
{
    struct os_sem                       sem;
    struct k_poll_event                 *sem_event;
    unsigned int                        limit;
    unsigned int                        inited;
};


#define K_SEM_MAX_LIMIT         0xFFFFFFFFU

/**
 * Statically define and initialize a semaphore.
 *
 * The semaphore can be accessed outside the module where it is defined using:
 *
 * @param   name              Name of the semaphore.
 * @param   initial_count     Initial semaphore count.
 * @param   count_limit       Maximum permitted semaphore count.
 */
#define K_SEM_DEFINE(name, initial_count, count_limit)                                  \
        struct k_sem name;                                                              \
        static int name##__init__(void)                                                 \
        {                                                                               \
            name.limit = count_limit;                                                   \
            name.sem_event =  RT_NULL;                                                  \
            name.inited =  SEM_INIITED_FLAG;                                            \
            return rt_sem_init(&name.sem, "bt sem", initial_count, RT_IPC_FLAG_FIFO);   \
        }                                                                               \
        SYS_INIT(name##__init__, 0, 0);

/**
 *Initialize a semaphore.
 *
 * This routine initializes a semaphore object, prior to its first use.
 *
 * @param   sem             Address of the semaphore.
 * @param   initial_count   Initial semaphore count.
 * @param   limit           Maximum permitted semaphore count. see K_SEM_MAX_LIMIT
 *
 * @retval  0               Semaphore created successfully
 * @retval  -EINVAL         Invalid values
 *
 */
int k_sem_init(struct k_sem *sem, unsigned int initial_count, unsigned int limit);

/**
 * Take a semaphore.
 *
 * This routine takes sem.
 *
 * @note, timeout must be set to K_NO_WAIT if called from ISR.
 *
 * @param   sem         Address of the semaphore.
 * @param   timeout     Waiting period to take the semaphore,
 *                      or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @retval  0           Semaphore taken.
 * @retval -EBUSY       Returned without waiting.
 * @retval -EAGAIN      Waiting period timed out, or the semaphore was reset during the waiting period.
 */
int k_sem_take(struct k_sem *sem, k_timeout_t timeout);

void k_sem_detach(struct k_sem *sem);

/**
 * Give a semaphore.
 *
 * This routine gives sem, unless the semaphore is already at its maximum permitted count.
 *
 * @param   sem         Address of the semaphore.
 */
void k_sem_give(struct k_sem *sem);

/**
 * Resets a semaphore's count to zero.
 *
 * This routine sets the count of sem to zero.
 * Any outstanding semaphore takes will be aborted with -EAGAIN.
 *
 * @param   sem         Address of the semaphore.
 */
void k_sem_reset(struct k_sem *sem);

/**
 * Get a semaphore's count.
 *
 * This routine returns the current count of sem.
 *
 * @param   sem         Address of the semaphore.
 *
 * @return  Current semaphore count.
 */
unsigned int k_sem_count_get(struct k_sem *sem);

struct k_mutex
{
    struct os_mutex                 mutex;
    unsigned int                    inited;
};


/**
 * @brief Statically define and initialize a mutex.
 *
 * The mutex can be accessed outside the module where it is defined using:
 *
 * @code extern struct k_mutex <name>; @endcode
 *
 * @param name Name of the mutex.
 */
#define K_MUTEX_DEFINE(name)                \
    struct k_mutex name;                    \
    static int name##__init__(void)         \
    {                                       \
        name.inited = MUTEX_INIITED_FLAG;   \
        return rt_mutex_init(&name.mutex, "bt mutex", RT_IPC_FLAG_PRIO);    \
    }                                       \
    SYS_INIT(name##__init__, 0, 0);

/**
 * @brief Initialize a mutex.
 *
 * This routine initializes a mutex object, prior to its first use.
 *
 * Upon completion, the mutex is available and does not have an owner.
 *
 * @param mutex Address of the mutex.
 *
 * @retval 0 Mutex object created
 *
 */
int k_mutex_init(struct k_mutex *mutex);

/**
 * Lock a mutex.
 *
 * This routine locks @a mutex. If the mutex is locked by another thread,
 * the calling thread waits until the mutex becomes available or until
 * a timeout occurs.
 *
 * A thread is permitted to lock a mutex it has already locked. The operation
 * completes immediately and the lock count is increased by 1.
 *
 * Mutexes may not be locked in ISRs.
 *
 * @param   mutex   Address of the mutex.
 * @param   timeout Waiting period to lock the mutex,
 *                  or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @retval  0       Mutex locked.
 * @retval  -EBUSY  Returned without waiting.
 * @retval  -EAGAIN Waiting period timed out.
 */
int k_mutex_lock(struct k_mutex *mutex, k_timeout_t timeout);

/**
 * @brief Unlock a mutex.
 *
 * This routine unlocks @a mutex. The mutex must already be locked by the
 * calling thread.
 *
 * The mutex cannot be claimed by another thread until it has been unlocked by
 * the calling thread as many times as it was previously locked by that
 * thread.
 *
 * Mutexes may not be unlocked in ISRs, as mutexes must only be manipulated
 * in thread context due to ownership and priority inheritance semantics.
 *
 * @param mutex Address of the mutex.
 *
 * @retval  0       Mutex unlocked.
 * @retval  -EPERM  The current thread does not own the mutex
 * @retval  -EINVAL The mutex is not locked
 *
 */
int k_mutex_unlock(struct k_mutex *mutex);

#endif

