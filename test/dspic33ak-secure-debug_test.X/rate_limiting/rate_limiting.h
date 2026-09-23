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
 * @file rate_limiting.h
 * @brief Authentication rate limiting interface to prevent brute-force attacks.
 * @details Provides functions to limit authentication attempts, preventing attackers
 *          from exhaustively trying all possible signatures through repeated attempts.
 */

#ifndef RATE_LIMITING_H
#define RATE_LIMITING_H

// Section: Included Files
#include <stdint.h>
#include "../../../common/utils/error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Macro Definitions

/** @brief Maximum number of failed authentication attempts before lockout */
#define MAX_AUTH_ATTEMPTS 3U

/** @brief Duration in seconds that system remains locked after max attempts exceeded */
#define AUTH_LOCKOUT_DURATION 20U

#define LOCKED_STATE ((uint8_t)1U)
    
#define UNLOCKED_STATE ((uint8_t)0U)
    
// Section: Data Type Definitions

/**
 * @brief Authentication state tracking structure.
 * @details Maintains failed attempt counter, timestamp tracking, and lockout status.
 *          Initialized to all zeros by caller.
 */
typedef struct {
    uint8_t failedAttempts;   ///< Number of failed attempts (0 to MAX_AUTH_ATTEMPTS)
    uint32_t lastAttemptTime; ///< Timestamp (seconds) of most recent attempt
    uint8_t locked;           ///< Lockout status: 0 = unlocked, 1 = locked
} AUTHENTICATION_STATE;

// Section: Interface Functions

/**
 * @brief Checks if authentication is currently allowed or locked.
 * @details Verifies device is not locked. If locked, checks if lockout period
 *          has expired and automatically unlocks device if time has passed.
 *
 * @param[in,out] state Pointer to authentication state structure.
 *                      Modified if lockout period expires (locked = 0).
 *
 * @return Status_E authentication check result:
 *         - STATUS_SUCCESS: Authentication allowed, device not locked.
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *         - STATUS_ERROR_AUTH_LOCKED: Device locked, try again later.
 *
 * @note Automatically unlocks device when lockout duration expires.
 *       Call this function BEFORE attempting authentication to gate access.
 */
Status_E Auth_CheckRateLimit(AUTHENTICATION_STATE *state);

/**
 * @brief Records failed authentication attempt and updates lockout status.
 * @details Increments failed attempt counter. If maximum attempts exceeded,
 *          sets locked flag and configures lockout expiration time.
 *
 * @param[in,out] state Pointer to authentication state structure.
 *                      Updated with new failedAttempts count and lockout status.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: Failure recorded (not yet at max attempts).
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *         - STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED: Maximum attempts reached, device locked.
 *         - STATUS_ERROR_AUTH_LOCKED: Device already locked.
 *
 * @note Must be called after each failed signature verification.
 *       When max attempts reached, further calls return STATUS_ERROR_AUTH_LOCKED.
 */
Status_E Auth_RecordFailure(AUTHENTICATION_STATE *state);

/**
 * @brief Records successful authentication and resets attempt counter.
 * @details Clears failedAttempts counter to zero, unlocks device, and records
 *          timestamp. Enables new authentication attempt cycle.
 *
 * @param[in,out] state Pointer to authentication state structure (AUTHENTICATION_STATE*).
 *                      Reset: failedAttempts = 0, locked = 0
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: Success recorded and counter reset.
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *
 * @note Must be called after SUCCESSFUL signature verification.
 *       Clears lockout status and allows fresh attempt cycle to begin.
 */
Status_E Auth_RecordSuccess(AUTHENTICATION_STATE* state);

/**
 * @brief Queries seconds remaining until device automatically unlocks.
 * @details Returns time remaining in current lockout period. Used for
 *          informing user how long to wait before retry.
 *
 * @param[in] state Pointer to authentication state structure (const AUTHENTICATION_STATE*).
 *
 * @return uint32_t seconds until unlock:
 *         - > 0: Device is locked, return value = seconds remaining.
 *         - 0: Device is not locked or already past unlock time.
 *
 * @note If device not locked, returns 0 even if lockout timer contains old value.
 */
uint32_t Auth_GetSecondsUntilUnlock(const AUTHENTICATION_STATE *state);

/**
 * @brief Gets current timeout elapsed seconds (for persistence).
 * @details Returns timeoutElapsed value for saving to flash.
 *
 * @return uint32_t Current timeout elapsed seconds.
 */
uint32_t Auth_GetTimeoutElapsed(void);

/**
 * @brief Restores timeout counter from persisted value.
 * @details Sets timeoutElapsed to resume counting from where it was when device locked.
 *
 * @param[in] elapsed Timeout elapsed seconds from previous session.
 */
void Auth_SetTimeoutElapsed(uint32_t elapsed);

#ifdef __cplusplus
}
#endif

#endif /* RATE_LIMITING_H */
