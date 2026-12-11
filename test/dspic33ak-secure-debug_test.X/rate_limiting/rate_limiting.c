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
 * @file rate_limiting.c
 * @brief Authentication rate limiting implementation.
 * @details Implements failed attempt tracking, lockout management, and auto-unlock
 *          to prevent brute-force attacks on signature verification.
 */

// Section: Included Files
#include "rate_limiting.h"
#include "../timer_manager/timer_manager.h"
#include <stdio.h>
#include <string.h>

// Section: Interface Functions

/**
 * @brief Checks if authentication is currently allowed or locked.
 * @details If device locked, checks if lockout period has expired.
 *          If expired, automatically unlocks device.
 */
Status_E Auth_CheckRateLimit(AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    /* Not locked - authentication allowed */
    if (state->locked == UNLOCKED_STATE) {
        (void)TimerManager_ResetCounter();
        return STATUS_SUCCESS;
    }

    /* Check if lockout period (AUTH_LOCKOUT_DURATION seconds) has expired */
    uint32_t elapsed = TimerManager_GetElapsedSeconds();

    if (elapsed >= AUTH_LOCKOUT_DURATION) {
        /* Lockout period expired - unlock device */
        (void)printf("\r\n[INFO] Authentication lockout period expired. System unlocked.");
        state->locked = 0;
        state->failedAttempts = 0;
        state->lastAttemptTime = 0;
        (void)TimerManager_Stop(TIMER_TMR1);

        (void)printf("\r\n[INFO] Saving unlocked state to flash.");
        /* Call save function - will be handled by the caller */

        return STATUS_SUCCESS;
    }

    /* Still locked */
    uint32_t secondsRemaining = AUTH_LOCKOUT_DURATION - elapsed;
    (void)printf("\r\n[ERROR] Authentication locked. Try again in %lu seconds.", secondsRemaining);

    return Status_LogErrorWithMessage(STATUS_ERROR_AUTH_LOCKED,
                                     "Too many failed authentication attempts");
}

/**
 * @brief Records failed authentication attempt and updates lockout status.
 * @details Increments failed attempt counter. If maximum attempts exceeded,
 *          locks device for AUTH_LOCKOUT_DURATION seconds.
 */
Status_E Auth_RecordFailure(AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    /* Already locked */
    if (state->locked == LOCKED_STATE) {
        return STATUS_ERROR_AUTH_LOCKED;
    }

    /* Increment failed attempts */
    state->failedAttempts++;
    state->lastAttemptTime = 0;  /* Will be set when locked */

    (void)printf("\r\n[WARNING] Authentication failed. Attempt %d of %d",
           state->failedAttempts, MAX_AUTH_ATTEMPTS);

    /* Check if max attempts exceeded */
    if (state->failedAttempts >= MAX_AUTH_ATTEMPTS) {
        /* Lock the device */
        state->locked = 1;
        state->lastAttemptTime = 0;  /* Will store timeoutElapsed in flash */

        (void)printf("\r\n[ERROR] Maximum authentication attempts exceeded!");
        (void)printf("\r\n[ERROR] System locked for %d seconds.", AUTH_LOCKOUT_DURATION);

        /* Start timer to count timeout seconds */
        (void)TimerManager_ResetCounter();
        (void)TimerManager_Start(TIMER_TMR1);
        (void)printf("\r\n[INFO] Timeout tracking started.");

        return Status_LogErrorWithMessage(STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED,
                                         "Authentication rate limit exceeded");
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Records successful authentication and resets attempt counter.
 * @details Clears failed_attempts, unlocks device, records timestamp.
 */
Status_E Auth_RecordSuccess(AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    /* Only reset counters if there were previous failed attempts */
    if (state->failedAttempts > 0U) {
        (void)printf("\r\n[INFO] Failed attempt counter reset (was %d).", state->failedAttempts);
        uint8_t wasLocked = state->locked;
        state->failedAttempts = 0;
        state->locked = 0;
        state->lastAttemptTime = 0;

        /* Stop timer and reset counter only if we were locked */
        if (wasLocked == LOCKED_STATE) {
            (void)TimerManager_Stop(TIMER_TMR1);
            (void)TimerManager_ResetCounter();
            (void)printf("\r\n[INFO] Timeout tracking stopped. Counter reset.");
        }
    } else {
        (void)printf("\r\n[INFO] No previous failures - counter already at 0.");
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Queries seconds remaining until device automatically unlocks.
 * @details Returns 0 if not locked or lockout expired.
 */
uint32_t Auth_GetSecondsUntilUnlock(const AUTHENTICATION_STATE *state)
{
    if (state == NULL || state->locked == UNLOCKED_STATE) {
        return 0;
    }

    uint32_t elapsed = TimerManager_GetElapsedSeconds();

    if (elapsed >= AUTH_LOCKOUT_DURATION) {
        return 0;  /* Already unlocked */
    }

    return AUTH_LOCKOUT_DURATION - elapsed;
}

/**
 * @brief Gets current timeout elapsed seconds (for persistence to flash).
 * @details Returns timer manager counter value so it can be saved and restored.
 */
uint32_t Auth_GetTimeoutElapsed(void)
{
    return TimerManager_GetElapsedSeconds();
}

/**
 * @brief Restores timeout counter from persisted flash value.
 * @details Called on startup to resume timeout counting from previous session.
 */
void Auth_SetTimeoutElapsed(uint32_t elapsed)
{
    (void)TimerManager_SetElapsedSeconds(elapsed);
}