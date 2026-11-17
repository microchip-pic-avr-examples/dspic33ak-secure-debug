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
 * @file nvm.c
 * @brief Non-volatile memory (NVM) programming implementation.
 * @details Implements page erase and word write operations using the NVM controller.
 */

// Section: Included Files
#include "nvm.h"
#include "../error_codes/error_codes.h"
#include <xc.h>

// Section: Interface Functions

/**
 * @brief Erases one page of NVM flash memory with verification.
 * @details Configures NVM controller for page erase mode, sets target address,
 *          initiates erase, waits for completion, checks hardware error flags,
 *          and reads back the whole page (NVM_PAGE_SIZE_WORDS words, from the
 *          page base) to ensure every word is erased.
 *
 * @param[in] address Physical address of NVM page to erase (uint32_t).
 *
 * @return Status_E result:
 *         - STATUS_SUCCESS: Page erased successfully and verified.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Hardware error flag set or WREN cleared.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: A word in the page did not read 0xFFFFFFFF.
 */
Status_E NVM_PageErase(uint32_t address) {
    Status_E nvmReturnStatus = STATUS_SUCCESS;
    NVMCON = 0x4003;
    NVMADR = address;
    NVMCONbits.WR = 1;

    while (NVMCONbits.WR != 0U)
    {
        //Wait till the write operaiton is over
    }

    // Check hardware error flag
    if (NVMCONbits.WRERR != 0U) {
        return STATUS_ERROR_NVM_ERASE_FAILED;
    }

    if (NVMCONbits.WREN == 0U) {
        nvmReturnStatus=STATUS_ERROR_NVM_ERASE_FAILED;
    }

    // Readback verification - every word of the erased page must read 0xFFFFFFFF.
    // The hardware erases the whole page containing 'address', so verify from the page base.
    if (nvmReturnStatus == STATUS_SUCCESS) {
        uint32_t pageBase = address & ~(NVM_PAGE_SIZE_BYTES - 1U);
        /* cppcheck-suppress premium-misra-c-2025-11.4
         *
         * (Rule 11.4) A conversion shall not be performed between a pointer to
         * object and an arithmetic type.
         *
         * Reasoning: The page base is a physical flash address supplied by the
         * caller as a uint32_t. The readback verification must access the flash
         * memory-mapped at that address; there is no symbol to reference.
         * The address is page aligned and fits the 32-bit pointer width.
         */
        const volatile uint32_t *pageWords = (const volatile uint32_t *)pageBase;

        for (uint32_t i = 0U; i < NVM_PAGE_SIZE_WORDS; i++) {
            if (pageWords[i] != 0xFFFFFFFFU) {
                nvmReturnStatus = STATUS_ERROR_NVM_VERIFY_FAILED;
                break;
            }
        }
    }

    return nvmReturnStatus;
}

/**
 * @brief Writes 128 bits (4 x 32-bit words) to NVM flash with verification.
 * @details Loads four 32-bit words into NVMDATA0-NVMDATA3, configures NVM for
 *          word write mode (0x4001), sets address, initiates write, waits for
 *          completion, checks hardware error flags, and reads back all four
 *          words to ensure the write succeeded.
 *
 * @param[in] address Destination NVM address for 128-bit write (uint32_t).
 * @param[in] data1 First 32-bit word (MSB) to write (uint32_t).
 * @param[in] data2 Second 32-bit word to write (uint32_t).
 * @param[in] data3 Third 32-bit word to write (uint32_t).
 * @param[in] data4 Fourth 32-bit word (LSB) to write (uint32_t).
 *
 * @return Status_E result:
 *         - STATUS_SUCCESS: 128-bit word written successfully and verified.
 *         - STATUS_ERROR_NVM_WRITE_FAILED: Hardware error flag set or WREN cleared.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Any readback word differs from the data written.
 */
Status_E NVM_WordWrite(uint32_t address, uint32_t data1, uint32_t data2, uint32_t data3, uint32_t data4) {
    Status_E nvmReturnStatus = STATUS_SUCCESS;
    NVMDATA0 = data1;
    NVMDATA1 = data2;
    NVMDATA2 = data3;
    NVMDATA3 = data4;
    NVMCON = 0x4001;
    NVMADR = address;
    NVMCONbits.WR = 1;

    while (NVMCONbits.WR != 0U)
    {
        //Wait till the write operaiton is over
    }

    // Check hardware error flag
    if (NVMCONbits.WRERR != 0U) {
        return STATUS_ERROR_NVM_WRITE_FAILED;
    }

    if (NVMCONbits.WREN == 0U) {
        nvmReturnStatus= STATUS_ERROR_NVM_WRITE_FAILED;
    }

    // Readback verification - all four 32-bit words of the 128-bit write must match
    if (nvmReturnStatus == STATUS_SUCCESS) {
        /* cppcheck-suppress premium-misra-c-2025-11.4
         *
         * (Rule 11.4) A conversion shall not be performed between a pointer to
         * object and an arithmetic type.
         *
         * Reasoning: The destination is a physical flash address supplied by the
         * caller as a uint32_t. The readback verification must access the flash
         * memory-mapped at that address; there is no symbol to reference.
         * The address fits the 32-bit pointer width and is 128-bit write aligned.
         */
        const volatile uint32_t *writtenWords = (const volatile uint32_t *)address;

        // Read the volatile words first so the logical || operands have no side effects (MISRA 13.5)
        const uint32_t readWord0 = writtenWords[0];
        const uint32_t readWord1 = writtenWords[1];
        const uint32_t readWord2 = writtenWords[2];
        const uint32_t readWord3 = writtenWords[3];

        if ((readWord0 != data1) ||
            (readWord1 != data2) ||
            (readWord2 != data3) ||
            (readWord3 != data4)) {
            nvmReturnStatus = STATUS_ERROR_NVM_VERIFY_FAILED;
        }
    }

    return nvmReturnStatus;
}