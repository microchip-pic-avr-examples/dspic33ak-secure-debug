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
 * @file app_trng.c
 * @brief True Random Number Generator (TRNG) implementation for Interactive mode (IRT).
 * @details Implements random number generation and device ID reading using the cryptographic accelerator.
 */

// Section: Included Files
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include <stdint.h>
#include <string.h>
#include <p33AK512MPS506.h>
#include "../mcc_generated_files/spi_client/spi1.h"
#include "../random_number_generator/app_trng.h"
#include "common/utils/error_codes/error_codes.h"
#include "crypto/common_crypto/crypto_rng.h"
#include "common/utils/read_public_key/read_public_key.h"
#include "common/utils/common.h"

// Section: Static Variables

/** @brief Label for debug output */
static const char *caption = "Random";

/**
 * @brief Prints hexadecimal array to console with formatted label and spacing.
 * @details Prints data as hex bytes with 16 bytes per line, preceded by label,
 *          and enclosed in colored borders (for debug builds only).
 *          Used for displaying random data and debug output.
 *
 * @param[in] label Label string displayed before hex data (const char*).
 * @param[in] Data Pointer to byte array to print (void*).
 * @param[in] size Number of bytes to print (uint32_t).
 *
 * @return void No return value. Output sent to printf (typically UART).
 *
 * @note Formatting: 16 bytes per line, each byte as " 0xHH". Wrapped with
 *       ANSI color codes: BLUE borders, RESET_COLOR on exit.
 */
static inline void printHexArray(const char* label, void* Data, uint32_t size) 
{
    (void)printf(BLUE"\r\n ---------------------------------------------------------------------------------------------"RESET_COLOR);
    const uint8_t *ldata = (uint8_t *) Data;
    (void)printf("\r\n  %s   :  ", label);
    for (uint32_t i = 0; i < size; i++) 
    {
        if (i % 16U == 0U && i != 0U) 
        {
            (void) printf("\r\n              ");
        }
        (void) printf(" 0x%02X", ldata[i]);
    }
    (void)printf("\n");
}

/**
 * @brief Generates true random data using hardware cryptographic accelerator.
 * @details Validates input pointer, calls Crypto_Rng_Generate with hardware
 *          accelerator, optionally prints debug output, and returns status.
 *          This is an internal helper function used by IRT_SendRandomNumber.
 *
 * @param[out] randArray Pointer to output buffer for generated random data (uint8_t*).
 *                       Must not be NULL.
 * @param[in] randLen Number of random bytes to generate (uint32_t).
 *
 * @return Status_E generation result:
 *         - STATUS_SUCCESS: Random data successfully generated and stored.
 *         - STATUS_ERROR_NULL_POINTER: randArray is NULL.
 *         - STATUS_ERROR_RNG_FAILED: Crypto_Rng_Generate returned error.
 *
 * @note Debug output printed if ENABLE_TEST_MODE defined (hex dump via printHexArray).
 *       Internal function (static). Uses hardware crypto accelerator (HW_INTERNAL).
 */
static Status_E generateRandomNumber(uint8_t* randArray, uint32_t randLen)
{
    VALIDATE_POINTER(randArray);

#ifdef ENABLE_TEST_MODE
    (void)printf(MAG"\r\n\r\n *********************************************************************************************"RESET_COLOR);
    (void)printf(CYAN"\r\n *************************************** TRNG Size %lu ***************************************"RESET_COLOR, randLen);
    (void)printf(MAG"\r\n *********************************************************************************************"RESET_COLOR);
#endif

    crypto_Rng_Status_E rngStatus = Crypto_Rng_Generate(CRYPTO_HANDLER_HW_INTERNAL, randArray, randLen, NULL, 0, 1);
    if (rngStatus != CRYPTO_RNG_SUCCESS)
    {
        return STATUS_ERROR_RNG_FAILED;
    }

#ifdef ENABLE_TEST_MODE
    printHexArray(caption, randArray, randLen);
#endif

    return STATUS_SUCCESS;
}

