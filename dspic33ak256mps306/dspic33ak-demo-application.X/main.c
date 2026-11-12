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
 * @brief Demo application firmware running outside IRT protected region.
 * @details Simple LED toggle application that executes after successful IRT authentication.
 *          Demonstrates non-IRT region firmware execution following authentication flow.
 */

#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/pins.h"
#include "mcc_generated_files/uart/uart1.h"
#include <xc.h>
#include <stdbool.h>

/* Delay loop iteration count for LED toggle timing */
#define DELAY_ITERATIONS 6553500U

/* Function prototypes */
static void Demo_Application(void);
static void Print_IRT_Status(void);

/**
 * @brief Print IRT status bits (PLCK and DONE).
 * @details Reads IRTCTRL register and displays PLCK and DONE bit status via UART.
 *          PLCK=1 indicates IRT partition is locked.
 *          DONE=1 indicates IRT execution completed.
 */
static void Print_IRT_Status(void)
{
    const char* msg;

    /* Read PLCK and DONE status bits */
    uint8_t plck = (uint8_t)IRTCTRLbits.PLCK;
    uint8_t done = (uint8_t)IRTCTRLbits.DONE;

    /* Output status via UART */
    msg = "[APP] PLCK=";
    while(*msg != '\0')
    {
        UART1_Write(*msg);
        msg++;
    }
    UART1_Write(plck ? '1' : '0');

    msg = " DONE=";
    while(*msg != '\0')
    {
        UART1_Write(*msg);
        msg++;
    }
    UART1_Write(done ? '1' : '0');

    UART1_Write('\r');
    UART1_Write('\n');
}

/**
 * @brief Main application logic - LED toggle with UART output.
 * @details Initializes application peripherals and enters infinite loop with LED toggle.
 *
 * @note Clock transition: the IRT does not change the system clock before DONE. SYSTEM_Initialize()
 *       calls CLOCK_Initialize(), which switches to FRC first if a PLL is in use and then
 *       reconfigures the 200MHz PLL, so the PLL is never changed while the CPU runs from it.
 * @note IRT partition already locked - cannot access IRT code/data.
 * @note IVTBASE already relocated to application region by IRT (the application's __reset
 *       writes the same value again when it starts).
 */
static void Demo_Application(void)
{
    /* Initialize application peripherals (200MHz PLL, UART, GPIO) */
    SYSTEM_Initialize();

    /* UART line break and IRT status display */
    UART1_Write('\r');
    UART1_Write('\n');
    Print_IRT_Status();

    /* Infinite application loop */
    while(true)
    {
        /* Delay for LED toggle timing */
        for(volatile uint32_t i = 0U; i < DELAY_ITERATIONS; i++)
        {
            /* Empty delay loop */
        }

        /* Send heartbeat character */
        UART1_Write('*');

        /* Toggle LED */
        LED_Toggle();
    }
}

/**
 * @brief Application main - called by the application's C runtime after the IRT hands over.
 * @details The IRT calls through the first word of the application's interrupt table, which
 *          holds the address of the application's __reset. The C runtime (stack setup,
 *          .data copy, .bss clear, constructors) runs first and then calls main().
 *
 *          Entry conditions set by IRT:
 *          1. Secure debug authentication completed (or skipped if IACT not set)
 *          2. All IRT peripherals stopped (SPI1, TMR1, UART1 deinitialized)
 *          3. IVT relocated to application region
 *          4. DONE bit set - IRT partition locked until the next reset (PLCK=1)
 *          5. IRT region inaccessible
 *
 *          The system clock is left as the IRT configured it; the application's
 *          SYSTEM_Initialize() reconfigures it (see Demo_Application()).
 *
 * @return int Never returns - infinite loop in Demo_Application().
 *
 * @note Cannot access IRT code/data - triggers address error trap.
 */
int __attribute__((noreturn)) main(void)
{
    Demo_Application();

    /* Unreachable - Demo_Application() never returns */
    return 0;
}
