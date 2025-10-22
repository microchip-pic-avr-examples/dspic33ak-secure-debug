/*
;*********************************************************************
;                                                                    *
;                       Software License Agreement                   *
;                                                                    *
;   The software supplied herewith by Microchip Technology           *
;   Incorporated (the "Company") for its dsPIC controller            *
;   is intended and supplied to you, the Company's customer,         *
;   for use solely and exclusively on Microchip dsPIC                *
;   products. The software is owned by the Company and/or its        *
;   supplier, and is protected under applicable copyright laws. All  *
;   rights are reserved. Any use in violation of the foregoing       *
;   restrictions may subject the user to criminal sanctions under    *
;   applicable laws, as well as to civil liability for the breach of *
;   the terms and conditions of this license.                        *
;                                                                    *
;   THIS SOFTWARE IS PROVIDED IN AN "AS IS" CONDITION.  NO           *
;   WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING,    *
;   BUT NOT LIMITED TO, IMPLIED WARRANTIES OF MERCHANTABILITY AND    *
;   FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE. THE     *
;   COMPANY SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL,  *
;   INCIDENTAL OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.  *
;                                                                    *
;   (c) Copyright 2024 Microchip Technology, All rights reserved.    *
;*********************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <xc.h>
#include "main.h"

uint32_t UART1_Receive32(void);
int main(int argc, char** argv) {
    clock_initialize();
    UARTInit();
    printf("\n\n\n\r\n ");
    printf(" ______________________________________________________________________________________________________________________________________________ \r\n");
    printf("\r\n\n\n\n Starting Security program :: %s - %s \r\n", __DATE__, __TIME__);
    printf("\n\n\r\n                 ______\r\n                /     /\\ \r\n               /     /##\\ \r\n              /     /####\\ \r\n             /     /######\\ \r\n            /     /########\\ \r\n           /     /##########\\ \r\n          /     /#####/\\#####\\ \r\n         /     /#####/++\\#####\\ \r\n        /     /#####/++++\\#####\\ \r\n       /     /#####/\\+++++\\#####\\ \r\n      /     /#####/  \\+++++\\#####\\ \r\n     /     /#####/    \\+++++\\#####\\ \r\n    /     /#####/      \\+++++\\#####\\ \r\n   /     /#####/        \\+++++\\#####\\ \r\n  /     /#####/__________\\+++++\\#####\\ \r\n /                        \\+++++\\#####\\ \r\n/__________________________\\+++++\\####/ \r\n\\+++++++++++++++++++++++++++++++++\\##/ \r\n \\+++++++++++++++++++++++++++++++++\\/ \r\n  `````````````````````````````````` \r\n\n\n");
    printf("\r\n PR0ST   = 0x%X", (unsigned int) PR0ST);
    printf("\r\n PR0END  = 0x%X", (unsigned int) PR0END);
    printf("\r\n PR0CTRL = 0x%X", (unsigned int) PR0CTRL);
    printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
    irt_main();
    printf("\r\n END OF IRT CODE............................");
    while (1) {
        uint32_t count = 0xFFFFFF;
        while (count--);
        printf("?");
    }
    return (EXIT_SUCCESS);
}

/**
 * @breif : Function to setup PMU
 * HPSELybits.SELECTx functionality counts are stored in HPCCNTL/Hx SFRs.
 */
void setup_pmu() {
    HPCCONbits.ON = 0; // Turn-off PMU
    HPCCONbits.CLR = 1; // Clear PMU
    HPSEL0bits.SELECT0 = 1; // Set PMU to capture clock cycles  
}

/**
 * @brief int_setup - External interrupt setup.
 */
void int_setup() {
    ANSELB = 0;
    _INT3R = 20;
    _INT3IF = 0;
    _INT3IE = 1;
}

/**
 * @brief spi1_setup - Function to setup SPI to receive authentication data.
 * SPI setup on PGC1 and PGD1
 */
void spi1_setup() {
    ANSELB = 0;
    //    spi_clock_initialize();
    SPI1BUF = 0;

    SPI1CON1 = 0;
    SPI1STATbits.SPIROV = 0;

    //    _SDI1R = 20; // PGC/PGD1
    //    _SCK1R = 21;
    //    _RP20R = _RPOUT_SDO1;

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
    //    SPI1CON1bits.ENHBUF = 1;
    SPI1CON1bits.ON = 1;
}

void spi_send(uint32_t data) {
    printf("\r\n Sending ack data via SPI :: data = 0x%08X", (unsigned int) data);
    /*Tx NOP*/
    SPI1CON1bits.ON = 0;
    SPI1CON1bits.DISSDI = 1;
    SPI1CON1bits.DISSDO = 0;
    SPI1CON1bits.ON = 1;
    asm volatile("REPEAT #0xF \n NOP");
    SPI1BUF = data;
    asm volatile("REPEAT #0x7F \n NOP");
    while ((0 == SPI1STATbits.SPITBE) || (0 == SPI1STATbits.SRMT));
    /************************************/
    asm volatile("REPEAT #0x7F \n NOP"); // Wait to make sure that the data has been completely sent from the buffer
    SPI1CON1bits.ON = 0;
    SPI1CON1bits.DISSDI = 0;
    SPI1CON1bits.DISSDO = 1;
    SPI1CON1bits.ON = 1;
}

