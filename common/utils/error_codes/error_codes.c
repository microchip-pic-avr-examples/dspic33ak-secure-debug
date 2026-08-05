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
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.
*/

/**
 * @file error_codes.c
 * @brief Error code implementation with message mappings and logging functions.
 * @details Provides error message lookup, error name conversion, and logging utilities
 *          for the Interactive mode (IRT) system.
 */

#include <stdio.h>
#include <string.h>
#include "error_codes.h"

/**
 * @brief Error message lookup table.
 * @details Maps Status_E codes to descriptive error messages.
 * @note Must be kept in sync with Status_E enum definition.
 */
static const char* error_messages[] = {
    /* SUCCESS (0x00) */
    "Operation completed successfully",

    /* SPI Communication Errors (0x01 - 0x05) */
    "SPI operation timed out waiting for data",
    "SPI receive buffer empty after maximum retries",
    "SPI transmission failed",
    "SPI receive data is invalid",
    "SPI communication bus error",


    /* Cryptographic Operation Errors (0x06 - 0x0B) */
    "Cryptographic hash initialization failed",
    "Cryptographic hash update operation failed",
    "Cryptographic hash finalization failed",
    "Random number generation failed",
    "Signature verification failed - signature invalid",
    "Signature verification operation failed",


    /* Authentication & Security Errors (0x0C - 0x11) */
    "Signature verification failed - too many failed attempts (locked)",
    "Replay attack detected - duplicate nonce",
    "Authentication attempt limit exceeded",
    "Nonce validation failed - stale or invalid",
    "Public key verification failed",
    "Debug access already enabled",


    /* Memory & Storage Errors (0x12 - 0x16) */
    "Non-volatile memory (NVM) erase operation failed",
    "Non-volatile memory (NVM) write operation failed",
    "NVM read operation failed",
    "Keystore access failed",
    "Buffer overflow detected",


    /* Parameter Validation Errors (0x17 - 0x1B) */
    "NULL pointer passed as argument",
    "Invalid parameter value",
    "Parameter out of valid range",
    "Offset exceeds valid range",
    "Length exceeds maximum allowed",


    /* IRT System Errors (0x1C - 0x20) */
    "IRT not in IACT (Interactive mode) state",
    "BKBUG clear operation failed",
    "BKBUG set operation failed",
    "IRT initialization failed",
    "Power initialization failed",


    /* Timeout & Resource Errors (0x21 - 0x23) */
    "Operation timeout exceeded",
    "Resource temporarily unavailable",
    "Watchdog timer triggered",
};

/**
 * @brief Error name lookup table.
 * @details Maps Status_E codes to short symbolic names.
 */
static const char* error_names[] = {
    /* SUCCESS (0x00) */
    "STATUS_SUCCESS",

    /* SPI Errors (0x01 - 0x05) */
    "STATUS_ERROR_SPI_TIMEOUT",
    "STATUS_ERROR_SPI_RXE",
    "STATUS_ERROR_SPI_SEND_FAILED",
    "STATUS_ERROR_SPI_INVALID_DATA",
    "STATUS_ERROR_SPI_BUS_ERROR",


    /* Crypto Errors (0x06 - 0x0B) */
    "STATUS_ERROR_HASH_INIT_FAILED",
    "STATUS_ERROR_HASH_UPDATE_FAILED",
    "STATUS_ERROR_HASH_FINAL_FAILED",
    "STATUS_ERROR_RNG_FAILED",
    "STATUS_ERROR_SIGNATURE_INVALID",
    "STATUS_ERROR_SIGNATURE_VERIFY_FAILED",


    /* Auth Errors (0x0C - 0x11) */
    "STATUS_ERROR_AUTH_LOCKED",
    "STATUS_ERROR_REPLAY_DETECTED",
    "STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED",
    "STATUS_ERROR_NONCE_INVALID",
    "STATUS_ERROR_PUBKEY_INVALID",
    "STATUS_ERROR_DEBUG_ALREADY_ENABLED",


    /* Memory Errors (0x12 - 0x16) */
    "STATUS_ERROR_NVM_ERASE_FAILED",
    "STATUS_ERROR_NVM_WRITE_FAILED",
    "STATUS_ERROR_NVM_READ_FAILED",
    "STATUS_ERROR_KEYSTORE_ACCESS_FAILED",
    "STATUS_ERROR_BUFFER_OVERFLOW",


    /* Param Errors (0x17 - 0x1B) */
    "STATUS_ERROR_NULL_POINTER",
    "STATUS_ERROR_INVALID_PARAMETER",
    "STATUS_ERROR_PARAM_OUT_OF_RANGE",
    "STATUS_ERROR_OFFSET_OUT_OF_RANGE",
    "STATUS_ERROR_LENGTH_EXCEEDS_MAX",


    /* IRT Errors (0x1C - 0x20) */
    "STATUS_ERROR_NOT_IN_IACT_MODE",
    "STATUS_ERROR_BKBUG_CLEAR_FAILED",
    "STATUS_ERROR_BKBUG_SET_FAILED",
    "STATUS_ERROR_IRT_INIT_FAILED",
    "STATUS_ERROR_POWER_INIT_FAILED",


    /* Timeout Errors (0x21 - 0x23) */
    "STATUS_ERROR_TIMEOUT",
    "STATUS_ERROR_RESOURCE_BUSY",
    "STATUS_ERROR_WATCHDOG_TIMEOUT"
};

