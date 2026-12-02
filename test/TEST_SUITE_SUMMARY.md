# Test Suite Summary

## Overview

An on-target unit test suite for the dsPIC33A Secure Debug implementation. The suite runs on the
dsPIC33AK256MPS306 and reports results over the UART. This document summarises what the suite
covers, how it is organised and the result of the latest run.

**Latest run on target: 59 tests, 59 passed, 0 failed, 0 skipped, 0 blocked, 235 assertions.**

---

## What Is In The Test Project

### 1. Test Case Documentation
**File**: `TEST_CASES.md`

Specifications for the unit tests (NVM, RNG, hash, signature, rate limiting, rate-limit flash
storage, timer, BKBUG) plus the integration, security, hardware, negative, performance and
end-to-end test cases that are specified but not automated.

### 2. Test Project Implementation
**Project**: `dspic33ak-secure-debug_test.X` (MPLAB X)

#### Test framework
- `framework/test_framework.h` - assertion macros, result codes and statistics
- `framework/test_framework.c` - suite runner and summary printer

#### Automated test suites (59 tests)
| File | Suite | Tests | Assertions |
|------|-------|------:|-----------:|
| `tests/test_nvm.c` | NVM (Non-Volatile Memory) Operations | 11 | 44 |
| `tests/test_rng.c` | Random Number Generation | 5 | 9 |
| `tests/test_hash.c` | SHA-384 Hash Generation | 7 | 7 |
| `tests/test_timer_manager.c` | Timer Manager | 12 | 25 |
| `tests/test_rate_limiting.c` | Authentication Rate Limiting | 10 | 18 |
| `tests/test_rate_limiting_storage.c` | Rate Limiting Flash Storage (power-glitch protection) | 14 | 132 |
| **Total** | | **59** | **235** |

#### Test runner
- `main.c` - initialises the device, runs the suites in order (NVM, RNG, hash, timer, rate
  limiting, rate-limit flash storage) and prints the summary.

#### Linker script
- `p33AK256MPS306.gld` - based on the 256 IRT script. The test image links the IRT sources and the
  tests together, so code is allowed from `0x800004` up to `0x83E000`, just below the IRT-owned
  rate-limit storage (FPR1: `0x83E000`-`0x83FFFF`). A build-time `ASSERT` fails the link if the
  code region ever reaches the storage pages.

---

## Test Coverage Summary

### Automated tests: 59 implemented, all passing on target

| Module | Tests | Status |
|--------|------:|--------|
| NVM Operations | 11 | ✅ Complete |
| Random Number Generation | 5 | ✅ Complete |
| Hash Generation (SHA-384) | 7 | ✅ Complete |
| Timer Manager | 12 | ✅ Complete |
| Rate Limiting | 10 | ✅ Complete |
| Rate Limiting Flash Storage | 14 | ✅ Complete |
| **TOTAL** | **59** | **✅ Pass** |

### Assertions: 235 total
- Functional verification
- Error handling and NULL pointer checks
- Full-range flash verification (every word of a write and of an erased page)
- Rate-limit storage checked directly from the slot contents in flash
- Fail-closed behaviour on corrupted slots

### Documented test cases
- 59 automated unit tests (implemented and passing)
- Further unit, integration, security, hardware, negative, performance and end-to-end cases are
  specified in `TEST_CASES.md` but are not automated.

---

## Key Features

### ✅ Runs on the target
- Tests run on the dsPIC33AK256MPS306 and use the real NVM controller, TRNG, hash engine, timer
  and rate-limiting code. There are no mocks.

### ✅ Test framework capabilities
- Lightweight and embedded-friendly, no external dependencies
- Colour-coded output (green = pass, red = fail, yellow = skip)
- Assertion macros: `ASSERT`, `ASSERT_EQ`, `ASSERT_NE`, `ASSERT_NULL`, `ASSERT_NOT_NULL`,
  `ASSERT_MEM_EQ`, `ASSERT_STR_EQ`, `ASSERT_TRUE`, `ASSERT_FALSE`
- Setup/teardown hooks per suite. The storage suite restores a clean, unlocked state after every
  test so a failing test cannot leave the device locked.
- Per-test and overall statistics

---

## Test Capabilities

### What Is Tested

✅ **NVM Operations**
- Page erase and word write success
- Hardware error and WREN flag handling
- Readback verification of all four words of a 128-bit write
- A page erase clears all 1024 words of the 4 KB page
- Multiple sequential operations
- Error code values (the new `STATUS_ERROR_NVM_VERIFY_FAILED` is appended at `0x24`; existing codes keep their values)

✅ **Random Number Generation**
- 256 bytes of random data
- Device ID retrieval and consistency
- 260-byte challenge (256 random + 4 device ID)
- Randomness quality

✅ **Hash Generation (SHA-384)**
- 48-byte hash, determinism, avalanche effect
- Zero-length input and NULL handling
- Context cleanup

✅ **Rate Limiting**
- Initial unlocked state, failed attempt tracking
- Lockout after the maximum attempts (3)
- Authentication blocking during lockout
- Counter reset on success