void spi_close() {
    
    
    SPI1CON1 = 0;
//    _SDI1R = 0; // PGC/PGD1
//    _SCK1R = 0;
//    _RP20R = 0;
    RPINR14bits.SDI1R = 0x0UL; //RC5->SPI1:SDI1;
    RPOR9bits.RP38R = 0x0UL; //RC5->SPI1:SDO1;
    RPINR14bits.SCK1R = 0x0UL; //RC2->SPI1:SCK1IN;
    RPOR8bits.RP35R = 0x0UL; //RC2->SPI1:SCK1OUT;

}

/*
 * @breif : Function to set SPI Fp clock to 200MHz.
 */
void spi_clock_initialize() {
    OSCCFGbits.POSCMD = 0x0;
    OSCCFGbits.POSCIOFNC = 1;

#ifdef mMIPS_200
    PLL2CONbits.NOSC = 1; //new PLL input oscillator Fin
    PLL2CONbits.OSWEN = 1; // enable PLL switch
    while (PLL2CONbits.OSWEN);
    PLL2DIVbits.PLLFBDIV = 25; // feedback div = 25
    PLL2DIVbits.PLLPRE = 1; //Fin div(pre) = 1
    PLL2DIVbits.POSTDIV1 = 2; //FPLLout DIV1
    PLL2DIVbits.POSTDIV2 = 4; //FPLLout DIV2
    PLL2CONbits.ON = 1; // ON PLL1

    //Enable PLL Input and Feedback Divider update
    PLL2CONbits.PLLSWEN = 1;
    while (PLL2CONbits.PLLSWEN == 1);

    //Enable PLL Output Divider update
    PLL2CONbits.FOUTSWEN = 1;
    while (PLL2CONbits.FOUTSWEN);

    CLK9CONbits.NOSC = 6; //PLL1 as clock
#else
    CLK9CONbits.NOSC = 1; //FRC as Clock
#endif
    CLK9CONbits.ON = 1;
    CLK9CONbits.OE = 1;
    CLK9CONbits.OSWEN = 1; // enable PLL switch
    while (CLK9CONbits.OSWEN);

}

/**
 * @brief clock_initialize - Function initialize sys clock to 200MHz.
 */
void clock_initialize() {
    OSCCFGbits.POSCMD = 0x0;
    OSCCFGbits.POSCIOFNC = 1;

#ifndef mMIPS_200
    PLL1CONbits.NOSC = 1; //new PLL input oscillator Fin
    PLL1CONbits.OSWEN = 1; // enable PLL switch
    while (PLL1CONbits.OSWEN);
    PLL1DIVbits.PLLFBDIV = 200; // feedback div = 25
    PLL1DIVbits.PLLPRE = 2; //Fin div(pre) = 1
    PLL1DIVbits.POSTDIV1 = 2; //FPLLout DIV1
    PLL1DIVbits.POSTDIV2 = 2; //FPLLout DIV2
    PLL1CONbits.ON = 1; // ON PLL1

    //Enable PLL Input and Feedback Divider update
    PLL1CONbits.PLLSWEN = 1;
    while (PLL1CONbits.PLLSWEN == 1);

    //Enable PLL Output Divider update
    PLL1CONbits.FOUTSWEN = 1;
    while (PLL1CONbits.FOUTSWEN);

    CLK1CONbits.NOSC = 5; //PLL1 as clock
#else
    CLK9CONbits.NOSC = 1; //FRC as Clock
#endif
    CLK1CONbits.ON = 1;
    CLK1CONbits.OE = 1;
    CLK1CONbits.OSWEN = 1; // enable PLL switch
    while (CLK1CONbits.OSWEN);

}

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


/***********************************************************************/
/********************** INTERRUPT HANDLERS *****************************/

/***********************************************************************/

void __attribute__((interrupt)) _DefaultInterrupt() {
    printf("\r\n IN DEFAULT INTERRUPT :: INTTREG = 0x%X :: PCTRAP = 0x%X", (unsigned int) INTTREG, (unsigned int) PCTRAP);
    while (1);
}

void __attribute__((interrupt, context))_SPI1RXInterrupt() {
    _SPI1RXIF = 0;
    printf("\r\n read = 0x%X", (unsigned int) (SPI1BUF >> 2));

}

void __attribute__((interrupt, context))_INT3Interrupt() {
    _INT3IF = 0;
    printf("\r\n In INT3 Interrupt.");

}

/******************************************************************************/
/***************************** IRT CODE ***************************************/

/******************************************************************************/

