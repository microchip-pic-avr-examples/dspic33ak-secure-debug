/*
    � [2026] Microchip Technology Inc. and its subsidiaries.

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
 * @file error_codes.h
 * @brief Centralized error codes and status definitions for Interactive mode (IRT) system.
 * @details Defines all error codes, status enumerations, and error handling macros
 *          used throughout the IRT authentication and debug access system.
 * @note This file should be included in all source files that need error handling.
 */

#ifndef ERROR_CODES_H
#define ERROR_CODES_H

// Section: Included Files
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Section: Data Type Definitions

/**
 * @brief Generic status enumeration for function return values.
 * @details Used by all functions to indicate success or specific failure reason.
 *          Values use bit patterns to allow combining flags if needed.
 */
typedef enum {
    /** @brief Operation completed successfully. */
    STATUS_SUCCESS = 0x00,

    /* SPI Communication Errors (0x01 - 0x05) */
    /** @brief SPI operation timed out waiting for data. */
    STATUS_ERROR_SPI_TIMEOUT = 0x01,
    /** @brief SPI receive buffer empty after maximum retries. */
    STATUS_ERROR_SPI_RXE = 0x02,
    /** @brief SPI transmission failed. */
    STATUS_ERROR_SPI_SEND_FAILED = 0x03,
    /** @brief SPI receive data is invalid (0x00). */
    STATUS_ERROR_SPI_INVALID_DATA = 0x04,
    /** @brief SPI communication bus error. */
    STATUS_ERROR_SPI_BUS_ERROR = 0x05,

    /* Cryptographic Operation Errors (0x06 - 0x0B) */
    /** @brief Cryptographic hash initialization failed. */
    STATUS_ERROR_HASH_INIT_FAILED = 0x06,
    /** @brief Cryptographic hash update operation failed. */
    STATUS_ERROR_HASH_UPDATE_FAILED = 0x07,
    /** @brief Cryptographic hash finalization failed. */
    STATUS_ERROR_HASH_FINAL_FAILED = 0x08,
    /** @brief Random number generation failed. */
    STATUS_ERROR_RNG_FAILED = 0x09,
    /** @brief Signature verification failed - signature invalid. */
    STATUS_ERROR_SIGNATURE_INVALID = 0x0A,
    /** @brief Signature verification operation failed. */
    STATUS_ERROR_SIGNATURE_VERIFY_FAILED = 0x0B,

    /* Authentication & Security Errors (0x0C - 0x11) */
    /** @brief Signature verification failed - too many failed attempts. */
    STATUS_ERROR_AUTH_LOCKED = 0x0C,
    /** @brief Replay attack detected - duplicate nonce. */
    STATUS_ERROR_REPLAY_DETECTED = 0x0D,
    /** @brief Authentication attempt limit exceeded. */
    STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED = 0x0E,
    /** @brief Nonce validation failed - stale or invalid. */
    STATUS_ERROR_NONCE_INVALID = 0x0F,
    /** @brief Public key verification failed. */
    STATUS_ERROR_PUBKEY_INVALID = 0x10,
    /** @brief Debug access already granted. */
    STATUS_ERROR_DEBUG_ALREADY_ENABLED = 0x11,

    /* Memory & Storage Errors (0x12 - 0x16) */
    /** @brief Non-volatile memory (NVM) erase operation failed. */
    STATUS_ERROR_NVM_ERASE_FAILED = 0x12,
    /** @brief Non-volatile memory (NVM) write operation failed. */
    STATUS_ERROR_NVM_WRITE_FAILED = 0x13,
    /** @brief NVM read operation failed. */
    STATUS_ERROR_NVM_READ_FAILED = 0x14,
    /** @brief Keystore access failed. */
    STATUS_ERROR_KEYSTORE_ACCESS_FAILED = 0x15,
    /** @brief Buffer overflow detected. */
    STATUS_ERROR_BUFFER_OVERFLOW = 0x16,

    /* Parameter Validation Errors (0x17 - 0x1B) */
    /** @brief NULL pointer passed as argument. */
    STATUS_ERROR_NULL_POINTER = 0x17,
    /** @brief Invalid parameter value. */
    STATUS_ERROR_INVALID_PARAMETER = 0x18,
    /** @brief Parameter out of valid range. */
    STATUS_ERROR_PARAM_OUT_OF_RANGE = 0x19,
    /** @brief Offset exceeds valid range. */
    STATUS_ERROR_OFFSET_OUT_OF_RANGE = 0x1A,
    /** @brief Length exceeds maximum allowed. */
    STATUS_ERROR_LENGTH_EXCEEDS_MAX = 0x1B,

    /* IRT System Errors (0x1C - 0x20) */
    /** @brief IRT not in IACT (Interactive mode) state. */
    STATUS_ERROR_NOT_IN_IACT_MODE = 0x1C,
    /** @brief BKBUG clear operation failed. */
    STATUS_ERROR_BKBUG_CLEAR_FAILED = 0x1D,
    /** @brief BKBUG set operation failed. */
    STATUS_ERROR_BKBUG_SET_FAILED = 0x1E,
    /** @brief IRT initialization failed. */
    STATUS_ERROR_IRT_INIT_FAILED = 0x1F,
    /** @brief Power initialization failed. */
    STATUS_ERROR_POWER_INIT_FAILED = 0x20,

    /* Timeout & Resource Errors (0x21 - 0x23) */
    /** @brief Operation timeout exceeded. */
    STATUS_ERROR_TIMEOUT = 0x21,
    /** @brief Resource temporarily unavailable. */
    STATUS_ERROR_RESOURCE_BUSY = 0x22,
    /** @brief Watchdog timer triggered. */
    STATUS_ERROR_WATCHDOG_TIMEOUT = 0x23,

    /* Unknown/Generic Errors */
    /** @brief Unknown or unspecified error. */
    STATUS_ERROR_UNKNOWN = 0xF0,
    /** @brief Fatal system error. */
    STATUS_ERROR_FATAL = 0xFF

} Status_E;

