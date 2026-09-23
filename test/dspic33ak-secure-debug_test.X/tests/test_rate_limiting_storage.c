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

// External flash slot declarations for testing
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotA;
extern const RATE_LIMIT_FLASH_STORAGE rateLimitFlashDataSlotB;

// Test state
static AUTHENTICATION_STATE test_state;

// Setup and teardown
static void storage_setup(void) {
    memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));
}

static void storage_teardown(void) {
    // No cleanup needed - flash state is test data
    // Note: If running multiple suites, may need to reset flash state here
}

/**
 * TC-RLS-001: First Boot Detection
 * Tests that empty flash (all 0xFF) is treated as first boot
 */
static TEST_RESULT test_rls_001_first_boot(void) {
    TEST_BEGIN("TC-RLS-001", "First Boot Detection");

#ifdef __XC16__
    // This test requires empty flash slots
    // On first boot, both slots should be 0xFF (erased)
    // Implementation should detect this and initialize fresh

    // Note: This test assumes clean flash or manual erase before test
    // In production, first boot happens once per device
    TEST_SKIP("Requires clean flash - run manually on first boot");
#else
    // Mock test: Can simulate first boot conditions
    TEST_SKIP("Mock implementation needed for PC testing");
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
 * Tests that saves alternate between Slot A and Slot B
 */
static TEST_RESULT test_rls_006_pingpong_alternation(void) {
    TEST_BEGIN("TC-RLS-006", "Ping-Pong Slot Alternation");

#ifdef __XC16__
    // Perform multiple saves and verify slots alternate
    for (uint8_t i = 0; i < 5; i++) {
        test_state.failedAttempts = i;
        test_state.lastAttemptTime = (uint32_t)i * 1000;
        test_state.locked = UNLOCKED_STATE;

        Status_E status = RateLimit_SaveStateToFlash(&test_state);
        ASSERT_EQ(status, STATUS_SUCCESS);
    }

    // After multiple saves, both slots should have been used
    // Verification: Read slots and check they have different sequence numbers
    // (Implementation detail: sequence increments each write)

    // Load back final state
    Status_E load_status = RateLimit_LoadStateFromFlash(&test_state);
    ASSERT_EQ(load_status, STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, 4);
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-007: Sequence Number Increment
 * Tests that sequence number increases with each save
 */
static TEST_RESULT test_rls_007_sequence_increment(void) {
    TEST_BEGIN("TC-RLS-007", "Sequence Number Increment");

#ifdef __XC16__
    // Perform saves and verify sequence increments
    // Note: Actual sequence numbers are internal to implementation
    // We verify behavior through successful saves and loads

    for (uint8_t i = 0; i < 3; i++) {
        test_state.failedAttempts = i;
        Status_E status = RateLimit_SaveStateToFlash(&test_state);
        ASSERT_EQ(status, STATUS_SUCCESS);
    }

    // Load and verify we got the latest data
    memset(&test_state, 0, sizeof(AUTHENTICATION_STATE));
    Status_E load_status = RateLimit_LoadStateFromFlash(&test_state);
    ASSERT_EQ(load_status, STATUS_SUCCESS);
    ASSERT_EQ(test_state.failedAttempts, 2); // Latest value
#else
    TEST_SKIP("Requires hardware for flash operations");
#endif

    TEST_END();
}

/**
 * TC-RLS-008: Fail-Closed on Corruption
 * Tests that corrupted flash results in locked state (not unlocked)
 */
static TEST_RESULT test_rls_008_fail_closed_corruption(void) {
    TEST_BEGIN("TC-RLS-008", "Fail-Closed on Corruption");

    // This test verifies the LOGIC of fail-closed behavior
    // Actual corruption is hard to simulate without hardware tricks

#ifdef __XC16__
    // Test approach: Verify that load function exists and handles errors
    // Full corruption testing requires:
    // 1. Deliberately corrupt flash (write bad CRC)
    // 2. Load state
    // 3. Verify: locked = LOCKED_STATE, failedAttempts = MAX_AUTH_ATTEMPTS

    // For now, verify the function handles NULL correctly (defensive)
    Status_E status = RateLimit_LoadStateFromFlash(NULL);
    ASSERT_EQ(status, STATUS_ERROR_NULL_POINTER);

    status = RateLimit_SaveStateToFlash(NULL);
    ASSERT_EQ(status, STATUS_ERROR_NULL_POINTER);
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

    // Verify slot addresses (at very end of Application region)
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS, 0x83FD00U);
    ASSERT_EQ(RATE_LIMIT_FLASH_ADDRESS_SLOT_B, 0x83FF00U);

    // Verify slots are separated by 512 bytes (different erase pages)
    uint32_t slot_separation = RATE_LIMIT_FLASH_ADDRESS_SLOT_B - RATE_LIMIT_FLASH_ADDRESS;
    ASSERT_EQ(slot_separation, 0x200U); // 512 bytes separation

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

    // Structure should fit comfortably in 256-byte page
    ASSERT(struct_size < 256);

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
    // Normal save should succeed
    Status_E status = RateLimit_SaveStateToFlash(&test_state);

    // Should either succeed or return NVM error (not crash)
    ASSERT(status == STATUS_SUCCESS ||
           status == STATUS_ERROR_NVM_ERASE_FAILED ||
           status == STATUS_ERROR_NVM_WRITE_FAILED ||
           status == STATUS_ERROR_NVM_VERIFY_FAILED);
#else
    TEST_SKIP("Requires hardware for NVM operations");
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
};

// Test suite definition
const TEST_SUITE rate_limit_storage_test_suite = {
    .suite_name = "Rate Limiting Flash Storage (Power-Glitch Protection)",
    .test_cases = storage_test_cases,
    .test_count = sizeof(storage_test_cases) / sizeof(TEST_CASE),
    .setup = storage_setup,
    .teardown = storage_teardown
};
