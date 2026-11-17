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
 * @file irt.c
 * @brief Interactive mode (IRT) implementation.
 * @details Implements IRT authentication, debug mode access control, and BKBUG management.
 */

// Section: Included Files
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include <string.h>
#include "common/utils/debug_log.h"
#include "common/utils/common_strings.h"
#include "irt.h"
#include "common/utils/error_codes/error_codes.h"
#include "common/utils/common.h"
#include "../rate_limiting/rate_limiting.h"
#include "../rate_limiting/rate_limiting_storage.h"
#include "../timer_manager/timer_manager.h"
#include "../mcc_generated_files/system/pins.h"
#include "../random_number_generator/app_trng.h"
#include "common/utils/read_public_key/read_public_key.h"
#include "crypto/common_crypto/crypto_hash.h"
#include "crypto/common_crypto/crypto_common.h"
#include "crypto/common_crypto/crypto_digsign.h"
#include "../digital_signature_verification/verify_digital_signature.h"
#include "common/utils/nvm/nvm.h"
#include "../mcc_generated_files/spi_client/spi1.h"
#include "../mcc_generated_files/system/system.h"

// Section: Macro Definitions

/** @brief SPI operation timeout in seconds (prevents infinite blocking) */
#define SPI_TIMEOUT_SECONDS 10U

// Section: Interface Functions

/**
 * @brief Secure debug authentication application executing in IRT protected region.
 * @details Implements complete challenge-response authentication using ECDSA P-384 digital signatures
 *          with rate limiting and brute-force protection. Called by main() at device reset before
 *          transferring control to the application firmware. Returns to main() which then sets DONE bit
 *          to lock IRT partition and jumps to the application's reset vector (the first word of
 *          the application's interrupt table, which holds the address of its __reset).
 *
 *          Complete Authentication Flow:
 *          1. Initialize system peripherals (UART, SPI, TRNG, TMR1)
 *          2. Print IRT status registers (IRTCTRL, FICD BKBUG status)
 *          3. Check IACT mode - if not set, skip authentication and return immediately
 *          4. Initialize timer manager for rate limiting and SPI timeout tracking
 *          5. Load authentication state from flash (failed attempts, lockout timestamp)
 *          6. If device locked from previous reset, resume timeout tracking
 *          7. Enter authentication loop waiting for debugger requests:
 *             a. Check rate limiting (max 3 failed attempts allowed)
 *             b. If locked, wait and report seconds until unlock
 *             c. Wait for SPI data with 10-second timeout
 *             d. Generate 260-byte random challenge (256-byte TRNG + 4-byte device ID)
 *             e. Transmit 260-byte challenge to debugger via SPI
 *             f. Compute SHA-384 hash of challenge locally (hash is not transmitted)
 *             g. Receive ECDSA P-384 signature from debugger
 *             h. Verify signature using public key from keystore
 *             i. On verification failure: increment failure counter, save to flash, continue
 *             j. On verification success: clear BKBUG, set DBG/EAA bits, break loop
 *          8. Return STATUS_SUCCESS to main()
 *
 * @return Status_E Authentication result:
 *         - STATUS_SUCCESS: Authentication successful or IACT not set (no auth needed).
 *         - STATUS_ERROR_TIMEOUT: SPI timeout waiting for debugger data.
 *         - STATUS_ERROR_RNG_FAILED: Random number generation failed.
 *         - STATUS_ERROR_HASH_INIT_FAILED: SHA-384 initialization failed.
 *         - STATUS_ERROR_HASH_UPDATE_FAILED: SHA-384 update failed.
 *         - STATUS_ERROR_HASH_FINAL_FAILED: SHA-384 finalization failed.
 *         - STATUS_ERROR_SIGNATURE_VERIFY_FAILED: ECDSA signature verification failed
 *           (the failed attempt is counted and saved to flash first).
 *         - STATUS_ERROR_KEYSTORE_ACCESS_FAILED: Public key read failed.
 *         - STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED: The failed attempt reached the maximum and the device is now locked.
 *         - STATUS_ERROR_NVM_ERASE_FAILED, STATUS_ERROR_NVM_WRITE_FAILED, STATUS_ERROR_NVM_VERIFY_FAILED:
 *           Saving the rate limit state, or clearing BKBUG, failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: Debug bit clear operation failed.
 *         - Other codes propagated from the timer manager and rate limiting modules.
 *
 * @note A locked device does not return: it waits in the loop until the lockout expires.
 *
 * @note Executes in the IRT protected region (0x800000 - 0x80FFFF).
 * @note After return, main() sets DONE bit to lock IRT partition (PLCK=1) until the next reset.
 * @note After DONE bit set, main() calls through the application's reset vector at
 *       APPLICATION_RESET_VECTOR_ADDRESS, so the application's C runtime runs before its main().
 * @note Rate limiting: 3 failed attempts → 20-second lockout, state persists in flash across resets.
 * @note SPI timeout: 10 seconds per authentication attempt before returning to wait state.
 * @note Lockout state automatically resumes across power cycles if timeout not expired.
 *
 * @see main()
 * @see IRT_ClearBKBUG()
 * @see IRT_SetBKBUG()
 */
