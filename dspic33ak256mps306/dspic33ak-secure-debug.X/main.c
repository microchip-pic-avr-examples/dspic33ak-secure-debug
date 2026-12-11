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
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S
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

#include "common/utils/common.h"
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>
/* PRQA S 5124 -- */
#include <stdlib.h>
#include <stdint.h>
#include "irt/irt.h"
#include "mcc_generated_files/spi_client/spi1.h"
#include "mcc_generated_files/timer/tmr1.h"
#include "mcc_generated_files/uart/uart1.h"

/**
 * @brief IRT region entry point and execution flow coordinator.
 * @details Executes secure debug authentication, locks IRT partition, and transfers control
 *          to demo application.
 *
 *          Execution flow:
 *          1. Execute IRT_Secure_Debug_App() for authentication
 *          2. Stop IRT peripherals (SPI1, TMR1, UART1)
 *          3. Relocate IVT to application region
 *          4. Set DONE bit to mark IRT execution complete
 *          5. Call the application's reset vector (its __reset) - hardware sets PLCK=1,
 *             locking IRT partition
 *
 * @return int Never returns - application contains infinite loop.
 *
 * @note DONE bit must be set BEFORE jumping to application.
 * @note All IRT peripherals must be stopped before DONE bit.
 * @note PLCK=1 locks the IRT partition read-only until the next reset.
 */
int main(void)
{
    /* Execute secure debug authentication */
    (void) IRT_Secure_Debug_App();
    (void) printf("\r\n[IRT] Jumping to application via reset vector at 0x%08X...", (unsigned int)APPLICATION_RESET_VECTOR_ADDRESS);

    /* Stop all IRT peripherals before DONE bit
     * Prevents crash when interrupt fires after IRT lock */
    SPI1_Close();
    TMR1_Stop();
    UART1_Deinitialize();

    /* Relocate IVT to application region */
    /* MISRA Deviation: Rule 11.6 - Cast required for hardware IVT register */
    __builtin_setIVTBASE((void *)(uintptr_t)APPLICATION_IVT_BASE_ADDRESS);

    /* NOPs ensure IVT relocation completes */
    asm("nop");
    asm("nop");
    asm("nop");
    asm("nop");

    /* Set DONE bit - marks IRT execution complete
     * Hardware sets PLCK=1 when first instruction outside IRT is fetched
     * After PLCK=1: IRT partition is locked read-only until the next reset */
    IRTCTRLbits.DONE = 1;

    /* NOPs ensure DONE bit propagates through CPU pipeline */
    asm("nop");
    asm("nop");
    asm("nop");
    asm("nop");

    /* Wait for DONE (IRTCTRL[2]) to read back as 1, then invalidate the
     * instruction cache and ISBs so no IRT-region lines remain cached when
     * control passes to the application. CHEINV clears itself when
     * invalidation completes. BTSS/BTSC are not supported 
    */
    asm volatile(
        "1: mov IRTCTRL, w0    \n"  /* Read IRTCTRL */
        "btst.z w0, #2         \n"  /* Z = ~DONE */
        "bra z, 1b             \n"  /* DONE clear (Z=1): keep waiting */
        "bset CHECON, #11      \n"  /* Set CHEINV */
        "2: mov CHECON, w0     \n"  /* Read CHECON */
        "btst.z w0, #11        \n"  /* Z = ~CHEINV */
        "bra nz, 2b            \n"  /* CHEINV still set: keep waiting */
    );

    /* Jump to application - one-way transfer, never returns.
     * The first word of the application's interrupt table holds the address of the
     * application's __reset, so its C runtime runs before main(). */
    static void (*volatile const appEntry)(void)
        __attribute__((address(APPLICATION_RESET_VECTOR_ADDRESS), space(prog), noload));
    appEntry();

    /* Unreachable - application never returns */
    (void) printf("\r\n ERROR: Returned from application!");
    return (EXIT_SUCCESS);
}


