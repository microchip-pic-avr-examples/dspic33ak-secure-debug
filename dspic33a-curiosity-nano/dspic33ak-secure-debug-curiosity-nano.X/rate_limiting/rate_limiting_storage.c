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
 * @file rate_limiting_storage.c
 * @brief Flash persistence implementation with power-loss protection and fail-closed security.
 * @details Implements ping-pong buffering, CRC32 integrity checking, and fail-closed behavior.
 */

// Section: Included Files
#include "rate_limiting_storage.h"
#include "common/utils/nvm/nvm.h"
#include <string.h>
/* cppcheck-suppress premium-misra-c-2025-21.6 */
/* coverity[misra_c_2012_rule_21_6_violation] */
/* PRQA S 5124 ++ */ /* MISRA Rule 21.6 deviation - stdio required for debug logging */
#include <stdio.h>  /* Deviation: Debug/development logging only */
/* PRQA S 5124 -- */
#include "common/utils/debug_log.h"
#include "common/utils/common_strings.h"

// Section: Static Variables

/**
 * @brief Persistent rate limit state embedded in flash at compile time (Slot A).
 * @details Initial values: all 0xFF (erased flash). Magic word absent = first boot.
 */
const RATE_LIMIT_FLASH_STORAGE __attribute__((space(prog), address(RATE_LIMIT_FLASH_ADDRESS)))
    rateLimitFlashDataSlotA = {
    .magic = 0xFFFFFFFFU,
    .version = 0xFFFFFFFFU,
    .sequenceNumber = 0xFFFFFFFFU,
    .failedAttempts = 0xFFFFFFFFU,
    .lastAttemptTime = 0xFFFFFFFFU,
    .locked = 0xFFFFFFFFU,
    .crc32 = 0xFFFFFFFFU,
};

/**
 * @brief Persistent rate limit state embedded in flash at compile time (Slot B).
 * @details Second slot for ping-pong buffering. Initial values: erased flash.
 */
const RATE_LIMIT_FLASH_STORAGE __attribute__((space(prog), address(RATE_LIMIT_FLASH_ADDRESS_SLOT_B)))
    rateLimitFlashDataSlotB = {
    .magic = 0xFFFFFFFFU,
    .version = 0xFFFFFFFFU,
    .sequenceNumber = 0xFFFFFFFFU,
    .failedAttempts = 0xFFFFFFFFU,
    .lastAttemptTime = 0xFFFFFFFFU,
    .locked = 0xFFFFFFFFU,
    .crc32 = 0xFFFFFFFFU,
};

// Section: Static Functions

/**
 * @brief Calculates CRC32 checksum using standard polynomial 0x04C11DB7.
 * @details Software implementation of CRC32 (Ethernet/ZIP standard).
 *          Used for flash data integrity verification.
 *
 * @param[in] data Pointer to data buffer.
 * @param[in] length Number of bytes to checksum.
 *
 * @return uint32_t CRC32 checksum value.
 */
static uint32_t CalculateCRC32(const uint8_t *data, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFFU;
    const uint32_t polynomial = 0xEDB88320U; /* Reversed polynomial for CRC32 */

    if (data == NULL) {
        return 0U;
    }

    for (uint32_t i = 0; i < length; i++) {
        crc ^= (uint32_t)data[i];
        for (uint8_t bit = 0; bit < 8U; bit++) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1) ^ polynomial;
            } else {
                crc = crc >> 1;
            }
        }
    }

    return ~crc; /* Final XOR */
}

/**
 * @brief Validates a rate limit flash slot (magic, version, CRC32).
 * @details Checks magic word, version compatibility, and CRC32 integrity.
 *
 * @param[in] slot Pointer to flash slot structure.
 *
 * @return bool true if slot is valid, false otherwise.
 */
