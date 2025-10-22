/*
;*****************************************************************************
;                                                                   		 *
;                       Software License Agreement                  		 *
;*****************************************************************************
;© [2024] Microchip Technology Inc. and its subsidiaries.					 *
;																			 *
;   Subject to your compliance with these terms, you may use Microchip 		 *
;   software and any derivatives exclusively with Microchip products. 		 *
;    You are responsible for complying with 3rd party license terms  		 *
;    applicable to your use of 3rd party software (including open source  	 *
;    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.?   *
;    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 	 *
;    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  		 *
;    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 		 *
;    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 			 *
;    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 		 *
;    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 		 *
;    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 		 *
;    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 		 *
;    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 		 *
;    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 		 *
;   THIS SOFTWARE.															 *
;*****************************************************************************/



/**
 * @file uart.c
 * 
 * This program is used to setup UART for serial printing.
 * UART BAUD set using "UART_BAUD" to 115200
 * UART Tx is mapped to RP2/RA1. This pin can be changed based on user's requirement.
 */
#include <xc.h>
#include "main.h"
//#define FPGA

//TBR
#ifndef FPGA
#define UART_BAUD             ((unsigned long)115200UL) // UART baud rate
#ifdef MIPS_200
#define FCY                   ((unsigned long)200000000UL) // FCY frequency in Hz
#else
#define FCY                   ((unsigned long)8000000UL) // FCY frequency in Hz
#endif
//TBR
#else
#define UART_BAUD             ((unsigned long)115200UL) // UART baud rate
#define FCY                   ((unsigned long)16666667UL) // FCY frequency in Hz
#endif


void UARTInit() {
    unsigned long brg;

    ANSELA = 0;
#ifndef FPGA
    // Added the UART pin for curiosity development board
//     _RP114R = _RPOUT_U1TX;
        RPINR13bits.U1RXR = 0x0032UL; //RD1->UART1:U1RX;
        RPOR28bits.RP114R = 0x0013UL;  //RH1->UART1:U1TX;
//    _RP4R = _RPOUT_U1TX; // RP3/RA2
#else
    _RP114R = _RPOUT_U1TX;
//    _RP3R = 10;         // Tx remap for BlueRidge.
#endif
    brg = (((FCY / 8 + UART_BAUD / 2) / UART_BAUD) - 1);
    U1BRG = (unsigned short) brg;

    U1CON = 0;
    U1STAT = 0;
    U1CONbits.BRGS = 1;
    U1CONbits.TXEN = 1;
    U1CONbits.RXEN = 1;
    U1CONbits.ON = 1;
}

unsigned char UARTIsCharReady() {
    return (U1STATbits.RXBE == 0);
}

void UARTWrite(unsigned char txData) {
    while (U1STATbits.TXBE == 0);
    U1TXB = (unsigned long) txData;
}

unsigned char UARTRead() {
    while (U1STATbits.RXBE != 0);
    return U1RXB;
}

int __attribute__((__section__(".libc.write"))) write(int handle, void *buffer, unsigned int len) {
    unsigned char *pData = (unsigned char*) buffer;
    unsigned short count;
    for (count = 0; count < len; count++) {
        UARTWrite(*pData++);
    }

    return count;
}
