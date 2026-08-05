/*
 * Test Suite: Rate Limiting and Authentication
 */

#include "../framework/test_framework.h"
#include "../rate_limiting/rate_limiting.h"
#include <string.h>

// Test state
static AUTHENTICATION_STATE test_auth_state;

// Setup and teardown
static void rate_limit_setup(void) {
    memset(&test_auth_state, 0, sizeof(AUTHENTICATION_STATE));
}

static void rate_limit_teardown(void) {
    // Cleanup
}

/**
 * TC-RL-001: Initial State Check
 */
static TEST_RESULT test_rl_001_initial_state(void) {
    TEST_BEGIN("TC-RL-001", "Initial State Check");

    Status_E status = Auth_CheckRateLimit(&test_auth_state);

    // Device should be unlocked initially
    ASSERT_EQ(status, STATUS_SUCCESS);

    TEST_END();
}

/**
 * TC-RL-002: Record Single Failure
 */
static TEST_RESULT test_rl_002_single_failure(void) {
    TEST_BEGIN("TC-RL-002", "Record Single Failure");

    Status_E status = Auth_RecordFailure(&test_auth_state);

    // Should succeed, not yet at max attempts
    ASSERT_EQ(status, STATUS_SUCCESS);
    ASSERT_EQ(test_auth_state.failedAttempts, 1);

    TEST_END();
}

/**
 * TC-RL-003: Max Attempts Lockout
 */
static TEST_RESULT test_rl_003_max_attempts_lockout(void) {
    TEST_BEGIN("TC-RL-003", "Max Attempts Lockout");

    // Record 3 failed attempts
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);
    Status_E status = Auth_RecordFailure(&test_auth_state);

    // Third attempt should trigger lockout
    ASSERT_EQ(status, STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED);
    ASSERT_EQ(test_auth_state.locked, LOCKED_STATE);

    TEST_END();
}

/**
 * TC-RL-004: Authentication During Lockout
 */
static TEST_RESULT test_rl_004_auth_during_lockout(void) {
    TEST_BEGIN("TC-RL-004", "Authentication During Lockout");

    // Lock device
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);

    // Attempt auth during lockout should fail
    Status_E status = Auth_CheckRateLimit(&test_auth_state);
    ASSERT_EQ(status, STATUS_ERROR_AUTH_LOCKED);

    TEST_END();
}

/**
 * TC-RL-005: Successful Authentication Reset
 */
static TEST_RESULT test_rl_005_success_reset(void) {
    TEST_BEGIN("TC-RL-005", "Successful Authentication Reset");

    // Record 2 failures
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);

    // Record success - should reset
    Status_E status = Auth_RecordSuccess(&test_auth_state);

    ASSERT_EQ(status, STATUS_SUCCESS);
    ASSERT_EQ(test_auth_state.failedAttempts, 0);
    ASSERT_EQ(test_auth_state.locked, UNLOCKED_STATE);

    TEST_END();
}

/**
 * TC-RL-006: Get Seconds Until Unlock
 */
static TEST_RESULT test_rl_006_seconds_until_unlock(void) {
    TEST_BEGIN("TC-RL-006", "Get Seconds Until Unlock");

    // Lock device
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);

    // Get time until unlock
    uint32_t time_remaining = Auth_GetSecondsUntilUnlock(&test_auth_state);

    // Should return non-zero time (AUTH_LOCKOUT_DURATION = 20 seconds)
    ASSERT_NE(time_remaining, 0);

    TEST_END();
}

/**
 * TC-RL-007: Null Pointer Validation
 */
static TEST_RESULT test_rl_007_null_pointer(void) {
    TEST_BEGIN("TC-RL-007", "Null Pointer Validation");

    Status_E status = Auth_CheckRateLimit(NULL);
    ASSERT_EQ(status, STATUS_ERROR_NULL_POINTER);

    status = Auth_RecordFailure(NULL);
    ASSERT_EQ(status, STATUS_ERROR_NULL_POINTER);

    status = Auth_RecordSuccess(NULL);
    ASSERT_EQ(status, STATUS_ERROR_NULL_POINTER);

    TEST_END();
}

/**
 * TC-RL-008: Multiple Failure Increment
 */
static TEST_RESULT test_rl_008_multiple_failures(void) {
    TEST_BEGIN("TC-RL-008", "Multiple Failure Increment");

    // Record multiple failures
    Auth_RecordFailure(&test_auth_state);
    ASSERT_EQ(test_auth_state.failedAttempts, 1);

    Auth_RecordFailure(&test_auth_state);
    ASSERT_EQ(test_auth_state.failedAttempts, 2);

    TEST_END();
}

/**
 * TC-RL-009: Already Locked Error
 */
static TEST_RESULT test_rl_009_already_locked(void) {
    TEST_BEGIN("TC-RL-009", "Already Locked Error");

    // Lock device
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);

    // Try to record another failure
    Status_E status = Auth_RecordFailure(&test_auth_state);

    // Should return already locked
    ASSERT_EQ(status, STATUS_ERROR_AUTH_LOCKED);

    TEST_END();
}

/**
 * TC-RL-010: State Persistence
 */
static TEST_RESULT test_rl_010_state_persistence(void) {
    TEST_BEGIN("TC-RL-010", "State Persistence");

    // Record 2 failures
    Auth_RecordFailure(&test_auth_state);
    Auth_RecordFailure(&test_auth_state);

    // Verify state persists
    ASSERT_EQ(test_auth_state.failedAttempts, 2);
    ASSERT_EQ(test_auth_state.locked, UNLOCKED_STATE);

    TEST_END();
}

// Test case array
static const TEST_CASE rate_limit_test_cases[] = {
    {"TC-RL-001", "Initial State Check", test_rl_001_initial_state, "RATE_LIMIT", false},
    {"TC-RL-002", "Record Single Failure", test_rl_002_single_failure, "RATE_LIMIT", false},
    {"TC-RL-003", "Max Attempts Lockout", test_rl_003_max_attempts_lockout, "RATE_LIMIT", false},
    {"TC-RL-004", "Authentication During Lockout", test_rl_004_auth_during_lockout, "RATE_LIMIT", false},
    {"TC-RL-005", "Successful Authentication Reset", test_rl_005_success_reset, "RATE_LIMIT", false},
    {"TC-RL-006", "Get Seconds Until Unlock", test_rl_006_seconds_until_unlock, "RATE_LIMIT", false},
    {"TC-RL-007", "Null Pointer Validation", test_rl_007_null_pointer, "RATE_LIMIT", false},
    {"TC-RL-008", "Multiple Failure Increment", test_rl_008_multiple_failures, "RATE_LIMIT", false},
    {"TC-RL-009", "Already Locked Error", test_rl_009_already_locked, "RATE_LIMIT", false},
    {"TC-RL-010", "State Persistence", test_rl_010_state_persistence, "RATE_LIMIT", false},
};

// Test suite definition
const TEST_SUITE rate_limit_test_suite = {
    .suite_name = "Rate Limiting Tests",
    .test_cases = rate_limit_test_cases,
    .test_count = sizeof(rate_limit_test_cases) / sizeof(TEST_CASE),
    .setup = rate_limit_setup,
    .teardown = rate_limit_teardown
};
