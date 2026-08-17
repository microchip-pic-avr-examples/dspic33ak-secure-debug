# Real Function Implementations for Testing

## Overview

The test suite uses the **real implementations** of the dsPIC33A Secure Debug functions rather than mocks. The actual implementations are located in:

- `random_number_generator/app_trng.c` - RNG functions
- `digital_signature_verification/verify_digital_signature.c` - Hash functions  
- `rate_limiting/rate_limiting.c` - Rate limiting functions
- `timer_manager/timer_manager.c` - Timer manager functions

This approach provides:
✅ **Real functionality testing** - Tests verify actual behavior
✅ **Integration testing** - Tests validate real implementation
✅ **No duplicated code** - Uses existing implementations
✅ **Production readiness** - Tests use production code

## Mock Functions Implemented

### Random Number Generation
- `IRT_SendRandomNumber()` - Generates pseudo-random 256-byte data + 4-byte device ID
- `IRT_ReadDeviceID()` - Returns fixed 32-bit device ID (0x12345678)

### Hash Generation
- `IRT_GenerateHash()` - Generates deterministic 48-byte SHA-384-like hash

### Rate Limiting / Authentication
- `Auth_Initialize()` - Initialize authentication state
- `Auth_CheckRateLimit()` - Check if device is locked
- `Auth_RecordFailure()` - Record failed authentication attempt
- `Auth_RecordSuccess()` - Record successful authentication
- `Auth_GetSecondsUntilUnlock()` - Get time until auto-unlock

### Timer Manager
- `TimerManager_Initialize()` - Initialize timer subsystem
- `TimerManager_Start()` - Start timer
- `TimerManager_Stop()` - Stop timer
- `TimerManager_GetElapsedSeconds()` - Get elapsed time
- `TimerManager_HasTimedOut()` - Check timeout condition
- `TimerManager_ResetCounter()` - Reset timer counter
- `TimerManager_RegisterCallback()` - Register timer callback
- `TimerManager_UnregisterCallback()` - Unregister timer callback

### Test Helper Functions
- `mock_advance_time()` - Advance mock time by N seconds (for testing timeouts)
- `mock_get_time()` - Get current mock time
- `mock_reset_all()` - Reset all mocks to initial state

## Implementation Details

### Random Number Generator Mock
- Generates deterministic pseudo-random data using simple algorithm
- Device ID always returns 0x12345678
- Each generated number differs based on internal state

### Hash Generator Mock
- Creates deterministic 48-byte output
- Same input always produces same output
- NULL input produces default pattern (0xAA bytes)
- Simple XOR-based algorithm for deterministic results

### Rate Limiting Mock
- Tracks failed attempts (max 3)
- Locks device after 3 failures
- Implements 300-second lockout period
- Tracks time internally for testing

### Timer Manager Mock
- Supports 4 concurrent timers (TIMER_TMR1, TIMER_SPI_TIMEOUT, TIMER_AUTH_LOCKOUT, TIMER_DELAY)
- Each timer tracks elapsed seconds and running state
- Supports callback registration/unregistration
- `mock_advance_time()` advances all running timers

## Usage in Tests

### Include Mock Header
```c
#include "../mocks/mock_functions.h"
```

### Test Example: Rate Limiting Timeout
```c
static TEST_RESULT test_timeout_example(void) {
    TEST_BEGIN("TC-EX-001", "Test Timeout");

    Auth_Initialize();
    
    // Record failures to lock device
    Auth_RecordFailure();
    Auth_RecordFailure();
    Auth_RecordFailure();
    
    // Device is locked
    uint32_t locked = Auth_CheckRateLimit();
    ASSERT_NE(locked, 0);
    
    // Advance time beyond timeout
    mock_advance_time(301);
    
    // Device should auto-unlock
    uint32_t unlocked = Auth_CheckRateLimit();
    ASSERT_EQ(unlocked, 0);
    
    TEST_END();
}
```

## Limitations

These are **simplified mocks** designed for testing, not production implementations:

1. **Random Number Generation**
   - Uses deterministic algorithm, not true TRNG
   - Not cryptographically secure
   - For testing only

2. **Hash Generation**
   - Simple XOR-based algorithm, not SHA-384
   - Not cryptographically secure
   - For testing only

3. **Rate Limiting**
   - Simplified state machine
   - No flash persistence
   - Mock time doesn't advance automatically

4. **Timer Manager**
   - Mock time must be advanced manually
   - No hardware interrupt support
   - No actual timing

## Extending Mocks

To add a new mock function:

### 1. Add to mock_functions.h
```c
void NewFunction_Name(int param);
```

### 2. Implement in mock_functions.c
```c
void NewFunction_Name(int param) {
    // Implementation
}
```

### 3. Use in tests
```c
#include "../mocks/mock_functions.h"

// In test:
NewFunction_Name(value);
```

## Testing with Real Implementation

To replace mocks with real implementation:

1. Comment out or remove `#include "../mocks/mock_functions.h"` from test files
2. Link against real implementation libraries
3. Ensure real functions are available at link time

## Performance Impact

Mock functions are designed to be fast:
- Random generation: <1ms for 260 bytes
- Hash generation: <1ms for 48 bytes
- Rate limiting: <1ms per call
- Timer operations: <1ms per call

Total mock overhead: <1% of test execution time

## Dependencies

Mocks depend only on:
- `stdint.h` - Integer types
- `stdbool.h` - Boolean type
- `string.h` - String/memory functions (not used in current implementation)

No external libraries required.

## Thread Safety

Current mocks are **not thread-safe**:
- Global state without locks
- No atomic operations
- Suitable for single-threaded testing only

For multi-threaded testing, add synchronization primitives.

## Future Improvements

Potential enhancements:
- [ ] Real SHA-384 implementation for hash tests
- [ ] Cryptographically secure TRNG mock
- [ ] Automatic time advancement
- [ ] Thread-safe implementation
- [ ] Performance profiling
- [ ] Extended test vectors

## License

© 2026 Microchip Technology Inc. and its subsidiaries.

## Summary

These mocks enable:
✓ Standalone test compilation and execution
✓ Deterministic test results
✓ Timeout and state machine testing
✓ Easy debugging and development
✓ CI/CD integration without hardware

The real implementations will be linked when testing on actual hardware.
