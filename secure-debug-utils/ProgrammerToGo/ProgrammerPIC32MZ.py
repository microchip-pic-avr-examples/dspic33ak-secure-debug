from ProgrammerToGo.programmer import Programmer
class ProgrammerPIC32MZ(Programmer):
    def __init__(self):
        super().__init__()
        self.useSmartVerify = True
    def enterTMOD(self):
        if not self.g_mode_state == self.ENTERED_ICSP:
            self.icd4commands.runScript("EnterTMOD_LV")
            self.icd4commands.runScript("InitJTAG")
            self.g_mode_state = self.ENTERED_ICSP
    def enterTMOD_pe(self):
        if not self.g_mode_state == self.ENTERED_PE:
            if self.pe.getProgramExecLength() != 0:
                self.enterTMOD()
                self.icd4commands.runScript("SetupSerialMode")
                self.icd4commands.runScript("LoadLoader")
                self.icd4commands.runScriptWithDownload("DownloadPE", self.pe.getProgramExecPath(), [self.pe.getProgramExecAddress(), self.pe.getProgramExecLength()])
                self.icd4commands.runScript("TestPEConnect")
                self.g_mode_state = self.ENTERED_PE
    def exitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
        self.g_mode_state = self.MODE_STATE_UNINIT
    def getTargetID(self):
        self.init()
        self.enterTMOD()
        devIDSuccess = True
        Mask = self.devInfo.getdeviceIDMask()
        expectedDevID = self.devInfo.getdeviceID()
        actualDevID = 0
        if Mask != 0:
            if self.icd4commands.hasScript("GetDeviceID"):
                self.icd4commands.runScript("GetDeviceID")
                devID = self.icd4commands.getLastResult().getData()
                actualDevID = int.from_bytes(devID[0:4],'little')
                if (actualDevID & Mask) != (expectedDevID & Mask):
                    devIDSuccess = False
                else:
                    devIDSuccess = True
        if devIDSuccess:
            print("Device ID successfully verified")
            print("Device ID: ",hex(actualDevID & Mask))
        else:
            raise Exception("!!!!!!!!!!!!!!!!!Device ID check failed!!!!!!!!!!!!!!!!!!!!\n")
    def startProgrammingCycle(self,erase):
        if erase:
            self.erase()
        self.getTargetID()
        # Code protect errors will be handled by compare errors in PK4 Firmware
        last_result = self.icd4commands.runScriptBasic("CheckCodeProtect",-1,[0,0])
        if last_result.getStatus() != 0:
            if last_result.getStatus() == 0x102:
                raise Exception("The part is code protected")

    def erase(self):
        self.g_mode_state = self.MODE_STATE_UNINIT
        # Forcing of enterTMOD is required before erasing, so that a code protected
        # device is erased properly.
        self.enterTMOD()
        self.icd4commands.runScript("EraseChip")
        self.icd4commands.runScript("ExitTMOD")
        self.g_mode_state = self.MODE_STATE_UNINIT
    def programFlash(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD_pe()
        # Check for transfer address alignment according to row boundary
        if not transfer.aligned:
            self.icd4commands.runScriptWithDownload("P32PE_ProgramCluster", transfer.data,[ start, len])
        else:
            self.icd4commands.runScriptWithDownload("WriteProgmemPE", transfer.data, [start, len])
    def programConfig(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD_pe()
        # MHD-776: Fix for DEBUG=ON settings with respect to JTAG-PIC32 device class is not required.
        self.icd4commands.runScriptWithDownload("WriteConfigmemPE", transfer.data,[ start, len])
    def endProgrammingCycle(self):
        self.icd4commands.runScript("ExitTMOD")
        self.g_mode_state = self.MODE_STATE_UNINIT
    def readPgm(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD_pe()
        chunkStart = start
        chunkLen = len
        res = bytearray()
        while chunkLen >= 0x4000:
            res = res + self.icd4commands.runScriptWithUpload("ReadProgmemPE", 0x4000,[chunkStart,0x4000])
            chunkStart = chunkStart + 0x4000
            chunkLen = chunkLen - 0x4000
        if chunkLen < 0x4000 and chunkLen > 0:
            res = res + (self.icd4commands.runScriptWithUpload("ReadProgmemPE", chunkLen, [chunkStart,chunkLen]))
        return res
    def readBoot(self,transfer):
        return self.readPgm(transfer)
    def readConfig(self,transfer):
        return self.readPgm(transfer)
    def endOfOperations(self):
        self.exitTMOD()
    def cleanBeforeMclrChange(self):
        self.exitTMOD()
    def verifyWithCRC(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD_pe()
        self.icd4commands.runScriptBasic("CalcCRC_PE", -1, [start, len])
        crc = getLastResult()
        if transfer.crc != crc:
            # Maybe try to verify flash by reading
            print("Program memory CRC Verify Failed CRC %d but lets read and verify \n" % crc)
            self.readPgm(transfer)
        else:
            print("-----------------Program memory CRC Verify Successful----------------\n")
    def verify(self, transfer):
        isPgmMem = ((transfer.type == "Pgm") and (transfer.mask & self.CONFIG_IN_PROGRAM == 0))
        if self.useSmartVerify and isPgmMem:
            self.verifyWithCRC(transfer)
        else:
            super().verify(transfer)


        







