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
#include "common/utils/error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Interface Functions

/**
 * @brief Secure debug authentication application running in IRT region.
 * @details Implements the complete secure debug authentication flow: validates IACT mode,
 *          generates random challenge, computes SHA-384 hash, verifies ECDSA P-384 signature,
 *          implements rate limiting for brute-force protection, and grants debug access
 *          (BKBUG bit) upon successful authentication. Executes in IRT protected region.
 *
 *          Authentication Flow:
 *          1. Check IACT mode and initialize peripherals
 *          2. Generate 260-byte random challenge using TRNG (256-byte random + 4-byte device ID)
 *          3. Transmit 260-byte challenge to debugger via SPI
 *          4. Compute SHA-384 hash of challenge locally (hash is not transmitted)
 *          5. Receive signed response from debugger
 *          6. Verify ECDSA P-384 signature using stored public key
 *          7. Check rate limiting (max 3 failed attempts, 20s lockout)
 *          8. Grant/deny debug access based on verification result
 *
 * @return Status_E authentication result:
 *         - STATUS_SUCCESS: Authentication successful and debug access granted, or the
 *           device is not in IACT mode and no authentication is needed.
 *         - STATUS_ERROR_TIMEOUT: SPI timeout waiting for debugger data.
 *         - STATUS_ERROR_RNG_FAILED: Random number generation failed.
 *         - STATUS_ERROR_HASH_*_FAILED: Hash operation failed.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: Signature verification failed
 *           (the failed attempt is counted and saved to flash first).
 *         - STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED: The failed attempt reached the maximum; device now locked.
 *         Other error codes from dependent modules (see irt.c for the complete list).
 *
 * @note Called from main() at device reset. Runs in the IRT protected region (0x800000 - 0x80FFFF).
 * @note Rate limiting: 3 failed attempts trigger 20-second lockout, state persists in flash across resets.
 * @note SPI timeout is 10 seconds per authentication attempt.
 * @note A locked device does not return; it waits until the lockout expires.
 * @see main()
 * @see IRT_SetBKBUG()
 * @see IRT_ClearBKBUG()
 */
Status_E IRT_Secure_Debug_App(void);

/**
 * @brief Sets Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA memory page and writes BKBUG_SET_DATA to FICD register.
 *          This grants debug access by setting the BKBUG bit.
 *
 * @return Status_E BKBUG set operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully set in FICD.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: NVM page erase failed.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: NVM page erase readback verification failed.
 *         - STATUS_ERROR_BKBUG_SET_FAILED: NVM write operation (or its verification) failed.
 */
Status_E IRT_SetBKBUG(void);

/**
 * @brief Clears Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA memory page and writes BKBUG_CLEAR_DATA to FICD register.
 *          This disables debug access by clearing the BKBUG bit.
 *
 * @return Status_E BKBUG clear operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully cleared in FICD.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: NVM page erase failed.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: NVM page erase readback verification failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: NVM write operation (or its verification) failed.
 */
Status_E IRT_ClearBKBUG(void);

/**
 * @brief Prints system status and program memory registers for debugging.
 * @details Outputs build date/time stamp, PR0ST (program memory start),
 *          PR0END (program memory end), and IRTCTRL register values
 *          to console. Called at start of IRT_Secure_Debug_App to log initialization state.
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

