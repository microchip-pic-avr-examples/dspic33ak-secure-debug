from ProgrammerToGo.VoltagesInfo import VoltagesInfo
from ProgrammerToGo.dataInfos import Tinfo
from icd4commands.CommandResult import CommandResult
from deviceInformation.ProgramExec import ProgramExec
from deviceInformation.PtgDataPlayer import PtgDataPlayer
from ProgrammerToGo.ToolInfo import ToolCapabilities, ToolInfo 

class Programmer():
    # Initialize member variables
    def __init__(self):
        self.devInfo = []
        self.powerInfo = []
        self.voltagesInfo = []
        self.pe = []
        self.requiresSpecialWormHandlingForCodeProtect = False
        self.toolInfo = []
        self.codeGuardOption = []
        self.currentOperationMask = 0
        # Constants used in programmer class
        self.INT_POWER_NO_VOLTAGE_DETECTED_AND_TARGET_HAS_ITS_OWN_POWER = 0x305
        self.PowerErrorVddTooLow             = 0x300
        self.PowerErrorVddTooHigh            = 0x301
        self.PowerErrorVppTooLow             = 0x302
        self.PowerErrorVppTooHigh            = 0x303
        self.PowerErrorPowerSourceConflict   = 0x304
        self.PowerErrorNoPowerSource         = 0x305
        self.PowerErrorNo9VNotDetected       = 0x306
        self.PowerErrorTargetDischargingSlowly = 0x307
        self.chunkSize = 0x1000
        self.ERASE_FLAG_USING_LVP_TESTMODE = 0x1
        self.ERASE_FLAG_USING_HVP_TESTMODE = 0x2
        self.ERASE_TIMEOUT = 30000
        self.hasRowSize = False
        self.wrotePE = False
        self.CONFIG_IN_PROGRAM = 0x1
        self.codeGuardOption = 0
        self.icd4commands = None
        self.MODE_STATE_UNINIT = "not_initialized"
        self.MODE_STATE_INIT = "initialized"
        self.ENTERED_ICSP      = "entered_icsp"
        self.ENTERED_PE        = "entered_pe"
        self.g_mode_state = self.MODE_STATE_UNINIT
        self.UNUSED_PARAMETER = -1
        self.pe_address = 0
        self.pe_len = 0
        self.pe_path = ""
        self.OVERWRITE_OSCCAL = 1
    def init(self):
        return None
    def setCodeGuardOption(self,code):
        self.codeGuardOption = code
    def getCodeGuardOption(self):
        return self.codeGuardOption
    def getCurrentOperationMask(self):
        return self.currentOperationMask
    def setCurrentOperationMask(self,Mask):
        self.currentOperationMask = Mask
    def getrequiresSpecialWormHandlingForCodeProtect(self):
        return self.requiresSpecialWormHandlingForCodeProtect
    def getPowerErrorVppTooLow(self):
        return self.PowerErrorVppTooLow
    def getPowerInfo(self):
        return self.powerInfo
    def setCommands(self,commands):
        self.icd4commands = commands
    def setProgramExec(self,pe):
        self.pe = pe
    # closeRelay(self,closeIt)
    # In the isolateTarget case  a True closes the relay (connect).
    # A False (open the relay) isolates.
    # So the array would be {0xEF,  0x00} for close
    # {0xEF, 0x01}  for open
    def closeRelay(self, closeIt):
        close = b'\xef\x00'
        open = b'\xef\x01'
        if closeIt:
            self.icd4commands.runScript(close)
        else:
            self.icd4commands.runScript(open)
    def setPowerInfo(self, powerInfo):
        self.powerInfo = powerInfo
        if self.powerInfo.isShutDownSystem():
            self.shutDownPowerSystem()
        else:
            Vdd = powerInfo.getVoltage()
            if self.forceUseLowVoltage():
                powerInfo.setUseLowVoltageProgramming(True)
            #self.selectPowerSource(powerInfo.isIsToolPower())
            #self.shutDownPowerSystem()
            if not powerInfo.isIsToolPower():
                # we are not supplying power, as soon as we shutDown the system
                # the target might run. Close the relay that keeps the
                # device from running 
                #self.closeRelay(True)
                pass
            Vpp_op = Vdd
            Vpp = self.devInfo.Vpp
            VppOperation = Vpp
            if powerInfo.isUseLowVoltageProgramming():
                VppOperation = Vdd
            initPowerScript = bytearray(b'\x40')
            initPowerScript.append(Vdd & 0xff)
            initPowerScript.append(Vdd >> 8 & 0xff)
            initPowerScript.append(0x00)
            initPowerScript.append(0x00)
            initPowerScript.append(VppOperation & 0xff)
            initPowerScript.append(VppOperation >> 8 & 0xff)
            initPowerScript.append(0x00)
            initPowerScript.append(0x00)
            initPowerScript.append(Vpp_op & 0xff)
            initPowerScript.append(Vpp_op >> 8 & 0xff)
            initPowerScript.append(0x00)
            initPowerScript.append(0x00)
            initPowerScript.append(0x42)
            initPowerScript.append(0x43)
            try:
                self.icd4commands.runScript(initPowerScript)
            except:
                lastResult = self.icd4commands.getLastResult()
                self.getExceptionFromStatus(lastResult.getStatus())
        self.GetVoltageInfo()
    def GetVoltageInfo(self):
        powerGetStatus = bytearray(b'\x47')
        self.icd4commands.runScript(powerGetStatus)
        cr = self.icd4commands.getLastResult()
        data  = cr.getData()
        self.voltagesInfo = VoltagesInfo()
        self.voltagesInfo.setInternalVdd(int.from_bytes(data[0:4],'little') & 0xffff)
        self.voltagesInfo.setTargetVdd((int.from_bytes(data[4:8],'little') >> 16) & 0xffff)
    def setDevInfo(self,devInfo):
        self.devInfo = devInfo

    def getToolCapabilities(self):
        ToolCapability = bytearray(b'\x1E\xA6')
        self.icd4commands.runScript(ToolCapability)
        cap = self.icd4commands.runScriptWithUpload(ToolCapability, 4, [])
        #cap = self.icd4commands.getLastUpload()
        capabilities = int.from_bytes(cap[0:4], 'little')
        return ToolCapabilities(capabilities)

    def setFPGASpeed(self, speed):
        # SET_FPGA_SPEED script primitive
        setFPGA = bytearray(b'\x1E\xA0')
        setFPGA.append(speed & 0xFF)
        setFPGA.append(speed >> 8 & 0xFF)
        setFPGA.append(speed >> 16 & 0xFF)
        setFPGA.append(speed >> 24 & 0xFF)
        self.icd4commands.runScript(setFPGA)
        
    def setToolInfo(self,toolInfo):
        self.toolInfo = toolInfo
        self.applySelICSP()
        self.applySelSpeed(True)
        self.applySelSWDSpeed()
        self.applySelJTAGSpeed()
        self.applySelPullUpDown()
    # applySelICSP(self):
    # applySelICSP routine is to be used to setup between one among the modes: 
    # 2-wire / 4-wire ( yet to be added: SSM / data capture)
    def applySelICSP(self):
        ICSPMode = self.toolInfo.getICSPSel()
        ICSPModeInInt = 0
        if ICSPMode == 0:
            ICSPModeInInt = 0x0
        else:
            ICSPModeInInt = 0x1
        script = bytearray(b'\x27')
        script.append(ICSPModeInInt)
        self.icd4commands.runScript(script)
    # applySelPullUpDown(self):
    # The applySelPullUpDown method sets the 4 configurations viz., PGC pull-up, 
    # PGC pull-down, PGD pull-up and PGD pull-down. All 4 configurations must be 
    # set to make sure that the other two combinations not selected by the user,
    # are disabled. 
    # pullChannel: 0 => PGC, 1 => PGD
    # pullDirCmd: 0xCD => Pull up, 0xCE => Pull down
    # pullState: 0 => Disable, 1 => Enable
    def applySelPullUpDown(self):
        pullState = 0x0
        pullDirCmd = 0x0
        pullInfo = self.toolInfo.getPullInfoPGC()
        PullDir = pullInfo[0]
        resistance = pullInfo[1]
        # PullDir None =  0, PullUp = 1, PullDown = 2
        # Setup pullup and pulldown for Channel
        for pullChannel in range(2):
            # Iterate through pull direction for digipot
            for dir in range(2):
                if dir == 0:
                    if PullDir != 1:
                        pullDirCmd = 0xcd
                        pullState = 0x00
                    else:
                        pullDirCmd = 0xcd
                        pullState = 0x01
                elif dir == 1:
                    if PullDir != 2:
                        pullDirCmd = 0xce
                        pullState = 0x00
                    else:
                        pullDirCmd = 0xce
                        pullState = 0x01
            setPullUpDown = bytearray(0)
            setPullUpDown.append(pullDirCmd)
            setPullUpDown.append(pullChannel)
            setPullUpDown.append(resistance & 0xff)
            setPullUpDown.append(resistance >> 8 & 0xff)
            setPullUpDown.append(0x00)
            setPullUpDown.append(0x00)
            setPullUpDown.append(pullState)
            self.icd4commands.runScript(setPullUpDown)
            cr = self.icd4commands.getLastResult()
            if (cr.getStatus() != 0):
                raise Exception("setPullDownFailed")
            pullInfo= self.toolInfo.getPullInfoPGD()
            PullDir = pullInfo[0]
            resistance = pullInfo[1]
    # applySelJTAGSpeed(self):
    # applySelJTAGSpeed applies the user selected speed to JTAG module in FPGA.
    # The firmware takes care of translating the user selected option.
    def applySelJTAGSpeed(self):
        userSelSpeed = self.toolInfo.getSpeedLevel()
        setJTAGSpeed = bytearray(b'\xD4')
        setJTAGSpeed.append(userSelSpeed & 0xFF)
        setJTAGSpeed.append(userSelSpeed >> 8 & 0xFF)
        setJTAGSpeed.append(0x00)
        setJTAGSpeed.append(0x00)
        self.icd4commands.runScript(setJTAGSpeed)
    # applySelSpeed(self,isICSPSpeed):
    # This is how speed control works:
    # 1) There is a single variable in FW that holds the value (in nsecs)
    # that a high or low signal should take
    # 2) There are two modes that use this variable: ICSP and PE
    # 3) The PC code has no idea what the value for this variable should be.
    # 4) The script SetSpeedFromDevice will load the variable with the value
    # for fast speed for ICSP
    # 5) The script SetSpeeedFromDevicePE will load variable with the value
    # for fast speed for PE
    # Based on this we have the following algorithm when we want to set the
    # speed for an operation:
    # Use SetSpeedFromDevice for ICSP (isICSPSpeed is true)
    # Use SetSpeedFromDevicePE for PE (isICSPSpeed is false)
    # This will load the variable with the value
    # Issue a getSpeed() call which will return the value of the variable
    # Multiply this value by a factor to convert it to medium or slow
    # Write (call setSpeed()) the value back to the variable.
    # This is far from optimal. But it is what we have now since the data
    # is known by the script creating process only. 
    def applySelSpeed(self,isICSPSpeed):
        if (isICSPSpeed):
            speedScriptName = "SetSpeedFromDevice"
        else:
            speedScriptName = "SetSpeedFromDevicePE"
        if(self.icd4commands.hasScript(speedScriptName)):
            self.icd4commands.runScript(speedScriptName)
            tool_capability = self.getToolCapabilities()
            fpga_enabled_programming = tool_capability.has_fpga() and (self.toolInfo.getSpeedLevel() >= 100000)
            if fpga_enabled_programming:
                if isICSPSpeed:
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
        else:
            print(speedScriptName + " script not found")
    def hasScript(self,script):
        try: exec("script_bytes = %s" % script)
        except : return False
        else: return True
    def setSpeed(self,speed):
        # SET_SPEED script primitive
        setSpeed = bytearray(b'\xEC')
        setSpeed.append(speed & 0xFF)
        setSpeed.append(speed >> 8 & 0xFF)
        setSpeed.append(0x00)
        setSpeed.append(0x00)
        self.icd4commands.runScript(setSpeed)
    def getSpeed(self):
        script = b'\xED'
        self.icd4commands.runScript(script)
        cr = self.icd4commands.getLastResult()
        data = cr.getData()
        speed = int.from_bytes(data[0:4],'little')
        return speed
    def shutDownPowerSystem(self):
        script = b'\x44'
        try:
            self.icd4commands.runScript(script)
        except:
            lastResult = self.icd4commands.getLastResult()
            self.getExceptionFromStatus(lastResult.getStatus())
    def getExceptionFromStatus(self,result):
        if result == self.PowerErrorVddTooLow:
            raise Exception("PowerErrorVddTooLow")
        elif result == self.PowerErrorVddTooHigh:
            raise Exception("PowerErrorVddTooHigh")
        elif result == self.PowerErrorVppTooLow:
            raise Exception("PowerErrorVppTooLow")
        elif result == self.PowerErrorVppTooHigh:
            raise Exception("PowerErrorVddTooHigh")
        elif result == self.PowerErrorPowerSourceConflict:
            raise Exception("PowerErrorPowerSourceConflict")
        elif result == self.PowerErrorNoPowerSource:
            raise Exception("PowerErrorNoPowerSource")
        elif result == self.PowerErrorNo9VNotDetected:
            raise Exception("PowerErrorNo9VNotDetected")
        elif result == self.PowerErrorTargetDischargingSlowly:
            raise Exception("PowerErrorTargetDischargingSlowly")
    def selectPowerSource(self,fromTool):
        powerTargetFromTool = bytearray(b'\x46')
        if fromTool:
            powerTargetFromTool.append(1 & 0xFF)
            powerTargetFromTool.append(0x00)
            powerTargetFromTool.append(0x00)
            powerTargetFromTool.append(0x00)
        else:
            powerTargetFromTool.append(0 & 0xFF)
            powerTargetFromTool.append(0x00)
            powerTargetFromTool.append(0x00)
            powerTargetFromTool.append(0x00)
        self.icd4commands.runScript(powerTargetFromTool)
    # applyMaintainActivePower(self):
    # It was decided that applyMaintainActivePower is not necessary because, 
    # just by the fact that Power will not be switched off by the tool until we call
    # shutDownPowerSystem, it indirectly implies that tool will maintain the power.
    # I'm leaving this code in, just in case, there is some corner case we discover in
    # the future requiring for this explicit command to be sent by the PC.
    def applyMaintainActivePower(self):
        isMaintainActivePower = self.powerInfo.getMaintainActivePower()
        if not isMaintainActivePower:
            if not self.powerInfo.isIsToolPower():
                raise Exception("Cannot set maintainActivePower option when tool is not supplying power")
            setSelMaintainActivePower = b'\x00\x01'
            self.icd4commands.runScript(setSelMaintainActivePower)
        else:
            setSelMaintainActivePower = b'\x00\x00'
            self.icd4commands.runScript(setSelMaintainActivePower)
    def enterTMOD(self):
        if not self.g_mode_state == self.ENTERED_ICSP:
            self.icd4commands.runScript("EnterTMOD_LV")
            self.icd4commands.runScript("InitJTAG")
            self.g_mode_state = self.ENTERED_ICSP
    # holdInReset(self):
    # We only get called to hold in reset when the appropriate circumstances
    # are in place. In other words, this method does not try to handle asserting
    # mclr in all conditions. It only asserts mclr when the RI4 has decided
    # it can do so. Call SET_VPP_OFF script.
    def holdInReset(self):
        hold = b'\xb1'
        self.icd4commands.runScript(hold)
    # releaseFromReset(self):
    # We only get called to release from reset when the appropriate circumstances
    # are in place. In other words, this method does not try to handle releasing
    # mclr in all conditions. It only de-asserts mclr when the RI4 has decided
    # it can do so. Call SET_VPP_VOLTAGE_OPERATIONAL, SET_VPP_ON scripts.
    def releaseFromReset(self):
        rel = b'\x42\xb0'
        self.icd4commands.runScript(rel)
    def getTargetID(self):
        self.enterTMOD()
        self.icd4commands.runScript("GetDeviceID")
        devID = self.icd4commands.getLastResult().getData()
        if devID == None or len(devID) != 4:
            raise Exception("Incorrect Device ID")
        else:
            print("Device ID not zero\n")
    def verify(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        print("Start Verify..............\n")
        if transfer.type == "Pgm"  or transfer.type == "Calibration" or transfer.type == "DataFlash" or transfer.type == "RWW":
            if transfer.type == "Pgm" and transfer.mask == self.CONFIG_IN_PROGRAM:
                self.verifyWormMemory(transfer)
            else:
                self.readPgm(transfer)
        elif transfer.type == "BootFlash":
            self.readBoot(transfer)
        elif transfer.type == "Cfg":
            self.readConfig(transfer)
        elif transfer.type == "EEData":
            self.readEEData(transfer)
        elif transfer.type == "FlashData":
            self.readEEData(transfer)
        elif transfer.type == "UserID":
            self.readUserIDs(transfer)
        elif transfer.type == "UserOTP":
            self.readUserOTP(transfer)
        elif transfer.type == "FBoot":
            self.readFBoot(transfer)
        else:
            raise Exception("Incorrect Type")
    # Traditional some script writers liked to start creating scripts for low
    # voltage. Override this for families that do not have EnterTMOD_HV yet.
    #HARDCODING BEGINS
    def forceUseLowVoltage(self):
        return False
    #HARDCODING ENDS
    def getLength(self,transfer):
        mInfo = self.devInfo.getMemInfoType(transfer.type)
        if mInfo is not None:
            addrInc = mInfo.getAddrInc()
            width = mInfo.getWidthProgram()
            addr = (transfer.end - transfer.start + 1)
            if (addr % addrInc) != 0:
                raise Exception("Wrong address size alignment")
            else:
                return (addr//addrInc)*width
    def optimizeTransferOrder(self, transfers):
        return transfers
    def cleanBeforeMclrChange(self):
        return None
    def endProgrammingCycle(self):
        self.icd4commands.runScript("ExitTMOD")
    def startProgrammingCycle(self):
        print("Start Programming cycle\n")
    def verifyWormMemory(self,transfer):
        pass
    def programAndVerifyWormMemory(self,transfer):
        pass
    def createTransfer(self,start,end,type):
        transfer = Tinfo()
        transfer.start = start
        transfer.end = end
        transfer.type = type
        return transfer
    def applySelSWDSpeed(self):
        pass