/**
 * @brief Boolean status for simple success/failure operations.
 * @details Used when only success or failure information is needed,
 *          without specific error code details.
 */
typedef enum {
    FAILED = 0,      ///< Operation failed
    SUCCESS = 1      ///< Operation succeeded
} SIMPLE_STATUS;

/**
 * @brief Authentication status codes.
 * @details Specific status codes for authentication flow.
 */
typedef enum {
    AUTH_PENDING = 0,  ///< Authentication pending
    AUTH_SUCCESS = 1,  ///< Authentication successful
    AUTH_FAILED = 2,   ///< Authentication failed
    AUTH_LOCKED = 3    ///< Authentication locked due to too many failures
} AUTH_STATUS;

/**
 * @brief Debug access status codes.
 * @details Indicates current state of debug access.
 */
typedef enum {
    DEBUG_DISABLED = 0,      ///< Debug access disabled (BKBUG cleared)
    DEBUG_ENABLED = 1,       ///< Debug access enabled (BKBUG set)
    DEBUG_UNKNOWN = 2,       ///< Debug access status unknown
    DEBUG_TRANSITIONING = 3  ///< Debug access transition in progress
} DEBUG_STATUS;

// Section: Error Code Query Macros

/**
 * @brief Extract error category from status code.
 * @param status (Status_E) Status code to extract from.
 * @return (uint8_t) High nibble containing category code.
 */
#define GET_ERROR_CATEGORY(status) ((status) >> 4)

/**
 * @brief Extract error subcode from status code.
 * @param status (Status_E) Status code to extract from.
 * @return (uint8_t) Low nibble containing subcode.
 */
#define GET_ERROR_SUBCODE(status) ((status) & 0x0F)

/**
 * @brief Check if status indicates success.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if status is SUCCESS, false otherwise.
 */
#define IS_SUCCESS(status) ((status) == STATUS_SUCCESS)

/**
 * @brief Check if status indicates failure.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if status is not SUCCESS, false otherwise.
 */
#define IS_ERROR(status) ((status) != STATUS_SUCCESS)

/**
 * @brief Check if error is SPI-related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is SPI communication related.
 */
#define IS_SPI_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x01)

/**
 * @brief Check if error is crypto-related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is cryptographic operation related.
 */
#define IS_CRYPTO_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x02)

