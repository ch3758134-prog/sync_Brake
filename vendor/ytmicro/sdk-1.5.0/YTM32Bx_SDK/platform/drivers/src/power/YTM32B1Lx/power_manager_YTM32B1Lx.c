/*
 * Copyright 2020-2025 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file power_manager_YTM32B1Lx.c
 * @version 1.5.0
 *
 * @brief Power Manager - YTM32B1Lx platform-specific implementation.
 *
 * This file implements the platform-specific POWER_SYS_Do* functions
 * for the YTM32B1L series MCUs. It handles ARM SCB, PCU, CMU, and
 * SysTick register manipulation for power mode transitions.
 */

#include <stddef.h>
#include "power_manager.h"
#include "clock_manager.h"

/*! @brief Power manager internal state instance. */
power_manager_state_t gPowerManagerState;

/*******************************************************************************
 * INTERNAL FUNCTIONS
 ******************************************************************************/
static status_t POWER_SYS_SwitchToLowPowerMode(const power_manager_user_config_t * const configPtr);

/*******************************************************************************
 * Platform Initialization
 ******************************************************************************/

/*!
 * @brief Perform platform-specific power manager initialization.
 *
 * @code{.c}
 *
 *  power_manager_user_config_t sleepConfig = {
 *     .powerMode = POWER_MANAGER_SLEEP,
 *     .sleepOnExitValue = false,
 *  };
 *
 *  power_manager_user_config_t deepsleepConfig = {
 *     .powerMode = POWER_MANAGER_DEEPSLEEP,
 *     .sleepOnExitValue = false,
 *  };
 *
 *  power_manager_user_config_t const * powerConfigsArr[] = {
 *     &sleepConfig,
 *     &deepsleepConfig
 *  };
 *
 *  power_manager_callback_user_config_t callbackCfg0 = {
 *     .callbackFunction                     = &callback0,
 *     .callbackType                         = POWER_MANAGER_CALLBACK_BEFORE_AFTER,
 *     .callbackData                         = (void *)0,
 *  };
 *
 *  power_manager_callback_user_config_t const * callbacksConfigsArr[] = {
 *     &callbackCfg0
 *  };
 *
 *  status_t callback0(power_manager_notify_struct_t * notify,
 *                                      power_manager_callback_data_t * dataPtr)
 *  {
 *   status_t ret = STATUS_SUCCESS;
 *   ...
 *   return ret;
 *  }
 *
 *  int main(void)
 *  {
 *   status_t ret = STATUS_SUCCESS;
 *
 *   POWER_SYS_Init(&powerConfigsArr, 2U, &powerStaticCallbacksConfigsArr, 1U);
 *
 *   ret = POWER_SYS_SetMode(0U, POWER_MANAGER_POLICY_AGREEMENT);
 *
 *   if (ret != STATUS_SUCCESS)
 *   {
 *     return -1;
 *   }
 *   return 0;
 *  }
 *
 * @endcode
 */
status_t POWER_SYS_DoInit(void)
{
    return STATUS_SUCCESS;
}

/*!
 * @brief Perform platform-specific power manager de-initialization.
 */
status_t POWER_SYS_DoDeinit(void)
{
    /* Biasing disabled, core logic can run in full performance */
    status_t status = STATUS_SUCCESS;

    return status;
}

/*******************************************************************************
 * Platform Mode Control
 ******************************************************************************/

/*!
 * @brief Perform platform-specific power mode switch.
 */
status_t POWER_SYS_DoSetMode(const power_manager_user_config_t * const configPtr)
{
    return POWER_SYS_SwitchToLowPowerMode(configPtr);

}

/*!
 * @brief Get the currently active hardware power mode.
 */
