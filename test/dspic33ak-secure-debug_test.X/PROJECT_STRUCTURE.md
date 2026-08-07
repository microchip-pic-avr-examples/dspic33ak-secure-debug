# dsPIC33A Secure Debug Test Project Structure

## Project Overview

The `dspic33ak-secure-debug_test.X` project is a comprehensive test suite for the dsPIC33AK256MPS306 Secure Debug (IRT) implementation. It contains 34 automated unit tests organized into 4 test suites with a lightweight, embedded-friendly test framework.

## Directory Layout

```
dspic33ak-secure-debug_test.X/
│
├── framework/                          # Test Framework (lightweight, reusable)
│   ├── test_framework.h               # Header: test structures, macros, assertions
│   └── test_framework.c               # Implementation: framework logic
│
├── tests/                             # Test Suites (34 automated tests)
│   ├── test_rng.c                    # Random Number Generation (5 tests)
│   ├── test_hash.c                   # SHA-384 Hash Generation (7 tests)
│   ├── test_rate_limiting.c          # Rate Limiting/Authentication (10 tests)
│   └── test_timer_manager.c          # Timer Management (12 tests)
│
├── test_main.c                        # Main test runner and entry point
│
├── TEST_FRAMEWORK_README.md           # Comprehensive framework documentation
├── PROJECT_STRUCTURE.md               # This file
├── QUICK_START.md                     # Quick start guide
└── TEST_CASES_REFERENCE.md            # Reference to TEST_CASES.md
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
- TC-RL-008: Timeout persistence
- TC-RL-009: Multiple failures increment
- TC-RL-010: Already locked error handling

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

### Main Files

#### `test_main.c` - Test Runner Entry Point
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
  - Exit code based on pass/fail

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

#### `TEST_CASES_REFERENCE.md`
- Reference to detailed TEST_CASES.md
- Link to comprehensive test case documentation
- Organized by category (unit, integration, security)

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
test_main() entry point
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
Return exit code (0 = all passed, 1 = failures)
```

## Test Statistics

### Current Implementation

| Category | Count |
|----------|-------|
| RNG Tests | 5 |
| Hash Tests | 7 |
| Rate Limiting Tests | 10 |
| Timer Tests | 12 |
| **Total** | **34** |

### Test Characteristics

| Aspect | Details |
|--------|---------|
| Framework Size | ~2 KB |
| Test Code Size | ~8 KB |
| Total Assertions | 87+ |
| Avg Assertions/Test | 2.5 |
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
    ├── Mock implementations (as needed)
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
- Verify test_main() is set as entry point
- Check build output for compilation errors

### Assertion Failures
- Add debug output to test
- Check mock function implementations
- Verify test assumptions

### Hanging Tests
- Check for infinite loops
- Verify timeout values in mocks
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
- Use hardware mocks for PC testing
- Reduce assertion count for critical tests
- Batch related tests in same suite

## Best Practices

1. **Test Independence**: Each test should run independently
2. **Clear Naming**: Use descriptive test names
3. **Setup/Teardown**: Use for common initialization
4. **Error Handling**: Test both success and failure paths
5. **Documentation**: Comment complex test logic
6. **Assertion Density**: Aim for 2-5 assertions per test
7. **Mock Usage**: Mock external dependencies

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
- `TEST_CASES.md` - Comprehensive test specifications (63 test cases total)
- `TEST_SUITE_SUMMARY.md` - Summary of test coverage
- `test_project/` - Reference implementation

## License

© 2026 Microchip Technology Inc. and its subsidiaries.
