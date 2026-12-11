/*
Copyright (c) [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip
    software and any derivatives exclusively with Microchip products.
    You are responsible for complying with 3rd party license terms
    applicable to your use of 3rd party software (including open source
    software) that may accompany Microchip software. SOFTWARE IS AS IS.
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIPS
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.
*/
/**
 * @file irt.c
 * @brief Interactive mode (IRT) implementation.
 * @details Implements IRT authentication, debug mode access control, and BKBUG management.
 */

// Section: Included Files
#include <stdio.h>
#include <string.h>
#include "irt.h"
#include "../../../common/utils/error_codes/error_codes.h"
#include "../common.h"
#include "../rate_limiting/rate_limiting.h"
#include "../rate_limiting/rate_limiting_storage.h"
#include "../timer_manager/timer_manager.h"
#include "../mcc_generated_files/system/pins.h"
#include "../random_number_generator/app_trng.h"
#include "../../../common/utils/read_public_key/read_public_key.h"
#include "../crypto/common_crypto/crypto_hash.h"
#include "../crypto/common_crypto/crypto_common.h"
#include "../crypto/common_crypto/crypto_digsign.h"
#include "../digital_signature_verification/verify_digital_signature.h"
#include "../../../common/utils/nvm/nvm.h"
#include "../mcc_generated_files/spi_client/spi1.h"
#include "../mcc_generated_files/system/system.h"

// Section: Macro Definitions

/** @brief SPI operation timeout in seconds (prevents infinite blocking) */
#define SPI_TIMEOUT_SECONDS 10U

// Section: Interface Functions

/**
 * @brief Main Interactive Mode authentication and debug access control function.
 * @details Executes in secure program memory region (IRT_REGION_MEMORY_ADDRESS). Initializes system,
 *          validates IACT mode, waits for SPI authentication request,
 *          generates 260-byte random challenge (256-byte RNG + 4-byte device ID),
 *          computes SHA-384 hash of challenge, reads ECDSA P-384 signature via SPI,
 *          verifies signature against hash using public key from keystore,
 *          and grants debug access by clearing BKBUG on successful verification.
 *          Comprehensive error handling: any step failure returns immediately
 *          with specific error code.
 *
 * @return Status_E authentication result:
 *         - STATUS_SUCCESS: Signature valid, debug access granted (BKBUG cleared).
 *         - STATUS_ERROR_NOT_IN_IACT_MODE: IACT bit not set (not interactive mode).
 *         - STATUS_ERROR_POWER_INIT_FAILED: Power subsystem initialization failed.
 *         - STATUS_ERROR_RNG_FAILED: Random number generation failed.
 *         - STATUS_ERROR_HASH_INIT_FAILED: SHA-384 context initialization failed.
 *         - STATUS_ERROR_HASH_UPDATE_FAILED: SHA-384 data update operation failed.
 *         - STATUS_ERROR_HASH_FINAL_FAILED: SHA-384 hash finalization failed.
 *         - STATUS_ERROR_TIMEOUT: SPI or NVM operation timed out.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: ECDSA signature verification failed.
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Public key read from keystore failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: BKBUG clear operation failed.
 *         Other: error codes from dependency functions.
 *
 * @note Placement: __attribute__((space(prog), address(IRT_REGION_MEMORY_ADDRESS))).
 *       No parameters. Polls SPI1STATbits.SPIRBE until data available (SPI1BUF != 0).
 *       Timer (TMR1) managed during authentication: started on entry, stopped on data.
 */
 /* Initialize rate limiting to prevent brute-force attacks */

    
