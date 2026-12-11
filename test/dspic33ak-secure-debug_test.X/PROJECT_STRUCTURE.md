# dsPIC33A Secure Debug Test Project Structure

## Project Overview

The `dspic33ak-secure-debug_test.X` project is a test suite for the dsPIC33AK256MPS306 Secure Debug (IRT) implementation. It contains 59 automated unit tests organized into 6 test suites with a lightweight, embedded-friendly test framework. The tests run on the device and use the real drivers.

## Directory Layout

```
dspic33ak-secure-debug_test.X/
│
├── framework/                          # Test Framework (lightweight, reusable)
│   ├── test_framework.h               # Header: test structures, macros, assertions
│   └── test_framework.c               # Implementation: framework logic
│
├── tests/                             # Test Suites (59 automated tests)
│   ├── test_nvm.c                    # NVM Operations (11 tests)
│   ├── test_rng.c                    # Random Number Generation (5 tests)
│   ├── test_hash.c                   # SHA-384 Hash Generation (7 tests)
│   ├── test_timer_manager.c          # Timer Management (12 tests)
│   ├── test_rate_limiting.c          # Rate Limiting/Authentication (10 tests)
│   └── test_rate_limiting_storage.c  # Rate-limit flash storage (14 tests)
│
├── main.c                             # Main test runner and entry point
├── p33AK256MPS306.gld                 # Linker script (code ends below the rate-limit storage)
│
├── TEST_FRAMEWORK_README.md           # Framework documentation
├── PROJECT_STRUCTURE.md               # This file
├── QUICK_START.md                     # Quick start guide
├── TESTING_OVERVIEW.md                # Overview
└── IMPLEMENTATION_SUMMARY.md          # Implementation summary
```

## File Descriptions

### Framework Files

#### `framework/test_framework.h`
- Defines test structures: `TEST_RESULT`, `TEST_CASE`, `TEST_SUITE`, `TEST_STATS`
- Assertion macros: `ASSERT()`, `ASSERT_EQ()`, `ASSERT_NE()`, `ASSERT_NULL()`, etc.
- Test control macros: `TEST_INIT()`, `TEST_BEGIN()`, `TEST_END()`, etc.
- ANSI color codes for terminal output
- 250+ lines of header definitions

#### `framework/test_framework.c`
- Implementation of framework functions
- `test_framework_init()`: Initialize framework
- `test_run_single()`: Run individual test
- `test_run_suite()`: Run complete test suite
- `test_print_summary()`: Print test statistics
- Global statistics tracking: `g_test_stats`

### Test Suite Files

#### `tests/test_nvm.c` - NVM Operations Tests
**11 Tests:**
- TC-NVM-001: Page erase success
- TC-NVM-002: Page erase hardware error detection
- TC-NVM-003: Page erase verification failure
- TC-NVM-004: Word write success (all four words verified)
- TC-NVM-005: Word write hardware error detection
- TC-NVM-006: Word write verification (four distinct values)
- TC-NVM-007: WREN flag check on erase
- TC-NVM-008: WREN flag check on write
- TC-NVM-009: Multiple sequential operations (all eight words verified)
- TC-NVM-010: Error code validation (`STATUS_ERROR_NVM_VERIFY_FAILED` is 0x24)
- TC-NVM-011: Page erase clears all 1024 words of the page

**Functions Tested:**
- `NVM_PageErase()` - Erase a 4 KB page and verify it
- `NVM_WordWrite()` - Write 128 bits and verify all four words

**Note:** erases and writes a test page at `0x838000`.

#### `tests/test_rng.c` - Random Number Generation Tests
**5 Tests:**
- TC-RNG-001: Generate valid random data (256 bytes)
- TC-RNG-002: Null pointer validation
- TC-RNG-003: Device ID retrieval and consistency
- TC-RNG-004: Random number transmission (256 + 4 device ID bytes)
- TC-RNG-005: Randomness quality between generations

**Functions Tested:**
- `IRT_SendRandomNumber()` - Generate and send random challenge
- `IRT_ReadDeviceID()` - Read device ID

#### `tests/test_hash.c` - SHA-384 Hash Generation Tests
**7 Tests:**
- TC-HASH-001: Generate 48-byte SHA-384 hash
- TC-HASH-002: Hash determinism (same input → same output)
- TC-HASH-003: Avalanche effect (input change affects output)
- TC-HASH-004: Null input pointer handling
- TC-HASH-005: Null output pointer handling
- TC-HASH-006: Zero-length input handling
- TC-HASH-007: Context cleanup after hash generation

**Functions Tested:**
- `IRT_GenerateHash()` - Generate SHA-384 hash of input data

**Test Vectors:**
- Known test patterns for input validation
- 260-byte input (challenge size)

