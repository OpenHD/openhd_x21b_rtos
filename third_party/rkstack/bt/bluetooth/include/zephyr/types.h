/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef ZEPHYR_INCLUDE_TYPES_H_
#define ZEPHYR_INCLUDE_TYPES_H_

#include <stddef.h>
#include <inttypes.h>
#include <sys/errno.h>

#define CONFIG_LITTLE_ENDIAN

#define true                            1
#define false                           0

#define __weak                           __attribute__((weak))
#define __maybe_unused
#define __deprecated
#define __fallthrough
#define __DEPRECATED_MACRO
#define __noinit

#ifndef ESHUTDOWN
#define ESHUTDOWN                       110    /**< Can't send after socket shutdown */
#endif

#define CODE_UNREACHABLE                __builtin_trap()

#define ARG_UNUSED(x)                   (void)(x)

#ifndef __aligned
#define __aligned(x)                    __attribute__((aligned(x)))
#endif

#ifndef __packed
#define __packed                        __attribute__((packed))
#endif

/* Unaligned access */
#define UNALIGNED_GET(g)                        \
        __extension__ ({                        \
        struct  __attribute__((__packed__)) {   \
            __typeof__(*(g)) __v;               \
            } *__g = (__typeof__(__g)) (g);     \
        __g->__v;                               \
        })

#define u16_add_overflow                __builtin_add_overflow

#ifndef likely
#define likely(x)                       (__builtin_expect((bool)!!(x), true) != 0L)
#endif
#ifndef unlikely
#define unlikely(x)                     (__builtin_expect((bool)!!(x), false) != 0L)
#endif

#define POPCOUNT(x)                     __builtin_popcount(x)

#endif
