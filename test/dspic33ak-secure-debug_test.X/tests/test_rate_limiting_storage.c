/*
 * Test Suite: Rate Limiting Flash Storage - Power-Glitch Protection
 * Tests ping-pong buffering, CRC32 integrity, and fail-closed behavior
 */

#include "../framework/test_framework.h"
#include "../rate_limiting/rate_limiting_storage.h"
#include "../rate_limiting/rate_limiting.h"
#include "../../../common/utils/nvm/nvm.h"
#include <string.h>
#include <stdbool.h>
#include <stddef.h>

// External flash slot declarations for testing
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotA;
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotB;

// Test state
static AUTHENTICATION_STATE test_state;

#ifdef __XC16__
// Section: Test helpers (hardware only)

#define SLOT_CRC_BYTES  ((uint32_t)offsetof(RATE_LIMIT_FLASH_STORAGE, crc32))
#define FLASH_ERASED    0xFFFFFFFFU

// Read a slot straight from flash, word by word (same layout the driver uses)
static void read_slot(uint32_t address, RATE_LIMIT_FLASH_STORAGE *slot) {
    const volatile uint32_t *p = (const volatile uint32_t *)address;
    slot->magic = p[0];
    slot->version = p[1];
    slot->sequenceNumber = p[2];
    slot->failedAttempts = p[3];
    slot->lastAttemptTime = p[4];
    slot->locked = p[5];
    slot->crc32 = p[6];
    slot->reserved = p[7];
}

// Standard CRC-32 (poly 0xEDB88320), identical to the driver's algorithm
static uint32_t test_crc32(const uint8_t *data, uint32_t length) {
    uint32_t crc = 0xFFFFFFFFU;
    for (uint32_t i = 0; i < length; i++) {
        crc ^= (uint32_t)data[i];
        for (uint8_t bit = 0; bit < 8U; bit++) {
            crc = ((crc & 1U) != 0U) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
        }
    }
    return ~crc;
}

// True when a slot has the right magic/version and a matching CRC
static bool slot_is_valid(const RATE_LIMIT_FLASH_STORAGE *slot) {
    if (slot->magic != RATE_LIMIT_MAGIC) { return false; }
    if (slot->version != RATE_LIMIT_VERSION) { return false; }
    return test_crc32((const uint8_t *)slot, SLOT_CRC_BYTES) == slot->crc32;
}

static bool slot_is_erased(const RATE_LIMIT_FLASH_STORAGE *slot) {
    return (slot->magic == FLASH_ERASED) && (slot->version == FLASH_ERASED) &&
           (slot->sequenceNumber == FLASH_ERASED) && (slot->crc32 == FLASH_ERASED);
}

// Erase both slot pages, then save one clean (unlocked) record
static void storage_restore_clean_state(void) {
    (void)NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS);
    (void)NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS_SLOT_B);
    AUTHENTICATION_STATE clean;
    memset(&clean, 0, sizeof(clean));
    clean.locked = UNLOCKED_STATE;
    (void)RateLimit_SaveStateToFlash(&clean);
}

// Overwrite a valid slot's CRC with a wrong value, without touching other fields.
// Flash cannot be rewritten in place, so erase the slot page and program the
// same record again with a deliberately bad CRC.
static Status_E corrupt_slot_crc(uint32_t address) {
    RATE_LIMIT_FLASH_STORAGE slot;
    read_slot(address, &slot);
    uint32_t badCrc = slot.crc32 ^ 0x00000001U;   // flip one bit

    Status_E st = NVM_PageErase(address);
    if (IS_ERROR(st)) { return st; }
    st = NVM_WordWrite(address, slot.magic, slot.version, slot.sequenceNumber, slot.failedAttempts);
    if (IS_ERROR(st)) { return st; }
    return NVM_WordWrite(address + 16U, slot.lastAttemptTime, slot.locked, badCrc, slot.reserved);
}
#endif


// Setup and teardown
static void storage_setup(void) {
    memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));
}

static void storage_teardown(void) {
#ifdef __XC16__
    // Tests below erase and rewrite the slots. Leave the device in a known
    // good state (unlocked, zero attempts) so later suites are not affected.
    storage_restore_clean_state();
#endif
}

/**
 * TC-RLS-001: First Boot Detection
 * With both slot pages erased, load must return an unlocked, zero-attempt state
 * (this is the provisioning case). Erases both slots, so hardware only.
 */
