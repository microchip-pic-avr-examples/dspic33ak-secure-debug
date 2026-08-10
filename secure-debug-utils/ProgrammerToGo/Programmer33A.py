from ProgrammerToGo.programmer import Programmer

class Programmer33A(Programmer):
    def enterTMOD(self):
        if self.g_mode_state != self.ENTERED_ICSP:
            self.icd4commands.runScript("EnterTMOD_LV")
            self.g_mode_state = self.ENTERED_ICSP
    def exitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
        self.g_mode_state = self.MODE_STATE_UNINIT
    def endOfOperations(self):
        pass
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
                    print("Device ID Expected: %s" % (hex(expectedDevID & Mask)))
                    devIDSuccess = False
                else:
                    devIDSuccess = True
        if devIDSuccess:
            print("Device ID successfully verified")
        else:
            raise Exception("!!!!!!!!!!!!!!!!!Device ID check failed!!!!!!!!!!!!!!!!!!!!\n")
    def startProgrammingCycle(self, erase):
        if erase:
            self.erase()
    def endProgrammingCycle(self):
        pass
    def readMem(self, start, buf, len):
        self.enterTMOD()
        dataRead = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[start,len])
        return dataRead
    def writeMem(self, start, data, len):
        self.enterTMOD()
        rowSizeInBytes = 512
        rows = (len // rowSizeInBytes) * rowSizeInBytes
        rem = len - rows
        if (rows > 0):
            self.icd4commands.runScriptWithDownload("WriteProgmem", data, [start, len])
        if (rem > 0):
            rembuf = data
            if rows > 0:
                rembuf = data[rows:]
            padding_size = 16 - (len(rembuf) % 16)
            rembuf = rembuf + bytearray(padding_size)
            self.icd4commands.runScriptWithDownload("WriteProgmemWords", rembuf, [start + rows, len(rembuf)])

    def programFlash(self, transfer):
        self.writeMem(transfer.start, transfer.Data, self.getLength(transfer))
    def programConfig(self, transfer):
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteProgmemWords", transfer.data, [transfer.start, self.getLength(transfer)])
    def programFBoot(self, transfer):
        self.writeMem(transfer.start, transfer.data, self.getLength(transfer))
        self.exitTMOD()
    def readPgm(self, transfer):
        return self.readMem(transfer.start, transfer.data, self.getLength(transfer))
    def readConfig(self, transfer):
        return self.readMem(transfer.start, transfer.data, self.getLength(transfer))
    def readFBoot(self, transfer):
        return self.readMem(transfer.start, transfer.data, self.getLength(transfer))
    def erase(self):
        self.enterTMOD()
        self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT,[0,0])
        self.exitTMOD()
    def cleanBeforeMclrChange(self):
        self.exitTMOD()




