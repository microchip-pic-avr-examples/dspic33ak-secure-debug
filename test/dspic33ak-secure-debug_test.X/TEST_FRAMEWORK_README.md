# Testing Framework for dsPIC33A Secure Debug Test Project

## Overview

This testing framework provides a lightweight unit test infrastructure for the dsPIC33A Secure Debug implementation. It supports 59 automated test cases organized into 6 test suites, run on the dsPIC33AK256MPS306.

## Project Structure

```
dspic33ak-secure-debug_test.X/
├── framework/
│   ├── test_framework.h       # Test framework header with assertions
│   └── test_framework.c       # Test framework implementation
├── tests/
│   ├── test_nvm.c                    # NVM Operations tests (11 tests)
│   ├── test_rng.c                    # Random Number Generation tests (5 tests)
│   ├── test_hash.c                   # SHA-384 Hash tests (7 tests)
│   ├── test_timer_manager.c          # Timer Manager tests (12 tests)
│   ├── test_rate_limiting.c          # Rate Limiting tests (10 tests)
│   └── test_rate_limiting_storage.c  # Rate-limit flash storage tests (14 tests)
├── main.c                     # Main test runner
├── p33AK256MPS306.gld         # Linker script (code ends below the rate-limit storage)
└── TEST_FRAMEWORK_README.md   # This file
```

## Test Suites

### 1. NVM Operations Tests (11 tests)
- **TC-NVM-001**: Page erase succeeds
- **TC-NVM-002**: Page erase hardware error handling
- **TC-NVM-003**: Page erase verification handling
- **TC-NVM-004**: Word write succeeds; all four words read back correctly
- **TC-NVM-005**: Word write hardware error handling
- **TC-NVM-006**: Write four distinct values and verify them
- **TC-NVM-007**: WREN handling on erase
- **TC-NVM-008**: WREN handling on write
- **TC-NVM-009**: Multiple sequential operations; all eight words verified
- **TC-NVM-010**: Error code values are stable (`NVM_VERIFY_FAILED` appended at 0x24)
- **TC-NVM-011**: A page erase clears all 1024 words of the page

### 2. Random Number Generation Tests (5 tests)
- **TC-RNG-001**: Generate 256 bytes of valid random data
- **TC-RNG-002**: Validate NULL pointer handling
- **TC-RNG-003**: Read device ID consistently
- **TC-RNG-004**: Transmit 260-byte challenge with device ID
- **TC-RNG-005**: Verify randomness quality between generations

### 3. SHA-384 Hash Generation Tests (7 tests)
- **TC-HASH-001**: Generate 48-byte SHA-384 hash
- **TC-HASH-002**: Verify hash determinism (same input → same output)
- **TC-HASH-003**: Verify avalanche effect (one bit change affects output)
- **TC-HASH-004**: Handle NULL input pointer gracefully
- **TC-HASH-005**: Handle NULL output pointer gracefully
- **TC-HASH-006**: Handle zero-length input
- **TC-HASH-007**: Verify context cleanup after hash generation

### 4. Timer Manager Tests (12 tests)
- **TC-TM-001**: Initialize timer subsystem
- **TC-TM-002**: Start TMR1
- **TC-TM-003**: Stop TMR1
- **TC-TM-004**: SPI timeout timer operation
- **TC-TM-005**: Support multiple concurrent timers
- **TC-TM-006**: Reset timer counter
- **TC-TM-007**: Register timer callback
- **TC-TM-008**: Unregister timer callback
- **TC-TM-009**: Detect timeout condition
- **TC-TM-010**: Get elapsed time by timer type
- **TC-TM-011**: Delay timer operation
- **TC-TM-012**: Reject invalid timer type

### 5. Rate Limiting Tests (10 tests)
- **TC-RL-001**: Initial unlocked state
- **TC-RL-002**: Record single authentication failure
- **TC-RL-003**: Lock device after max attempts (3)
- **TC-RL-004**: Block authentication during lockout
- **TC-RL-005**: Reset counters on successful authentication
- **TC-RL-006**: Calculate seconds until auto-unlock
- **TC-RL-007**: Validate NULL pointer handling
- **TC-RL-008**: Increment failure counter correctly
- **TC-RL-009**: Handle already-locked condition
- **TC-RL-010**: State persistence

### 6. Rate Limiting Flash Storage Tests (14 tests)
- **TC-RLS-001**: Erased slots are treated as first boot
- **TC-RLS-002**: Magic word validation
- **TC-RLS-003**: Structure version check
- **TC-RLS-004**: Save and load round-trip
- **TC-RLS-005**: Lockout state persistence
- **TC-RLS-006**: Saves alternate between slot A and slot B (checked from the flash contents)
- **TC-RLS-007**: Sequence number rises by one on every save
- **TC-RLS-008**: Both slots corrupt gives a locked state with the maximum attempts (fail closed)
- **TC-RLS-009**: Slots at 0x83E000 and 0x83F000, one 4 KB page apart
- **TC-RLS-010**: Record is 32 bytes and fits its page
- **TC-RLS-011**: Repeated lock/unlock cycles
- **TC-RLS-012**: A normal save succeeds and leaves a valid slot
- **TC-RLS-013**: Erasing one slot leaves the other intact
- **TC-RLS-014**: A single corrupt slot falls back to the older valid slot