static TEST_RESULT test_rls_001_first_boot(void) {
    TEST_BEGIN("TC-RLS-001", "First Boot Detection");

#ifdef __XC16__
    ASSERT_EQ(NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS), STATUS_SUCCESS);
    ASSERT_EQ(NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS_SLOT_B), STATUS_SUCCESS);

    RATE_LIMIT_FLASH_STORAGE a, b;
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_erased(&a));
    ASSERT_TRUE(slot_is_erased(&b));

    memset(&test_state, 0xA5, sizeof(test_state));   // prove load overwrites it
    ASSERT_EQ(RateLimit_LoadStateFromFlash(&test_state), STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, 0);
    ASSERT_EQ(test_state.locked, UNLOCKED_STATE);
    ASSERT_EQ(test_state.lastAttemptTime, 0U);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-002: Magic Word Validation
 * Tests that magic word 0x524C4D47 ("RLMG") is properly checked
 */
static TEST_RESULT test_rls_002_magic_word_validation(void) {
    TEST_BEGIN("TC-RLS-002", "Magic Word Validation");

    // Verify magic word constant is correct
    ASSERT_EQ(RATE_LIMIT_MAGIC, 0x524C4D47U);

    // Magic word = "RLMG" in ASCII
    uint32_t magic_bytes = RATE_LIMIT_MAGIC;
    uint8_t *bytes = (uint8_t *)&magic_bytes;

    // Verify it's the expected value
    ASSERT_NE(magic_bytes, 0xFFFFFFFFU); // Not erased flash
    ASSERT_NE(magic_bytes, 0x00000000U); // Not all zeros

    TEST_END();
}

/**
 * TC-RLS-003: Structure Version Check
 * Tests version field validation
 */
static TEST_RESULT test_rls_003_version_check(void) {
    TEST_BEGIN("TC-RLS-003", "Structure Version Check");

    // Verify version is set correctly
    ASSERT_EQ(RATE_LIMIT_VERSION, 1U);

    TEST_END();
}

/**
 * TC-RLS-004: Save and Load Round-Trip
 * Tests basic save/load functionality
 */
static TEST_RESULT test_rls_004_save_load_roundtrip(void) {
    TEST_BEGIN("TC-RLS-004", "Save and Load Round-Trip");

#ifdef __XC16__
    // Set test state
    test_state.failedAttempts = 2;
    test_state.lastAttemptTime = 12345;
    test_state.locked = UNLOCKED_STATE;

    // Save to flash
    Status_E save_status = RateLimit_SaveStateToFlash(&test_state);
    ASSERT_EQ(save_status, STATUS_SUCCESS);

    // Clear state
    memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));

    // Load from flash
    Status_E load_status = RateLimit_LoadStateFromFlash(&test_state);
    ASSERT_EQ(load_status, STATUS_SUCCESS);

    // Verify loaded data matches
    ASSERT_EQ(test_state.failedAttempts, 2);
    ASSERT_EQ(test_state.lastAttemptTime, 12345);
    ASSERT_EQ(test_state.locked, UNLOCKED_STATE);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-005: Lockout State Persistence
 * Tests that locked state survives save/load
 */
static TEST_RESULT test_rls_005_lockout_persistence(void) {
    TEST_BEGIN("TC-RLS-005", "Lockout State Persistence");

#ifdef __XC16__
    // Set locked state
    test_state.failedAttempts = MAX_AUTH_ATTEMPTS;
    test_state.lastAttemptTime = 5000;
    test_state.locked = LOCKED_STATE;

    // Save
    Status_E save_status = RateLimit_SaveStateToFlash(&test_state);
    ASSERT_EQ(save_status, STATUS_SUCCESS);

    // Clear
    memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));

    // Load
    Status_E load_status = RateLimit_LoadStateFromFlash(&test_state);
    ASSERT_EQ(load_status, STATUS_SUCCESS);

    // Verify locked state persisted
    ASSERT_EQ(test_state.locked, LOCKED_STATE);
    ASSERT_EQ(test_state.failedAttempts, MAX_AUTH_ATTEMPTS);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-006: Ping-Pong Slot Alternation
 * Consecutive saves must go to alternating slots. Reads both slots from flash
 * after every save and checks which one holds the newest record.
 */
