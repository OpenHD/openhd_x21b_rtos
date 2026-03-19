/**
  * Copyright (c) 2024 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  *
  * Change Logs:
  * Date           Author       Notes
  * 2024-03-21     Liubo        Initial version
**/

#ifndef K_MEM_H__
#define K_MEM_H__

#include <zephyr/kernel.h>

#ifdef __cplusplus
extern "C" {
#endif

struct k_mem_slab
{
    uint16_t block_size;
    uint8_t  block_max;
    uint8_t  block_alloc;
};

/**
 * Remember the blcok size of name.
 */
#define K_MEM_SLAB_DEFINE(name, slab_block_size, slab_num_blocks, slab_align)   \
        static struct k_mem_slab name =                                         \
            {                                                                   \
                .block_size     = slab_block_size,                              \
                .block_max      = slab_num_blocks,                              \
                .block_alloc    = 0                                             \
            }

#define K_MEM_SLAB_DEFINE_STATIC                                K_MEM_SLAB_DEFINE

/**
 * Allocate memory from a memory slab.
 *
 * This routine allocates a memory block from a memory slab.
 *
 * For RT-Thread, allocates from heap.
 *
 * @param   slab        Address of the memory slab.
 * @param   mem         Pointer to block address area.
 * @param   timeout     unused.
 *
 * @retval  0           Memory allocated. The block address area pointed at by mem
 *                      is set to the starting address of the memory block.
 */
uint32_t k_mem_slab_alloc(struct k_mem_slab *name, void **mem, k_timeout_t timeout);

/**
 * Free memory allocated from a memory slab.
 *
 * This routine releases a previously allocated memory block back to its
 * associated memory slab.
 *
 * @param   slab        Address of the memory slab.
 * @param   mem         Pointer to block address area (as set by k_mem_slab_alloc()).
 *
 * @return  N/A
 */
 void k_mem_slab_free(struct k_mem_slab *name, void *mem);

/**
 * @brief Get the number of unused blocks in a memory slab.
 *
 * This routine gets the number of memory blocks that are currently
 * unallocated in @a slab.
 *
 * @param slab Address of the memory slab.
 *
 * @return Number of unallocated memory blocks.
 */
int8_t k_mem_slab_num_free_get(struct k_mem_slab *name);


#ifdef __cplusplus
}
#endif

#endif

