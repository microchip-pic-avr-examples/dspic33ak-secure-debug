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
 * @file nvm.h
 * @brief Non-volatile memory (NVM) programming interface.
 * @details Provides functions for erasing NVM pages and writing 128-bit words to flash memory.
 */

#ifndef NVM_H
#define NVM_H

// Section: Included Files
#include <stdint.h>
#include <stddef.h>
#include "../error_codes/error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

// Section: Interface Functions

/**
 * @brief Erases one page of NVM (non-volatile memory) flash.
 * @details Sets NVMCON to page erase mode (0x4003), configures address,
 *          initiates erase operation, waits for completion, checks hardware
 *          error flags, and performs readback verification.
 *
 * @param[in] address Base physical address of NVM page to erase (uint32_t).
 *                    Must be aligned to page boundary and within valid NVM range.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Page successfully erased and verified.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Hardware error flag set or WREN cleared unexpectedly.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Readback verification failed (not 0xFFFFFFFF).
 *
 * @note Includes hardware error flag check (WRERR) and readback verification
 *       to ensure erase completed successfully.
 */
Status_E NVM_PageErase(uint32_t address);

/**
 * @brief Writes a 128-bit (4 x 32-bit word) value to NVM flash memory.
 * @details Loads all four data words into NVMDATA0-NVMDATA3 registers,
 *          sets NVMCON to word write mode (0x4001), configures address,
 *          initiates write, waits for completion, checks hardware error
 *          flags, and performs readback verification.
 *
 * @param[in] address Destination NVM address for write operation (uint32_t).
 *                    Must be word-aligned and within valid NVM range.
 * @param[in] data1 First 32-bit word of data to write (uint32_t).
 * @param[in] data2 Second 32-bit word of data to write (uint32_t).
 * @param[in] data3 Third 32-bit word of data to write (uint32_t).
 * @param[in] data4 Fourth 32-bit word of data to write (uint32_t).
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: 128-bit word successfully written and verified.
 *         - STATUS_ERROR_NVM_WRITE_FAILED: Hardware error flag set or WREN cleared unexpectedly.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Readback verification failed (data mismatch).
 *
 * @note Total: 128 bits (4 x 32 bits) written atomically in single operation.
 *       Includes hardware error flag check (WRERR) and readback verification.
 */
Status_E NVM_WordWrite(uint32_t address, uint32_t data1, uint32_t data2, uint32_t data3, uint32_t data4);



#ifdef	__cplusplus
}
#endif

#endif	/* NVM_H */