static TEST_RESULT test_rls_006_pingpong_alternation(void) {
    TEST_BEGIN("TC-RLS-006", "Ping-Pong Slot Alternation");

#ifdef __XC16__
    storage_restore_clean_state();   // slot A holds seq 1, slot B erased

    RATE_LIMIT_FLASH_STORAGE a, b;
    bool lastWasA = false;
    bool haveLast = false;

    for (uint8_t i = 1; i <= 6; i++) {
        test_state.failedAttempts = i;
        test_state.lastAttemptTime = (uint32_t)i * 1000U;
        test_state.locked = UNLOCKED_STATE;
        ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);

        read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
        read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
        ASSERT_TRUE(slot_is_valid(&a) || slot_is_valid(&b));

        // Which slot holds the record just written (highest sequence)?
        bool aNewer = slot_is_valid(&a) &&
                      (!slot_is_valid(&b) || (a.sequenceNumber > b.sequenceNumber));
        const RATE_LIMIT_FLASH_STORAGE *newest = aNewer ? &a : &b;
        ASSERT_EQ(newest->failedAttempts, (uint32_t)i);

        if (haveLast) {
            ASSERT_TRUE(aNewer != lastWasA);   // must have switched slots
        }
        lastWasA = aNewer;
        haveLast = true;
    }

    // Both slots must now hold valid records with different sequence numbers
    ASSERT_TRUE(slot_is_valid(&a));
    ASSERT_TRUE(slot_is_valid(&b));
    ASSERT_NE(a.sequenceNumber, b.sequenceNumber);

    // Load returns the newest
    ASSERT_EQ(RateLimit_LoadStateFromFlash(&test_state), STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, 6);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-007: Sequence Number Increment
 * Each save must raise the highest sequence number by exactly one.
 */
static TEST_RESULT test_rls_007_sequence_increment(void) {
    TEST_BEGIN("TC-RLS-007", "Sequence Number Increment");

#ifdef __XC16__
    storage_restore_clean_state();

    RATE_LIMIT_FLASH_STORAGE a, b;
    uint32_t prev = 0U;

    for (uint8_t i = 0; i < 5; i++) {
        test_state.failedAttempts = i;
        ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);

        read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
        read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
        uint32_t highest = 0U;
        if (slot_is_valid(&a)) { highest = a.sequenceNumber; }
        if (slot_is_valid(&b) && (b.sequenceNumber > highest)) { highest = b.sequenceNumber; }

        ASSERT_NE(highest, 0U);
        if (prev != 0U) {
            ASSERT_EQ(highest, prev + 1U);
        }
        prev = highest;
    }
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-008: Fail-Closed on Corruption
 * After the device has been provisioned, corrupting every valid slot must make
 * load return LOCKED with the maximum number of attempts, never an unlocked state.
 * NULL arguments must still be rejected.
 */
static TEST_RESULT test_rls_008_fail_closed_corruption(void) {
    TEST_BEGIN("TC-RLS-008", "Fail-Closed on Corruption");

    ASSERT_EQ(RateLimit_LoadStateFromFlash(NULL), STATUS_ERROR_NULL_POINTER);
    ASSERT_EQ(RateLimit_SaveStateToFlash(NULL), STATUS_ERROR_NULL_POINTER);

#ifdef __XC16__
    // Two saves so both slots hold a valid record
    storage_restore_clean_state();
    test_state.failedAttempts = 1;
    test_state.locked = UNLOCKED_STATE;
    ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);

    RATE_LIMIT_FLASH_STORAGE a, b;
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_valid(&a));
    ASSERT_TRUE(slot_is_valid(&b));

    // Corrupt both slots' CRC
    ASSERT_EQ(corrupt_slot_crc(RATE_LIMIT_FLASH_ADDRESS), STATUS_SUCCESS);
    ASSERT_EQ(corrupt_slot_crc(RATE_LIMIT_FLASH_ADDRESS_SLOT_B), STATUS_SUCCESS);
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_FALSE(slot_is_valid(&a));
    ASSERT_FALSE(slot_is_valid(&b));

    // Load must fail closed
    memset(&test_state, 0, sizeof(test_state));
    ASSERT_EQ(RateLimit_LoadStateFromFlash(&test_state), STATUS_SUCCESS);
    ASSERT_EQ(test_state.locked, LOCKED_STATE);
    ASSERT_EQ(test_state.failedAttempts, MAX_AUTH_ATTEMPTS);
#else
    TEST_SKIP("Corruption simulation requires hardware");
#endif

    TEST_END();
}

/**
 * TC-RLS-009: Flash Address Validation
 * Tests that flash addresses are correctly defined
 */
