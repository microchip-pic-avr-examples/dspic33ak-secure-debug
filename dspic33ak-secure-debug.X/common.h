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

#ifndef COMMON_H
#define	COMMON_H


#define ENABLE_TEST_MODE

#define RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES                          260
#define SHA384_HASH_SIZE_IN_BYTES                                       48
#define P384_CURVE_SIGNATURE_SIZE_IN_BYTES                              96
#define P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES                             97
#define P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES                            24
#define GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES                           256
#define GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES                      65


/**************************************************/
/**************************************************/
#define MIPS_200                                                        1      

#define mIRT_PER_FLAG_PTR                                               0x80B000
#define mIRT_PER_FLAG                                                   0x1A1A2B2B
#define mIRT_REGION                                                     0x80A000

#define FICD_ADDRESS                                                    0x7F3010
#define UCA_BASE_ADDRESS                                                0x7F3000
#define DEFAULT_DATA                                                    0xFFFFFFFF
#define BKBUG_SET_DATA                                                  0xFFFFFFDF
#define BKBUG_CLEAR_DATA                                                0xFFFFFF5F

#define FIRMWARE_REGION_START_ADDRESS                                   0x80E000

#ifdef	__cplusplus
extern "C" {
#endif




#ifdef	__cplusplus
}
#endif

#endif	/* COMMON_H */