/**
 * @brief Generates true random challenge and sends via SPI to master.
 * @details Generates 256 bytes of true random data via hardware RNG,
 *          reads 4-byte device ID from keystore, appends device ID to random data,
 *          converts 260-byte array to 65 x 32-bit words (big-endian format),
 *          and transmits via SPI1_SendBuffer. Validates input pointer before operation.
 *
 * @param[out] randomChallenge Pointer to output buffer (uint8_t[]).
 *                             Must not be NULL. Requires RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES
 *                             (260 bytes: 256 random + 4 device ID).
 *
 * @return Status_E generation and transmission result:
 *         - STATUS_SUCCESS: Random data generated and sent successfully.
 *         - STATUS_ERROR_NULL_POINTER: randomChallenge is NULL.
 *         - STATUS_ERROR_RNG_FAILED: Random number generation failed.
 *
 * @note Output layout: bytes 0-255 = random data, bytes 256-259 = device ID (big-endian).
 *       SPI format: 65 x 32-bit words (64 random words + 1 device ID word).
 *       Device ID is 4-byte value from __DEVID_BASE keystore address.
 */
Status_E IRT_SendRandomNumber(uint8_t randomChallenge[])
{
    VALIDATE_POINTER(randomChallenge);

    Status_E rngStatus = generateRandomNumber(randomChallenge, GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES);

    RETURN_IF_ERROR(rngStatus);

    /* PRQA S 3684 ++ */ /* MISRA Rule 18.8 deviation - array size is a constant macro */
    /* cppcheck-suppress premium-misra-c-2025-18.8 */
    uint32_t randomNumbersIn32BitFormat[GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES] = {0};
    /* PRQA S 3684 -- */
    uint32_t deviceId = IRT_ReadDeviceID();

    randomChallenge[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES] =  (uint8_t)(deviceId >> 24U);
    randomChallenge[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES + 1U] =(uint8_t)(deviceId >> 16U);
    randomChallenge[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES + 2U] = (uint8_t)(deviceId >> 8U);
    randomChallenge[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES + 3U] = (uint8_t)deviceId;

    for (uint32_t i = 0U; i < (GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES - 1U); i++)
    {
        uint32_t index = i * 4U;
        randomNumbersIn32BitFormat[i] = ((uint32_t) randomChallenge[index] << 24U) |
                ((uint32_t) randomChallenge[index + 1U] << 16U) |
                ((uint32_t) randomChallenge[index + 2U] << 8U) |
                ((uint32_t) randomChallenge[index + 3U]);
    }

    randomNumbersIn32BitFormat[GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES - 1U] = deviceId;
    SPI1_SendBuffer(randomNumbersIn32BitFormat, GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES);

    /* Clear sensitive random data buffer from RAM */
    (void)memset(randomNumbersIn32BitFormat, 0, sizeof(randomNumbersIn32BitFormat));

    return STATUS_SUCCESS;
}

/**
 * @brief Reads 32-bit device identifier from secure keystore memory.
 * @details Reads __DEVID_LENGTH bytes from __DEVID_BASE keystore address,
 *          reassembles into 32-bit unsigned integer with byte reordering
 *          (__DEVID_BASE[0] = LSB, __DEVID_BASE[3] = MSB).
 *
 * @return uint32_t 32-bit device identifier value.
 *         Byte format: [buffer[3]:buffer[2]:buffer[1]:buffer[0]] (big-endian).
 *         Used in IRT_SendRandomNumber as part of 260-byte challenge.
 *
 * @note No error handling (void return). Assumes keystore memory readable.
 *       Device ID size: 4 bytes (__DEVID_LENGTH). Uses KEYSTORE_MEMORY_READ macro.
 */
uint32_t IRT_ReadDeviceID(void)
{
    /* cppcheck-suppress premium-misra-c-2025-18.8 */
    /* PRQA S 3684 ++ */ /* MISRA Rule 18.8 deviation - __DEVID_LENGTH is a compiler-defined constant */
    uint8_t deviceIDBuffer[__DEVID_LENGTH] = {0U}; /* Deviation: Device-specific constant from XC compiler */
    /* PRQA S 3684 -- */
    /* cppcheck-suppress premium-misra-c-2025-11.4
     *
     * (Rule 11.4) A conversion shall not be performed between a pointer to
     * object and an arithmetic type.
     *
     * Reasoning: __DEVID_BASE is a compiler-defined constant holding the fixed
     * address of the device ID. There is no symbol or label to reference, so
     * the address must be converted to a pointer to read the device ID.
     */
    const uint8_t* deviceIDAddress = (const uint8_t*)__DEVID_BASE;
    KEYSTORE_MEMORY_READ(deviceIDBuffer, &deviceIDAddress[0], __DEVID_LENGTH);
    return ((uint32_t)deviceIDBuffer[3] << 24) |
           ((uint32_t)deviceIDBuffer[2] << 16) |
           ((uint32_t)deviceIDBuffer[1] << 8)  |
           ((uint32_t)deviceIDBuffer[0]);

}
