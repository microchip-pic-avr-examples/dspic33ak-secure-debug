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
#include <stdbool.h>
#include "readPublicKey.h"
#ifdef __XC__
#include <xc.h>
#endif

//#ifndef KEYSTORE_MEMORY_READ
//#define KEYSTORE_MEMORY_READ(destination, source, length) (void)memcpy(destination, source, length)
//#endif

#define KEY_ADDRRESS 0x80D000ul
#define P384_PUBLIC_KEY_SIZE    97UL

static bool ArgumentsAreInvalid(uint32_t offset, uint32_t length, void const * const pointer);

/**
 * @brief    Reads the specified memory from the keystore partition
 * @param    uint32_t offset - offset into the partition to start reading from
 * @param    size_t length - amount of data to read from partition
 * @param    void* buffer - pointer to where to write the data that is read
 * @return   size_t - the amount of data actually read
 */
size_t readPublicKey(uint32_t offset, size_t length, void* buffer)
{    

    /* cppcheck-suppress misra-c2012-11.4
    * 
    *  (Rule 11.4) ADVISORY: A conversion should not be performed between a
    *  pointer to object and an integer type
    * 
    *  Reasoning: The keystore is a binary object of data generated into an
    *  assembly file which contains no label to use for reference to.  
    *  Parsing of the keystore object happens at the start of the assigned
    *  keystore storage address.
    */
    const uint8_t* publicKeyStart = (const uint8_t*)KEY_ADDRRESS;

    size_t actualLength = length;
            
    if(ArgumentsAreInvalid(offset, length, buffer))
    {
        actualLength = 0;
    } 
    else 
    {
        KEYSTORE_MEMORY_READ(buffer, &publicKeyStart[offset], actualLength);
    }
    
    return actualLength;
}

/**
 * @brief    Checks if the arguments given for offset length and pointer to data are invalid
 * @param    uint32_t offset - offset into partition should be less than partition length
 * @param    size_t length - Number of bytes should be less than partition length
 * @param    void * pointer - Pointer should be non-null value
 * @return   boolean result of above rules including if values sum to in this partition
 */
static bool ArgumentsAreInvalid(uint32_t offset, uint32_t length, void const * const pointer)
{
    /* This is important to cast/store to a uint32_t for testing to verify any possible
     * roll-over effects of (offset + length) with varying sizes of size_t.
     */
    const uint32_t endOffset = offset + length;

    return  ((NULL == pointer) ||
            (offset >= P384_PUBLIC_KEY_SIZE) ||
            (length > P384_PUBLIC_KEY_SIZE) ||
            (endOffset > P384_PUBLIC_KEY_SIZE));
} 

