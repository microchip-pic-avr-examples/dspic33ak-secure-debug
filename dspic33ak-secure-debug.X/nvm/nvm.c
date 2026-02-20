/*
© [2024] Microchip Technology Inc. and its subsidiaries.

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

#include "nvm.h"
#include <xc.h>
/**
 * @brief nvm_page_erase - NVM page erase operation.
 * @param address
 */
void nvm_page_erase(uint32_t address) {
    NVMCON = 0x4003;
    NVMADR = address;
    NVMCONbits.WR = 1;
    while (NVMCONbits.WR);
}

/**
 * @brief function - nvm_word_write - Function to perform NVM word write operation
 * @param address
 * @param data1
 * @param data2
 * @param data3
 * @param data4
 */
void nvm_word_write(uint32_t address, uint32_t data1, uint32_t data2, uint32_t data3, uint32_t data4) {
    NVMDATA0 = data1;
    NVMDATA1 = data2;
    NVMDATA2 = data3;
    NVMDATA3 = data4;
    NVMCON = 0x4001;
    NVMADR = address;
    NVMCONbits.WR = 1;
    while (NVMCONbits.WR);
}