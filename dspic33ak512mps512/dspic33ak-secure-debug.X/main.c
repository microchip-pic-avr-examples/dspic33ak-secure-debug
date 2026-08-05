/*
? [2026] Microchip Technology Inc. and its subsidiaries.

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
 * @file main.c
 * @brief Main entry point for the Interactive mode (IRT) secure debug application.
 * @details Initializes the IRT system, manages the main application loop with LED toggling.
 */

/*!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! WARNING !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!*/
#warning "TO ENABLE THE SECURE DEBUG FEATURE, UNCOMMENT THE FOLLOWING LINE IN config_bits.c: #pragma config FWPUCB_WPUCB = 0x5B9B12E4. ONCE THE DEVICE IS PROGRAMMED AND RUN WITH THIS CONFIGURATION ENABLED, DIRECT PROGRAMMING ACCESS TO THE BOARD WILL BE PERMANENTLY DISABLED AND CANNOT BE REVERSED.REFER TO THE README.MD INCLUDED WITH THIS PROJECT FOR IMPORTANT DETAILS BEFORE PROCEEDING."

#include <stdio.h>
#include <stdlib.h>
#include "irt/irt.h"
#include "mcc_generated_files/system/pins.h"

#define MAX_ITERATIONS 6553500U
/**
 * @brief Main application entry point.
 * @details Initializes IRT system and enters an infinite loop that toggles LED1 at regular intervals.
 * @param (none) No input parameters.
 * @return (int) EXIT_SUCCESS upon completion (typically never reached).
 */
int main(void) {
    (void)IRT_Main();
    while (1) {
        for (uint32_t i = 0U; i < MAX_ITERATIONS; i++) 
        {
            //Just the delay to toggle LED
        }
        (void)printf("*");
        LED_Toggle();
    }
    return (EXIT_SUCCESS);
}