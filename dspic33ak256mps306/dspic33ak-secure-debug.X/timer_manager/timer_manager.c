/*
Copyright (c) [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip
    software and any derivatives exclusively with Microchip products.
    You are responsible for complying with 3rd party license terms
    applicable to your use of 3rd party software (including open source
    software) that may accompany Microchip software. SOFTWARE IS "AS IS."
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.
*/

/**
 * @file timer_manager.c
 * @brief Centralized timer management implementation.
 * @details Encapsulates TMR1 hardware operations, interrupt handling, and
 *          timeout counter management. Provides clean abstraction for rate
 *          limiting and other modules requiring timer operations.
 */

// Section: Included Files
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include <stdbool.h>
#include "timer_manager.h"
#include "../mcc_generated_files/timer/tmr1.h"
#include "common/utils/debug_log.h"
#include "common/utils/common_strings.h"

// Section: Data Type Definitions

/**
 * @brief Timer state structure for managing individual timer counters and callbacks.
 */
typedef struct {
    volatile uint32_t elapsedSeconds;  ///< Elapsed seconds counter
    volatile bool isRunning;           ///< Timer running state
    volatile TIMER_CALLBACK callback;  ///< Timer callback function
} TIMER_STATE;

// Section: Static Variables

/** @brief State for TMR1 (rate limiting) */
static volatile TIMER_STATE tmr1State = {0, 0, NULL};

/** @brief State for SPI timeout */
static volatile TIMER_STATE spiState = {0, 0, NULL};

/** @brief State for delay timer */
static volatile TIMER_STATE delayState = {0, 0, NULL};

/** @brief Timer manager initialization flag */
static volatile uint8_t isInitialized = 0;

// Section: Interface Functions

Status_E TimerManager_Initialize(void)
{
    if (isInitialized == 1U)
    {
        return STATUS_SUCCESS;
    }

    LOG_DEBUG("Timer mgr init");

    tmr1State.elapsedSeconds = 0;
    tmr1State.isRunning = false;
    tmr1State.callback = NULL;

    spiState.elapsedSeconds = 0;
    spiState.isRunning = false;
    spiState.callback = NULL;

    delayState.elapsedSeconds = 0;
    delayState.isRunning = false;
    delayState.callback = NULL;

    isInitialized = 1;

    return STATUS_SUCCESS;
}

Status_E TimerManager_Start(TIMER_TYPE timerType)
{
    if (!isInitialized)
    {
        LOG_ERROR("Timer mgr not init");
        return STATUS_ERROR_INVALID_PARAMETER;
    }

    switch (timerType)
    {
        case TIMER_TMR1:
            if (!tmr1State.isRunning)
            {
                tmr1State.elapsedSeconds = 0;
                tmr1State.isRunning = true;
                TMR1_Start();
                LOG_DEBUG("TMR1 started");
            }
            return STATUS_SUCCESS;

        case TIMER_SPI_TIMEOUT:
            if (!spiState.isRunning)
            {
                spiState.elapsedSeconds = 0;
                spiState.isRunning = true;
                if (!tmr1State.isRunning) {
                    TMR1_Start();
                    LOG_DEBUG("TMR1 started (SPI)");
                }
            }
            return STATUS_SUCCESS;

        case TIMER_DELAY:
            if (!delayState.isRunning)
            {
                delayState.elapsedSeconds = 0;
                delayState.isRunning = true;
                if (!tmr1State.isRunning) {
                    TMR1_Start();
                    LOG_DEBUG("TMR1 started (delay)");
                }
            }
            return STATUS_SUCCESS;

        default:
            LOG_ERROR("Unknown timer type: " FMT_INT, timerType);
            return STATUS_ERROR_INVALID_PARAMETER;
    }
}

