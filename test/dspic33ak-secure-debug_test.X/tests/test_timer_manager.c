/*
 * Test Suite: Timer Manager
 */

#include "../framework/test_framework.h"
#include "../timer_manager/timer_manager.h"
#include <string.h>
#include <libpic30.h>

// Callback tracking
static bool callback_executed = false;

// Test callback function
static void test_timer_callback(void) {
    callback_executed = true;
}

/**
 * @brief NOP-based delay function for timer testing
 * @details Calibrated for 200MHz device clock (100 MIPS instruction cycle)
 *          At 100 MIPS, each instruction cycle = 10ns
 *          For 1 second: need 100,000,000 cycles
 *
 * @param seconds Delay duration in seconds
 *
 * @note Loop overhead is accounted for in the calculation
 */
static void test_delay_seconds(uint32_t seconds) {
    // At 100 MIPS (200MHz/2 for dsPIC33):
    // - Each NOP = 1 instruction cycle = 10ns
    // - For 1 second: 100,000,000 NOPs needed
    // - Loop overhead: ~4 cycles per iteration (decrement, compare, branch)
    // - Adjusted: ~20,000,000 iterations with 5 NOPs each

    const uint32_t ITERATIONS_PER_SECOND = 20000000UL;  // 20M iterations
    uint32_t total_iterations = seconds * ITERATIONS_PER_SECOND;

    for (uint32_t i = 0; i < total_iterations; i++) {
        __asm__ volatile ("nop");
        __asm__ volatile ("nop");
        __asm__ volatile ("nop");
        __asm__ volatile ("nop");
        __asm__ volatile ("nop");
    }
}

// Setup and teardown
static void timer_test_setup(void) {
    TimerManager_Initialize();
    callback_executed = false;
}

static void timer_test_teardown(void) {
    callback_executed = false;
}

/**
 * TC-TM-001: Timer Initialization
 */
static TEST_RESULT test_tm_001_initialization(void) {
    TEST_BEGIN("TC-TM-001", "Timer Initialization");

    Status_E status = TimerManager_Initialize();

    // Initialization should succeed
    ASSERT_EQ(status, STATUS_SUCCESS);

    // Verify TMR1 elapsed time is 0
    uint32_t elapsed = TimerManager_GetElapsedSeconds();
    ASSERT_EQ(elapsed, 0);

    TEST_END();
}

/**
 * TC-TM-002: TMR1 Start
 */
static TEST_RESULT test_tm_002_tmr1_start(void) {
    TEST_BEGIN("TC-TM-002", "TMR1 Start");

    Status_E status = TimerManager_Start(TIMER_TMR1);

    // Timer should start successfully
    ASSERT_EQ(status, STATUS_SUCCESS);

    // Wait for timer to increment
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed = TimerManager_GetElapsedSeconds();

    // Should have at least 1 second elapsed (allowing for timing variance)
    ASSERT(elapsed >= 1);

    TEST_END();
}

/**
 * TC-TM-003: TMR1 Stop
 */
static TEST_RESULT test_tm_003_tmr1_stop(void) {
    TEST_BEGIN("TC-TM-003", "TMR1 Stop");

    TimerManager_Start(TIMER_TMR1);

    // Wait for timer to run
    test_delay_seconds(3);  // Wait 3 seconds

    uint32_t elapsed_start = TimerManager_GetElapsedSeconds();

    Status_E status = TimerManager_Stop(TIMER_TMR1);

    uint32_t elapsed_stop = TimerManager_GetElapsedSeconds();

    // Stop should succeed
    ASSERT_EQ(status, STATUS_SUCCESS);

    // Should have at least 2 seconds elapsed
    ASSERT(elapsed_start >= 2);

    // Elapsed time should not change after stop
    ASSERT_EQ(elapsed_stop, elapsed_start);

    TEST_END();
}

/**
 * TC-TM-004: SPI Timeout Timer
 */
static TEST_RESULT test_tm_004_spi_timeout(void) {
    TEST_BEGIN("TC-TM-004", "SPI Timeout Timer");

    Status_E status = TimerManager_Start(TIMER_SPI_TIMEOUT);

    ASSERT_EQ(status, STATUS_SUCCESS);

    // Wait for timer to increment
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed = TimerManager_GetElapsedSecondsByType(TIMER_SPI_TIMEOUT);

    // Should have at least 1 second elapsed
    ASSERT(elapsed >= 1);

    TEST_END();
}

/**
 * TC-TM-005: Multiple Timer Support
 */
static TEST_RESULT test_tm_005_multiple_timers(void) {
    TEST_BEGIN("TC-TM-005", "Multiple Timer Support");

    // Start multiple timers
    Status_E status1 = TimerManager_Start(TIMER_TMR1);
    Status_E status2 = TimerManager_Start(TIMER_SPI_TIMEOUT);

    ASSERT_EQ(status1, STATUS_SUCCESS);
    ASSERT_EQ(status2, STATUS_SUCCESS);

    // Wait for timers to run
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed1 = TimerManager_GetElapsedSeconds();
    uint32_t elapsed2 = TimerManager_GetElapsedSecondsByType(TIMER_SPI_TIMEOUT);

    // Both should have at least 1 second elapsed
    ASSERT(elapsed1 >= 1);
    ASSERT(elapsed2 >= 1);

    TEST_END();
}

/**
 * TC-TM-006: Counter Reset
 */
static TEST_RESULT test_tm_006_counter_reset(void) {
    TEST_BEGIN("TC-TM-006", "Counter Reset");

    TimerManager_Start(TIMER_TMR1);

    // Wait for timer to accumulate time
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed_before = TimerManager_GetElapsedSeconds();

    // Should have at least 1 second before reset
    ASSERT(elapsed_before >= 1);

    Status_E status = TimerManager_ResetCounter();

    uint32_t elapsed_after = TimerManager_GetElapsedSeconds();

    // Reset should succeed
    ASSERT_EQ(status, STATUS_SUCCESS);

    // After reset, elapsed should be 0
    ASSERT_EQ(elapsed_after, 0);

    TEST_END();
}

