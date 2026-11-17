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
 * @file verify_digital_signature.c
 * @brief Digital signature verification implementation using ECDSA P-384.
 * @details Implements SHA-384 hash generation and ECDSA P-384 signature verification.
 */

// Section: Included Files
#include "verify_digital_signature.h"
#include "common/utils/error_codes/error_codes.h"
#include "common/utils/read_public_key/read_public_key.h"
#include "../mcc_generated_files/spi_client/spi1.h"
#include <string.h>

// Section: Macro Definition 
#define SPI_DUMMY_DATA 0xFFFFFFFFu


/** @brief SHA context for hash computation */
static st_Crypto_Hash_Sha_Ctx shaCtx __attribute__((aligned(4)));

/**
 * @brief Converts signature data from 32-bit word format to byte array format.
 * @details Performs endianness conversion (big-endian) from 32-bit words to bytes.
 *          Each 32-bit word is decomposed into 4 bytes: MSB first, LSB last.
 *
 * @param[out] dst Pointer to destination byte array (uint8_t*).
 *                 Receives (count * 4) bytes of converted data.
 * @param[in] src Pointer to source 32-bit word array (const uint32_t*).
 *                Contains count 32-bit words to convert.
 * @param[in] count Number of 32-bit words to convert (uint16_t).
 *
 * @return void No return value. Conversion result stored in dst array.
 *
 * @note Big-endian conversion: bit 31-24 → byte 0, bit 23-16 → byte 1, etc.
 *       Output size: (count * 4) bytes. Caller must ensure dst buffer is large enough.
 */
void convert4BytesSignatureToBytes(uint8_t *dst, const uint32_t *src, uint16_t count);

/**
 * @brief Reads ECDSA P-384 signature from SPI and cryptographically verifies it.
 * @details Reads 96-byte signature via SPI (24 x 32-bit words) without a timeout,
 *          converts to byte format, retrieves public key from keystore, then
 *          verifies signature against provided hash using hardware crypto accelerator.
 *
 * @param[in] hashToVerify Pointer to input hash for verification (uint8_t*).
 *                         Must not be NULL. Must point to valid 48-byte SHA-384 hash.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Signature successfully verified against hash.
 *         - STATUS_ERROR_NULL_POINTER: hashToVerify is NULL.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Public key read from keystore failed.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: Verification operation completed but failed.
 */