static bool ValidateSlot(const RATE_LIMIT_FLASH_STORAGE *slot)
{
    /* Check magic word */
    if (slot->magic != RATE_LIMIT_MAGIC) {
        return false;
    }

    /* Check version compatibility */
    if (slot->version != RATE_LIMIT_VERSION) {
        LOG_WARN(FMT_VER_MISMATCH,
               (unsigned long)RATE_LIMIT_VERSION, (unsigned long)slot->version);
        return false;
    }

    /* Calculate CRC32 over all fields except crc32 itself */
    const uint8_t *dataPtr = (const uint8_t *)slot;
    uintptr_t crcOffset = (uintptr_t)&slot->crc32;
    uintptr_t slotStart = (uintptr_t)slot;
    uintptr_t difference = crcOffset - slotStart;
    uint32_t dataLength = (uint32_t)difference;
    uint32_t calculatedCRC = CalculateCRC32(dataPtr, dataLength);

    if (calculatedCRC != slot->crc32) {
        LOG_WARN(FMT_CRC_MISMATCH,
               (unsigned long)slot->crc32, (unsigned long)calculatedCRC);
        return false;
    }

    return true;
}

/**
 * @brief Reads a rate limit slot from flash into temporary structure.
 * @details Safely reads from flash address, handling potential alignment issues.
 *
 * @param[in] flashAddress Flash address of slot.
 * @param[out] slot Pointer to structure to populate.
 */
static void ReadSlotFromFlash(uint32_t flashAddress, RATE_LIMIT_FLASH_STORAGE *slot)
{
    /* cppcheck-suppress premium-misra-c-2025-11.4
     *
     * (Rule 11.4) A conversion shall not be performed between a pointer to
     * object and an arithmetic type.
     *
     * Reasoning: The rate limit slots live at fixed flash addresses
     * (RATE_LIMIT_FLASH_ADDRESS / RATE_LIMIT_FLASH_ADDRESS_SLOT_B) passed in as
     * uint32_t values. The slot must be read word by word from that memory-mapped
     * flash address, so the address has to be converted to a pointer.
     */
    const uint32_t *flashPtr = (const uint32_t *)flashAddress;

    /* Read structure word by word from flash - all fields are uint32_t */
    slot->magic = flashPtr[0];
    slot->version = flashPtr[1];
    slot->sequenceNumber = flashPtr[2];
    slot->failedAttempts = flashPtr[3];
    slot->lastAttemptTime = flashPtr[4];
    slot->locked = flashPtr[5];
    slot->crc32 = flashPtr[6];
}

// Section: Interface Functions

/**
 * @brief Loads authentication state from flash with power-loss protection and fail-closed security.
 * @details Implements three-tier security approach:
 *          1. First boot (no magic): Initialize fresh (unlocked, zero attempts)
 *          2. Valid data: Load from slot with highest sequence number
 *          3. Corruption after provisioning: FAIL CLOSED (locked, max attempts)
 */
