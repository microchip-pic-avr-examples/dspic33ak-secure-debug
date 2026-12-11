GET_FW_INFO_TYPE_APP  = 0xAF
GET_FW_INFO_TYPE_BOOT = 0xBF

GET_FW_INFO_INDEX_FW_TYPE = 1
GET_FW_INFO_SIZE = 512
GET_FW_INFO_INDEX_FIRMWARE_VERSION_MAJOR = 3
GET_FW_INFO_INDEX_FIRMWARE_VERSION_MINOR = 4
GET_FW_INFO_INDEX_FIRMWARE_VERSION_REVISION = 5
GET_FW_INFO_INDEX_EMAC1SA0 = 6
GET_FW_INFO_INDEX_EMAC1SA1 = 10
GET_FW_INFO_INDEX_EMAC1SA2 = 14
GET_FW_INFO_INDEX_EMAC1SA3 = 207
GET_FW_INFO_INDEX_DEVID0 = 18
GET_FW_INFO_INDEX_DEVID1 = 203
GET_FW_INFO_INDEX_DEVSN0 = 22
GET_FW_INFO_INDEX_DEVSN1 = 26
GET_FW_INFO_INDEX_SERIAL_NUMBER_ASCIIZ = 32
GET_FW_INFO_MAX_SERIAL_NUMBER_SIZE = 127
GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_MAJOR = 164
GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_MINOR = 165
GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_REVISION = 166
GET_FW_INFO_INDEX_HAS_AVR_DEVICE_SUPPORT_RAW_VALUE = 167
GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_RESERVED = 171
GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_MAJOR = 172
GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_MINOR = 173
GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_REVISION = 174
GET_FW_INFO_COMPATIBILITY_VERSION_INDEX = 175
GET_FW_INFO_INDEX_FPGA_TYPE = 179
GET_FW_INFO_INDEX_FPGA_VERSION_MAJOR = 180
GET_FW_INFO_INDEX_FPGA_VERSION_MINOR = 181
GET_FW_INFO_INDEX_FPGA_VERSION_REVISION = 182
GET_FW_INFO_INDEX_FPGA_VERSION_MAGIC = 183
GET_FW_INFO_INDEX_HAS_PCB_ID = 187
GET_FW_INFO_INDEX_PCB_ID = 191
GET_FW_INFO_INDEX_PROGRAMMER_TO_GO_MODE_RAW_VALUE = 215
GET_FW_INFO_INDEX_HAS_KIT_DETECTION_CONFIGURATION_AREA_READ_CAPABILITY = 219

GET_FW_INFO_INDEX_CYPRESS_EZ_USB_FX3_FIRMWARE_VERSION_RESERVED = 223
GET_FW_INFO_INDEX_CYPRESS_EZ_USB_FX3_FIRMWARE_VERSION_MAJOR    = 224
GET_FW_INFO_INDEX_CYPRESS_EZ_USB_FX3_FIRMWARE_VERSION_MINOR    = 225
GET_FW_INFO_INDEX_CYPRESS_EZ_USB_FX3_FIRMWARE_VERSION_REVISION = 226
GET_FW_INFO_INDEX_HAS_UPDATE_BOOTLOADER_CAPABILITY_RAW_VALUE   = 227
GET_FW_INFO_INDEX_HAS_POE_AND_DIFFERENT_USB_CURRENT_CAPABILITY_RAW_VALUE   = 231
GET_FW_INFO_INDEX_GET_POE_AND_DIFFERENT_USB_CURRENT_CAPABILITY_STATUS   = 235
GET_FW_INFO_FPGA_VERSION_MAGIC_VALUE = 0x55

class firmware_info():
    def __init__(self, tool):
        self.tool_name = tool
        self.script_version = None
        self.firmware_version = None
        self.fpga_version = None
        self.has_fpga = {'icd4': True,'icd5':True,'pk4':False,'pk5':False,'pkob4':False,'ice4':True,'snap':False,'pm5-pa':True,'pkbasic':False}
        self.boot_version = None
        self.pcb_id = None
    def decode_firmware_info(self,data):
            if (len(data) != GET_FW_INFO_SIZE):
                raise Exception("Firmware Info is invalid")
            if data[GET_FW_INFO_INDEX_FW_TYPE] == GET_FW_INFO_TYPE_BOOT:
                self.boot_version = "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_MAJOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_MINOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_REVISION]))[2:])
                self.firmware_version = "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_MAJOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_MINOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_APP_FIRMWARE_VERSION_REVISION]))[2:])
            elif data[GET_FW_INFO_INDEX_FW_TYPE] == GET_FW_INFO_TYPE_APP:
                self.firmware_version = "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_MAJOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_MINOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FIRMWARE_VERSION_REVISION]))[2:])
                self.boot_version = "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_MAJOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_MINOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_ACTIVE_BOOT_FIRMWARE_VERSION_REVISION]))[2:])
                if (data[GET_FW_INFO_INDEX_HAS_PCB_ID] == 1):
                    self.pcb_id = data[GET_FW_INFO_INDEX_PCB_ID]
            else:
                raise Exception("Unknown Firmware Type")
            if self.has_fpga[self.tool_name] and data[GET_FW_INFO_INDEX_FPGA_VERSION_MAGIC] == GET_FW_INFO_FPGA_VERSION_MAGIC_VALUE:
                self.fpga_version = "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FPGA_VERSION_MAJOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FPGA_VERSION_MINOR]))[2:]) + "." + "{:0>2}".format(str(hex(data[GET_FW_INFO_INDEX_FPGA_VERSION_REVISION]))[2:])
    def print_versions(self):
        print("*****************************************************\r\n")
        print("Current tool version:")
        if (self.firmware_version != None):
            print("Application version...........%s" % self.firmware_version)
        if (self.boot_version != None):
            print("Boot version..................%s" % self.boot_version)
        if (self.fpga_version != None):
            print("FPGA version..................%s" % self.fpga_version)
        if (self.pcb_id != None):
            print("PCB version...................%s" % self.pcb_id)
        print("*****************************************************\r\n")
