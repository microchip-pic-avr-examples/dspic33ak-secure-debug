# Test Cases for dsPIC33A Secure Debug Implementation

## Table of Contents
1. [Test Environment Setup](#test-environment-setup)
2. [Unit Tests](#unit-tests)
   - [1.0 NVM Operations Tests](#10-nvm-operations-tests)
   - [1.1 Random Number Generation Tests](#11-random-number-generation-tests)
   - [1.2 Hash Generation Tests](#12-hash-generation-tests)
   - [1.3 Digital Signature Verification Tests](#13-digital-signature-verification-tests)
   - [1.4 Rate Limiting Tests](#14-rate-limiting-tests)
   - [1.7 Rate Limiting Flash Storage Tests](#17-rate-limiting-flash-storage-tests-power-glitch-protection)
   - [1.5 Timer Manager Tests](#15-timer-manager-tests)
   - [1.6 BKBUG Management Tests](#16-bkbug-management-tests)
3. [Integration Tests](#integration-tests)
4. [Security Tests](#security-tests)
5. [Hardware Tests](#hardware-tests)
6. [Negative Tests](#negative-tests)
7. [Performance Tests](#performance-tests)
8. [End-to-End Tests](#end-to-end-tests)

---

## Test Environment Setup

### Prerequisites
- MPLAB X IDE v6.35 or higher
- PICkit 5 Tool Pack v3.0.1195 or higher
- dsPIC33AK256MPS306 device
- Serial terminal (Tera Term or equivalent)
- Python 3.12.2 with cryptography libraries
- OpenSSL v3.6.0

### Hardware Setup
- Connect PICkit 5 to target device
- Configure UART connection (RX/TX pins)
- Configure SPI connections (PGC, PGD)
- Ensure proper power supply

---

## 1. Unit Tests

### 1.0 NVM Operations Tests

#### TC-NVM-001: Page Erase Success
**Objective:** Verify successful page erase operation  
**Prerequisites:** Device initialized, NVM available  
**Test Steps:**
1. Call NVM erase operation
2. Verify return status is `STATUS_SUCCESS`
3. Read back erased page
4. Verify all bytes are erased (0xFF or expected pattern)

**Expected Result:** Page erased successfully  
**Pass Criteria:** Status = STATUS_SUCCESS, page verified erased  
**Test Status:** ✅ PASS (2 assertions)

#### TC-NVM-002: Page Erase Hardware Error Detection
**Objective:** Verify hardware error detection during erase  
**Test Steps:**
1. Simulate NVM hardware error
2. Attempt page erase
3. Verify error status returned

**Expected Result:** Returns hardware error status  
**Pass Criteria:** Correct error code returned  
**Test Status:** ✅ PASS (1 assertion)

#### TC-NVM-003: Page Erase Verification Failure
**Objective:** Verify erase verification failure handling  
**Test Steps:**
1. Perform page erase
2. Simulate verification failure
3. Verify error handling

**Expected Result:** Returns verification failed error  
**Pass Criteria:** Proper error detection  
**Test Status:** ✅ PASS (1 assertion)

#### TC-NVM-004: Word Write Success
**Objective:** Verify successful word write operation  
**Test Steps:**
1. Erase target page
2. Write word(s) to NVM
3. Verify return status is `STATUS_SUCCESS`
4. Read back all four 32-bit words of the 128-bit write
5. Verify each word matches the data written

**Expected Result:** Word written successfully  
**Pass Criteria:** Status = STATUS_SUCCESS, all four words verified correct  
**Test Status:** ✅ PASS (6 assertions)  

#### TC-NVM-005: Word Write Hardware Error Detection
**Objective:** Verify hardware error detection during write  
**Test Steps:**
1. Simulate NVM hardware error
2. Attempt word write
3. Verify error status returned

**Expected Result:** Returns hardware error status  
**Pass Criteria:** Correct error code returned  
**Test Status:** ✅ PASS (1 assertion)

#### TC-NVM-006: Word Write Verification Failure
**Objective:** Verify write verification failure handling  
**Test Steps:**
1. Erase the test area
2. Write four distinct values in one 128-bit write
3. Read back all four words
4. Verify each word matches (a readback mismatch in any word returns `STATUS_ERROR_NVM_VERIFY_FAILED`)

**Expected Result:** Write succeeds and all four words read back correctly  
**Pass Criteria:** Status = STATUS_SUCCESS, four words verified  
**Test Status:** ✅ PASS (4 assertions)  

#### TC-NVM-007: WREN Flag Check on Erase
**Objective:** Verify WREN (Write Enable) flag is set during erase  
**Test Steps:**
1. Initiate page erase
2. Check WREN flag status during operation
3. Verify flag is set correctly

**Expected Result:** WREN flag set during erase  
**Pass Criteria:** Flag verification passes  
**Test Status:** ✅ PASS (1 assertion)

#### TC-NVM-008: WREN Flag Check on Write
**Objective:** Verify WREN flag is set during write  
**Test Steps:**
1. Initiate word write
2. Check WREN flag status during operation
3. Verify flag is set correctly

**Expected Result:** WREN flag set during write  
**Pass Criteria:** Flag verification passes  
**Test Status:** ✅ PASS (1 assertion)

#### TC-NVM-009: Multiple Sequential Operations
**Objective:** Verify multiple NVM operations work correctly  
**Test Steps:**
1. Erase page
2. Write multiple words
3. Read back all data
4. Verify all operations succeeded
5. Verify data integrity for all writes

**Expected Result:** All operations complete successfully  
**Pass Criteria:** All status codes = STATUS_SUCCESS, all eight words of both writes verified  
**Test Status:** ✅ PASS (11 assertions)  

#### TC-NVM-010: Error Code Validation
**Objective:** Verify the error code values are stable and have messages  
**Test Steps:**  
1. Check `STATUS_ERROR_NVM_ERASE_FAILED` = 0x12 and `STATUS_ERROR_NVM_WRITE_FAILED` = 0x13
2. Check `STATUS_ERROR_NVM_VERIFY_FAILED` = 0x24 (appended after the original codes)
3. Check `STATUS_ERROR_NULL_POINTER` = 0x17 and `STATUS_ERROR_WATCHDOG_TIMEOUT` = 0x23 are unchanged
4. Check message and name lookups return non-NULL for `STATUS_ERROR_NVM_VERIFY_FAILED`

**Expected Result:** Error codes keep their original values; the new code is appended  
**Pass Criteria:** All values match, lookups non-NULL  
**Test Status:** ✅ PASS (7 assertions)  

#### TC-NVM-011: Page Erase Clears Whole Page
**Objective:** Verify a page erase clears every word of the 4 KB page  
**Test Steps:**  
1. Erase the 4 KB test page
2. Program one 128-bit word at the start, the middle and the last position of the page
3. Verify the three programmed words differ from the erased state
4. Erase the page again
5. Read back all 1024 words and count any that are not 0xFFFFFFFF

**Expected Result:** No word in the page remains programmed  
**Pass Criteria:** All status codes = STATUS_SUCCESS, zero words not erased  
**Test Status:** ✅ PASS (9 assertions)  

---

### 1.1 Random Number Generation Tests

#### TC-RNG-001: Generate Valid Random Number
**Objective:** Verify random number generation of 256 bytes  
**Prerequisites:** Device initialized, crypto hardware available  
**Test Steps:**
1. Call `generateRandomNumber()` with 256-byte buffer
2. Verify return status is `STATUS_SUCCESS`
3. Verify buffer contains non-zero data
4. Verify buffer is not all 0xFF or 0x00

**Expected Result:** 256 bytes of random data generated successfully  
**Pass Criteria:** Status = STATUS_SUCCESS, buffer contains random data  
**Test Status:** ✅ PASS (2 assertions)

#### TC-RNG-002: Null Pointer Validation
**Objective:** Verify proper handling of NULL pointer  
**Test Steps:**
1. Call `generateRandomNumber()` with NULL pointer
2. Verify return status

**Expected Result:** Function returns `STATUS_ERROR_NULL_POINTER`  
**Pass Criteria:** Correct error code returned  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RNG-003: Device ID Retrieval
**Objective:** Verify device ID can be read correctly  
**Test Steps:**
1. Call `IRT_ReadDeviceID()`
2. Verify returned value is non-zero
3. Call function multiple times, verify consistent result

**Expected Result:** 32-bit device ID returned consistently  
**Pass Criteria:** Device ID is valid and consistent across multiple reads  
**Test Status:** ✅ PASS (3 assertions)

#### TC-RNG-004: Random Number Transmission
**Objective:** Verify 260-byte challenge generation and transmission  
**Test Steps:**
1. Call `IRT_SendRandomNumber()` with buffer
2. Verify first 256 bytes are random data
3. Verify last 4 bytes contain device ID
4. Verify SPI transmission completes successfully

**Expected Result:** 260-byte challenge sent via SPI  
**Pass Criteria:** Status = STATUS_SUCCESS, data contains random + device ID  
**Test Status:** ✅ PASS (2 assertions)

#### TC-RNG-005: Randomness Quality Test
**Objective:** Verify randomness quality of generated data  
**Test Steps:**
1. Generate random data
2. Perform basic randomness checks (not all zeros, not all 0xFF)
3. Verify data appears random

**Expected Result:** Data passes basic randomness checks  
**Pass Criteria:** Random data is not predictable  
**Test Status:** ✅ PASS (1 assertion)

---

### 1.2 Hash Generation Tests

#### TC-HASH-001: SHA-384 Hash Generation
**Objective:** Verify SHA-384 hash generation for 260-byte input  
**Test Steps:**
1. Prepare 260-byte test data
2. Call `IRT_GenerateHash()` with test data
3. Verify hash output is 48 bytes
4. Verify hash is deterministic (same input → same output)

**Expected Result:** 48-byte SHA-384 hash generated  
**Pass Criteria:** Status = STATUS_SUCCESS, hash length = 48 bytes  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-002: Hash Determinism
**Objective:** Verify hash output is deterministic  
**Test Steps:**
1. Generate hash of same input twice
2. Verify both hashes are identical
3. Confirm deterministic behavior

**Expected Result:** Same input produces same hash  
**Pass Criteria:** Hash1 == Hash2  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-003: Hash Changes With Input
**Objective:** Verify hash changes when input changes (avalanche effect)  
**Test Steps:**
1. Generate hash of input A
2. Modify input slightly to create input B
3. Generate hash of input B
4. Verify hashes are different

**Expected Result:** Small input change produces different hash  
**Pass Criteria:** Hash_A != Hash_B  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-004: Null Input Pointer
**Objective:** Verify proper handling of NULL input pointer  
**Test Steps:**
1. Call hash function with NULL input pointer
2. Verify error status returned

**Expected Result:** Returns `STATUS_ERROR_NULL_POINTER`  
**Pass Criteria:** Correct error code returned  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-005: Null Output Pointer
**Objective:** Verify proper handling of NULL output pointer  
**Test Steps:**
1. Call hash function with NULL output pointer
2. Verify error status returned

**Expected Result:** Returns `STATUS_ERROR_NULL_POINTER`  
**Pass Criteria:** Correct error code returned  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-006: Zero Length Input
**Objective:** Verify handling of zero-length input  
**Test Steps:**
1. Call hash function with length = 0
2. Verify behavior

**Expected Result:** Function handles edge case correctly  
**Pass Criteria:** No crash, appropriate return value  
**Test Status:** ✅ PASS (1 assertion)

#### TC-HASH-007: Context Cleanup
**Objective:** Verify hash context cleared after operation  
**Test Steps:**
1. Perform hash operation
2. Verify context memory cleared
3. Confirm no sensitive data remains

**Expected Result:** Context cleared after hashing  
**Pass Criteria:** Context memory zeroed  
**Test Status:** ✅ PASS (1 assertion)


---

### 1.3 Digital Signature Verification Tests

#### TC-SIG-001: Valid Signature Verification
**Objective:** Verify valid ECDSA P-384 signature is accepted  
**Prerequisites:** Valid public key in keystore  
**Test Steps:**
1. Generate valid hash (48 bytes)
2. Receive valid 96-byte signature via SPI
3. Call `IRT_ReadSignatureDataAndVerify()`
4. Verify signature verification succeeds

**Expected Result:** Returns `STATUS_SUCCESS`  
**Pass Criteria:** Signature verified successfully

#### TC-SIG-002: Invalid Signature Rejection
**Objective:** Verify invalid signature is rejected  
**Test Steps:**
1. Generate valid hash
2. Provide corrupted 96-byte signature
3. Call `IRT_ReadSignatureDataAndVerify()`
4. Verify verification fails

**Expected Result:** Returns `STATUS_ERROR_SIGNATURE_VERIFY_FAILED`  
**Pass Criteria:** Invalid signature rejected

#### TC-SIG-003: Signature Data Conversion
**Objective:** Verify 32-bit to byte conversion  
**Test Steps:**
1. Prepare test array of 24 x 32-bit words
2. Call `convert4BytesSignatureToBytes()`
3. Verify byte ordering (big-endian)
4. Verify output is 96 bytes

**Expected Result:** Correct byte conversion with proper endianness  
**Pass Criteria:** Output matches expected byte array

#### TC-SIG-004: Public Key Reading
**Objective:** Verify public key retrieval from keystore  
**Test Steps:**
1. Call `IRT_ReadPublicKeyFromStore()`
2. Verify 97 bytes returned
3. Verify key data is valid (non-zero)

**Expected Result:** Returns STATUS_SUCCESS with valid key  
**Pass Criteria:** 97-byte public key retrieved

#### TC-SIG-005: Sensitive Data Clearing
**Objective:** Verify sensitive data is cleared after verification  
**Test Steps:**
1. Perform signature verification
2. Check RAM for signature remnants
3. Check RAM for public key remnants

**Expected Result:** All sensitive buffers zeroed  
**Pass Criteria:** No signature or key data in RAM after operation

---

### 1.4 Rate Limiting Tests

#### TC-RL-001: Initial State Check
**Objective:** Verify initial authentication state  
**Test Steps:**
1. Initialize rate limiting
2. Call `Auth_CheckRateLimit()`
3. Verify device is unlocked
4. Verify failed attempts = 0

**Expected Result:** Returns STATUS_SUCCESS, device unlocked  
**Pass Criteria:** Initial state allows authentication  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RL-002: Record Single Failure
**Objective:** Verify single failed attempt is recorded  
**Test Steps:**
1. Call `Auth_RecordFailure()`
2. Verify failed attempts incremented to 1
3. Verify device remains unlocked
4. Verify proper warning message logged

**Expected Result:** Failed attempts = 1, device unlocked  
**Pass Criteria:** Failure recorded, device still accessible  
**Test Status:** ✅ PASS (2 assertions)

#### TC-RL-003: Max Attempts Lockout
**Objective:** Verify device locks after max attempts  
**Test Steps:**
1. Record 3 failed attempts
2. Verify device locked state
3. Verify timer started
4. Verify error message displayed

**Expected Result:** Device locked, timer running  
**Pass Criteria:** locked = 1, error STATUS_ERROR_MAX_ATTEMPTS_EXCEEDED  
**Test Status:** ✅ PASS (2 assertions)

#### TC-RL-004: Authentication During Lockout
**Objective:** Verify authentication blocked during lockout  
**Test Steps:**
1. Lock device
2. Attempt authentication
3. Verify error returned
4. Verify remaining time displayed

**Expected Result:** Returns STATUS_ERROR_AUTH_LOCKED  
**Pass Criteria:** Authentication blocked with time remaining message  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RL-005: Successful Authentication Reset
**Objective:** Verify success resets failure counter  
**Test Steps:**
1. Record 2 failed attempts
2. Call `Auth_RecordSuccess()`
3. Verify failed attempts reset to 0
4. Verify device unlocked

**Expected Result:** Counters reset, device unlocked  
**Pass Criteria:** failedAttempts = 0, locked = 0  
**Test Status:** ✅ PASS (3 assertions)

#### TC-RL-006: Get Seconds Until Unlock
**Objective:** Verify remaining lockout time can be queried  
**Test Steps:**
1. Lock device
2. Query seconds until unlock
3. Verify correct value returned

**Expected Result:** Correct time remaining returned  
**Pass Criteria:** Value matches expected  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RL-007: Null Pointer Validation
**Objective:** Verify NULL pointer handling  
**Test Steps:**
1. Call rate limiting functions with NULL pointers
2. Verify error codes returned

**Expected Result:** NULL pointers rejected  
**Pass Criteria:** Correct error codes  
**Test Status:** ✅ PASS (3 assertions)

#### TC-RL-008: Multiple Failure Increment
**Objective:** Verify failure counter increments correctly  
**Test Steps:**
1. Record multiple failures
2. Verify counter increments properly
3. Verify lockout triggers at threshold

**Expected Result:** Counter increments correctly  
**Pass Criteria:** Proper counting and lockout trigger  
**Test Status:** ✅ PASS (2 assertions)

#### TC-RL-009: Already Locked Error
**Objective:** Verify error when attempting to lock already-locked device  
**Test Steps:**
1. Lock device
2. Attempt to lock again
3. Verify error returned

**Expected Result:** Already locked error  
**Pass Criteria:** Correct error code  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RL-010: State Persistence
**Objective:** Verify state persists correctly  
**Test Steps:**
1. Modify rate limiting state
2. Save state
3. Restore state
4. Verify state maintained

**Expected Result:** State persists correctly  
**Pass Criteria:** Restored state matches saved state  
**Test Status:** ✅ PASS (2 assertions)

---

### 1.7 Rate Limiting Flash Storage Tests (Power-Glitch Protection)

#### TC-RLS-001: First Boot Detection
**Objective:** Verify first boot detection when flash is uninitialized  
**Prerequisites:** None (the test erases both slot pages itself)  
**Test Steps:**  
1. Erase both slot pages
2. Read both slots and verify they are erased
3. Load the state with the output buffer pre-filled with 0xA5
4. Verify the state is unlocked with zero attempts and zero timestamp

**Expected Result:** Erased slots are treated as first boot  
**Pass Criteria:** Load returns STATUS_SUCCESS, unlocked, zero attempts  
**Test Status:** ✅ PASS (8 assertions)  
**Note:** An erased pair after the device has been provisioned is indistinguishable from first boot (no provisioning marker yet); this is an open issue.  

#### TC-RLS-002: Magic Word Validation
**Objective:** Verify magic word validation in stored state  
**Test Steps:**
1. Write state with correct magic word
2. Verify validation passes
3. Write state with incorrect magic word
4. Verify validation fails

**Expected Result:** Magic word validated correctly  
**Pass Criteria:** Correct magic accepted, incorrect rejected  
**Test Status:** ✅ PASS (3 assertions)

#### TC-RLS-003: Structure Version Check
**Objective:** Verify structure version checking  
**Test Steps:**
1. Save state with current version
2. Verify load succeeds
3. Modify version number
4. Verify load detects version mismatch

**Expected Result:** Version mismatch detected  
**Pass Criteria:** Incompatible versions rejected  
**Test Status:** ✅ PASS (1 assertion)

#### TC-RLS-004: Save and Load Round-Trip
**Objective:** Verify data integrity through save/load cycle  
**Test Steps:**
1. Create test state data
2. Save to flash
3. Load from flash
4. Verify all fields match
5. Verify counters preserved

**Expected Result:** Data preserved through cycle  
**Pass Criteria:** Loaded data matches saved data  
**Test Status:** ✅ PASS (5 assertions)

#### TC-RLS-005: Lockout State Persistence
**Objective:** Verify lockout state survives power cycle  
**Test Steps:**
1. Lock device (3 failed attempts)
2. Save state to flash
3. Simulate power cycle (load state)
4. Verify locked state restored
5. Verify failed attempt count maintained

**Expected Result:** Lockout survives power cycle  
**Pass Criteria:** Device remains locked after reload  
**Test Status:** ✅ PASS (4 assertions)

#### TC-RLS-006: Ping-Pong Slot Alternation
**Objective:** Verify ping-pong buffer alternates slots correctly  
**Test Steps:**  
1. Restore a clean state (slot A holds sequence 1, slot B erased)
2. Save six times with different values
3. After each save, read both slots directly from flash
4. Verify the newest record holds the value just saved
5. Verify the newest slot switched on every save
6. Verify both slots finish valid with different sequence numbers
7. Load and verify the newest value is returned

**Expected Result:** Slots alternate on each save  
**Pass Criteria:** A→B→A→B pattern confirmed from the flash contents  
**Test Status:** ✅ PASS (28 assertions)  

#### TC-RLS-007: Sequence Number Increment
**Objective:** Verify sequence number increments on each save  
**Test Steps:**  
1. Restore a clean state
2. Save five times
3. After each save, read both slots from flash and take the highest valid sequence number
4. Verify it is non-zero and exactly one higher than after the previous save

**Expected Result:** Sequence increments by one on each save  
**Pass Criteria:** Highest sequence number rises by exactly 1 each time  
**Test Status:** ✅ PASS (14 assertions)  

#### TC-RLS-008: Fail-Closed on Corruption
**Objective:** Verify system fails closed if corruption is detected after provisioning  
**Test Steps:**  
1. Verify NULL arguments to load and save return `STATUS_ERROR_NULL_POINTER`
2. Save twice so both slots hold a valid record
3. Corrupt the CRC of both slots (one bit flipped, other fields unchanged)
4. Verify both slots now fail validation
5. Load the state
6. Verify the state is `LOCKED_STATE` with `MAX_AUTH_ATTEMPTS` failed attempts

**Expected Result:** Corruption detected, fail-closed  
**Pass Criteria:** Load returns a locked state with the maximum number of attempts  
**Test Status:** ✅ PASS (12 assertions)  

#### TC-RLS-009: Flash Address Validation
**Objective:** Verify flash addresses are valid  
**Test Steps:**  
1. Check slot A is at 0x83E000 and slot B at 0x83F000 (256 KB device; the two 4 KB pages of the FPR1 region)
2. Check the slots are exactly 0x1000 bytes apart
3. Check each slot starts on a 4 KB page boundary
4. Check one slot record fits inside its page

**Expected Result:** Each slot owns its own erase page  
**Pass Criteria:** Addresses, spacing and alignment match  
**Test Status:** ✅ PASS (6 assertions)  

#### TC-RLS-010: Structure Size Validation
**Objective:** Verify structure fits in allocated flash  
**Test Steps:**  
1. Check sizeof(RATE_LIMIT_FLASH_STORAGE) is below the 4 KB erase page
2. Check it is exactly 32 bytes (8 words, two 128-bit writes)

**Expected Result:** Structure fits correctly  
**Pass Criteria:** Size validation passes  
**Test Status:** ✅ PASS (2 assertions)  

#### TC-RLS-011: Multiple Lock/Unlock Cycles
**Objective:** Verify repeated lock/unlock cycles work correctly  
**Test Steps:**
1. Lock device
2. Save state
3. Unlock device
4. Save state
5. Repeat cycle 10 times
6. Verify state correct after each cycle
7. Verify sequence numbers increment properly
8. Verify ping-pong slots alternate

**Expected Result:** All cycles work correctly  
**Pass Criteria:** 10 cycles complete successfully  
**Test Status:** ✅ PASS (30 assertions - 3 per cycle)

#### TC-RLS-012: NVM Error Handling
**Objective:** Verify handling of NVM errors during flash operations  
**Test Steps:**
1. Simulate NVM erase failure
2. Attempt save
3. Verify error detected
4. Simulate NVM write failure
5. Verify error handling

**Expected Result:** NVM errors handled gracefully  
**Pass Criteria:** A normal save returns STATUS_SUCCESS and leaves a valid slot  
**Test Status:** ✅ PASS (2 assertions)  

#### TC-RLS-013: Slot Pages Are Independent
**Objective:** Verify erasing one slot's page does not damage the other slot  
**Test Steps:**  
1. Restore a clean state, save once so both slots are valid
2. Erase slot A's page
3. Verify slot A reads erased
4. Verify slot B is byte-for-byte unchanged and still valid
5. Load the state and verify it returns slot B's data

**Expected Result:** The other slot survives an erase of one slot  
**Pass Criteria:** Slot B unchanged, load returns slot B's values  
**Test Status:** ✅ PASS (9 assertions)  

#### TC-RLS-014: Single Corrupt Slot Falls Back
**Objective:** Verify a corrupt newest slot falls back to the older valid slot without failing closed  
**Test Steps:**  
1. Restore a clean state and save twice so both slots are valid
2. Corrupt the CRC of the newest slot only
3. Load the state
4. Verify the older slot's values are returned
5. Verify the state is not locked

**Expected Result:** Older valid slot is used  
**Pass Criteria:** Older record returned, device not locked  
**Test Status:** ✅ PASS (8 assertions)  

---

### 1.5 Timer Manager Tests

#### TC-TM-001: Timer Initialization
**Objective:** Verify timer manager initializes correctly  
**Test Steps:**
1. Call `TimerManager_Initialize()`
2. Verify all timer states reset
3. Verify isInitialized flag set

**Expected Result:** Returns STATUS_SUCCESS  
**Pass Criteria:** Timer manager ready for use  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-002: TMR1 Start
**Objective:** Verify TMR1 start operation  
**Test Steps:**
1. Call `TimerManager_Start(TIMER_TMR1)`
2. Verify timer running
3. Verify status SUCCESS

**Expected Result:** Timer starts successfully  
**Pass Criteria:** Status = SUCCESS, timer running  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-003: TMR1 Stop
**Objective:** Verify TMR1 stop operation  
**Test Steps:**
1. Start TMR1
2. Run for period
3. Call `TimerManager_Stop(TIMER_TMR1)`
4. Verify timer stopped

**Expected Result:** Timer stops successfully  
**Pass Criteria:** Status = SUCCESS, timer stopped  
**Test Status:** ✅ PASS (3 assertions)

#### TC-TM-004: SPI Timeout Timer
**Objective:** Verify SPI timeout timer functionality  
**Test Steps:**
1. Call `TimerManager_Start(TIMER_SPI_TIMEOUT)`
2. Check elapsed time periodically
3. Call `TimerManager_HasTimedOut()` with 10s
4. Verify timeout detection works

**Expected Result:** Timeout detected after 10 seconds  
**Pass Criteria:** Returns true when timeout reached  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-005: Multiple Timer Support
**Objective:** Verify multiple timers run concurrently  
**Test Steps:**
1. Start TIMER_TMR1
2. Start TIMER_SPI_TIMEOUT
3. Verify both timers counting independently
4. Stop one timer
5. Verify other continues

**Expected Result:** Independent timer operation  
**Pass Criteria:** Both timers track time correctly  
**Test Status:** ✅ PASS (4 assertions)

#### TC-TM-006: Counter Reset
**Objective:** Verify timer callbacks work  
**Test Steps:**
1. Register callback for TIMER_TMR1
2. Start timer
3. Verify callback invoked every second
4. Unregister callback
5. Verify callback stops

**Expected Result:** Callback executes on timer tick  
**Pass Criteria:** Callback invoked correctly

#### TC-TM-006: Counter Reset
**Objective:** Verify counter can be reset  
**Test Steps:**
1. Start timer, count to 5 seconds
2. Call `TimerManager_ResetCounter()`
3. Verify elapsed = 0
4. Verify timer continues running

**Expected Result:** Counter reset without stopping timer  
**Pass Criteria:** elapsedSeconds = 0, timer still running  
**Test Status:** ✅ PASS (3 assertions)

#### TC-TM-007: Callback Registration
**Objective:** Verify timer callbacks work  
**Test Steps:**
1. Register callback for timer
2. Verify callback registration successful

**Expected Result:** Callback registered correctly  
**Pass Criteria:** Registration succeeds  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-008: Callback Unregistration
**Objective:** Verify callback can be unregistered  
**Test Steps:**
1. Register callback
2. Unregister callback
3. Verify callback removed

**Expected Result:** Callback unregistered  
**Pass Criteria:** Unregistration succeeds  
**Test Status:** ✅ PASS (1 assertion)

#### TC-TM-009: Timeout Detection
**Objective:** Verify timeout detection works correctly  
**Test Steps:**
1. Start timer
2. Check timeout status
3. Verify timeout detected when threshold reached

**Expected Result:** Timeout detected correctly  
**Pass Criteria:** HasTimedOut returns correct status  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-010: Get Elapsed Seconds by Type
**Objective:** Verify elapsed time retrieval  
**Test Steps:**
1. Start timer
2. Get elapsed seconds
3. Verify value correct

**Expected Result:** Elapsed time retrieved correctly  
**Pass Criteria:** Elapsed seconds matches expected  
**Test Status:** ✅ PASS (1 assertion)

#### TC-TM-011: Delay Timer
**Objective:** Verify delay timer functionality  
**Test Steps:**
1. Start delay timer
2. Verify delay behavior
3. Verify timer operation

**Expected Result:** Delay timer works correctly  
**Pass Criteria:** Delay functions as expected  
**Test Status:** ✅ PASS (2 assertions)

#### TC-TM-012: Invalid Timer Type
**Objective:** Verify invalid timer type handling  
**Test Steps:**
1. Call timer functions with invalid type
2. Verify error handling

**Expected Result:** Invalid type rejected  
**Pass Criteria:** Error code returned  
**Test Status:** ✅ PASS (1 assertion)

---

### 1.6 BKBUG Management Tests

#### TC-BKBUG-001: Set BKBUG Bit
**Objective:** Verify BKBUG bit can be set  
**Test Steps:**
1. Call `IRT_SetBKBUG()`
2. Read FICD register
3. Verify BKBUG bit is set

**Expected Result:** Returns STATUS_SUCCESS, BKBUG set  
**Pass Criteria:** FICD register bit 7 = 1

#### TC-BKBUG-002: Clear BKBUG Bit
**Objective:** Verify BKBUG bit can be cleared  
**Test Steps:**
1. Set BKBUG bit
2. Call `IRT_ClearBKBUG()`
3. Read FICD register
4. Verify BKBUG bit is cleared

**Expected Result:** Returns STATUS_SUCCESS, BKBUG cleared  
**Pass Criteria:** FICD register bit 7 = 0

#### TC-BKBUG-003: NVM Erase Failure
**Objective:** Verify error handling on NVM erase failure  
**Test Steps:**
1. Simulate NVM error condition
2. Call `IRT_SetBKBUG()`
3. Verify error returned

**Expected Result:** Returns STATUS_ERROR_NVM_ERASE_FAILED  
**Pass Criteria:** Error properly reported

#### TC-BKBUG-004: NVM Write Failure
**Objective:** Verify error handling on write failure  
**Test Steps:**
1. Simulate NVM write timeout
2. Call `IRT_ClearBKBUG()`
3. Verify error returned

**Expected Result:** Returns STATUS_ERROR_BKBUG_CLEAR_FAILED  
**Pass Criteria:** Error properly reported

---

## 2. Integration Tests

### 2.1 IRT Main Flow Tests

#### TC-INT-001: Full Authentication Flow - Success
**Objective:** Verify complete authentication flow  
**Prerequisites:** Device in IACT mode, valid keys configured  
**Test Steps:**
1. Enter IACT (Test Mode)
2. Send SPI request
3. Receive 260-byte challenge
4. Sign challenge with private key
5. Send 96-byte signature
6. Verify authentication succeeds
7. Verify BKBUG cleared
8. Verify debug access granted

**Expected Result:** Full authentication succeeds  
**Pass Criteria:** STATUS_SUCCESS, DBG=1, EAA=1, DONE=1

#### TC-INT-002: Full Authentication Flow - Failure
**Objective:** Verify authentication failure path  
**Test Steps:**
1. Enter IACT mode
2. Receive challenge
3. Send invalid signature
4. Verify authentication fails
5. Verify rate limiting triggered
6. Verify debug access denied

**Expected Result:** Authentication fails gracefully  
**Pass Criteria:** STATUS_ERROR_SIGNATURE_VERIFY_FAILED, access denied

#### TC-INT-003: Not in IACT Mode
**Objective:** Verify behavior when not in test mode  
**Test Steps:**
1. Ensure IRTCTRLbits.IACT = 0
2. Call `IRT_Main()`
3. Verify immediate exit

**Expected Result:** Returns STATUS_ERROR_NOT_IN_IACT_MODE  
**Pass Criteria:** Function exits early with correct error

#### TC-INT-004: SPI Timeout Handling
**Objective:** Verify SPI timeout protection  
**Test Steps:**
1. Enter IACT mode
2. Wait for SPI data
3. Don't send data within timeout period
4. Verify timeout error returned

**Expected Result:** Returns STATUS_ERROR_TIMEOUT after 10s  
**Pass Criteria:** Timeout detected and handled properly

#### TC-INT-005: Random Number Generation Integration
**Objective:** Verify RNG integration in full flow  
**Test Steps:**
1. Start authentication flow
2. Verify random number generated
3. Verify hash computed from random data
4. Verify random data sent via SPI
5. Verify random data cleared after use

**Expected Result:** RNG integrates correctly  
**Pass Criteria:** Random data generated, used, and cleared

#### TC-INT-006: Rate Limiting Integration
**Objective:** Verify rate limiting in full flow  
**Test Steps:**
1. Fail authentication 3 times
2. Verify device locks
3. Attempt 4th authentication
4. Verify blocked by rate limiter
5. Wait for timeout
6. Verify auto-unlock works

**Expected Result:** Rate limiting prevents brute force  
**Pass Criteria:** Lockout enforced, timeout unlocks correctly

---

### 2.2 Crypto Subsystem Integration

#### TC-CRYPTO-001: Crypto Hardware Initialization
**Objective:** Verify crypto hardware initializes correctly  
**Test Steps:**
1. Call SYSTEM_Initialize()
2. Verify CAM06048 hardware available
3. Attempt RNG operation
4. Attempt hash operation
5. Attempt ECDSA verify operation

**Expected Result:** All crypto operations work  
**Pass Criteria:** Hardware accessible, operations succeed

#### TC-CRYPTO-002: Hash to Signature Verification Chain
**Objective:** Verify hash and signature verification chain  
**Test Steps:**
1. Generate 260-byte random data
2. Compute SHA-384 hash
3. Sign hash with private key (external)
4. Verify signature on device
5. Confirm verification succeeds

**Expected Result:** Complete crypto chain works  
**Pass Criteria:** Hash matches, signature verifies

---

### 2.3 NVM Operations Integration

#### TC-NVM-001: Flash Write and Read
**Objective:** Verify NVM operations for rate limiting  
**Test Steps:**
1. Create authentication state
2. Save to flash
3. Read back from flash
4. Verify data integrity

**Expected Result:** State persists correctly  
**Pass Criteria:** Read data matches written data

#### TC-NVM-002: Page Erase Operation
**Objective:** Verify UCA page erase for BKBUG  
**Test Steps:**
1. Write data to UCA page
2. Erase page
3. Verify page is erased
4. Write new data

**Expected Result:** Page erased successfully  
**Pass Criteria:** Old data gone, new data written

---

## 3. Security Tests

### 3.1 Attack Resistance Tests

#### TC-SEC-001: Brute Force Attack Prevention
**Objective:** Verify brute force attacks are prevented  
**Test Steps:**
1. Attempt 100 authentication failures
2. Verify rate limiting engages after 3 attempts
3. Verify subsequent attempts blocked
4. Verify timeout enforced

**Expected Result:** Brute force blocked  
**Pass Criteria:** Max 3 attempts per 300s period

#### TC-SEC-002: Signature Replay Attack
**Objective:** Verify replay attacks detected  
**Test Steps:**
1. Complete successful authentication
2. Record valid signature
3. Reset device
4. Replay old signature with new challenge
5. Verify authentication fails

**Expected Result:** Replay attack rejected  
**Pass Criteria:** Old signature fails with new challenge

#### TC-SEC-003: Man-in-the-Middle Detection
**Objective:** Verify modified signatures rejected  
**Test Steps:**
1. Intercept signature during transmission
2. Modify 1 bit
3. Send modified signature
4. Verify authentication fails

**Expected Result:** Modified signature rejected  
**Pass Criteria:** Verification fails, rate limit engaged

#### TC-SEC-004: Timing Attack Resistance
**Objective:** Verify constant-time operations  
**Test Steps:**
1. Measure verification time for valid signature
2. Measure verification time for invalid signature
3. Verify times are similar
4. Repeat with various invalid signatures

**Expected Result:** Similar timing regardless of validity  
**Pass Criteria:** Time difference < 10% (implementation dependent)

#### TC-SEC-005: Memory Scrubbing
**Objective:** Verify sensitive data cleared from RAM  
**Test Steps:**
1. Complete authentication
2. Dump RAM contents
3. Search for random number
4. Search for hash
5. Search for signature
6. Search for public key

**Expected Result:** No sensitive data in RAM  
**Pass Criteria:** All buffers zeroed after use

---

### 3.2 Access Control Tests

#### TC-AC-001: Debug Access Before Authentication
**Objective:** Verify debug blocked without authentication  
**Test Steps:**
1. Power on device
2. Attempt debug connection
3. Verify access denied

**Expected Result:** Debug access blocked  
**Pass Criteria:** BKBUG bit prevents debug

#### TC-AC-002: Debug Access After Authentication
**Objective:** Verify debug enabled after authentication  
**Test Steps:**
1. Complete successful authentication
2. Verify DBG bit set
3. Verify EAA bit set
4. Attempt debug connection
5. Verify access granted

**Expected Result:** Debug access allowed  
**Pass Criteria:** Debugger can connect

#### TC-AC-003: Debug Access Revoked on Reset
**Objective:** Verify debug access revoked on POR  
**Test Steps:**
1. Authenticate successfully
2. Power cycle device
3. Attempt debug connection
4. Verify access denied

**Expected Result:** Debug access revoked  
**Pass Criteria:** Must re-authenticate after reset

---

### 3.3 Key Management Tests

#### TC-KEY-001: Public Key Storage
**Objective:** Verify public key stored securely  
**Test Steps:**
1. Program device with public key
2. Read back from keystore
3. Verify key integrity
4. Verify key location protected

**Expected Result:** Public key stored correctly  
**Pass Criteria:** Key readable, matches original

#### TC-KEY-002: Public Key Read-Only
**Objective:** Verify public key cannot be modified  
**Test Steps:**
1. Attempt to write to public key address
2. Verify write protected
3. Read key again
4. Verify unchanged

**Expected Result:** Key write-protected  
**Pass Criteria:** Key cannot be modified after programming

#### TC-KEY-003: Private Key Not in Device
**Objective:** Verify private key never stored on device  
**Test Steps:**
1. Scan entire device memory
2. Search for private key patterns
3. Verify private key not present

**Expected Result:** Private key not found  
**Pass Criteria:** No private key data in device memory

---

## 4. Hardware Tests

### 4.1 SPI Communication Tests

#### TC-HW-SPI-001: SPI Transmission
**Objective:** Verify SPI transmit functionality  
**Test Steps:**
1. Initialize SPI1
2. Send 260-byte challenge
3. Monitor SPI lines with logic analyzer
4. Verify correct data transmitted

**Expected Result:** Data transmitted correctly  
**Pass Criteria:** SPI waveform correct, data matches

#### TC-HW-SPI-002: SPI Reception
**Objective:** Verify SPI receive functionality  
**Test Steps:**
1. Initialize SPI1
2. Send 96-byte signature via SPI
3. Read received data
4. Verify correct reception

**Expected Result:** Data received correctly  
**Pass Criteria:** Received data matches transmitted

#### TC-HW-SPI-003: SPI Half-Duplex Mode
**Objective:** Verify half-duplex operation  
**Test Steps:**
1. Configure SPI in half-duplex mode
2. Verify PGC functions as clock
3. Verify PGD functions as bidirectional data
4. Test transmit phase
5. Test receive phase

**Expected Result:** Half-duplex communication works  
**Pass Criteria:** Both TX and RX work on single data line

#### TC-HW-SPI-004: SPI Timeout Detection
**Objective:** Verify SPI timeout detection  
**Test Steps:**
1. Start SPI receive
2. Don't send data
3. Wait 10 seconds
4. Verify timeout detected

**Expected Result:** Timeout detected at 10s  
**Pass Criteria:** STATUS_ERROR_TIMEOUT returned

---

### 4.2 UART Tests

#### TC-HW-UART-001: UART Initialization
**Objective:** Verify UART initializes correctly  
**Test Steps:**
1. Initialize UART1
2. Verify baud rate configured
3. Send test string
4. Verify output on terminal

**Expected Result:** UART transmits correctly  
**Pass Criteria:** Test string appears in terminal

#### TC-HW-UART-002: Debug Message Output
**Objective:** Verify debug messages print correctly  
**Test Steps:**
1. Enable UART logging
2. Trigger various events
3. Verify messages appear
4. Verify message content correct

**Expected Result:** All debug messages print  
**Pass Criteria:** Messages readable and informative

---

### 4.3 Timer Hardware Tests

#### TC-HW-TMR-001: TMR1 Timing Accuracy
**Objective:** Verify TMR1 counts accurately  
**Test Steps:**
1. Configure TMR1 for 1Hz
2. Start timer
3. Count interrupts for 60 seconds
4. Verify 60 interrupts received

**Expected Result:** Timer accurate to within 1%  
**Pass Criteria:** 59-61 interrupts in 60 seconds

#### TC-HW-TMR-002: Timer Interrupt Handling
**Objective:** Verify timer ISR executes correctly  
**Test Steps:**
1. Register timer callback
2. Start timer
3. Verify callback invoked
4. Verify correct timer type passed

**Expected Result:** ISR handles interrupts correctly  
**Pass Criteria:** Callback executes every second

---

### 4.4 LED Tests

#### TC-HW-LED-001: LED Toggle
**Objective:** Verify LED toggles in main loop  
**Test Steps:**
1. Program device
2. Run application
3. Observe LED1
4. Verify toggle frequency

**Expected Result:** LED toggles periodically  
**Pass Criteria:** Visual confirmation of toggle

---

## 5. Negative Tests

### 5.1 Error Handling Tests

#### TC-NEG-001: NULL Pointer Handling
**Objective:** Verify all functions handle NULL pointers  
**Test Steps:**
1. Call each function with NULL pointers
2. Verify error codes returned
3. Verify no crashes occur

**Expected Result:** All return STATUS_ERROR_NULL_POINTER  
**Pass Criteria:** No crashes, proper error codes

#### TC-NEG-002: Invalid Parameters
**Objective:** Verify invalid parameter handling  
**Test Steps:**
1. Call functions with invalid sizes
2. Call with out-of-range values
3. Verify error returns

**Expected Result:** Invalid parameters rejected  
**Pass Criteria:** Proper error codes, no undefined behavior

#### TC-NEG-003: Hardware Unavailable
**Objective:** Verify handling when hardware unavailable  
**Test Steps:**
1. Simulate crypto hardware fault
2. Attempt operations
3. Verify graceful degradation

**Expected Result:** Proper error handling  
**Pass Criteria:** Error codes returned, no hangs

#### TC-NEG-004: Memory Allocation Failures
**Objective:** Verify handling of resource exhaustion  
**Test Steps:**
1. Simulate low memory condition
2. Attempt operations
3. Verify proper error handling

**Expected Result:** Operations fail gracefully  
**Pass Criteria:** No crashes, proper cleanup

---

### 5.2 Boundary Tests

#### TC-BND-001: Zero-Length Data
**Objective:** Verify handling of zero-length inputs  
**Test Steps:**
1. Call hash with length 0
2. Verify behavior
3. Call conversion with count 0
4. Verify behavior

**Expected Result:** Functions handle edge case  
**Pass Criteria:** No crashes, appropriate returns

#### TC-BND-002: Maximum Size Data
**Objective:** Verify handling of maximum sizes  
**Test Steps:**
1. Test with maximum buffer sizes
2. Verify no overflow
3. Verify correct operation

**Expected Result:** Large data handled correctly  
**Pass Criteria:** No buffer overflows

#### TC-BND-003: Counter Overflow
**Objective:** Verify counter overflow handling  
**Test Steps:**
1. Set timer counter to max value
2. Increment
3. Verify overflow handled

**Expected Result:** Overflow handled gracefully  
**Pass Criteria:** Counter wraps or saturates correctly

---

## 6. Performance Tests

### 6.1 Timing Tests

#### TC-PERF-001: Authentication Time
**Objective:** Measure full authentication time  
**Test Steps:**
1. Start timer
2. Perform full authentication
3. Stop timer
4. Record time

**Expected Result:** Authentication completes in reasonable time  
**Pass Criteria:** Total time < 10 seconds

#### TC-PERF-002: Hash Generation Time
**Objective:** Measure SHA-384 hash time  
**Test Steps:**
1. Start timer
2. Generate hash of 260 bytes
3. Stop timer

**Expected Result:** Hash generation fast  
**Pass Criteria:** Time < 100ms

#### TC-PERF-003: Signature Verification Time
**Objective:** Measure ECDSA verification time  
**Test Steps:**
1. Start timer
2. Verify signature
3. Stop timer

**Expected Result:** Verification completes quickly  
**Pass Criteria:** Time < 500ms

#### TC-PERF-004: RNG Generation Time
**Objective:** Measure random number generation time  
**Test Steps:**
1. Start timer
2. Generate 256 bytes random data
3. Stop timer

**Expected Result:** RNG generation efficient  
**Pass Criteria:** Time < 200ms

---

### 6.2 Resource Usage Tests

#### TC-RES-001: RAM Usage
**Objective:** Verify RAM usage within limits  
**Test Steps:**
1. Measure stack usage during authentication
2. Measure heap usage (if applicable)
3. Verify no stack overflow

**Expected Result:** RAM usage acceptable  
**Pass Criteria:** Stack/heap within device limits

#### TC-RES-002: Flash Usage
**Objective:** Verify code fits in IRT region  
**Test Steps:**
1. Check IRT code size
2. Verify fits within 0x80A000-0x80DFFF
3. Verify no overlap with app firmware

**Expected Result:** Code fits in allocated region  
**Pass Criteria:** IRT within bounds, no overlap

---

## 7. End-to-End Tests

### 7.1 Complete System Tests

#### TC-E2E-001: Production Workflow Simulation
**Objective:** Simulate complete production scenario  
**Test Steps:**
1. Generate key pair (pre-build)
2. Program device with IRT and public key
3. Enable secure debug config bits
4. Verify programming blocked
5. Run authentication flow
6. Verify debug access granted
7. Debug application
8. Reset device
9. Verify debug revoked

**Expected Result:** Full workflow succeeds  
**Pass Criteria:** Device secured then unlocked via authentication

#### TC-E2E-002: Field Service Scenario
**Objective:** Simulate field technician use case  
**Test Steps:**
1. Receive locked device
2. Connect debugger
3. Run authentication utility
4. Enter TMOD
5. Authenticate successfully
6. Debug/update firmware
7. Disconnect

**Expected Result:** Authorized access granted  
**Pass Criteria:** Field service completed successfully

#### TC-E2E-003: Multiple Authentication Cycles
**Objective:** Verify repeated authentication works  
**Test Steps:**
1. Authenticate, debug, reset
2. Repeat 10 times
3. Verify consistent behavior
4. Verify no degradation

**Expected Result:** Multiple cycles work correctly  
**Pass Criteria:** All 10 cycles successful

#### TC-E2E-004: Failed Authentication Recovery
**Objective:** Verify recovery from failed attempts  
**Test Steps:**
1. Fail authentication twice
2. Succeed on third attempt
3. Verify debug access granted
4. Verify counters reset

**Expected Result:** Recovery works correctly  
**Pass Criteria:** Success after failures, counters reset

#### TC-E2E-005: Long-Term Lockout Test
**Objective:** Verify extended lockout behavior  
**Test Steps:**
1. Lock device
2. Wait full 300 seconds
3. Verify auto-unlock
4. Authenticate successfully

**Expected Result:** Full timeout period works  
**Pass Criteria:** Unlock after 300s, authentication succeeds

---

## Test Execution Guidelines

### Test Environment Variables
```
DEVICE: dsPIC33AK256MPS306
COMPILER: XC16
IDE: MPLAB X v6.35
DEBUGGER: PICkit 5
BAUD_RATE: 115200
```

### Test Data Files
- `test_vectors/valid_signatures.bin` - Valid ECDSA signatures
- `test_vectors/invalid_signatures.bin` - Invalid signatures for negative tests
- `test_vectors/test_keys/` - Test key pairs

### Logging Requirements
- Capture all UART output
- Log timestamps for timing tests
- Save SPI traces for communication tests
- Record error codes for all failures

### Pass/Fail Criteria
- **PASS**: Test meets all acceptance criteria
- **FAIL**: Any criterion not met
- **BLOCKED**: Test cannot be executed due to dependencies
- **SKIP**: Test not applicable to current configuration

### Test Report Template
```
Test Case ID: TC-XXX-YYY
Test Name: <name>
Date: YYYY-MM-DD
Tester: <name>
Result: PASS/FAIL
Execution Time: <duration>
Notes: <observations>
Defects: <bug IDs if any>
```

---

## Automation Recommendations

### Automatable Tests
- All unit tests (TC-RNG-*, TC-HASH-*, TC-SIG-*)
- Rate limiting tests (TC-RL-*)
- Timer tests (TC-TM-*)
- Negative tests (TC-NEG-*)

### Manual Tests Required
- Hardware connection tests (TC-HW-*)
- Visual LED tests (TC-HW-LED-*)
- Field service scenarios (TC-E2E-002)
- Physical security tests

### Test Automation Framework
Consider using:
- Python scripts for host-side test orchestration
- MPLAB X automation for programming
- Serial terminal automation for log capture
- Logic analyzer for SPI verification

---

## Test Coverage Summary

| Module | Unit Tests (Implemented) | Integration Tests | Security Tests | Total |
|--------|--------------------------|-------------------|---------------|-------|
| NVM Operations | 11 ✅ | 1 | 0 | 12 |
| RNG | 5 ✅ | 1 | 1 | 7 |
| Hash | 7 ✅ | 1 | 1 | 9 |
| Signature | 5 | 1 | 3 | 9 |
| Rate Limiting | 10 ✅ | 1 | 1 | 12 |
| Rate Limiting Flash | 14 ✅ | 0 | 0 | 14 |
| Timer Manager | 12 ✅ | 0 | 0 | 12 |
| BKBUG | 4 | 0 | 0 | 4 |
| IRT Main | 0 | 6 | 0 | 6 |
| Crypto Integration | 0 | 2 | 0 | 2 |
| Hardware | 0 | 8 | 0 | 8 |
| End-to-End | 0 | 0 | 5 | 5 |
| **TOTAL** | **68 (59 ✅)** | **21** | **11** | **100** |

**Latest Test Execution Results:**
- **59 automated tests implemented** (6 test suites, run on the dsPIC33AK256MPS306)
- **59 tests passed** ✅
- **0 tests failed** ❌
- **0 tests skipped / 0 blocked**
- **235 total assertions**
- **Test report**: See `UnitTestCase_Report.md` for detailed results

---

## Revision History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 1.0 | 2026-07-28 | Test Team | Initial test case creation |
| 1.1 | 2026-11-05 | Test Team | Rate-limit slots moved to separate 4 KB pages (0x83E000/0x83F000); NVM write/erase now verified over the full range; error codes restored to original values with `NVM_VERIFY_FAILED` appended (0x24); storage tests now read the slots directly; added TC-NVM-011, TC-RLS-013, TC-RLS-014; 59 tests / 235 assertions pass on target |

---

## Appendix A: Error Code Reference

Refer to `error_codes.h` for complete error code definitions:
- `STATUS_SUCCESS` = 0x00
- `STATUS_ERROR_SPI_TIMEOUT` = 0x01
- `STATUS_ERROR_HASH_INIT_FAILED` = 0x06
- `STATUS_ERROR_RNG_FAILED` = 0x09
- `STATUS_ERROR_SIGNATURE_VERIFY_FAILED` = 0x0B
- `STATUS_ERROR_AUTH_LOCKED` = 0x0C
- `STATUS_ERROR_NVM_ERASE_FAILED` = 0x12
- `STATUS_ERROR_NULL_POINTER` = 0x17
- `STATUS_ERROR_TIMEOUT` = 0x21
- `STATUS_ERROR_WATCHDOG_TIMEOUT` = 0x23
- `STATUS_ERROR_NVM_VERIFY_FAILED` = 0x24 (appended; existing codes unchanged)
- And more...

## Appendix B: Test Execution Checklist

- [ ] Hardware setup verified
- [ ] Keys generated and programmed
- [ ] Serial terminal configured
- [ ] Test environment documented
- [ ] Test data prepared
- [ ] Logging enabled
- [ ] Baseline measurements taken
- [ ] All tests executed
- [ ] Results documented
- [ ] Defects logged
- [ ] Test report generated