/**
 * @brief Check if error is authentication-related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is authentication/security related.
 */
#define IS_AUTH_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x03)

/**
 * @brief Check if error is memory-related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is memory/storage related.
 */
#define IS_MEMORY_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x04)

/**
 * @brief Check if error is parameter validation related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is parameter validation related.
 */
#define IS_PARAM_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x05)

/**
 * @brief Check if error is IRT system related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is IRT system related.
 */
#define IS_IRT_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x06)

/**
 * @brief Check if error is timeout related.
 * @param status (Status_E) Status code to check.
 * @return (bool) true if error is timeout related.
 */
#define IS_TIMEOUT_ERROR(status) (GET_ERROR_CATEGORY(status) == 0x07)

// Section: Error Handling Macros

/**
 * @brief Return immediately if status indicates error.
 * @param status (Status_E) Status code to check.
 * @details Usage: RETURN_IF_ERROR(function_call());
 *          Expands to: if (IS_ERROR(status)) return status;
 */
#define RETURN_IF_ERROR(status)                  \
    do                                           \
    {                                            \
        if ((IS_ERROR((status))))                \
        {                                        \
            return (status);                     \
        }                                        \
    } while (0)

/**
 * @brief Execute cleanup and return if status indicates error.
 * @param status (Status_E) Status code to check.
 * @param cleanup C statement to execute on error.
 * @details Usage: RETURN_IF_ERROR_WITH_CLEANUP(func(), cleanup_func());
 */
#define RETURN_IF_ERROR_WITH_CLEANUP(status, cleanup) \
    do                                                \
    {                                                 \
        if ((IS_ERROR((status))) != 0U)               \
        {                                             \
            (cleanup);                                \
            return (status);                          \
        }                                             \
    } while (0)

/**
 * @brief Validate pointer and return error if NULL.
 * @param ptr (void*) Pointer to validate.
 * @details Usage: VALIDATE_POINTER(buffer);
 *          Returns STATUS_ERROR_NULL_POINTER if ptr is NULL.
 */
#define VALIDATE_POINTER(ptr) \
    do { \
        if ((ptr) == NULL) { \
            return STATUS_ERROR_NULL_POINTER; \
        } \
    } while(0)

/**
 * @brief Validate parameter is within range.
 * @param value Parameter value to check.
 * @param min Minimum allowed value (inclusive).
 * @param max Maximum allowed value (inclusive).
 * @details Usage: VALIDATE_RANGE(offset, 0, 97);
 *          Returns STATUS_ERROR_PARAM_OUT_OF_RANGE if out of range.
 */
#define VALIDATE_RANGE(value, min, max) \
    do { \
        if ((value) < (min) || (value) > (max)) { \
            return STATUS_ERROR_PARAM_OUT_OF_RANGE; \
        } \
    } while(0)

// Section: Error Message Mapping (for debugging/logging)

/**
 * @brief Convert status code to human-readable error message.
 * @param status (Status_E) Status code to convert.
 * @return (const char*) String description of the error.
 * @note Only declare function, implementation in error_codes.c
 */
const char* Status_GetErrorMessage(Status_E status);

/**
 * @brief Convert status code to short error name.
 * @param status (Status_E) Status code to convert.
 * @return (const char*) Short name for the error code.
 * @note Only declare function, implementation in error_codes.c
 */
const char* Status_GetErrorName(Status_E status);

/**
 * @brief Log error with details.
 * @param file Source filename where error occurred.
 * @param line Line number where error occurred.
 * @param function Function name where error occurred.
 * @param status Status code to log.
 * @return (Status_E) The status code passed in (for chaining).
 * @note Only declare function, implementation in error_codes.c
 */
Status_E Status_LogError(const char* file, uint16_t line,
                         const char* function, Status_E status);

/**
 * @brief Log error with custom message.
 * @param status Status code to log.
 * @param message Custom error message.
 * @return (Status_E) The status code passed in (for chaining).
 * @note Only declare function, implementation in error_codes.c
 */
Status_E Status_LogErrorWithMessage(Status_E status, const char* message);

#ifdef __cplusplus
}
#endif

#endif /* ERROR_CODES_H */