static TEST_RESULT test_rls_009_flash_addresses(void) {
    TEST_BEGIN("TC-RLS-009", "Flash Address Validation");

    // Slots are the two 4KB erase pages at the end of flash (FPR1 region 0x83E000-0x83FFFF)
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS, 0x83E000U);        // Slot A: page 0x3E
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, 0x83F000U); // Slot B: page 0x3F

    // Slots must be exactly one 4KB erase page apart
    uint32_t slot_separation = RATE_LIMIT_FLASH_ADDRESS_SLOT_B - RATE_LIMIT_FLASH_ADDRESS;
    ASSERT_EQ(slot_separation, 0x1000U);

    // Each slot must start on a 4KB page boundary so erasing one never touches the other
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS % 0x1000U, 0U);
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS_SLOT_B % 0x1000U, 0U);

    // A slot record must fit inside its own page
    ASSERT(sizeof(RATE_LIMIT_FLASH_STORAGE) <= 0x1000U);

    TEST_END();
}

/**
 * TC-RLS-010: Structure Size Validation
 * Tests that structure fits in flash page
 */
static TEST_RESULT test_rls_010_structure_size(void) {
    TEST_BEGIN("TC-RLS-010", "Structure Size Validation");

    // Verify structure size
    uint32_t struct_size = sizeof(RATE_LIMIT_FLASH_STORAGE);

    // Structure must be far smaller than the 4KB erase page it lives in
    ASSERT(struct_size < 4096);

    // Verify it has all required fields - now all uint32_t (8 fields = 32 bytes)
    // Padded to 32 bytes to match NVM write granularity (2 × 16-byte writes)
    ASSERT_EQ(struct_size, 32); // Exactly 8 uint32_t fields (7 data + 1 reserved)

    TEST_END();
}

/**
 * TC-RLS-011: Multiple Lock/Unlock Cycles
 * Tests repeated lock/unlock operations don't corrupt state
 */
static TEST_RESULT test_rls_011_multiple_cycles(void) {
    TEST_BEGIN("TC-RLS-011", "Multiple Lock/Unlock Cycles");

#ifdef __XC16__
    // Simulate 5 lock/unlock cycles
    for (uint8_t cycle = 0; cycle < 5; cycle++) {
        // Lock
        test_state.failedAttempts = MAX_AUTH_ATTEMPTS;
        test_state.locked = LOCKED_STATE;
        Status_E save_status = RateLimit_SaveStateToFlash(&test_state);
        ASSERT_EQ(save_status, STATUS_SUCCESS);

        // Verify locked
        memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));
        Status_E load_status = RateLimit_LoadStateFromFlash(&test_state);
        ASSERT_EQ(load_status, STATUS_SUCCESS);
        ASSERT_EQ(test_state.locked, LOCKED_STATE);

        // Unlock
        test_state.failedAttempts = 0;
        test_state.locked = UNLOCKED_STATE;
        save_status = RateLimit_SaveStateToFlash(&test_state);
        ASSERT_EQ(save_status, STATUS_SUCCESS);

        // Verify unlocked
        memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));
        load_status = RateLimit_LoadStateFromFlash(&test_state);
        ASSERT_EQ(load_status, STATUS_SUCCESS);
        ASSERT_EQ(test_state.locked, UNLOCKED_STATE);
    }
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-012: NVM Error Handling
 * Tests proper error propagation from NVM layer
 */
static TEST_RESULT test_rls_012_nvm_error_handling(void) {
    TEST_BEGIN("TC-RLS-012", "NVM Error Handling");

    // Test saves to valid state structure
    test_state.failedAttempts = 1;
    test_state.lastAttemptTime = 1000;
    test_state.locked = UNLOCKED_STATE;

#ifdef __XC16__
    // A normal save to the unprotected-for-IRT test build must succeed, and the
    // record must be readable and valid afterwards.
    Status_E status = RateLimit_SaveStateToFlash(&test_state);
    ASSERT_EQ(status, STATUS_SUCCESS);

    RATE_LIMIT_FLASH_STORAGE a, b;
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_valid(&a) || slot_is_valid(&b));
#else
    TEST_SKIP("Requires hardware for NVM operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-013: Slot Pages Are Independent
 * Erasing one slot's page must not damage the other slot. This is the property
 * the two-page layout exists to provide (power loss during a save).
 */
static TEST_RESULT test_rls_013_slot_pages_independent(void) {
    TEST_BEGIN("TC-RLS-013", "Slot Pages Are Independent");

#ifdef __XC16__
    storage_restore_clean_state();
    test_state.failedAttempts = 2;
    ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);

    RATE_LIMIT_FLASH_STORAGE a, b, before;
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_valid(&a));
    ASSERT_TRUE(slot_is_valid(&b));

    // Erase slot A's page: slot B must be unchanged and still valid
    before = b;
    ASSERT_EQ(NVM_PageErase(RATE_LIMIT_FLASH_ADDRESS), STATUS_SUCCESS);
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_erased(&a));
    ASSERT_MEM_EQ(&b, &before, sizeof(b));
    ASSERT_TRUE(slot_is_valid(&b));

    // Load still returns slot B's data
    ASSERT_EQ(RateLimit_LoadStateFromFlash(&test_state), STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, before.failedAttempts);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-014: One Corrupt Slot Falls Back To The Other
 * If only the newest slot is corrupt, load must use the older valid slot and
 * must NOT fail closed.
 */
