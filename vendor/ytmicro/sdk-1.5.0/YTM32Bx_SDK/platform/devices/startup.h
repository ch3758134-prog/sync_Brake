/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file startup.h
 * @version 1.4.1
 * @brief Shared startup declarations for platform/devices.
 */

#ifndef STARTUP_H
#define STARTUP_H

#include <stdint.h>
#include "device_registers.h"

/*!
 * @addtogroup devices_startup
 * @brief Shared startup helpers used during early RAM initialization.
 * @details
 * This header exposes toolchain-specific section-boundary symbols and declares
 * the `init_data_bss()` routine used by the shared startup flow.
 * @{
 */

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @name Linker Section Symbol Access
 * @brief Toolchain-specific macros and symbol declarations used during startup.
 *
 * These definitions expose the start and end addresses of linker-managed
 * sections such as the interrupt vector table, initialized data, BSS, custom
 * data, and RAM-resident code.
 * @{
 */

#if (defined(YTM32B1M_SERIES) || defined(YTM32B1L_SERIES) || defined(YTM32Z1L_SERIES) || \
     defined(YTM32B1H_SERIES) || defined(YTM32Z1M_SERIES) || defined(YTM32Z1DS_SERIES))
    #if (defined(__ICCARM__))
        #define INTERRUPTS_SECTION_START               __section_begin(".intvec")
        #define INTERRUPTS_SECTION_END                 __section_end(".intvec")
        #define BSS_SECTION_START                      __section_begin(".bss")
        #define BSS_SECTION_END                        __section_end(".bss")
        #define DATA_SECTION_START                     __section_begin(".data")
        #define DATA_SECTION_END                       __section_end(".data")
        #define CUSTOMSECTION_SECTION_START            __section_begin(".customSection")
        #define CUSTOMSECTION_SECTION_END              __section_end(".customSection")
        #define CODE_RAM_SECTION_START                 __section_begin("__CODE_RAM")
        #define CODE_RAM_SECTION_END                   __section_end("__CODE_RAM")
        #define DATA_INIT_SECTION_START                __section_begin(".data_init")
        #define DATA_INIT_SECTION_END                  __section_end(".data_init")
        #define CODE_ROM_SECTION_START                 __section_begin("__CODE_ROM")
        #define CODE_ROM_SECTION_END                   __section_end("__CODE_ROM")

    #elif (defined(__ARMCC_VERSION))
        #define INTERRUPTS_SECTION_START               (uint32_t *)__VECTOR_ROM_START
        #define INTERRUPTS_SECTION_END                 (uint32_t *)__VECTOR_ROM_END
        #define BSS_SECTION_START                      (uint32_t *)__BSS_START
        #define BSS_SECTION_END                        (uint32_t *)__BSS_END
        #define DATA_SECTION_START                     (uint32_t *)__DATA_RAM_START
        #define DATA_SECTION_END                       (uint32_t *)__DATA_RAM_END
        #define CUSTOMSECTION_SECTION_START            (uint32_t *)__CUSTOM_SECTION_START
        #define CUSTOMSECTION_SECTION_END              (uint32_t *)__CUSTOM_SECTION_END
        #define CODE_RAM_SECTION_START                 (uint32_t *)__CODE_RAM_START
        #define CODE_RAM_SECTION_END                   (uint32_t *)__CODE_RAM_END

        extern uint32_t __VECTOR_ROM_START;
        extern uint32_t __VECTOR_ROM_END;
        extern uint32_t __BSS_START;
        extern uint32_t __BSS_END;
        extern uint32_t __DATA_RAM_START;
        extern uint32_t __DATA_RAM_END;
        extern uint32_t __CUSTOM_SECTION_START;
        extern uint32_t __CUSTOM_SECTION_END;
        extern uint32_t __CODE_RAM_START;
        extern uint32_t __CODE_RAM_END;
    #else
        #define INTERRUPTS_SECTION_START               ((uint32_t *)&__interrupts_start__)
        #define INTERRUPTS_SECTION_END                 ((uint32_t *)&__interrupts_end__)
        #define BSS_SECTION_START                      ((uint32_t *)&__bss_start__)
        #define BSS_SECTION_END                        ((uint32_t *)&__bss_end__)
        #define DATA_SECTION_START                     ((uint32_t *)&__data_start__)
        #define DATA_SECTION_END                       ((uint32_t *)&__data_end__)
        #define CUSTOMSECTION_SECTION_START            ((uint32_t *)&__customSection_start__)
        #define CUSTOMSECTION_SECTION_END              ((uint32_t *)&__customSection_end__)
        #define CODE_RAM_SECTION_START                 ((uint32_t *)&__code_ram_start__)
        #define CODE_RAM_SECTION_END                   ((uint32_t *)&__code_ram_end__)
        #define ARRAY_RAM_START                        ((uint32_t *)&__array_ram_start__)
        #define ARRAY_RAM_END                          ((uint32_t *)&__array_ram_end__)

        extern uint32_t __interrupts_start__;
        extern uint32_t __interrupts_end__;
        extern uint32_t __bss_start__;
        extern uint32_t __bss_end__;
        extern uint32_t __data_start__;
        extern uint32_t __data_end__;
        extern uint32_t __customSection_start__;
        extern uint32_t __customSection_end__;
        extern uint32_t __code_ram_start__;
        extern uint32_t __code_ram_end__;
        extern uint32_t __array_ram_start__;
        extern uint32_t __array_ram_end__;
    #endif
#endif

/*! @} */ /* End of Linker Section Symbol Access */

/*!
 * @brief Declare the IAR section handles used by `init_data_bss()`.
 */
#if (defined(__ICCARM__))
    #pragma section = ".data"
    #pragma section = ".data_init"
    #pragma section = ".bss"
    #pragma section = ".intvec"
    #pragma section = ".customSection"
    #pragma section = ".customSection_init"
    #pragma section = ".arraySection"
    #pragma section = ".arraySection_init"
    #pragma section = "__CODE_RAM"
    #pragma section = "__CODE_ROM"
#endif

/*!
 * @name Startup Initialization API
 * @brief Shared RAM and vector-table initialization entry point.
 * @{
 */

/*!
 * @brief Initialize RAM-resident sections during early startup.
 *
 * Copies initialized data and RAM-resident code sections from ROM to RAM,
 * clears the zero-initialized section, and relocates the interrupt vector
 * table when the linker configuration requires it.
 */
void init_data_bss(void);

/*! @} */ /* End of Startup Initialization API */

/*! @} */ /* End of devices_startup */

#endif /* STARTUP_H*/
/*******************************************************************************
 * EOF
 ******************************************************************************/
