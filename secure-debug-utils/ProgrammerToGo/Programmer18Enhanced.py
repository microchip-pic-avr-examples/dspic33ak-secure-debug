from ProgrammerToGo.Programmer16Enhanced import Programmer16Enhanced
class Programmer18Enhanced(Programmer16Enhanced):
    def readConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        oddAddrNeedsPadding = ((start & 1) == 1)
        if oddAddrNeedsPadding:
            start = start - 1
            len = len + 1
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len, [start, len])
        self.localExitTMOD()
        return res
    def readUserIDs(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadIDmem", len,[ start, len])
        self.localExitTMOD()
        return res
    def erase(self):
        if self.useEraseRows():
            self.eraseChipUsingRowErase()
        else:
            self.bulkErase()
    def bulkErase(self):
        super().bulkErase()
        eeDataInfo = self.devInfo.getMemInfoType('EEData')
        if eeDataInfo.getExists():
            self.localEnterTMOD()
            self.icd4commands.runScriptBasic("EraseDataEEmem", self.ERASE_TIMEOUT, [0,0])
            self.localExitTMOD()
    def eraseChipUsingRowErase(self):
        super().eraseChipUsingRowErase()