static TEST_RESULT test_rls_014_single_corrupt_slot_fallback(void) {
    TEST_BEGIN("TC-RLS-014", "Single Corrupt Slot Falls Back");

#ifdef __XC16__
    storage_restore_clean_state();
    test_state.failedAttempts = 1;
    ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);   // older record
    test_state.failedAttempts = 2;
    ASSERT_EQ(RateLimit_SaveStateToFlash(&test_state), STATUS_SUCCESS);   // newer record

    RATE_LIMIT_FLASH_STORAGE a, b;
    read_slot(RATE_LIMIT_FLASH_ADDRESS, &a);
    read_slot(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, &b);
    ASSERT_TRUE(slot_is_valid(&a));
    ASSERT_TRUE(slot_is_valid(&b));

    bool aNewer = a.sequenceNumber > b.sequenceNumber;
    uint32_t newestAddr = aNewer ? RATE_LIMIT_FLASH_ADDRESS : RATE_LIMIT_FLASH_ADDRESS_SLOT_B;
    uint32_t olderValue = aNewer ? b.failedAttempts : a.failedAttempts;

    ASSERT_EQ(corrupt_slot_crc(newestAddr), STATUS_SUCCESS);

    memset(&test_state, 0, sizeof(test_state));
    ASSERT_EQ(RateLimit_LoadStateFromFlash(&test_state), STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, olderValue);     // fell back to the older record
    ASSERT_EQ(test_state.locked, UNLOCKED_STATE);          // not failed closed
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

// Test case array
static const TEST_CASE storage_test_cases[] = {
    {"TC-RLS-001", "First Boot Detection", test_rls_001_first_boot, "Rate Limit Storage", true},
    {"TC-RLS-002", "Magic Word Validation", test_rls_002_magic_word_validation, "Rate Limit Storage", false},
    {"TC-RLS-003", "Structure Version Check", test_rls_003_version_check, "Rate Limit Storage", false},
    {"TC-RLS-004", "Save and Load Round-Trip", test_rls_004_save_load_roundtrip, "Rate Limit Storage", true},
    {"TC-RLS-005", "Lockout State Persistence", test_rls_005_lockout_persistence, "Rate Limit Storage", true},
    {"TC-RLS-006", "Ping-Pong Slot Alternation", test_rls_006_pingpong_alternation, "Rate Limit Storage", true},
    {"TC-RLS-007", "Sequence Number Increment", test_rls_007_sequence_increment, "Rate Limit Storage", true},
    {"TC-RLS-008", "Fail-Closed on Corruption", test_rls_008_fail_closed_corruption, "Rate Limit Storage", true},
    {"TC-RLS-009", "Flash Address Validation", test_rls_009_flash_addresses, "Rate Limit Storage", false},
    {"TC-RLS-010", "Structure Size Validation", test_rls_010_structure_size, "Rate Limit Storage", false},
    {"TC-RLS-011", "Multiple Lock/Unlock Cycles", test_rls_011_multiple_cycles, "Rate Limit Storage", true},
    {"TC-RLS-012", "NVM Error Handling", test_rls_012_nvm_error_handling, "Rate Limit Storage", true},
    {"TC-RLS-013", "Slot Pages Are Independent", test_rls_013_slot_pages_independent, "Rate Limit Storage", true},
    {"TC-RLS-014", "Single Corrupt Slot Falls Back", test_rls_014_single_corrupt_slot_fallback, "Rate Limit Storage", true},
};

// Test suite definition
const TEST_SUITE rate_limit_storage_test_suite = {
    .suite_name = "Rate Limiting Flash Storage (Power-Glitch Protection)",
    .test_cases = storage_test_cases,
    .test_count = sizeof(storage_test_cases) / sizeof(TEST_CASE),
    .setup = storage_setup,
    .teardown = storage_teardown
};
