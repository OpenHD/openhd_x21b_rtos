/*
 * Copyright (c) 2021, Nordic Semiconductor ASA
 * Copyright (c) 2023, Meta
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_INCLUDE_SYS_UTIL_LOOPS_H_
#error "This header should not be used directly, please include util_loops.h instead"
#endif /* ZEPHYR_INCLUDE_SYS_UTIL_LOOPS_H_ */

#ifndef ZEPHYR_INCLUDE_SYS_UTIL_LISTIFY_H_
#define ZEPHYR_INCLUDE_SYS_UTIL_LISTIFY_H_

#define Z_UTIL_LISTIFY_0(F, sep, ...)

#define Z_UTIL_LISTIFY_1(F, sep, ...)       F(0, __VA_ARGS__)

#define Z_UTIL_LISTIFY_2(F, sep, ...) \
    Z_UTIL_LISTIFY_1(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(1, __VA_ARGS__)

#define Z_UTIL_LISTIFY_3(F, sep, ...) \
    Z_UTIL_LISTIFY_2(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(2, __VA_ARGS__)

#define Z_UTIL_LISTIFY_4(F, sep, ...) \
    Z_UTIL_LISTIFY_3(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(3, __VA_ARGS__)

#define Z_UTIL_LISTIFY_5(F, sep, ...) \
    Z_UTIL_LISTIFY_4(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(4, __VA_ARGS__)
#define Z_UTIL_LISTIFY_6(F, sep, ...) \
    Z_UTIL_LISTIFY_5(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(5, __VA_ARGS__)
#define Z_UTIL_LISTIFY_7(F, sep, ...) \
    Z_UTIL_LISTIFY_6(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(6, __VA_ARGS__)
#define Z_UTIL_LISTIFY_8(F, sep, ...) \
    Z_UTIL_LISTIFY_7(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(7, __VA_ARGS__)
#define Z_UTIL_LISTIFY_9(F, sep, ...) \
    Z_UTIL_LISTIFY_8(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(8, __VA_ARGS__)
#define Z_UTIL_LISTIFY_10(F, sep, ...) \
    Z_UTIL_LISTIFY_9(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(9, __VA_ARGS__)
#define Z_UTIL_LISTIFY_11(F, sep, ...) \
    Z_UTIL_LISTIFY_10(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(10, __VA_ARGS__)
#define Z_UTIL_LISTIFY_12(F, sep, ...) \
    Z_UTIL_LISTIFY_11(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(11, __VA_ARGS__)
#define Z_UTIL_LISTIFY_13(F, sep, ...) \
    Z_UTIL_LISTIFY_12(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(12, __VA_ARGS__)
#define Z_UTIL_LISTIFY_14(F, sep, ...) \
    Z_UTIL_LISTIFY_13(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(13, __VA_ARGS__)
#define Z_UTIL_LISTIFY_15(F, sep, ...) \
    Z_UTIL_LISTIFY_14(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(14, __VA_ARGS__)
#define Z_UTIL_LISTIFY_16(F, sep, ...) \
    Z_UTIL_LISTIFY_15(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(15, __VA_ARGS__)
#define Z_UTIL_LISTIFY_17(F, sep, ...) \
    Z_UTIL_LISTIFY_16(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(16, __VA_ARGS__)
#define Z_UTIL_LISTIFY_18(F, sep, ...) \
    Z_UTIL_LISTIFY_17(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(17, __VA_ARGS__)
#define Z_UTIL_LISTIFY_19(F, sep, ...) \
    Z_UTIL_LISTIFY_18(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(18, __VA_ARGS__)
#define Z_UTIL_LISTIFY_20(F, sep, ...) \
    Z_UTIL_LISTIFY_19(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(19, __VA_ARGS__)
#define Z_UTIL_LISTIFY_310(F, sep, ...) \
    Z_UTIL_LISTIFY_3(F, sep, __VA_ARGS__) __DEBRACKET sep \
    F(309, __VA_ARGS__)

#endif /* ZEPHYR_INCLUDE_SYS_UTIL_LISTIFY_H_ */
