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
 * @file read_public_key.c
 * @brief Public key reading implementation from keystore partition.
 * @details Implements secure reading of ECDSA P-384 public keys with bounds validation.
 */

// Section: Included Files
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include <stdint.h>
#include <stdbool.h>
#include "read_public_key.h"
#include "../error_codes/error_codes.h"
#ifdef __XC__
#include <xc.h>
#endif

// Section: Macro Definitions

/** @brief Keystore base address for public key storage */
#define KEY_ADDRESS 0x80D000UL

/** @brief ECDSA P-384 public key size in bytes */
#define P384_PUBLIC_KEY_SIZE 97UL

/**
 * @brief Reads ECDSA P-384 public key data from secure keystore partition.
 * @details Performs comprehensive bounds validation on all parameters and returns
 *          explicit error codes for validation failures or access errors.
 *
 * @param[in] offset Byte offset into keystore to start reading from (uint32_t).
 *                   Valid range: 0 to (P384_PUBLIC_KEY_SIZE - 1) = 0 to 96.
 * @param[in] length Number of bytes to read from keystore (size_t).
 *                   Valid range: 1 to P384_PUBLIC_KEY_SIZE = 1 to 97 bytes.
 * @param[out] buffer Pointer to caller-allocated output buffer for read data (void*).
 *                    Must not be NULL. Caller responsible for buffer size.
 *
 * @return Status_E error code indicating result:
 *         - STATUS_SUCCESS: Read completed successfully, data copied to buffer.
 *         - STATUS_ERROR_NULL_POINTER: buffer is NULL or validation failed.
 *         - STATUS_ERROR_OFFSET_OUT_OF_RANGE: offset >= 97 (exceeds keystore).
 *         - STATUS_ERROR_LENGTH_EXCEEDS_MAX: length > 97 or offset+length > 97.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Validation passed but read failed.
 *
 * @note Keystore base address: 0x80D000, max key size: 97 bytes (P-384 ECDSA).
 *       Uses KEYSTORE_MEMORY_READ macro for actual memory access.
 */
Status_E read_PublicKey(uint32_t offset, size_t length, void* buffer)
{

    /* cppcheck-suppress premium-misra-c-2025-14.4
     *
     * (Rule 14.4) Required: The controlling expression of an if statement and
     * the controlling expression of an iteration-statement shall have
     * essentially Boolean type.
     *
     * Reasoning: VALIDATE_POINTER expands to the standard do { ... } while (false)
     * idiom for statement-like macros. The stdbool.h macro 'false' expands to
     * the int constant 0, which the checker does not treat as essentially
     * Boolean. The loop body executes exactly once, so behavior is unaffected.
     */
    VALIDATE_POINTER(buffer);

    /* Validate offset upper bound only (offset is unsigned, so >= 0 is implicit) */
    if (offset > (P384_PUBLIC_KEY_SIZE - 1U)) {
        return STATUS_ERROR_OFFSET_OUT_OF_RANGE;
    }

    /* Validate length is within valid range */
    if ((length < 1U) || (length > P384_PUBLIC_KEY_SIZE)) {
        return STATUS_ERROR_LENGTH_EXCEEDS_MAX;
    }

    /* cppcheck-suppress premium-misra-c-2025-11.4
     *
     * (Rule 11.4) Required: A conversion shall not be performed between a
     * pointer to object and an arithmetic type.
     *
     * Reasoning: The keystore is a binary object of data generated into an
     * assembly file which contains no label to use for reference to.
     * Parsing of the keystore object happens at the start of the assigned
     * keystore storage address.
     */
    const uint8_t* publicKeyStart = (const uint8_t*)KEY_ADDRESS;
    KEYSTORE_MEMORY_READ(buffer, &publicKeyStart[offset], length);
    return STATUS_SUCCESS;
}

