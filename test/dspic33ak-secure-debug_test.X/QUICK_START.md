# Quick Start Guide - Testing Framework

## Getting Started in 5 Minutes

### Option 1: Run Tests in MPLAB X IDE

1. **Open the project**
   - File → Open Project → Select `dspic33ak-secure-debug_test.X`

2. **Build the project**
   - Right-click project → Clean and Build
   - Or press Ctrl+Shift+B

3. **Run the tests**
   - Right-click project → Run
   - Or press F6

4. **View results**
   - Output appears in the Console window
   - Look for green "PASS" or red "FAIL" markers

### Option 2: Program Device and Run Tests

1. **Build hex file**
   - Right-click project → Build
   - Hex file: `dspic33ak-secure-debug_test.X/dist/default/production/dspic33ak-secure-debug_test.X.hex`

2. **Program device**
   - Connect PICkit 5 to target
   - Use MPLAB IPE or IDE to program hex file
   - Target: dsPIC33AK256MPS306

3. **Connect serial terminal**
   - Terminal: Tera Term, PuTTY, or similar
   - Baud: 115200
   - Data: 8 bits, No parity, 1 stop bit

4. **Run tests**
   - Press device reset button
   - Test output appears in terminal

> **Note:** the NVM and rate-limit storage suites erase and rewrite flash on purpose (a test page at
> `0x838000` and the two rate-limit slot pages at `0x83E000` and `0x83F000`). Run them on a board you
> are happy to reprogram. The storage suite restores a clean, unlocked state after every test.

## Test Output Format

### Success Example
```
[TC-RNG-001] Generate Valid Random Number ... PASS (3 assertions)
[TC-RNG-002] Null Pointer Validation ... PASS (1 assertions)
```

### Failure Example
```
[TC-HASH-001] SHA-384 Hash Generation ... FAIL (failed at assertion 2)
  ASSERTION FAILED: Memory contents differ
  File: tests/test_hash.c, Line: 45
```

### Complete Summary
```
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

## Common Tasks

### Add a New Test to Existing Suite

**Example: Add test to RNG suite**

1. Open `tests/test_rng.c`

2. Add test function at end (before test case array):
```c
static TEST_RESULT test_rng_006_new_test(void) {
    TEST_BEGIN("TC-RNG-006", "My New Test");
    
    // Your test code here
    int result = some_function();
    ASSERT_EQ(result, expected_value);
    
    TEST_END();
}
```

3. Add to test case array:
```c
static const TEST_CASE rng_test_cases[] = {
    {"TC-RNG-001", "Generate Valid Random Number", test_rng_001_generate_valid_random, "RNG", true},
    // ... existing tests ...
    {"TC-RNG-006", "My New Test", test_rng_006_new_test, "RNG", false},  // Add this line
};
```

4. Rebuild and run

### Create New Test Suite

**Example: Create digital signature tests**

1. Create `tests/test_signature.c`:
```c
#include "../framework/test_framework.h"

static TEST_RESULT test_sig_001(void) {
    TEST_BEGIN("TC-SIG-001", "Signature Verification");
    // Test code
    TEST_END();
}

static const TEST_CASE sig_test_cases[] = {
    {"TC-SIG-001", "Signature Verification", test_sig_001, "SIGNATURE", true},
};

const TEST_SUITE sig_test_suite = {
    .suite_name = "Digital Signature Tests",
    .test_cases = sig_test_cases,
    .test_count = sizeof(sig_test_cases) / sizeof(TEST_CASE),
    .setup = NULL,
    .teardown = NULL
};
```

2. Update `main.c`:
```c
// Add declaration at top
extern const TEST_SUITE sig_test_suite;

