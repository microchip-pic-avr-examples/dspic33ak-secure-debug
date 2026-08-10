from ProgrammerToGo.ProgrammerPIC16 import ProgrammerPIC16
class ProgrammerHCS(ProgrammerPIC16):
    def localEnterTMOD(self):
        self.icd4commands.runScript("EnterTMOD_LV")
    def localExitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
    def enterTMOD(self):
        self.icd4commands.runScript("EnterTMOD_LV")
    def exitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
    def startProgrammingCycle(self,erase):
        print("Start Programming cycle\n")
    def endProgrammingCycle(self):
        print("End Programming cycle\n")
    def endOfOperations(self):
        pass
    def erase(self):
        pass
    def programEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteDataEEmem", transfer.data, [start, len])
        #self.localExitTMOD()
    def isDeviceEEPROMVerifyDisabled(self):
        if self.devInfo.getDeviceName().startswith("HCS5"):
            return True
        else:
            return False
    def readEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if not self.isDeviceEEPROMVerifyDisabled(): 
            #self.localEnterTMOD()
            res = self.icd4commands.runScriptWithUpload("ReadDataEEmem", len,[start, len])
            return res # No need to verify...we are just reading
        else:
            print("No need to verify\n")
        self.localExitTMOD()