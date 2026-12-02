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
 * @file verify_digital_signature.h
 * @brief Digital signature verification interface for ECDSA P-384.
 * @details Provides functions to generate SHA-384 hashes, verify ECDSA signatures,
 *          and manage public keys for secure authentication.
 */

#ifndef VERIFY_DIGITALSIGNATURE_H
#define VERIFY_DIGITALSIGNATURE_H

// Section: Included Files
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include <xc.h>
#include <stdint.h>
#include "common/utils/error_codes/error_codes.h"
#include "common/utils/read_public_key/read_public_key.h"
#include "../mcc_generated_files/spi_client/spi1.h"
#include "common/utils/common.h"
#include "crypto/common_crypto/crypto_hash.h"
#include "crypto/drivers/wrapper/crypto_cam06048_wrapper.h"
#include "crypto/common_crypto/crypto_digsign.h"

#ifdef	__cplusplus
extern "C" {
#endif


/**
 * @brief Generates SHA-384 cryptographic hash of input data using hardware accelerator.
 * @details Initializes SHA context, updates with input data, and finalizes hash
 *          computation. Uses cryptographic hardware for acceleration.
 *          All operations validated against crypto library return codes.
 *
 * @param[in] inputData Pointer to input data to hash (uint8_t*).
 *                      Must not be NULL. Data length specified by inputDataLength.
 * @param[out] hashedData Pointer to output buffer for generated hash (uint8_t*).
 *                        Must not be NULL. Requires 48 bytes minimum (SHA-384 output size).
 * @param[in] inputDataLength Length of input data in bytes (uint32_t).
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Hash generated successfully.
 *         - STATUS_ERROR_NULL_POINTER: inputData or hashedData is NULL.
 *         - STATUS_ERROR_HASH_INIT_FAILED: SHA context initialization failed.
 *         - STATUS_ERROR_HASH_UPDATE_FAILED: Hash update operation failed.
 *         - STATUS_ERROR_HASH_FINAL_FAILED: Hash finalization operation failed.
 *
 * @note Outputs 48-byte SHA-384 hash. Uses static shaCtx (not thread-safe).
 */
Status_E IRT_GenerateHash(uint8_t *inputData, uint8_t *hashedData, uint32_t inputDataLength);

/**
 * @brief Reads ECDSA P-384 signature from SPI and verifies against hash.
 * @details Reads signature data via SPI (waits for each word with no timeout), retrieves public key
 *          from keystore, converts data format, and performs ECDSA P-384 verification
 *          using cryptographic hardware.
 *
 * @param[in] hashToVerify Pointer to SHA-384 hash for signature verification (uint8_t*).
 *                         Must not be NULL. Must point to valid 48-byte SHA-384 hash.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Signature valid and verified against hash.
 *         - STATUS_ERROR_NULL_POINTER: hashToVerify is NULL.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: Signature verification operation failed.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Public key read failed.
 *         Other errors propagated from dependency functions (readPublicKey, etc).
 *
 * @note Signature size: 96 bytes (P-384 ECDSA). The SPI read has no timeout; the caller is blocked until the debugger has sent all 24 words.
 */
Status_E IRT_ReadSignatureDataAndVerify(uint8_t *hashToVerify);

/**
 * @brief Reads ECDSA P-384 public key from secure keystore memory.
 * @details Wrapper function that calls readPublicKey to retrieve public key
 *          from keystore partition. Validates input pointer before access.
 *
 * @param[out] publicKey Pointer to output buffer for public key (uint8_t[]).
 *                       Must not be NULL. Requires P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Public key read successfully from keystore.
 *         - STATUS_ERROR_NULL_POINTER: publicKey is NULL.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Keystore read operation failed.
 *         Other errors: propagated from readPublicKey function.
 *
 * @note Size: 97 bytes (P-384 public key, compressed format).
 */
Status_E IRT_ReadPublicKeyFromStore(uint8_t publicKey[]);


#ifdef	__cplusplus
}
#endif

#endif	/* VERIFY_DIGITALSIGNATURE_H */

