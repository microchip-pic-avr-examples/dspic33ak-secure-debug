class ToolInfo():
    def __init__(self):
        self.speedLevel = 0
        self.PGCResistance = 0
        self.PGDResistance = 0
        self.PGCPullDir = 0
        self.PGDPullDir = 0
        self.ICSPSelected = 0
        self.communicationSpeed = 500 # NOTE: Speed units = kHz
        self.communicationInterface = ''
        self.physicalActivation = ''
    def getSpeedLevel(self):
        return self.speedLevel
    def setUseVppFirst(self,speedLevel):
        self.speedLevel = speedLevel
    def setPullInfoPGC(self,pullDir,resistance):
        self.PGCPullDir = pullDir
        self.PGCResistance = resistance
    def setPullInfoPGD(self,pullDir,resistance):
        self.PGDPullDir = pullDir
        self.PGDResistance = resistance
    def getPullInfoPGC(self):
        pullinfo = [self.PGCPullDir,self.PGCResistance]
        return pullinfo
    def getPullInfoPGD(self):
        pullinfo = [self.PGDPullDir,self.PGDResistance]
        return pullinfo
    def getICSPSel(self):
        return self.ICSPSelected
    def setICSPSel(self,userSelICSP):
        self.ICSPSelected = userSelICSP
    def setCommunicationSpeed(self,commspeed):
        self.communicationSpeed = commspeed
    def getCommunicationSpeed(self):
        return self.communicationSpeed
    def setCommunicationInterface(self,commiface):
        self.communicationInterface = commiface
    def getCommunicationInterface(self):
        return self.communicationInterface
    def setPhysicalActivation(self,phyIface):
        self.physicalActivation = phyIface
    def getPhysicalActivation(self):
        return self.physicalActivation
    def setSpeedLevel(self,speedLevel):
        self.speedLevel = speedLevel


class ToolCapability:
    # Bit flags for tool capabilities
    HAS_FPGA = 1 << 0
    HAS_FPGA_SPEED_IMPROVEMENT_JTAG = 1 << 1
    HAS_FPGA_SPEED_IMPROVEMENT_SWD = 1 << 2
    HAS_FPGA_SPEED_IMPROVEMENT_ICSP = 1 << 3


class ToolCapabilities:
    # Bit flags for tool capabilities
    def __init__(self, value):
        self.value = value

    def has_fpga(self):
        return bool(self.value & ToolCapability.HAS_FPGA)

    def has_jtag_speed_improvement(self):
        return bool(
            self.value & ToolCapability.HAS_FPGA_SPEED_IMPROVEMENT_JTAG
        )

    def has_swd_speed_improvement(self):
        return bool(
            self.value
            & ToolCapability.HAS_FPGA_SPEED_IMPROVEMENT_SWD
        )

    def has_icsp_speed_improvement(self):
        return bool(
            self.value & ToolCapability.HAS_FPGA_SPEED_IMPROVEMENT_ICSP
        )




