
VID_LIST = [0x04D8]
INTERFACE   = 0x00    # Scripting interface number
CMD_IN_EP   = 0x81    # cmd in
CMD_OUT_EP  = 0x02    # cmd out
DATA_IN_EP  = 0x83    # data in
DATA_OUT_EP = 0x04    # data out
TIMEOUT     = 24000   # Timeout

# EDBG-based tools use the Atmel Vendor ID
USB_VENDOR_ID_MCHP = 0x04D8

# USB endpoint addresses for Gen 4 tools:
GEN_4_USB_IN_ENDPOINT_ADDRESS            = 0x81
GEN_4_USB_OUT_ENDPOINT_ADDRESS           = 0x02

# USB VID (Vendor ID):
ATMEL_CORPORATION_USB_VID                = 0x03EB
MICROCHIP_TECHNOLOGY_USB_VID             = 0x04D8

# USB PIDs (Product IDs) for various tools:
MPLAB_ICD_4_Q21_USB_PID_APPLICATION      = 0x9015
MPLAB_ICD_4_Q21_USB_PID_BOOTLOADER       = 0x9015

MPLAB_ICE_4_Q21_USB_PID_APPLICATION      = 0x9023
MPLAB_ICE_4_Q21_USB_PID_BOOTLOADER       = 0x901F

MPLAB_PICKIT_4_Q21_USB_PID_APPLICATION   = 0x9012
MPLAB_PICKIT_4_Q21_USB_PID_BOOTLOADER    = 0x9017

MPLAB_PKOB_4_N21_ICD_USB_PID_APPLICATION = 0x810B
MPLAB_PKOB_4_N21_ICD_USB_PID_BOOTLOADER  = 0x810A

MPLAB_PKOB_4_Q21_ICD_USB_PID_APPLICATION = MPLAB_PKOB_4_N21_ICD_USB_PID_APPLICATION
MPLAB_PKOB_4_Q21_ICD_USB_PID_BOOTLOADER  = MPLAB_PKOB_4_N21_ICD_USB_PID_BOOTLOADER

MPLAB_SNAP_ICD_N21_USB_PID_APPLICATION   = 0x9018
MPLAB_SNAP_ICD_N21_USB_PID_BOOTLOADER    = 0x9019

MPLAB_SNAP_ICD_Q21_USB_PID_APPLICATION   = 0x9030
MPLAB_SNAP_ICD_Q21_USB_PID_BOOTLOADER    = 0x9031

MPLAB_ICD_5_Q21_USB_PID_APPLICATION  =  0x903F
MPLAB_PICKIT_5_Q21_USB_PID_APPLICATION   = 0x9036

MPLAB_PROGRAMMING_ADAPTER_Q21_USB_PID_APPLICATION   = 0x903C

MPLAB_PICKIT_BASIC_USB_PID_APPLICATION = 0x9054


TOOL_SHORTNAME_TO_USB_PRODUCT_STRING = {
    'pk4': "MPLAB PICkit 4",
    'snap': "MPLAB Snap",
    'icd4': "MPLAB ICD 4",
    'pkob4': "MPLAB PKoB4",
    'ice4': "MPLAB ICE 4",
    'icd5': "MPLAB ICD 5",
    'pk5': "MPLAB PICkit 5",
    'pm5-pa': "MPLAB PM-5 PA",
    'pkbasic': "MPLAB PICKit Basic"
}

class microchipDebugTools():
    def __init__(self,timeout = TIMEOUT):
        self.vid_list = VID_LIST
        self.iface = INTERFACE
        self.command_in_ep = CMD_IN_EP
        self.command_out_ep = CMD_OUT_EP
        self.data_in_ep = DATA_IN_EP
        self.data_out_ep = DATA_OUT_EP
        self.timeout = timeout
    def is_gen4_tool(self,pid):
        usb_gen4_tools = [
            {'pid': MPLAB_ICD_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "icd4"},
            {'pid': MPLAB_ICE_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "ice4"},
            {'pid': MPLAB_PICKIT_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pk4"},
            {'pid': MPLAB_PKOB_4_N21_ICD_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pkob4"},
            {'pid': MPLAB_ICD_5_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "icd5"},
            {'pid': MPLAB_PICKIT_5_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pk5"},
            {'pid': MPLAB_SNAP_ICD_N21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "snap"},
            {'pid': MPLAB_PROGRAMMING_ADAPTER_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pm5-pa"},
            {'pid': MPLAB_PICKIT_BASIC_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pkbasic"}]

        for tool in usb_gen4_tools:
            if tool['pid'] == pid:
                return tool['tool_name']
        return None
    def gen4_tool_pid(self,short_name):
        usb_gen4_tools = [
            {'pid': MPLAB_ICD_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "icd4"},
            {'pid': MPLAB_ICE_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "ice4"},
            {'pid': MPLAB_PICKIT_4_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pk4"},
            {'pid': MPLAB_PKOB_4_N21_ICD_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pkob4"},
            {'pid': MPLAB_ICD_5_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "icd5"},
            {'pid': MPLAB_PICKIT_5_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pk5"},
            {'pid': MPLAB_SNAP_ICD_N21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "snap"},
            {'pid': MPLAB_PROGRAMMING_ADAPTER_Q21_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pm5-pa"},
            {'pid': MPLAB_PICKIT_BASIC_USB_PID_APPLICATION, 'default_report_size': 1024,'tool_name' : "pkbasic"}]

        for tool in usb_gen4_tools:
            if tool['tool_name'] == short_name:
                return tool['pid']
        return None
    def set_tool_timeout(self,timeout):
        self.timeout = timeout