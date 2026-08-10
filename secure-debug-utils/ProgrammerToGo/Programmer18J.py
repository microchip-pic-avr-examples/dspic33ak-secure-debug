from ProgrammerToGo.ProgrammerPIC18F import Programmer18F
import time
class Programmer18J(Programmer18F):
    # 18Js always use EnterTMOD_LV.If we did not have
    # overridden this function, the Programmer18F.enterTMOD()
    # would most likely had worked since DDT would mark this
    # parts as use low power only.But just to be careful we
    # override this function.
    def enterTMOD(self):
        # enterTMOD calls are limited to EnterTMOD_LV
        self.applySelSpeed(True)
        self.icd4commands.runScript("EnterTMOD_LV")
    def useEraseRows(self):
        # 18J does not require Eraserows,
        # If needed ,check ICD4-301 fix for any potential issues with UserID.
        return False
    def erase(self):
        super().erase()
        # until we find out why erase does not wait long enough.
        time.sleep(100)





