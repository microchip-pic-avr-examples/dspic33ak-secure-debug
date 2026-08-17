/*
 * Test Suite: Random Number Generation
 */

#include "../framework/test_framework.h"
#include "../common.h"
#include <string.h>

// Functions are implemented in random_number_generator/app_trng.c
extern void IRT_SendRandomNumber(uint8_t *buffer);
extern uint32_t IRT_ReadDeviceID(void);

// Test data
static uint8_t test_buffer[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

// Setup function - called before each test
static void rng_test_setup(void) {
    memset(test_buffer, 0, sizeof(test_buffer));
}

// Teardown function - called after each test
static void rng_test_teardown(void) {
    memset(test_buffer, 0, sizeof(test_buffer));
}

/**
 * TC-RNG-001: Generate Valid Random Number
 */
static TEST_RESULT test_rng_001_generate_valid_random(void) {
    TEST_BEGIN("TC-RNG-001", "Generate Valid Random Number");

    IRT_SendRandomNumber(test_buffer);

    // Verify buffer contains non-zero data (at least some bytes should be non-zero)
    bool has_nonzero = false;
    for (size_t i = 0; i < GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES; i++) {
        if (test_buffer[i] != 0) {
            has_nonzero = true;
            break;
        }
    }
    ASSERT_TRUE(has_nonzero);

    // Verify not all 0xFF
    bool all_ff = true;
    for (size_t i = 0; i < GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES; i++) {
        if (test_buffer[i] != 0xFF) {
            all_ff = false;
            break;
        }
    }
    ASSERT_FALSE(all_ff);

    TEST_END();
}

/**
 * TC-RNG-002: Null Pointer Validation
 */
static TEST_RESULT test_rng_002_null_pointer(void) {
    TEST_BEGIN("TC-RNG-002", "Null Pointer Validation");

    // Test that function handles NULL gracefully
    // Function should not crash with NULL pointer
    IRT_SendRandomNumber(NULL);

    ASSERT_TRUE(true);

    TEST_END();
}

/**
 * TC-RNG-003: Device ID Retrieval
 */
static TEST_RESULT test_rng_003_device_id(void) {
    TEST_BEGIN("TC-RNG-003", "Device ID Retrieval");

    uint32_t device_id1 = IRT_ReadDeviceID();
    uint32_t device_id2 = IRT_ReadDeviceID();
    uint32_t device_id3 = IRT_ReadDeviceID();

    // Verify device ID is non-zero
    ASSERT_NE(device_id1, 0);

    // Verify consistency across multiple reads
    ASSERT_EQ(device_id1, device_id2);
    ASSERT_EQ(device_id2, device_id3);

    TEST_END();
}

/**
 * TC-RNG-004: Random Number Transmission
 */
static TEST_RESULT test_rng_004_transmission(void) {
    TEST_BEGIN("TC-RNG-004", "Random Number Transmission");

    IRT_SendRandomNumber(test_buffer);

    // Verify first 256 bytes are random data (should have some variation)
    uint8_t first_byte = test_buffer[0];
    bool has_variation = false;
    for (size_t i = 1; i < GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES; i++) {
        if (test_buffer[i] != first_byte) {
            has_variation = true;
            break;
        }
    }
    ASSERT_TRUE(has_variation);

    // Verify last 4 bytes contain device ID
    uint32_t device_id = IRT_ReadDeviceID();
    uint32_t id_from_buffer = ((uint32_t)test_buffer[256] << 24) |
                               ((uint32_t)test_buffer[257] << 16) |
                               ((uint32_t)test_buffer[258] << 8) |
                               ((uint32_t)test_buffer[259]);

    ASSERT_EQ(id_from_buffer, device_id);

    TEST_END();
}

/**
 * TC-RNG-005: Randomness Quality Test
 */
static TEST_RESULT test_rng_005_randomness_quality(void) {
    TEST_BEGIN("TC-RNG-005", "Randomness Quality Test");

    uint8_t buffer1[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];
    uint8_t buffer2[RANDOM_NUMBER_TO_BE_SEND_SIZE_IN_BYTES];

    // Generate two random numbers
    IRT_SendRandomNumber(buffer1);
    IRT_SendRandomNumber(buffer2);

    // Verify they are different (first 256 bytes should differ)
    bool buffers_differ = false;
    for (size_t i = 0; i < GENERATED_RANDOM_NUMBER_SIZE_IN_BYTES; i++) {
        if (buffer1[i] != buffer2[i]) {
            buffers_differ = true;
            break;
        }
    }
    ASSERT_TRUE(buffers_differ);

    TEST_END();
}

// Test case array
static const TEST_CASE rng_test_cases[] = {
    {"TC-RNG-001", "Generate Valid Random Number", test_rng_001_generate_valid_random, "RNG", true},
    {"TC-RNG-002", "Null Pointer Validation", test_rng_002_null_pointer, "RNG", false},
    {"TC-RNG-003", "Device ID Retrieval", test_rng_003_device_id, "RNG", true},
    {"TC-RNG-004", "Random Number Transmission", test_rng_004_transmission, "RNG", true},
    {"TC-RNG-005", "Randomness Quality Test", test_rng_005_randomness_quality, "RNG", true},
};

// Test suite definition
const TEST_SUITE rng_test_suite = {
    .suite_name = "Random Number Generation Tests",
    .test_cases = rng_test_cases,
    .test_count = sizeof(rng_test_cases) / sizeof(TEST_CASE),
    .setup = rng_test_setup,
    .teardown = rng_test_teardown
};