Status_E IRT_ReadSignatureDataAndVerify(uint8_t *hashToVerify) {
    VALIDATE_POINTER(hashToVerify);

    /* PRQA S 3684 ++ */ /* MISRA Rule 18.8 deviation - array size is a constant macro */
    /* cppcheck-suppress premium-misra-c-2025-18.8 */
    uint32_t signatureDataIn24Bytes[P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES] = {0};
    /* cppcheck-suppress premium-misra-c-2025-18.8 */
    uint8_t publicKey[P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES];
    int8_t hashStatus = 0;
    /* cppcheck-suppress premium-misra-c-2025-18.8 */
    uint8_t signatureDataInBytes[P384_CURVE_SIGNATURE_SIZE_IN_BYTES];
    /* PRQA S 3684 -- */

    SPI1_Send(SPI_DUMMY_DATA);

    for (uint32_t i = 0U; i < P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES; i++) {
        SPI1_Send(SPI_DUMMY_DATA);
        while (SPI1STATbits.SPIRBE != 0U)
        {
            //Wait until the Rx Buffer is not empty
        }
        uint32_t read = SPI1BUF;
        if (read != (uint32_t)0x00U) {
            signatureDataIn24Bytes[i] = read;
#ifdef ENABLE_TEST_MODE
            (void)printf("\r\nSignature value Received= 0x%X", (unsigned int) signatureDataIn24Bytes[i]);
#endif
        }
    }

    convert4BytesSignatureToBytes(signatureDataInBytes, signatureDataIn24Bytes, (uint16_t)(sizeof (signatureDataIn24Bytes) / 4U));

    Status_E keyStatus = read_PublicKey(0, P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES, publicKey);
    RETURN_IF_ERROR(keyStatus);

    crypto_DigiSign_Status_E verifyResult = Crypto_DigiSign_Ecdsa_Verify(
            CRYPTO_HANDLER_HW_INTERNAL,
            hashToVerify,
            SHA384_HASH_SIZE_IN_BYTES,
            signatureDataInBytes,
            sizeof (signatureDataInBytes),
            publicKey,
            sizeof (publicKey),
            &hashStatus,
            CRYPTO_ECC_CURVE_P384,
            0x1U);

    /* Clear sensitive signature and key data from RAM */
    (void)memset(signatureDataIn24Bytes, 0, sizeof(signatureDataIn24Bytes));
    (void)memset(signatureDataInBytes, 0, sizeof(signatureDataInBytes));
    (void)memset(publicKey, 0, sizeof(publicKey));

    if (verifyResult != CRYPTO_DIGISIGN_SUCCESS) {
        return STATUS_ERROR_SIGNATURE_VERIFY_FAILED;
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Converts 32-bit signature data to byte format with big-endian byte ordering.
 * @param dst (uint8_t*) Pointer to destination byte array.
 * @param src (const uint32_t*) Pointer to source 32-bit word array.
 * @param count (uint16_t) Number of 32-bit words to convert.
 * @return (void) None.
 */
void convert4BytesSignatureToBytes(uint8_t *dst, const uint32_t *src, uint16_t count) {
    if(count != 0U) {
        for (uint16_t i = 0; i < count; i++) {
            uint32_t baseValue = (uint32_t)i * 4U;
            uint32_t val = src[i];
            dst[baseValue] = (uint8_t)((val >> 24) & 0xFFU);
            dst[baseValue + 1U] = (uint8_t)((val >> 16) & 0xFFU);
            dst[baseValue + 2U] = (uint8_t)((val >> 8) & 0xFFU);
            dst[baseValue + 3U] = (uint8_t)((val >> 0) & 0xFFU);
        }
    }
}

/**
 * @brief Generates SHA-384 hash of input data using hardware crypto accelerator.
 * @details Validates input pointers, initializes SHA context, updates with input data,
 *          and finalizes hash computation. Each step validated independently.
 *
 * @param[in] inputData Pointer to input data to hash (uint8_t*).
 *                      Must not be NULL.
 * @param[out] hashedData Pointer to output buffer for hash (uint8_t*).
 *                        Must not be NULL. Requires 48 bytes minimum for SHA-384.
 * @param[in] inputDataLength Length of input data in bytes (uint32_t).
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Hash generated successfully (48 bytes in hashedData).
 *         - STATUS_ERROR_NULL_POINTER: inputData or hashedData is NULL.
 *         - STATUS_ERROR_HASH_INIT_FAILED: SHA-384 context initialization failed.
 *         - STATUS_ERROR_HASH_UPDATE_FAILED: Hash update operation failed.
 *         - STATUS_ERROR_HASH_FINAL_FAILED: Hash finalization operation failed.
 */
Status_E IRT_GenerateHash(uint8_t *inputData, uint8_t *hashedData, uint32_t inputDataLength) {
    VALIDATE_POINTER(inputData);
    VALIDATE_POINTER(hashedData);

    crypto_Hash_Status_E initStatus = Crypto_Hash_Sha_Init(&shaCtx, CRYPTO_HASH_SHA2_384, CRYPTO_HANDLER_HW_INTERNAL, 1);
    if (initStatus != CRYPTO_HASH_SUCCESS) {
        return STATUS_ERROR_HASH_INIT_FAILED;
    }
    crypto_Hash_Status_E updateStatus = Crypto_Hash_Sha_Update(&shaCtx, inputData, inputDataLength);
    if (updateStatus != CRYPTO_HASH_SUCCESS) {
        return STATUS_ERROR_HASH_UPDATE_FAILED;
    }
    crypto_Hash_Status_E finalStatus = Crypto_Hash_Sha_Final(&shaCtx, hashedData);
    if (finalStatus != CRYPTO_HASH_SUCCESS) {
        return STATUS_ERROR_HASH_FINAL_FAILED;
    }
    /* Clear SHA context from RAM after hash completion */
    (void)memset(&shaCtx, 0, sizeof(shaCtx));

    return STATUS_SUCCESS;
}

/**
 * @brief Reads ECDSA P-384 public key from secure keystore storage.
 * @details Wrapper function that calls readPublicKey to retrieve public key
 *          from keystore partition. Validates pointer and propagates errors.
 *
 * @param[out] publicKey Pointer to output buffer for public key (uint8_t[]).
 *                       Must not be NULL. Requires P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Public key successfully read from keystore.
 *         - STATUS_ERROR_NULL_POINTER: publicKey is NULL.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: readPublicKey operation failed.
 *         Other errors: propagated from readPublicKey function.
 *
 * @note Public key size: 97 bytes (P-384 compressed format).
 *       Keystore offset: 0 (beginning of keystore partition).
 */
Status_E IRT_ReadPublicKeyFromStore(uint8_t publicKey[]) {
    VALIDATE_POINTER(publicKey);

    Status_E status = read_PublicKey(0, P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES, publicKey);
    RETURN_IF_ERROR(status);

    return STATUS_SUCCESS;
}

