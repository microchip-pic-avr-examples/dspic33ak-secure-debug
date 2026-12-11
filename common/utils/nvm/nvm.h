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

// Section: Macro Definitions

/** @brief Flash erase page size in bytes (1024 32-bit words, data sheet Table 6-1). */
#define NVM_PAGE_SIZE_BYTES  4096U

/** @brief Number of 32-bit words in one flash erase page. */
#define NVM_PAGE_SIZE_WORDS  (NVM_PAGE_SIZE_BYTES / 4U)

// Section: Interface Functions

/**
 * @brief Erases one page of NVM (non-volatile memory) flash.
 * @details Sets NVMCON to page erase mode (0x4003), configures address,
 *          initiates erase operation, waits for completion, checks hardware
 *          error flags, and then reads back the entire page
 *          (NVM_PAGE_SIZE_WORDS 32-bit words) to confirm every word is 0xFFFFFFFF.
 *
 * @param[in] address Physical address within the NVM page to erase (uint32_t).
 *                    The hardware erases the whole page containing this address,
 *                    and verification covers that whole page.
 *
 * @return Status_E result code:
 *         - STATUS_SUCCESS: Page successfully erased and every word verified.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Hardware error flag set or WREN cleared unexpectedly.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: At least one word in the page is not 0xFFFFFFFF.
 */
Status_E NVM_PageErase(uint32_t address);

/**
 * @brief Writes a 128-bit (4 x 32-bit word) value to NVM flash memory.
 * @details Loads all four data words into NVMDATA0-NVMDATA3 registers,
 *          sets NVMCON to word write mode (0x4001), configures address,
 *          initiates write, waits for completion, checks hardware error
 *          flags, and reads back all four 32-bit words to verify them.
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
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Any of the four readback words differs from the data written.
 *
 * @note Total: 128 bits (4 x 32 bits) written atomically in single operation.
 *       Includes hardware error flag check (WRERR) and readback verification
 *       of all four words.
 */
Status_E NVM_WordWrite(uint32_t address, uint32_t data1, uint32_t data2, uint32_t data3, uint32_t data4);



#ifdef	__cplusplus
}
#endif

#endif	/* NVM_H */

