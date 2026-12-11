class Tinfo():
    def __init__(self):
        self.start = 0
        self.end = 0
        self.len = 0
        self.type = ''
        self.mask = 0
        self.data = ''
        self.aligned = True
        self.crc = 0
        self.seq = 0

class ArmM7TransferInfo(Tinfo):
    def __init__(self):
        super().__init__()
        self.ConfigBitType = ''
    def setConfigBitType(self,type):
        self.ConfigBitType = type
    def getConfigBitType(self):
        return self.ConfigBitType

class AVRConfigTransferInfo(Tinfo):
    def __init__(self):
        super().__init__()
        self.ConfigBitType = ''
    def setConfigBitType(self,type):
        self.ConfigBitType = type
    def getConfigBitType(self):
        return self.ConfigBitType

class Opinfo():
    def __init__(self, opType, opMask):
        self.opType = opType
        self.opMask = opMask
        self.tInfo = []
        self.PRODUCTION_MODE = 0x2
        self.doNotEraseAuxmem = False
        self.preserveEEPROM = False
    def addTI(self, ti):
        self.tInfo.append(ti)