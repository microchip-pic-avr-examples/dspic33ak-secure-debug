from pyicdscript import *

def IntToBuf(Num):
    buf = bytearray(4)
    buf[0] = (Num >> 0) & 0xff
    buf[1] = (Num >> 8) & 0xff
    buf[2] = (Num >> 16)  & 0xff
    buf[3] = (Num >> 24)  & 0xff
    return buf


class Jtag():
    # This class provides a set of methods for controlling and interacting 
    # with JTAG devices through the specified JTAG pins.
    def __init__(self, tool, serial_number=None):
        self.device = "GENERIC_MIPS"
        self.py = PyIcdScriptCli(tool, self.device, serial_number)
        self.commands = self.py.get_command_object()
        self.pin_mapping = {'TCK': 0, 'TMS': 1,'SWDIO': 1, 'TDI': 2, 'NTRST': 5, 'NRESET': 7}

    def __del__(self):
        self.disconnect()

    def pin(self, pin, out, delay):
        """
        Usage:
        jtag.pin(pin,out,delay)
        pin - The pin value to be changed - options :'TCK', 'TMS','SWDIO', 'TDI', 'NTRST', 'NRESET'
        out - 0 or 1 indicating pin level to be high or low
        delay - delay in microseconds after the pin change, if not required give 0 or just use jtag.pin(pin,out)
        """
        self.pin_control_simple([pin], [out], delay, True)

    def shifttms(self, pattern, delay):
        """
        Usage:
        jtag.shifttms(pattern,delay)
        pattern - change 'TMS' signal with respect to 'TCK' toggle according to the pattern supplied 'xxxxxx', where x can be 0 or 1
        delay - delay in microseconds after the pattern
        """
        pinctrl = bytearray()
        for i in pattern:
            if i == '1':
                pinctrl = pinctrl + (self.pin_control_simple(['TMS','TCK'],[1,1],delay,False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[0],delay,False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
            elif i == '0':
                pinctrl = pinctrl + (self.pin_control_simple(['TMS','TCK'],[0,1],delay,False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[0],delay,False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
        self.commands.runScript(pinctrl)

    def shiftreg(self, pattern, delay):
        """
        Usage:
        jtag.shiftreg(pattern,delay)
        pattern - change 'TDI' signal with respect to 'TCK' toggle according to the pattern supplied 'xxxxxx', where x can be 0 or 1
        The last bit the TMS is set high to leave the shift state
        delay - delay in microseconds after the pattern
        example: jtag.shiftreg("1010",1)
        """
        pinctrl = bytearray()
        pinctrl = pinctrl + self.get_tdo_value(False)
        pos = len(pattern)
        for i in pattern:
            pos = pos - 1
            if (pos == 0):
                if i == '1':
                    pinctrl = pinctrl + (self.pin_control_simple(['TDI','TCK','TMS'],[1,0,1],delay,False))
                    pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
                    pinctrl = pinctrl + self.get_tdo_value(False)
                elif i == '0':
                    pinctrl = pinctrl + (self.pin_control_simple(['TDI','TCK','TMS'],[0,0,1],delay,False))
                    pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
                    pinctrl = pinctrl + self.get_tdo_value(False)
            else:
                if i == '1':
                    pinctrl = pinctrl + (self.pin_control_simple(['TDI','TCK'],[1,0],delay,False))
                    pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
                    pinctrl = pinctrl + self.get_tdo_value(False)
                elif i == '0':
                    pinctrl = pinctrl + (self.pin_control_simple(['TDI','TCK'],[0,0],delay,False))
                    pinctrl = pinctrl + (self.pin_control_simple(['TCK'],[1],delay,False))
                    pinctrl = pinctrl + self.get_tdo_value(False)
        data = self.commands.runScriptWithUpload(pinctrl, len(pattern)+1, [])
        data = (data[1:len(data)])
        return data[::-1]

    def shifttdi(self, pattern, delay):
        """
        Usage:
        jtag.shifttdi(pattern,delay)
        pattern - change 'TDI' signal with respect to 'TCK' toggle according to the pattern supplied 'xxxxxx', where x can be 0 or 1
        delay - delay in microseconds after the pattern
        example: jtag.shiftreg("1010",1)
        """
        pinctrl = bytearray()
        pinctrl = pinctrl + self.get_tdo_value(False)
        for i in pattern:
            if i == '1':
                pinctrl = pinctrl + (self.pin_control_simple(['TDI', 'TCK'], [1, 0], delay, False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'], [1], delay, False))
                pinctrl = pinctrl + self.get_tdo_value(False)
            elif i == '0':
                pinctrl = pinctrl + (self.pin_control_simple(['TDI', 'TCK'], [0, 0], delay, False))
                pinctrl = pinctrl + (self.pin_control_simple(['TCK'], [1], delay, False))
                pinctrl = pinctrl + self.get_tdo_value(False)
        data = self.commands.runScriptWithUpload(pinctrl, len(pattern)+1, [])
        data = (data[1:len(data)])
        return data[::-1]

    def pin_control_simple(self, pins, outputs, delay, send):
        pin = 0x0
        output = 0x0
        for i in range(len(pins)):
            pin = pin | (1 << self.pin_mapping[pins[i].upper()])
            if outputs[i] == 1:
                output |= 1 << self.pin_mapping[pins[i].upper()]
        delayValue = IntToBuf(delay)
        pincontrol_script = bytearray([0x1E, 0x3A, output, pin] + list(delayValue))
        if send:
            self.commands.runScript(pincontrol_script)
        else:
            return pincontrol_script

    def enable(self):
        """
        Enables the pins to be appropriate outputs/inputs when using JTAG
        """
        jtag_enable = bytearray(b'\x1e;')
        self.commands.runScript(jtag_enable)

    def get_tdo_value(self, send):
        """
        gets the current tdo value
        """
        tdo_script_with_upload = bytearray(b'\x95\x1e=\x96')
        if send:
            bit = self.commands.runScriptWithUpload(tdo_script_with_upload, 1, [])
            return bit[0]
        else:
            return tdo_script_with_upload
    def disconnect(self):
        #self.deb.disconnect()
        pass
