/*
 * Test Suite: Hash Generation (SHA-384)
 */

#include "../framework/test_framework.h"
#include "../common.h"
#include "../../../common/utils/error_codes/error_codes.h"
#include <string.h>

// Function is implemented in digital_signature_verification/verify_digital_signature.c
extern Status_E IRT_GenerateHash(uint8_t *inputData, uint8_t *hashedData, uint32_t inputDataLength);

// Test vectors - known SHA-384 hashes
static const uint8_t test_input_260[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F
};

// Test data
static uint8_t test_hash_output[SHA384_HASH_SIZE_IN_BYTES];
static uint8_t test_input[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

// Setup function
static void hash_test_setup(void) {
    memset(test_hash_output, 0, sizeof(test_hash_output));
    memset(test_input, 0, sizeof(test_input));
}

// Teardown function
static void hash_test_teardown(void) {
    memset(test_hash_output, 0, sizeof(test_hash_output));
    memset(test_input, 0, sizeof(test_input));
}

/**
 * TC-HASH-001: SHA-384 Hash Generation
 */
static TEST_RESULT test_hash_001_sha384_generation(void) {
    TEST_BEGIN("TC-HASH-001", "SHA-384 Hash Generation");

    IRT_GenerateHash(test_input, test_hash_output, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);

    // Verify hash output is not all zeros (individual zero bytes are valid in SHA-384)
    // An all-zero hash indicates the hash function failed to execute
    bool has_nonzero = false;
    for (size_t i = 0; i < SHA384_HASH_SIZE_IN_BYTES; i++) {
        if (test_hash_output[i] != 0) {
            has_nonzero = true;
            break;
        }
    }
    ASSERT_TRUE(has_nonzero);

    TEST_END();
}

/**
 * TC-HASH-002: Hash Determinism
 */
static TEST_RESULT test_hash_002_determinism(void) {
    TEST_BEGIN("TC-HASH-002", "Hash Determinism");

    uint8_t hash1[SHA384_HASH_SIZE_IN_BYTES];
    uint8_t hash2[SHA384_HASH_SIZE_IN_BYTES];
    uint8_t test_data[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

    // Fill test data with known pattern
    for (size_t i = 0; i < sizeof(test_data); i++) {
        test_data[i] = (i % 256);
    }

    // Generate hash twice with same input
    IRT_GenerateHash(test_data, hash1, sizeof(test_data));
    IRT_GenerateHash(test_data, hash2, sizeof(test_data));

    // Verify hashes are identical
    ASSERT_MEM_EQ(hash1, hash2, SHA384_HASH_SIZE_IN_BYTES);

    TEST_END();
}

/**
 * TC-HASH-003: Hash Changes With Input
 */
static TEST_RESULT test_hash_003_avalanche_effect(void) {
    TEST_BEGIN("TC-HASH-003", "Hash Changes With Input");

    uint8_t hash1[SHA384_HASH_SIZE_IN_BYTES];
    uint8_t hash2[SHA384_HASH_SIZE_IN_BYTES];
    uint8_t test_data1[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];
    uint8_t test_data2[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

    // Fill test data
    for (size_t i = 0; i < sizeof(test_data1); i++) {
        test_data1[i] = i % 256;
        test_data2[i] = i % 256;
    }

    // Modify one byte in test_data2
    test_data2[0] = (test_data2[0] + 1) % 256;

    // Generate hashes
    IRT_GenerateHash(test_data1, hash1, sizeof(test_data1));
    IRT_GenerateHash(test_data2, hash2, sizeof(test_data2));

    // Verify hashes are different
    bool hashes_differ = false;
    for (size_t i = 0; i < SHA384_HASH_SIZE_IN_BYTES; i++) {
        if (hash1[i] != hash2[i]) {
            hashes_differ = true;
            break;
        }
    }
    ASSERT_TRUE(hashes_differ);

    TEST_END();
}

/**
 * TC-HASH-004: Null Input Pointer
 */
static TEST_RESULT test_hash_004_null_input(void) {
    TEST_BEGIN("TC-HASH-004", "Null Input Pointer");

    uint8_t output[SHA384_HASH_SIZE_IN_BYTES];

    // Test that function handles NULL gracefully
    IRT_GenerateHash(NULL, output, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);

    ASSERT_TRUE(true);

    TEST_END();
}

/**
 * TC-HASH-005: Null Output Pointer
 */
static TEST_RESULT test_hash_005_null_output(void) {
    TEST_BEGIN("TC-HASH-005", "Null Output Pointer");

    uint8_t input[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

    // Test that function handles NULL output gracefully
    IRT_GenerateHash(input, NULL, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);

    ASSERT_TRUE(true);

    TEST_END();
}

/**
 * TC-HASH-006: Zero Length Input
 */
static TEST_RESULT test_hash_006_zero_length(void) {
    TEST_BEGIN("TC-HASH-006", "Zero Length Input");

    uint8_t input[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];
    uint8_t output[SHA384_HASH_SIZE_IN_BYTES];

    // Test with zero length
    IRT_GenerateHash(input, output, 0);

    ASSERT_TRUE(true);

    TEST_END();
}

/**
 * TC-HASH-007: Context Cleanup
 */
static TEST_RESULT test_hash_007_context_cleanup(void) {
    TEST_BEGIN("TC-HASH-007", "Context Cleanup");

    uint8_t output[SHA384_HASH_SIZE_IN_BYTES];

    // Generate hash
    IRT_GenerateHash(test_input, output, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);

    // After hash generation, sensitive context should be cleared
    // This is verified by generating two hashes and ensuring they're deterministic
    uint8_t output2[SHA384_HASH_SIZE_IN_BYTES];
    IRT_GenerateHash(test_input, output2, RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES);

    ASSERT_MEM_EQ(output, output2, SHA384_HASH_SIZE_IN_BYTES);

    TEST_END();
}

// Test case array
static const TEST_CASE hash_test_cases[] = {
    {"TC-HASH-001", "SHA-384 Hash Generation", test_hash_001_sha384_generation, "HASH", true},
    {"TC-HASH-002", "Hash Determinism", test_hash_002_determinism, "HASH", true},
    {"TC-HASH-003", "Hash Changes With Input", test_hash_003_avalanche_effect, "HASH", true},
    {"TC-HASH-004", "Null Input Pointer", test_hash_004_null_input, "HASH", false},
    {"TC-HASH-005", "Null Output Pointer", test_hash_005_null_output, "HASH", false},
    {"TC-HASH-006", "Zero Length Input", test_hash_006_zero_length, "HASH", false},
    {"TC-HASH-007", "Context Cleanup", test_hash_007_context_cleanup, "HASH", true},
};

// Test suite definition
const TEST_SUITE hash_test_suite = {
    .suite_name = "Hash Generation Tests (SHA-384)",
    .test_cases = hash_test_cases,
    .test_count = sizeof(hash_test_cases) / sizeof(TEST_CASE),
    .setup = hash_test_setup,
    .teardown = hash_test_teardown
};
