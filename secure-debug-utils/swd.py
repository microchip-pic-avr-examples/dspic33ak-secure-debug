from pyicdscript import *

def IntToBuf(Num):
    buf = bytearray(4)
    buf[0] = (Num >> 0) & 0xff
    buf[1] = (Num >> 8) & 0xff
    buf[2] = (Num >> 16)  & 0xff
    buf[3] = (Num >> 24)  & 0xff
    return buf
class Swd():
    # This class provides a set of methods for controlling and interacting 
    # with SWD devices through the specified SWD pins.
    def __init__(self, tool, serial_number=None):
        self.device = 'GENERIC_CORTEX'
        self.py = PyIcdScriptCli(tool, self.device, serial_number)
        self.icd4commands = self.py.get_command_object()
        self.pin_mapping = {'SWCLK': 0, 'SWDIO': 1, 'MCLR': 7}

    def __del__(self):
        self.disconnect()

    def pin(self, pin, out, delay):
        """
        Usage:
        swd.pin(pin,out,delay)
        pin - The pin value to be changed - options :'TCK', 'TMS','SWDIO', 'TDI', 'NTRST', 'NRESET'
        out - 0 or 1 indicating pin level to be high or low
        delay - delay in microseconds after the pin change, if not required give 0 or just use swd.pin(pin,out)
        """
        self.pin_control_simple([pin], [out], delay, True)

    def pin_control_simple(self, pins, outputs, delay, send):
        pin = 0x0
        output = 0x0
        for i in range(len(pins)):
            pin = pin | (1 << self.pin_mapping[pins[i].upper()])
            if outputs[i] == 1:
                output |= 1 << self.pin_mapping[pins[i].upper()]
        delayValue = IntToBuf(delay)
        pincontrol_script = bytearray([0x1E,0x3A, output, pin ] + list(delayValue))
        if send:
            self.icd4commands.runScript(pincontrol_script)
        else:
            return pincontrol_script

    def enable(self):
        """
        Enables the pins to be appropriate outputs/inputs when using SWD
        """
        swd_enable = bytearray(b'\x1e<')
        self.icd4commands.runScript(swd_enable)

    def connect(self):
        """
        Connects to SWD target with initSWD
        """
        swd_init = bytearray([0x4A])
        self.icd4commands.runScript(swd_init)

    def Read8(self, addr):
        """_summary_

        Args:
            addr (int): Address to read

        Returns:
            bytes: the data read from the device
        """
        # Read 8-bit data from the address
        read = self.icd4commands.runScriptWithUpload("ReadEmu8", 1, [addr,1])
        return read

    def Read16(self, addr):
        """_summary_

        Args:
            addr (int): Address to read

        Returns:
            bytes: the data read from the device
        """
        # Read 16-bit data from the address
        read = self.icd4commands.runScriptWithUpload("ReadEmu16", 2, [addr,2])
        return read

    def Read32(self, addr):
        """_summary_

        Args:
            addr (int): Address to read

        Returns:
            bytes: the data read from the device
        """
        # Read 32-bit data from the address
        read = self.icd4commands.runScriptWithUpload("ReadEmu32", 4, [addr, 4])
        return read

    def Write8(self, addr, val):
        """_summary_

        Args:
            addr (int ): _description_
            val (int or bytearray): data to written to the device memory at addr
        """
        if isinstance(val, int):
            val = val.to_bytes(1, 'little')

        # Write 8-bit value to the address
        self.icd4commands.runScriptWithDownload("WriteEmu8", val, [addr, 1])

    def Write16(self, addr, val):
        """_summary_

        Args:
            addr (int ): _description_
            val (int or bytearray): data to written to the device memory at addr
        """
        if isinstance(val, int):
            val = val.to_bytes(2, 'little')
        # Write 16-bit value to the address
        self.icd4commands.runScriptWithDownload("WriteEmu16", val, [addr, 2])

    def Write32(self, addr, val):
        """_summary_

        Args:
            addr (int ): _description_
            val (int or bytearray): data to written to the device memory at addr
        """
        if isinstance(val, int):
            val = val.to_bytes(4, 'little')
        # Write 32-bit value to the address
        self.icd4commands.runScriptWithDownload("WriteEmu32", val, [addr, 4])

    def swd_transfer(self):
        swd_enable = bytearray(b'\x1e>')

    def disconnect(self):
        pass