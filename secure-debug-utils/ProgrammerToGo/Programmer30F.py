from ProgrammerToGo.Programmer33FJ import Programmer33FJ
class Programmer30F(Programmer33FJ):
    def __init__(self):
        super().__init__()
        self.useSmartVerify = False
    def setDevInfo(self,devInfo):
        # HARDCODING BEGINS
        # PIC pgm/test memory says it is 4 bytes. All of MPLAB handles
        # it like that. But this controller gets stuff packed! Which
        # means the width should be 3 not 4.
        self.devInfo = devInfo
        memInfo = self.devInfo.getMemInfoType('Pgm')
        memInfo.setWidthProgram(3)
        memInfo = self.devInfo.getMemInfoType('UserID')
        memInfo.setWidthProgram(3)
        memInfo = self.devInfo.getMemInfoType('Test')
        memInfo.setWidthProgram(3)
    def useEraseRows(self):
        res = False
        if self.devInfo.isUseRowEraseIfVoltageIsLow():
            vdd = self.voltagesInfo.getTargetVdd()
            if self.powerInfo.isIsToolPower():
                # if we are supplying power, then use the value of the voltage
                # we are supplying.
                vdd = self.voltagesInfo.getInternalVdd()
            min = self.devInfo.getVoltageBelowWhichUseRowErase()
            if vdd < min:
                res = True
            else:
                res = False
        return res
    def erase(self):
        self.enterTMOD()
        if(self.useEraseRows()):
            pgmData = self.devInfo.getMemInfoType('Pgm')
            start = pgmData.getStartAddr()
            sizeInBytes = self.devInfo.getMemSize('Pgm')
            self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, sizeInBytes])
            eeDataInfo = self.devInfo.getMemInfoType('EEData')
            if eeDataInfo.getExists():
                self.enterTMOD()
                self.icd4commands.runScriptBasic("EraseDataEEmemRange", self.ERASE_TIMEOUT, [eeDataInfo.getStartAddr(),self.devInfo.getMemSize('EEData')])
                self.exitTMOD()
        else:
            self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT, [self.getCodeGuardOption(), 0])
        userIDInfo = self.devInfo.getMemInfoType('UserID')
        if(userIDInfo.getExists()):
            start = userIDInfo.getStartAddr()
            sizeInBytes = self.devInfo.getMemSize('UserID')
            self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT,[start,sizeInBytes])
    def programFlash(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data, [start, len])
    def programEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteDataEEmem", transfer.data, [start, len])
    def readPgm(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[ start, len])
        return res
    def programUserIDs(self, transfer):
        self.programFlash(transfer)
    def readUserIDs(self,transfer):
        res = self.readPgm(transfer)
        return res
    def forceUseLowVoltage(self):
        return False