Status_E RateLimit_LoadStateFromFlash(AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    /* Read both slots from flash */
    RATE_LIMIT_FLASH_STORAGE slotA;
    RATE_LIMIT_FLASH_STORAGE slotB;

    ReadSlotFromFlash(RATE_LIMIT_FLASH_ADDRESS, &slotA);
    ReadSlotFromFlash(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &slotB);

    /* Validate both slots */
    bool slotAValid = ValidateSlot(&slotA);
    bool slotBValid = ValidateSlot(&slotB);

    LOG_DEBUG("Slots: A=%s B=%s", slotAValid ? "VALID" : "FAIL", slotBValid ? "VALID" : "FAIL");

    /* Case 1: Both slots invalid - check if first boot */
    if (!slotAValid && !slotBValid) {
        /* Check if both slots are erased (all 0xFF = first boot) */
        bool slotAErased = (slotA.magic == 0xFFFFFFFFU);
        bool slotBErased = (slotB.magic == 0xFFFFFFFFU);

        if (slotAErased && slotBErased) {
            /* FIRST BOOT - Initialize fresh (unlocked, no attempts) */
            LOG_RATE_INFO("First boot - init fresh");
            (void)memset(state, 0, sizeof(AUTHENTICATION_STATE));
            return STATUS_SUCCESS;
        } else {
            /* CORRUPTION AFTER PROVISIONING - FAIL CLOSED */
            LOG_ERROR("Flash corrupt - FAIL CLOSED");
            state->failedAttempts = MAX_AUTH_ATTEMPTS;
            state->locked = LOCKED_STATE;
            state->lastAttemptTime = 0;
            return STATUS_SUCCESS;
        }
    }

    /* Case 2: Only one slot valid - use it */
    const RATE_LIMIT_FLASH_STORAGE *selectedSlot;

    if (slotAValid && !slotBValid) {
        selectedSlot = &slotA;
        LOG_DEBUG("Using slot A (seq=%lu)", (unsigned long)slotA.sequenceNumber);
    } else if (!slotAValid && slotBValid) {
        selectedSlot = &slotB;
        LOG_DEBUG("Using slot B (seq=%lu)", (unsigned long)slotB.sequenceNumber);
    } else {
        /* Case 3: Both slots valid - use highest sequence number */
        if (slotA.sequenceNumber >= slotB.sequenceNumber) {
            selectedSlot = &slotA;
            LOG_DEBUG("Using slot A (newer)");
        } else {
            selectedSlot = &slotB;
            LOG_DEBUG("Using slot B (newer)");
        }
    }

    /* Load state from selected slot */
    /* Flash stores these fields as uint32_t; narrow them to the uint8_t state fields.
     * Out-of-range values fail closed instead of silently wrapping. */
    state->failedAttempts = (selectedSlot->failedAttempts > MAX_AUTH_ATTEMPTS) ?
                            (uint8_t)MAX_AUTH_ATTEMPTS : (uint8_t)selectedSlot->failedAttempts;
    state->lastAttemptTime = selectedSlot->lastAttemptTime;
    state->locked = (selectedSlot->locked != 0U) ? LOCKED_STATE : UNLOCKED_STATE;

    LOG_RATE_INFO("Loaded: " FMT_ATTEMPTS, state->failedAttempts, state->locked);

    return STATUS_SUCCESS;
}

/**
 * @brief Saves authentication state to flash using ping-pong buffering.
 * @details Writes to slot with OLDER sequence number, incrementing sequence.
 *          Power loss during write leaves one valid slot intact.
 */
