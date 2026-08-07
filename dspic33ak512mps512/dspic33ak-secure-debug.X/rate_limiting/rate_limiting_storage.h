/*
© [2026] Microchip Technology Inc. and its subsidiaries.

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
 * @file rate_limiting_storage.h
 * @brief Flash persistence interface for authentication rate limiting state.
 * @details Compile-time embedded structure at fixed flash address, updated at runtime via NVM.
 *          Enables persistent rate limit tracking across power cycles.
 */

#ifndef RATE_LIMITING_STORAGE_H
#define RATE_LIMITING_STORAGE_H

// Section: Included Files
#include <stdint.h>
#include "../../../common/utils/error_codes/error_codes.h"
#include "rate_limiting.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Macro Definitions

/**
 * @brief Flash storage address for rate limiting state.
 * @details Located at 0x81E000 in upper firmware region, far from code/data regions.
 *          Embedded at compile time, updated at runtime via NVM erase/write.
 */
#define RATE_LIMIT_FLASH_ADDRESS 0x81E000

// Section: Data Type Definitions

/**
 * @brief Persistent authentication state structure stored in flash.
 * @details Embedded in program flash at compile time using space(prog) and address attributes.
 *          Updated at runtime via NVM erase/write operations. Survives power cycles.
 */
typedef struct {
    uint8_t failedAttempts;  ///< Number of failed attempts
    uint32_t lastAttemptTime; ///< Timestamp of last attempt
    uint8_t locked;          ///< Lockout status flag
} RATE_LIMIT_FLASH_STORAGE;

// Section: Interface Functions

/**
 * @brief Loads authentication state from embedded flash memory.
 * @details Reads from compile-time embedded structure at RATE_LIMIT_FLASH_ADDRESS.
 *          Validates data and reinitializes if corrupted. No runtime flash operations.
 *
 * @param[out] state Pointer to authentication state structure to populate.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: State loaded and validated.
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 */
Status_E RateLimit_LoadStateFromFlash(AUTHENTICATION_STATE *state);

/**
 * @brief Saves authentication state to embedded flash via NVM operations.
 * @details Erases flash page and writes updated state using NVM controller.
 *          State persists across power cycles.
 *
 * @param[in] state Pointer to authentication state structure to save.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: State successfully written to flash.
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase failed.
 *         - STATUS_ERROR_NVM_WRITE_FAILED: Flash write failed.
 */
Status_E RateLimit_SaveStateToFlash(const AUTHENTICATION_STATE *state);

#ifdef __cplusplus
}
#endif

#endif /* RATE_LIMITING_STORAGE_H */
