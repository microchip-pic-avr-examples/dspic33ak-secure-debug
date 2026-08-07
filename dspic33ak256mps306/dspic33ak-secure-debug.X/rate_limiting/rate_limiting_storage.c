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
 * @file rate_limiting_storage.c
 * @brief Flash persistence implementation for authentication rate limiting state.
 * @details Compile-time structure embedded at fixed address, updated at runtime via NVM.
 */

// Section: Included Files
#include "rate_limiting_storage.h"
#include "../../../common/utils/nvm/nvm.h"
#include <string.h>
#include <stdio.h>

// Section: Static Variables

/**
 * @brief Persistent rate limit state embedded in flash at compile time.
 * @details Structure placed at RATE_LIMIT_FLASH_ADDRESS using space(prog) and address attributes.
 *          Updated at runtime via NVM erase/write operations.
 *          Initial values: all zeros (unlocked, no failed attempts).
 */
const RATE_LIMIT_FLASH_STORAGE __attribute__((space(prog), address(RATE_LIMIT_FLASH_ADDRESS)))
    rateLimitFlashData = {
    .failedAttempts = 0,
    .lastAttemptTime = 0,
    .locked = 0,
};

// Section: Interface Functions

/**
 * @brief Loads authentication state from embedded flash memory.
 * @details Reads persisted rate limiting state from compile-time embedded structure.
 *          Validates data and reinitializes if corrupted.
 */
Status_E RateLimit_LoadStateFromFlash(AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    const uint32_t *flashPtr = (const uint32_t *) RATE_LIMIT_FLASH_ADDRESS;

    uint32_t word0 = flashPtr[0];
    uint32_t word1 = flashPtr[1];
    uint32_t word2 = flashPtr[2];

    state->failedAttempts = (uint8_t)(word0 & 0xFFU);
    state->lastAttemptTime = word1;  /* Stores timeoutElapsed when locked */
    state->locked = (uint8_t)(word2 & 0xFFU);

    if (state->failedAttempts > MAX_AUTH_ATTEMPTS || state->locked > LOCKED_STATE) {
        (void)printf("\r\n[WARNING] Invalid rate limit data in flash, reinitializing...");
        (void)memset(state, 0, sizeof(AUTHENTICATION_STATE));
        return STATUS_SUCCESS;
    }

    (void)printf("\r\n[INFO] Rate limit state loaded from flash (0x%08X):", RATE_LIMIT_FLASH_ADDRESS);
    (void)printf("\r\n       failedAttempts=%d, locked=%d",
           state->failedAttempts, state->locked);
    
    return STATUS_SUCCESS;
}

/**
 * @brief Saves authentication state to embedded flash via NVM operations.
 * @details Erases flash page and writes updated state structure using NVM controller.
 *          Packs AuthenticationState_T into 4 uint32_t words for 128-bit write.
 */
Status_E RateLimit_SaveStateToFlash(const AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    (void)printf("\r\n[INFO] Saving rate limit state to flash (addr=0x%08X)", RATE_LIMIT_FLASH_ADDRESS);

    /* Note: For locked state, lastAttemptTime stores timeoutElapsed for persistence */
    uint32_t word0 = (uint32_t)state->failedAttempts;
    uint32_t word1 = (uint32_t)state->lastAttemptTime;
    uint32_t word2 = ((uint32_t)state->locked);
    uint32_t word3 = 0xFFFFFFFFU;

    Status_E eraseStatus = NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS);
    if (IS_ERROR(eraseStatus)) {
        (void)printf("\r\n[ERROR] Failed to erase rate limit flash page");
        return eraseStatus;
    }

    Status_E writeStatus = NVM_WordWrite(RATE_LIMIT_FLASH_ADDRESS, word0, word1, word2, word3);
    if (IS_ERROR(writeStatus)) {
        (void)printf("\r\n[ERROR] Failed to write rate limit state to flash");
        return writeStatus;
    }

    (void)printf("\r\n[INFO] Rate limit state successfully saved to flash");
    return STATUS_SUCCESS;
}
