class VoltagesInfo():
        def __init__(self):
            self.internalVdd = 0# All voltages are in mvolts
            self.internalVpp = 0
            self.targetVdd = 0  # Vdd
            self.targetVpp = 0  # Vpp
            self.vddSense = 0
            self.temp = 0
            self.vddCurrentSense = 0  # mamps
            self.vddVoltageSense = 0
        def getInternalVdd(self):
            return self.internalVdd
        def setInternalVdd(self, internalVdd):
            self.internalVdd = internalVdd
        def getInternalVpp(self):
            return self.internalVpp
        def setInternalVpp(self, internalVpp):
            self.internalVpp = internalVpp
        def getTargetVdd(self):
            return self.targetVdd
        def setTargetVdd(self, targetVdd):
            self.targetVdd = targetVdd
        def getTargetVpp(self):
            return self.targetVpp
        def setTargetVpp(self, targetVpp):
            self.targetVpp = targetVpp
        def getVddSense(self):
            return self.vddSense
        def setVddSense(self, vddSense):
            self.vddSense = vddSense
        def getTemp(self):
            return self.temp
        def setTemp(self, temp):
            self.temp = temp
        def getVddCurrentSense(self):
            return self.vddCurrentSense
        def setVddCurrentSense(self, vddCurrentSense):
            self.vddCurrentSense = vddCurrentSense
        def getVddVoltageSense(self):
            return self.vddVoltageSense
        def setVddVoltageSense(self, vddVoltageSense):
            self.vddVoltageSense = vddVoltageSense





