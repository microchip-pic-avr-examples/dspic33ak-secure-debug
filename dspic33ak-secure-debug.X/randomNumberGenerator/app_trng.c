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

#include <stdio.h>
#include <stdint.h>
#include <p33AK512MPS512.h>
#include "../mcc_generated_files/spi_client/spi1.h"
#include "../randomNumberGenerator/app_trng.h"
#include "../crypto/common_crypto/crypto_rng.h"
#include "../readPublicKey/readPublicKey.h"
#include "../common.h"

static const char * caption = "Random";

static inline void printHexArray(const char* label, void* Data, uint32_t size) 
{
    (void) printf(BLUE"\r\n ---------------------------------------------------------------------------------------------"RESET_COLOR);
    const uint8_t *ldata = (uint8_t *) Data;
    (void) printf("\r\n  %s   :  ", label);
    for (uint32_t i = 0; i < size; i++) 
    {
        if (i % 16U == 0U && i != 0U) 
        {
            (void) printf("\r\n              ");
        }
        (void) printf(" 0x%02X", ldata[i]);
    }
    printf("\n");
}

static void generateRandomNumber(uint8_t* randArray, uint32_t randLen)
{
#ifdef ENABLE_TEST_MODE
    (void) printf(MAG"\r\n\r\n *********************************************************************************************"RESET_COLOR);
    (void) printf(CYAN"\r\n *************************************** TRNG Size %ld ***************************************"RESET_COLOR, randLen);
    (void) printf(MAG"\r\n *********************************************************************************************"RESET_COLOR);
#endif
    (void) Crypto_Rng_Generate(CRYPTO_HANDLER_HW_INTERNAL, randArray, randLen, NULL, 0, 1);
#ifdef ENABLE_TEST_MODE
    printHexArray(caption, randArray, randLen);
#endif
}



void sendRandomNumber(uint8_t randomNumbersGenerated[]) 
{
    generateRandomNumber(randomNumbersGenerated, GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES);
    //256 bytes of RandonNumber and 4 bytes of Device IDui 
    uint32_t randomNumbersIn32BitFormat[GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES] = {0};
    uint32_t deviceId = readDeviceID();
    //Add the device ID as part of the Random array 
    randomNumbersGenerated[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES] = deviceId >> 24;
    randomNumbersGenerated[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES+1] = deviceId >> 16;
    randomNumbersGenerated[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES+2] = deviceId >> 8;
    randomNumbersGenerated[GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES+3] = deviceId;
            
    for (int i = 0; i < 64; i++) 
    {
        int index = i * 4;
        randomNumbersIn32BitFormat[i] = ((uint32_t) randomNumbersGenerated[index] << 24) | // MSB
                ((uint32_t) randomNumbersGenerated[index + 1] << 16) |
                ((uint32_t) randomNumbersGenerated[index + 2] << 8) |
                ((uint32_t) randomNumbersGenerated[index + 3]); // LSB
    }
    //Add 32bit device ID as the last 4Byte data;
    randomNumbersIn32BitFormat[GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES -1] = deviceId; 
    SPI1_SendBuffer(randomNumbersIn32BitFormat, GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES);
}

uint32_t readDeviceID(void)
{
    uint8_t deviceIDBuffer[__DEVID_LENGTH] = {0};
    const uint8_t* deviceIDAddress = (const uint8_t*)__DEVID_BASE;
    KEYSTORE_MEMORY_READ(deviceIDBuffer, &deviceIDAddress[0], __DEVID_LENGTH);
    return ((uint32_t)deviceIDBuffer[3] << 24) |
           ((uint32_t)deviceIDBuffer[2] << 16) |
           ((uint32_t)deviceIDBuffer[1] << 8)  |
           ((uint32_t)deviceIDBuffer[0]);
        
}