/**
 * @brief Convert status code to human-readable error message.
 * @param (Status_E) status Status code to convert.
 * @return (const char*) String description of the error.
 */
const char* Status_GetErrorMessage(Status_E status) {
    const char* result = "Unknown error code";
    uint8_t index = (uint8_t) status;

    if (status == STATUS_SUCCESS) {
        result = error_messages[0];
    } else if (index >= 0xF0U) {
        if (status == STATUS_ERROR_UNKNOWN) {
            result = "Unknown or unspecified error";
        } else if (status == STATUS_ERROR_FATAL) {
            result = "Fatal system error";
        } else {
            //MISRA CHECK
        }
    } else if (index < (sizeof (error_messages) / sizeof (error_messages[0]))) {
        result = error_messages[index];
    } else {
        //MISRA Check pass
    }
    return result;
}

/**
 * @brief Convert status code to short error name.
 * @param (Status_E) status Status code to convert.
 * @return (const char*) Short name for the error code.
 */
const char* Status_GetErrorName(Status_E status)
{
    uint8_t index = (uint8_t)status;

    if (status == STATUS_ERROR_UNKNOWN) {
        return "STATUS_ERROR_UNKNOWN";
    } else if (status == STATUS_ERROR_FATAL) {
        return "STATUS_ERROR_FATAL";
    } 
    else if (index < sizeof(error_names) / sizeof(error_names[0])) {
        return error_names[index];
    } 
    else {
        return "UNKNOWN_STATUS";
    }
}

/**
 * @brief Log error with file, line, and function information.
 * @param (const char*) file Source filename where error occurred.
 * @param (uint16_t) line Line number where error occurred.
 * @param (const char*) function Function name where error occurred.
 * @param (Status_E) status Status code to log.
 * @return (Status_E) The status code passed in (for chaining).
 */
Status_E Status_LogError(const char* file, uint16_t line,
                         const char* function, Status_E status)
{
    if (IS_ERROR(status)) {
        (void)printf("\r\n[ERROR] %s (0x%02X) @ %s:%u in %s()",
               Status_GetErrorName(status),
               status,
               file,
               line,
               function);
    }
    return status;
}

/**
 * @brief Log error with custom message.
 * @param (Status_E) status Status code to log.
 * @param (const char*) message Custom error message.
 * @return (Status_E) The status code passed in (for chaining).
 */
Status_E Status_LogErrorWithMessage(Status_E status, const char* message)
{
    if (IS_ERROR(status)) {
        (void)printf("\r\n[ERROR] %s (0x%02X): %s",
               Status_GetErrorName(status),
               status,
               message != NULL ? message : "No details");
    }
    return status;
}
