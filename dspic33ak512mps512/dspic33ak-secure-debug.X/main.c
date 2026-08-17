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
#include "common.h"
#include "mcc_generated_files/system/pins.h"

#define MAX_ITERATIONS 6553500U


void Demo_Application(void);

/**
 * @brief Main entry point for the secure debug application.
 * @details This function serves as the primary entry point that orchestrates the secure debug authentication sequence:
 *          1. Calls IRT_Main() which executes in IRT protected memory (IRT_REGION_MEMORY_ADDRESS)
 *             to perform debug authentication, rate limiting, and BKBUG management
 *          2. On successful authentication, IRT_Main() grants debug access, sets the DONE bit
 *             to lock the IRT partition, and returns STATUS_SUCCESS
 *          3. Transfers control to Demo_Application() which executes in non-IRT firmware region
 *             (FIRMWARE_REGION_START_ADDRESS)
 *
 *          The IRT_Main() function returns after setting DONE bit rather than jumping directly
 *          to the application. This main() function handles the sequential flow: debug authentication
 *          first, then application execution.
 *
 * @return int Returns EXIT_SUCCESS after Demo_Application() returns (which never happens due to
 *             infinite loop in Demo_Application).
 *
 * @note IRT_Main() is placed at IRT_REGION_MEMORY_ADDRESS (0x80A000), not main().
 * @note Demo_Application() is placed at FIRMWARE_REGION_START_ADDRESS (0x80E000).
 * @note DONE bit set by IRT_Main() locks the IRT partition before application starts.
 *
 * @see IRT_Main()
 * @see Demo_Application()
 */
int main(void) {
    /* IRT_Main handles authentication, sets DONE bit, and returns STATUS_SUCCESS */
    (void)IRT_Main();
    /* Transfer control to application firmware in non-IRT region */
    Demo_Application();
    /* Should never reach here - Demo_Application() contains infinite loop */
    return (EXIT_SUCCESS);
}

/**
 * @brief Application entry point for non-IRT region firmware.
 * @details Executes after IRT authentication completes. Displays IRTCTRL register status,
 *          function address, and continuously toggles LED with periodic status output.
 *          Located at FIRMWARE_REGION_START_ADDRESS (0x80E000) to ensure proper separation
 *          from IRT protected region.
 * @return void Never returns due to infinite loop.
 * @note This function must be placed at FIRMWARE_REGION_START_ADDRESS using address attribute.
 */
void __attribute__((space(prog), address(FIRMWARE_REGION_START_ADDRESS))) Demo_Application(void)
{
    /*
     * This is a non-IRT region, ensuring:
     * 1. Instruction fetch occurs from user program flash outside IRT region
     * 2. IRT partition is locked (DONE bit set) before application executes
     * 3. Proper 32+ byte separation between IRT end and application start
     */
    (void) printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
    (void) printf("\r\n\r\n In %s FUNCTION @ 0x%08X", __FUNCTION__, (unsigned int) Demo_Application);
    (void) printf("\r\n Application started in non-IRT region");
    while (1) {
        for (uint32_t i = 0U; i < MAX_ITERATIONS; i++) {
            //Just the delay to toggle LED
        }
        (void) printf("*");
        LED_Toggle();
    }
}