✅ **Rate Limiting Flash Storage (power-glitch protection)**
- First boot detection (erased slots give an unlocked, zero-attempt state)
- Magic word and version checks
- Save and load round-trip, lockout persistence, repeated lock/unlock cycles
- Ping-pong alternation, verified by reading both slots from flash after every save
- Sequence number rises by exactly one on each save
- Fail-closed when both slots are corrupt
- A single corrupt slot falls back to the older valid slot
- Erasing one slot leaves the other intact (each slot owns its own 4 KB page)
- Slot addresses (`0x83E000` and `0x83F000`), spacing and structure size

✅ **Timer Management**
- Initialisation, start/stop, multiple timers, timeout detection, callbacks, counter reset

---

## Known Gaps

- **Erased pair after provisioning.** If both slots are erased on a device that has already been
  provisioned, load treats that as first boot (unlocked). TC-RLS-001 documents this behaviour; there
  is no provisioning marker yet.
- **FPR1 write protection is not tested here.** The earlier `test_rate_limit_protection.c` (which
  checked that the application cannot write the slot pages) has been removed from the project. Those
  checks only make sense once the IRT has finished and the partition is locked (`PLCK = 1`,
  `DONE = 1`), which is not the state of this test image, where the IRT code and the tests run
  together and the slot pages are written on purpose. The protection settings themselves
  (`FPR1ST_START`/`FPR1END_END`) are fixed in `config_bits.c` and are not read back by any test.
- **CRC and slot validation are tested indirectly.** `CalculateCRC32` and `ValidateSlot` are
  `static` in the driver, so the tests exercise them through save and load (a flipped CRC bit is
  rejected, a good one is accepted) but have no known-vector test of the CRC itself.
- **A bad word deep inside an erased page** is not planted deliberately, so there is no test
  that `NVM_PageErase` returns `STATUS_ERROR_NVM_VERIFY_FAILED` for it.
- **Power loss during a save** is not simulated.

---

## Requirements

### Device testing
- MPLAB X IDE v6.35 or later
- XC-DSC compiler 3.31 (project setting)
- dsPIC33AK-MP DFP 1.4.260 (project setting)
- Debugger/programmer supported by the project (PKoB4 hybrid is configured)
- dsPIC33AK256MPS306 device
- Serial terminal to read the UART output

---

## How To Run

1. Open `dspic33ak-secure-debug_test.X` in MPLAB X.
2. Build the project. The build uses the project's own linker script, `p33AK256MPS306.gld`.
3. Program the device.
4. Open a serial terminal on the board's UART port and reset the device.
5. Read the results. The storage suite writes to the two rate-limit slot pages and the NVM suite
   writes to a test page at `0x838000`, so run it on a board that can be reprogrammed.

### Expected output (abbreviated)

```
================================================================================
         dsPIC33A Secure Debug Test Suite
================================================================================

>>> Test Suite: NVM (Non-Volatile Memory) Operations

[TC-NVM-001] Page Erase Success ... PASS (2 assertions)
...
[TC-NVM-011] Page Erase Clears Whole Page ... PASS (9 assertions)
>>> Test Suite Complete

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

---

## Adding New Tests

1. Add the test function to the relevant file in `tests/` (or a new file, added to the project).
2. Start the function with `TEST_BEGIN("TC-XXX-NNN", "Name");`, use the `ASSERT_*` macros, and end
   with `TEST_END();`. Each test must call `TEST_BEGIN` itself; the runner does not.
3. Add the test to the suite's `TEST_CASE` array.
4. If it is a new suite, declare it in `main.c` and add a `run_filtered_suite(...)` call.

```c
static TEST_RESULT test_new_001(void) {
    TEST_BEGIN("TC-NEW-001", "Description");
    ASSERT_EQ(actual, expected);
    TEST_END();
}
```

Tests that write flash should restore a known state in the suite's teardown.

---

## Documentation Structure

```
test/
├── TEST_CASES.md                 # Test case specifications
├── TEST_SUITE_SUMMARY.md         # This file (overview and latest result)
├── UnitTestCase_Report.md        # Captured output of an earlier run
│
└── dspic33ak-secure-debug_test.X/
    ├── main.c                    # Test runner
    ├── p33AK256MPS306.gld        # Linker script (code ends below the rate-limit storage)
    ├── framework/                # Test framework
    ├── tests/                    # 6 test files, 59 tests
    ├── irt/, rate_limiting/, ... # Sources under test (copies of the 256 project sources)
    └── README.md and other notes # Project documentation
```

---

## Test Statistics

| Metric | Value |
|--------|-------|
| Automated tests | 59 |
| Assertions | 235 |
| Passed | 59 |
| Failed | 0 |
| Skipped | 0 |
| Blocked | 0 |

---

## Summary

The suite verifies the NVM driver, the random-number and hash services, the timer manager, the
authentication rate limiter and, in particular, the flash storage that keeps the lockout state
across resets. The storage tests inspect the two slot pages directly, so they check that saves
alternate between the slots, that sequence numbers rise, that corruption fails closed and that the
two slots really are independent.

**Latest run on target:** 59 tests, 59 passed, 0 failed, 0 skipped, 235 assertions.
