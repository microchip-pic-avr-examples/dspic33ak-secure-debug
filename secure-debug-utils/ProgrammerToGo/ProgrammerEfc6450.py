from ProgrammerToGo.programmer import Programmer
from ProgrammerToGo.OperationInfo import ArmM7TransferInfo
class ProgrammerEfc6450(Programmer):
    def __init__(self):
        super().__init__()
        self.CLEAR_GPNVM_SCRIPT_NAME  = "ClearGPNVMbit"
        self.SET_GPNVM_SCRIPT_NAME    = "SetGPNVMbit"
        self.GET_GPNVM_SCRIPT_NAME    = "GetGPNVMbit"
        self.CLEAR_LOCK_SCRIPT_NAME   = "ClearLockbit"
        self.SET_LOCK_SCRIPT_NAME     = "SetLockbit"
        self.GET_LOCK_SCRIPT_NAME     = "GetLockbit"
        # KLUDGE: remove this var and compile to find all the places where
        # the kludge applies. Or grep for KLUDGE
        self.GPN_ADDRESS = 0xD0000000
        self.PEUsed = False
        self.ErasedThroughPE = False
        self.GPNVM = 0
        self.LOCK = 1
    def getTargetID(self):
        self.init()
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
    def init(self):
        self.icd4commands.runScript("InitSWD")
        self.g_mode_state = self.MODE_STATE_INIT
    def startProgrammingCycle(self, erase):
        if self.g_mode_state != self.MODE_STATE_INIT:
            self.init()
        if (erase):
            self.erase()
    def endProgrammingCycle(self):
       if (self.PEUsed):
            self.icd4commands.runScript("SysReset")
    def programBoot(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        self.icd4commands.runScriptWithDownload("WriteBootMem", transfer.data, [start, len])
    def programFlash(self, transfer):
        start = transfer.start
        length = self.getLength(transfer)
        if (transfer.type == 'DataFlash'):
            #TODO: DataFlash requires PE
            print("Unused \n")
        elif (transfer.type == 'BootFlash'):
            self.programBoot(transfer)
        else:
            self.icd4commands.runScriptWithDownload("WriteProgmem", transfer.data, [start, length])
    def programConfig(self,transfer):
        if (isinstance(transfer,ArmM7TransferInfo)):
            self.programConfigArmM7(transfer)
        else:
            self.programConfigGPFuses(transfer)
    def programConfigGPFuses(self,transfer):
        start = transfer.start
        length = self.getLength(transfer)
        self.icd4commands.runScriptBasic("EraseConfigmem", -1, [start, length])
        self.icd4commands.runScriptWithDownload("WriteConfigmem", transfer.data, [start, length])
    def programConfigArmM7(self, transfer):
        configType = transfer.getConfigBitType()
        if (configType == self.GPNVM):
            self.programConfigBytes(transfer, self.CLEAR_GPNVM_SCRIPT_NAME, self.SET_GPNVM_SCRIPT_NAME)
        elif (configType == self.LOCK):
            self.programConfigBytes(transfer, self.CLEAR_LOCK_SCRIPT_NAME, self.SET_LOCK_SCRIPT_NAME)
    def programRWW(self, transfer):
        start = transfer.start
        length = self.getLength(transfer)
        self.icd4commands.runScriptBasic("EraseRWWEEERow", -1, [start, length]) # Always erase since User may want to only program this area (without full chip erase)
        self.icd4commands.runScriptWithDownload("WriteRWWEEManual", transfer.data, [start, length])        
    def programRAM(self, transfer):
        start = transfer.start
        length = self.getLength(transfer)
        self.icd4commands.runScriptWithDownload("WriteEmu", transfer.data, [start, length])
    def readPgm(self,transfer):
        start = transfer.start
        length = self.getLength(transfer)
        res = bytearray()
        if (transfer.type == 'DataFlash'):
            # TODO: PE required
            print("DataFlash Not Supported")
        else:
            res = self.icd4commands.runScriptWithUpload("ReadProgmem",length,[start,length])
        return res
    def readBoot(self,transfer):
        return self.readPgm(transfer)
    def readConfig(self,transfer):
        if (isinstance(transfer,ArmM7TransferInfo)):
            return self.readConfigArmM7(transfer)
        else:
            return self.readConfigGPFuses(transfer)
    def readConfigGPFuses(self,transfer):
        start = transfer.start
        length = self.getLength(transfer)
        res = self.icd4commands.runScriptWithUpload("ReadConfigmem",length,[start,length])
        return res
    def readConfigArmM7(self,transfer):
        configType = transfer.getConfigBitType()
        if (configType == self.GPNVM):
            return self.readConfigBytes(transfer, 0, self.GET_GPNVM_SCRIPT_NAME)
        elif (configType == self.LOCK):
            return self.readConfigBytes(transfer, 4, self.GET_LOCK_SCRIPT_NAME)
    def programConfigBytes(self,transfer,clearScriptName,setScriptName):
        # Config bits are only programmed if they exist. This method can handle any
        # length of config bits that is a multiple of 32 bits. Note that config
        # bits are addressed via commands like clear or set N, where N is the index
        # of the config into memory. We receive config bits by type. So, this
        # method needs to know where the index begins. The calling methods
        # know what sub-area of config memory (GPNVM or LOCK) are to be programmed.
        # So they can pass the starting index.
        scriptNeedsIndex = 0
        for j in range(len(transfer.data)):
            rollingMask = 1
            # only touch config bits that are defined as being part of
            # the mask
            for x in range(0, 31):
                if (transfer.mask[j] & rollingMask != 0):
                    scriptName = clearScriptName
                    if transfer.data[j] & rollingMask != 0:
                        scriptName = setScriptName
                    self.icd4commands.runScriptBasic(scriptName,-1,[scriptNeedsIndex,-1])
                rollingMask = rollingMask << 1
                scriptNeedsIndex = scriptNeedsIndex + 1
            scriptNeedsIndex = scriptNeedsIndex + 32
    def erase(self):
        self.icd4commands.runScript("EraseChip")
    def readConfigBytes(self,transfer,index,scriptName):
        # The GetXXXXbits return all the bits for a given area. Like all the
        # GPNVM bits or the Lockbits.
        self.icd4commands.runScript(scriptName)
        config = self.icd4commands.getLastResult()
        config = config.getData()
        cfg_data_info = self.devInfo.getMemInfoType('Cfg')
        start = cfg_data_info.getStartAddr() + index
        offset = transfer.start - start
        length = self.getLength(transfer)
        config = config[offset:length]
        transfer.data = []
        scriptNeedsIndex = 0
        for j in range(len(transfer.mask)):
            data = int.from_bytes(config[ (scriptNeedsIndex // 4) : (scriptNeedsIndex // 4) + 4],'little')
            transfer.data.append(data)
            scriptNeedsIndex = scriptNeedsIndex + 4
        return transfer.data
    def endOfOperations(self):
       #TODO : PE Unused
       #if (PEUsed):
       #    runScript("SysReset")
       pass
    def cleanBeforeMclrChange(self):
        if not self.PEUsed:
            self.icd4commands.runScript("UnInitSWD")
        self.setStateNotInitialized()
    def shutDownPowerSystem(self):
        self.setStateNotInitialized()
        super().shutDownPowerSystem()
    def setStateNotInitialized(self):
        self.g_mode_state = self.MODE_STATE_UNINIT
    def applySelSWDSpeed(self):
        # SWD Speed control
        # 1) There is a single variable in FW that holds the speed value (in ticks)
        # 2) The PC code has no idea what the speed value should be.
        # 3) The script SetSpeedFromDevice will load the variable with the value
        # for fast SWD speed.
        # Based on this we have the following algorithm when we want to set the
        # speed for an operation:
        # Issue a getSpeed() call which will return the value of the variable
        # TODO : The approach used here for speed  multiplier will be replaced in the future
        # Multiply this value by a factor to convert it to medium or slow
        # Write (call setSpeed()) to write the value back to the variable.
        # Speed setting set here corresponds to the following
        # Ticks    Avg-Frequency(MHZ)
        #   2          3
        #   8          2.8
        #   16         2.6
        #  Additional info found in Jira : https://jira.microchip.com/browse/ICD4-425
        self.icd4commands.runScript("SetSpeedFromDevice")
        tool_capability = self.getToolCapabilities()
        fpga_enabled_programming = tool_capability.has_fpga() and (self.toolInfo.getSpeedLevel() >= 100000)
        if fpga_enabled_programming:
            self.setFPGASpeed(self.toolInfo.getSpeedLevel())
            return
        if self.toolInfo.getSpeedLevel() >= 100000:
            self.toolInfo.setSpeedLevel(1)
        deviceDefaultSpeed = self.getSpeed()
        userSelSpeed = self.toolInfo.getSpeedLevel()
        #Unwrapped getSpeedFactor
        if userSelSpeed == 0:
            self.setSpeed(deviceDefaultSpeed * 8)
        elif userSelSpeed == 1:
            self.setSpeed(deviceDefaultSpeed * 4)
        elif userSelSpeed == 2:
            self.setSpeed(deviceDefaultSpeed * 1)
    def setSpeed(self,speed):
        # SWD_SET_SPEED script primitive
        setSpeed = bytearray(b'\x3B')
        setSpeed.append(speed & 0xFF)
        setSpeed.append(speed >> 8 & 0xFF)
        setSpeed.append(0x00)
        setSpeed.append(0x00)
        self.icd4commands.runScript(setSpeed)
    def applySelSpeed(self,isICSPSpeed):
        pass
    def releaseFromReset(self):
        # Releasing from reset for a SAM device requires a reset pulse first asserted 
        # and then de-asserted after a 1ms delay.
        # The value 1 ms is selected based on the default value used by SAM python scripts right now.
        # The delay value depends on the capacitor discharge time for the cap connector to the reset pin.
        # TODO: This could be made a dynamic parameter later on.
        rel = b'\xb1\x94\x01\x00\x42\xb0'
        self.icd4commands.runScript(rel)