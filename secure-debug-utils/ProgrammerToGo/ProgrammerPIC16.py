from ProgrammerToGo.Programmer16Enhanced import Programmer16Enhanced
class ProgrammerPIC16(Programmer16Enhanced):
    def readConfig(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len,[ start, len])
        self.localExitTMOD()
        return res
    # This method is the used to identify OSCCAL
    def overrideOSCCAL(self):
        return self.getCurrentOperationMask() & self.OVERWRITE_OSCCAL != 0
    # If OVERWRITE_OSCAL is set in currentOperationMask, then use
    # a script that does bulkerase and also erases OSCCAL value.
    # If not, use the normal bulkErase script which will auto-save
    # the OSCCAL value.OSCCAL does not apply to all devices in PIC16 class\
    # but scripts are modified to handle the ones which have OSCCAL
    def bulkErase(self):
        if self.overrideOSCCAL():
            self.bulkEraseIncludingOSCAL()
        else:
            super().bulkErase()
    # Erase all of memory including calibration memory
    # The program memory range is adjusted by core.
    def bulkEraseIncludingOSCAL(self):
        self.localEnterTMOD()
        self.icd4commands.runScript("EraseCalibration")
        self.localExitTMOD()
    # Erase all memory in low voltage mode
    def eraseChipUsingRowErase(self):
        pgmInfo = self.devInfo.getMemInfoType('Pgm')
        start = pgmInfo.getStartAddr()
        len = self.devInfo.getMemSize('Pgm')
        width = pgmInfo.getWidthProgram()
        # Tracks the fragmented section to be Erased
        fragLen = len
        fragStart = start
        # ICD4-403: Fragment erase in low voltage mode to avoid script timeout
        while fragLen >= self.chunkSize:
            self.localEnterTMOD()
            self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [fragStart, self.chunkSize])
            self.localExitTMOD()
            fragLen = fragLen - self.chunkSize
            fragStart = fragStart + (self.chunkSize // width)
        if fragLen > 0:
            self.localEnterTMOD()
            self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [fragStart, fragLen])
            self.localExitTMOD()
        # Erasing EEData is just writing blank values into the memory.
        eeDataInfo = self.devInfo.getMemInfoType('EEData')
        if eeDataInfo.getExists():
            self.icd4commands.runScriptBasic("EraseDataEEmemRange",self.ERASE_TIMEOUT, [eeDataInfo.getStartAddr(), self.devInfo.getMemSize('EEData')])
    # def programFlash(self,transfer):
    # The programFlash results in timeout for single word programming devices
    # with memory size equal to or more than 16K,
    # hence programming address space is split into chunks for these devices
    # Chunking might not be required here since, MPLABX timeouts are not involved here
    def programFlash(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteProgmem", transfer.data, [start, len])
        self.localExitTMOD()




