/**
 * @file test_rate_limit_protection.c
 * @brief Hardware protection verification tests for FPR1 rate limiting protection
 *
 * Test Suite: FPR1 Hardware Protection Verification
 * Tests verify that FPR1 (RTYPE=IRT) correctly protects rate limiting storage
 */

#include <xc.h>
#include "../framework/test_framework.h"
#include "../rate_limiting/rate_limiting.h"
#include "../rate_limiting/rate_limiting_storage.h"
#include <string.h>

// Helper macros for test framework compatibility
#define TEST_START()  /* No-op, using TEST_BEGIN in test runner */
#define TEST_END()    return g_test_stats.current_test_failed ? TEST_FAIL : TEST_PASS
#define TEST_ASSERT_EQUAL(expected, actual, msg) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((expected) != (actual)) { \
            printf("\r\n  ASSERTION FAILED: %s\r\n", msg); \
            printf("  Expected: %lu, Got: %lu\r\n", (unsigned long)(expected), (unsigned long)(actual)); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define TEST_ASSERT_SUCCESS(status, msg) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((status) != STATUS_SUCCESS) { \
            printf("\r\n  ASSERTION FAILED: %s\r\n", msg); \
            printf("  Status: 0x%04X\r\n", (unsigned int)(status)); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

#define TEST_ASSERT_ERROR(status, msg) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((status) == STATUS_SUCCESS) { \
            printf("\r\n  ASSERTION FAILED: %s\r\n", msg); \
            printf("  Expected error, but got SUCCESS\r\n"); \
            printf("  File: %s, Line: %d\r\n", __FILE__, __LINE__); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)

// ============================================================================
// Test Setup and Teardown
// ============================================================================

static AUTHENTICATION_STATE original_state;
static bool setup_completed = false;

/**
 * @brief Setup function - called before each test
 */
static void test_protection_setup(void)
{
    // Save original state for restoration
    RateLimit_LoadStateFromFlash(&original_state);
    setup_completed = true;
}

/**
 * @brief Teardown function - called after each test
 */
static void test_protection_teardown(void)
{
    // Note: We cannot restore state here because writes are blocked
    // in application context (PLCK=1)
    setup_completed = false;
}

// ============================================================================
// Test Cases
// ============================================================================

/**
 * @brief Test 1: Verify PLCK bit is set (IRT partition locked)
 */
TEST_RESULT test_plck_bit_locked(void)
{
    TEST_START();

    // Read IRTCTRL register
    uint16_t irtctrl = IRTCTRL;
    uint8_t plck = (irtctrl & _IRTCTRL_PLCK_MASK) >> _IRTCTRL_PLCK_POSITION;

    printf("\r\n  IRTCTRL: 0x%04X\r\n", irtctrl);
    printf("\r\n  PLCK bit: %u\r\n", plck);

    // PLCK should be 1 (locked) when running in application context
    TEST_ASSERT_EQUAL(1, plck, "PLCK bit should be 1 (locked)");

    TEST_END();
}

/**
 * @brief Test 2: Verify DONE bit is set (IRT completed)
 */
TEST_RESULT test_done_bit_set(void)
{
    TEST_START();

    uint16_t irtctrl = IRTCTRL;
    uint8_t done = (irtctrl & _IRTCTRL_DONE_MASK) >> _IRTCTRL_DONE_POSITION;

    printf("\r\n  DONE bit: %u\r\n", done);

    // DONE should be 1 if IRT completed successfully
    TEST_ASSERT_EQUAL(1, done, "DONE bit should be 1 (IRT completed)");

    TEST_END();
}

/**
 * @brief Test 3: Verify application CAN read rate limiting storage
 */
TEST_RESULT test_application_can_read(void)
{
    TEST_START();

    AUTHENTICATION_STATE state;
    Status_E status = RateLimit_LoadStateFromFlash(&state);

    printf("\r\n  Read status: 0x%04X\r\n", status);
    printf("\r\n  Failed attempts: %u\r\n", state.failedAttempts);
    printf("\r\n  Locked: %u\r\n", state.locked);

    // Read should succeed (FPR1.RD = ON)
    TEST_ASSERT_SUCCESS(status, "Application should be able to read rate limiting storage");

    TEST_END();
}