Status_E RateLimit_SaveStateToFlash(const AUTHENTICATION_STATE *state)
{
    if (state == NULL) {
        return STATUS_ERROR_NULL_POINTER;
    }

    LOG_RATE_INFO("Saving state (ping-pong)");

    /* Read both slots to determine which to write */
    RATE_LIMIT_FLASH_STORAGE slotA;
    RATE_LIMIT_FLASH_STORAGE slotB;

    ReadSlotFromFlash(RATE_LIMIT_FLASH_ADDRESS, &slotA);
    ReadSlotFromFlash(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &slotB);

    bool slotAValid = ValidateSlot(&slotA);
    bool slotBValid = ValidateSlot(&slotB);

    /* Determine target slot and new sequence number */
    uint32_t targetAddress;
    uint32_t newSequence;

    if (!slotAValid && !slotBValid) {
        /* First write - use slot A with sequence 1 */
        targetAddress = RATE_LIMIT_FLASH_ADDRESS;
        newSequence = 1;
        LOG_DEBUG(MSG_TARGET_SLOT, 'A', 1UL);
    } else if (slotAValid && !slotBValid) {
        /* Slot A valid - write to slot B with incremented sequence */
        targetAddress = RATE_LIMIT_FLASH_ADDRESS_SLOT_B;
        newSequence = slotA.sequenceNumber + 1U;
        LOG_DEBUG(MSG_TARGET_SLOT, 'B', (unsigned long)newSequence);
    } else if (!slotAValid && slotBValid) {
        /* Slot B valid - write to slot A with incremented sequence */
        targetAddress = RATE_LIMIT_FLASH_ADDRESS;
        newSequence = slotB.sequenceNumber + 1U;
        LOG_DEBUG(MSG_TARGET_SLOT, 'A', (unsigned long)newSequence);
    } else {
        /* Both valid - write to slot with OLDER sequence */
        if (slotA.sequenceNumber <= slotB.sequenceNumber) {
            targetAddress = RATE_LIMIT_FLASH_ADDRESS;
            newSequence = slotB.sequenceNumber + 1U;
            LOG_DEBUG(MSG_TARGET_SLOT " (older)", 'A', (unsigned long)newSequence);
        } else {
            targetAddress = RATE_LIMIT_FLASH_ADDRESS_SLOT_B;
            newSequence = slotA.sequenceNumber + 1U;
            LOG_DEBUG(MSG_TARGET_SLOT " (older)", 'B', (unsigned long)newSequence);
        }
    }

    /* Build new slot structure */
    RATE_LIMIT_FLASH_STORAGE newSlot;
    newSlot.magic = RATE_LIMIT_MAGIC;
    newSlot.version = RATE_LIMIT_VERSION;
    newSlot.sequenceNumber = newSequence;
    newSlot.failedAttempts = state->failedAttempts;
    newSlot.lastAttemptTime = state->lastAttemptTime;
    newSlot.locked = state->locked;

    /* Calculate CRC32 */
    const uint8_t *dataPtr = (const uint8_t *)&newSlot;
    uintptr_t crcOffset = (uintptr_t)&newSlot.crc32;
    uintptr_t slotStart = (uintptr_t)&newSlot;
    uintptr_t difference = crcOffset - slotStart;
    uint32_t dataLength = (uint32_t)difference;
    newSlot.crc32 = CalculateCRC32(dataPtr, dataLength);

    LOG_DEBUG("Slot: " FMT_SEQ_CRC,
           (unsigned long)newSlot.sequenceNumber, (unsigned long)newSlot.crc32);

    /* Erase target page */
    Status_E eraseStatus = NVM_PageErase(targetAddress);
    if (IS_ERROR(eraseStatus) != false) {
        LOG_RATE_ERROR(ERR_ERASE_FAIL);
        return eraseStatus;
    }
    LOG_DEBUG("Flash erased");

    /* Pack structure into words for NVM write (128-bit write = 4 words) */
    /* Write call 1: magic, version, sequenceNumber, failedAttempts (packed) */
    uint32_t word0 = newSlot.magic;
    uint32_t word1 = newSlot.version;
    uint32_t word2 = newSlot.sequenceNumber;
    uint32_t word3 = (uint32_t)newSlot.failedAttempts;

    Status_E writeStatus1 = NVM_WordWrite(targetAddress, word0, word1, word2, word3);
    if (IS_ERROR(writeStatus1) != false) {
        LOG_RATE_ERROR("Flash write failed (word0-3)");
        return writeStatus1;
    }
    LOG_DEBUG("Flash write OK (word0-3)");

    /* Write call 2: lastAttemptTime, locked (packed), crc32, padding */
    uint32_t word4 = newSlot.lastAttemptTime;
    uint32_t word5 = (uint32_t)newSlot.locked;
    uint32_t word6 = newSlot.crc32;
    uint32_t word7 = 0xFFFFFFFFU; /* Padding */

    Status_E writeStatus2 = NVM_WordWrite(targetAddress + 16U, word4, word5, word6, word7);
    if (IS_ERROR(writeStatus2) != false) {
        LOG_RATE_ERROR("Flash write failed (word4-7)");
        return writeStatus2;
    }
    LOG_DEBUG("Flash write OK (word4-7)");

    LOG_RATE_INFO(MSG_SAVED);
    return STATUS_SUCCESS;
}