void __attribute__((space(prog), address(mIRT_REGION))) irt_main() {
    printf("\r\n\r\n In %s FUNCTION @ 0x%08X", __FUNCTION__, (unsigned int) irt_main);
    uint32_t* FICD_ptr = (uint32_t*) 0x7F3010;
    printf("\r\n BKBUG Status :: 0x%X", (unsigned int) (0x1 & (*FICD_ptr >> 7)));

    if (IRTCTRLbits.IACT) {
        printf("\r\n In IACT (TMOD12) mode...");
        spi1_setup();

        while (1) {
            //TODO : Commented to check the support for UART instead of SPI

            
//            while (SPI1STATbits.SPIRBE) {
//                uint32_t count1 = 0xFFFFFF;
//                while (count1--);
//                printf(";");
//            }
//            uint32_t read = SPI1BUF;
            while (U1STATbits.RXBE) {
                uint32_t count1 = 0xFFFFFF;
                while (count1--);
                printf(";");
            }
            if ((U1STATbits.RXFOIF == 1)) {
                U1STATbits.RXFOIF = 0;
            }

//            uint32_t read = U1RXB;
            uint32_t read = UART1_Receive32();
//            printf("\r\n Read auth key = 0x%X", (unsigned int) read);
            
            printf("\r\n Read auth key = %c", (unsigned int) read);

            if (0x11223344 == read) {
                spi_send(mSUCCESSFUL_AUTH_CODE); // 
                printf("\r\n DataMatched.... Authentication Successful... :)");
            } else {
                spi_send(mINVALID_KEY_CODE);
                continue;
            }
            if (0x0 == (0x1 & (*FICD_ptr >> 7))) {
                printf("\r\n Setting BKBUG back...!!!");
                nvm_page_erase(0x7F3000);
                nvm_word_write(0x7F3010, 0xFFFFFFDF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
                SPI1CON1 = 0;
                printf("\r\n Waiting for TMOD12 exit...");
                spi_close();
                while (1); // Wait till TMOD12 exit...
            }
            set_debug_persistant_flag();

//            while (U1STATbits.RXBE) {
//                uint32_t count1 = 0xFFFFFF;
//                while (count1--);
//                printf(";");
//            }
//            if ((U1STATbits.RXFOIF == 1)) {
//                U1STATbits.RXFOIF = 0;
//            }
//            
//            uint32_t read = U1RXB;
//            printf("\r\n Read auth key = 0x%X", (unsigned int) read);
//
//            if (0x11223344 == read) {
////                spi_send(mSUCCESSFUL_AUTH_CODE); // 
//                printf("\r\n DataMatched.... Authentication Successful... :)");
//            } else {
////                spi_send(mINVALID_KEY_CODE);
//                printf("Authentication Unsuccessful");
//                continue;
//            }
//            if (0x0 == (0x1 & (*FICD_ptr >> 7))) {
//                printf("\r\n Setting BKBUG back...!!!");
//                nvm_page_erase(0x7F3000);
//                nvm_word_write(0x7F3010, 0xFFFFFFDF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
////                SPI1CON1 = 0;
//                printf("\r\n Waiting for TMOD12 exit...");
////                spi_close();
//                while (1); // Wait till TMOD12 exit...
//            }
//            set_debug_persistant_flag();
        }
    }

    if (check_debug_persistant_flag()) {
        printf("\r\n Debug Persistant flag detected.... :) \r\n Clearing BKBUG");
        IRTCTRLbits.DBG = 1;
        IRTCTRLbits.EAA = 1;
        printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
        nvm_page_erase(0x7F3000);
        nvm_word_write(0x7F3010, 0xFFFFFF5F, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
        clear_debug_persistant_flag();
        spi_close();
        printf("\r\n Ready to enter Debug mode...!!!");
        asm("reset");
    }
    //    IRTCTRLbits.DONE = 1;
    //    CHECONbits.CHEINV = 1;
}

void __attribute__((space(prog), address(mIRT_REGION + 0x300))) set_debug_persistant_flag() {

    nvm_page_erase(mIRT_PER_FLAG_PTR);
    nvm_word_write(mIRT_PER_FLAG_PTR, mIRT_PER_FLAG, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
    printf("\r\n Waiting for TMOD12 exit...");
    spi_close();
    while (1); // Wait till TMOD12 exit...
}

void __attribute__((space(prog), address(mIRT_REGION + 0x350))) clear_debug_persistant_flag() {

    nvm_page_erase(mIRT_PER_FLAG_PTR);
    nvm_word_write(mIRT_PER_FLAG_PTR, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
}

uint8_t __attribute__((space(prog), address(mIRT_REGION + 0x250))) check_debug_persistant_flag() {
    uint32_t* debug_mode_flag = (uint32_t*) mIRT_PER_FLAG_PTR;
    return (mIRT_PER_FLAG == *debug_mode_flag);
}

uint32_t UART1_Receive32(void) {
    uint32_t value = 0;
    uint8_t byte;
    int count = 0;

    while (count < 4) { // Read exactly 4 bytes
        while (U1STATbits.RXBE); // Wait until buffer has data
        byte = U1RXB;
        value = (value << 8) | byte;
        count++;
    }

    return value;
}
