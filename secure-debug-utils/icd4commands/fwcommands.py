from toolInformation.firmwareInfo import firmware_info
from usbcommunication.UsbComms import UsbComms
from usbcommunication.microchiptool import microchipDebugTools
from usbcommunication.UsbTool import UsbTool

class firmware_commands():
    def __init__(self,tool_connection,tool,serial_number= None):
        # ENTER_FW_UPGRADE_MODE       = 0xE0
        # GET_FIRMWARE_INFO           = 0xE1
        # ERASE_FLASH                 = 0xE2
        # WRITE_FLASH_PFM             = 0xE3
        # WRITE_FLASH_BFM             = 0xE4 # TODO: Need to implement this
        # GET_CRC                     = 0xE5
        # JUMP_TO_APPLICATION         = 0xE6
        # SOFTWARE_RESET              = 0xE7
        # DIAGNOSTIC_INFO             = 0xE8
        # ERASE_FLASH_PAGE_PFM        = 0xE9 # TODO: Need to implement this
        # WRITE_FLASH_PFM_REV_2       = 0xEA
        # ENTER_FW_UPGRADE_MODE_REV_2 = 0xEB
        # JUMP_TO_APPLICATION_REV_2   = 0xEC
        # SOFTWARE_RESET_REV_2        = 0xED
        # REFLASH_BOOTLOADER          = 0xEE
        # SET_SUB_APP_ADDRESSES       = 0xEF
        # SET_SUB_APP_INDEX           = 0xF0
        # GET_PKOB_CONFIG_AREA        = 0xF1 # TODO: Need to finish this with verbose parsing
        # GET_TOOL_INFORMATION        = 0xF2 # NOTE: Non-USB command. Stretch goal: Implement with Python network library?
        # GET_ICE4_TRANSPORT_CONF     = 0xF3
        # SET_ICE4_TRANSPORT_CONF     = 0xF4

        self.ENTER_FW_UPGRADE_MODE           = 0xE0 # NOTE: Application support: YES / Bootloader support: NO
                                               #        Forces the tool in a non-volatile (persistent) enabling of Bootloader upgrade mode.
                                               #        Bootloader will USB-enumerate and will wait for commands from the host.
                                               #        Command 'ENTER_FW_UPGRADE_MODE' echos a response back to the host unlike command 'ENTER_FW_UPGRADE_MODE_REV_2'.

        self.GET_FIRMWARE_INFO               = 0xE1 # NOTE: Application support: YES / Bootloader support: YES

        self.ERASE_FLASH                     = 0xE2 # NOTE: Application support: NO / Bootloader support: YES for erasing PFM, NO for erasing BFM
                                               #       Erases flash memory: Program Flash Memory (PFM) or Boot Flash Memory (BFM).

        self.WRITE_FLASH_PFM                 = 0xE3 # NOTE: Application support: NO / Bootloader support: YES
                                               #       Writes Program Flash Memory (PFM) only.

        self.WRITE_FLASH_BFM                 = 0xE4 # NOTE: Application support: NO / Bootloader support: NO
                                               #       Writes Boot Flash Memory (BFM) only.

        self.GET_CRC                         = 0xE5 # NOTE: Application support: NO / Bootloader support: YES
                                               #       Provides the host with the CRC-32 signatures of various flash areas. Only implemented by the Tool Bootloader.*/

        self.JUMP_TO_APPLICATION             = 0xE6 # NOTE: Application support: NO / Bootloader support: YES
                                               #       Forces the tool in a non-volatile (persistent) disabling of Bootloader upgrade mode.
                                               #       Instructs bootloader that the host is finished with the firmware upgrade and requests a jump to the application.
                                               #       Command 'JUMP_TO_APPLICATION' echos a response back to the host unlike command 'JUMP_TO_APPLICATION_REV_2'.

        self.SOFTWARE_RESET                  = 0xE7 # NOTE: Application support: YES / Bootloader support: YES
                                               #       Software resets the tool's MCU.
                                               #       Command 'SOFTWARE_RESET' echos a response back to the host unlike command 'SOFTWARE_RESET_REV_2'.

        self.DIAGNOSTIC_INFO                 = 0xE8 # NOTE: Application support: NO / Bootloader support: YES
                                               #       Provides various tool & tool's MCU diagnostic information.

        self.ERASE_FLASH_PAGE_PFM            = 0xE9 # NOTE: Application support: NO / Bootloader support: YES
                                               #       Erases a single page of Program Flash Memory (PFM).

        self.WRITE_FLASH_PFM_REV_2           = 0xEA # NOTE: Application support: NO / Bootloader support: YES
                                               #       Writes Program Flash Memory (PFM) only.
                                               #       Cleaner firmware implementation that only adds 244 bytes of flash space.

        self.ENTER_FW_UPGRADE_MODE_REV_2     = 0xEB # NOTE: Application support: YES / Bootloader support: NO
                                               #       Forces the tool in a non-volatile (persistent) Bootloader mode state.
                                               #       Bootloader will USB-enumerate and will wait for commands from the host.
                                               #       Command 'ENTER_FW_UPGRADE_MODE_REV2' does not echo a response back to the host unlike command 'ENTER_FW_UPGRADE_MODE'.

        self.JUMP_TO_APPLICATION_REV_2       = 0xEC # NOTE: Application support: NO / Bootloader support: YES
                                               #       Forces the tool in a non-volatile (persistent) disabling of Bootloader upgrade mode.
                                               #       Instructs bootloader that the host is finished with the firmware upgrade and requests a jump to the application.
                                               #       Command 'JUMP_TO_APPLICATION_REV_2' does not echo a response back to the host unlike command 'JUMP_TO_APPLICATION'.

        self.SOFTWARE_RESET_REV_2            = 0xED # NOTE: Application support: YES / Bootloader support: YES
                                               #       Software resets the tool's MCU.
                                               #       Command 'SOFTWARE_RESET_REV_2' does not echo a response back to the host unlike command 'SOFTWARE_RESET'.

        self.REFLASH_BOOTLOADER              = 0xEE # NOTE: Application support: YES / Bootloader support: NO
                                               #       Allows the running application to update the bootloader with a new image.

        self.SET_SUB_APP_ADDRESSES           = 0xEF # NOTE: Application support: NO / Bootloader support: YES
                                               #       Allows a persistent tool mode change of the sub-application base (starting) addresses.

        self.SET_SUB_APP_INDEX               = 0xF0 # NOTE: Application support: YES / Bootloader support: YES
                                               #       Allows a persistent tool mode change to allow different Sub-Application firmware images to run.

        self.GET_PKOB_CONFIG_AREA            = 0xF1 # NOTE: Application support: YES / Bootloader support: NO
                                               #       Allows the host to read the MPLAB PKoB Board Configuration Data Area (Kit Detection).

        self.GET_TOOL_INFORMATION            = 0xF2 # NOTE: Application support: YES / Bootloader support: NO
                                               #       Allows the IDE to query tool information when connection through NON-USB interfaces.

        self.GET_ICE4_TRANSPORT_CONF         = 0xF3 # NOTE: Application support: YES / Bootloader support: NO
                                               #       Allows the IDE to query ICE4 tool transport conf information when connected through USB interface.

        self.SET_ICE4_TRANSPORT_CONF         = 0xF4 # NOTE: Application support: YES / Bootloader support: NO
                                               #       Allows the IDE to set new ICE4 tool transport conf information when connected through USB interface.
        self.tool_connection = tool_connection
        self.tool = tool
        self.fwInfo = None
        self.serial_number = serial_number

    def get_firmware_info(self):
        firmwareInfo = bytearray()
        firmwareInfo.append(self.GET_FIRMWARE_INFO)
        if (self.tool_connection.connect(self.tool, self.serial_number)):
            self.tool_connection.write_command(firmwareInfo)
            read = self.tool_connection.read_command(1024)
            if len(read) != 512:
                self.tool_connection.write_command(firmwareInfo)
                read = self.tool_connection.read_command(1024)
            if len(read) == 512:
                fw_info = firmware_info(self.tool)
                fw_info.decode_firmware_info(read)
                fw_info.print_versions()
                self.fwInfo = fw_info

    def software_reset(self):
        firmwareInfo = bytearray()
        firmwareInfo.append(self.SOFTWARE_RESET)
        self.tool_connection.write_command(firmwareInfo)