Status_E TimerManager_Stop(TIMER_TYPE timerType)
{
    if (!isInitialized)
    {
        LOG_ERROR("Timer mgr not init");
        return STATUS_ERROR_INVALID_PARAMETER;
    }

    switch (timerType)
    {
        case TIMER_TMR1:
            if (tmr1State.isRunning)
            {
                tmr1State.isRunning = false;
                if (!spiState.isRunning) {
                    TMR1_Stop();
                }
                (void)printf("\r\n[INFO] TMR1 stopped. Timeout counter = %lu", tmr1State.elapsedSeconds);
            }
            return STATUS_SUCCESS;

        case TIMER_SPI_TIMEOUT:
            if (spiState.isRunning)
            {
                spiState.isRunning = false;
                if (!tmr1State.isRunning) {
                    TMR1_Stop();
                }
                (void)printf("\r\n[INFO] SPI timeout timer stopped. Elapsed = %lu seconds", spiState.elapsedSeconds);
            }
            return STATUS_SUCCESS;

        case TIMER_DELAY:
            if (delayState.isRunning)
            {
                delayState.isRunning = false;
                if (!tmr1State.isRunning && !spiState.isRunning) {
                    TMR1_Stop();
                }
            }
            return STATUS_SUCCESS;

        default:
            (void)printf("\r\n[ERROR] Unknown timer type: %d", timerType);
            return STATUS_ERROR_INVALID_PARAMETER;
    }
}

bool TimerManager_IsRunning(TIMER_TYPE timerType)
{
    switch (timerType)
    {
        case TIMER_TMR1:
            return tmr1State.isRunning;

        case TIMER_SPI_TIMEOUT:
            return spiState.isRunning;

        case TIMER_DELAY:
            return delayState.isRunning;

        default:
            return 0;
    }
}

uint32_t TimerManager_GetElapsedSeconds(void)
{
    return tmr1State.elapsedSeconds;
}

uint32_t TimerManager_GetElapsedSecondsByType(TIMER_TYPE timerType)
{
    switch (timerType)
    {
        case TIMER_TMR1:
            return tmr1State.elapsedSeconds;

        case TIMER_SPI_TIMEOUT:
            return spiState.elapsedSeconds;

        case TIMER_DELAY:
            return delayState.elapsedSeconds;

        default:
            return 0;
    }
}

bool TimerManager_HasTimedOut(TIMER_TYPE timerType, uint32_t timeoutSeconds)
{
    uint32_t elapsed = TimerManager_GetElapsedSecondsByType(timerType);
    return (elapsed >= timeoutSeconds);
}

Status_E TimerManager_ResetCounter(void)
{
    tmr1State.elapsedSeconds = 0;
    (void)printf("\r\n[INFO] TMR1 timeout counter reset to 0");
    return STATUS_SUCCESS;
}

Status_E TimerManager_SetElapsedSeconds(uint32_t elapsed)
{
    tmr1State.elapsedSeconds = elapsed;
    (void)printf("\r\n[INFO] TMR1 timeout counter restored: %lu seconds elapsed", elapsed);
    return STATUS_SUCCESS;
}

Status_E TimerManager_RegisterCallback(TIMER_TYPE timerType, TIMER_CALLBACK callback)
{
    switch (timerType)
    {
        case TIMER_TMR1:
            tmr1State.callback = callback;
            if (callback == NULL) {
                (void)printf("\r\n[INFO] TMR1 callback unregistered");
            } else {
                (void)printf("\r\n[INFO] TMR1 callback registered");
            }
            return STATUS_SUCCESS;

        case TIMER_SPI_TIMEOUT:
            spiState.callback = callback;
            if (callback == NULL) {
                (void)printf("\r\n[INFO] SPI timeout callback unregistered");
            } else {
                (void)printf("\r\n[INFO] SPI timeout callback registered");
            }
            return STATUS_SUCCESS;

        default:
            return STATUS_ERROR_INVALID_PARAMETER;
    }
}

void TimerManager_TMR1_InterruptHandler(void)
{
    if (tmr1State.isRunning)
    {
        tmr1State.elapsedSeconds++;
        if (tmr1State.callback != NULL)
        {
            tmr1State.callback(TIMER_TMR1);
        }
    }

    if (spiState.isRunning)
    {
        spiState.elapsedSeconds++;
        if (spiState.callback != NULL)
        {
            spiState.callback(TIMER_SPI_TIMEOUT);
        }
    }

    if (delayState.isRunning)
    {
        delayState.elapsedSeconds++;
        if (delayState.callback != NULL)
        {
            delayState.callback(TIMER_DELAY);
        }
    }
}

/**
 * @brief Legacy callback name for compatibility with existing interrupt handlers.
 * @details Maps to new timer manager interrupt handler. This function should
 *          be called from the hardware TMR1 interrupt handler in interrupt.c.
 */
void TMR1_TimeoutCallback(void)
{
    TimerManager_TMR1_InterruptHandler();
}
