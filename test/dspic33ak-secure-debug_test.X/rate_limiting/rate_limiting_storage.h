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
 * @file rate_limiting_storage.h
 * @brief Flash persistence interface for authentication rate limiting state.
 * @details Ping-pong flash storage with magic word, version, sequence counter, and CRC32 checksum.
 *          Provides power-loss protection and fail-closed behavior on corruption.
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
 * @brief Flash storage address for rate limiting state (Slot A).
 * @details Located at 0x83E000, the first 4KB erase page of the 8KB protected
 *          FPR1 region (0x83E000 - 0x83FFFF).
 *          dsPIC33AK256MPS306: 256KB flash ends at 0x840000.
 *          Slot A: 0x83E000 (page 0x3E), Slot B: 0x83F000 (page 0x3F).
 *          Each slot owns its own 4KB erase page.
 */
#define RATE_LIMIT_FLASH_ADDRESS 0x83E000U

/**
 * @brief Flash storage address for rate limiting state (Slot B - ping-pong).
 * @details Second storage slot for power-loss protection.
 *          Located at 0x83F000, the last 4KB page of flash (ends at 0x83FFFF).
 *          Separate erase page from Slot A, so erasing one slot never
 *          destroys the other.
 */
#define RATE_LIMIT_FLASH_ADDRESS_SLOT_B 0x83F000U

/**
 * @brief Magic word identifying valid rate limit flash structure.
 * @details Value 0x524C4D47 = ASCII "RLMG" (Rate Limit MaGic).
 *          Used to distinguish initialized data from erased flash or corruption.
 */
#define RATE_LIMIT_MAGIC 0x524C4D47U

/**
 * @brief Structure version number for compatibility checking.
 * @details Increment when structure layout changes to prevent version mismatch issues.
 */
#define RATE_LIMIT_VERSION 1U

// Section: Data Type Definitions

/**
 * @brief Persistent authentication state structure stored in flash with integrity protection.
 * @details Uses ping-pong buffering with sequence counter to survive power loss during writes.
 *          CRC32 checksum detects corruption. Magic word distinguishes first boot from corruption.
 *          All fields are uint32_t for natural alignment (no padding issues).
 *          Padded to 32 bytes (8 words) to match NVM write granularity (2 × 16-byte writes).
 */
typedef struct {
    uint32_t magic;           ///< Magic word (0x524C4D47 "RLMG") - identifies valid structure
    uint32_t version;         ///< Structure version (currently 1)
    uint32_t sequenceNumber;  ///< Monotonic counter - higher value = newer data
    uint32_t failedAttempts;  ///< Number of failed attempts (stored as uint32_t for alignment)
    uint32_t lastAttemptTime; ///< Timestamp of last attempt (or timeout elapsed when locked)
    uint32_t locked;          ///< Lockout status flag (stored as uint32_t for alignment)
    uint32_t crc32;           ///< CRC32 of all fields above (magic through locked)
    uint32_t reserved;        ///< Padding to 32 bytes (prevents overwriting adjacent code)
} RATE_LIMIT_FLASH_STORAGE;

// Section: External Variables

/**
 * @brief External declaration of persistent rate limit state in flash (Slot A).
 * @details Compile-time embedded structure at RATE_LIMIT_FLASH_ADDRESS.
 */
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotA;

/**
 * @brief External declaration of persistent rate limit state in flash (Slot B).
 * @details Compile-time embedded structure at RATE_LIMIT_FLASH_ADDRESS_SLOT_B.
 */
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotB;

// Section: Interface Functions

/**
 * @brief Loads authentication state from embedded flash memory with integrity checking.
 * @details Reads from both ping-pong slots, validates magic/version/CRC32, uses highest
 *          sequence number. Fails closed on corruption (sets MAX_AUTH_ATTEMPTS, locked).
 *          First boot (no magic) initializes fresh state (unlocked, zero attempts).
 *
 * @param[out] state Pointer to authentication state structure to populate.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: State loaded and validated (may be first boot or valid data).
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *
 * @note SECURITY: Corruption after first boot fails CLOSED (device locked).
 *       First boot (both slots empty/no magic) initializes fresh (unlocked).
 */
Status_E RateLimit_LoadStateFromFlash(AUTHENTICATION_STATE *state);

/**
 * @brief Saves authentication state to flash using ping-pong buffering.
 * @details Writes to slot with OLDER sequence number, incrementing sequence on write.
 *          Calculates CRC32 for integrity. Atomic power-loss-safe operation.
 *
 * @param[in] state Pointer to authentication state structure to save.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: State successfully written to flash.
 *         - STATUS_ERROR_NULL_POINTER: state pointer is NULL.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase failed.
 *         - STATUS_ERROR_NVM_WRITE_FAILED: Flash write failed.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Flash verify failed.
 */
Status_E RateLimit_SaveStateToFlash(const AUTHENTICATION_STATE *state);

#ifdef __cplusplus
}
#endif

#endif /* RATE_LIMITING_STORAGE_H */