#### `tests/test_rate_limiting.c` - Rate Limiting Tests
**10 Tests:**
- TC-RL-001: Initial unlocked state
- TC-RL-002: Record single failure
- TC-RL-003: Lock device after max attempts (3)
- TC-RL-004: Block auth during lockout
- TC-RL-005: Reset counters on success
- TC-RL-006: Calculate seconds until unlock
- TC-RL-007: Null pointer validation
- TC-RL-008: Multiple failures increment
- TC-RL-009: Already locked error handling
- TC-RL-010: State persistence

**Functions Tested:**
- `Auth_Initialize()` - Initialize authentication state
- `Auth_CheckRateLimit()` - Check if device is locked
- `Auth_RecordFailure()` - Record failed attempt
- `Auth_RecordSuccess()` - Record successful attempt
- `Auth_GetSecondsUntilUnlock()` - Get time remaining in lockout

#### `tests/test_timer_manager.c` - Timer Manager Tests
**12 Tests:**
- TC-TM-001: Timer initialization
- TC-TM-002: Start TMR1
- TC-TM-003: Stop TMR1
- TC-TM-004: SPI timeout timer
- TC-TM-005: Multiple timer support
- TC-TM-006: Counter reset
- TC-TM-007: Callback registration
- TC-TM-008: Callback unregistration
- TC-TM-009: Timeout detection
- TC-TM-010: Get elapsed seconds
- TC-TM-011: Delay timer
- TC-TM-012: Invalid timer handling

**Functions Tested:**
- `TimerManager_Initialize()` - Initialize timer subsystem
- `TimerManager_Start()` - Start timer
- `TimerManager_Stop()` - Stop timer
- `TimerManager_GetElapsedSeconds()` - Get elapsed time
- `TimerManager_HasTimedOut()` - Check timeout condition
- `TimerManager_ResetCounter()` - Reset timer counter
- `TimerManager_RegisterCallback()` - Register callback
- `TimerManager_UnregisterCallback()` - Unregister callback

#### `tests/test_rate_limiting_storage.c` - Rate Limit Flash Storage Tests
**14 Tests:**
- TC-RLS-001: First boot detection (erased slots give an unlocked state)
- TC-RLS-002: Magic word validation
- TC-RLS-003: Structure version check
- TC-RLS-004: Save and load round-trip
- TC-RLS-005: Lockout state persistence
- TC-RLS-006: Ping-pong slot alternation (both slots read from flash after each save)
- TC-RLS-007: Sequence number increment (rises by one per save)
- TC-RLS-008: Fail-closed on corruption (both slots corrupt)
- TC-RLS-009: Flash address validation (0x83E000 and 0x83F000, one 4 KB page apart)
- TC-RLS-010: Structure size validation
- TC-RLS-011: Multiple lock/unlock cycles
- TC-RLS-012: NVM error handling
- TC-RLS-013: Slot pages are independent
- TC-RLS-014: A single corrupt slot falls back to the older slot

**Functions Tested:**
- `RateLimit_SaveStateToFlash()` - Save state to the older slot (ping-pong)
- `RateLimit_LoadStateFromFlash()` - Load the newest valid slot, or fail closed

**Note:** erases and rewrites both slot pages; the suite's teardown restores a clean, unlocked state after every test.

### Main Files

#### `main.c` - Test Runner Entry Point
- **Purpose**: Main entry point for test execution
- **Functions**:
  - `main()`: Initialize framework and run all test suites
  - `print_test_config()`: Display test configuration
  - `should_run_test()`: Filter tests based on configuration
  - `run_filtered_suite()`: Run suite with test filtering
- **Features**:
  - Configuration options for test filtering
  - Setup/teardown support
  - Color-coded output
  - Test summary generation
  - Halts in an infinite loop after printing the summary (no exit code)

### Documentation Files

#### `TEST_FRAMEWORK_README.md`
- Comprehensive framework documentation
- Test suite descriptions
- Assertion macro reference
- Creating new test suites
- Running tests
- Configuration options
- Troubleshooting guide

#### `QUICK_START.md`
- Quick start guide for developers
- Basic usage examples
- Common test patterns
- Adding tests to existing suite
- Running tests in MPLAB X

#### `PROJECT_STRUCTURE.md`
- This file
- Directory layout explanation
- File descriptions
- Key concepts

#### `TESTING_OVERVIEW.md` and `IMPLEMENTATION_SUMMARY.md`
- Overview of the suites, statistics and how to run them
- Implementation notes for the framework and the test project

## Key Concepts

### Test Framework
- **Lightweight**: Minimal overhead, suitable for embedded systems
- **No Dependencies**: Uses only standard C library
- **Reusable**: Can be used in other projects
- **Extensible**: Easy to add new assertion types

