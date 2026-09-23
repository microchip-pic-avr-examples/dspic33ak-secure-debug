/*
 * Main Test Runner for dsPIC33A Secure Debug
 *
 * This test runner executes all test suites and reports results
 */

#include <stdio.h>
#include <stdbool.h>
#include <xc.h>
#include "common.h"
#include "framework/test_framework.h"
#include "mcc_generated_files/system/system.h"
#include "irt/irt.h"
#include "mcc_generated_files/timer/tmr1.h"
#include "mcc_generated_files/uart/uart1.h"

// External test suite declarations
extern const TEST_SUITE rng_test_suite;
extern const TEST_SUITE hash_test_suite;
extern const TEST_SUITE rate_limit_test_suite;
extern const TEST_SUITE rate_limit_storage_test_suite;
extern const TEST_SUITE timer_test_suite;
extern const TEST_SUITE nvm_test_suite;
extern const TEST_SUITE irt_reserved_test_suite;

// Configuration for test execution
typedef struct {
    bool run_hardware_tests;  // Set to false to skip tests requiring hardware
    bool run_all_suites;      // Set to false to run specific suites only
    bool verbose;             // Enable verbose output
} TEST_CONFIG;

// Test configuration - modify as needed
static TEST_CONFIG test_config = {
    .run_hardware_tests = true,   // Set to false for PC-based testing
    .run_all_suites = true,
    .verbose = true
};

/**
 * @brief Print test configuration
 */
static void print_test_config(void) {
    printf("\r\n");
    printf("\r\nTest Configuration:\n");
    printf("\r\n------------------\n");
    printf("\r\nRun Hardware Tests: %s\n", test_config.run_hardware_tests ? "YES" : "NO");
    printf("\r\nRun All Suites:     %s\n", test_config.run_all_suites ? "YES" : "NO");
    printf("\r\nVerbose Output:     %s\n", test_config.verbose ? "YES" : "NO");
    printf("\r\n");
}

/**
 * @brief Filter test cases based on configuration
 */
static bool should_run_test(const TEST_CASE *test) {
    if (!test_config.run_hardware_tests && test->requires_hardware) {
        return false;
    }
    return true;
}

/**
 * @brief Run filtered test suite
 */
static TEST_RESULT run_filtered_suite(const TEST_SUITE *suite) {
    if (suite == NULL) {
        return TEST_BLOCKED;
    }

    TEST_SUITE_START(suite->suite_name);

    for (uint32_t i = 0; i < suite->test_count; i++) {
        // Check if test should run based on config
        if (!should_run_test(&suite->test_cases[i])) {
            continue;
        }

        // Run setup if provided
        if (suite->setup != NULL) {
            suite->setup();
        }

        // Run test
        test_run_single(&suite->test_cases[i]);

        // Run teardown if provided
        if (suite->teardown != NULL) {
            suite->teardown();
        }
    }

    TEST_SUITE_END();

    printf("\r\n[DEBUG] Suite complete\r\n");
    fflush(stdout);

    return TEST_PASS;
}


/**
 * @brief Main test runner
 */
int main(void) {
    SYSTEM_Initialize();

    printf("\r\n[MAIN] Running test suites\r\n\r\n");

    // Initialize test framework
    TEST_INIT();

    // Print configuration
    print_test_config();

    // Run test suites (excluding hardware protection tests)
    if (test_config.run_all_suites) {
        run_filtered_suite(&nvm_test_suite);
        run_filtered_suite(&rng_test_suite);
        run_filtered_suite(&hash_test_suite);
        run_filtered_suite(&timer_test_suite);
        run_filtered_suite(&rate_limit_test_suite);
        run_filtered_suite(&rate_limit_storage_test_suite);
    }

    printf("\r\n[DEBUG] Back in main(), about to print summary\r\n");

    // Print summary
    TEST_SUMMARY();

    // Halt execution
    while (1);

    return 0;
}
