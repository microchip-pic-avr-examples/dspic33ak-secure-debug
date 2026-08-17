@unique
class CommandErrors(Enum):
    API_NO_ERROR                              = 0x00 # No error or issues occurred -- the API command operation was successful.

    # Bootloader API low-level EEFC intrinsic flash-related errors:
    API_FLASH_EEFC_MECCEMSB_ERROR             = 0x60 # Multiple errors detected and NOT corrected on 64 MSB part of the flash memory.
    API_FLASH_EEFC_UECCEMSB_ERROR             = 0x61 # One unique error detected but corrected on 64 MSB data bus of the flash memory.
    API_FLASH_EEFC_MECCELSB_ERROR             = 0x62 # Multiple errors detected and NOT corrected on 64 LSB part of the flash memory.
    API_FLASH_EEFC_UECCELSB_ERROR             = 0x63 # One unique error detected but corrected on 64 LSB data bus of the flash memory.
    API_FLASH_EEFC_FLERR_ERROR                = 0x64 # A Flash memory error occurred at the end of programming (erase/verify or write/verify test has failed).
    API_FLASH_EEFC_FLOCKE_ERROR               = 0x65 # Programming/erase of at least one locked region has happened.
    API_FLASH_EEFC_FCMDE_ERROR                = 0x66 # An invalid command and/or a bad keyword was sent to the flash controller.

    # Bootloader API higher-level EEFC custom errors:
    API_FLASH_EEFC_FSR_FRDY_BIT_TIMEOUT_ERROR = 0x70 # A flash ready status flag timeout error has occurred.
    API_FLASH_EEFC_ILLEGAL_WAIT_STATE_VALUE   = 0x71 # An illegal flash wait state value was received.
    API_FLASH_EEFC_LOCK_ATTEMPT_FAILED        = 0x72 # A lock attempt on a flash lock region failed.
    API_FLASH_EEFC_UNLOCK_ATTEMPT_FAILED      = 0x73 # An unlock attempt on a flash lock region failed.
    API_FLASH_EEFC_NOT_INITIALIZED            = 0x74 # An attempt to use the flash driver before it was initialized error.

    #Bootloader API higher-level flash/EEPROM-related errors:
    API_FLASH_ILLEGAL_TYPE_REQUEST            = 0x80 # An operation on an invalid flash type was requested. Legal flash types are 'PFM' or 'BFM'.
    API_FLASH_ADDR_NOT_PAGE_ALIGNED           = 0x81 # The address argument received is not page-aligned.
    API_FLASH_ADDR_NOT_16_PAGE_ALIGNED        = 0x82 # The address argument received is not aligned to a 16-native page boundary.
    API_FLASH_POST_WRITE_VERIFY_FAILED        = 0x83 # The flash memory post-write verification operation indicates the flash memory write was not successful.
    API_FLASH_PAGE_WR_REQ_BUT_NOT_ERASED      = 0x84 # A flash page was found not to be erased when a row write was requested.
    API_FLASH_POST_ERASE_BLANK_FAILURE        = 0x85 # Flash memory was found not to be erased during the post-erase blank check.
    API_FLASH_ILLEGAL_APPLICATION_ADDRESS     = 0x86 # An address outside of Application space was received.
    API_FLASH_BOOT_WR_REQ_BUT_NOT_ERASED      = 0x87 # An attempt was made to write to a non-erased flash area of the Bootloader.
    API_FLASH_BOOT_ERASE_NOT_IMPLEMENTED      = 0x88 # Erasing the Bootloader from within the Bootloader (old design) has been deprecated.
    API_FLASH_BOOT_WRITE_NOT_IMPLEMENTED      = 0x89 # Writing (re-flashing) the Bootloader from within the Bootloader (old design) has been deprecated.

    API_SERIAL_EEPROM_ACCESS_ERROR            = 0xB0 # Error accessing the I2C serial EEPROM.

    #Bootloader API general/miscellaneous errors:
    API_CRC_MISMATCH_RAM_BOOT_IMAGE           = 0xC0 # CRC signature mismatch on the boot image RAM buffer received.
    API_ILLEGAL_ARGUMENT                      = 0xC1 # An illegal argument was received.
    API_ILLEGAL_LOCK_MEMORY_RANGE_ARGUMENT    = 0xC2 # An illegal lock memory range argument was received.
    API_IMAGE_CRC_MISMATCH_RAM_VS_BOOT        = 0xC3 # CRC signature mismatch between received RAM image and post-write of entire Bootloader.

    API_UNKNOWN_ERROR                         = 0xF0  # Unassigned error code (it is a firmware bug if client code ever receives this code).
