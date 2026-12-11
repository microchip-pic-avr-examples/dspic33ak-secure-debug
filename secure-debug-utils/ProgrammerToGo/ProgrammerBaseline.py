from ProgrammerToGo.ProgrammerPIC16 import ProgrammerPIC16
class ProgrammerBaseline(ProgrammerPIC16):
    def localEnterTMOD(self):
        pass
    def localExitTMOD(self):
        pass
    def programFlash(self, transfer):
        super().programFlash(transfer)
    def bulkEraseIncludingOSCAL(self):
        self.localEnterTMOD()
        self.icd4commands.runScript("EraseCalibration")
        self.localExitTMOD()
    def bulkErase(self):
        if self.overrideOSCCAL():
            self.bulkEraseIncludingOSCAL()
        else:
            self.localEnterTMOD()
            self.icd4commands.runScript("EraseChip")
            self.localExitTMOD()
    def eraseChipUsingRowErase(self):
        if self.overrideOSCCAL():
            self.eraseChipUsingRowErase()
        else:
            self.eraseChipUsingRowEraseSavingOSCCAL()
    def eraseChipUsingRowEraseSavingOSCCAL(self):
        pgmInfo = self.devInfo.getMemInfoType('Pgm')
        start = pgmInfo.getStartAddr()
        len = self.devInfo.getMemSize('EEData') - pgmInfo.getWidthProgram()
        self.localEnterTMOD()
        self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, len])
        self.localExitTMOD()
    def readUserIDs(self, transfer):
        res  = self.readPgm(transfer)
        return res
    def programUserIDs(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteIDmem", transfer.data, [start, len])
        self.localExitTMOD()
    def WriteVariantID(self):
        self.localEnterTMOD()
        self.icd4commands.runScript("WriteVariantID")
        self.localExitTMOD()




