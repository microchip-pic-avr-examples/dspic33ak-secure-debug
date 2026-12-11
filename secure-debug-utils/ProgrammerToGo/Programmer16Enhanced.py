from ProgrammerToGo.ProgrammerPIC18F import Programmer18F
class Programmer16Enhanced(Programmer18F):
    def enterTMOD(self):
        self.applySelSpeed(True)
        if self.powerInfo.isUseLowVoltageProgramming():
            self.icd4commands.runScript("EnterTMOD_LV")
        else:
            if self.powerInfo.isIsToolPower() and self.powerInfo.isUseVppFirst() and self.hasScript("EnterTMOD_VPPFirst"):
                self.icd4commands.runScript("EnterTMOD_VPPFirst")
            else :
                self.icd4commands.runScript("EnterTMOD_HV")
    def localExitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
    def eraseCfgRows(self,start,size):
        self.icd4commands.runScriptBasic("EraseTestmemRange", self.ERASE_TIMEOUT, [start, size])
    def eraseProgramRows(self,start,size):
        self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, size])
    def erase(self):
        if self.useEraseRows():
            self.eraseChipUsingRowErase()
        else:
            self.bulkErase()
        eeDataInfo = self.devInfo.getMemInfoType('EEData')
        if eeDataInfo.getExists():
            self.eraseDataEE()
    def eraseChipUsingRowErase(self):
        pgmData = self.devInfo.getMemInfoType('Pgm')
        start = pgmData.getStartAddr()
        self.localEnterTMOD()
        self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, self.devInfo.getMemSize('Pgm')])
        self.localExitTMOD()
        # Erasing EEData is just writing blank values into the memory.
        eeDataInfo = self.devInfo.getMemInfoType('EEData')
        if eeDataInfo.getExists():
            self.localEnterTMOD()
            self.icd4commands.runScriptBasic("EraseDataEEmemRange",self.ERASE_TIMEOUT, [eeDataInfo.getStartAddr(), self.devInfo.getMemSize('EEData')])
            self.localExitTMOD()
        userDataInfo = self.devInfo.getMemInfoType('UserID')
        if userDataInfo.getExists():
           self.localEnterTMOD()
           self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT,[userDataInfo.getStartAddr(),self.devInfo.getMemSize('UserID')])
           self.localExitTMOD()
    def eraseDataEE(self):
        self.localEnterTMOD()
        eeDataInfo = self.devInfo.getMemInfoType('EEData')
        if self.useEraseRows():
            self.icd4commands.runScriptBasic("EraseDataEEmemRange", self.ERASE_TIMEOUT, [eeDataInfo.getStartAddr(),self.devInfo.getMemSize('EEData')])
        else:
            self.icd4commands.runScriptBasic("EraseDataEEmem", self.ERASE_TIMEOUT, [eeDataInfo.getStartAddr(),self.devInfo.getMemSize('EEData')])
        self.localExitTMOD()
    def endProgrammingCycle(self):
        pass
    def localEnterTMOD(self):
        self.enterTMOD()
    def readConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len, [start, len])
        self.localExitTMOD()
        return res
    def readUserIDs(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len, [start, len])
        self.localExitTMOD()
        return res
    def programUserIDs(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteIDmem", transfer.data, [start, len])
        self.localExitTMOD()






