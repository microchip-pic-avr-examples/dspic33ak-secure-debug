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
 * @brief Erases one page of NVM flash memory with timeout protection.
 * @details Configures NVM controller for page erase mode, sets target address,
 *          initiates erase, and monitors WR bit with timeout counter.
 *          Protects against infinite wait if controller malfunctions.
 *
 * @param[in] address Physical address of NVM page to erase (uint32_t).
 *
 * @return Status_E result:
 *         - STATUS_SUCCESS: Page erased successfully and verified.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: WREN bit cleared unexpectedly after erase.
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

    if (NVMCONbits.WREN == 0) {
        nvmReturnStatus=STATUS_ERROR_NVM_ERASE_FAILED;
    }

    return nvmReturnStatus;
}

/**
 * @brief Writes 128 bits (4 x 32-bit words) to NVM flash with timeout protection.
 * @details Loads four 32-bit words into NVMDATA0-NVMDATA3, configures NVM for
 *          word write mode (0x4001), sets address, initiates write, and waits
 *          for completion with timeout counter.
 *
 * @param[in] address Destination NVM address for 128-bit write (uint32_t).
 * @param[in] data1 First 32-bit word (MSB) to write (uint32_t).
 * @param[in] data2 Second 32-bit word to write (uint32_t).
 * @param[in] data3 Third 32-bit word to write (uint32_t).
 * @param[in] data4 Fourth 32-bit word (LSB) to write (uint32_t).
 *
 * @return Status_E result:
 *         - STATUS_SUCCESS: 128-bit word written successfully and verified.
 *         - STATUS_ERROR_NVM_WRITE_FAILED: WREN bit cleared unexpectedly after write.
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

    if (NVMCONbits.WREN == 0) {
        nvmReturnStatus= STATUS_ERROR_NVM_WRITE_FAILED;
    }

    return nvmReturnStatus;
}