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
 * @file common_strings.h
 * @brief Common string literals and format specifiers to reduce code duplication
 * @details By defining frequently used strings once, the compiler can share them
 *          across multiple call sites, reducing program memory usage.
 *
 * Benefits:
 *   - Reduces duplicate string literals in program memory
 *   - Provides consistent formatting across modules
 *   - Easy to update format styles in one place
 *   - Estimated savings: 500-800 bytes
 */

#ifndef COMMON_STRINGS_H
#define COMMON_STRINGS_H

/* =============================================================================
 * Common Format Specifiers
 * =============================================================================
 * These format strings are used throughout the codebase for printf formatting.
 * Defining them once allows the compiler to reuse the same string constant.
 */

/** @brief Format for 8-bit hex value (e.g., status codes) */
#define FMT_HEX8        "0x%02X"

/** @brief Format for 32-bit hex value */
#define FMT_HEX32       "0x%08X"

/** @brief Format for 32-bit hex value (long) */
#define FMT_HEX32L      "0x%08lX"

/** @brief Format for unsigned long decimal */
#define FMT_ULONG       "%lu"

/** @brief Format for unsigned decimal */
#define FMT_UINT        "%u"

/** @brief Format for signed decimal */
#define FMT_INT         "%d"

/* =============================================================================
 * Common Error Message Templates
 * =============================================================================
 * Generic error messages that apply to multiple contexts.
 * Use these with sprintf or direct substitution.
 */

/** @brief Generic operation failed message with code */
#define ERR_OP_FAILED   "Op failed: " FMT_HEX8

/** @brief Flash operation failed */
#define ERR_FLASH_OP    "Flash op failed: " FMT_HEX8

/** @brief Save operation failed */
#define ERR_SAVE_FAILED "Save failed: " FMT_HEX8

/** @brief Load operation failed */
#define ERR_LOAD_FAILED "Load failed: " FMT_HEX8

/** @brief Init operation failed */
#define ERR_INIT_FAILED "Init failed: " FMT_HEX8

/** @brief Write operation failed */
#define ERR_WRITE_FAIL  "Write failed"

/** @brief Erase operation failed */
#define ERR_ERASE_FAIL  "Erase failed"

/* =============================================================================
 * Common Status Messages
 * =============================================================================
 * Reusable status and informational messages.
 */

/** @brief Operation completed successfully */
#define MSG_OK          "OK"

/** @brief State saved successfully */
#define MSG_SAVED       "Saved"

/** @brief State loaded successfully */
#define MSG_LOADED      "Loaded"

/** @brief Operation started */
#define MSG_STARTED     "Started"

/** @brief Operation stopped */
#define MSG_STOPPED     "Stopped"

/* =============================================================================
 * Flash/NVM Related Messages
 * =============================================================================
 * Messages specific to flash/NVM operations used in rate_limiting_storage.c
 */

/** @brief Slot validation result format */
#define MSG_SLOT_VALID  "Slot %c: %s"  /* %c = 'A' or 'B', %s = "OK" or "BAD" */

/** @brief Using slot A */
#define MSG_USE_SLOT_A  "Using slot A"

/** @brief Using slot B */
#define MSG_USE_SLOT_B  "Using slot B"

/** @brief Target slot format */
#define MSG_TARGET_SLOT "Target: %c seq=" FMT_ULONG  /* %c = 'A' or 'B' */

/* =============================================================================
 * Combined Format Strings
 * =============================================================================
 * Pre-combined formats for common multi-value scenarios.
 */

/** @brief Address and status format */
#define FMT_ADDR_STATUS "@ " FMT_HEX32 " status=" FMT_HEX8

/** @brief Sequence number and CRC format */
#define FMT_SEQ_CRC     "seq=" FMT_ULONG " crc=" FMT_HEX32L

/** @brief Attempt counter format */
#define FMT_ATTEMPTS    "attempts=%u locked=%u"

/** @brief Version mismatch format */
#define FMT_VER_MISMATCH "Ver mismatch: exp " FMT_ULONG " got " FMT_ULONG

/** @brief CRC mismatch format */
#define FMT_CRC_MISMATCH "CRC fail: stored " FMT_HEX32L " calc " FMT_HEX32L

/* =============================================================================
 * Usage Example:
 * =============================================================================
 *
 * Instead of:
 *   LOG_ERROR("Timer init failed: 0x%02X", status);
 *   LOG_ERROR("State save failed: 0x%02X", status);
 *
 * Use:
 *   LOG_ERROR("Timer " ERR_INIT_FAILED, status);
 *   LOG_ERROR("State " ERR_SAVE_FAILED, status);
 *
 * Or for format specifiers:
 *   Instead of: printf("Address: 0x%08X", addr);
 *   Use:        printf("Address: " FMT_HEX32, addr);
 *
 * The compiler will reuse the string constant, saving program memory.
 *
 * =============================================================================
 */

#endif /* COMMON_STRINGS_H */
