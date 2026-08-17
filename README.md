<picture>
    <source media="(prefers-color-scheme: dark)" srcset="images/microchip_logo_white_red.png">
 <source media="(prefers-color-scheme: light)" srcset="images/microchip_logo_black_red.png">
    <img alt="Microchip Logo." src="images/microchip_logo_black_red.png">
</picture>

# dsPIC33A Secure Debug

> **IRT FIRMWARE** – This repository contains **Immutable Root of Trust (IRT) Firmware** implementations for the dsPIC33A family.
>
> - All projects and examples in this repository are **IRT-based** secure debug firmware solutions
> - IRT firmware runs in a protected memory region and provides cryptographic-based secure debug authentication

---

## Table of Contents

1. [Overview](#overview)
   - [1.1 Secure Debug Benefits](#11-secure-debug-benefits)
   - [1.2 How Secure Debug Works?](#12-how-secure-debug-works)
2. [Tools & Requirements](#tools--requirements)
   - [2.1 Software](#21-software)
   - [2.2 Hardware](#22-hardware)
3. [Hardware Configuration and Setup](#hardware-configuration-and-setup)
   - [3.1 Hardware Configuration](#31-hardware-configuration)
   - [3.2 Hardware Setup](#32-hardware-setup)
   - [3.3 Hardware Connections](#33-hardware-connections)
4. [Pre-Build Stage](#pre-build-stage)
   - [4.1 Pre-Build Configuration in MPLAB X IDE](#41-pre-build-configuration-in-mplab-x-ide)
   - [4.2 Pre-Build Script Execution](#42-pre-build-script-execution)
   - [4.3 Programming the Device](#43-programming-the-device)
5. [Script Usage Guide](#script-usage-guide)
   - [5.1 Secure Debug Authentication Script dependencies](#51-secure-debug-authentication-script-dependencies)
   - [5.2 Installing Python Dependencies](#52-installing-python-dependencies)
   - [5.3 Prerequisites](#53-prerequisites)
   - [5.4 Running the Script](#54-running-the-script)
   - [5.5 Input Arguments Required to Run the Script](#55-input-arguments-required-to-run-the-script)
   - [5.6 Execution Flow](#56-execution-flow)
     - [5.6.1 Connect](#561-connect)
     - [5.6.2 Enter Authentication Mode](#562-enter-authentication-mode)
     - [5.6.3 Authentication Mode Flow](#563-authentication-mode-flow)
   - [5.7 Debug Access Behavior](#57-debug-access-behavior)
6. [Note](#6-note)

---

## 1 Overview

When a device is released to production, leaving the debug port open can introduce security risks. Unauthorized users may gain access to the device and potentially read or modify the firmware, exposing sensitive intellectual property (IP) or compromising system functionality.

The dsPIC33A family provides built-in security features that permanently lock external Flash programming and erase operations,
safeguarding production firmware against tampering and unauthorized modifications.

However, while these protections secure the device, they also prevent standard external debugging or firmware updates during field service or failure analysis.

To balance security with serviceability, the dsPIC33A family provides a **Secure Debug** feature.

### 1.1 Secure Debug Benefits

1. Protects device firmware and intellectual property
2. Blocks unauthorized external debug or test mode (TMOD) access
3. Allows controlled access for trusted service teams
4. Enables field diagnostics and failure analysis when needed

### 1.2 How Secure Debug Works?

1. External debug tools must **authenticate successfully** before gaining access
2. Without valid authentication, the device **remains locked**
3. Unauthorized test mode entry or debug operations are prevented

This approach ensures that devices remain secure in production while still allowing authorized personnel to safely perform debugging, maintenance, and updates when required.

---

## 2 Tools & Requirements

The following tools, software, and hardware are required to build the IRT program and debug the project.

### 2.1 Software

1. **MPLAB® X IDE** v6.35
2. **PICkit 5 Tool Pack** – v3.0.1195 or above
3. **Secure Debug Script Utils** – A Python script present in the secure-debug-script-utils folder, used to authenticate the device and enable secure debug access.
4. **Tera Term** or any equivalent serial terminal application
5. **Python** – v3.12.2 (from Python Software Foundation)

### 2.2 Hardware

1. **PICkit™ 5** debugger/programmer
2. **dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit/ dsPIC33A Curiosity Platform Development Board**
3. **dsPIC33AK512MPS5XX/dsPIC33AK256MPS306** devices

---

## 3 Hardware Configuration and Setup

Follow the steps below to configure, build, and program the **IRT (Immutable Root of Trust) firmware**.

### 3.1 Hardware Configuration

1. Select the appropriate **UART RX** and **UART TX** pins for serial communication.
2. Configure the correct **SPI lines**:
   1. **PGC** – SPI Clock
   2. **PGD** – SPI Data
3. Set the SPI peripheral to **half-duplex mode**, as required by the IRT firmware.

### 3.2 Hardware Setup

1. The example project targets the **dsPIC33AK512MPS5XX/dsPIC33AK256MPS306** device.
2. The example projects are configured for the **dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit/ dsPIC33A Curiosity Platform Development Board**.

### 3.3 Hardware Connections

#### Curiosity Nano Board and PICkit 5 Debugger Setup

For the dsPIC33A Curiosity Platform Development Board, directly connect the PICkit 5 debugger tool to the ICSP header (install the header pins if not already installed on the board). For the dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit board, the PICkit 5 connection is not straightforward. Please refer to [PICKit5 Connections](dspic33a-curiosity-nano/PICKit5_Connections.md) for connection details.

---

## 4 Pre-Build Stage

Pre-Build Stage is where we create the public and private key pairs used for authentication. The private key must be stored safely by the user, whereas the public key will be stored in the designated memory location.

All pre-build and batch script files are located in the **ecdsaKeys** folder at the project root directory.

### **IRT Firmware Projects in this Repository:**

The following are **IRT (Immutable Root of Trust) firmware projects** that implement secure debug authentication:

1. `dspic33a-curiosity-nano/dspic33ak-secure-debug-curiosity-nano.X` – Example IRT project for Curiosity Nano board
2. `dspic33ak256mps306/dspic33ak-secure-debug.X` – Example IRT project for dsPIC33AK256MPS306 device
3. `dspic33ak512mps512/dspic33ak-secure-debug.X` – Example IRT project for dsPIC33AK512MPS512 device

> **Note:** The example projects already include the required pre-build configuration. To enable Secure Debug in your own project, follow the steps below to configure the Pre-Build stage.

### 4.1 Pre-Build Configuration in MPLAB X IDE

To enable the pre-build step in **MPLAB X IDE**, configure the project as follows:

1. Right-click the **IRT project** (one of the projects listed above)
2. Select **Project Properties → Building**
3. In the **Building** tab, enable: **Execute this line before build**
4. Add the following command:

   ```
   cd ecdsaKeys && .${_/_}preBuild$(ShExtension) && cd ${ProjectDir}
   ```

   > **Note:** This command is valid only for the example IRT project.

### 4.2 Pre-Build Script Execution

During the pre-build stage, a batch script located inside the **ecdsaKeys** folder is executed.

When the script runs, it automatically generates:

1. **keyStore/** –
   1. Contains the generated private and public key pair
   2. Keys are generated using **OpenSSL**

2. **generated_keystore.S**
   1. Assembly file containing the public key and its storage location
   2. Defines the memory location and embeds the public key contents
   3. The public key is programmed into Flash at the specified address

   > **Example address used in the sample project:** 0x80D000 (This address is only an example. Modify it according to your application's memory layout.)

### 4.3 Programming the Device

1. Program the device with the generated IRT firmware image.
2. Example configuration:
   - **Start address:** 0x800000
   - **Firmware size:** 64 KB (These values can be customized using the linker script.)
3. Maintain at least **32 bytes of separation** between:
   1. End of IRT firmware
   2. Start of the user application firmware
   3. This gap prevents overlap and ensures safe execution.

---

## 5 dsPIC33A Secure Debug Authentication Script Usage Guide

### **IRT Firmware Authentication**

This section explains how to use the host-side authentication script to communicate with the device, authenticate with the **IRT firmware** running on the device, and enable external and debug access.

**⚠️ Critical Requirement:** The **IRT firmware** must first be built and programmed into the device before running the authentication script. Without the IRT firmware, secure debug authentication will not function.

### 5.1 Secure Debug Authentication Script Dependencies

1. **cryptography** – v46.0.5
2. **libusb-package** - v1.0.30.0
3. **pyusb** - v1.3.1
4. **lxml** - v6.0.0

### 5.2 Installing Python Dependencies

This installation will be performed automatically during script execution if dependencies are missing. Refer to the contents below for manual installation.

Open a command prompt in the secure-debug-script-utils folder and install all required packages using:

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

### 5.3 Prerequisites

Before running the script, ensure:

1. IRT firmware is already programmed into the device
2. Hardware connections are verified
3. Supported debugger/programmer is connected
4. Serial terminal is available to monitor logs
5. Private key file (from pre-build stage) is available on the host machine

### 5.4 Running the Script

Open a command line prompt in the secure-debug-script-utils folder and run the following command:

```
python secure-debug-utils.py --tool={DebuggerTool} --device={DeviceName} --privateKeyPath={PrivateKeyFilePath}

Command usage example:

python secure-debug-utils.py --tool=PICkit5 --device=dsPIC33AK512MPS506 --privateKeyPath=C:/private_key.pem
```

### 5.5 Input Arguments Required to Run the Script

#### First Argument: DebuggerTool

`--tool`

The debugger tool should be a Generation 4 or Generation 5 Microchip debugger tool. Refer to the following table for the available options:

| Argument name | Debugger Tool Name |
| ------------- | ----------- |
| PKOB4 | MPLAB PICkit On-Board 4 |
| PICkit4 | MPLAB PICkit™ 4 |
| PICkit5 | MPLAB PICkit™ 5 |
| ICD5 | MPLAB ICD 5 |

#### Second Argument: DeviceName

`--device`

The target device name should be provided as input. Example: dsPIC33AK256MPS306

#### Third Argument: PrivateKeyFilePath

`--privateKeyPath`

The private key file path should be passed as the third argument. The private key file must be from the public and private key pair created during the pre-build stage of the IRT project. Using any other private and public key pair will result in authentication failure, and debug access will not be granted.

#### Additional Arguments

`--ptgDevicePath`

Optional path to the PTG (Programmer-To-Go) device template directory used by `secure-debug-utils`.

If this argument is not specified, the script automatically uses the default PTG template location relative to the script directory: `devices/templates/ptg_templates`. Use this argument if your `secure-debug-utils` installation uses a different devices folder structure than the default.

### 5.6 Execution Flow

#### 5.6.1 Connect

1. Before running the command, ensure that the IRT firmware is programmed to the target device and the target device is connected to a debugger tool.
2. Run the command with the appropriate arguments.
3. The script establishes a connection with the device through the debugger tool.
4. The console prompts for **Authentication Mode** entry.

#### 5.6.2 Enter Authentication Mode

When prompted:

1. **Press Y or y + Enter** → Enters Authentication Mode
2. **Any other input** → Transaction is cancelled and normal application execution resumes

#### 5.6.3 Authentication Mode Flow

When the device enters Authentication Mode, a secure authentication handshake is performed between the application host and the device to ensure authorized access.

1. The device generates **260 bytes of random numbers** upon entering Authentication Mode.
2. This random data is transmitted to the application host as a challenge.
3. The application signs the challenge using the **ECDSA P-384** algorithm and its private key.
4. The generated signature is sent back to the device.
5. The device verifies the signature to authenticate the application before allowing further operations.

**Result:**

1. **Success**
   1. External access enabled
   2. Debug access granted

2. **Failure**
   1. Access is denied for external tools; debugging is not possible
   2. Error message is printed on the serial console

### 5.7 Debug Access Behavior

1. After successful authentication → External debug access is enabled
2. On **Power-On Reset (POR)** → Access is automatically revoked
3. Re-authentication is required after each reset

> If authentication gets stuck in the middle and eventually fails, stop the running command and re-run it.
---

## 6 Notes

1. All demo projects in this repository are **Immutable Root of Trust (IRT)** projects.

2. Do not uncomment the line `#pragma config FWPUCB_WPUCB = 0x5B9B12E4` in config_bits.c during the development stage. Uncommenting this enables write protection of the UCB area, which prevents further programming and erasing of the device. Check that the EAA Bit is enabled (status of IRTCTRL register is printed via serial communication) to ensure Secure Debug is active.
   
   During development, external debug access is not disabled because the FWPUCB (UCB write protection config bit) is not configured. As a result, users can still debug and reprogram the device. Uncomment this line **only for production**.

3. Demo projects for dsPIC33AK512MPS512 and dspic33a-curiosity-nano require the 0x2 or higher Device revision ID. Verify your device revision before using the secure debug feature. The Device Revision ID is found in the debugger tool log in MPLAB X IDE during programming of the device. Please refer to the image below for the Device Revision ID in the debugger tool log.

<img src="images/device_revision_id.png" alt="Device ID reference" width="400">

4. Only **Generation 4 and Generation 5** debugger tools are supported for communication with the IRT firmware via the application. Older versions are not supported.

5. All the following configurations should be done to enable the Secure debug feature. If any of the configuration is missed, secure debug feature will not be enabled:
   1. **IRT defined** - Yes
   2. **FSECDBG_SECDBG** config bit ON (Secure debug configuration bit)
   3. **#pragma config FWPUCB_WPUCB = 0x5B9B12E4** (Enables write protection for the UCB area)

6. The **FPR (Flash Protection Register)** start and end register value used to define the start and end memory location of the IRT region is an **offset**. For example:
   1. If **FPR0ST_START = 0x0A**, the IRT region start location is **0x80A000**
   2. If **FPR0END_END = 0x0B**, the end location is **0x80BFFF**

7. When Secure debug feature is enabled, the device restricts:
   1. Debugging (without running IRT firmware authentication)
   2. Programming
   3. Erasing

8. When authentication is done and external access bit enabled (EAA):
   1. Application code changes can be programmed into the device
   2. IRT code changes programming is **NOT** possible
   3. Once the IRT region is programmed and all conditions that enable the secure debug features are met, IRT is not allowed to change.

9. All the memory locations mentioned as part of this code can be changed based on the user requirements.

10. All the pin configurations you see in the IRT demo project are for the board and the device mentioned under the hardware section. The pins vary for different devices and different board configurations.

11. dsPIC33A Secure Debug demo projects for MPLAB VS Code will be available in future releases.

---
