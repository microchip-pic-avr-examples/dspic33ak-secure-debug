from ProgrammerToGo.Programmer33FJ import Programmer33FJ
class Programmer24FJ(Programmer33FJ):
    def __init__(self):
        super().__init__()
    def forceUseLowVoltage(self):
        return False
    def programFBoot(self,transfer):
        self.enterTMOD()
        start = transfer.start
        self.icd4commands.runScriptWithDownload("WriteFBOOT", transfer.data, [start])
    def readFBoot(self,transfer):
        self.exitTMOD()
        return self.readWord(transfer)
    def readUDID(self,transfer):
        start = transfer.start
        len   = self.getLength(transfer)
        READ_SIZE_IN_BYTES = 12 #Readprogmem method Every loop iteration is 4 instructions (12 bytes),
        unalignedLen = len % READ_SIZE_IN_BYTES #Read size should be minimum/multiple of 12.
        alignedLen = len
        if (unalignedLen !=0):
                alignedLen += READ_SIZE_IN_BYTES - unalignedLen
        self.enterTMOD()
        read = self.icd4commands.runScriptWithUpload("ReadProgmem", alignedLen, [start, alignedLen])
        return read