Status_E IRT_Secure_Debug_App(void)
{
    SYSTEM_Initialize();
    IRT_PrintStatusRegistersValues();
    uint32_t *ficdPtr = (uint32_t *) FICD_ADDRESS;
    uint8_t bkbugStatus = (uint8_t)(0x1U & ((unsigned int) (*ficdPtr >> 7U)));
    LOG_IRT_INFO("BKBUG=%s", bkbugStatus ? "SET" : "CLR");

    if (IRTCTRLbits.IACT != 0U)
    {
        /* PRQA S 3684 ++ */ /* MISRA Rule 18.8 deviation - array size is a constant macro */
        /* cppcheck-suppress premium-misra-c-2025-18.8 */
        uint8_t randomNumberGenerated[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES] = {0};
        /* cppcheck-suppress premium-misra-c-2025-18.8 */
        uint8_t sha384HashData[SHA384_HASH_SIZE_IN_BYTES] = {0};
        /* PRQA S 3684 -- */

        LOG_IRT_INFO("In IACT (Secure Debug Service Mode Entry) mode...");
        /* Initialize timer manager for rate limiting */
        Status_E timerInitStatus = TimerManager_Initialize();
        if (IS_ERROR(timerInitStatus) != false)
        {
            LOG_IRT_ERROR("Timer " ERR_INIT_FAILED, timerInitStatus);
            return timerInitStatus;
        }

        AUTHENTICATION_STATE authState = {0};
        /* Load the rate Limiter state from the flash*/
        Status_E loadStatus = RateLimit_LoadStateFromFlash(&authState);
        if (IS_ERROR(loadStatus) != false)
        {
            LOG_IRT_ERROR("Rate limit " ERR_LOAD_FAILED, loadStatus);
            return loadStatus;
        }

        /* If device is locked from previous session, restart timer for timeout counting */
        if (authState.locked == LOCKED_STATE)
        {
            LOG_IRT_INFO("Device locked - resuming timeout");
            /* Restore timeout counter from lastAttemptTime field in flash */
            Auth_SetTimeoutElapsed(authState.lastAttemptTime);
            (void) TimerManager_Start(TIMER_TMR1);
        }

        while (1) 
        {
            /* Check rate limiting before attempting authentication */
            uint8_t wasLocked = authState.locked; /* Track if device was locked */
            Status_E limitCheckStatus = Auth_CheckRateLimit(&authState);

            /* If timeout expired and device just unlocked, save the reset state to flash */
            if (wasLocked == LOCKED_STATE && authState.locked == UNLOCKED_STATE && IS_ERROR(limitCheckStatus) == false)
            {
                LOG_IRT_INFO("Saving unlock state");
                Status_E unlockSaveStatus = RateLimit_SaveStateToFlash(&authState);
                if (IS_ERROR(unlockSaveStatus) != false) {
                    LOG_IRT_ERROR("Unlock state " ERR_SAVE_FAILED, unlockSaveStatus);
                    return unlockSaveStatus;
                }
            }

            if (IS_ERROR(limitCheckStatus) != false)
            {
                (void) TimerManager_Stop(TIMER_SPI_TIMEOUT);
                (void) TimerManager_Start(TIMER_DELAY);
                LOG_IRT_ERROR("Auth locked for " FMT_ULONG " sec", Auth_GetSecondsUntilUnlock(&authState));
                while (TimerManager_GetElapsedSecondsByType(TIMER_DELAY) < 1U)
                {
                    /* Continuously drain SPI buffer during lockout to discard stale data */
                    while (SPI1STATbits.SPIRBE == 0U)
                    {
                        (void) SPI1BUF;  /* Discard data received during lockout period */
                    }
                }
                (void) TimerManager_Stop(TIMER_DELAY);
                /* Continue looping - timeout may expire and unlock the device */
                continue;
            }

            /* Start SPI timeout timer and wait for SPI data */
            (void) TimerManager_Start(TIMER_SPI_TIMEOUT);

            while (SPI1STATbits.SPIRBE != 0U)
            {
                if (TimerManager_HasTimedOut(TIMER_SPI_TIMEOUT, SPI_TIMEOUT_SECONDS)) {
                    LOG_SPI_TIMEOUT(SPI_TIMEOUT_SECONDS);
                    (void) TimerManager_Stop(TIMER_SPI_TIMEOUT);
                    return STATUS_ERROR_TIMEOUT; /* Skip this iteration and wait for next SPI request */
                }
            }

            /* SPI data received, stop timeout timer */
            (void) TimerManager_Stop(TIMER_SPI_TIMEOUT);
            uint32_t spiRead = SPI1BUF;
            if (spiRead != 0U)
            {
                Status_E randomStatus = IRT_SendRandomNumber(randomNumberGenerated);
                if (IS_ERROR(randomStatus) != false)
                {
                    LOG_IRT_ERROR("RNG failed: " FMT_HEX8, randomStatus);
                    return randomStatus;
                }

                Status_E hashStatus = IRT_GenerateHash(randomNumberGenerated, sha384HashData, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);
                if (IS_ERROR(hashStatus) != false)
                {
                    LOG_IRT_ERROR("Hash failed: " FMT_HEX8, hashStatus);
                    return hashStatus;
                }

                Status_E verifyStatus = IRT_ReadSignatureDataAndVerify(sha384HashData);
                if (IS_ERROR(verifyStatus) != false)
                {
                    LOG_AUTH_ERROR("Sig verify failed: " FMT_HEX8, verifyStatus);

                    /* Record failed attempt for rate limiting */
                    Status_E failureRecord = Auth_RecordFailure(&authState);

                    /* Save timeoutElapsed to authState before persisting to flash */
                    if (authState.locked == LOCKED_STATE)
                    {
                        authState.lastAttemptTime = Auth_GetTimeoutElapsed();
                    }

                    /* Save updated state to flash for persistence across resets */
                    Status_E saveStatus = RateLimit_SaveStateToFlash(&authState);
                    if (IS_ERROR(saveStatus) != false)
                    {
                        LOG_IRT_ERROR("Fail state " ERR_SAVE_FAILED, saveStatus);
                        return saveStatus;
                    }

                    /* Check if rate limiting error occurred */
                    if (IS_ERROR(failureRecord) != false)
                    {
                        LOG_ERROR("Rate limit: %s", Status_GetErrorMessage(failureRecord));
                        return failureRecord;
                    }

                    /* Return after failed authentication attempt */
                    return verifyStatus;
                }

                /* Record successful authentication - resets rate limiting counter */
                Status_E successRecord = Auth_RecordSuccess(&authState);
                if (IS_ERROR(successRecord) != false)
                {
                    LOG_IRT_ERROR("Success record failed: " FMT_HEX8, successRecord);
                    return successRecord;
                }

                /* Save reset state to flash */
                Status_E successSaveStatus = RateLimit_SaveStateToFlash(&authState);
                if (IS_ERROR(successSaveStatus) != false)
                {
                    LOG_IRT_ERROR("Success state " ERR_SAVE_FAILED, successSaveStatus);
                    return successSaveStatus;
                }

                LOG_AUTH_SUCCESS();

                /* Clear sensitive data from RAM before granting debug access */
                (void) memset(randomNumberGenerated, 0, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);
                (void) memset(sha384HashData, 0, SHA384_HASH_SIZE_IN_BYTES);
                /* Allowing the external access to the device and debug access */
                IRTCTRLbits.DBG = 1;
                IRTCTRLbits.EAA = 1;

                Status_E clearStatus = IRT_ClearBKBUG();
                if (IS_ERROR(clearStatus) != false)
                {
                    LOG_IRT_ERROR("BKBUG clear failed: " FMT_HEX8, clearStatus);
                    return clearStatus;
                }

                LOG_IRT_INFO("Debug mode ready");
                return STATUS_SUCCESS;
            }
        }
    }
    
    return STATUS_SUCCESS;
}

