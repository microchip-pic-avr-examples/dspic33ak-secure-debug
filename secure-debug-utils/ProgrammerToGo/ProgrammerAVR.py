from ProgrammerToGo.programmer import Programmer
from ProgrammerToGo.OperationInfo import AVRConfigTransferInfo
class ProgrammerAVR(Programmer):
    # Initialize member variables
    def __init__(self):
        super().__init__()
        # Default Constants used in programming
        self.UPDI_DEFAULT_SPEED_IN_KHZ              = 500
        self.PDI_DEFAULT_SPEED_IN_KHZ               = 4000
        self.JTAG_DEFAULT_SPEED_IN_KHZ              = 200
        self.UPDI_HIGH_VOLTAGE_IMPL_SHARED_PIN      = 0
        self.UPDI_HIGH_VOLTAGE_IMPL_RESET           = 2
        self.AVR8_FAILURE_OCD_LOCKED                = 0x44
        self.AVR8_FAILURE_PLEASE_TOGGLE_POWER       = 0x51
        self.UPDI_USER_POWER_TOGGLE_HV_POUNCER_TIMEOUT_IN_MS = 15000
        # TPI definitions (referenced from AtmelIceNative controller code)
        self.TPI_FLASH_OFFSET = 0x4000
        self.TPI_FUSE_OFFSET = 0x3F40
        self.TPI_LOCKBIT_OFFSET = 0x3F00
        # May be used for future
        #self.TPI_DEVICE_SIGNATURE_OFFSET = 0x3FC0
        #self.TPI_DEVICE_CALIBRATION_OFFSET = 0x3F80
        #self.TPI_USERSIG_OFFSET = 0x8E0400
        #self.TPI_EEPROM_OFFSET = 0x8C0000
    def communicationInterfaceIsUpdi(self):
        return (self.toolInfo.getCommunicationInterface() == "UPDI")
    def communicationInterfaceIsPDI(self):
        return (self.toolInfo.getCommunicationInterface() == "PDI")
    def communicationInterfaceIsTPI(self):
        return (self.toolInfo.getCommunicationInterface() == "TPI")
    def communicationInterfaceIsISP(self):
        return (self.toolInfo.getCommunicationInterface() == "ISP")
    def communicationInterfaceIsJTAG(self):
        return (self.toolInfo.getCommunicationInterface() == "JTAG")
    def communicationInterfaceIsdebugWire(self):
        return (self.toolInfo.getCommunicationInterface() == "DW")
    def updiPhysicalActivationIsUserPowerToggle(self):
        return (self.toolInfo.getPhysicalActivation() == "userpowertoggle")
    def isXmega(self):
        return self.devInfo.getDeviceName().startswith("ATxmega")
    def enterProgMode(self):
        if self.communicationInterfaceIsUpdi():
            if self.toolInfo.getPhysicalActivation() == "simplepulse":
                devContext = self.devInfo.getAvr8XDeviceContext()
                HvImpl = devContext.updiHvImplementation
                if HvImpl == self.UPDI_HIGH_VOLTAGE_IMPL_SHARED_PIN:
                    self.icd4commands.runScript("EnterProgModeHvSp")
                elif HvImpl == self.UPDI_HIGH_VOLTAGE_IMPL_RESET:
                    self.icd4commands.runScript("EnterProgModeHvSpRst")
                else:
                    self.icd4commands.runScript("EnterProgMode")
            elif self.toolInfo.getPhysicalActivation() == "userpowertoggle":
                #TODO more work involved, on how do we indicate this to the customer
                self.icd4commands.runScript("EnterProgModeHvUpt")
            else:
                self.icd4commands.runScript("EnterProgMode")
        else:
            self.icd4commands.runScript("EnterProgMode")
    def exitProgMode(self):
        self.icd4commands.runScript("ExitProgMode")
    def getTargetID(self):
        self.enterProgMode()
        Mask = self.devInfo.getdeviceIDMask()
        expectedDevID = self.devInfo.getdeviceID()
        devIDSuccess = True
        if Mask != 0:
            #Check if the script is present, else this will throw an exception
            if self.icd4commands.hasScript("GetDeviceID"):
                self.icd4commands.runScript("GetDeviceID")
                devID = self.icd4commands.getLastResult().getData()
                actualDevID = int.from_bytes(devID[0:3],'big')
                print("Device ID found: %s" % (hex(actualDevID & Mask)))
                if (actualDevID & Mask) != (expectedDevID & Mask):
                    devIDSuccess = False
                else:
                    devIDSuccess = True
        if devIDSuccess:
            print("Device ID successfully verified")
        else:
            raise Exception("!!!!!!!!!!!!!!!!!Device ID check failed!!!!!!!!!!!!!!!!!!!!\n")
    def startProgrammingCycle(self,erase):
        self.enterProgMode()
        if(erase):
            self.erase()
    def endProgrammingCycle(self):
        pass
    def programFlash(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        # Switch for all AVR interfaces
        if self.communicationInterfaceIsUpdi():
            devContext = self.devInfo.getAvr8XDeviceContext()
            start = (transfer.start << 1) + devContext.progmemOffset
            self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,[start,len])
        elif (self.isXmega()):
            if transfer.type == "DataFlash":
                self.programEEData(transfer)
                return
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = (transfer.start << 1) + devContext.appSectionOffset
            if start >= devContext.bootSectionOffset:
                self.icd4commands.runScriptWithDownload("WriteBootMem",transfer.data,[start,len])
            elif ((start + len) > devContext.bootSectionOffset):
                boot_addr = devContext.bootSectionOffset
                boot_len = (start + len) - devContext.bootSectionOffset
                prog_addr = start
                prog_len = len - boot_len
                self.icd4commands.runScriptWithDownloadOffset("WriteProgmem",transfer.data,[prog_addr,prog_len,0])
                # offset boot programming from prog length
                self.icd4commands.runScriptWithDownloadOffset("WriteBootMem",transfer.data,[boot_addr,boot_len,prog_len])
            else:
                self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,[start,len])
        elif self.communicationInterfaceIsTPI():
            start = self.TPI_FLASH_OFFSET
            self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,[start,len])
        elif self.communicationInterfaceIsISP():
            if transfer.type == "DataFlash":
                self.programEEData(transfer)
                return
            self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,[start,len])
        elif self.communicationInterfaceIsJTAG() or self.communicationInterfaceIsdebugWire():
            if transfer.type == "DataFlash":
                self.programEEData(transfer)
                return
            devContext = self.devInfo.getMegaAvrJtagDeviceContext()
            start = transfer.start << 1 + devContext.progBaseAddress
            self.icd4commands.runScriptWithDownload("WriteProgmem",transfer.data,[start,len])
        else:
             raise Exception("!!!!!!!!!Unknown Interface!!!!!!!!!\n")
    def programConfig(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if (isinstance(transfer,AVRConfigTransferInfo)):
            configType = transfer.getConfigBitType()
        else:
            raise Exception("!!!!!!!!!Invalid Configs!!!!!!!!!\n")
        if configType == 'FUSE':
            if self.communicationInterfaceIsUpdi():
                devContext = self.devInfo.getAvr8XDeviceContext()
                start = devContext.fusesStart
            elif self.isXmega():
                devContext = self.devInfo.getXmegaPdiDeviceContext()
                start = devContext.fuseRegistersOffset
            elif self.communicationInterfaceIsTPI():
                start = self.TPI_FUSE_OFFSET
            else:
                 print("This might be ISP,JTAG,dW")
            self.icd4commands.runScriptWithDownload("WriteConfigmemFuse",transfer.data,[start,len])
        elif configType == 'LOCK':
            if self.communicationInterfaceIsUpdi():
                devContext = self.devInfo.getAvr8XDeviceContext()
                start = devContext.lockbitsStart
            elif self.isXmega():
                devContext = self.devInfo.getXmegaPdiDeviceContext()
                start = devContext.lockRegistersOffset
            elif self.communicationInterfaceIsTPI():
                start = self.TPI_LOCKBIT_OFFSET
            else:
                 print("This might be ISP,JTAG,dW")
            self.icd4commands.runScriptWithDownload("WriteConfigmemLock",transfer.data,[start,len])
    def programEEData(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if self.isXmega():
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = devContext.eepromOffset
        else:
            print("This might be ISP,JTAG,dW,UPDI,PDI") # should probably error out before
        self.icd4commands.runScriptWithDownload("WriteDataEEmem", transfer.data, [start, len])
    def programFlashData(self,transfer):
        pass
    def programUserIDs(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if self.isXmega():
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = devContext.userSignaturesOffset
        else:
            print("This might be ISP,JTAG,dW,UPDI,PDI") # should probably error out before
        self.icd4commands.runScriptWithDownload("WriteIDmem", transfer.data,[start, len])
    def readConfig(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if (isinstance(transfer,AVRConfigTransferInfo)):
            configType = transfer.getConfigBitType()
        if configType == 'FUSE':
            if self.communicationInterfaceIsUpdi():
                devContext = self.devInfo.getAvr8XDeviceContext()
                start = devContext.fusesStart
            elif self.isXmega():
                devContext = self.devInfo.getXmegaPdiDeviceContext()
                start = devContext.fuseRegistersOffset
            elif self.communicationInterfaceIsTPI():
                start = self.TPI_FUSE_OFFSET
            else:
                 print("This might be ISP,JTAG,dW")
            res = self.icd4commands.runScriptWithUpload("ReadConfigmemFuse", len, [start, len])
        elif configType == 'LOCK':
            if self.communicationInterfaceIsUpdi():
                devContext = self.devInfo.getAvr8XDeviceContext()
                start = devContext.lockbitsStart
            elif self.isXmega():
                devContext = self.devInfo.getXmegaPdiDeviceContext()
                start = devContext.lockRegistersOffset
            elif self.communicationInterfaceIsTPI():
                start = self.TPI_LOCKBIT_OFFSET
            else:
                 print("This might be ISP,JTAG,dW")
            res = self.icd4commands.runScriptWithUpload("ReadConfigmemLock", len, [start, len])
        return res
    def readEEData(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if self.isXmega():
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = devContext.eepromOffset
        else:
            print("This might be ISP,JTAG,dW,UPDI,PDI") # should probably error out before
        res = self.icd4commands.runScriptWithUpload("ReadDataEEmem", len,[ start, len])
        return res
    def readUserIDs(self, transfer):
        start = transfer.start
        len = self.getLength(transfer)
        if self.isXmega():
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = devContext.userSignaturesOffset
        else:
            print("This might be ISP,JTAG,dW,UPDI,PDI") # should probably error out before
        res = self.icd4commands.runScriptWithUpload("ReadIDmem", len,[ start, len])
        return res
    def readPgm(self,transfer):
        start = transfer.start
        len = self.getLength(transfer)
        # Switch for all AVR interfaces
        if self.communicationInterfaceIsUpdi():
            devContext = self.devInfo.getAvr8XDeviceContext()
            start = (transfer.start << 1) + devContext.progmemOffset
        elif (self.isXmega()):
            if transfer.type == "DataFlash":
                res = self.readEEData(transfer)
                return res
            devContext = self.devInfo.getXmegaPdiDeviceContext()
            start = (transfer.start << 1) + devContext.appSectionOffset
        elif self.communicationInterfaceIsTPI():
            start = self.TPI_FLASH_OFFSET
        elif self.communicationInterfaceIsISP():
            if transfer.type == "DataFlash":
                res  = self.readEEData(transfer)
                return res
        elif self.communicationInterfaceIsJTAG() or self.communicationInterfaceIsdebugWire():
            if transfer.type == "DataFlash":
                res = self.readEEData(transfer)
                return res
            devContext = self.devInfo.getMegaAvrJtagDeviceContext()
            start = transfer.start << 1 + devContext.progBaseAddress
        else:
             raise Exception("!!!!!!!!!Unknown Interface!!!!!!!!!\n")
        res = self.icd4commands.runScriptWithUpload("ReadProgmem", len,[ start, len])
        return res
    def erase(self):
        self.icd4commands.runScript("EraseChip")
    def endOfOperations(self):
        self.exitProgMode()
    def applySelSpeed(self):
        defaultSpeed = 0
        if self.communicationInterfaceIsUpdi():
            defaultSpeed = self.UPDI_DEFAULT_SPEED_IN_KHZ
        elif self.communicationInterfaceIsPDI():
            defaultSpeed = self.PDI_DEFAULT_SPEED_IN_KHZ
        elif self.communicationInterfaceIsJTAG():
            defaultSpeed = self.JTAG_DEFAULT_SPEED_IN_KHZ
        userSelSpeed = self.toolInfo.getCommunicationSpeed()
        self.icd4commands.runScriptBasic("SetSpeed", -1,[( userSelSpeed if userSelSpeed != 0 else defaultSpeed)])
    def setToolInfo(self,toolInfo):
        self.toolInfo = toolInfo
        self.icd4commands.setInterfaceSuffix(self.toolInfo.getCommunicationInterface())
        self.applySelSpeed()
    def updiCheckForCodeProtectionAndPowerToggleNeed(self):
        if self.updiPhysicalActivationIsUserPowerToggle():
            self.icd4commands.runScript("EnterProgModeHvSp")
        else:
            self.enterProgMode()
        status = self.icd4commands.getLastResult()
        if status == self.AVR8_FAILURE_OCD_LOCKED:
            raise Exception("!!!!!!!!!AVR: Target is CodeProtected!!!!!!!!!\n")
        elif status == self.AVR8_FAILURE_PLEASE_TOGGLE_POWER:
            raise Exception("!!!!!!!!!AVR: Need to toggle target power!!!!!!!!!\n")
    def releaseFromReset(self):
        # TODO: I20890 remove hardcoded script
        pass
    def holdInReset(self):
        # TODO: I20890 remove hardcoded script
        pass




