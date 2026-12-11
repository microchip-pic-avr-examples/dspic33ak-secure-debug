<picture>
    <source media="(prefers-color-scheme: dark)" srcset="images/microchip_logo_white_red.png">
 <source media="(prefers-color-scheme: light)" srcset="images/microchip_logo_black_red.png">
    <img alt="Microchip Logo." src="images/microchip_logo_black_red.png">
</picture>

# dsPIC33A Secure Debug

> This repository contains example IRT firmware projects that implement the **Secure Debug** feature for the dsPIC33AK family using a two-project architecture:
>
> **1. IRT (Immutable Root of Trust) Projects:**
> - Authentication firmware in protected memory region
> - **Implements ECDSA P&#8209;384 cryptographic challenge-response authentication**
> - Device security configuration and secure debug management
> - Manages control transfer to application after authentication
>
> **2. Application Projects:**
> - Simple user application firmware running outside the IRT protected region (no crypto)
> - LED toggle and UART output to demonstrate successful execution
> - Shows proper IVT relocation and memory layout implementation
> - Demonstrates application execution after IRT authentication completes
>
> **All projects are demonstration examples** for learning and reference purposes only.

---

## Table of Contents

1. [Overview](#1-overview)
   - [1.1 Secure Debug Benefits](#11-secure-debug-benefits)
   - [1.2 How Secure Debug Works](#12-how-secure-debug-works)
   - [1.3 Secure Debug Configuration Requirements](#13-secure-debug-configuration-requirements)
   - [1.4 Scope of IRT Firmware Projects](#14-scope-of-irt-firmware-projects)
2. [Tools & Requirements](#2-tools--requirements)
   - [2.1 Software](#21-software)
   - [2.2 Hardware](#22-hardware)
      - [2.2.1 Debugger/Programmer Tools](#221-debuggerprogrammer-tools)
      - [2.2.2 Hardware Requirements by Project](#222-hardware-requirements-by-project)
3. [Firmware Architecture Overview](#3-firmware-architecture-overview)
   - [3.1 IRT and Application Projects Architecture](#31-irt-and-application-projects-architecture)
      - [3.1.1 Example IRT Firmware Projects](#311-example-irt-firmware-projects)
      - [3.1.2 Example Application Projects](#312-example-application-projects)
      - [3.1.3 Application Configuration](#313-application-configuration)
      - [3.1.4 Build and Integration Workflow](#314-build-and-integration-workflow)
   - [3.2 Linker Configuration and Memory Layout](#32-linker-configuration-and-memory-layout)
      - [3.2.1 Overview](#321-overview)
      - [3.2.2 IRT Project Memory Layout](#322-irt-project-memory-layout)
      - [3.2.3 Application Project Memory Layout](#323-application-project-memory-layout)
      - [3.2.4 Execution Sequence and Control Transfer](#324-execution-sequence-and-control-transfer)
      - [3.2.5 Critical Memory Constraints](#325-critical-memory-constraints)
4. [Hardware Configuration and Setup](#4-hardware-configuration-and-setup)
   - [4.1 Hardware Configuration](#41-hardware-configuration)
      - [4.1.1 UART Configuration](#411-uart-configuration-debug-logging-and-status-monitoring)
      - [4.1.2 SPI Configuration](#412-spi-configuration-secure-authentication-communication)
   - [4.2 Hardware Setup](#42-hardware-setup)
      - [4.2.1 Debugger Setup](#421-debugger-setup)
   - [4.3 Hardware Connections](#43-hardware-connections)
      - [4.3.1 Curiosity Platform Board Setup](#431-curiosity-platform-board-setup)
      - [4.3.2 Curiosity Nano Board Setup](#432-curiosity-nano-board-setup)
5. [Pre-Build Stage](#5-pre-build-stage)
   - [5.1 Pre-Build Configuration in MPLAB X IDE](#51-pre-build-configuration-in-mplab-x-ide)
   - [5.2 Pre-Build Script Execution](#52-pre-build-script-execution)
      - [5.2.1 Configuring Public Key Storage Address](#521-configuring-public-key-storage-address)
   - [5.3 Programming the Device](#53-programming-the-device)
6. [dsPIC33A Secure Debug Authentication Script Usage Guide](#6-dspic33a-secure-debug-authentication-script-usage-guide)
   - [6.1 Secure Debug Authentication Script Dependencies](#61-secure-debug-authentication-script-dependencies)
   - [6.2 Installing Python Dependencies](#62-installing-python-dependencies)
   - [6.3 Prerequisites](#63-prerequisites)
   - [6.4 Running the Script](#64-running-the-script)
   - [6.5 Input Arguments Required to Run the Script](#65-input-arguments-required-to-run-the-script)
      - [6.5.1 Debugger Tool](#651-debugger-tool)
      - [6.5.2 Device Name](#652-device-name)
      - [6.5.3 Private Key File Path](#653-private-key-file-path)
      - [6.5.4 Additional Arguments](#654-additional-arguments)
   - [6.6 Execution Flow and Script Operation](#66-execution-flow-and-script-operation)
      - [6.6.1 Script Initialization](#661-script-initialization)
      - [6.6.2 Enter IRT Interactive Mode and User Confirmation](#662-enter-irt-interactive-mode-and-user-confirmation)
      - [6.6.3 IRT Authentication Flow](#663-irt-authentication-flow)
      - [6.6.4 Receive Challenge from Device](#664-receive-challenge-from-device)
      - [6.6.5 Compute Hash and Sign the Challenge](#665-compute-hash-and-sign-the-challenge)
      - [6.6.6 Send Signature to Device](#666-send-signature-to-device)
      - [6.6.7 Device Verifies Signature](#667-device-verifies-signature)
      - [6.6.8 IRT Completes and Transfers Control to Application](#668-irt-completes-and-transfers-control-to-application)
      - [6.6.9 Script Completes](#669-script-completes)
      - [6.6.10 Post-Authentication: Start Debugging](#6610-post-authentication-start-debugging)
   - [6.7 Technical Details: Rate Limiting, IRT Interactive Mode, ICSP Mode Entry, and MCHR](#67-technical-details-rate-limiting-irt-interactive-mode-icsp-mode-entry-and-mchr)
      - [6.7.1 Rate Limiting Overview](#671-rate-limiting-overview)
      - [6.7.2 What is IRT Interactive Mode?](#672-what-is-irt-interactive-mode)
      - [6.7.3 IRT Interactive Mode Special Access Privileges](#673-irt-interactive-mode-special-access-privileges)
      - [6.7.4 IRT Interactive Mode Use Cases](#674-irt-interactive-mode-use-cases)
      - [6.7.5 ICSP Lines Used for Communication](#675-icsp-lines-used-for-communication)
      - [6.7.6 IRT Interactive Mode Entry Sequence: MCHR](#676-irt-interactive-mode-entry-sequence-mchr)
   - [6.8 Debug Access Behavior](#68-debug-access-behavior)
   - [6.9 Launching the Debugger for Secure Debug](#69-launching-the-debugger-for-secure-debug)
      - [6.9.1 Prerequisites](#691-prerequisites)
      - [6.9.2 What is BKBUG?](#692-what-is-bkbug)
      - [6.9.3 Enable Launch Debugger Option](#693-enable-launch-debugger-option)
      - [6.9.4 Launch Debugger](#694-launch-debugger)
      - [6.9.5 Error: Authentication Not Done](#695-error-authentication-not-done)
7. [Notes](#7-notes)

---

<a name="1-overview"></a>
## 1 Overview

When a device is released to production, leaving the debug port open can introduce security risks. Unauthorized users may gain access to the device and potentially read or modify the firmware, exposing sensitive intellectual property (IP) or compromising system functionality.

The dsPIC33AK family provides built-in security features that permanently lock external Flash programming and erase operations,
safeguarding production firmware against tampering and unauthorized modifications.

However, while these protections secure the device, they also prevent standard external debugging or firmware updates during field service or failure analysis.

To balance security with serviceability, the dsPIC33AK family provides a **Secure Debug** feature.

<a name="11-secure-debug-benefits"></a>
### 1.1 Secure Debug Benefits

1. Protects device firmware and intellectual property
2. Blocks unauthorized external debug or test mode access
3. Allows controlled access for trusted service teams
4. Enables field diagnostics and failure analysis when needed

<a name="12-how-secure-debug-works"></a>
### 1.2 How Secure Debug Works

1. External debug tools must **authenticate successfully** before gaining access
2. Without valid authentication, the device **remains locked**
3. Unauthorized debug operations are prevented

This approach ensures that devices remain secure in production while still allowing authorized personnel to safely perform debugging, maintenance, and updates when required.

<a name="13-secure-debug-configuration-requirements"></a>
### 1.3 Secure Debug Configuration Requirements

The following table lists **all mandatory conditions** that must be satisfied to enable the Secure Debug feature. If any condition is not met, secure debug will **NOT** be enabled.

| # | Configuration Requirement | Value/Setting | Description |
|---|---------------------------|---------------|-------------|
| 1 | **IRT Defined, Configured, and Programmed** | Required | IRT must be enabled with the `FIRT_IRT` config bit (`#pragma config FIRT_IRT = ON`); by default IRT is disabled and the IRT regions are not protected. The IRT region must be defined using FPR registers (FPR0ST_START and FPR0END_END are offset values). Example: FPR0ST_START = 0x00 → IRT start = 0x800000, FPR0END_END = 0x0F → IRT end = 0x80FFFF. IRT firmware must be built and programmed into this protected region. |
| 2 | **FSECDBG_SECDBG Config Bit** | ON (Enabled) | Secure Debug configuration bit in device config bits |
| 3 | **FWPUCB_WPUCB Config Bit** | `0x5B9B12E4` | UCB (User Configuration Block) write protection - prevents further config changes |

**⚠️ Critical Notes:**
- During **development**: Leave `FWPUCB_WPUCB` commented out to allow reprogramming
- For **production**: Uncomment `#pragma config FWPUCB_WPUCB = 0x5B9B12E4` to enforce protection
- All conditions must be verified before deployment
- Check EAA (External Access Authorization) bit in IRTCTRL register: EAA = 0 before authentication confirms the device is locked and secure debug is active; EAA = 1 after successful authentication

<a name="14-scope-of-irt-firmware-projects"></a>
### 1.4 Scope of IRT Firmware Projects

These example IRT firmware projects **demonstrate only the Secure Debug feature**. They are intentionally focused and minimal to clearly illustrate the secure debug implementation.

**What These Examples Include:**
- ✅ Secure Debug authentication using ECDSA P&#8209;384
- ✅ IRT Interactive Mode communication protocol implementation
- ✅ Challenge-response cryptographic verification
- ✅ IRT firmware structure and configuration
- ✅ Rate limiting and timeout mechanisms

**What These Examples Do NOT Include:**
- ❌ Firmware update / Over-The-Air (OTA) update functionality
- ❌ Boot verification / Secure boot implementation
- ❌ Complete production application logic
- ❌ Advanced error recovery mechanisms
- ❌ Multi-stage boot loader

**Purpose:** These are reference implementations for learning and integrating Secure Debug into your own applications. For production deployments, you would typically combine secure debug with other IRT features like secure boot and firmware update.

---

<a name="2-tools--requirements"></a>
## 2 Tools & Requirements

The following tools, software, and hardware are required to build the IRT program and debug the project.

<a name="21-software"></a>
### 2.1 Software

1. **MPLAB® X IDE** v6.35
2. **XC&#8209;DSC Compiler** v3.31.0 or higher
3. **dsPIC33AK-MP_DFP** (Device Family Pack) – v1.5.269 or above
4. **PICkit® 5 Tool Pack** – v3.0.1195 or above
5. **OpenSSL** – Required for ECDSA key pair generation during pre-build stage
6. **Secure Debug Script Utils** – A Python script present in the secure-debug-utils folder, used to authenticate the device and enable secure debug access
7. **Tera Term** or any equivalent serial terminal application
   - Baud Rate: 115200
   - Data Bits: 8
   - Parity: None
   - Stop Bits: 1
8. **Python** – v3.12.2 (from Python Software Foundation)

<a name="22-hardware"></a>
### 2.2 Hardware

<a name="221-debuggerprogrammer-tools"></a>
#### 2.2.1 Debugger/Programmer Tools

The following Microchip debugger tools are used for testing the secure debug feature with the IRT firmware projects:

- **PICkit® 5**
- **PKOB4** (for dsPIC33A Curiosity Platform Development Board) 


<a name="222-hardware-requirements-by-project"></a>
#### 2.2.2 Hardware Requirements by Project

The table below lists the specific hardware requirements for all example projects (IRT and application):

| IRT Project | Application Project | Target Device | Target Board | Compatible Debugger | Notes |
|-------------|--------------------------|-------------------|--------------|---------------------|-------|
| **dspic33a-curiosity-nano/<br>dspic33ak-secure-debug-curiosity-nano.X** | **dspic33a-curiosity-nano/<br>dspic33ak-demo-application.X** | dsPIC33AK512MPS506 | dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit | PICkit® 5 | Curiosity Nano has onboard PKOB Nano debugger which **does not support IRT Interactive Mode entry**. Use external PICkit® 5. See [PICKit5 Connections](dspic33a-curiosity-nano/PICKit5_Connections.md) for wiring. |
| **dspic33ak256mps306/<br>dspic33ak-secure-debug.X** | **dspic33ak256mps306/<br>dspic33ak-demo-application.X** | dsPIC33AK256MPS306 DIM | dsPIC33A Curiosity Platform Development Board | PICkit® 5, PKOB4 | PKOB4: Onboard debugger (no external connection). PICkit® 5: External, connect to ICSP header. |
| **dspic33ak512mps512/<br>dspic33ak-secure-debug.X** | **dspic33ak512mps512/<br>dspic33ak-demo-application.X** | dsPIC33AK512MPS512 DIM | dsPIC33A Curiosity Platform Development Board | PICkit® 5, PKOB4 | PKOB4: Onboard debugger (no external connection). PICkit® 5: External, connect to ICSP header. |

**Additional Hardware Notes:**
- **Curiosity Nano boards:** Onboard PKOB Nano debugger does NOT support IRT Interactive Mode entry. External PICkit® 5 required.
- **Curiosity Platform boards:** 
  - **PKOB4:** Onboard debugger, no external connection required
  - **PICkit® 5:** External debugger, requires connection to ICSP header
- **Device Revision:** dsPIC33AK512MPS512 and dsPIC33AK512MPS506 devices require silicon revision **0x2 or higher** for secure debug feature.

---

<a name="3-firmware-architecture-overview"></a>
## 3 Firmware Architecture Overview

<a name="31-irt-and-application-projects-architecture"></a>
### 3.1 IRT and Application Projects Architecture

This repository implements a **two-project approach** for complete secure debug demonstration:

1. **IRT (Immutable Root of Trust) Projects** – Authentication firmware in protected memory
2. **Application Projects** – Example user application firmware running outside IRT region

<a name="311-example-irt-firmware-projects"></a>
#### 3.1.1 Example IRT Firmware Projects

The following IRT firmware projects implement secure debug authentication:

1. `dspic33a-curiosity-nano/dspic33ak-secure-debug-curiosity-nano.X` – IRT project for Curiosity Nano board
2. `dspic33ak256mps306/dspic33ak-secure-debug.X` – IRT project for dsPIC33AK256MPS306 device
3. `dspic33ak512mps512/dspic33ak-secure-debug.X` – IRT project for dsPIC33AK512MPS512 device

**IRT Project Features:**
- Located in protected Flash region (0x800000 - 0x80FFFF)
- Implements ECDSA P&#8209;384 challenge-response authentication
- **Configures ALL device configuration bits** (FPR, FSECDBG, FWPUCB, FICD, etc.) - application projects inherit these settings
- Manages secure debug entry and authentication flow
- Stops IRT peripherals, relocates IVT, sets DONE bit to lock IRT
- Transfers control to the application through its reset vector (the word at 0x810000), so the application's C runtime runs before its `main()`

<a name="312-example-application-projects"></a>
#### 3.1.2 Example Application Projects

The following application projects run outside the IRT protected region:

1. `dspic33a-curiosity-nano/dspic33ak-demo-application.X` – Application for Curiosity Nano board
2. `dspic33ak256mps306/dspic33ak-demo-application.X` – Application for dsPIC33AK256MPS306 device
3. `dspic33ak512mps512/dspic33ak-demo-application.X` – Application for dsPIC33AK512MPS512 device

**Application Features:**
- Located outside IRT region (starts at 0x810000 with its interrupt vector table; code follows at 0x811000)
- Entered through its own C runtime start-up (`__reset`), so initialised and zero-initialised globals are set up before `main()`
- Relocated interrupt vector table to application region (0x810000)
- Simple LED toggle application to demonstrate successful execution
- UART output to indicate application is running
- Cannot access or modify IRT region after DONE bit is set

<a name="313-application-configuration"></a>
#### 3.1.3 Application Configuration

The application projects require specific MPLAB X IDE configuration for IVT relocation.

1. **IVT Relocation Linker Option** (Already configured in `nbproject/configurations.xml`):
   ```xml
   <property key="oXC16ld-extra-opts" value="-Wl,--ivt=0x810000"/>
   ```
   - This linker option tells the compiler to place the application's interrupt vector table at address **0x810000**
   - Located in: `Project Properties → XC-DSC → xc-dsc-ld → Additional Options`
   - Must match `APPLICATION_IVT_BASE_ADDRESS` defined in `common.h`

2. **Runtime IVT Base Configuration** (Performed by the IRT firmware before jumping to the application):
   ```c
   __builtin_setIVTBASE((void *)APPLICATION_IVT_BASE_ADDRESS);  // 0x810000
   ```
   - This runtime call is performed by the IRT firmware in `main()` before jumping to the application
   - Sets the CPU's IVTBASE register to point to the relocated IVT
   - The application does NOT need to call this again (already done by IRT)

**Important Notes:**
- The linker option (`--ivt=0x810000`) tells the **compiler** where to place the IVT during build
- The runtime call (`__builtin_setIVTBASE()`) tells the **CPU** where to find the IVT during execution
- Both must use the same address (0x810000 / APPLICATION_IVT_BASE_ADDRESS)
- IRT performs the runtime IVT relocation before transferring control to the application
- All memory addresses shown are demonstration values and can be customized for your application requirements

<a name="314-build-and-integration-workflow"></a>
#### 3.1.4 Build and Integration Workflow

The application project is already configured as a **loadable project** within each of the example IRT projects listed in [Section 3.1.1 Example IRT Firmware Projects](#311-example-irt-firmware-projects). This approach simplifies the build process by automatically building both projects and combining their hex files into a single unified binary.

**Configure Application as Loadable Project (custom projects only)**

The example projects need no extra setup. Follow these steps only when creating your own IRT or application project, to add the application project as a loadable project to the IRT project:

1. Open the IRT project in MPLAB X IDE (e.g., `dspic33a-curiosity-nano/dspic33ak-secure-debug-curiosity-nano.X`)
2. Right-click on the IRT project in the Projects window and select **Properties**
3. In the Project Properties dialog, select **Loading** from the left panel
4. Click **Add Loadable Project** and browse to select the corresponding application project (e.g., `dspic33a-curiosity-nano/dspic33ak-demo-application.X`)
5. Verify the application project appears in the loadable projects list and click **OK** to save

The application project is now linked to the IRT project, and MPLAB X IDE automatically manages the build dependencies. Both projects are built together when you build the IRT project, with hex files automatically combined into one unified binary.

**Build Process**

When you build the IRT project, the following occurs:
- Pre-build: Creates a demo public/private key pair if one does not already exist (existing keys in `ecdsaKeys/keystore` are reused)
- Builds IRT firmware with secure debug authentication
- Automatically builds the loadable application project
- Combines both hex files (IRT + Application) into single output
- Merges debug files (COFF/ELF) for unified debugging

**Build Output**

- **IRT Firmware:**
  - Authentication firmware in protected region (0x800000 - 0x80FFFF)
  - Device security configuration (FPR, FSECDBG, FWPUCB, FICD)
  - Control transfer logic (DONE bit, IVT relocation, jump to application)

- **Application Firmware:**
  - User application with relocated IVT at 0x810000
  - Entered through the reset-vector word at APPLICATION_RESET_VECTOR_ADDRESS (0x810000), which holds the address of the application's `__reset`
  - LED toggle and UART output demonstration

**Programming**

Program the combined hex file to the device. The single unified hex file contains both IRT and Application code, with memory separation automatically maintained. No manual hex file merging is required.

> **Note:** These example projects are for **demonstration and learning purposes**. They show the complete secure debug implementation including the two-project architecture. For your own application, you can adapt the IRT project for authentication and integrate your own application firmware following the same memory layout and linker configuration.

---

<a name="32-linker-configuration-and-memory-layout"></a>
### 3.2 Linker Configuration and Memory Layout

> **Note:** All memory configurations and linker file changes described in this section are implemented specifically for the **Demo application and IRT demo projects** included in this repository. These memory layouts and settings can be modified and customized based on user application requirements.

> **Note: Single-partition example.** The example IRT and application projects are written for the device in **single-partition mode**. The linker scripts still contain the `#ifdef __DUAL_PARTITION` sections from the Microchip device linker script, but none of the projects defines `__DUAL_PARTITION`, so those sections are not used in any build. They are **not supported or tested** with this example, and their `program` regions do not reflect the IRT and application layout described below. Using dual-partition (dual boot) mode would need its own layout for the IRT, the application and the protected regions, which is outside the scope of this example.

<a name="321-overview"></a>
#### 3.2.1 Overview

The secure debug implementation uses a dual-firmware architecture with separate linker configurations for IRT (Immutable Root of Trust) and Application projects. Understanding the memory layout is critical for proper integration and avoiding conflicts.

<a name="322-irt-project-memory-layout"></a>
#### 3.2.2 IRT Project Memory Layout

The IRT firmware occupies the protected region at the start of Flash memory. The memory layout depends on the XC&#8209;DSC compiler version:

**For XC&#8209;DSC v3.20 or Higher (Recommended):**

| Region | Address Range | Size | Description |
|--------|---------------|------|-------------|
| **Reset Vector** | 0x800000 - 0x800003 | 4 bytes | Device reset entry point |
| **IRT Program** | 0x800004 - 0x80FFDF | ~64 KB - 32 bytes | IRT IVT + IRT firmware code (authentication) - IVT and code share same region |
| **Reserved** | 0x80FFE0 - 0x80FFFF | 32 bytes | Reserved region |
| **IRT Total** | 0x800000 - 0x80FFFF | 64 KB | Complete protected IRT region |

**For XC&#8209;DSC Versions Below v3.20:**

| Region | Address Range | Size | Description |
|--------|---------------|------|-------------|
| **Reset Vector** | 0x800000 - 0x800003 | 4 bytes | Device reset entry point |
| **IRT IVT** | 0x800004 - 0x800FFF | ~4 KB | IRT interrupt vector table (separate allocation) |
| **IRT Code** | 0x801000 - 0x80FFDF | ~60 KB - 32 bytes | IRT firmware (authentication) |
| **Reserved** | 0x80FFE0 - 0x80FFFF | 32 bytes | Reserved region |
| **IRT Total** | 0x800000 - 0x80FFFF | 64 KB | Complete protected IRT region |

**Compiler Version Impact on IRT Space:**

⚠️ **Important:** The available IRT code space varies depending on the compiler version:

- **XC&#8209;DSC v3.20 or higher:**
  - IRT code region: 0x800004 - 0x80FFDF (~64 KB - 32 bytes)
  - Full IRT region is available for code
  - IVT and code share the same memory region
  
- **XC&#8209;DSC version below v3.20:**
  - IRT IVT region: 0x800004 - 0x800FFF (~4 KB, separate allocation)
  - IRT code region: 0x801000 - 0x80FFDF (~60 KB - 32 bytes)
  - Reduced IRT code space due to separate IVT allocation


> **Note:** All demo projects in this repository have been tested with the recommended compiler version (XC&#8209;DSC v3.20 or higher) to utilize the full IRT code space.

**Key Points:**
- IRT region is protected by FPR (Flash Protection Registers)
- Contains `main()` and `IRT_Secure_Debug_App()` functions
- Last 32 bytes (0x80FFE0-0x80FFFF) are a reserved region
- Once DONE bit is set, IRT region becomes locked until the next reset (inaccessible)
- All configuration fuses (FCP, FICD, FSECDBG, etc.) are managed by IRT project only

<a name="323-application-project-memory-layout"></a>
#### 3.2.3 Application Project Memory Layout

The application firmware must be located outside the IRT protected region:

| Region | Address Range | Size | Description |
|--------|---------------|------|-------------|
| **Application IVT** | 0x810000 - 0x810FFF | 4 KB | Relocated interrupt vector table |
| **Application Code** | 0x811000 up to the rate limiting storage | Variable | Application code region (ends where the rate limiting storage starts, see below) |
| **Entry Point** | 0x810000 | 4 bytes | First word of the application IVT. Holds the address of the application's `__reset` (C runtime start-up), which then calls `main()`. `main()` itself is not at a fixed address |
| **Rate Limiting Storage** | 0x87E000 - 0x87FFFF (512 KB devices) / 0x83E000 - 0x83FFFF (256 KB devices) | 8 KB | Two 4 KB pages owned by the IRT (FPR1). **Not available to the application** |

**Application code size limit (linker script):**

The application linker script caps the `program` region so that application code cannot be linked into the rate limiting storage pages. The pages are execute-disabled and writable only by the IRT.

| Device | `program` ORIGIN | `program` LENGTH | Application code ends at |
|--------|------------------|------------------|--------------------------|
| dsPIC33AK512MPS512 / dsPIC33AK512MPS506 | 0x811000 | 0x6D000 | 0x87E000 |
| dsPIC33AK256MPS306 | 0x811000 | 0x2D000 | 0x83E000 |

The application linker scripts also contain a build-time `ASSERT` that fails the link if `ORIGIN(program) + LENGTH(program)` ever exceeds the start of the rate limiting storage. If you change `FPR1ST_START` in the IRT project, change this limit to the same address.

**Key Points:**
- Application IVT starts immediately after IRT at 0x810000 (not standard 0x800004)
- IVTBASE is relocated to application region (0x810000) by IRT firmware (see [Section 3.2.4 Execution Sequence and Control Transfer](#324-execution-sequence-and-control-transfer))
- Application entry is the reset-vector word at 0x810000 (defined in `common.h` as `APPLICATION_RESET_VECTOR_ADDRESS`). The IRT reads the address stored there (the application's `__reset`) and calls it
- No gap required between IRT end (0x80FFFF) and application IVT start (0x810000)
- Application cannot modify configuration fuses or IRT region
- Application code must stay below the rate limiting storage (0x87E000 on 512 KB devices, 0x83E000 on 256 KB devices); the linker script enforces this

<a name="324-execution-sequence-and-control-transfer"></a>
#### 3.2.4 Execution Sequence and Control Transfer

```
1. Device Reset (0x800000)
   ↓
2. main() Executes in IRT Region
   ↓
3. Call IRT_Secure_Debug_App()
   ├─ If IACT mode set: Perform authentication
   ├─ Challenge-response with ECDSA P&#8209;384
   ├─ Rate limiting and timeout protection
   └─ On success: Set DBG=1, EAA=1, Clear BKBUG (Background Debug Enable fuse bit)
   ↓
4. Return to main()
   ↓
5. Stop IRT Peripherals (SPI1, TMR1, UART1)
   ↓
6. Relocate IVT to Application Region
   │  __builtin_setIVTBASE(0x810000)
   ↓
7. Set DONE Bit (Prepare IRT Lock)
   │  IRTCTRLbits.DONE = 1 (firmware-writable, marks IRT execution complete)
   ↓
8. Call the Application's Reset Vector (word at 0x810000)
   │  Via a function pointer placed at 0x810000; runs the application's __reset, then main()
   ↓
9. PLCK Bit Automatically Set
   │  First instruction fetch outside IRT region → PLCK=1 (IRT partition locked)
   ↓
10. Application Runs (Infinite Loop)
```

**Critical Requirements:**
- **DONE Bit:** Firmware-writable register bit in IRTCTRL. Set by IRT firmware at end of execution. MUST be set BEFORE jumping to application code.
- **Peripheral Shutdown:** All IRT peripherals MUST be stopped before setting DONE bit
- **IVT Relocation:** IVT relocation MUST complete before DONE bit is set
- **Automatic Partition Lock:** After setting DONE bit and jumping to application, the first instruction fetch outside the IRT region (beyond 0x80FFFF) automatically sets PLCK=1, locking the IRT partition until the next reset
- **Post-Lock Behavior:** After PLCK=1, IRT code cannot execute; attempting to access IRT region triggers address error exception

<a name="325-critical-memory-constraints"></a>
#### 3.2.5 Important Memory Requirements

⚠️ **IRT Project:**
1. Code must NOT exceed 0x80FFDF (64 KB - 32 bytes reserved)
2. **Reserved Region:** Last 32 bytes (0x80FFE0-0x80FFFF) are reserved and must not be used. Hardware requirement: at least 32 bytes of separation between the end of the IRT firmware and the start of the application firmware, so the application code is not prefetched before the DONE bit is set
3. **DONE Bit:** Must be set by firmware via `IRTCTRLbits.DONE = 1` after authentication completes, before jumping to application
4. Must stop all peripherals before setting DONE bit
5. Must configure IVTBASE via `__builtin_setIVTBASE(0x810000)` before jumping to application

⚠️ **Application Project:**
1. Application entry is the reset-vector word at 0x810000 (APPLICATION_RESET_VECTOR_ADDRESS in common.h); it must hold the address of the application's `__reset`, which the linker writes. Do not pin `main()` to a fixed address
2. Application IVT starts at 0x810000 (APPLICATION_IVT_BASE_ADDRESS in common.h)
3. IVTBASE is set by IRT firmware before control transfer (application does NOT need to set this; the application's `__reset` writes the same value again when it starts; see [Section 3.2.4 Execution Sequence and Control Transfer](#324-execution-sequence-and-control-transfer))
4. Cannot access program flash below 0x810000 (the IRT region); RAM and peripheral registers remain accessible as normal
5. Cannot modify configuration fuses (managed by IRT)
6. Cannot read or execute IRT code after DONE bit set
7. Application code must end before the rate limiting storage (0x87E000 on 512 KB devices, 0x83E000 on 256 KB devices). The `program` region in the application linker script is sized to this limit (LENGTH 0x6D000 / 0x2D000), and an `ASSERT` fails the build if it is exceeded
8. Cannot write the rate limiting storage pages; they are writable only by the IRT (FPR1, RTYPE=IRT)

---

<a name="4-hardware-configuration-and-setup"></a>
## 4 Hardware Configuration and Setup

<a name="41-hardware-configuration"></a>
### 4.1 Hardware Configuration

<a name="411-uart-configuration-debug-logging-and-status-monitoring"></a>
#### 4.1.1 UART Configuration (Debug Logging and Status Monitoring)

Select the appropriate **UART RX** and **UART TX** pins for serial communication.

**UART Purpose and Usage:**
- **Primary Use:** Debug logging, status monitoring, and error reporting
- **Direction:** One-way communication (device to host via serial terminal)
- **Baud Rate:** Configure as per your terminal application (typically 115200)

**What UART Displays:**
1. **IRTCTRL Register Status** – Shows the state of secure debug control registers including:
   - EAA (External Access Authorization) bit status
   - DBG (Debug access) bit status
   - IACT (IRT Interactive mode) bit status
   
2. **Authentication Status** – Real-time feedback during secure debug authentication process

3. **Error Reporting** – Detailed error messages for troubleshooting:
   - Timeout errors
   - Rate limiting violations
   - Authentication failures
   - Communication errors
   - Other diagnostic information

4. **Test Mode Data (Optional)** – The `ENABLE_TEST_MODE` macro is present in the `common.h` file but is commented out by default. Uncommenting this macro enables detailed logging of the following data:
   - Random numbers generated for challenge
   - Signature data received from the host
   - Protocol exchange information for debugging

**Note:** UART is **NOT used** for secure debug authentication. It is only for human-readable diagnostic output.

<a name="412-spi-configuration-secure-authentication-communication"></a>
#### 4.1.2 SPI Configuration (Secure Authentication Communication)

Configure SPI communication using the ICSP (In-Circuit Serial Programming) pins:
1. **PGC** — SPI Clock
2. **PGD** — Shared SPI Data line (bidirectional)
3. Configure the SPI peripheral for **half-duplex operation** to accommodate the single bidirectional PGD data line

**SPI Purpose and Usage:**
- Secure debug authentication
- IRT Interactive Mode communication
- Bidirectional challenge-response data exchange between the debugger tool and the IRT firmware

**Important Notes:**
- **Half-duplex SPI configuration is a firmware design choice** and is not inherently related to IRT Interactive Mode. Half-duplex mode is selected because the ICSP interface uses a single bidirectional PGD line for both transmit and receive operations.
- For detailed technical explanation of why ICSP lines are used, pin mapping, and protocol details, see [Section 6.7.5 ICSP Lines Used for Communication](#675-icsp-lines-used-for-communication).

<a name="42-hardware-setup"></a>
### 4.2 Hardware Setup

<a name="421-debugger-setup"></a>
#### 4.2.1 Debugger Setup

**Supported Debugger Tools:**

All example projects support the following debugger/programmer tools for secure debug authentication:
- **PICkit® 5** (external debugger, all boards)
- **PKOB4** (onboard debugger for dsPIC33A Curiosity Platform Development Board)

**Required Setup Steps:**

1. **Connect Debugger to PC:**
   - Connect your debugger (PICkit® 5 or PKOB4) to your computer via USB

2. **Configure MPLAB X IDE:**
   - Open the example project in MPLAB X IDE
   - Go to **Project Properties → Conf → [Your Debugger Tool]**
   - Verify the debugger tool is selected
   - Default settings should be:
     - **Program Options:** Use default programming settings
     - **Power:** Target power can be supplied from debugger or external source
     - **Communication Speed:** Use default ICSP speed

3. **Verify Tool Connection:**
   - In MPLAB X IDE, check that the debugger is detected
   - Tool firmware should be up to date

<a name="43-hardware-connections"></a>
### 4.3 Hardware Connections

<a name="431-curiosity-platform-board-setup"></a>
#### 4.3.1 Curiosity Platform Board Setup

**For dsPIC33A Curiosity Platform Development Board:**

**Option 1: Using PKOB4 (Onboard Debugger)**
- The board has an onboard PKOB4 debugger
- No external connections required
- Connect the board to your PC via USB

**Option 2: Using PICkit® 5 (External Debugger)**
1. The board has a dedicated **ICSP header** (6-pin header)
2. If header pins are not installed, solder them to the ICSP header location
3. Connect PICkit® 5 to the ICSP header:
   - Align Pin 1 (indicated by arrow on PICkit® 5 connector) with Pin 1 on the board header
   - Ensure correct orientation to avoid reverse polarity

<a name="432-curiosity-nano-board-setup"></a>
#### 4.3.2 Curiosity Nano Board Setup

**For dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit:**

**⚠️ Important:** The Curiosity Nano board has an **onboard PKOB Nano debugger** that **does NOT support IRT Interactive Mode entry**. You must use an **external PICkit® 5** debugger.

**Wiring Requirements:**
- The PICkit® 5 connection is **not straightforward** on Curiosity Nano boards
- Custom wiring is required to connect PICkit® 5 to the device's ICSP pins
- Detailed pin-by-pin connection instructions are provided in: [PICKit5 Connections](dspic33a-curiosity-nano/PICKit5_Connections.md)

---

<a name="5-pre-build-stage"></a>
## 5 Pre-Build Stage

Pre-Build Stage is where we create the public and private key pairs used for authentication. The private key must be stored safely by the user, whereas the public key will be stored in the designated memory location.

> **⚠️ Save your private key before programming the device.** The key pair is created once, in `ecdsaKeys/keystore/` (`private_key.pem` and `public_key.pem`), and is reused on later builds. Cleaning the project in MPLAB X does not delete it. These files are excluded from git, so deleting the `keystore` folder manually or building from a fresh clone creates a **new** pair. A device programmed with the old public key will no longer accept the new private key. The generated keys are for demonstration only; use securely generated keys for production.

All pre-build and batch script files are located in the **ecdsaKeys** folder at the project root directory.

<a name="51-pre-build-configuration-in-mplab-x-ide"></a>
### 5.1 Pre-Build Configuration in MPLAB X IDE

To enable the pre-build step in **MPLAB X IDE**, configure the project as follows:

1. Right-click the **IRT project** (one of the projects listed above)
2. Select **Project Properties → Building**
3. In the **Building** tab, enable: **Execute this line before build**
4. Add the following command:

   ```
   cd ecdsaKeys && .${_/_}preBuild$(ShExtension) && cd ${ProjectDir}
   ```

   > **Note:** This command is valid only for the example IRT project.

<a name="52-pre-build-script-execution"></a>
### 5.2 Pre-Build Script Execution

During the pre-build stage, a batch script located inside the **ecdsaKeys** folder is executed.

When the script runs, it automatically generates:

1. **keystore/** –
   1. Contains the generated private and public key pair
   2. Keys are generated using **OpenSSL**

2. **generated_keystore.S**
   1. Assembly file containing the public key and its storage location
   2. Defines the memory location and embeds the public key contents
   3. The public key is programmed into Flash at the specified address

<a name="521-configuring-public-key-storage-address"></a>
#### 5.2.1 Configuring Public Key Storage Address

The public key storage address is defined in the `generate_keystore.py` file and must be customized based on your device and memory layout requirements.

**Current Default Address:** `0x80D000`

**How to Modify the Public Key Storage Address:**

1. **Locate the Configuration:**
   - Open: `<project>/ecdsaKeys/generate_keystore.py`
   - Find the line: `define_includes = "#define KEY_ADDRESS 0x80D000ul"`

2. **Update the Address:**
   ```python
   define_includes = "#define KEY_ADDRESS 0x<YOUR_ADDRESS>ul"
   ```
   - Replace `0x80D000` with your desired address in hexadecimal format
   - Example: `0x80C000`, `0x80D800`, etc.

3. **Verify Address Requirements:**
   - ✅ Must be **within the IRT protected region** (0x800000 - 0x80FFFF for 64KB IRT)
   - ✅ Must be **aligned to a 16-byte boundary** (addresses ending in 0x00, 0x10, 0x20, etc.), since the smallest Flash program unit is a 128-bit word
   - ✅ Must have **sufficient space** for the public key:
     - ECDSA P&#8209;256: ~64 bytes
     - ECDSA P&#8209;384: ~96 bytes
     - ECDSA P&#8209;521: ~132 bytes
   - ✅ Must **NOT overlap** with IRT code section or interrupt vector table
   - ✅ Must be below 0x80FFE0 (32-byte reserved region at end of IRT)

4. **Device-Specific Recommendations:**

   | Device | Board | Recommended Address | Notes |
   |--------|-------|-------------------|-------|
   | dsPIC33AK512MPS506 | Curiosity Nano | 0x80D000 | Default, sufficient space in 64KB IRT |
   | dsPIC33AK256MPS306 | Curiosity Platform | 0x80D000 | Default, 64KB IRT region |
   | dsPIC33AK512MPS512 | Curiosity Platform | 0x80D000 | Default, 64KB IRT region |

   > **Note:** These are demonstration addresses. Adjust based on your IRT code size and memory requirements.

5. **Update Related Files (if applicable):**
   - The IRT firmware reads the public key using the `KEY_ADDRESS` macro in `common/utils/read_public_key/read_public_key.c`. Update it to the same address used in `generate_keystore.py`:
     ```c
     #define KEY_ADDRESS 0x80D000ul
     ```
   - Update linker script if you have custom memory sections for the public key

6. **Rebuild the Project:**
   - After modifying `generate_keystore.py`, the next build will automatically:
     - Re-run the pre-build script
     - Generate `generated_keystore.S` with the new address
     - Link the public key at the specified address
     - Program the device with the correct address

<a name="53-programming-the-device"></a>
### 5.3 Programming the Device

1. Program the device with the generated IRT firmware image.
2. Example configuration:
   - **Start address:** 0x800000
   - **IRT region size:** 64 KB (0x800000 - 0x80FFFF)
   - **IRT code limit:** 0x80FFDF (last 32 bytes reserved)
   - **Reserved region:** 0x80FFE0 - 0x80FFFF (32 bytes, reserved)
3. These values can be customized using the linker script.

---

<a name="6-dspic33a-secure-debug-authentication-script-usage-guide"></a>
## 6 dsPIC33A Secure Debug Authentication Script Usage Guide

This section explains how to use the host-side authentication script to communicate with the device, authenticate with the **IRT firmware** running on the device, and enable external and debug access.

**⚠️ Critical Requirement:** The **IRT firmware** must first be built and programmed into the device before running the authentication script. Without the IRT firmware, secure debug authentication will not function.

<a name="61-secure-debug-authentication-script-dependencies"></a>
### 6.1 Secure Debug Authentication Script Dependencies

1. **cryptography** – v46.0.5
2. **libusb-package** - v1.0.30.0
3. **pyusb** - v1.3.1
4. **lxml** - v6.0.0

<a name="62-installing-python-dependencies"></a>
### 6.2 Installing Python Dependencies

This installation will be performed automatically during script execution if dependencies are missing. Refer to the contents below for manual installation.

Open a command prompt in the secure-debug-utils folder (where `requirements.txt` is located) and install all required packages using:

```
pip install -r requirements.txt
```

If multiple Python versions are installed:

```
python -m pip install -r requirements.txt
```

Verify installation:

```
pip list
```

Expected packages should include:

```
cryptography
libusb-package
lxml
pyusb
```

---

<a name="63-prerequisites"></a>
### 6.3 Prerequisites

Before running the script, ensure:

1. IRT firmware is already programmed into the device
2. Hardware connections are verified
3. Supported debugger/programmer is connected
4. Serial terminal is available to monitor logs
5. Private key file (from pre-build stage) is available on the host machine

<a name="64-running-the-script"></a>
### 6.4 Running the Script

Open a command line prompt in the secure-debug-utils folder and run the following command:

```
python secure-debug-utils.py --tool={DebuggerTool} --device={DeviceName} --privateKeyPath={PrivateKeyFilePath}

Command usage example:

python secure-debug-utils.py --tool=PICkit5 --device=dsPIC33AK512MPS506 --privateKeyPath=C:/private_key.pem
```

<a name="65-input-arguments-required-to-run-the-script"></a>
### 6.5 Input Arguments Required to Run the Script

<a name="651-debugger-tool"></a>
#### 6.5.1 Debugger Tool

`--tool`

The debugger tool can be PICkit® 5 or PKOB4. Refer to the following table for the available options:

| Argument name | Debugger Tool Name |
| ------------- | ----------- |
| PICkit5 | MPLAB PICkit® 5 |
| PKOB4 | PKOB4 (for Curiosity Platform Board) |

**⚠️ Important Note:**
- **PKOB Nano** (onboard debugger on dsPIC33 Curiosity Nano boards) is **NOT supported** by the authentication script
- For Curiosity Nano boards, you **must use an external PICkit® 5** debugger
- See [Section 4.3.2 Curiosity Nano Board Setup](#432-curiosity-nano-board-setup) for wiring instructions

<a name="652-device-name"></a>
#### 6.5.2 Device Name

`--device`

The target device name should be provided as input. Supported values:

- dsPIC33AK512MPS506
- dsPIC33AK256MPS306
- dsPIC33AK512MPS512

<a name="653-private-key-file-path"></a>
#### 6.5.3 Private Key File Path

`--privateKeyPath`

The private key file path must be passed using the `--privateKeyPath` argument. The private key file must be from the public and private key pair created during the pre-build stage of the IRT project. Using any other private and public key pair will result in authentication failure, and debug access will not be granted.

<a name="654-additional-arguments"></a>
#### 6.5.4 Additional Arguments

`--ptgDevicePath`

Optional path to the PTG (Programmer-To-Go) device template directory used by `secure-debug-utils`.

If this argument is not specified, the script automatically uses the default PTG template location relative to the script directory: `devices/templates/ptg_templates`. Use this argument if your `secure-debug-utils` installation uses a different devices folder structure than the default.

<a name="66-execution-flow-and-script-operation"></a>
### 6.6 Execution Flow and Script Operation

This section explains how the secure debug authentication script works from start to finish.

<a name="661-script-initialization"></a>
#### 6.6.1 Script Initialization

When you run the script:
```bash
python secure-debug-utils.py --tool=PICkit5 --device=dsPIC33AK512MPS506 --privateKeyPath=C:/private_key.pem
```

The script automatically:
1. Checks and installs missing Python dependencies (cryptography, pyusb, libusb-package, lxml)
2. Validates that the private key file exists
3. Connects to PICkit® 5 debugger via USB
4. Loads device-specific configuration and templates
5. Establishes communication with the target device

**Console Output:**
```
******************** STARTING PY-ICD PROGRAM *******************************
Scripts Supported :: [list of available commands]
```

<a name="662-enter-irt-interactive-mode-and-user-confirmation"></a>
#### 6.6.2 Enter IRT Interactive Mode and User Confirmation

The script sends the MCHR sequence to enter IRT Interactive Mode and establish SPI communication on ICSP pins (PGC/PGD). For detailed technical information about this mode and the MCHR entry sequence, see [Section 6.7 Technical Details](#67-technical-details-rate-limiting-irt-interactive-mode-icsp-mode-entry-and-mchr).

The script then prompts for user confirmation:
```
Press Y/y to continue or any other key to cancel for Authentication
```

- **Press Y or y** → Continues to authentication
- **Any other key** → Cancels and exits

Your response is sent to the device to initiate the authentication process.

<a name="663-irt-authentication-flow"></a>
#### 6.6.3 IRT Authentication Flow

Once the user confirms authentication, the IRT firmware (`IRT_Secure_Debug_App()`) executes the following sequence:

**Internal IRT Flow - Phase 1: Initialization**

1. **System Initialization** – Initialize UART, SPI, TRNG, TMR1 peripherals
2. **Status Report** – Print IRTCTRL register and BKBUG status via UART
3. **IACT Verification** – Check if `IRTCTRLbits.IACT` is set (IRT Interactive Mode active)
   - If IACT not set: Skip authentication, return immediately to `main()`
   - If IACT set: Proceed to rate limiting check

**Internal IRT Flow - Phase 2: Rate Limiting & Persistence**

4. **Load Rate Limiting State** – Load authentication attempt history from protected flash memory (FPR1)
   - See [Section 6.7.1 Rate Limiting Overview](#671-rate-limiting-overview) for complete rate limiting mechanism and persistence details

5. **Lockout Check** – Verify if device is currently locked from previous failed attempts
   - If **lockout active**: Check if 20-second timeout has elapsed
     - If timeout **expired**: Reset failure counter to 0, proceed with authentication
     - If timeout **not expired**: Wait for timeout or return to device idle state
   - If **no lockout**: Continue to authentication loop

**Internal IRT Flow - Phase 3: Challenge-Response Authentication**

6. **Authentication Loop** – Enter authentication sequence with rate limiting (max 3 failed attempts per 20-second window)

7. **Challenge Generation** – Generate 260-byte random challenge
   - 256 bytes from TRNG (True Random Number Generator)
   - 4 bytes device ID appended
   - Each challenge is unique per authentication attempt

8. **Challenge Transmission** – Send the 260-byte challenge to the debugger via SPI

9. **Challenge Hash** – Compute SHA&#8209;384 hash of the 260-byte challenge locally (the hash is not transmitted)

10. **Signature Reception** – Receive ECDSA P&#8209;384 signature (96 bytes) from debugger

11. **Signature Verification** – Verify signature using public key from keystore

**Internal IRT Flow - Phase 4: Response Handling**

12. **Verification Failure** – The failure counter is incremented and saved to protected flash (FPR1). After 3 failures the device locks for 20 seconds, and the lockout persists across resets. The IRT reports the error via UART and returns to the authentication loop (Step 6). See [Section 6.6.7 Device Verifies Signature](#667-device-verifies-signature) for details.

13. **Verification Success** – The failure counter is reset, **DBG = 1** and **EAA = 1** are set in the IRTCTRL register, BKBUG is cleared and `STATUS_SUCCESS` is returned to `main()`, which then closes the SPI peripheral. See [Section 6.6.7 Device Verifies Signature](#667-device-verifies-signature) for details.

<a name="664-receive-challenge-from-device"></a>
#### 6.6.4 Receive Challenge from Device

```
Receiving Acknowledgement...
```

The script:
1. Reads **260 bytes of random data** from the device via SPI
2. Device generates this random challenge using its hardware random number generator
3. Script polls the SPI line until all 260 bytes are received

```
Received Data Successfully...
```

<a name="665-compute-hash-and-sign-the-challenge"></a>
#### 6.6.5 Compute Hash and Sign the Challenge

```
Signing Success...
```

The script:
1. Computes **SHA&#8209;384 hash** of the received 260-byte challenge (matches device computation)
2. Loads your private key from the specified PEM file
3. Signs the SHA&#8209;384 hash using **ECDSA P&#8209;384** cryptographic algorithm
4. Generates a **96-byte signature** (48 bytes r component + 48 bytes s component)

<a name="666-send-signature-to-device"></a>
#### 6.6.6 Send Signature to Device

```
Signature Length in Bytes 96
0x12345678
0xABCDEF01
... (displays signature data being sent)
```

The script:
1. Splits the 96-byte signature into 24 chunks (4 bytes each)
2. Waits for device ready signal (0xFFFFFFFF) before sending each chunk
3. Sends each chunk via SPI with proper timing delays
4. Device receives all 24 chunks and reconstructs the full signature

**Rate Limiting Note:** If authentication fails (e.g., wrong private key), the device increments the failure counter stored in protected flash and locks for 20 seconds. This lockout **persists across power cycles**, so verify you have the correct private key before attempting again.

<a name="667-device-verifies-signature"></a>
#### 6.6.7 Device Verifies Signature

The device IRT firmware (`IRT_Secure_Debug_App()`) verifies the received signature:

1. **Extract Signature Components:**
   - Extracts 96-byte signature from SPI buffer
   - Parses into 48-byte r component and 48-byte s component (ECDSA P&#8209;384 format)

2. **Perform Cryptographic Verification:**
   - Uses stored public key from flash (0x80D000)
   - Verifies ECDSA P&#8209;384 signature against the SHA&#8209;384 hash of challenge
   - Cryptographic library validates mathematical relationship: r, s, hash, and public key

3. **Handle Verification Failure:**
   - Increments failed attempt counter in protected flash memory (FPR1)
   - Saves updated authentication state for persistence across resets
   - **If failure count reaches 3:**
     - Records lockout timestamp
     - Locks device for 20-second timeout period
     - Timeout persists across device resets and power cycles
   - Reports detailed error via UART with error code
   - Returns to authentication loop (waits for next challenge request or timeout)
   - ⚠️ **Critical:** Rate limiting is **persistent** – must wait full timeout before retrying

4. **Handle Verification Success:**
   - Resets failure counter to 0
   - Saves cleared state to flash (clears any previous lockout history)
   - Sets **DBG = 1** (Debug access enabled) in IRTCTRL register
   - Sets **EAA = 1** (External Access Authorization) in IRTCTRL register
   - Clears BKBUG bit in FICD register to enable background debugging
   - Returns `STATUS_SUCCESS` to `main()`, which closes the SPI peripheral (see [Section 6.6.8](#668-irt-completes-and-transfers-control-to-application))

<a name="668-irt-completes-and-transfers-control-to-application"></a>
#### 6.6.8 IRT Completes and Transfers Control to Application

After successful authentication, `IRT_Secure_Debug_App()` returns `STATUS_SUCCESS` to `main()`:

1. **Peripheral Shutdown**: `main()` stops all IRT peripherals
   - Closes SPI1 (debugger communication), on every path, including authentication failures and timeouts
   - Stops TMR1 (timing peripheral used by rate limiting)
   - Deinitializes UART1 (debug output)
   - ⚠️ **Critical:** Prevents IRT interrupt handlers from executing after IRT region is locked

2. **IVT Relocation**: `main()` relocates interrupt vector table to application region
   - Calls `__builtin_setIVTBASE(0x810000)` to set CPU's IVTBASE register
   - Points CPU to application's IVT at 0x810000 instead of IRT's IVT at 0x800004

3. **Mark IRT Complete**: `main()` sets DONE bit
   - Executes `IRTCTRLbits.DONE = 1` in IRTCTRL register
   - Signals to hardware that IRT execution is complete
   - Prepares for automatic PLCK bit activation

4. **Call the Application's Reset Vector**: `main()` transfers control to application code
   - Reads the word at 0x810000 (APPLICATION_RESET_VECTOR_ADDRESS), the address of the application's `__reset`, and calls it
   - `__reset` sets up the stack, copies initial values into `.data`, clears `.bss`, then calls the application's `main()`
   - Application firmware now executes

5. **Automatic IRT Partition Lock**: Hardware automatically sets PLCK bit
   - Upon the first instruction fetch outside the IRT region (beyond 0x80FFFF), hardware sets PLCK=1
   - PLCK=1 **locks the IRT partition until the next reset**
   - IRT region becomes inaccessible
   - Attempting to execute IRT code after PLCK=1 triggers address error exception
   - Rate limiting storage (0x87E000 - 0x87FFFF on 512 KB devices, 0x83E000 - 0x83FFFF on 256 KB devices) is also inaccessible to the application after PLCK=1 (FPR1 is an IRT region)

6. **Application Execution**: Application runs in main loop
   - LED toggle demonstration to show successful execution
   - UART output indicating application is running
   - Full debug access now available via PICkit® 5 (EAA=1, DBG=1)

**Monitor UART Output:**
- Check the serial terminal for complete authentication flow status
- IRTCTRL register status is printed (shows EAA, DBG, IACT bits)
- BKBUG status displayed before and after clearing
- Success or error messages with detailed status codes
- IRT reports "Jumping to application via reset vector at 0x..." before control transfer

<a name="669-script-completes"></a>
#### 6.6.9 Script Completes

```
**************************** END OF PROGRAM *****************************************
```

The script:
1. Waits 2 seconds for device to complete authentication and control transfer
2. Closes USB communication
3. Exits successfully (exit code 0)

**Device is now authenticated and ready for debugging!**

<a name="6610-post-authentication-start-debugging"></a>
#### 6.6.10 Post-Authentication: Start Debugging

After successful authentication:

1. **Device State:**
   - EAA = 1, DBG = 1
   - External debug access enabled
   - Ready for MPLAB X IDE debugging

2. **Next Steps:**
   - Open your project in MPLAB X IDE
   - Select PICkit® 5 as the debugger
   - Click **"Debug Project"** button
   - Debug session starts normally (breakpoints, stepping, variables)

3. **Authentication Persistence:**
   - Authentication remains valid until the next cold Reset (POR or BOR); MCLR, watchdog and software resets do not revoke it
   - No need to re-run script for multiple debug sessions
   - After a cold Reset (POR or BOR): Run script again to re-authenticate

**Troubleshooting:**
- If authentication fails, verify the private key matches the public key stored in the device
- Check UART terminal for specific error messages
- Ensure all secure debug configuration requirements are met (see [Section 1.3 Secure Debug Configuration Requirements](#13-secure-debug-configuration-requirements))

<a name="67-technical-details-rate-limiting-irt-interactive-mode-icsp-mode-entry-and-mchr"></a>
### 6.7 Technical Details: Rate Limiting, IRT Interactive Mode, ICSP Mode Entry, and MCHR

<a name="671-rate-limiting-overview"></a>
#### 6.7.1 Rate Limiting Overview

The IRT firmware implements persistent rate limiting to prevent brute-force attacks:

**Persistence Mechanism:**
- Failed authentication attempts are stored in protected flash memory (FPR1 protected region)
- State **survives power cycles, resets, and device reprogramming**
- Maximum 3 failed attempts per 20-second window
- Device lockout enforced for 20 seconds after reaching attempt limit
- Lockout timeout **persists across POR (Power-On Reset)**

**Storage Details:**
- **Storage Region:** 8 KB, made of two 4 KB flash erase pages, protected by FPR1:

  | Device | Slot A | Slot B | FPR1 region |
  |--------|--------|--------|-------------|
  | dsPIC33AK512MPS512 / dsPIC33AK512MPS506 | 0x87E000 | 0x87F000 | 0x87E000 - 0x87FFFF |
  | dsPIC33AK256MPS306 | 0x83E000 | 0x83F000 | 0x83E000 - 0x83FFFF |

- **Protection:** Flash Protection Register 1 (FPR1) with RTYPE=IRT
- **Buffering:** Ping-pong storage with two slots. **Each slot is in its own 4 KB erase page**, so erasing one slot never touches the other
- **Data Integrity:** Each slot includes magic word (0x524C4D47 "RLMG"), version number, sequence counter, and CRC32 checksum
- **State Stored:** Failure counter, lockout status, timeout timestamps

**How a save works (power-loss protection):**
1. Read both slots and validate each (magic, version, CRC32)
2. Pick the target: the slot with the older sequence number (or slot A on the first write)
3. Erase the target slot's page, then write the new record with the next sequence number
4. The other slot still holds the previous valid record, so a power cut during the save leaves one valid copy

On load, the valid slot with the highest sequence number is used. If neither slot is valid and they are not both erased, the state is treated as corrupt and the device **fails closed** (locked, maximum failed attempts). If both slots are erased, the device is treated as being on its first boot and starts unlocked with zero failed attempts.

> **Note:** Flash can only be written after a page erase and a 128-bit flash word should not be programmed twice, which is why every save erases a page. Putting the two slots in separate pages is what keeps one copy valid during that erase.

**Implication for Testing:**
- If device is locked from previous failed attempts, you must wait the full 20-second timeout before retrying
- Verify correct private key before first attempt to avoid unnecessary lockout
- For advanced configuration, see Note 14 in [Section 7 Notes](#7-notes)

---

<a name="672-what-is-irt-interactive-mode"></a>
#### 6.7.2 What is IRT Interactive Mode?

**IRT Interactive Mode** is a special test mode designed specifically for IRT (Immutable Root of Trust) firmware interaction. It provides a secure communication channel between external debugger tools and the device when IRT is enabled.

**Basic Characteristics:**
- **Entry Requirement:** Only available when IRT (Immutable Root of Trust) is enabled
- **Purpose:** Signals to the device that an external tool wants to communicate with IRT firmware
- **Execution Behavior:** Device executes user program Flash, where IRT firmware executes first and takes full control

<a name="673-irt-interactive-mode-special-access-privileges"></a>
#### 6.7.3 IRT Interactive Mode Special Access Privileges

IRT Interactive Mode has unique access exemptions that other test modes do not have:

- Full access to **User Program/Data Flash** (read, write, execute) even when code protect is enabled
- Ability to **erase and program Flash** even when TPED (Test/Programming/Erase Disable) is enabled
- **Write access to User Configuration Area (UCA)** when other modes are blocked

**Key Security Principle:**
> "When both code protect and TPED are enabled, external tools cannot enable debug, access user program or user data Flash, modify Flash, or disable code protect. Programming and erase of Flash can only be done in mission mode or IRT interactive mode."

This means **IRT Interactive Mode is the ONLY external path** for accessing a fully locked device.

<a name="674-irt-interactive-mode-use-cases"></a>
#### 6.7.4 IRT Interactive Mode Use Cases

IRT Interactive Mode can be used for various secure operations:
1. **Device Identification** – Query device information securely
2. **Device Status Queries** – Check security status, configuration
3. **Key Updates** – Provision or update cryptographic keys
4. **Secure Debug Authentication** – Authenticate users before enabling debug access
5. **Secure Programming/Firmware Updates** – Update firmware on locked devices

<a name="675-icsp-lines-used-for-communication"></a>
#### 6.7.5 ICSP Lines Used for Communication

**ICSP (In-Circuit Serial Programming) Lines:**
The secure debug authentication uses the standard ICSP programming pins for communication:
- **PGC** (Programming Clock) – Used as SPI Clock
- **PGD** (Programming Data) – Used as SPI Data line in half-duplex mode
- **MCLR** (Master Clear/Reset) – Device reset pin

**Why ICSP Lines?**
- Reuses existing programming pins – no additional hardware connections required
- Standard interface available on all debugger tools
- Half-duplex SPI communication provides reliable bidirectional data exchange

**SPI Communication Support:**
- Half-duplex SPI slave/client communication over PGC/PGD is **always supported** on dsPIC33AK devices
- This capability is **not specific** to IRT Interactive Mode, Secure Debug, or PPS (Peripheral Pin Select) configuration
- The SPI interface is inherently available for firmware-defined protocols over the ICSP pins

**Communication Protocol:**
- The protocol is **firmware-defined**, not hardware-defined
- IRT firmware configures and controls the communication interface
- Full flexibility to implement custom authentication protocols

**ICSP Programming Specification:**

For detailed information on ICSP programming specifications, refer to the official documentation:
[dsPIC33AK512MC510 and dsPIC33AK512MPS512 Family Programming Specification (DS70005509)](https://ww1.microchip.com/downloads/aemDocuments/documents/MCU16/ProductDocuments/ProgrammingSpecifications/dsPIC33AK512MC510-and-dsPIC33AK512MPS512-Family-Programming-Specification-DS70005509.pdf)

<a name="676-irt-interactive-mode-entry-sequence-mchr"></a>
#### 6.7.6 IRT Interactive Mode Entry Sequence: MCHR

**IRT Interactive Mode entry via MCHR:**
1. IRT Interactive Mode is entered by sending a **32-bit entry sequence** on the PGC/PGD pins
2. The entry sequence is: **`0x4D434852`** (ASCII: **"MCHR"**)
3. Upon detecting this sequence, the device:
   - Enters IRT Interactive Mode
   - Sets **`IRTCTRLbits.IACT = 1`** (IRT Interactive mode active)
   - Transfers control to IRT firmware for authentication

**Why "MCHR"?**
The MCHR sequence is a predefined entry pattern recognized by the device hardware to trigger IRT Interactive Mode entry. It serves as a handshake initiation sequence between the debugger and the device.

---

<a name="68-debug-access-behavior"></a>
### 6.8 Debug Access Behavior

1. After successful authentication → External debug access is enabled
2. On a cold Reset (**Power-On Reset (POR)** or **Brown-Out Reset (BOR)**) → Access is automatically revoked
3. Re-authentication is required after each cold Reset

> If authentication gets stuck in the middle and eventually fails, stop the running command and re-run it.

<a name="69-launching-the-debugger-for-secure-debug"></a>
### 6.9 Launching the Debugger for Secure Debug

MPLAB X IDE provides a **"Launch Debugger Main Project"** option that allows you to start a debug session **without reprogramming the device**. This is useful when the device is already programmed and you only want to attach the debugger.

> **Important: Launch Debugger is the only way to debug once Secure Debug is enabled.** When all three conditions in [Section 1.3](#13-secure-debug-configuration-requirements) are met (IRT defined, configured and programmed; `FSECDBG_SECDBG` enabled; `FWPUCB_WPUCB` set), the IRT and application regions can be debugged only through **Launch Debugger Main Project**. Do not use the normal **Debug Main Project** option on such a device. A normal debug run rebuilds the ELF file and programs the new ELF into the device. The new ELF's memory regions do not match the protected IRT memory, so programming it violates the immutability of the IRT (Immutable Root of Trust). This can cause device failure and leave the device unusable.
>
> **Launch Debugger works only after successful authentication.** It can also be run during the development stage, when `FWPUCB_WPUCB` is not yet set, to check the live status of the EAA and DBG bits. Use **Launch Debugger Main Project** for every debug session on a device in this state.

<a name="691-prerequisites"></a>
#### 6.9.1 Prerequisites

Before using Launch Debugger option:
1. ✅ **Device already programmed** with your IRT+Application code
2. ✅ **Authentication completed successfully** using the secure debug script
3. ✅ **BKBUG flag cleared** by the IRT firmware after successful authentication (see [Section 6.9.2 What is BKBUG?](#692-what-is-bkbug))
4. ✅ **PICkit® 5 or PKOB4 connected** to device via ICSP pins 

**Important:** Both authentication and BKBUG clearing must be completed. If either is missing, the debugger will fail to launch.

<a name="692-what-is-bkbug"></a>
#### 6.9.2 What is BKBUG?

BKBUG is a configuration fuse-bit within the User Configuration Area (UCA) that controls device execution mode. When cleared by the IRT firmware after successful authentication, it enables background debugging, allowing the debugger to attach to the running application without reprogramming.

<a name="693-enable-launch-debugger-option"></a>
#### 6.9.3 Enable Launch Debugger Option

**Step 1: Build for Debugging**

1. In MPLAB X IDE toolbar, locate the **Clean and Build** icon (hammer icon)
2. Click the **dropdown arrow** next to the Clean and Build icon
3. Select **"Clean and Build for Debugging Main Project"**

<img src="images/CleanBuildProject.png" alt="Clean and Build for Debugging Main Project" width="400">

**Build Output:**
```
BUILD SUCCESSFUL (total time: Xs)
```

After successful build, the **"Launch Debugger Main Project"** option becomes enabled.

**Step 2: Run Authentication Script**

Before launching the debugger, authenticate the device:

```bash
python secure-debug-utils.py --tool=PICkit5 --device=dsPIC33AK512MPS506 --privateKeyPath=C:/private_key.pem
```

Ensure authentication completes successfully and BKBUG flag is cleared.

<a name="694-launch-debugger"></a>
#### 6.9.4 Launch Debugger

**Step 1: Click Launch Debugger Main Project**

1. In MPLAB X IDE toolbar, locate the **Launch Debugger Main Project** icon (green bug icon with play symbol)
2. Click the icon to start the debug session
3. Alternatively, use the menu: **Debug → Launch Debugger Main Project**

<img src="images/LaunchDebugger.png" alt="Launch Debugger Main Project" width="400">

**Step 2: Debug Session Starts**

The debugger:
1. Connects to PICkit® 5 or PKOB4 (debugger tool)
2. Verifies device is authenticated (EAA=1, DBG=1, BKBUG cleared)
3. Attaches to the running device **without reprogramming**
4. Halts execution at current program counter or set breakpoint
5. Debug session is active (set breakpoints, step, watch variables)

<a name="695-error-authentication-not-done"></a>
#### 6.9.5 Error: Authentication Not Done

If authentication was NOT performed or BKBUG flag was not cleared, the debugger will fail with error:

**Error Message:**
```
Fatal error: 0xc07
The target device is not ready for debugging. Please check your configuration bit settings and program the device before proceeding. The most common causes for this failure are oscillator and/or PGC/PGD settings.
Failed to reset the device
```

<img src="images/LaunchDebuggerFailure.png" alt="Launch Debugger Failure - Authentication Required" width="400">

---

<a name="7-notes"></a>
## 7 Notes

1. Do not uncomment the line `#pragma config FWPUCB_WPUCB = 0x5B9B12E4` in config_bits.c during the development stage. Uncommenting this enables write protection of the UCB (User Configuration Block) area, which prevents further changes to the device configuration bits. It is also required for the secure debug access controls to take effect, and device access is only provided when the EAA and DBG bits are set through authentication. If the device is not authenticated, EAA remains 0 and the device stays locked: all external access through the debug and programming interfaces is disabled. Check the EAA bit (status of IRTCTRL register is printed via serial communication): EAA = 0 before authentication confirms Secure Debug is active.
   
   During development, external debug access is not disabled because the FWPUCB (UCB write protection config bit) is not configured. As a result, users can still debug and reprogram the device. Uncomment this line **only for production**.

2. Projects for dsPIC33AK512MPS512 and dspic33a-curiosity-nano require the 0x2 or higher Device revision ID. Verify your device revision before using the secure debug feature. The Device Revision ID is found in the debugger tool log in MPLAB X IDE during programming of the device. Please refer to the image below for the Device Revision ID in the debugger tool log.

<img src="images/device_revision_id.png" alt="Device ID reference" width="400">

3. The supported debugger tools are listed in [Section 4.2.1 Debugger Setup](#421-debugger-setup).

4. All configuration requirements to enable Secure Debug are documented in **Section 1.3 Secure Debug Configuration Requirements**. If any configuration is missed, secure debug will not be enabled.

5. The **FPR (Flash Protection Register)** start and end register value used to define the start and end memory location of the IRT region is an **offset**. For example:
   1. If **FPR0ST_START = 0x00**, the IRT region start location is **0x800000**
   2. If **FPR0END_END = 0x0F**, the end location is **0x80FFFF**
   
   **Note:** The offset is in 4 KB increments. The actual address is calculated as: Base Address (0x800000) + (Offset × 4096 bytes).

6. When Secure debug feature is enabled, the device restricts:
   1. Debugging (without running IRT firmware authentication)
   2. Programming
   3. Erasing

7. When authentication is done and the EAA bit is set:
   1. Application code changes can be programmed into the device through bootloader and other means
   2. Programming IRT code changes is **NOT** possible
   3. Once the IRT region is programmed and all conditions that enable the secure debug features are met, the IRT cannot be changed.

8. All the memory locations mentioned in this document can be changed based on user requirements.

9. All the pin configurations you see in the IRT project are for the board and the device mentioned under the hardware section. The pins vary for different devices and different board configurations.

10. dsPIC33A Secure Debug projects for MPLAB VS Code will be available in future releases.

11. **Authentication Mode is Firmware-Defined:** The authentication protocol, algorithm, and implementation are entirely defined by the IRT firmware, not by hardware. This provides flexibility:
    - Users can modify the authentication algorithm (e.g., change from ECDSA P&#8209;384 to another algorithm)
    - The communication protocol can be customized based on application requirements
    - Challenge-response flow can be adapted for different security levels
    - The examples use ECDSA P&#8209;384, but this is a firmware choice that can be changed by modifying the IRT firmware code
    - **Important:** If you change the authentication algorithm in the IRT firmware, ensure both the firmware and the host-side authentication script use matching cryptographic parameters. The script automatically detects the curve type from the private key file (supports P-256/SHA-256, P&#8209;384/SHA&#8209;384, P&#8209;521/SHA&#8209;512) and uses the corresponding hash algorithm for signing. The firmware implementation must match the selected curve and hash algorithm

12. **Application Execution After IRT Authentication:** After successful IRT authentication, the IRT firmware transfers control to the application following the sequence detailed in [Section 3.2.4 Execution Sequence and Control Transfer](#324-execution-sequence-and-control-transfer). Key points:
    - Authentication completes and control returns to `main()`
    - IRT peripherals are stopped and IVT is relocated to application region
    - DONE bit is set by firmware before jumping to application
    - Hardware automatically locks IRT region (PLCK=1) upon first instruction outside IRT
    - Application then starts through its reset vector (word at 0x810000) and executes in its designated memory region
    - See [Sections 3.2.2-3.2.3](#322-irt-project-memory-layout) for complete memory layout details

13. **CAM Library Usage and Code Size Optimization:** The example IRT projects include the complete Cryptographic Accelerator Module (CAM) library, which results in a larger code footprint. To optimize memory usage, users can selectively integrate only the specific CAM library functions required for their authentication implementation. By including only the necessary cryptographic functions (e.g., ECDSA verification, SHA&#8209;384 hashing), the overall code size can be significantly reduced while maintaining the required security functionality.

14. **Rate Limiting Storage Protection with FPR1:** Advanced configuration details for the rate limiting mechanism described in [Section 6.7.1 Rate Limiting Overview](#671-rate-limiting-overview).
    - **Storage Address:** Slot A at 0x87E000 and Slot B at 0x87F000 (512KB devices, FPR1ST_START=0x7E, FPR1END_END=0x7F) / Slot A at 0x83E000 and Slot B at 0x83F000 (256KB devices, FPR1ST_START=0x3E, FPR1END_END=0x3F). Each slot occupies its own 4 KB erase page
    - **Protection:** FPR1 with RTYPE=IRT ensures write access only during IRT execution, and the region is inaccessible after PLCK=1. The region is execute-disabled
    - **Region size:** The register values are 4 KB page offsets (see Note 5), and the end offset is inclusive. Two pages (start offset 0x7E, end offset 0x7F) give the 8 KB region 0x87E000 - 0x87FFFF
    - **Customization:** Users can modify storage addresses and the FPR1 configuration in config_bits.c and rate_limiting_storage.h. Keep these in step:
      - the two slot addresses must be in different 4 KB pages, both inside the FPR1 region
      - `FPR1ST_START` / `FPR1END_END` must cover both pages
      - the application linker script `program` LENGTH (and its `ASSERT`) must end at or before the FPR1 start address, and the IRT project must not place code in the region
---
