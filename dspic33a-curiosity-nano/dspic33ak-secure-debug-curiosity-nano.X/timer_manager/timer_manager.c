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

/**
 * @brief Essentially Boolean constants (MISRA C:2025 Rule 10.3).
 * @details true/false from <stdbool.h> expand to int constants, so assigning
 *          them to a bool object mixes essential type categories. Comparison
 *          expressions are essentially Boolean and avoid a cast (Rule 10.5).
 */
static const bool TM_TRUE  = (1U == 1U);
static const bool TM_FALSE = (1U == 0U);

/** @brief State for TMR1 (rate limiting) */
static volatile TIMER_STATE tmr1State = {0, 0, NULL};

/** @brief State for SPI timeout */
static volatile TIMER_STATE spiState = {0, 0, NULL};

/** @brief State for delay timer */
static volatile TIMER_STATE delayState = {0, 0, NULL};

/** @brief Timer manager initialization flag */
static volatile uint8_t isInitialized = 0;

// Section: Local Functions

/**
 * @brief Reads the running flag of a timer.
 * @details Performs a single volatile read into a local so that callers never
 *          access a volatile object directly inside a larger expression
 *          (MISRA C:2025 Rules 13.2 and 13.5).
 *
 * @param[in] state Timer state to read.
 *
 * @retval true  The timer is running.
 * @retval false The timer is stopped.
 */
static bool ReadRunning(const volatile TIMER_STATE *state)
{
    bool running = state->isRunning;
    return running;
}

/**
 * @brief Reads the elapsed-seconds counter of a timer.
 * @details Performs a single volatile read into a local, as described for
 *          ReadRunning().
 *
 * @param[in] state Timer state to read.
 *
 * @return Elapsed seconds counted since the timer was started.
 */
static uint32_t ReadElapsed(const volatile TIMER_STATE *state)
{
    uint32_t elapsed = state->elapsedSeconds;
    return elapsed;
}

// Section: Interface Functions

Status_E TimerManager_Initialize(void)
{
    if (isInitialized == 1U)
    {
        return STATUS_SUCCESS;
    }

    LOG_DEBUG("Timer mgr init");

    tmr1State.elapsedSeconds = 0;
    tmr1State.isRunning = TM_FALSE;
    tmr1State.callback = NULL;

    spiState.elapsedSeconds = 0;
    spiState.isRunning = TM_FALSE;
    spiState.callback = NULL;

    delayState.elapsedSeconds = 0;
    delayState.isRunning = TM_FALSE;
    delayState.callback = NULL;

    isInitialized = 1;

    return STATUS_SUCCESS;
}

Status_E TimerManager_Start(TIMER_TYPE timerType)
{
    if (isInitialized != 1U)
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
                tmr1State.isRunning = TM_TRUE;
                TMR1_Start();
                LOG_DEBUG("TMR1 started");
            }
            return STATUS_SUCCESS;

        case TIMER_SPI_TIMEOUT:
            if (!spiState.isRunning)
            {
                spiState.elapsedSeconds = 0;
                spiState.isRunning = TM_TRUE;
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
                delayState.isRunning = TM_TRUE;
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
    if (isInitialized != 1U)
    {
        LOG_ERROR("Timer mgr not init");
        return STATUS_ERROR_INVALID_PARAMETER;
    }

    switch (timerType)
    {
        case TIMER_TMR1:
        {
            bool tmr1Run = ReadRunning(&tmr1State);
            if (tmr1Run)
            {
                tmr1State.isRunning = TM_FALSE;
                bool spiRun = ReadRunning(&spiState);
                if (!spiRun) {
                    TMR1_Stop();
                }
                uint32_t elapsed = ReadElapsed(&tmr1State);
                (void)printf("\r\n[INFO] TMR1 stopped. Timeout counter = %lu", elapsed);
            }
            return STATUS_SUCCESS;
        }

        case TIMER_SPI_TIMEOUT:
        {
            bool spiRun = ReadRunning(&spiState);
            if (spiRun)
            {
                spiState.isRunning = TM_FALSE;
                bool tmr1Run = ReadRunning(&tmr1State);
                if (!tmr1Run) {
                    TMR1_Stop();
                }
                uint32_t elapsed = ReadElapsed(&spiState);
                (void)printf("\r\n[INFO] SPI timeout timer stopped. Elapsed = %lu seconds", elapsed);
            }
            return STATUS_SUCCESS;
        }

        case TIMER_DELAY:
        {
            bool delayRun = ReadRunning(&delayState);
            if (delayRun)
            {
                delayState.isRunning = TM_FALSE;
                bool tmr1Run = ReadRunning(&tmr1State);
                bool spiRun  = ReadRunning(&spiState);
                if (!tmr1Run && !spiRun) {
                    TMR1_Stop();
                }
            }
            return STATUS_SUCCESS;
        }

        default:
            (void)printf("\r\n[ERROR] Unknown timer type: %d", timerType);
            return STATUS_ERROR_INVALID_PARAMETER;
    }
}