Status_E __attribute__((space(prog), address(IRT_REGION_MEMORY_ADDRESS))) IRT_Main(void)
{
    SYSTEM_Initialize();
    IRT_PrintStatusRegistersValues();
    (void)printf("\r\n\r\n In %s FUNCTION @ 0x%08X", __FUNCTION__, (unsigned int) IRT_Main);
    uint32_t *ficdPtr = (uint32_t *) FICD_ADDRESS;
    (void)printf("\r\n BKBUG Status :: 0x%X", (unsigned int) (0x1 & ((unsigned int)(*ficdPtr >> 7))));

    if (!IRTCTRLbits.IACT)
    {
        return STATUS_ERROR_NOT_IN_IACT_MODE;
    }

    uint8_t randomNumberGenerated[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES] = {0};
    uint8_t sha384HashData[SHA384_HASH_SIZE_IN_BYTES] = {0};

    (void)printf("\r\n In IACT (TMOD12) mode...");
    /* Initialize timer manager for rate limiting */
    Status_E timerInitStatus = TimerManager_Initialize();
    if (IS_ERROR(timerInitStatus)) {
        (void)printf("\r\n[ERROR] Timer manager initialization failed: 0x%02X", timerInitStatus);
        return timerInitStatus;
    }

    AUTHENTICATION_STATE authState = {0};
    /* Load the rate Limiter state from the flash*/
    Status_E loadStatus = RateLimit_LoadStateFromFlash(&authState);
    if (IS_ERROR(loadStatus)) {
        (void)printf("\r\n[ERROR] Failed to load rate limit state from flash: 0x%02X", loadStatus);
        return loadStatus;
    }

    /* If device is locked from previous session, restart timer for timeout counting */
    if (authState.locked == LOCKED_STATE) {
        (void)printf("\r\n[INFO] Device locked from previous session. Starting timeout tracking.");
        /* Restore timeout counter from lastAttemptTime field in flash */
        Auth_SetTimeoutElapsed(authState.lastAttemptTime);
        (void)TimerManager_Start(TIMER_TMR1);
    }

    while (1)
    {
        /* Check rate limiting before attempting authentication */
        uint8_t wasLocked = authState.locked;  /* Track if device was locked */
        Status_E limitCheckStatus = Auth_CheckRateLimit(&authState);
        
        /* If timeout expired and device just unlocked, save the reset state to flash */
        if (wasLocked == LOCKED_STATE && authState.locked == UNLOCKED_STATE && !IS_ERROR(limitCheckStatus)) {
            (void)printf("\r\n[INFO] Device unlocked by timeout. Saving reset state to flash.");
            Status_E unlockSaveStatus = RateLimit_SaveStateToFlash(&authState);
            if (IS_ERROR(unlockSaveStatus)) {
                (void)printf("\r\n[ERROR] Failed to save unlocked state: 0x%02X", unlockSaveStatus);
                return unlockSaveStatus;
            }
        }

        if (IS_ERROR(limitCheckStatus)) {
            (void)TimerManager_Stop(TIMER_SPI_TIMEOUT);
            (void)TimerManager_Start(TIMER_DELAY);
            (void)printf("\r\n[ERROR] Authentication locked. Try again in %lu seconds.", Auth_GetSecondsUntilUnlock(&authState));
            while (TimerManager_GetElapsedSecondsByType(TIMER_DELAY) < 1U)
            {
                /* Continuously drain SPI buffer during lockout to discard stale data */
                while (SPI1STATbits.SPIRBE == 0U)
                {
                    (void) SPI1BUF;  /* Discard data received during lockout period */
                }
            }
            (void)TimerManager_Stop(TIMER_DELAY);
            /* Continue looping - timeout may expire and unlock the device */
            continue;
        }

        /* Start SPI timeout timer and wait for SPI data */
        (void)TimerManager_Start(TIMER_SPI_TIMEOUT);

        while (SPI1STATbits.SPIRBE != 0U)
        {
            if (TimerManager_HasTimedOut(TIMER_SPI_TIMEOUT, SPI_TIMEOUT_SECONDS))
            {
                (void)printf("\r\n[ERROR] SPI timeout - no data received after %d seconds", SPI_TIMEOUT_SECONDS);
                (void)TimerManager_Stop(TIMER_SPI_TIMEOUT);
                return STATUS_ERROR_TIMEOUT;  /* Skip this iteration and wait for next SPI request */
            }
        }

        /* SPI data received, stop timeout timer */
        (void)TimerManager_Stop(TIMER_SPI_TIMEOUT);
        uint32_t spiRead = SPI1BUF;
        if (spiRead != 0U)
        {
            Status_E randomStatus = IRT_SendRandomNumber(randomNumberGenerated);
            if (IS_ERROR(randomStatus))
            {
                (void)printf("\r\nRandom number generation failed: 0x%02X", randomStatus);
                return randomStatus;
            }

            Status_E hashStatus = IRT_GenerateHash(randomNumberGenerated, sha384HashData, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);
            if (IS_ERROR(hashStatus))
            {
                (void)printf("\r\nHash generation failed: 0x%02X", hashStatus);
                return hashStatus;
            }

            Status_E verifyStatus = IRT_ReadSignatureDataAndVerify(sha384HashData);
            if (IS_ERROR(verifyStatus))
            {
                (void)printf("\r\nSignature Verification failed: 0x%02X", verifyStatus);

                /* Record failed attempt for rate limiting */
                Status_E failureRecord = Auth_RecordFailure(&authState);

                /* Save timeoutElapsed to authState before persisting to flash */
                if (authState.locked == LOCKED_STATE) {
                    authState.lastAttemptTime = Auth_GetTimeoutElapsed();
                }

                /* Save updated state to flash for persistence across resets */
                Status_E saveStatus = RateLimit_SaveStateToFlash(&authState);
                if (IS_ERROR(saveStatus)) {
                    (void)printf("\r\n[ERROR] Failed to save rate limit state: 0x%02X", saveStatus);
                    return saveStatus;
                }

                /* Check if rate limiting error occurred */
                if (IS_ERROR(failureRecord)) {
                    (void)printf("\r\nRate limiting: %s", Status_GetErrorMessage(failureRecord));
                    return failureRecord;
                }

                /* Return after failed authentication attempt */
                return verifyStatus;
            }

            /* Record successful authentication - resets rate limiting counter */
            Status_E successRecord = Auth_RecordSuccess(&authState);
            if (IS_ERROR(successRecord)) {
                (void)printf("\r\nFailed to record success: 0x%02X", successRecord);
                return successRecord;
            }

            /* Save reset state to flash */
            Status_E successSaveStatus = RateLimit_SaveStateToFlash(&authState);
            if (IS_ERROR(successSaveStatus)) {
                (void)printf("\r\n[ERROR] Failed to save success state: 0x%02X", successSaveStatus);
                return successSaveStatus;
            }

            (void)printf("\r\n[SUCCESS] Authentication successful,Signature Verified,Clearing BKBUG");

            /* Clear sensitive data from RAM before granting debug access */
            (void)memset(randomNumberGenerated, 0, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);
            (void)memset(sha384HashData, 0, SHA384_HASH_SIZE_IN_BYTES);
            /* Allowing the external access to the device and debug access */
            IRTCTRLbits.DBG = 1;
            IRTCTRLbits.EAA = 1;
            
            (void)printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
            Status_E clearStatus = IRT_ClearBKBUG();
            if (IS_ERROR(clearStatus))
            {
                (void)printf("\r\nBKBUG clear failed: 0x%02X", clearStatus);
                return clearStatus;
            }
            
            SPI1_Close();
            (void)printf("\r\n Ready to enter Debug mode...!!!");
            /* Setting the DONE bit to indicate IRT Execution is done*/
            Nop();
            Nop();
            IRTCTRLbits.DONE = 1;
            Nop();
            Nop();
            return STATUS_SUCCESS;
        }
    }
}

