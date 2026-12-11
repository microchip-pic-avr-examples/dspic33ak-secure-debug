# dsPIC33A Secure Debug Test Suite Report

Captured from an on-target run on the dsPIC33AK256MPS306 (test project `dspic33ak-secure-debug_test.X`).

---

## Test Configuration

| Parameter | Value |
|-----------|-------|
| Run Hardware Tests | YES |
| Run All Suites | YES |
| Verbose Output | YES |

---

## Test Suite: NVM (Non-Volatile Memory) Operations

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-NVM-001 | Page Erase Success | ✅ PASS | 2 |
| TC-NVM-002 | Page Erase Hardware Error Detection | ✅ PASS | 1 |
| TC-NVM-003 | Page Erase Verification Failure | ✅ PASS | 1 |
| TC-NVM-004 | Word Write Success | ✅ PASS | 6 |
| TC-NVM-005 | Word Write Hardware Error Detection | ✅ PASS | 1 |
| TC-NVM-006 | Word Write Verification Failure | ✅ PASS | 4 |
| TC-NVM-007 | WREN Flag Check on Erase | ✅ PASS | 1 |
| TC-NVM-008 | WREN Flag Check on Write | ✅ PASS | 1 |
| TC-NVM-009 | Multiple Sequential Operations | ✅ PASS | 11 |
| TC-NVM-010 | Error Code Validation | ✅ PASS | 7 |
| TC-NVM-011 | Page Erase Clears Whole Page | ✅ PASS | 9 |

**Suite Complete**

---

## Test Suite: Random Number Generation Tests

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-RNG-001 | Generate Valid Random Number | ✅ PASS | 2 |
| TC-RNG-002 | Null Pointer Validation | ✅ PASS | 1 |
| TC-RNG-003 | Device ID Retrieval | ✅ PASS | 3 |
| TC-RNG-004 | Random Number Transmission | ✅ PASS | 2 |
| TC-RNG-005 | Randomness Quality Test | ✅ PASS | 1 |

**Suite Complete**

---

## Test Suite: Hash Generation Tests (SHA-384)

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-HASH-001 | SHA-384 Hash Generation | ✅ PASS | 1 |
| TC-HASH-002 | Hash Determinism | ✅ PASS | 1 |
| TC-HASH-003 | Hash Changes With Input | ✅ PASS | 1 |
| TC-HASH-004 | Null Input Pointer | ✅ PASS | 1 |
| TC-HASH-005 | Null Output Pointer | ✅ PASS | 1 |
| TC-HASH-006 | Zero Length Input | ✅ PASS | 1 |
| TC-HASH-007 | Context Cleanup | ✅ PASS | 1 |

**Suite Complete**

---

## Test Suite: Timer Manager Tests

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-TM-001 | Timer Initialization | ✅ PASS | 2 |
| TC-TM-002 | TMR1 Start | ✅ PASS | 2 |
| TC-TM-003 | TMR1 Stop | ✅ PASS | 3 |
| TC-TM-004 | SPI Timeout Timer | ✅ PASS | 2 |
| TC-TM-005 | Multiple Timer Support | ✅ PASS | 4 |
| TC-TM-006 | Counter Reset | ✅ PASS | 3 |
| TC-TM-007 | Callback Registration | ✅ PASS | 2 |
| TC-TM-008 | Callback Unregistration | ✅ PASS | 1 |
| TC-TM-009 | Timeout Detection | ✅ PASS | 2 |
| TC-TM-010 | Get Elapsed Seconds by Type | ✅ PASS | 1 |
| TC-TM-011 | Delay Timer | ✅ PASS | 2 |
| TC-TM-012 | Invalid Timer Type | ✅ PASS | 1 |

**Suite Complete**

---

## Test Suite: Rate Limiting Tests

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-RL-001 | Initial State Check | ✅ PASS | 1 |
| TC-RL-002 | Record Single Failure | ✅ PASS | 2 |
| TC-RL-003 | Max Attempts Lockout | ✅ PASS | 2 |
| TC-RL-004 | Authentication During Lockout | ✅ PASS | 1 |
| TC-RL-005 | Successful Authentication Reset | ✅ PASS | 3 |
| TC-RL-006 | Get Seconds Until Unlock | ✅ PASS | 1 |
| TC-RL-007 | Null Pointer Validation | ✅ PASS | 3 |
| TC-RL-008 | Multiple Failure Increment | ✅ PASS | 2 |
| TC-RL-009 | Already Locked Error | ✅ PASS | 1 |
| TC-RL-010 | State Persistence | ✅ PASS | 2 |

**Suite Complete**

---

## Test Suite: Rate Limiting Flash Storage (Power-Glitch Protection)

| Test Case | Description | Result | Assertions |
|-----------|-------------|--------|------------|
| TC-RLS-001 | First Boot Detection | ✅ PASS | 8 |
| TC-RLS-002 | Magic Word Validation | ✅ PASS | 3 |
| TC-RLS-003 | Structure Version Check | ✅ PASS | 1 |
| TC-RLS-004 | Save and Load Round-Trip | ✅ PASS | 5 |
| TC-RLS-005 | Lockout State Persistence | ✅ PASS | 4 |
| TC-RLS-006 | Ping-Pong Slot Alternation | ✅ PASS | 28 |
| TC-RLS-007 | Sequence Number Increment | ✅ PASS | 14 |
| TC-RLS-008 | Fail-Closed on Corruption | ✅ PASS | 12 |
| TC-RLS-009 | Flash Address Validation | ✅ PASS | 6 |
| TC-RLS-010 | Structure Size Validation | ✅ PASS | 2 |
| TC-RLS-011 | Multiple Lock/Unlock Cycles | ✅ PASS | 30 |
| TC-RLS-012 | NVM Error Handling | ✅ PASS | 2 |
| TC-RLS-013 | Slot Pages Are Independent | ✅ PASS | 9 |
| TC-RLS-014 | Single Corrupt Slot Falls Back | ✅ PASS | 8 |

**Suite Complete**

---

## Test Summary

| Metric | Count |
|--------|-------|
| **Total Tests** | 59 |
| **Passed** | 59 ✅ |
| **Failed** | 0 ❌ |
| **Skipped** | 0 ⏭️ |
| **Blocked** | 0 🚫 |
| **Total Assertions** | 235 |

### ✅ ALL TESTS PASSED!

---

**Notes:**
- The summary counts each test once (the earlier report showed 112 because every test was counted twice).
- TC-RLS-001 now erases both slot pages itself, so it no longer needs manual preparation and runs on every pass.
- The rate-limit storage suite reads both slot pages (0x83E000 and 0x83F000) directly from flash after each save.
- The CRC mismatch warnings printed during TC-RLS-008 and TC-RLS-014 are expected: the tests flip a CRC bit on purpose to check fail-closed behaviour and fallback.
- All random number generation tests use the hardware TRNG (True Random Number Generator).
- The random data dumps from the earlier report are not repeated here.