// Add to main():
run_filtered_suite(&sig_test_suite);
```

3. Rebuild and run

### Run Hardware Tests (default)

Edit `main.c`:
```c
static TEST_CONFIG test_config = {
    .run_hardware_tests = true,   // Include tests marked requires_hardware
    .run_all_suites = true,
    .verbose = true
};
```

### Skip Hardware Tests

Edit `main.c`:
```c
static TEST_CONFIG test_config = {
    .run_hardware_tests = false,  // Skip tests marked requires_hardware
    .run_all_suites = true,
    .verbose = true
};
```

### Use Specific Assertions

**Equality check:**
```c
ASSERT_EQ(actual_value, expected_value);
```

**Inequality check:**
```c
ASSERT_NE(actual_value, unexpected_value);
```

**Pointer checks:**
```c
ASSERT_NULL(ptr);           // ptr must be NULL
ASSERT_NOT_NULL(ptr);       // ptr must not be NULL
```

**Memory comparison:**
```c
ASSERT_MEM_EQ(buffer1, buffer2, size);
```

**String comparison:**
```c
ASSERT_STR_EQ(actual_str, expected_str);
```

**Boolean checks:**
```c
ASSERT_TRUE(condition);
ASSERT_FALSE(condition);
```

**Generic assertion:**
```c
ASSERT(condition);  // condition must be true
```

## Test Suites Overview

### Random Number Generation (5 tests)
- Location: `tests/test_rng.c`
- Tests: TC-RNG-001 through TC-RNG-005
- Focus: RNG functionality, device ID, randomness quality

### Hash Generation (7 tests)
- Location: `tests/test_hash.c`
- Tests: TC-HASH-001 through TC-HASH-007
- Focus: SHA-384 hash, determinism, input validation

### Rate Limiting (10 tests)
- Location: `tests/test_rate_limiting.c`
- Tests: TC-RL-001 through TC-RL-010
- Focus: Authentication lockout, failure tracking, timeout

### Timer Manager (12 tests)
- Location: `tests/test_timer_manager.c`
- Tests: TC-TM-001 through TC-TM-012
- Focus: Timer control, multiple timers, callbacks

## Troubleshooting

### Problem: No test output
**Solution:**
- Check UART is initialized (baud 115200)
- Verify serial terminal is connected
- Press device reset if needed
- Check IDE console window is visible

### Problem: Tests fail with "File not found"
**Solution:**
- Verify include paths in project properties
- Check file paths in test files are correct
- Rebuild project (Clean and Build)

### Problem: Build error "undefined reference to test_rng_test_suite"
**Solution:**
- Ensure test file (.c) is in project build list
- Right-click project → Properties → Compilation
- Check all test files are included

### Problem: Some tests marked as BLOCKED
**Solution:**
- Blocked usually means the test could not be run (for example a NULL test entry)
- Tests marked `requires_hardware` are filtered out when `run_hardware_tests = false`
- The suite runs on the target and uses the real drivers; there are no mocks

## Next Steps

1. **Review TEST_CASES.md** for comprehensive test specification
2. **Read TEST_FRAMEWORK_README.md** for detailed documentation
3. **Examine test examples** in `tests/test_rng.c`
4. **Add your own tests** following the patterns
5. **Monitor test output** during development

## Key Files to Remember

| File | Purpose |
|------|---------|
| `main.c` | Test runner entry point |
| `p33AK256MPS306.gld` | Linker script (code ends below the rate-limit storage) |
| `framework/test_framework.h` | Framework header with macros |
| `tests/test_nvm.c` | NVM operation tests |
| `tests/test_rng.c` | Random number generation tests |
| `tests/test_hash.c` | Hash generation tests |
| `tests/test_timer_manager.c` | Timer manager tests |
| `tests/test_rate_limiting.c` | Rate limiting tests |
| `tests/test_rate_limiting_storage.c` | Rate-limit flash storage tests |

## Common Assertions Cheat Sheet

```c
// Comparison
ASSERT_EQ(a, b);              // a == b
ASSERT_NE(a, b);              // a != b
ASSERT(a > b);                // Generic comparison

// Pointers
ASSERT_NULL(p);               // p == NULL
ASSERT_NOT_NULL(p);           // p != NULL

// Memory
ASSERT_MEM_EQ(m1, m2, size);  // Compare memory blocks
ASSERT_STR_EQ(s1, s2);        // Compare strings

// Boolean
ASSERT_TRUE(cond);            // condition is true
ASSERT_FALSE(cond);           // condition is false

// Generic
ASSERT(cond);                 // condition must be true
```

## Test Naming Convention

- Test ID: `TC-[MODULE]-[NUMBER]`
  - Example: `TC-RNG-001`, `TC-HASH-007`
- Module codes: RNG, HASH, RL, TM, SIG, INT, etc.
- Number: Zero-padded 3-digit number (001, 002, etc.)

## Tips & Tricks

1. **Quick validation**: Skip the tests that need hardware by setting `run_hardware_tests = false`
2. **Debug single test**: Comment out other tests, run one at a time
3. **Performance testing**: Add timing code in setup/teardown
4. **Tracing**: Add printf() calls in the code under test to trace what a test exercises
5. **Assertion coverage**: Aim for 2-5 assertions per test

## Support & Documentation

- **TEST_FRAMEWORK_README.md**: Complete framework reference
- **PROJECT_STRUCTURE.md**: Detailed project layout
- **TEST_CASES.md**: All test specifications
- **tests/test_*.c**: Working code examples

## Contact & Questions

For issues or questions about the test framework:
1. Check TEST_FRAMEWORK_README.md
2. Review example test in tests/
3. Check MPLAB X build output for errors
4. Verify device connection and UART settings

---

**You're ready to start testing!** 🚀

Build your project and watch the tests run.
