# dspic33ak-secure-debug v1.0.0


### Release Highlights

- Initial release of Secure Debug feature for dsPIC33AK devices
- Implementation of ECDSA P-384 based authentication mechanism
- Controlled debug access for authorized service personnel
- Protection of device firmware and intellectual property
- Two-project architecture: IRT firmware project plus a separate loadable application project for each supported device
- IRT region fixed at 64 KB (0x800000 - 0x80FFFF); the rest of Flash is available to the application
- Rate limiting state stored in two slots (ping-pong), each in its own 4 KB Flash page
- Added unit test project (`test/`)

### Features Added

#### Core Security Features
- Protects device firmware and intellectual property
- Blocks unauthorized external debug or test mode (TMOD) access
- Allows controlled access for trusted service teams
- External debug tools must authenticate successfully before gaining access
- Prevents unauthorized firmware modification in production devices
- Restricts debugging, programming, and erasing operations on secured devices


#### Key Generation & Management
- Automated ECDSA P-384 key pair generation during pre-build stage
- Public key storage in designated Flash memory location (example: 0x80D000)
- Private key secure storage by user

#### Authentication & Debug Access
- 260-byte random challenge generation on device
- ECDSA P-384 signature-based authentication flow
- Signature verification on device before access granted
- External access enabled only after successful authentication

#### IRT and Application Projects
- Application is a separate project (with its own linker script) that is loadable from the IRT project; both are built together and merged into a single hex file
- Demo application projects added for dsPIC33AK512MPS506 (Curiosity Nano), dsPIC33AK256MPS306 and dsPIC33AK512MPS512
- IRT firmware relocates the IVT to 0x810000, sets the DONE bit and transfers control to the application through its reset vector (the word at 0x810000), so the application's C runtime runs before its main()
- Last 32 bytes of the IRT region (0x80FFE0 - 0x80FFFF) are reserved; linker ASSERTs fail the build if IRT code exceeds the region
- Projects updated to dsPIC33AK-MP_DFP 1.5.269
- IRT `main()` closes SPI1 before the handover on every path (success, timeout and failure), in addition to stopping TMR1 and UART1
- Application `program` region ends below the IRT-owned rate limiting storage (0x83E000 on 256 KB devices, 0x87E000 on 512 KB devices); a build-time `ASSERT` in each application linker script fails the build if it is exceeded
- All linker scripts carry the Apache License 2.0 notice; the corrupted `AS IS.` licence text in the MCC-generated files was corrected

#### NVM Operations
- `NVM_PageErase` reads back all 1024 words of the erased 4 KB page; `NVM_WordWrite` compares all four 32-bit words of the 128-bit write
- New error code `STATUS_ERROR_NVM_VERIFY_FAILED` (0x24), appended so existing error code values are unchanged

#### Debug Logging
- Added `debug_log.h` with compile-time log levels (`LOG_LEVEL_NONE`, `LOG_LEVEL_ERROR`, `LOG_LEVEL_WARN`, `LOG_LEVEL_INFO`, `LOG_LEVEL_DEBUG`); the default is `LOG_LEVEL_INFO`
- Setting `LOG_LEVEL` to `LOG_LEVEL_NONE` compiles all logging out

#### Rate Limiting
- Maximum of 3 failed authentication attempts, followed by a 20-second lockout that persists across reset
- Two-slot storage in the FPR1 region (0x87E000 / 0x87F000 on 512 KB devices, 0x83E000 / 0x83F000 on 256 KB devices), each slot in its own 4 KB page, so a power loss during a save leaves one valid copy; if both slot pages are erased (for example with a programmer) the device starts unlocked, as on first boot
- Corrupt state fails closed (device locked)