/**
 * @brief Test 4: Verify application CANNOT write rate limiting storage
 */
TEST_RESULT test_application_cannot_write(void)
{
    TEST_START();

    // Try to write a fake state (attack scenario)
    AUTHENTICATION_STATE fake_state = {0};
    fake_state.failedAttempts = 0;  // Try to reset counter
    fake_state.locked = 0;           // Try to unlock

    // Clear previous errors
    NVMCONbits.WRERR = 0;

    printf("\r\n  Attempting write to 0x%08lX...\r\n",
           (unsigned long)RATE_LIMIT_FLASH_ADDRESS);

    // Attempt write - should FAIL
    Status_E status = RateLimit_SaveStateToFlash(&fake_state);

    printf("\r\n  Write status: 0x%04X\r\n", status);
    printf("\r\n  NVMCON.WRERR: %u\r\n", NVMCONbits.WRERR);
    printf("\r\n  NVMCON.WREC: 0x%X\r\n", NVMCONbits.WREC);

    // Write should fail (FPR1.RTYPE=IRT + PLCK=1 blocks write)
    TEST_ASSERT_ERROR(status, "Application write should be blocked");

    TEST_END();
}

/**
 * @brief Test 5: Verify NVM error code indicates security violation
 */
TEST_RESULT test_security_violation_error_code(void)
{
    TEST_START();

    // Try to write (will fail)
    AUTHENTICATION_STATE fake_state = {0};
    NVMCONbits.WRERR = 0;  // Clear previous

    RateLimit_SaveStateToFlash(&fake_state);

    printf("\r\n  NVMCON.WRERR: %u\r\n", NVMCONbits.WRERR);
    printf("\r\n  NVMCON.WREC: 0x%X\r\n", NVMCONbits.WREC);

    // Should have write error flag set
    TEST_ASSERT_EQUAL(1, NVMCONbits.WRERR, "WRERR flag should be set");

    // Error code should be 0x02 (security access control violation)
    TEST_ASSERT_EQUAL(0x02, NVMCONbits.WREC,
                      "WREC should be 0x02 (security violation)");

    TEST_END();
}

/**
 * @brief Test 6: Verify flash contents unchanged after blocked write
 */
TEST_RESULT test_flash_contents_unchanged(void)
{
    TEST_START();

    // Read current state
    AUTHENTICATION_STATE before;
    Status_E status = RateLimit_LoadStateFromFlash(&before);
    TEST_ASSERT_SUCCESS(status, "Pre-test read failed");

    printf("\r\n  Before: attempts=%u, locked=%u\r\n",
           before.failedAttempts, before.locked);

    // Try to write different values
    AUTHENTICATION_STATE fake = {0};
    fake.failedAttempts = 99;
    fake.locked = 1;

    RateLimit_SaveStateToFlash(&fake);  // Should fail

    // Read again
    AUTHENTICATION_STATE after;
    status = RateLimit_LoadStateFromFlash(&after);
    TEST_ASSERT_SUCCESS(status, "Post-test read failed");

    printf("\r\n  After:  attempts=%u, locked=%u\r\n",
           after.failedAttempts, after.locked);

    // Values should be unchanged
    TEST_ASSERT_EQUAL(before.failedAttempts, after.failedAttempts,
                      "Failed attempts should be unchanged");
    TEST_ASSERT_EQUAL(before.locked, after.locked,
                      "Locked status should be unchanged");

    TEST_END();
}

/**
 * @brief Test 7: Verify FPR1 configuration registers
 */
