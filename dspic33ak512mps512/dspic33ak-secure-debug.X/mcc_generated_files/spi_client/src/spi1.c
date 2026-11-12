/**
 * SPI1 Generated Driver Source File
 * 
 * @file        spi1.c
 * 
 * @ingroup     spiclientdriver
 * 
 * @brief       This is the generated driver source file for SPI1 driver.
 *
 * @skipline @version     PLIB Version 1.2.3-dev.2
 *
 * @skipline    Device : dsPIC33AK512MPS512
*/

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
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/

// Section: Included Files
#include <xc.h>
#include "../spi1.h"

// Section: File specific data type definitions

/** 
 @ingroup spidriver
  @brief Dummy data to be sent for half duplex communication.
*/
#define SPI1_DUMMY_DATA 0x0

//Defines an object for SPI_CLIENT_INTERFACE.

const struct SPI_CLIENT_INTERFACE SPI1_Client = {
    .Initialize         = &SPI1_Initialize,
    .Deinitialize       = &SPI1_Deinitialize,
    .Close              = &SPI1_Close,
    .Open               = &SPI1_Open,
    .ByteExchange       = &SPI1_ByteExchange,
    .ByteRead           = &SPI1_ByteRead,    
    .ByteWrite          = &SPI1_ByteWrite,
    .IsRxReady          = &SPI1_IsRxReady,
    .IsTxReady          = &SPI1_IsTxReady,
};
        

/**
 @ingroup spiclientdriver
 @struct SPI1_CONFIG 
 @brief Defines the SPI1 configuration.
*/
struct SPI1_CLIENT_CONFIG
{ 
    uint32_t controlRegister1; //SPI1CON1
};

static const struct SPI1_CLIENT_CONFIG config[] = {  
                                        { 
                                            /*Configuration setting for CLIENT_CONFIG.
                                            SPI Mode : Mode 1*/
                                            0x81,//SPI1CON1
                                        },
                                    };

// Section: Driver Interface Function Definitions

void SPI1_Initialize (void)
{
    ANSELB = 0;
    //    spi_clock_initialize();
    SPI1BUF = 0;

    SPI1CON1 = 0;
    SPI1STATbits.SPIROV = 0;
    RPINR14bits.SDI1R = 0x0026UL; //RC5->SPI1:SDI1;
    RPOR9bits.RP38R = 0x0019UL; //RC5->SPI1:SDO1;
    RPINR14bits.SCK1R = 0x0023UL; //RC2->SPI1:SCK1IN;
    //    RPOR8bits.RP35R = 0x001AUL; //RC2->SPI1:SCK1OUT;

    _SPI1RXIF = 0;
    _SPI1RXIE = 0;
    SPI1CON1bits.MSTEN = 0;
    SPI1CON1bits.MCLKEN = 0;
    SPI1IMSKbits.SPIRBFEN = 1;
    // 8-bit mode.
    SPI1CON1bits.DISSDO = 1;
    SPI1BRG = 16;
    SPI1CON1bits.MODE16 = 0;
    SPI1CON1bits.MODE32 = 1;
    SPI1CON1bits.ENHBUF = 1;
    SPI1CON1bits.ON = 1;
}

void SPI1_Deinitialize (void)
{
    SPI1_Close();
    
    SPI1CON1 = 0x0;
    SPI1CON2 = 0x0;
    SPI1STAT = 0x28;
    SPI1BUF = 0x0;
    SPI1BRG = 0x0;
    SPI1URDT = 0x0;
}

void SPI1_Close(void)
{
    SPI1CON1bits.ON = 0U;
}

bool SPI1_Open(uint8_t spiConfigIndex)
{
    bool status = false;
    if(!SPI1CON1bits.ON)
    {
        SPI1CON1 = config[spiConfigIndex].controlRegister1;
        SPI1CON1bits.ON = 1U;
        
        status = true;
    }
    return status;
}

uint8_t SPI1_ByteExchange(uint8_t byteData)
{
    while(1U == SPI1STATbits.SPITBF)
    {

    }

    SPI1BUF = byteData;

    while (1U == SPI1STATbits.SPIRBE)
    {
    
    }

    return (uint8_t)SPI1BUF;
}

void SPI1_ByteWrite(uint8_t byteData)
{
    while(1U == SPI1STATbits.SPITBF)
    {

    }
    
    SPI1BUF = byteData;
}

uint8_t SPI1_ByteRead(void)
{
    while (1U == SPI1STATbits.SPIRBE)
    {
    
    }
    
    return (uint8_t)SPI1BUF;
}

bool SPI1_IsRxReady(void)
{    
    return (!SPI1STATbits.SPIRBE);
}

bool SPI1_IsTxReady(void)
{    
    return (!SPI1STATbits.SPITBF);
}

void SPI1_Send(uint32_t data)
{
    //DO Not Modify this code , This is not MCC generated code.
    SPI1CON1bits.ON = 0;
    SPI1CON1bits.DISSDI = 1;
    SPI1CON1bits.DISSDO = 0;
    SPI1CON1bits.ON = 1;
    asm volatile("REPEAT #0xF \n NOP");
    SPI1BUF = data;
    asm volatile("REPEAT #0x7F \n NOP");
    while ((0 == SPI1STATbits.SPITBE) || (0 == SPI1STATbits.SRMT))
    {
        /* Wait for SPI transmit buffer empty and shift register empty */
    }
    /************************************/
    asm volatile("REPEAT #0x7F \n NOP"); // Wait to make sure that the data has been completely sent from the buffer
    SPI1CON1bits.ON = 0;
    SPI1CON1bits.DISSDI = 0;
    SPI1CON1bits.DISSDO = 1;
    SPI1CON1bits.ON = 1;

}

void SPI1_SendBuffer(uint32_t* buffer, uint16_t length)
{
    for (uint16_t i = 0; i < length; i++) 
    {
        SPI1_Send(buffer[i]);
    }
}
