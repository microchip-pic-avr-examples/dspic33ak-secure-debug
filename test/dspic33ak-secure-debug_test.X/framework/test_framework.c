/*
 * Test Framework Implementation
 */

#include "test_framework.h"

// Global test statistics
TEST_STATS g_test_stats = {0};

/**
 * @brief Initialize test framework
 */
void test_framework_init(void) {
    memset(&g_test_stats, 0, sizeof(TEST_STATS));
    printf("\n");
    printf("================================================================================\n");
    printf("         dsPIC33A Secure Debug Test Suite\n");
    printf("================================================================================\n");
}

/**
 * @brief Run a single test case
 */
TEST_RESULT test_run_single(const TEST_CASE *test) {
    if (test == NULL || test->test_func == NULL) {
        return TEST_BLOCKED;
    }

    // Each test function calls TEST_BEGIN() itself (it prints the banner and
    // counts the test), so the runner must not call it again or every test is
    // counted and printed twice.
    TEST_RESULT result = test->test_func();

    return result;
}

/**
 * @brief Run a test suite
 */
TEST_RESULT test_run_suite(const TEST_SUITE *suite) {
    if (suite == NULL || suite->test_cases == NULL) {
        return TEST_BLOCKED;
    }

    TEST_SUITE_START(suite->suite_name);

    for (uint32_t i = 0; i < suite->test_count; i++) {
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

    return TEST_PASS;
}

/**
 * @brief Print test summary
 */
void test_print_summary(void) {
    TEST_SUMMARY();
}
