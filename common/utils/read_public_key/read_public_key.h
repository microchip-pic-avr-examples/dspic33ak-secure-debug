/*
� [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/

/**
 * @file read_public_key.h
 * @brief Public key reading interface from keystore partition.
 * @details Provides functions to read ECDSA P-384 public keys from secure
 *          keystore memory.
 */

#ifndef READ_PUBLICKEY_H
#define READ_PUBLICKEY_H

// Section: Included Files
#include <string.h>
#include "../error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Macro Definitions

/** @brief Memory read macro for accessing keystore */
#ifndef KEYSTORE_MEMORY_READ
#define KEYSTORE_MEMORY_READ(destination, source, length) (void)memcpy(destination, source, length)
#endif

// Section: Interface Functions

/**
 * @brief Reads ECDSA P-384 public key from secure keystore partition.
 * @details Validates that the requested range is within keystore bounds (max 97 bytes for P-384)
 *          and performs bounds checking to prevent unauthorized memory access.
 *          All input parameters are validated before accessing keystore memory.
 *
 * @param[in] offset Byte offset into keystore partition to start reading from (uint32_t).
 * @param[in] length Number of bytes to read from keystore (size_t).
 *                   Must be greater than 0 and not exceed P384_PUBLIC_KEY_SIZE (97 bytes).
 * @param[out] buffer Pointer to output buffer where read key data will be written (void*).
 *                    Caller must ensure buffer has sufficient size for requested data.
 *
 * @return Status_E error code indicating operation result:
 *         - STATUS_SUCCESS: Public key successfully read and copied to buffer.
 *         - STATUS_ERROR_NULL_POINTER: buffer parameter is NULL pointer.
 *         - STATUS_ERROR_OFFSET_OUT_OF_RANGE: offset exceeds keystore bounds (>= 97 bytes).
 *         - STATUS_ERROR_LENGTH_EXCEEDS_MAX: length exceeds maximum keystore size (> 97 bytes).
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Read operation failed after bounds validation.
 */
Status_E read_PublicKey(uint32_t offset, size_t length, void* buffer);

#ifdef	__cplusplus
}
#endif

#endif	/* READ_PUBLICKEY_H */