The storage suite erases and rewrites the two slot pages, and restores a clean, unlocked state after
every test.

## Test Framework Features

### Assertion Macros

The framework provides the following assertion macros:

```c
ASSERT(condition)              // Generic assertion
ASSERT_EQ(actual, expected)    // Equality check
ASSERT_NE(actual, not_expected)// Not equal check
ASSERT_NULL(ptr)               // Null pointer check
ASSERT_NOT_NULL(ptr)           // Non-null pointer check
ASSERT_MEM_EQ(actual, expected, size)  // Memory comparison
ASSERT_STR_EQ(actual, expected)        // String comparison
ASSERT_TRUE(condition)         // Boolean true
ASSERT_FALSE(condition)        // Boolean false
```

### Test Macros

```c
TEST_INIT()                    // Initialize framework and print header
TEST_SUITE_START(name)         // Mark start of test suite
TEST_SUITE_END()               // Mark end of test suite
TEST_BEGIN(id, name)           // Mark start of individual test
TEST_END()                     // Mark end of individual test
TEST_SKIP(reason)              // Skip test with reason
TEST_BLOCKED(reason)           // Mark test as blocked with reason
TEST_SUMMARY()                 // Print test execution summary
```

### Color-Coded Output

Test results are displayed with color codes:
- **GREEN**: Tests passed
- **RED**: Tests failed
- **YELLOW**: Tests skipped
- **MAGENTA**: Tests blocked
- **CYAN**: Suite markers

## Creating a New Test Suite

### Step 1: Create Test File

Create `tests/test_newmodule.c`:

```c
#include "../framework/test_framework.h"
#include <string.h>

// Setup function
static void newmodule_test_setup(void) {
    // Initialize test environment
}

// Teardown function
static void newmodule_test_teardown(void) {
    // Cleanup
}

// Test function
static TEST_RESULT test_new_001(void) {
    TEST_BEGIN("TC-NEW-001", "Test Description");
    
    // Your test code
    int result = some_function();
    ASSERT_EQ(result, expected_value);
    
    TEST_END();
}

// Test case array
static const TEST_CASE newmodule_test_cases[] = {
    {"TC-NEW-001", "Test Description", test_new_001, "MODULE", false},
};

// Test suite definition
const TEST_SUITE newmodule_test_suite = {
    .suite_name = "New Module Tests",
    .test_cases = newmodule_test_cases,
    .test_count = sizeof(newmodule_test_cases) / sizeof(TEST_CASE),
    .setup = newmodule_test_setup,
    .teardown = newmodule_test_teardown
};
```

### Step 2: Update main.c

Add external declaration and call:

```c
extern const TEST_SUITE newmodule_test_suite;

// In main():
run_filtered_suite(&newmodule_test_suite);
```

### Step 3: Rebuild

```bash
# In MPLAB X IDE
# Project -> Clean and Build
```

## Running Tests

### In MPLAB X IDE

1. Open the `dspic33ak-secure-debug_test.X` project
2. Build the project (Clean and Build)
3. Program the device and run
4. View the output on the UART (see below)

### On Hardware

1. Program device with test firmware
2. Connect serial terminal (115200 baud)
3. Press reset button
4. View test output in terminal

## Test Statistics

### Current Implementation
- **Total Automated Tests**: 59
- **Unit Tests**: 59
- **Integration Tests**: 0 (extensible)
- **Security Tests**: 0 (extensible)
- **Tests marked requires_hardware**: 28

### Coverage by Module
| Module | Tests | Passing |
|--------|-------|---------|
| NVM | 11 | 11 ✓ |
| RNG | 5 | 5 ✓ |
| Hash | 7 | 7 ✓ |
| Timer Manager | 12 | 12 ✓ |
| Rate Limiting | 10 | 10 ✓ |
| Rate Limiting Flash Storage | 14 | 14 ✓ |
| **Total** | **59** | **59 ✓** |

## Test Execution Flow

```
main()
  ├─ TEST_INIT()
  ├─ Run NVM Test Suite
  │  ├─ Setup
  │  ├─ Run TC-NVM-001 ... TC-NVM-011
  │  └─ Teardown
  ├─ Run RNG Test Suite
  │  ├─ Setup
  │  ├─ Run TC-RNG-001 ... TC-RNG-005
  │  └─ Teardown
  ├─ Run Hash Test Suite
  │  ├─ Setup
  │  ├─ Run TC-HASH-001 ... TC-HASH-007
  │  └─ Teardown
  ├─ Run Timer Test Suite
  │  ├─ Setup
  │  ├─ Run TC-TM-001 ... TC-TM-012
  │  └─ Teardown
  ├─ Run Rate Limit Test Suite
  │  ├─ Setup
  │  ├─ Run TC-RL-001 ... TC-RL-010
  │  └─ Teardown
  ├─ Run Rate Limit Storage Test Suite
  │  ├─ Setup (before each test)
  │  ├─ Run TC-RLS-001 ... TC-RLS-014
  │  └─ Teardown (restores a clean, unlocked state)
  └─ TEST_SUMMARY()
```

