from ProgrammerToGo.Programmer30F import Programmer30F
class Programmer30F_SMPS(Programmer30F):
    def __init__(self):
        super().__init__()
        self.useSmartVerify = False
    def enterTMOD(self):
        self.applySelSpeed(True)
        self.icd4commands.runScript("EnterTMOD_LV")
        self.g_mode_state = ENTERED_ICSP