bool TimerManager_IsRunning(TIMER_TYPE timerType)
{
    bool running = TM_FALSE;

    switch (timerType)
    {
        case TIMER_TMR1:
            running = ReadRunning(&tmr1State);
            break;

        case TIMER_SPI_TIMEOUT:
            running = ReadRunning(&spiState);
            break;

        case TIMER_DELAY:
            running = ReadRunning(&delayState);
            break;

        default:
            /* Unknown timer type: return the initialized value (false) */
            break;
    }

    return running;
}

uint32_t TimerManager_GetElapsedSeconds(void)
{
    uint32_t elapsed = ReadElapsed(&tmr1State);
    return elapsed;
}

uint32_t TimerManager_GetElapsedSecondsByType(TIMER_TYPE timerType)
{
    uint32_t elapsed = 0U;

    switch (timerType)
    {
        case TIMER_TMR1:
            elapsed = ReadElapsed(&tmr1State);
            break;

        case TIMER_SPI_TIMEOUT:
            elapsed = ReadElapsed(&spiState);
            break;

        case TIMER_DELAY:
            elapsed = ReadElapsed(&delayState);
            break;

        default:
            /* Unknown timer type: return the initialized value (0) */
            break;
    }

    return elapsed;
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

/**
 * @brief Services one timer on a TMR1 tick.
 * @details Increments the elapsed counter if the timer is running and invokes
 *          its callback, if registered. Each volatile object is read once into
 *          a local so that no expression contains more than one volatile
 *          access (MISRA C:2025 Rules 13.2 and 13.5).
 *
 * @param[in,out] state Timer state to service.
 * @param[in]     type  Timer type passed to the callback.
 */
static void ServiceTimer(volatile TIMER_STATE *state, TIMER_TYPE type)
{
    bool running = state->isRunning;

    if (running)
    {
        uint32_t elapsed = state->elapsedSeconds;
        state->elapsedSeconds = elapsed + 1U;

        TIMER_CALLBACK cb = state->callback;
        if (cb != NULL)
        {
            cb(type);
        }
    }
}

/**
 * @brief TMR1 one-second tick handler for the timer manager.
 * @details Called from TMR1_TimeoutCallback() in interrupt context once per
 *          TMR1 period (1 second). Services the TMR1, SPI timeout and delay
 *          timers in that order. For each running timer, increments its
 *          elapsed-seconds counter and invokes its registered callback, if any.
 *
 * @note Runs in interrupt context; registered callbacks must be kept short.
 *       Not intended for direct use by application code.
 */
void TimerManager_TMR1_InterruptHandler(void)
{
    ServiceTimer(&tmr1State, TIMER_TMR1);
    ServiceTimer(&spiState, TIMER_SPI_TIMEOUT);
    ServiceTimer(&delayState, TIMER_DELAY);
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
