/*
 * Test Framework for dsPIC33A Secure Debug
 * Lightweight unit test framework for embedded systems
 */

#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// Test result codes
typedef enum {
    TEST_PASS = 0,
    TEST_FAIL = 1,
    TEST_SKIP = 2,
    TEST_BLOCKED = 3
} TEST_RESULT;

// Test statistics
typedef struct {
    uint32_t total;
    uint32_t passed;
    uint32_t failed;
    uint32_t skipped;
    uint32_t blocked;
    uint32_t current_test_assertions;
    uint32_t total_assertions;
    bool current_test_failed;
} TEST_STATS;

// Test case structure
typedef TEST_RESULT (*TEST_FUNC)(void);

typedef struct {
    const char *test_id;
    const char *test_name;
    TEST_FUNC test_func;
    const char *category;
    bool requires_hardware;
} TEST_CASE;

// Test suite structure
typedef struct {
    const char *suite_name;
    const TEST_CASE *test_cases;
    uint32_t test_count;
    void (*setup)(void);     // Optional setup before each test
    void (*teardown)(void);  // Optional teardown after each test
} TEST_SUITE;

// Global test statistics
extern TEST_STATS g_test_stats;

// ANSI color codes for terminal output
#define COLOR_RED     "\033[0;31m"
#define COLOR_GREEN   "\033[0;32m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_BLUE    "\033[0;34m"
#define COLOR_MAGENTA "\033[0;35m"
#define COLOR_CYAN    "\033[0;36m"
#define COLOR_RESET   "\033[0m"

// Macros for test framework
#define TEST_INIT() \
    do { \
        memset(&g_test_stats, 0, sizeof(TEST_STATS)); \
        printf("\r\n"); \
        printf("================================================================================\r\n"); \
        printf("         dsPIC33A Secure Debug Test Suite\r\n"); \
        printf("================================================================================\r\n"); \
    } while(0)

#define TEST_SUITE_START(name) \
    do { \
        printf("\r\n"); \
        printf(COLOR_CYAN ">>> Test Suite: %s\r\n" COLOR_RESET, name); \
    } while(0)

#define TEST_SUITE_END() \
    do { \
        printf(COLOR_CYAN ">>> Test Suite Complete\r\n" COLOR_RESET); \
    } while(0)

#define TEST_BEGIN(id, name) \
    do { \
        g_test_stats.total++; \
        g_test_stats.current_test_assertions = 0; \
        g_test_stats.current_test_failed = false; \
        printf("\r\n[%s] %s ... ", id, name); \
        fflush(stdout); \
    } while(0)

#define TEST_END() \
    do { \
        if (!g_test_stats.current_test_failed) { \
            g_test_stats.passed++; \
            printf(COLOR_GREEN "PASS" COLOR_RESET " (%lu assertions)\r\n", \
                   g_test_stats.current_test_assertions); \
            return TEST_PASS; \
        } else { \
            g_test_stats.failed++; \
            printf(COLOR_RED "FAIL" COLOR_RESET " (failed at assertion %lu)\r\n", \
                   g_test_stats.current_test_assertions); \
            return TEST_FAIL; \
        } \
    } while(0)

#define TEST_SKIP(reason) \
    do { \
        g_test_stats.skipped++; \
        printf(COLOR_YELLOW "SKIP" COLOR_RESET " - %s\r\n", reason); \
        return TEST_SKIP; \
    } while(0)

#define TEST_BLOCKED(reason) \
    do { \
        g_test_stats.blocked++; \
        printf(COLOR_MAGENTA "BLOCKED" COLOR_RESET " - %s\r\n", reason); \
        return TEST_BLOCKED; \
    } while(0)

// Assertion macros
#define ASSERT(condition) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if (!(condition)) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": %s\r\n", #condition); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_EQ(actual, expected) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((actual) != (expected)) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Expected %ld, got %ld\r\n", \
                   (long)(expected), (long)(actual)); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_NE(actual, not_expected) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((actual) == (not_expected)) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Value should not be %ld\r\n", \
                   (long)(not_expected)); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_NULL(ptr) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((ptr) != NULL) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Pointer should be NULL\r\n"); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_NOT_NULL(ptr) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((ptr) == NULL) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Pointer should not be NULL\r\n"); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_MEM_EQ(actual, expected, size) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if (memcmp(actual, expected, size) != 0) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Memory contents differ\r\n"); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_STR_EQ(actual, expected) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if (strcmp(actual, expected) != 0) { \
            printf("\r\n  " COLOR_RED "ASSERTION FAILED" COLOR_RESET ": Expected \"%s\", got \"%s\"\r\n", \
                   expected, actual); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define ASSERT_TRUE(condition) ASSERT(condition)
#define ASSERT_FALSE(condition) ASSERT(!(condition))

// Test summary
#define TEST_SUMMARY() \
    do { \
        printf("\r\n"); \
        printf("================================================================================\r\n"); \
        printf("                          TEST SUMMARY\r\n"); \
        printf("================================================================================\r\n"); \
        printf("Total Tests:      %lu\r\n", g_test_stats.total); \
        printf(COLOR_GREEN "Passed:           %lu\r\n" COLOR_RESET, g_test_stats.passed); \
        printf(COLOR_RED "Failed:           %lu\r\n" COLOR_RESET, g_test_stats.failed); \
        printf(COLOR_YELLOW "Skipped:          %lu\r\n" COLOR_RESET, g_test_stats.skipped); \
        printf(COLOR_MAGENTA "Blocked:          %lu\r\n" COLOR_RESET, g_test_stats.blocked); \
        printf("Total Assertions: %lu\r\n", g_test_stats.total_assertions); \
        if (g_test_stats.failed == 0 && g_test_stats.total > 0) { \
            printf("\r\n" COLOR_GREEN "ALL TESTS PASSED!\r\n" COLOR_RESET); \
        } else if (g_test_stats.failed > 0) { \
            printf("\r\n" COLOR_RED "SOME TESTS FAILED!\r\n" COLOR_RESET); \
        } \
        printf("================================================================================\r\n"); \
    } while(0)

// Function prototypes
void test_framework_init(void);
TEST_RESULT test_run_suite(const TEST_SUITE *suite);
TEST_RESULT test_run_single(const TEST_CASE *test);
void test_print_summary(void);

#ifdef __cplusplus
}
#endif

#endif /* TEST_FRAMEWORK_H */
