from ProgrammerToGo.ProgrammerPIC32MZ import ProgrammerPIC32MZ
import time
class Programmer33FJ(ProgrammerPIC32MZ):
    def __init__(self):
        super().__init__()
        self.usePE = True
        self.isDE = True
        self.pe_len = 0
        self.pe_address = 0
        self.isPEUsable = True
        self.TEST_PE_CONNECT_FAILED = 0x102
        self.useSmartVerify = True
        self.requiresSpecialWormHandlingForCodeProtect = True
    def enterTMOD_PE(self):
        # enterTMOD_PE method takes care of,
        # - writing PE when the device does not have one already and setting wrotePE flag
        # - setting isPEUsable flag to denote if the either TestPEConnect failed or 
        # if PE could not be written and verified correctly (wrotePE).
        # - setting ProgrammingState.EnteredPE state when PE can be successfully talked to.
        if not self.g_mode_state ==  self.ENTERED_PE:
            if not self.wrotePE:
                self.wrotePE = self.writeProgramExec()
            if self.g_mode_state == self.ENTERED_ICSP:
                self.exitTMOD()
                self.g_mode_state = self.MODE_STATE_UNINIT
            if self.wrotePE:
                self.applySelSpeed(False)
                try:
                    self.icd4commands.runScript("EnterTMOD_PE")
                    self.icd4commands.runScript("TestPEConnect")
                    self.g_mode_state =  self.ENTERED_PE
                except:
                    self.isPEUsable = False
                    self.exitTMOD()
            else:
                self.isPEUsable = False
                self.exitTMOD()
    def enterTMOD(self):
        if self.g_mode_state == self.ENTERED_PE:
            self.exitTMOD()
        if self.g_mode_state != self.ENTERED_ICSP:
            self.applySelSpeed(True)
            if self.powerInfo.isUseLowVoltageProgramming():
                self.icd4commands.runScript("EnterTMOD_LV")
            else:
                self.icd4commands.runScript("EnterTMOD_HV")
            self.g_mode_state = self.ENTERED_ICSP
    def exitTMOD(self):
        self.icd4commands.runScript("ExitTMOD")
        self.g_mode_state = self.MODE_STATE_UNINIT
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
    def startProgrammingCycle(self,erase):
        if erase:
            self.erase()
    def erase(self):
        self.g_mode_state = self.MODE_STATE_UNINIT
        # Forcing of enterTMOD is required before erasing, so that a code protected
        # device is erased properly.
        self.enterTMOD()
        self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT, [self.getCodeGuardOption(), 0])
        self.wrotePE = False
        # This 100 ms delay was used for all 16 bit devices in testScripts java
        # project. A PIC24FJ512GA606 device fails to erase the device completely,
        # without the delay. Refer SSR ICD4-191.
        time.sleep(1)
        # Program user IDs to 0xff's
        userDataInfo = self.devInfo.getMemInfoType('UserID')
        if userDataInfo.getExists():
            userIDStartAddr =  userDataInfo.getStartAddr()
            userIDEndAddr =  userDataInfo.getEndAddr()
            userIDtransfer = self.createTransfer(userIDStartAddr,userIDEndAddr,'UserID')
            len = self.getLength(userIDtransfer)
            # Create a blank buffer for UserID
            userIDtransfer.data = bytearray(b'\xFF' * len)
            self.programUserIDs(userIDtransfer)
        self.exitTMOD()
    def programFlashICSP(self, address, len, data):
        self.enterTMOD()
        # Curtail buffer
        self.icd4commands.runScriptWithDownload("WriteProgmem",data, [address, len])
    def programFlash(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        scriptName = "WriteProgmem"
        isPEAvailable = self.usePE and (pe_len != 0)
        if isPEAvailable:
            scriptName = "WriteProgmemPE"
            self.enterTMOD_PE()
        if (not (isPEAvailable and self.isPEUsable)):
            self.enterTMOD()
            scriptName = "WriteProgmem"
            self.isPEUsable = True
        self.icd4commands.runScriptWithDownload(scriptName, transfer.data,[start, len])
    def readPgm(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        pgmData = self.devInfo.getMemInfoType('Pgm')
        rowSize = pgmData.getRowSize()
        res = bytearray()
        if (len < rowSize):
            res = self.readWord(transfer)
        else:
            isPEAvailable = self.usePE and (self.pe_len != 0) and ( (transfer.mask & self.CONFIG_IN_PROGRAM) == 0 )
            if(isPEAvailable):
                self.enterTMOD_PE()
            if (isPEAvailable and self.isPEUsable):
                self.readPgmPE(start,transfer.data,len)
            else:
                self.enterTMOD()
                res = self.readPgmICSP(start,transfer.data,len)
                self.isPEUsable = True
        return res
    def writeProgramExec(self):
        # * - writeProgramExec method writes the PE after padding it with blank values
        # * such that it is row aligned.
        # * - During the padding, for devices like dsPIC33EP, if the user ID space happens
        # * to be inside the padded area of test memory, we make sure the User ID is 
        # * read before writing PE and then restored. 
        # TODO: Save/Restore user ID if it is located in the row aligned PE length, before/after programming PE
        self.enterTMOD()
        res = False
        # aligning PE to row size- already done by PTGformatter
        try:
            self.eraseExecmem()
            self.icd4commands.runScriptWithDownload("WriteProgmem",self.pe.getProgramExecPath(),[self.pe.getProgramExecAddress(),self.padBufToRowSize(self.pe.getProgramExecLength())])
            # Verify Program Executive
            self.icd4commands.runScriptWithUpload("ReadProgmem",self.pe.getProgramExecLength(),[self.pe.getProgramExecAddress(),self.pe.getProgramExecLength()])
            return True
        except:
            # Writing PE failed
            return False
    def padBufToRowSize(self,len):
        testData = self.devInfo.getMemInfoType('Test')
        rowSizeInBytes = testData.getRowSize()
        nonAligned = self.pe_len % rowSizeInBytes
        paddedBufferLength = pe_len
        if (nonAligned != 0):
            numFF = rowSizeInBytes - nonAligned
            paddedBufferLength = pe_len + numFF
        return paddedBufferLength
    def eraseExecmem(self):
        self.enterTMOD()
        self.icd4commands.runScriptBasic("EraseTestmemRange", self.ERASE_TIMEOUT, [pe_address, pe_len])
    def readPgmICSP(self,start,data,len):
        pgmData = self.devInfo.getMemInfoType('Pgm')
        rowSize = pgmData.getRowSize()
        bytesPerWord = pgmData.getWidthProgram()
        addrInc = pgmData.getAddrInc()
        unalignedLen = len % rowSize
        alignedLen = len
        if unalignedLen != 0:
            alignedLen = len + (rowSize - unalignedLen)
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", alignedLen,[start,alignedLen])
        return res
    def readPgmPE(self,start,data,len):
        pgmData = self.devInfo.getMemInfoType('Pgm')
        bytesPerWord = pgmData.getWidthProgram()
        addrInc = pgmData.getAddrInc()
        maxReadSizeInBytes = 0x8000 * bytesPerWord # artificially cap it. PE limitation
        chunks = len // maxReadSizeInBytes
        rowSize = pgmData.getRowSize()
        leftOvers = len - chunks * maxReadSizeInBytes
        i = 0
        res = []
        for i in range(chunks):
            res = res + self.icd4commands.runScriptWithUpload("ReadProgmemPE",maxReadSizeInBytes,[start,maxReadSizeInBytes])
            start = start + (maxReadSizeInBytes // bytesPerWord) * addrInc
        if leftOvers != 0:
            if leftOvers >= rowSize:
                res = res + self.icd4commands.runScriptWithUpload("ReadProgmemPE", leftOvers,[start,leftOvers])
            elif ( leftOvers < rowSize):
                #TODO: The below method of using readWordICSP to read the leftovers will not work, because 
                #ReadProgmemPE will be packed while readWord will be unpacked. Usually Jeff takes care
                #of aligning before asking to read anything. But if we ever land in this conditional 
                #statement, let's throw an exception for now. If test team catches it, we ought to 
                #spend the time in doing something about - unpacking the buf from the above condition,
                #appending the data read through readWordICSP and then packing the whole data buf...
                raise Exception("!!!!!!!!!!!!!!!!!UnexpectedDataLength!!!!!!!!!!!!!!!!!!!!\n")
    def programConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        runScriptWithDownload("WriteConfigmem", transfer.data, start, len)
    def setDevInfo(self,devInfo):
        # HARDCODING BEGINS
        # PIC pgm/test memory says it is 4 bytes. All of MPLAB handles
        # it like that. But this controller gets stuff packed! Which
        # means the width should be 3 not 4.
        self.devInfo = devInfo
        memInfo = self.devInfo.getMemInfoType('Pgm')
        memInfo.setWidthProgram(3)
        memInfo = self.devInfo.getMemInfoType('UserOTP')
        memInfo.setWidthProgram(3)
        memInfo = self.devInfo.getMemInfoType('Test')
        memInfo.setWidthProgram(3)
    def verify(self,transfer):
        # For 16 bit devices we use CRC for the program mem. Otherwise
        # use the generic verify from super class Programmer.
        # Even for program mem, we first check if the PE is in a usable state through 
        # isPEUsable flag before attempting the useSmartVerify. When either PE program/verify
        # fails or TestPEConnect fails in the enterTMOD_PE method, isPEUsable flag is cleared.
        # When the useSmartVerify cannot be used for pgm mem, we save this.useSmartVerify
        # flag and clear it so that we can access super's super's verify that is done 
        # through ICSP mode. After the operation completes this.useSmartVerify is 
        # restored to what it was before.
        res = False
        isPEAvailable = self.usePE and (pe_len != 0)
        isPgmMem = (transfer.type == 'Pgm') and ((transfer.mask & self.CONFIG_IN_PROGRAM) == 0)
        canApplySmartVerify = (self.useSmartVerify and isPgmMem) and isPEAvailable
        if canApplySmartVerify:
            # Pgm can be done 'smarter' than the super.verify 
            # style (which reads back). Let's use CRC. Also, do it in chunks
            # so if a failure happens we can go and read back and verify
            # that chunk (so we can tell the use the exact location of the
            # failure
            self.enterTMOD_PE()
        if canApplySmartVerify and self.isPEUsable:
            self.verifyFlashInChunks(transfer)
            res = True
        else:
            SmartVerifyFlag = self.useSmartVerify 
            if SmartVerifyFlag:
                self.useSmartVerify = False
            res = super().verify(transfer)
            if SmartVerifyFlag:
                self.useSmartVerify = True
            self.isPEUsable = True # Restoring the PE usable state for further operations
        return res
    def verifyFlashInChunks(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD_PE()
        self.icd4commands.runScriptBasic("CalcCRC_PE", -1, [start, len])
        crc = self.icd4commands.getLastResult()
        if transfer.crc != crc:
            raise Exception("!!!!!!!!!!!!!!!!!Program memory Verify Failed!!!!!!!!!!!!!!!!!!!!\n")
        else:
            print("-----------------Program memory Verify Successful----------------\n")
    def programEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteDataEEmem", transfer.data, [start, len])
    def readEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadDataEEmem", len,[start, len])
        return res
    def programUserOTP(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        # Read OTP memory to check if this is blank
        self.icd4commands.runScriptBasic("ReadProgmem", -1 , [start, len])
        OTP = self.icd4commands.icd4commands.getLastUpload()
        res = compareBlank(OTP)
        if not res:
            # Raising an exception, if not blank
            raise Exception("!!!!!!!!!!!!!!!!!OTP memory not blank!!!!!!!!!!!!!!!!!!!!\n")
        userOTPData = self.devInfo.getMemInfoType('UserOTP')
        start = userOTPData.getStartAddr()
        len = self.getLength(transfer)
        self.programFlashICSP(start, len, transfer.data)
    def readUserOTP(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[ start, len])
        return res
    def readUserIDs(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len,[start,len])
        return res
    def programUserIDs(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteConfigmem", transfer.data, [start, len])
    def programAndVerifyWormMemory(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data, [start, len])
        # do not leave TMOD!
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len, [start, len])
        return res
    def readConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if (transfer.mask & self.CONFIG_IN_PROGRAM) != 0:
            raise Exception("!!!!!Mask CONFIG_IN_PROGRAM is set, but no worm for this part!!!!!!!!\n")
        self.enterTMOD()
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem", len,[start,len])
        return res
    def getTransferRank(self,transfer):
        if transfer.type == "Cfg" or (transfer.type == "Pgm" and transfer.mask != 0):
            return transfer.seq + 1000
        else:
            return transfer.seq
    def optimizeTransferOrder(self, transfers):
        if len(transfers) > 1:
            i = 0
            for t in transfers:
                t.seq = i
                i += 1
            transfers.sort(key=self.getTransferRank)
        return transfers
    def endOfOperations(self):
        # Fix for ICD4-454
        # Remove all Exiting of TMOD so that Exiting TMOD is under control of the controller not MPLAB Core.
        # wrotePE = false;
        pass
    def cleanBeforeMclrChange(self):
        self.exitTMOD()
    def readWord(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.enterTMOD()
        pgmData = self.devInfo.getMemInfoType('Pgm')
        bytesPerWord = pgmData.getWidthProgram()
        addrInc = pgmData.getAddrInc()
        numWords = len // bytesPerWord
        res = bytearray()
        for i in range(numWords):
            res = res + self.icd4commands.runScriptWithUpload("ReadProgmemWords", bytesPerWord, [start])
            start = start + addrInc
        return res
    def forceUseLowVoltage(self):
        return True
    def endProgrammingCycle(self):
        #dummy Function
        pass

