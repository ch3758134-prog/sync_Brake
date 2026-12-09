/* BrakeSync GCC board adaptation of SDK 1.5.0 YTM32B1LE05_flash.ld.
 * Original SDK unchanged; stack uses m_stack, RAM-only sections are NOLOAD,
 * unwind tables precede RAM load images; memory assertions strengthened.
 */
/*
** ###################################################################
**     Processor:           YTM32B1LE0 with 16KB SRAM
**     Compiler:            GNU C Compiler
**
**     Abstract:
**         Linker file for the GNU C Compiler
**
**     Copyright 2020-2024 Yuntu Microelectronics Co., Ltd.
**     All rights reserved.
**
**     SPDX-License-Identifier: BSD-3-Clause
**
**     https://www.ytmicro.com
**
** ###################################################################
*/
/*
 * System Memory Map
 * 0x00000000 0x0001FFFF 128KB  PFlash
 * 0x10000000 0x100007FF 2KB    DFlash
 * 0x20000000 0x20003FFF 16KB   SRAM
 */

/*
 * Application Memory Map
 * 0x00000000 0x000000BF 192B       PFlash  SDK ISR vector table stored in PFlash
 * 0x000000C0 0x0001FFFF 128KB-192B PFlash  SDK&APP code and data
 * 0x10000000 0x100007FF 2KB        DFlash  SDK&APP FEE (Flash EEPROM Emulation)
 * 0x20000000 0x200000BF 192B       SRAM    SDK ISR Vector Table running in SRAM
 * 0x200000C0 0x200000CF 16B        SRAM    SafLib data
 * 0x200000D0 0x20003BFF 15KB-208B  SRAM    SDK&APP code and data
 * 0x20003C00 0x20003FFF 1KB        SRAM    SDK&APP stack
 */

/* Entry Point */
ENTRY(Reset_Handler)

HEAP_SIZE  = DEFINED(__heap_size__)  ? __heap_size__  : 1K;
STACK_SIZE = DEFINED(__stack_size__) ? __stack_size__ : 1K;
__WdgTstSize = DEFINED(SAFLIB_WDGTST_EN) ? 8 : 0;
__RamTstSize = DEFINED(SAFLIB_RAMTST_EN) ? 8 : 0;

/* If symbol __flash_vector_table__=1 is defined at link time
 * the interrupt vector will not be copied to RAM.
 * Warning: Using the interrupt vector from Flash will not allow
 * INT_SYS_InstallHandler because the section is Read Only.
 */
M_VECTOR_RAM_SIZE = DEFINED(__flash_vector_table__) ? 0x0 : 0x00C0;

