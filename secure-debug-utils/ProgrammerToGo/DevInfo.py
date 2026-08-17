class MemInfo ():
    def __init__(self):
        self.type = ''
        self.exists = False
        self.startAddr = 0
        self.endAddr = 0
        self.rowSize = 0
        self.rowEraseSize = 0
        self.addrInc = 0
        self.widthProgram = 0
        self.mask = 0
    def getMask(self):
        return self.mask
    def setMask(self,mask):
        self.mask = mask
    def getExists(self):
        return self.exists
    def setExists(self,exists):
        self.exists = exists
    def getStartAddr(self):
        return self.startAddr
    def setStartAddr(self,startAddr):
        self.startAddr = startAddr
    def getEndAddr(self):
        return self.endAddr
    def setEndAddr(self,endAddr):
        self.endAddr = endAddr
    def getRowSize(self):
        return self.rowSize
    def getRowSizeInBytes(self):
        return (self.getRowSize() // self.getAddrInc()) * self.getWidthProgram()
    def setRowSize(self,rowSize):
        self.rowSize = rowSize
    def setRowSizeInBytes(self,rowSizeInBytes):
        self.rowSize = (rowSizeInBytes * self.getAddrInc()) // self.getWidthProgram()
    def getRowEraseSize(self):
        return self.rowEraseSize
    def getRowEraseSizeInBytes(self):
        return (self.getRowEraseSize() // self.getAddrInc()) * self.getWidthProgram()
    def setRowEraseSize(self,rowEraseSize):
        self.rowEraseSize = rowEraseSize
    def getAddrInc(self):
        return self.addrInc
    def setAddrInc(self,addrInc):
        self.addrInc = addrInc
    def getWidthProgram(self):
        return self.widthProgram
    def setWidthProgram(self,widthProgram):
        self.widthProgram = widthProgram

class Avr8XDeviceContext():
    def __init__(self):
        # UPDI auto-bauding has a limitation in that the highest frequencies can only
        # be used at high-enough voltage. The four cut-off voltages below are default
        # values based on the tiny817 characterisation. Unfortunately this is not
        # information which is in XML delivered from IC, since it is characterised
        # rather than designed, and can vary with process. TSD-6355.
        # The four values below are taken from the tool FW source code (command_handler_avr_updi.c:842).
        # New AVR devices made with the 340k process (AVRDA) use a regulated process
        # which means the device can run on highest frequency on all voltage levels. 
        # TINYX_FUSES_BASE             = 0x26, 2 bytes
        self.fusesStart = 0x26
        # TINYX_LOCK_BASE              = 0x28, 2 bytes
        self.lockbitsStart = 0x28
        # TINYX_PROG_BASE              = 0x00, 2 bytes
        self.progmemOffset = 0x0
        # TINYX_UPDI_HV_IMPLEMENTATION = 0x2F, 1 byte, Indicates the target UPDI HV implementation
        self.updiHvImplementation = 0x2F

class MegaAvrJtagDeviceContext():
    def __init__(self):
        # Device context from
        # *  - https://onlinedocs.microchip.com/pr/GUID-33422CDF-8B41-417C-9C31-E4521ADAE9B4-en-US-2/GUID-9656AF1F-A22A-4B3C-90B1-58028796B2BC.html
        # TINYX_FUSES_BASE             = 0x26, 2 bytes
        self.progBaseAddress = 0x0


class XmegaPdiDeviceContext():
    def __init__(self):
        # Device context from https://onlinedocs.microchip.com/pr/GUID-33422CDF-8B41-417C-9C31-E4521ADAE9B4-en-US-2/GUID-76DCC439-3F24-4035-A884-497189263C6B.html
        self.appSectionOffset = 0
        self.bootSectionOffset = 0
        self.fuseRegistersOffset = 0
        self.lockRegistersOffset = 0
        self.eepromOffset = 0
        self.userSignaturesOffset = 0
        

class DeviceInfo():
    def __init__(self):
        self.deviceName = ''
        self.CfgRequiredBitsMask = 0
        self.programmerType = ''
        self.family = ''
        self.subFamily = ''
        self.useRowEraseIfVoltageIsLow = False
        self.voltageBelowWhichUseRowErase = 0
        self.Vpp = 4000
        self.mInfo = []
        self.deviceIDMask = 0
        self.deviceID = 0
        self.Avr8XDeviceContext = []
        self.MegaAvrJtagDeviceContext = []
        self.XmegaPdiDeviceContext = []
    def getVpp(self):
        return self.Vpp
    def setVpp(self,Vpp):
        self.Vpp = Vpp
    def setMemInfo(self,mInfo):
        self.mInfo = mInfo
    def getMemInfo(self):
        return self.mInfo
    def getMemInfoType(self,type):
        for i in range(len(self.mInfo)):
            if self.mInfo[i].type is type:
                return self.mInfo[i]
        return None
    def getMemSize(self,type):
        for i in range(len(self.mInfo)):
            if self.mInfo[i].type == type:
                memType = self.mInfo[i]
                start = memType.getStartAddr()
                end = memType.getEndAddr()
                widthProgram = memType.getWidthProgram()
                addrInc = memType.getAddrInc()
                return ((end - start + 1) // addrInc) * widthProgram
    def getNumberOfRows(self,type):
        for i in range(len(self.mInfo)):
            if self.mInfo[i].type == type:
                return self.getMemSize(type) // self.mInfo[i].getRowSizeInBytes()
    def isUseRowEraseIfVoltageIsLow(self):
        return self.useRowEraseIfVoltageIsLow
    def setUseRowEraseIfVoltageIsLow(self,useRowEraseIfVoltageIsLow):
        self.useRowEraseIfVoltageIsLow = useRowEraseIfVoltageIsLow
    def getVoltageBelowWhichUseRowErase(self):
        return self.voltageBelowWhichUseRowErase
    def setVoltageBelowWhichUseRowErase(self, voltageBelowWhichUseRowErase):
        self.voltageBelowWhichUseRowErase = voltageBelowWhichUseRowErase
    def getDeviceName(self):
        return self.deviceName
    def setDeviceName(self,deviceName):
        self.deviceName = deviceName
    def getProgrammerType(self):
        return self.programmerType
    def setProgrammerType(self,programmerType):
        self.programmerType = programmerType
    def getFamily(self):
        return self.family
    def setFamily(self,family):
        self.family = family
    def getSubFamily(self):
        return self.subFamily
    def setSubFamily(self,subFamily):
        self.subFamily = subFamily
    def getCfgRequiredBitsMask(self):
        return self.CfgRequiredBitsMask
    def setCfgRequiredBitsMask(self,CfgRequiredBitsMask):
        self.CfgRequiredBitsMask = CfgRequiredBitsMask
    def getdeviceIDMask(self):
        return self.deviceIDMask
    def getdeviceID(self):
        return self.deviceID
    def getAvr8XDeviceContext(self):
        return self.Avr8XDeviceContext
    def setAvr8XDeviceContext(self, devContext):
        self.Avr8XDeviceContext = devContext
    def getMegaAvrJtagDeviceContext(self):
        return self.MegaAvrJtagDeviceContext
    def setMegaAvrJtagDeviceContext(self, devContext):
        self.MegaAvrJtagDeviceContext = devContext
    def getXmegaPdiDeviceContext(self):
        return self.XmegaPdiDeviceContext
    def setXmegaPdiDeviceContext(self, devContext):
        self.XmegaPdiDeviceContext = devContext