/**
 * TC-TM-007: Callback Registration
 */
static TEST_RESULT test_tm_007_callback_registration(void) {
    TEST_BEGIN("TC-TM-007", "Callback Registration");

    callback_executed = false;

    Status_E status = TimerManager_RegisterCallback(TIMER_TMR1, test_timer_callback);

    // Callback registered successfully
    ASSERT_EQ(status, STATUS_SUCCESS);

    // Start timer to trigger callback
    TimerManager_Start(TIMER_TMR1);

    // Wait for interrupt to trigger callback
    test_delay_seconds(2);  // Wait 2 seconds (rounded up from 1.5)

    // Callback should have been executed by interrupt
    ASSERT_TRUE(callback_executed);

    TEST_END();
}

/**
 * TC-TM-008: Callback Unregistration
 */
static TEST_RESULT test_tm_008_callback_unregistration(void) {
    TEST_BEGIN("TC-TM-008", "Callback Unregistration");

    // Register callback first
    TimerManager_RegisterCallback(TIMER_TMR1, test_timer_callback);

    // Unregister by passing NULL
    Status_E status = TimerManager_RegisterCallback(TIMER_TMR1, NULL);

    // Unregistration should succeed
    ASSERT_EQ(status, STATUS_SUCCESS);

    TEST_END();
}

/**
 * TC-TM-009: Timeout Detection
 */
static TEST_RESULT test_tm_009_timeout_detection(void) {
    TEST_BEGIN("TC-TM-009", "Timeout Detection");

    TimerManager_Start(TIMER_SPI_TIMEOUT);

    // Wait for timer to run
    test_delay_seconds(3);  // Wait 3 seconds

    // Check with short timeout (should timeout after 3 seconds)
    bool timed_out_short = TimerManager_HasTimedOut(TIMER_SPI_TIMEOUT, 2);
    ASSERT_TRUE(timed_out_short);

    // Check with very large timeout (should not timeout)
    bool timed_out_long = TimerManager_HasTimedOut(TIMER_SPI_TIMEOUT, 3600);
    ASSERT_FALSE(timed_out_long);

    TEST_END();
}

/**
 * TC-TM-010: Get Elapsed Seconds by Type
 */
static TEST_RESULT test_tm_010_get_elapsed_by_type(void) {
    TEST_BEGIN("TC-TM-010", "Get Elapsed Seconds by Type");

    TimerManager_Start(TIMER_TMR1);

    // Wait for timer to run
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed = TimerManager_GetElapsedSecondsByType(TIMER_TMR1);

    // Should have at least 1 second elapsed
    ASSERT(elapsed >= 1);

    TEST_END();
}

/**
 * TC-TM-011: Delay Timer
 */
static TEST_RESULT test_tm_011_delay_timer(void) {
    TEST_BEGIN("TC-TM-011", "Delay Timer");

    Status_E status = TimerManager_Start(TIMER_DELAY);

    ASSERT_EQ(status, STATUS_SUCCESS);

    // Wait for delay timer to run
    test_delay_seconds(2);  // Wait 2 seconds

    uint32_t elapsed = TimerManager_GetElapsedSecondsByType(TIMER_DELAY);

    // Should have at least 1 second elapsed
    ASSERT(elapsed >= 1);

    TEST_END();
}

/**
 * TC-TM-012: Invalid Timer Type
 */
static TEST_RESULT test_tm_012_invalid_timer(void) {
    TEST_BEGIN("TC-TM-012", "Invalid Timer Type");

    // Call with invalid type - should handle gracefully
    Status_E status = TimerManager_Start((TIMER_TYPE)999);

    // Should return error
    ASSERT_NE(status, STATUS_SUCCESS);

    TEST_END();
}

// Test case array
static const TEST_CASE timer_test_cases[] = {
    {"TC-TM-001", "Timer Initialization", test_tm_001_initialization, "TIMER", false},
    {"TC-TM-002", "TMR1 Start", test_tm_002_tmr1_start, "TIMER", false},
    {"TC-TM-003", "TMR1 Stop", test_tm_003_tmr1_stop, "TIMER", false},
    {"TC-TM-004", "SPI Timeout Timer", test_tm_004_spi_timeout, "TIMER", false},
    {"TC-TM-005", "Multiple Timer Support", test_tm_005_multiple_timers, "TIMER", false},
    {"TC-TM-006", "Counter Reset", test_tm_006_counter_reset, "TIMER", false},
    {"TC-TM-007", "Callback Registration", test_tm_007_callback_registration, "TIMER", false},
    {"TC-TM-008", "Callback Unregistration", test_tm_008_callback_unregistration, "TIMER", false},
    {"TC-TM-009", "Timeout Detection", test_tm_009_timeout_detection, "TIMER", false},
    {"TC-TM-010", "Get Elapsed Seconds by Type", test_tm_010_get_elapsed_by_type, "TIMER", false},
    {"TC-TM-011", "Delay Timer", test_tm_011_delay_timer, "TIMER", false},
    {"TC-TM-012", "Invalid Timer Type", test_tm_012_invalid_timer, "TIMER", false},
};

// Test suite definition
const TEST_SUITE timer_test_suite = {
    .suite_name = "Timer Manager Tests",
    .test_cases = timer_test_cases,
    .test_count = sizeof(timer_test_cases) / sizeof(TEST_CASE),
    .setup = timer_test_setup,
    .teardown = timer_test_teardown
};