/* Specify the memory areas */
MEMORY
{
  /* Flash */
  m_interrupts  (RX)  : ORIGIN = 0x00000000, LENGTH = 0x000000C0
  m_text        (RX)  : ORIGIN = 0x000000C0, LENGTH = 128K - 0xC0

  /* SRAM_L */
  m_custom      (RW)  : ORIGIN = 0x20000000, LENGTH = 0x00000000
  /* SRAM_U */
  m_ivt         (RW)  : ORIGIN = 0x20000000, LENGTH = 0xC0
  m_saflib      (RW)  : ORIGIN = 0x200000C0, LENGTH = __WdgTstSize + __RamTstSize
  m_data        (RW)  : ORIGIN = 0x200000C0 + __WdgTstSize + __RamTstSize, LENGTH = 15K - 0xC0 - __WdgTstSize - __RamTstSize
  m_stack       (RW)  : ORIGIN = 0x20003C00, LENGTH = 1K
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into internal flash */
  .interrupts :
  {
    __VECTOR_TABLE = .;
    __interrupts_start__ = .;
    . = ALIGN(4);
    KEEP(*(.isr_vector))     /* Startup code */
    __interrupts_end__ = .;
    . = ALIGN(4);
  } > m_interrupts


  /* The program code and other data goes into internal flash */
  .text :
  {
    . = ALIGN(4);
    *(.text)                 /* .text sections (code) */
    *(.text*)                /* .text* sections (code) */
    *(.rodata)               /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)              /* .rodata* sections (constants, strings, etc.) */
    *(.init)                 /* section used in crti.o files */
    *(.fini)                 /* section used in crti.o files */
    *(.ARM.extab*)
    *(.eh_frame)             /* section used in crtbegin.o files */
    . = ALIGN(4);
  } > m_text

  /* Section used by the libgcc.a library for fvp4 */
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    . = ALIGN(4);
    __exidx_end = .;
  } > m_text

  __etext = .;    /* Define a global symbol at end of code. */
  __DATA_ROM = .; /* Symbol is used by startup for data initialization. */

  .interrupts_ram (NOLOAD) :
  {
    . = ALIGN(4);
    __VECTOR_RAM__ = .;
    __interrupts_ram_start__ = .; /* Create a global symbol at data start. */
    *(.m_interrupts_ram)          /* This is a user defined section. */
    . += M_VECTOR_RAM_SIZE;
    . = ALIGN(4);
    __interrupts_ram_end__ = .;   /* Define a global symbol at data end. */
  } > m_ivt

  __VECTOR_RAM = DEFINED(__flash_vector_table__) ? ORIGIN(m_interrupts) : __VECTOR_RAM__ ;
  __RAM_VECTOR_TABLE_SIZE = DEFINED(__flash_vector_table__) ? 0x0 : (__interrupts_ram_end__ - __interrupts_ram_start__) ;
  __VECTOR_END = __VECTOR_RAM__ + __RAM_VECTOR_TABLE_SIZE;

  .saflib_ram (NOLOAD):
  {
    __SAFLIB_RAM_START = .;
    __saflib_start__ = .;
    . = ALIGN(4);
    *(.bss.saflib_data)
    . = ALIGN(4);
    __saflib_end__ = .;
  } > m_saflib

  __SAFLIB_RAM_END = ORIGIN(m_saflib) + LENGTH(m_saflib);

  .data : AT(__DATA_ROM)
  {
    . = ALIGN(4);
    __DATA_RAM = .;
    __RAM_START = .;
    __data_start__ = .;      /* Create a global symbol at data start. */
    *(.data)                 /* .data sections */
    *(.data*)                /* .data* sections */
    . = ALIGN(4);
    __data_end__ = .;        /* Define a global symbol at data end. */
  } > m_data

  __DATA_END = __DATA_ROM + (__data_end__ - __data_start__);
  __CODE_ROM = __DATA_END; /* Symbol is used by code initialization. */

  .code : AT(__CODE_ROM)
  {
    . = ALIGN(4);
    __CODE_RAM = .;
    __code_start__ = .;      /* Create a global symbol at code start. */
    __code_ram_start__ = .;
    *(.code_ram .code_ram.*)             /* Custom section for storing code in RAM */
    . = ALIGN(4);
    __code_end__ = .;        /* Define a global symbol at code end. */
    __code_ram_end__ = .;
  } > m_data

  __CODE_END = __CODE_ROM + (__code_end__ - __code_start__);
  __CUSTOM_ROM = __CODE_END;

  /* Custom Section Block that can be used to place data at absolute address. */
  /* Use __attribute__((section (".customSection"))) to place data here. */
  /* Use this section only when MTB (Micro Trace Buffer) is not used, because MTB uses the same RAM area, as described in YTM32B Reference Manual. */
  .customSectionBlock  ORIGIN(m_custom) : AT(__CUSTOM_ROM)
  {
    __customSectionStart = .;
    __customSection_start__ = .;
    KEEP(*(.customSection))  /* Keep section even if not referenced. */
    __customSection_end__ = .;
  } > m_custom
  __CUSTOM_END = __CUSTOM_ROM + (__customSection_end__ - __customSection_start__);

  __ARRAY_ROM = __CUSTOM_END;
  .array : AT(__ARRAY_ROM)
  {
    . = ALIGN(4);
    __ARRAY_RAM = .;
    __array_ram_start__ = .;      /* Create a global symbol at array start. */
    /* preinit data */
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP(*(.preinit_array))
    PROVIDE_HIDDEN (__preinit_array_end = .);

    . = ALIGN(4);
    /* init data */
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array))
    PROVIDE_HIDDEN (__init_array_end = .);

    . = ALIGN(4);
    /* finit data */
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array))
    PROVIDE_HIDDEN (__fini_array_end = .);
    . = ALIGN(4);
    __array_ram_end__ = .;        /* Define a global symbol at array end. */
  }> m_data

  __ARRAY_END = __ARRAY_ROM + (__array_ram_end__ - __array_ram_start__);
  __rom_end   = __ARRAY_END;

  /* Uninitialized data section. */
  .bss (NOLOAD) :
  {
    /* This is used by the startup in order to initialize the .bss section. */
    . = ALIGN(4);
    __BSS_START = .;
    __bss_start__ = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
    __BSS_END = .;
  } > m_data

   /* Put heap section after the program data */
  .heap (NOLOAD) :
  {
    . = ALIGN(8);
    __end__ = .;
    __heap_start__ = .;
    PROVIDE(end = .);
    PROVIDE(_end = .);
    PROVIDE(__end = .);
    __HeapBase = .;
    . += HEAP_SIZE;
    __HeapLimit = .;
    __heap_limit = .;
    __heap_end__ = .;
  } > m_data

  /* Initializes stack on the end of block */
  __StackTop   = ORIGIN(m_stack) + LENGTH(m_stack);
  __StackLimit = __StackTop - STACK_SIZE;
  PROVIDE(__stack = __StackTop);
  __RAM_END = ORIGIN(m_stack) + LENGTH(m_stack); 

  .stack __StackLimit (NOLOAD) :
  {
    . = ALIGN(8);
    __stack_start__ = .;
    . += STACK_SIZE;
    __stack_end__ = .;
  } > m_stack

  .ARM.attributes 0 : { *(.ARM.attributes) }
  
  /* Memory validation */
  ASSERT(__rom_end <= (ORIGIN(m_text) + LENGTH(m_text)), "Region m_text overflowed!")

  ASSERT(__HeapLimit <= ORIGIN(m_stack), "m_data overlaps stack")
  ASSERT(__StackLimit >= ORIGIN(m_stack), "stack exceeds reserved region")
  ASSERT(__StackTop == 0x20004000, "invalid SRAM stack top")
  ASSERT(SIZEOF(.interrupts) == 0xC0, "invalid LE0 vector table size")
}

