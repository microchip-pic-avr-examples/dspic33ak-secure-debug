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
 * @file common.h
 * @brief Common definitions and constants for the Interactive mode (IRT) application.
 * @details Contains memory addresses, size constants, and configuration macros used across the IRT system.
 * @note This file contains only macro definitions and constants. No functions are declared.
 */

#ifndef COMMON_H
#define COMMON_H

// Section: Macro Definitions

/* @note. Remove the comment for printing the Random numbers generated and to
          print the signature data received */
#define ENABLE_TEST_MODE

#define RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES                          260U
#define SHA384_HASH_SIZE_IN_BYTES                                       48U
#define P384_CURVE_SIGNATURE_SIZE_IN_BYTES                              96U
#define P384_CURVE_PUBLIC_KEY_SIZE_IN_BYTES                             97U
#define P384_CURVE_SIGNATURE_SIZE_IN_4_BYTES                            24U
#define GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES                           256U
#define GENERATED_RANDOM_NUMBER_SIZE_IN_FOUR_BYTES                      65U


/**************************************************/
/* Memory Address Definitions - IRT and Application */
/**************************************************/

/* IRT Memory Layout */
#define IRT_REGION_MEMORY_ADDRESS                                       0x80A000U

/* Application Memory Layout (OUTSIDE IRT region) */
/* Application must be outside IRT region (0x800000-0x80FFFF) for PLCK to work */
#define APPLICATION_IVT_BASE_ADDRESS                                    0x810100U
#define APPLICATION_START_ADDRESS                                       0x811400U

/* Configuration and Control Addresses */
#define FICD_ADDRESS                                                    0x7F3010U
#define UCA_BASE_ADDRESS                                                0x7F3000U
#define DEFAULT_DATA                                                    0xFFFFFFFFU
#define BKBUG_SET_DATA                                                  0xFFFFFFDFU
#define BKBUG_CLEAR_DATA                                                0xFFFFFF5FU
#ifdef	__cplusplus
extern "C" {
#endif




#ifdef	__cplusplus
}
#endif

#endif	/* COMMON_H */