power_mode_stat_t POWER_SYS_GetCurrentMode(power_manager_user_config_t *configPtr)
{
    power_mode_stat_t retVal;

    switch (configPtr->powerMode)
    {
        /* Run mode */
        case POWER_MANAGER_RUN:
            retVal = STAT_RUN;
            break;
        /* Sleep mode */
        case POWER_MANAGER_SLEEP:
            retVal = STAT_SLEEP;
            break;
        case POWER_MANAGER_DEEPSLEEP:
            retVal = STAT_DEEPSLEEP;
            break;
        /* This should never happen - core has to be in some run mode to execute code */
        default:
            retVal = STAT_INVALID;
            break;
    }

    return retVal;
}

/*******************************************************************************
 * Internal: Low-Power Mode Switch
 ******************************************************************************/

/*!
 * @brief Switch to a low-power mode by configuring SCB, PCU, and executing WFI.
 *
 * Handles CMU disable/restore, SysTick disable/restore, and FXOSC
 * wait-for-valid after wakeup.
 */
static status_t POWER_SYS_SwitchToLowPowerMode(const power_manager_user_config_t * const configPtr)
{
    uint32_t systickCSR;
    status_t status = STATUS_SUCCESS;
#if defined(FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT) && (FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT == 0)
    uint32_t cmuCtrl = SCU->CMU_CTRL;
#else
    uint32_t cmuCtrl = CMU0->CTRL;
#endif
    /* Configure the hardware layer */
    switch (configPtr->powerMode)
    {
        /* Very low power stop mode */
        case POWER_MANAGER_RUN:
            /* Nothing to do */
            status = STATUS_SUCCESS;
            break;
        /* Very low power stop mode */
        case POWER_MANAGER_SLEEP:
            SCB->SCR &= ~(SCB_SCR_SLEEPDEEP_Msk);
            break;
        case POWER_MANAGER_DEEPSLEEP:
            SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
            PCU->CSR &= ~(PCU_CSR_PMCLPEN_MASK);
            break;
        case POWER_MANAGER_STANDBY:
            SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
            PCU->CSR |= (PCU_CSR_PMCLPEN_MASK);
            break;
        default:
            /* Not valid power mode */
            status = STATUS_ERROR;
            break;
    }

    if ((configPtr->powerMode == POWER_MANAGER_SLEEP) ||
        (configPtr->powerMode == POWER_MANAGER_DEEPSLEEP) ||
        (configPtr->powerMode == POWER_MANAGER_STANDBY))
    {
        if (configPtr->sleepOnExitValue)
        {
            SCB->SCR |= SCB_SCR_SLEEPONEXIT_Msk;
        }
        else
        {
            SCB->SCR &= ~(SCB_SCR_SLEEPONEXIT_Msk);
        }
        /* Disable CMU before entering low power mode */
    #if defined(FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT) && (FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT == 0)
        /* Disable CMU. */
        SCU->CMU_CTRL = 0;
        SCU->CMUSTS = SCU->CMUSTS;
    #else
        /* Disable CMU. */
        CMU0->CTRL = 0;
        CMU0->STS = CMU0->STS;
    #endif
        /* Disable systick before entering low power mode */
        systickCSR = SysTick->CTRL;
        SysTick->CTRL = 0x00;
        /* Clear systick pending, to prevent immediate wake-up after sleep. */
        SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk;
    
        __ISB();
        __DSB();
        STANDBY();
    
        /* Clear SLEEPDEEP bit to avoid RTOS tickless idle getting into deepsleep mode */
        SCB->SCR &= ~(SCB_SCR_SLEEPDEEP_Msk);
        
        /* Restore systick */
        SysTick->CTRL = systickCSR;
    
        if ((SCU->FXOSC_CTRL & SCU_FXOSC_CTRL_FXOSC_EN_MASK) != 0U)
        {
            status = CLOCK_SYS_WaitFXOSCValid();
        }
        /* Restore CMU control register */
    #if defined(FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT) && (FEATURE_SOC_HAS_SEPARATE_CMU_AND_CLKOUT == 0)
        SCU->CMU_CTRL = cmuCtrl;
    #else
        CMU0->CTRL = cmuCtrl;
    #endif
    }

    return status;
}




/*******************************************************************************
 * EOF
 ******************************************************************************/
