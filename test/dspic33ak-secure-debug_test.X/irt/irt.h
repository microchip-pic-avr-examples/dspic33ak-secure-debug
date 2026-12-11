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
 * @file irt.h
 * @brief Interactive mode (IRT) main interface.
 * @details Provides functions for initializing IRT, managing debug mode access,
 *          and controlling Background Debug Enable/Disable (BKBUG) status registers.
 */

#ifndef IRT_H
#define IRT_H

// Section: Included Files
#include <stdint.h>
#include "../../../common/utils/error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Interface Functions

/**
 * @brief Set DONE bit from IRT region (test helper)
 * @details Sets DONE bit to prepare for PLCK transition.
 *          Must be called from IRT region. Returns to caller.
 */
void IRT_Set_DONE(void);

/**
 * @brief Main Interactive Mode (IRT) initialization and authentication entry point.
 * @details Initializes system peripherals, validates IACT mode, generates random challenge,
 *          computes SHA-384 hash, verifies ECDSA P-384 signature from master,
 *          and grants debug access on successful authentication. Executes in secure
 *          program memory region (IRT_REGION_MEMORY_ADDRESS).
 *
 * @return Status_E authentication and initialization result:
 *         - STATUS_SUCCESS: Authentication successful, debug access granted.
 *         - STATUS_ERROR_NOT_IN_IACT_MODE: IACT bit not set, not in interactive mode.
 *         - STATUS_ERROR_POWER_INIT_FAILED: Power initialization failed.
 *         - STATUS_ERROR_RNG_FAILED: Random number generation failed.
 *         - STATUS_ERROR_HASH_*_FAILED: Hash operation failed (init/update/final).
 *         - STATUS_ERROR_TIMEOUT: SPI or NVM operation timed out.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: Signature verification failed.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Public key read failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: Debug bit clear operation failed.
 *         Other error codes from dependent functions.
 *
 * @note Entry point for IRT region execution. Must not be called from normal program flow.
 *       Placement: __attribute__((space(prog), address(IRT_REGION_MEMORY_ADDRESS))).
 */
Status_E IRT_Main(void);

/**
 * @brief Sets Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA memory page and writes BKBUG_SET_DATA to FICD register.
 *          This grants debug access by setting the BKBUG bit.
 *
 * @return Status_E BKBUG set operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully set in FICD.
 *         - STATUS_ERROR_TIMEOUT: NVM erase or write operation timed out.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: NVM page erase failed.
 *         - STATUS_ERROR_BKBUG_SET_FAILED: NVM write operation failed.
 */
Status_E IRT_SetBKBUG(void);

/**
 * @brief Clears Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA memory page and writes BKBUG_CLEAR_DATA to FICD register.
 *          This disables debug access by clearing the BKBUG bit.
 *
 * @return Status_E BKBUG clear operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully cleared in FICD.
 *         - STATUS_ERROR_TIMEOUT: NVM erase or write operation timed out.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: NVM page erase failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: NVM write operation failed.
 */
Status_E IRT_ClearBKBUG(void);

/**
 * @brief Prints system status and program memory registers for debugging.
 * @details Outputs build date/time stamp, PR0ST (program memory start),
 *          PR0END (program memory end), and IRTCTRL register values
 *          to console. Called at start of IRT_Main to log initialization state.
 *
 * @return void No return value. Status information sent to printf (typically UART).
 *
 * @note Output format:
 *       - Build timestamp: __DATE__ and __TIME__ macros
 *       - PR0ST: Program memory start address (hex)
 *       - PR0END: Program memory end address (hex)
 *       - IRTCTRL: Current IRT control register value (hex)
 */
void IRT_PrintStatusRegistersValues(void);

#ifdef __cplusplus
}
#endif

#endif /* IRT_H */

