/*
 * Copyright (c) 2010-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_INCLUDE_TOOLCHAIN_H_
#define ZEPHYR_INCLUDE_TOOLCHAIN_H_

#define Z_STRINGIFY(x)              #x

#define ___in_section(a, b, c)      \
        __attribute__((section("." Z_STRINGIFY(a)   \
                                "." Z_STRINGIFY(b)  \
                                "." Z_STRINGIFY(c))))
#define __in_section(a, b, c)       ___in_section(a, b, c)

/*
 * This is meant to be used in conjunction with __in_section() and similar
 * where scattered structure instances are concatenated together by the linker
 * and walked by the code at run time just like a contiguous array of such
 * structures.
 *
 * Assemblers and linkers may insert alignment padding by default whose
 * size is larger than the natural alignment for those structures when
 * gathering various section segments together, messing up the array walk.
 * To prevent this, we need to provide an explicit alignment not to rely
 * on the default that might just work by luck.
 *
 * Alignment statements in  linker scripts are not sufficient as
 * the assembler may add padding by itself to each segment when switching
 * between sections within the same file even if it merges many such segments
 * into a single section in the end.
 */
#define Z_DECL_ALIGN(type)          __attribute__((aligned(__alignof(type)))) type

/* concatenate the values of the arguments into one */
#define _DO_CONCAT(x, y)            x ## y
#define _CONCAT(x, y)               _DO_CONCAT(x, y)

#ifndef BUILD_ASSERT
/* Compile-time assertion that makes the build to fail.
 * Common implementation swallows the message.
 */
#define BUILD_ASSERT(EXPR, MSG...)                          \
        enum _CONCAT(__build_assert_enum, __COUNTER__) {    \
        _CONCAT(__build_assert, __COUNTER__) = 1 / !!(EXPR) \
        }
#endif

#endif /* ZEPHYR_INCLUDE_TOOLCHAIN_H_ */

