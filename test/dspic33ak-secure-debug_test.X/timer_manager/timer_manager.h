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
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OF THE DAMAGES ARE
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.
*/

/**
 * @file timer_manager.h
 * @brief Centralized timer management interface.
 * @details Provides abstraction layer for timer operations, encapsulating
 *          TMR1 hardware interactions and timeout counter management.
 *          Simplifies integration across rate limiting and other modules.
 */

#ifndef TIMER_MANAGER_H
#define TIMER_MANAGER_H

// Section: Included Files
#include <stdint.h>
#include <stdbool.h>
#include "../../../common/utils/error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Data Type Definitions

/**
 * @brief Timer types supported by the manager.
 */
typedef enum {
    TIMER_TMR1,           ///< Primary rate limiting timeout timer
    TIMER_SPI_TIMEOUT,    ///< SPI operation timeout timer
    TIMER_DELAY,          ///< Blocking delay timer
} TIMER_TYPE;

/**
 * @brief Timer callback function type.
 * @details Called when timer interval expires or on timer tick.
 * @param[in] timerType The timer that triggered the callback.
 */
typedef void (*TIMER_CALLBACK)(TIMER_TYPE timerType);

// Section: Interface Functions

/**
 * @brief Initializes the timer manager subsystem.
 * @details Resets timeout counters and flags for all managed timers.
 *          Must be called once at system startup. Assumes TMR1 hardware
 *          is already initialized by system initialization code.
 *
 * @return Status_E initialization result:
 *         - STATUS_SUCCESS: Timer manager initialized and ready.
 *
 * @note Safe to call multiple times (subsequent calls are no-op).
 */
Status_E TimerManager_Initialize(void);

/**
 * @brief Starts a timer.
 * @details Enables timer and begins counting. If timer already running,
 *          this resets the counter.
 *
 * @param[in] timerType Timer to start (e.g., TIMER_TMR1).
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: Timer started successfully.
 *         - STATUS_ERROR_INVALID_PARAMETER: Unknown timer type.
 *
 * @note Timer must be initialized via TimerManager_Initialize() first.
 */
Status_E TimerManager_Start(TIMER_TYPE timerType);

/**
 * @brief Stops a running timer.
 * @details Marks timer as stopped. Hardware TMR1 is only halted when all
 *          managed timers (TMR1 and SPI_TIMEOUT) are stopped.
 *          Safe to call on already-stopped timer.
 *
 * @param[in] timerType Timer to stop (e.g., TIMER_TMR1).
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: Timer stopped successfully.
 *         - STATUS_ERROR_INVALID_PARAMETER: Timer manager not initialized or unknown timer type.
 */
Status_E TimerManager_Stop(TIMER_TYPE timerType);

/**
 * @brief Checks if a timer is currently running.
 *
 * @param[in] timerType Timer to check (e.g., TIMER_TMR1).
 *
 * @return bool Timer state: false = stopped, true = running.
 */
bool TimerManager_IsRunning(TIMER_TYPE timerType);

/**
 * @brief Gets elapsed time for TMR1 in seconds.
 *
 * @return uint32_t Seconds elapsed since timer started (0 if not running).
 */
uint32_t TimerManager_GetElapsedSeconds(void);

/**
 * @brief Gets elapsed time for a specific timer type in seconds.
 *
 * @param[in] timerType The timer type to query (e.g., TIMER_SPI_TIMEOUT).
 *
 * @return uint32_t Seconds elapsed for the specified timer.
 */
uint32_t TimerManager_GetElapsedSecondsByType(TIMER_TYPE timerType);

/**
 * @brief Checks if a timer has exceeded the given timeout duration.
 *
 * @param[in] timerType The timer type to check.
 * @param[in] timeoutSeconds The timeout threshold in seconds.
 *
 * @return bool Timeout status: false = not timed out, true = timed out.
 */
bool TimerManager_HasTimedOut(TIMER_TYPE timerType, uint32_t timeoutSeconds);

/**
 * @brief Resets elapsed time counter to zero.
 *
 * @return Status_E operation result (STATUS_SUCCESS on success).
 */
Status_E TimerManager_ResetCounter(void);

/**
 * @brief Sets elapsed time counter to specific value (for persistence).
 *
 * @param[in] elapsed Seconds to restore (typically from saved state).
 *
 * @return Status_E operation result (STATUS_SUCCESS on success).
 */
Status_E TimerManager_SetElapsedSeconds(uint32_t elapsed);

/**
 * @brief Registers or unregisters callback function for timer tick.
 *
 * @param[in] timerType Timer to associate callback with.
 * @param[in] callback Function pointer called every second (NULL to unregister).
 *
 * @return Status_E operation result (STATUS_SUCCESS on success).
 *
 * @note Callback runs in interrupt context - keep it short.
 */
Status_E TimerManager_RegisterCallback(TIMER_TYPE timerType, TIMER_CALLBACK callback);

/**
 * @brief Internal interrupt handler for TMR1 timeout.
 * @details Called from hardware interrupt handler every second.
 *          NOT intended for direct use by application code.
 */
void TimerManager_TMR1_InterruptHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* TIMER_MANAGER_H */