### Test Suite Structure
```c
const TEST_SUITE my_suite = {
    .suite_name = "Suite Name",
    .test_cases = test_cases_array,
    .test_count = number_of_tests,
    .setup = setup_function,      // Optional
    .teardown = teardown_function // Optional
};
```

### Test Function Pattern
```c
static TEST_RESULT test_function_name(void) {
    TEST_BEGIN("TC-XXX-001", "Test Description");
    
    // Test code here
    ASSERT_EQ(actual, expected);
    
    TEST_END();
}
```

## Test Execution Flow

```
Application Start
    ↓
main() entry point
    ↓
TEST_INIT() - Initialize statistics, print header
    ↓
For each test suite:
    ├─ TEST_SUITE_START() - Print suite name
    ├─ For each test:
    │  ├─ suite.setup() (if defined)
    │  ├─ test_run_single() - Execute test
    │  ├─ suite.teardown() (if defined)
    │  └─ Update statistics
    └─ TEST_SUITE_END() - Print suite completion
    ↓
TEST_SUMMARY() - Print statistics and results
    ↓
Halt (while (1)); the result is read from the UART output
```

## Test Statistics

### Current Implementation

| Category | Count |
|----------|-------|
| NVM Tests | 11 |
| RNG Tests | 5 |
| Hash Tests | 7 |
| Timer Tests | 12 |
| Rate Limiting Tests | 10 |
| Rate Limit Storage Tests | 14 |
| **Total** | **59** |

### Test Characteristics

| Aspect | Details |
|--------|---------|
| Framework Size | ~2 KB |
| Test Code Size | ~8 KB |
| Total Assertions | 235 |
| Avg Assertions/Test | 4.0 |
| Execution Time | <500ms |
| Memory Usage | <20 KB |

## Integration with Main Project

The test project can be integrated with the main secure debug project:

```
Main Project
    ↓
dspic33ak-secure-debug.X
    ├── Include files (.h)
    ├── Source files (.c)
    └── Common definitions

Test Project
    ↓
dspic33ak-secure-debug_test.X
    ├── Framework (reusable)
    ├── Test suites
    ├── Copies of the sources under test
    └── Main test runner
```

## Adding New Tests

### 1. Add test function in existing suite
```c
static TEST_RESULT test_xxx_001(void) {
    TEST_BEGIN("TC-XXX-001", "Test Description");
    // Test code
    TEST_END();
}
```

### 2. Add to test case array
```c
static const TEST_CASE xxx_test_cases[] = {
    // ... existing tests ...
    {"TC-XXX-001", "Test Description", test_xxx_001, "CATEGORY", false},
};
```

### 3. Rebuild and run
- Project → Clean and Build (F7)
- Run (F6)

## Troubleshooting

### Tests Not Running
- Check UART configuration (115200 baud)
- Verify the project builds with its own linker script (`p33AK256MPS306.gld`)
- Check build output for compilation errors

### Assertion Failures
- Add debug output to test
- Check the code under test (the tests use the real drivers)
- Verify test assumptions

### Hanging Tests
- Check for infinite loops
- Verify timeout values in the code under test
- Add watchdog timeout

## Performance Considerations

### Execution Time
- Framework overhead: <1%
- Per-test overhead: <1ms
- Total suite execution: <500ms

### Memory Usage
- Framework code: ~2 KB
- Test code: ~8 KB
- Runtime data: <5 KB
- Total: <20 KB

### Optimization Tips
- Tests marked `requires_hardware` can be skipped with `run_hardware_tests = false` in `main.c`
- Reduce assertion count for critical tests
- Batch related tests in same suite

## Best Practices

1. **Test Independence**: Each test should run independently
2. **Clear Naming**: Use descriptive test names
3. **Setup/Teardown**: Use for common initialization
4. **Error Handling**: Test both success and failure paths
5. **Documentation**: Comment complex test logic
6. **Assertion Density**: Aim for 2-5 assertions per test
7. **Flash Tests**: Tests that erase or write flash must restore a known state in teardown

## Future Extensions

- Integration test suite
- Security test suite
- Performance benchmark suite
- Hardware validation tests
- Code coverage reporting
- CI/CD integration
- HTML test reports

## References

- **TEST_CASES.md**: Detailed test case specifications
- **TEST_FRAMEWORK_README.md**: Framework documentation
- **QUICK_START.md**: Getting started guide
- **Framework Source**: `framework/test_*.c`

## Related Files

In the parent directory:
- `TEST_CASES.md` - Test case specifications
- `TEST_SUITE_SUMMARY.md` - Summary of test coverage
- `UnitTestCase_Report.md` - Latest on-target results

## License

© 2026 Microchip Technology Inc. and its subsidiaries.