/**
 * @brief Sets Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA page to clear register, writes BKBUG_SET_DATA constant
 *          to enable background debug mode. Error checks both erase and write.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully set in FICD register.
 *         - STATUS_ERROR_TIMEOUT: NVM erase or write timed out.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase operation failed.
 *         - STATUS_ERROR_BKBUG_SET_FAILED: FICD write operation failed.
 */
Status_E IRT_SetBKBUG(void)
{
    Status_E eraseStatus = NVM_PageErase(UCA_BASE_ADDRESS);
    RETURN_IF_ERROR(eraseStatus);

    Status_E writeStatus = NVM_WordWrite(FICD_ADDRESS, BKBUG_SET_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
    if (IS_ERROR(writeStatus))
    {
        return STATUS_ERROR_BKBUG_SET_FAILED;
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Clears Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA page to clear register, writes BKBUG_CLEAR_DATA constant
 *          to disable background debug mode after authentication completes.
 *          Error checks both erase and write operations.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully cleared in FICD register.
 *         - STATUS_ERROR_TIMEOUT: NVM erase or write timed out.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase operation failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: FICD write operation failed.
 */
Status_E IRT_ClearBKBUG(void)
{
    Status_E eraseStatus = NVM_PageErase(UCA_BASE_ADDRESS);
    RETURN_IF_ERROR(eraseStatus);

    Status_E writeStatus = NVM_WordWrite(FICD_ADDRESS, BKBUG_CLEAR_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
    if (IS_ERROR(writeStatus))
    {
        return STATUS_ERROR_BKBUG_CLEAR_FAILED;
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Prints system status and program memory registers to console for debugging.
 * @details Outputs build timestamp (__DATE__, __TIME__), program memory start address
 *          (PR0ST), program memory end address (PR0END), and IRTCTRL register value.
 *          Called at start of IRT_Main to log initialization state for troubleshooting.
 *
 * @return void No return value. Status output sent to printf (typically UART).
 */
/**
 * @brief Set DONE bit from IRT region (test helper)
 * @details Must execute in IRT region. Sets DONE bit and returns to caller.
 *          Placed at end of IRT region to avoid conflicts.
 */
void __attribute__((space(prog), address(0x80E000))) IRT_Set_DONE(void)
{
    IRTCTRLbits.DONE = 1;
    asm("nop"); asm("nop"); asm("nop"); asm("nop");
}

void IRT_PrintStatusRegistersValues(void)
{
    (void)printf("\n\n\n\r\n ");
    (void)printf("\r\n\n\n\n Starting Security program :: %s - %s \r\n", __DATE__, __TIME__);
    (void)printf("\r\n PR0ST   = 0x%X", (unsigned int) PR0ST);
    (void)printf("\r\n PR0END  = 0x%X", (unsigned int) PR0END);
    (void)printf("\r\n IRTCTRL = 0x%X", (unsigned int) IRTCTRL);
}