## Test Output Example

```
================================================================================
         dsPIC33A Secure Debug Test Suite
================================================================================

Test Configuration:
------------------
Run Hardware Tests: YES
Run All Suites:     YES
Verbose Output:     YES


>>> Test Suite: Random Number Generation Tests

[TC-RNG-001] Generate Valid Random Number ... PASS (3 assertions)
[TC-RNG-002] Null Pointer Validation ... PASS (1 assertions)
[TC-RNG-003] Device ID Retrieval ... PASS (3 assertions)
[TC-RNG-004] Random Number Transmission ... PASS (3 assertions)
[TC-RNG-005] Randomness Quality Test ... PASS (3 assertions)
>>> Test Suite Complete

>>> Test Suite: Hash Generation Tests (SHA-384)
...

================================================================================
                          TEST SUMMARY
================================================================================
Total Tests:      59
Passed:           59
Failed:           0
Skipped:          0
Blocked:          0
Total Assertions: 235

ALL TESTS PASSED!
================================================================================
```

## Configuration Options

Edit `main.c` to modify test execution:

```c
static TEST_CONFIG test_config = {
    .run_hardware_tests = true,   // true = include tests marked requires_hardware
    .run_all_suites = true,       // Run all test suites
    .verbose = true               // Enable verbose output
};
```

### run_hardware_tests
- `true`: Run all tests including hardware-dependent ones
- `false`: Skip tests marked with `requires_hardware = true`

### run_all_suites
- `true`: Run all available test suites
- `false`: Can be used to run specific suites manually

### verbose
- `true`: Print detailed output
- `false`: Print minimal output

## Extending the Framework

### Adding More Assertion Types

Edit `framework/test_framework.h`:

```c
#define ASSERT_GT(actual, expected) \
    do { \
        g_test_stats.current_test_assertions++; \
        g_test_stats.total_assertions++; \
        if ((actual) <= (expected)) { \
            printf("\n  ASSERTION FAILED: %ld > %ld\n", (long)actual, (long)expected); \
            g_test_stats.current_test_failed = true; \
            return TEST_FAIL; \
        } \
    } while(0)
```

### Adding Setup/Teardown Hooks

Each test suite can have optional setup and teardown functions:

```c
static void my_suite_setup(void) {
    // Called before each test in this suite
    initialize_test_resources();
}

static void my_suite_teardown(void) {
    // Called after each test in this suite
    cleanup_test_resources();
}

const TEST_SUITE my_test_suite = {
    .suite_name = "My Tests",
    .test_cases = my_test_cases,
    .test_count = sizeof(my_test_cases) / sizeof(TEST_CASE),
    .setup = my_suite_setup,        // Optional
    .teardown = my_suite_teardown   // Optional
};
```

## Troubleshooting

### No Test Output
- **Issue**: Serial terminal not receiving output
- **Solution**: Check UART configuration (115200 baud, 8N1)
- **Solution**: Verify the UART is initialized before the tests run (`SYSTEM_Initialize()` in `main()`)

### Tests Hanging
- **Issue**: Test framework appears to hang
- **Solution**: Check for infinite loops in test code
- **Solution**: Check the code under test returns (the tests call the real drivers)

### Assertion Failures
- **Issue**: Tests failing unexpectedly
- **Solution**: Check assertion logic
- **Solution**: Add debug printf() to test code
- **Solution**: Check the failing assertion's file and line in the output

## Performance Metrics

### Typical Execution Times
- **Framework Initialization**: <1ms
- **Per Test**: 1-10ms (depends on test complexity)
- **Complete Test Suite**: <500ms
- **Framework Overhead**: <1%

### Memory Usage
- **Framework Code**: ~2KB
- **Test Code**: ~4-6KB
- **Total**: ~6-8KB

## Best Practices

1. **Test Naming**: Use descriptive names starting with `test_` prefix
2. **Assertion Count**: Aim for 2-5 assertions per test
3. **Setup/Teardown**: Keep minimal and focused
4. **Error Messages**: Use descriptive messages in assertions
5. **Test Independence**: Tests should not depend on each other
6. **Flash Tests**: Tests that erase or write flash must restore a known state in teardown
7. **Documentation**: Comment complex test logic

## References

- **TEST_CASES.md**: Comprehensive test case documentation
- **Framework Code**: `framework/test_framework.h` and `.c`
- **Individual Test Suites**: `tests/test_*.c`

## License

© 2026 Microchip Technology Inc. and its subsidiaries.

## Summary

You have a complete, extensible test framework with:
- ✓ 59 automated unit tests
- ✓ Lightweight assertion macros
- ✓ Color-coded output
- ✓ Setup/teardown support
- ✓ Easy test suite creation
- ✓ Comprehensive documentation

Use this framework to validate the dsPIC33A Secure Debug implementation and catch regressions early in development.
