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
 * @file app_trng.h
 * @brief True Random Number Generator (TRNG) and device identification interface.
 * @details Provides functions for generating random numbers and reading device identifiers.
 *          Includes terminal color definitions for debug output.
 */

#ifndef APP_TRNG_H
#define APP_TRNG_H

// Section: Included Files
#include "../../../common/utils/error_codes/error_codes.h"

// Section: Macro Definitions

#ifdef	__cplusplus
extern "C" {
#endif

/** @brief Color output definitions for terminal */
#define RESET_COLOR "\033""[0m"
#define RED "\033""[1;31m"
#define GREEN "\033""[1;32m"
#define YELLOW "\033""[1;33m"
#define BLUE "\033""[1;34m"
#define MAG "\033""[1;35m"
#define CYAN "\033""[1;36m"

#include "../mcc_generated_files/spi_client/spi1.h"

// Section: Interface Functions

/**
 * @brief Generates random challenge and transmits via SPI to master.
 * @details Generates 256 bytes of true random data using hardware crypto RNG,
 *          appends 4-byte device ID, converts to 32-bit word format
 *          (64 x 32-bit words), and sends via SPI1 to master.
 *          Validates input pointer before operation.
 *
 * @param[out] randomChallenge Pointer to output buffer for random data (uint8_t[]).
 *                             Must not be NULL. Requires RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES
 *                             (260 bytes minimum: 256 RNG + 4 device ID).
 *
 * @return Status_E generation and transmission result:
 *         - STATUS_SUCCESS: Random data generated and sent successfully via SPI.
 *         - STATUS_ERROR_NULL_POINTER: randomChallenge is NULL.
 *         - STATUS_ERROR_RNG_FAILED: Hardware RNG generation failed.
 *         - STATUS_ERROR_SPI_SEND_FAILED: SPI transmission failed.
 *
 * @note Output format: 256-byte random challenge + 4-byte device ID = 260 bytes total.
 *       Transmitted as 64 + 1 = 65 x 32-bit words via SPI.
 */
Status_E IRT_SendRandomNumber(uint8_t randomChallenge[]);

/**
 * @brief Reads the device ID from keystore memory.
 * @param (none) No input parameters.
 * @return (uint32_t) 32-bit device identifier.
 */
uint32_t IRT_ReadDeviceID(void);
#ifdef	__cplusplus
}
#endif

#endif	/* APP_TRNG_H */

