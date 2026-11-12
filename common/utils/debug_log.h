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
 * @file debug_log.h
 * @brief Lightweight structured logging with compile-time level filtering
 * @details Zero-overhead logging system using macros. Logs can be completely
 *          compiled out by setting LOG_LEVEL to LOG_LEVEL_NONE.
 *
 * Usage:
 *   LOG_ERROR("Auth failed: 0x%02X", status);
 *   LOG_WARN("Retry %d of %d", attempt, max);
 *   LOG_INFO("Device unlocked");
 *   LOG_DEBUG("Hash[0]=0x%02X", hash[0]);
 *
 * Configuration:
 *   #define LOG_LEVEL LOG_LEVEL_INFO   // Set desired level
 *
 * Log Levels (higher level = more verbose):
 *   0 = NONE   (all logs disabled - saves maximum space)
 *   1 = ERROR  (only critical errors)
 *   2 = WARN   (warnings + errors)
 *   3 = INFO   (normal operation + warnings + errors)
 *   4 = DEBUG  (everything - development only)
 */

#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */

/* =============================================================================
 * Log Level Configuration
 * =============================================================================
 * Set LOG_LEVEL to control which logs are compiled in:
 *   LOG_LEVEL_NONE  (0) - All logs disabled (production - saves space)
 *   LOG_LEVEL_ERROR (1) - Only errors
 *   LOG_LEVEL_WARN  (2) - Warnings and errors
 *   LOG_LEVEL_INFO  (3) - Info, warnings, and errors (recommended)
 *   LOG_LEVEL_DEBUG (4) - Everything (development only)
 */
#define LOG_LEVEL_NONE  0
#define LOG_LEVEL_ERROR 1
#define LOG_LEVEL_WARN  2
#define LOG_LEVEL_INFO  3
#define LOG_LEVEL_DEBUG 4

/* Set the active log level here - change to LOG_LEVEL_NONE for production */
#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_INFO
#endif

/* =============================================================================
 * Log Macros with Compile-Time Filtering
 * =============================================================================
 * These macros expand to printf() only if the log level is enabled.
 * Otherwise they expand to nothing, resulting in zero code size overhead.
 */

#if LOG_LEVEL >= LOG_LEVEL_ERROR
    #define LOG_ERROR(fmt, ...) \
        (void)printf("\r\n[ERR ] " fmt, ##__VA_ARGS__)
#else
    #define LOG_ERROR(fmt, ...) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_WARN
    #define LOG_WARN(fmt, ...) \
        (void)printf("\r\n[WARN] " fmt, ##__VA_ARGS__)
#else
    #define LOG_WARN(fmt, ...) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
    #define LOG_INFO(fmt, ...) \
        (void)printf("\r\n[INFO] " fmt, ##__VA_ARGS__)
#else
    #define LOG_INFO(fmt, ...) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
    #define LOG_DEBUG(fmt, ...) \
        (void)printf("\r\n[DBG ] " fmt, ##__VA_ARGS__)
#else
    #define LOG_DEBUG(fmt, ...) ((void)0)
#endif

/* Specialized log macros for specific subsystems */
#define LOG_AUTH_START()        LOG_INFO("=== Authentication Start ===")
#define LOG_AUTH_SUCCESS()      LOG_INFO("=== Authentication SUCCESS ===")
#define LOG_AUTH_FAIL()         LOG_ERROR("=== Authentication FAILED ===")

#define LOG_RATE_LIMIT_LOCK(sec)   LOG_ERROR("Device LOCKED for %lu sec", (sec))
#define LOG_RATE_LIMIT_UNLOCK()    LOG_INFO("Device UNLOCKED")
#define LOG_RATE_LIMIT_ATTEMPT(n, max) LOG_WARN("Failed attempt %d/%d", (n), (max))

#define LOG_SPI_TIMEOUT(sec)    LOG_ERROR("SPI timeout after %d sec", (sec))
#define LOG_SPI_DATA_RX()       LOG_DEBUG("SPI data received")

#define LOG_IRT_INIT()          LOG_INFO("IRT initialization")
#define LOG_IRT_REGS()          LOG_DEBUG("Register values:")

/* Status code logging helper */
#define LOG_STATUS_ERROR(msg, code) \
    LOG_ERROR("%s: 0x%02X", (msg), (code))

/* Module identifier prefixes for easier filtering */
#define LOG_MODULE_IRT          "[IRT] "
#define LOG_MODULE_AUTH         "[AUTH]"
#define LOG_MODULE_RATE         "[RATE]"
#define LOG_MODULE_SIG          "[SIG] "
#define LOG_MODULE_HASH         "[HASH]"
#define LOG_MODULE_NVM          "[NVM] "
#define LOG_MODULE_SPI          "[SPI] "

/* Enhanced module-specific macros */
#define LOG_IRT_INFO(fmt, ...)   LOG_INFO(LOG_MODULE_IRT fmt, ##__VA_ARGS__)
#define LOG_IRT_ERROR(fmt, ...)  LOG_ERROR(LOG_MODULE_IRT fmt, ##__VA_ARGS__)

#define LOG_AUTH_INFO(fmt, ...)  LOG_INFO(LOG_MODULE_AUTH fmt, ##__VA_ARGS__)
#define LOG_AUTH_ERROR(fmt, ...) LOG_ERROR(LOG_MODULE_AUTH fmt, ##__VA_ARGS__)

#define LOG_RATE_INFO(fmt, ...)  LOG_INFO(LOG_MODULE_RATE fmt, ##__VA_ARGS__)
#define LOG_RATE_ERROR(fmt, ...) LOG_ERROR(LOG_MODULE_RATE fmt, ##__VA_ARGS__)

/* =============================================================================
 * Example Usage:
 * =============================================================================
 *
 * // In irt.c:
 * LOG_IRT_INFO("Starting @ 0x%08X", address);
 * LOG_AUTH_START();
 * if (error) {
 *     LOG_AUTH_ERROR("Failed: 0x%02X", status);
 * } else {
 *     LOG_AUTH_SUCCESS();
 * }
 *
 * // In rate_limiting.c:
 * LOG_RATE_LIMIT_ATTEMPT(attempts, MAX_ATTEMPTS);
 * if (locked) {
 *     LOG_RATE_LIMIT_LOCK(seconds);
 * }
 *
 * // Space Optimization:
 * // For production build, change LOG_LEVEL to LOG_LEVEL_ERROR or LOG_LEVEL_NONE
 * // This removes all INFO and DEBUG logs from compiled code
 *
 * =============================================================================
 */

#endif /* DEBUG_LOG_H */
