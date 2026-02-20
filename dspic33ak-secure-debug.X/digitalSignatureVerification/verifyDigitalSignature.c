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

#include "../digitalSignatureVerification/verifyDigitalSignature.h"

static st_Crypto_Hash_Sha_Ctx shaCtx __attribute__((aligned(4)));
static const char * caption = "SHA   ";

void convert4BytesSignatureToBytes(uint8_t *dst, const uint32_t *src, uint16_t count);

crypto_DigiSign_Status_E readSignatureData(uint8_t *hashedData) 
{
    uint32_t signatureDataIn24Bytes[P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES] = {0};
    uint8_t publicKey[P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES];
    int8_t hashStatus = 0;
    uint8_t signatureDataInBytes[P384_CURVE_SIGNATURE_SIZE_IN_BYTES];
    // Send the dummy data to fetch the data from the master
    SPI1_Send(0xFFFFFFFF);
    for (int i = 0; i < P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES; i++) 
    {
        SPI1_Send(0xFFFFFFFF);
        while (SPI1STATbits.SPIRBE) 
        {
            uint32_t count1 = 0xFFFFFF;
            while (count1--);
            printf(";");
        }
        uint32_t read = SPI1BUF;
        if (read != 0x00) 
        {
            signatureDataIn24Bytes[i] = read;
#ifdef ENABLE_TEST_MODE
            printf("\r\nSignature value Received= 0x%X", (unsigned int) signatureDataIn24Bytes[i]);
#endif
        }
    }
    convert4BytesSignatureToBytes(signatureDataInBytes,signatureDataIn24Bytes,(sizeof(signatureDataIn24Bytes)/4));
    readPublicKey(0, P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES, publicKey);
    return Crypto_DigiSign_Ecdsa_Verify(
                                CRYPTO_HANDLER_HW_INTERNAL,
                                hashedData,
                                SHA384_HASH_SIZE_IN_BYTES, 
                                signatureDataInBytes, 
                                sizeof(signatureDataInBytes), 
                                publicKey, 
                                sizeof(publicKey), 
                                &hashStatus, 
                                CRYPTO_ECC_CURVE_P384, 
                                0x1U);
    
}



void convert4BytesSignatureToBytes(uint8_t *dst, const uint32_t *src, uint16_t count)
{
    for (uint16_t i = 0; i < count; i++)
    {
        uint32_t val = src[i];
        dst[i * 4 + 0] = (val >> 24) & 0xFF; // Most significant byte
        dst[i * 4 + 1] = (val >> 16) & 0xFF;
        dst[i * 4 + 2] = (val >> 8) & 0xFF;
        dst[i * 4 + 3] = (val >> 0) & 0xFF; // Least significant byte
    }
}

void generateHash(uint8_t *ptr_data, uint8_t *hashedData , uint32_t dataLen)
{
    if(Crypto_Hash_Sha_Init(&shaCtx, CRYPTO_HASH_SHA2_384, CRYPTO_HANDLER_HW_INTERNAL, 1) ==  CRYPTO_HASH_SUCCESS){
        printf("\r\n HASH_INIT");
    }
    if(Crypto_Hash_Sha_Update(&shaCtx, ptr_data, dataLen) == CRYPTO_HASH_SUCCESS){
        printf("\r\n HASH_UPDATE");
    }
    if(Crypto_Hash_Sha_Final(&shaCtx, hashedData) == CRYPTO_HASH_SUCCESS){
        printf("\r\n HASH_DONE");
    }
}

