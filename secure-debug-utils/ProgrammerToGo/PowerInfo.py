class PowerInfo():
    def __init__(self):
        self.shutDownSystem = False
        self.isToolPower = False
        self.useVPPfirst = False
        self.useLowVoltageProgramming = False
        self.useMaintainActivePower = False
        self.voltage = 4500
    def isUseVppFirst(self):
        return self.useVPPfirst
    def setUseVppFirst(self,useVPPfirst):
        self.useVPPfirst = useVPPfirst
    def isUseLowVoltageProgramming(self):
        return self.useLowVoltageProgramming
    def setUseLowVoltageProgramming(self,useLowVoltageProgramming):
        self.useLowVoltageProgramming = useLowVoltageProgramming
    def isIsToolPower(self):
        return self.isToolPower
    def setIsToolPower(self,IsToolPower):
        self.isToolPower = IsToolPower
    def getVoltage(self):
        return self.voltage
    def setVoltage(self,Voltage):
        self.voltage = Voltage
    def isShutDownSystem(self):
        return self.shutDownSystem
    def setShutDownSystem(self,shutDownSystem):
        self.shutDownSystem = shutDownSystem
    def setMaintainActivePower (self,useMaintainActivePower):
        self.useMaintainActivePower = useMaintainActivePower
    def getMaintainActivePower (self):
        return self.useMaintainActivePower








