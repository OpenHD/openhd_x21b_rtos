/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/


#ifndef K_QUEUE_H__
#define K_QUEUE_H__

#include <zephyr/kernel.h>
#include <zephyr/sys/dlist.h>

#ifdef __cplusplus
extern "C" {
#endif


struct k_queue
{
    sys_slist_t data_q;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    bool cancelled;
};

#define Z_QUEUE_INITIALIZER(obj)                            \
        {                                                   \
            .data_q = SYS_SLIST_STATIC_INIT(&obj.data_q),   \
            .mutex = PTHREAD_MUTEX_INITIALIZER,             \
            .cond = PTHREAD_COND_INITIALIZER,               \
            .cancelled = false,                             \
        }

/**
 * Initialize a queue.
 *
 * This routine initializes a queue object, prior to its first use.
 *
 * @param   queue   Address of the queue.
 */
void k_queue_init(struct k_queue *queue);

/**
 * Append an element to the end of a queue.
 *
 * This routine appends a data item to queue. A queue data item must be
 * aligned on a word boundary, and the first word of the item is reserved
 * for the kernel's use.
 *
 * @param   queue   Address of the queue.
 * @param   data    Address of the data item.
 */
void k_queue_append(struct k_queue *queue, void *data);

/**
 * Prepend an element to a queue.
 *
 * This routine prepends a data item to queue. A queue data item must be
 * aligned on a word boundary, and the first word of the item is reserved
 * for the kernel's use.
 *
 * @param   queue   Address of the queue.
 * @param   data    Address of the data item.
 */
void k_queue_prepend(struct k_queue *queue, void *data);

/**
 * Inserts an element to a queue.
 *
 * This routine inserts a data item to queue after previous item. A queue
 * data item must be aligned on a word boundary, and the first word of
 * the item is reserved for the kernel's use.
 *
 * @param   queue   Address of the queue.
 * @param   prev    Address of the previous data item.
 * @param   data    Address of the data item.
 */
void k_queue_insert(struct k_queue *queue, void *prev, void *data);

/**
 * Get an element from a queue.
 *
 * This routine removes first data item from @a queue. The first word of the
 * data item is reserved for the kernel's use.
 *
 * @note timeout must be set to K_NO_WAIT if called from ISR.
 *
 * @param   queue   Address of the queue.
 * @param   timeout Non-negative waiting period to obtain a data item
 *                  or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @return  Address of the data item if successful; NULL if returned
 *          without waiting, or waiting period timed out.
 */
void *k_queue_get(struct k_queue *queue, k_timeout_t timeout);

/**
 * Query a queue to see if it has data available.
 *
 * Note that the data might be already gone by the time this function returns
 * if other threads are also trying to read from the queue.
 *
 * @param   queue   Address of the queue.
 *
 * @return  Non-zero if the queue is empty.
 * @return  0 if data is available.
 */
int k_queue_is_empty(struct k_queue *queue);

/**
 * Peek element at the head of queue.
 *
 * Return element from the head of queue without removing it.
 *
 * @param   queue   Address of the queue.
 *
 * @return  Head element, or NULL if queue is empty.
 */
void *k_queue_peek_head(struct k_queue *queue);

/**
 * Peek element at the tail of queue.
 *
 * Return element from the tail of queue without removing it.
 *
 * @param   queue   Address of the queue.
 *
 * @return  Tail element, or NULL if queue is empty.
 */
void *k_queue_peek_tail(struct k_queue *queue);

/**
 * @brief Cancel waiting on a queue.
 *
 * This routine causes first thread pending on @a queue, if any, to
 * return from k_queue_get() call with NULL value (as if timeout expired).
 * If the queue is being waited on by k_poll(), it will return with
 * -EINTR and K_POLL_STATE_CANCELLED state (and per above, subsequent
 * k_queue_get() will return NULL).
 *
 * @funcprops \isr_ok
 *
 * @param queue Address of the queue.
 */
//void k_queue_cancel_wait(struct k_queue *queue);


struct k_fifo
{
    struct k_queue          _queue;
    int                     efd; // 关联的eventfd
};

/**
 * @cond INTERNAL_HIDDEN
 */
#define Z_FIFO_INITIALIZER(obj)                     \
    {                                               \
        ._queue = Z_QUEUE_INITIALIZER(obj._queue),  \
    }

/**
 * Statically define and initialize a FIFO queue.
 *
 * The FIFO queue can be accessed outside the module where it is defined using: extern struct k_fifo
 *
 * @param   name    Name of the FIFO queue.
 */
#define K_FIFO_DEFINE(name)         struct k_fifo name = Z_FIFO_INITIALIZER(name)

/**
 * Initialize a FIFO queue.
 *
 * This routine initializes a FIFO queue, prior to its first use.
 *
 * @param   fifo    Address of the FIFO queue.
 */
#define k_fifo_init(fifo)                           \
    {                                               \
        k_queue_init(&(fifo)->_queue);              \
        (fifo)->efd = eventfd(0, EFD_NONBLOCK);       \
    }

/**
 * Add an element to a FIFO queue.
 *
 * This routine adds a data item to fifo. A FIFO data item must be
 * aligned on a word boundary, and the first word of the item is reserved
 * for the kernel's use.
 *
 * @param   fifo    Address of the FIFO.
 * @param   data    Address of the data item.
 */
void k_fifo_put(struct k_fifo *fifo, void *data);

/**
 * Get an element from a FIFO queue.
 *
 * This routine removes a data item from fifo in a "first in, first out"
 * manner. The first word of the data item is reserved for the kernel's use.
 *
 * @note timeout must be set to K_NO_WAIT if called from ISR.
 *
 * @param   fifo    Address of the FIFO queue.
 * @param   timeout Waiting period to obtain a data item,
 *                  or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @return  Address of the data item if successful; NULL if returned
 *          without waiting, or waiting period timed out.
 */
extern int close(int fd);
#define k_fifo_get(fifo, timeout)                           \
    ({                                                      \
        void *ret = k_queue_get(&(fifo)->_queue, timeout);  \
        close((fifo)->efd);                                 \
        ret;                                                \
    })

void k_queue_cancel_wait(struct k_fifo *fifo);

/**
 * @brief Cancel waiting on a FIFO queue.
 *
 * This routine causes first thread pending on @a fifo, if any, to
 * return from k_fifo_get() call with NULL value (as if timeout
 * expired).
 *
 * @funcprops \isr_ok
 *
 * @param fifo Address of the FIFO queue.
 */
#define k_fifo_cancel_wait(fifo)                            \
    ({                                                      \
        k_queue_cancel_wait(fifo);                       \
    })

/**
 * Query a FIFO queue to see if it has data available.
 *
 * Note that the data might be already gone by the time this function returns
 * if other threads is also trying to read from the FIFO.
 *
 * @param   fifo    Address of the FIFO queue.
 *
 * @return  Non-zero if the FIFO queue is empty.
 * @return  0 if data is available.
 */
#define k_fifo_is_empty(fifo)       k_queue_is_empty(&(fifo)->_queue)

/**
 * Peek element at the head of a FIFO queue.
 *
 * Return element from the head of FIFO queue without removing it. A usecase
 * for this is if elements of the FIFO object are themselves containers. Then
 * on each iteration of processing, a head container will be peeked,
 * and some data processed out of it, and only if the container is empty,
 * it will be completely remove from the FIFO queue.
 *
 * @param   fifo    Address of the FIFO queue.
 *
 * @return  Head element, or NULL if the FIFO queue is empty.
 */
#define k_fifo_peek_head(fifo)                          \
    ({                                                  \
        void *ret = k_queue_peek_head(&(fifo)->_queue); \
        ret;                                            \
    })


struct k_lifo
{
    struct k_queue _queue;
};

/**
 * Initialize a LIFO queue.
 *
 * This routine initializes a LIFO queue object, prior to its first use.
 *
 * @param lifo Address of the LIFO queue.
 */
#define k_lifo_init(lifo)                           \
    ({                                              \
        k_queue_init(&(lifo)->_queue);              \
    })

/**
 * Add an element to a LIFO queue.
 *
 * This routine adds a data item to lifo. A LIFO queue data item must be
 * aligned on a word boundary, and the first word of the item is
 * reserved for the kernel's use.
 *
 * @param   lifo    Address of the LIFO queue.
 * @param   data    Address of the data item.
 */
#define k_lifo_put(lifo, data)                      \
    ({                                              \
        k_queue_prepend(&(lifo)->_queue, data);     \
    })

/**
 * Get an element from a LIFO queue.
 *
 * This routine removes a data item from LIFO in a "last in, first out"
 * manner. The first word of the data item is reserved for the kernel's use.
 *
 * @note timeout must be set to K_NO_WAIT if called from ISR.
 *
 * @param   lifo    Address of the LIFO queue.
 * @param   timeout Waiting period to obtain a data item,
 *                  or one of the special values K_NO_WAIT and K_FOREVER.
 *
 * @return  Address of the data item if successful; 
            NULL if returned without waiting, or waiting period timed out.
 */
#define k_lifo_get(lifo, timeout)                               \
    ({                                                          \
        void *lg_ret = k_queue_get(&(lifo)->_queue, timeout);   \
        lg_ret;                                                 \
    })

#define Z_LIFO_INITIALIZER(obj)                     \
    {                                               \
        ._queue = Z_QUEUE_INITIALIZER(obj._queue)   \
    }


struct k_condvar {
    pthread_cond_t cond;
    pthread_mutex_t mutex;
};


/**
 * @brief Initialize a condition variable
 *
 * @param condvar pointer to a @p k_condvar structure
 * @retval 0 Condition variable created successfully
 */
int k_condvar_init(struct k_condvar *condvar);

/**
 * @brief Unblock all threads that are pending on the condition
 * variable
 *
 * @param condvar pointer to a @p k_condvar structure
 * @return An integer with number of woken threads on success
 */
int k_condvar_broadcast(struct k_condvar *condvar);

/**
 * @brief Waits on the condition variable releasing the mutex lock
 *
 * Atomically releases the currently owned mutex, blocks the current thread
 * waiting on the condition variable specified by @a condvar,
 * and finally acquires the mutex again.
 *
 * The waiting thread unblocks only after another thread calls
 * k_condvar_signal, or k_condvar_broadcast with the same condition variable.
 *
 * @param condvar pointer to a @p k_condvar structure
 * @param mutex Address of the mutex.
 * @param timeout Waiting period for the condition variable
 *                or one of the special values K_NO_WAIT and K_FOREVER.
 * @retval 0 On success
 * @retval -EAGAIN Waiting period timed out.
 */
int k_condvar_wait(struct k_condvar *condvar, struct k_mutex *mutex, k_timeout_t timeout);


#endif
