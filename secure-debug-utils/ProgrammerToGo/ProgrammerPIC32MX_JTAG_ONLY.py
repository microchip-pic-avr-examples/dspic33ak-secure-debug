from ProgrammerToGo.ProgrammerPIC32MZ import ProgrammerPIC32MZ
class ProgrammerPIC32MX_JTAG_ONLY(ProgrammerPIC32MZ):
    def __init__(self):
        super().__init__()
        self.hasRowSize = False
    def init(self):
        if not self.hasRowSize:
            self.hasRowSize = True
            # For PIC32 we query some parameters from the device
            self.icd4commands.runScript("ReadDeviceParameters")
            devID = self.icd4commands.getLastResult().getData()
            cr = int.from_bytes(devID[0:4],'little')
            if cr != 0:
                pgmInfo = self.devInfo.getMemInfoType('Pgm')
                pgmInfo.setRowSizeInBytes(cr)
                bootInfo = self.devInfo.getMemInfoType('BootFlash')
                bootInfo.setRowSizeInBytes(cr)
                bootInfo.setAddrInc(pgmInfo.getAddrInc())
                bootInfo.setMask(pgmInfo.getMask())
                bootInfo.setRowEraseSize(cr)
                bootInfo.setWidthProgram(pgmInfo.getWidthProgram())
            else:
                raise Exception("parameter buffer returned null")



