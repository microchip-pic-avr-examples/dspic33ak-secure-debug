#include <stdio.h>
#include "irt.h"
#include "../common.h"
#include "../mcc_generated_files/system/pins.h"
#include "../randomNumberGenerator/app_trng.h"
#include "../readPublicKey/readPublicKey.h"
#include "../crypto/common_crypto/crypto_hash.h"
#include "../crypto/common_crypto/crypto_common.h"
#include "../crypto/common_crypto/crypto_digsign.h"
#include "../common.h"
#include "../digitalSignatureVerification/verifyDigitalSignature.h"
#include "../nvm/nvm.h"
#include "../mcc_generated_files/spi_client/spi1.h"
#include "../mcc_generated_files/timer/tmr1.h"

void __attribute__((space(prog), address(mIRT_REGION))) IRTMain() 
{
    printf("\r\n\r\n In %s FUNCTION @ 0x%08X", __FUNCTION__, (unsigned int) IRTMain);
    uint32_t* FICD_ptr = (uint32_t*) FICD_ADDRESS;
    printf("\r\n BKBUG Status :: 0x%X", (unsigned int) (0x1 & (*FICD_ptr >> 7)));
    uint8_t randomNumbersGenerated[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES] ={0};
    uint8_t sha384GeneratedHashData[SHA384_HASH_SIZE_IN_BYTES] = {0};
    if (IRTCTRLbits.IACT) {
        TMR1_Start();
        printf("\r\n In IACT (TMOD12) mode...");
        while (1) 
        {
            while (SPI1STATbits.SPIRBE);
            uint32_t spiRead = SPI1BUF;
            if (spiRead) 
            {
                TMR1_Stop();
                sendRandomNumber(randomNumbersGenerated);
                generateHash(randomNumbersGenerated,sha384GeneratedHashData,RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);
                if(readSignatureData(sha384GeneratedHashData) == CRYPTO_DIGISIGN_SUCCESS) 
                {
                    printf("\r\nSignature Verified , Clearing BKBUG ");
                    IRTCTRLbits.DBG = 1;
                    IRTCTRLbits.EAA = 1;
                    printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
                    clearBKBUG();
                    SPI1_Close();
                    printf("\r\n Ready to enter Debug mode...!!!");
                }
                else 
                {
                    printf("\r\nSignature Verification fail");
                    return;
                }
            } 

        }
    }
//    Commented for testing purpose,     
//    IRTCTRLbits.DONE = 1;
 
}

void __attribute__((space(prog), address(FIRMWARE_REGION_START_ADDRESS))) NonIrt_Firmware()
{
    while (1) {
        uint32_t count = 0xFFFFFF;
        while (count--);
        LED1_Toggle();
        LED2_Toggle();
        printf("?");
    }
}

void LED_Blink(void)
{
    
}

void setBKBUG(void)
{
    nvm_page_erase(UCA_BASE_ADDRESS);
    nvm_word_write(FICD_ADDRESS, BKBUG_SET_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
}

void clearBKBUG(void)
{
    nvm_page_erase(UCA_BASE_ADDRESS);
    nvm_word_write(FICD_ADDRESS, BKBUG_CLEAR_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
}