/**
 * @brief Sets Background Debug Enable (BKBUG) bit in FICD register.
 * @details Erases UCA page to clear register, writes BKBUG_SET_DATA constant
 *          to enable background debug mode. Error checks both erase and write.
 *
 * @return Status_E operation result:
 *         - STATUS_SUCCESS: BKBUG bit successfully set in FICD register.
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase operation failed.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Page erase readback verification failed.
 *         - STATUS_ERROR_BKBUG_SET_FAILED: FICD write operation (or its verification) failed.
 */
Status_E IRT_SetBKBUG(void)
{
    Status_E eraseStatus = NVM_PageErase(UCA_BASE_ADDRESS);
    RETURN_IF_ERROR(eraseStatus);

    Status_E writeStatus = NVM_WordWrite(FICD_ADDRESS, BKBUG_SET_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
    if (IS_ERROR(writeStatus) != false)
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
 *         - STATUS_ERROR_NVM_ERASE_FAILED: Page erase operation failed.
 *         - STATUS_ERROR_NVM_VERIFY_FAILED: Page erase readback verification failed.
 *         - STATUS_ERROR_BKBUG_CLEAR_FAILED: FICD write operation (or its verification) failed.
 */
Status_E IRT_ClearBKBUG(void)
{
    Status_E eraseStatus = NVM_PageErase(UCA_BASE_ADDRESS);
    RETURN_IF_ERROR(eraseStatus);

    Status_E writeStatus = NVM_WordWrite(FICD_ADDRESS, BKBUG_CLEAR_DATA, DEFAULT_DATA, DEFAULT_DATA, DEFAULT_DATA);
    if (IS_ERROR(writeStatus) != false)
    {
        return STATUS_ERROR_BKBUG_CLEAR_FAILED;
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Prints system status and program memory registers to console for debugging.
 * @details Outputs build timestamp (__DATE__, __TIME__), program memory start address
 *          (PR0ST), program memory end address (PR0END), and IRTCTRL register value.
 *          Called at start of IRT_Secure_Debug_App to log initialization state for troubleshooting.
 *
 * @return void No return value. Status output sent to printf (typically UART).
 */
void IRT_PrintStatusRegistersValues(void)
{
    (void)printf("\r\n\n=== IRT Secure Debug ===");
    (void)printf("\r\nBuild: %s %s", __DATE__, __TIME__);
    LOG_DEBUG("PR0ST=" FMT_HEX32 " PR0END=" FMT_HEX32,
        (unsigned int) PR0ST, (unsigned int) PR0END);
    LOG_INFO("IRTCTRL=" FMT_HEX32, (unsigned int) IRTCTRL);
}