TEST_RESULT test_fpr1_configuration(void)
{
    TEST_START();

    // Read FPR1 control register
    uint32_t pr1ctrl = PR1CTRL;

    printf("\r\n  PR1CTRL: 0x%08lX\r\n", (unsigned long)pr1ctrl);

    // Extract fields
    uint8_t rdis = (pr1ctrl >> 0) & 0x01;
    uint8_t ex = (pr1ctrl >> 4) & 0x01;
    uint8_t rd = (pr1ctrl >> 5) & 0x01;
    uint8_t wr = (pr1ctrl >> 6) & 0x01;
    uint8_t rtype = (pr1ctrl >> 8) & 0x03;

    printf("\r\n  RDIS:  %u (should be 0 = enabled)\r\n", rdis);
    printf("\r\n  EX:    %u (should be 0 = no execute)\r\n", ex);
    printf("\r\n  RD:    %u (should be 1 = read allowed)\r\n", rd);
    printf("\r\n  WR:    %u (should be 1 = write permission)\r\n", wr);
    printf("\r\n  RTYPE: %u (should be 1 = IRT)\r\n", rtype);

    // Verify configuration
    TEST_ASSERT_EQUAL(0, rdis, "RDIS should be 0 (protection enabled)");
    TEST_ASSERT_EQUAL(0, ex, "EX should be 0 (no execute)");
    TEST_ASSERT_EQUAL(1, rd, "RD should be 1 (read allowed)");
    TEST_ASSERT_EQUAL(1, wr, "WR should be 1 (write permission bit set)");
    TEST_ASSERT_EQUAL(1, rtype, "RTYPE should be 1 (IRT type)");

    // Verify address range (0x3F for 256KB device: 0x83F000-0x83FFFF)
    uint32_t pr1st = PR1ST;
    uint32_t pr1end = PR1END;

    uint32_t start_offset = (pr1st >> 12) & 0x7FF;
    uint32_t end_offset = (pr1end >> 12) & 0x7FF;

    printf("\r\n  PR1ST offset:  0x%lX (should be 0x3F)\r\n",
           (unsigned long)start_offset);
    printf("\r\n  PR1END offset: 0x%lX (should be 0x3F)\r\n",
           (unsigned long)end_offset);

    TEST_ASSERT_EQUAL(0x3F, start_offset, "Start offset should be 0x3F (256KB device)");
    TEST_ASSERT_EQUAL(0x3F, end_offset, "End offset should be 0x3F (256KB device)");

    TEST_END();
}

/**
 * @brief Test 8: Verify rate limiting storage is at correct address
 */
TEST_RESULT test_storage_address(void)
{
    TEST_START();

    // dsPIC33AK256MPS306 uses 0x83FD00 (different from 512KB device's 0x87F000)
    uint32_t expected_addr = 0x83FD00;
    uint32_t actual_addr = RATE_LIMIT_FLASH_ADDRESS;

    printf("\r\n  Expected address: 0x%08lX\r\n", (unsigned long)expected_addr);
    printf("\r\n  Actual address:   0x%08lX\r\n", (unsigned long)actual_addr);

    TEST_ASSERT_EQUAL(expected_addr, actual_addr,
                      "Rate limiting storage should be at 0x83FD00 (256KB device)");

    TEST_END();
}

// ============================================================================
// Test Suite Definition
// ============================================================================

static const TEST_CASE test_cases[] = {
    {
        .test_name = "PLCK bit is locked",
        .test_func = test_plck_bit_locked,
        .requires_hardware = true
    },
    {
        .test_name = "DONE bit is set",
        .test_func = test_done_bit_set,
        .requires_hardware = true
    },
    {
        .test_name = "Application can READ",
        .test_func = test_application_can_read,
        .requires_hardware = true
    },
    {
        .test_name = "Application CANNOT WRITE",
        .test_func = test_application_cannot_write,
        .requires_hardware = true
    },
    {
        .test_name = "Security violation error code",
        .test_func = test_security_violation_error_code,
        .requires_hardware = true
    },
    {
        .test_name = "Flash contents unchanged",
        .test_func = test_flash_contents_unchanged,
        .requires_hardware = true
    },
    {
        .test_name = "FPR1 configuration correct",
        .test_func = test_fpr1_configuration,
        .requires_hardware = true
    },
    {
        .test_name = "Storage address correct",
        .test_func = test_storage_address,
        .requires_hardware = false
    }
};

const TEST_SUITE rate_limit_protection_test_suite = {
    .suite_name = "Rate Limiting Hardware Protection",
    .test_cases = test_cases,
    .test_count = sizeof(test_cases) / sizeof(TEST_CASE),
    .setup = test_protection_setup,
    .teardown = test_protection_teardown
};
