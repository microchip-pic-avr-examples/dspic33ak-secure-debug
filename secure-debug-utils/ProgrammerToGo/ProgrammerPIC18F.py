
from ProgrammerToGo.programmer import Programmer
class Programmer18F(Programmer):
    def startProgrammingCycle(self,erase):
        self.enterTMOD()
        if erase:
            self.erase()
    def enterTMOD(self):
        self.applySelSpeed(True)
        if self.powerInfo.isUseLowVoltageProgramming():
            self.icd4commands.runScript("EnterTMOD_LV")
        else:
            self.icd4commands.runScript("EnterTMOD_HV")
    def exitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
    def getTargetID(self):
        self.enterTMOD()
        Mask = self.devInfo.getdeviceIDMask()
        expectedDevID = self.devInfo.getdeviceID()
        devIDSuccess = True
        if Mask != 0:
            #Check if the script is present, else this will throw an exception
            if self.icd4commands.hasScript("GetDeviceID"):
                self.icd4commands.runScript("GetDeviceID")
                devID = self.icd4commands.getLastResult().getData()
                actualDevID = int.from_bytes(devID[0:4],'little')
                print("Device ID found: %s" % (hex(actualDevID & Mask)))
                if (actualDevID & Mask) != (expectedDevID & Mask):
                    devIDSuccess = False
                else:
                    devIDSuccess = True
        if devIDSuccess:
            print("Device ID successfully verified")
        else:
            raise Exception("!!!!!!!!!!!!!!!!!Device ID check failed!!!!!!!!!!!!!!!!!!!!\n")
        self.exitTMOD()
    def localEnterTMOD(self):
        pass
    def localExitTMOD(self):
        pass
    def programFlash(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,start,len)
        self.localExitTMOD()
    def programConfig(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteConfigmem", transfer.data, start, len)
        self.localExitTMOD()
    def readPgm(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[start, len])
        self.localExitTMOD()
        return res
    def readConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[ start, len])
        self.localExitTMOD()
        return res
    def eraseChipUsingRowErase(self):
        pgmData = self.devInfo.getMemInfoType('Pgm')
        start = pgmData.getStartAddr()
        self.localEnterTMOD()
        self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, self.devInfo.getMemSize('Pgm')])
        self.localExitTMOD()
        #TODO: MHD-774: Require erase mechanism to be added for EEDATA
        userDataInfo = self.devInfo.getMemInfoType('UserID')
        if userDataInfo.getExists():
           self.localEnterTMOD()
           self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT,[userDataInfo.getStartAddr(),self.devInfo.getMemSize('UserID')])
           self.localExitTMOD()
    def bulkErase(self):
        self.localEnterTMOD()
        if self.powerInfo.isUseLowVoltageProgramming():
            self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT, [self.ERASE_FLAG_USING_LVP_TESTMODE, 0])
        else:
            self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT, [self.ERASE_FLAG_USING_HVP_TESTMODE, 0])
        self.localExitTMOD()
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
        if self.useEraseRows():
            self.eraseChipUsingRowErase()
        else:
            self.bulkErase()
    def programEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteDataEEmem", transfer.data, [start, len])
        self.localExitTMOD()
    def programFlashData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteFlashdatamem", transfer.data, [start, len])
        self.localExitTMOD()
    def readEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadDataEEmem", len,[ start, len])
        self.localExitTMOD()
        return res
    def readFlashData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadFlashdatamem", len,[start, len])
        self.localEnterTMOD()
        return res
    def programUserIDs(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        self.icd4commands.runScriptWithDownload("WriteIDmem", transfer.data,[])
        self.localEnterTMOD()
    def readUserIDs(self,transfer):
        data = self.readPgm(transfer)
        return data
    def verifyWormMemory(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.localEnterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", transfer.data, [start, len])
        self.localEnterTMOD()
        return res
    def endOfOperations(self):
        self.exitTMOD()
    def cleanBeforeMclrChange(self):
        self.exitTMOD()
    def getTransferRank(self,transfer):
        if transfer.type == "Cfg":
            return transfer.seq + 1000
        else:
            return transfer.seq
    # optimizeTransferOrder(self, transfers):
    # Do all memories first, then do the config memories last, so the code protect
    # bit is programmed & verified last.
    def optimizeTransferOrder(self, transfers):
        if len(transfers) > 1:
            i = 0
            for t in transfers:
                t.seq = i
                i += 1
            transfers.sort(key=self.getTransferRank)
        return transfers
