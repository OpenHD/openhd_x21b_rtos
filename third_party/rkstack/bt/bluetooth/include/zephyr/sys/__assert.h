/* Copyright (c) 2022 Nordic Semiconductor ASA
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ZEPHYR__ASSERT_H__
#define __ZEPHYR__ASSERT_H__

#include <porting/os_config.h>

#define __ASSERT(test, fmt, ...)                                    \
                {                                                   \
                    if (!(test))                                    \
                    {                                               \
                        os_out("\n[BTE] [%d] ", os_get_tick());     \
                        os_out(fmt, ##__VA_ARGS__);                 \
                        __ASSERT_NO_MSG(test);                      \
                    }                                               \
                }

#define __ASSERT_PRINT(fmt, ...)                                    \
                {                                                   \
                    os_out("\n[BTE] [%d] ", os_get_tick());         \
                    os_out(fmt, ##__VA_ARGS__);                     \
                    __ASSERT_NO_MSG(0);                             \
                }

#define CONFIG_ASSERT_ON_ERRORS
#if defined(CONFIG_ASSERT_ON_ERRORS)
#define CHECKIF(expr)                                               \
                __ASSERT_NO_MSG(!(expr));                           \
                if (0)
#else
#define CHECKIF(expr)                                               \
                if (expr)
#endif

#define __ASSERT_NO_MSG(test)                                       \
        {                                                           \
            if (!(test))                                            \
            {                                                       \
                os_out("\n[BTE] [%d] (%s) assert at function:%s, line :%d \n",  os_get_tick(), #test, __FUNCTION__, __LINE__); \
                long level = os_int_disable();                      \
                while (1);                                          \
                os_int_enable(level);                               \
            }                                                       \
        }

#endif
