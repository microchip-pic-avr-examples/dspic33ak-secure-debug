/**
 * CONFIGURATION_BITS Generated Driver Source File 
 * 
 * @file      configuration_bits.c
 *            
 * @defgroup  config_bits_driver Config Bits Driver
 *            
 * @brief     Device Configuration Bits using dsPIC MCUs
 *
 * @version   PLIB Version 1.1.2
 *
 * @skipline  Device : dsPIC33AK256MPS306
*/

/*
Copyright (c) [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS "AS IS." 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/

// Configuration bits: selected in the GUI

// FCP
#pragma config FCP_CP = OFF    //Memory protection enable bit.->Memory protection is disabled.
#pragma config FCP_CRC = OFF    //CRC enable bit.->CRC is disabled.
#pragma config FCP_WPUCA = OFF    //User configuration areas write protection enable bits.->Protection is disabled.

// FICD
#pragma config FICD_JTAGEN = OFF    //JTAG enable bit.->JTAG is disabled.
#pragma config FICD_NOBTSWP = BTSWP_DISABLED    //BOOTSWP instruction disable bit->BOOTSWP instruction is disabled

// FDEVOPT
#pragma config FDEVOPT_ALTI2C1 = OFF    //Alternate I2C1 pins selection bit.->Primary I2C1 pins are used.
#pragma config FDEVOPT_ALTI2C2 = OFF    //Alternate I2C2 pins selection bit.->Primary I2C2 pins are used.
#pragma config FDEVOPT_BISTDIS = OFF    //Hardware RAM test disable bit.->RAM test is disabled
#pragma config FDEVOPT_SPI2PIN = OFF    //SPI2 peripheral pin selection disable bit.->SPI2 pins are selected by peripheral pin selection feature.
#pragma config FDEVOPT_ODPUR0 = ON    //I3C SCL1 Open Drain Enable Bit->OD pull-up Resistance enabled for I3CSCL1
#pragma config FDEVOPT_ODPUR1 = ON    //I3C SDA1 Open Drain Enable Bit->OD pull-up Resistance enabled for I3CSDA1
#pragma config FDEVOPT_ODPUR2 = ON    //I3C Alternate SCL1 Open Drain Enable Bit->OD pull-up Resistance enabled for I3CASCL1
#pragma config FDEVOPT_ODPUR3 = ON    //I3C Alternate SDA1 Open Drain Enable Bit->OD pull-up Resistance enabled for I3CASDA1

// FWDT
#pragma config FWDT_WINDIS = ON    //Watchdog Timer Window Disable bit->Non-Window mode
#pragma config FWDT_SWDTMPS = PS2147483648    //Sleep Mode Watchdog Timer Post Scaler select bits->1:2147483648
#pragma config FWDT_RCLKSEL = BFRC244    //Watchdog Timer Clock Select bits->WDT Run Mode uses 32.78kHz clock from BFRC/244
#pragma config FWDT_RWDTPS = PS2147483648    //Run Mode Watchdog Timer Post Scaler select bits->1:2147483648
#pragma config FWDT_WDTWIN = WIN25    //Watchdog Timer Window Select bits->WDT Window is 25% of WDT period
#pragma config FWDT_WDTEN = SW    //Watchdog Timer Enable bit->WDT is controlled by software, use WDTCON.ON bit
#pragma config FWDT_WDTRSTEN = ON    //Watchdog Timer Reset Enable bit->WDT Event Generates a Reset
#pragma config FWDT_WDTNVMSTL = ON    //WDT Stall During NVM Operation->Stall WDT During NVM Operation

// FPR0CTRL
#pragma config FPR0CTRL_RDIS = OFF    //Region protection disable bit->Protection is enabled
#pragma config FPR0CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR0CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR0CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR0CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR0CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR0CTRL_RTYPE = IRT    //Region type selection bits.->Immutable root of trust (IRT) region.
#pragma config FPR0CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR0ST
#pragma config FPR0ST_START = 0x00    //Region start address bits.

// FPR0END
#pragma config FPR0END_END = 0x0F    //Region end address bits.

// FPR1CTRL
// ============================================================================
// FPR1: Rate Limiting Storage Protection (0x83E000 - 0x83FFFF, 8KB = 2 x 4KB pages)
// dsPIC33AK256MPS306 (256KB device): Slot A page 0x83E000, Slot B page 0x83F000
// RTYPE=IRT restricts writes to IRT execution only (PLCK=0)
// Application code (PLCK=1) cannot modify rate limiting storage
// ============================================================================
#pragma config FPR1CTRL_RDIS = OFF    //Region protection disable bit->Protection is ENABLED
#pragma config FPR1CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR1CTRL_EX = OFF    //Execute permission bit.->Code execution is DISABLED (data only)
#pragma config FPR1CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR1CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled (IRT only)
#pragma config FPR1CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR1CTRL_RTYPE = IRT    //Region type selection bits.->Immutable root of trust (IRT) region - WRITE ONLY DURING IRT EXECUTION
#pragma config FPR1CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR1ST
// Address calculation: 0x83E000 = 0x800000 + (0x3E * 0x1000)
// Region spans pages 0x3E (Slot A) and 0x3F (Slot B)
#pragma config FPR1ST_START = 0x3E    //Region start address bits (0x83E000 - first rate limiting page, Slot A)

// FPR1END
// END is inclusive: END[11:0] is fixed at 0xFFF, so page 0x3F ends at 0x83FFFF
#pragma config FPR1END_END = 0x3F    //Region end address bits (0x83FFFF - last rate limiting page, Slot B)

// FPR2CTRL
#pragma config FPR2CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR2CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR2CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR2CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR2CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR2CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR2CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR2CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR2ST
#pragma config FPR2ST_START = 0x7ff    //Region start address bits.

// FPR2END
#pragma config FPR2END_END = 0x7ff    //Region end address bits.

// FPR3CTRL
#pragma config FPR3CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR3CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR3CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR3CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR3CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR3CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR3CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR3CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR3ST
#pragma config FPR3ST_START = 0x7ff    //Region start address bits.

// FPR3END
#pragma config FPR3END_END = 0x7ff    //Region end address bits.

// FPR4CTRL
#pragma config FPR4CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR4CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR4CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR4CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR4CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR4CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR4CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR4CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR4ST
#pragma config FPR4ST_START = 0x7ff    //Region start address bits.

// FPR4END
#pragma config FPR4END_END = 0x7ff    //Region end address bits.

// FPR5CTRL
#pragma config FPR5CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR5CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR5CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR5CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR5CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR5CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR5CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR5CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR5ST
#pragma config FPR5ST_START = 0x7ff    //Region start address bits.

// FPR5END
#pragma config FPR5END_END = 0x7ff    //Region end address bits.

// FPR6CTRL
#pragma config FPR6CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR6CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR6CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR6CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR6CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR6CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR6CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR6CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR6ST
#pragma config FPR6ST_START = 0x7ff    //Region start address bits.

// FPR6END
#pragma config FPR6END_END = 0x7ff    //Region end address bits.

// FPR7CTRL
#pragma config FPR7CTRL_RDIS = ON    //Region protection disable bit->Protection is disabled
#pragma config FPR7CTRL_ERAO = ON    //Error Report Address Only->ECC error reporting information restricted to address only
#pragma config FPR7CTRL_EX = ON    //Execute permission bit.->Code execution is enabled.
#pragma config FPR7CTRL_RD = ON    //Read permission bit.->Read operation is enabled.
#pragma config FPR7CTRL_WR = ON    //Write permission bit.->Write and erase operation is enabled.
#pragma config FPR7CTRL_CRC = ON    //CRC enable bit.->NVM controller CRC calculation is enabled.
#pragma config FPR7CTRL_RTYPE = FIRMWARE    //Region type selection bits.->Firmware configurable region.
#pragma config FPR7CTRL_PSEL = BOTH    //Partition Select->Both Panels

// FPR7ST
#pragma config FPR7ST_START = 0x7ff    //Region start address bits.

// FPR7END
#pragma config FPR7END_END = 0x7ff    //Region end address bits.

// FIRT
#pragma config FIRT_IRT = ON    //Immutable Root of Trust Enable bit->Immutable root of trust (IRT) regions are disabled

// FSECDBG
#pragma config FSECDBG_SECDBG = ON    //Secure Debug Enable bit->Secure Debug is Enabled

// FPED
#pragma config FPED_ICSPPED = OFF    //ICSP Program and Erase disable bit->ICSP can program and erase

// FEPUCB
#pragma config FEPUCB_EPUCB = 0xffffffff    //User Config B Page Erase Protect bits

// FWPUCB
//#pragma config FWPUCB_WPUCB = 0x5B9B12E4    //UCB Write Protection bits

// FBOOT
#pragma config FBOOT_BTMODE = SINGLE    //Device Boot Mode Configuration bits->Device is in Single Boot mode
#pragma config FBOOT_PROG = OFF    //Boot mode configuration word programmed bit->Boot Mode Configuration Word Not Programmed

#pragma message("This generated MCC Melody content with device json version 5.13.8 is most compatible with dsPIC33AK-MP_DFP v1.3.184.")

/**
 End of File
*/