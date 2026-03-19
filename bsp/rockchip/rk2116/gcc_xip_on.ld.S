/*
 * Copyright (c) 2019 Nuclei Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "rtconfig.h"

#ifdef HIFI4_PROJECT_MEM_LAYOUT_FILE
#include HIFI4_PROJECT_MEM_LAYOUT_FILE
#else
#include "default_mem_layout.h"
#endif

__FW_MAGIC_SIZE = 0x800;

OUTPUT_ARCH( "riscv" )

ENTRY( _start )

MEMORY
{
  flash (rx) : ORIGIN = XIP_CPU0_RTT_BASE + __FW_MAGIC_SIZE, LENGTH = XIP_CPU0_RTT_SIZE - __FW_MAGIC_SIZE
#ifdef RT_USING_PSRAM
  ram(rxw) : ORIGIN = DRAM_CPU0_RTT_BASE, LENGTH = DRAM_CPU0_RTT_SIZE
#else
  ram (rxw) : ORIGIN = SRAM_CPU0_RTT_BASE, LENGTH = SRAM_CPU0_RTT_SIZE
#endif
#ifdef RT_USING_UNCACHE_HEAP
  SRAM_U (rw)  : ORIGIN = UNCACHE_HEAP_BASE, LENGTH = UNCACHE_HEAP_SIZE
#endif
}

REGION_ALIAS("RAM", ram)
REGION_ALIAS("DATA_LMA", ram)
REGION_ALIAS("ROM", flash)

SECTIONS
{
  /* To provide symbol __STACK_SIZE and __SMP_CPU_CNT */
  PROVIDE(__STACK_SIZE = 2K);
  PROVIDE(__SMP_CPU_CNT = 1);
  __TOT_STACK_SIZE = __STACK_SIZE * __SMP_CPU_CNT;

  .init           :
  {
    *(.text.vtable)
    *(.text.vtable_s)
    *(.text.init)
    KEEP (*(SORT_NONE(.init)))
    . = ALIGN(4);
  } >ROM

  .sram           : ALIGN(8)
  {
    . = ALIGN(4);
    KEEP(*(.sram.text))
    KEEP(*(.sram_code)) /* HAL sram text */
    KEEP(*(.sram_data)) /* HAL sram data */
    *hid.o(.rodata .rodata*)        /* read-only data (constants) */
    /* *libForceSramDrivers.a: (.text .text.* .rodata .rodata*) */
    *hal_cache.o(.text .text.* .rodata .rodata*)
    *hal_cpu_sleep.o(.text .text.* .rodata .rodata*)
    *hal_base.o(.text .text.* .rodata .rodata*)
    *hal_base_ex.o(.text .text.* .rodata .rodata*)
    *hal_snor.o(.text .text.* .rodata .rodata*)
    KEEP(*hal_fspi.o(.text .text.* .rodata .rodata*))
    *hal_systick.o(.text .text.* .rodata .rodata*)
    *hal_timer.o(.text .text.* .rodata .rodata*)
    *drv_fspi.o(.text .text.* .rodata .rodata*)
    *drv_snor.o(.text .text.* .rodata .rodata*)
    *drv_dsp.o(.text .text.* .rodata .rodata*)
    *drv_pm.o(.text .text.* .rodata .rodata*)
    *hal_mbox.o(.text .text.* .rodata .rodata*)
    *hal_pm_cpu.o(.text .text.* .rodata .rodata*)
    *hal_pm_rk2116.o(.text .text.* .rodata .rodata*)
    *snor_test.o(.text .text.* .rodata .rodata*)
    *hal_qpipsram.o(.text .text.* .rodata .rodata*)
    *drv_qpipsram.o(.text .text.* .rodata .rodata*)
    *drv_psram.o(.text .text.* .rodata .rodata*)
    /* *context_gcc.o(.text .text.* .rodata .rodata*) */
    . = ALIGN(32);
  } >RAM AT>ROM

  PROVIDE( _text_rom = LOADADDR(.sram) );
  PROVIDE( _text_sram = ADDR(.sram) );
  PROVIDE( _etext_sram = . );

  .text           : ALIGN(8)
  {
    *(.text.unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    . = ALIGN(8);
    PROVIDE( __jvt_base$ = . );
    *(.text.tbljal .text.tbljal.*)
    *(.text .text*)
    *(.gnu.linkonce.t*)
    /* .fini */
    . = ALIGN(8);
    KEEP (*(SORT_NONE(.fini)))
    /* .preinit_array */
    . = ALIGN(8);
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
    /* .init_array */
    . = ALIGN(8);
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    KEEP (*(.init_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .ctors))
    PROVIDE_HIDDEN (__init_array_end = .);
    /* .fini_array */
    . = ALIGN(8);
    PROVIDE_HIDDEN (__fini_array_start = .);
    PROVIDE_HIDDEN (__libc_fini = _fini);
    KEEP (*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    KEEP (*(.fini_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .dtors))
    PROVIDE_HIDDEN (__fini_array_end = .);
    /* .ctors */
    . = ALIGN(8);
    KEEP (*crtbegin.o(.ctors))
    KEEP (*crtbegin?.o(.ctors))
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    /* .dtors */
    . = ALIGN(8);
    KEEP (*crtbegin.o(.dtors))
    KEEP (*crtbegin?.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
    . = ALIGN(8);
    __rt_init_start = .;
    KEEP(*(SORT(.rti_fn*)))
    __rt_init_end = .;
    . = ALIGN(8);
    __fsymtab_start = .;
    KEEP(*(FSymTab))
    __fsymtab_end = .;
    . = ALIGN(8);
    __vsymtab_start = .;
    KEEP(*(VSymTab))
    __vsymtab_end = .;
    /* readonly data placed in RAM for access speed */
    . = ALIGN(8);
    *(.srodata.cst16)
    *(.srodata.cst8)
    *(.srodata.cst4)
    *(.srodata.cst2)
    *(.srodata .srodata.*)
    *(.rdata)
    *(.rodata .rodata*)
    *(.gnu.linkonce.r.*)
    . = ALIGN(8);
    *(.got)
    *(.got.plt)
  } >ROM

  .xip_flag           : ALIGN(8)
  {
    . = ALIGN(4);
    __xip_flag_start__ = .;
    #if defined(RT_USING_XIP)
      LONG (0x55aaaa55)
    #else
      LONG (0x00000000)
    #endif
      __xip_flag_end__ = .;
  } >ROM

  PROVIDE( _ilm_lma = LOADADDR(.text) );
  PROVIDE( _ilm = ADDR(.text) );
  PROVIDE( _eilm = . );
  PROVIDE( _text_lma = LOADADDR(.text) );
  PROVIDE( _text = ADDR(.text) );
  PROVIDE (_etext = .);
  PROVIDE (__etext = .);
  PROVIDE (etext = .);

  .data            : ALIGN(8)
  {
    KEEP(*(.data.ctest*))
    *(.data .data*)
    *(.gnu.linkonce.d.*)
    *(.sdata .sdata*)
    . = ALIGN(8);
    PROVIDE( __global_pointer$ = . );
    . = ALIGN(8);
  } >RAM AT>ROM

  .tdata           : ALIGN(8)
  {
    PROVIDE( __tls_base = . );
    *(.tdata .tdata.* .gnu.linkonce.td.*)
  } >RAM AT>ROM

  PROVIDE( _data_lma = LOADADDR(.data) );
  PROVIDE( _data = ADDR(.data) );
  PROVIDE( _edata = . );
  PROVIDE( edata = . );

  PROVIDE( _fbss = . );
  PROVIDE( __bss_start = . );

  .bss (NOLOAD)   : ALIGN(8)
  {
    *(.sbss .sbss*)
    *(.bss .bss*)
    *(.dynbss)
    *(COMMON)
    . = ALIGN(4);
  } >RAM

  PROVIDE( _end = . );
  PROVIDE( end = . );

  /* Nuclei C Runtime Library requirements:
   * 1. heap need to be align at 16 bytes
   * 2. __heap_start and __heap_end symbol need to be defined
   */
  .heap (NOLOAD)   : ALIGN(16)
  {
    . = ALIGN(16);
    PROVIDE( __heap_start = . );
    . += ORIGIN(RAM) + LENGTH(RAM) - __TOT_STACK_SIZE;
    . = ALIGN(16);
    PROVIDE( __heap_limit = . );
  } >RAM

  .stack ORIGIN(RAM) + LENGTH(RAM) - __TOT_STACK_SIZE (NOLOAD) :
  {
    . = ALIGN(16);
    PROVIDE( _heap_end = . );
    PROVIDE( __heap_end = . );
    PROVIDE( __StackLimit = . );
    PROVIDE( __StackBottom = . );
    . += __TOT_STACK_SIZE;
    . = ALIGN(16);
    PROVIDE( __StackTop = . );
    PROVIDE( _sp = . );
  } >RAM

#ifdef RT_USING_UNCACHE_HEAP
  .uncache.heap (NOLOAD) :
  {
    . = ALIGN(UNCACHE_HEAP_SIZE);
    PROVIDE(__uncache_heap_start__ = .);
    . = . + UNCACHE_HEAP_SIZE;
    PROVIDE(__uncache_heap_end__ = .);
    . = ALIGN(UNCACHE_HEAP_SIZE);
  } > MEM_U
#endif

#ifdef RT_USING_PSRAM
  PROVIDE(__log_buffer_start__ = DRAM_LOG_BASE);
  PROVIDE(__log_buffer_end__ = DRAM_LOG_BASE + DRAM_LOG_SIZE);
  PROVIDE(__spi2apb_buffer_start__ = DRAM_TRANS_BASE);
  PROVIDE(__spi2apb_buffer_end__ = DRAM_TRANS_BASE + DRAM_TRANS_SIZE - 1);
#else
  PROVIDE(__log_buffer_start__ = SRAM_LOG_BASE);
  PROVIDE(__log_buffer_end__ = SRAM_LOG_BASE + SRAM_LOG_SIZE);
  PROVIDE(__spi2apb_buffer_start__ = SRAM_TRANS_BASE);
  PROVIDE(__spi2apb_buffer_end__ = SRAM_TRANS_BASE + SRAM_TRANS_SIZE - 1);
#endif
}
