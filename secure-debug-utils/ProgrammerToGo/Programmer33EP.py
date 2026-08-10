from ProgrammerToGo.Programmer24FJ import Programmer24FJ
class Programmer33EP(Programmer24FJ):
    def __init__(self):
        super().__init__()
        self.requiresSpecialWormHandlingForCodeProtect = True
    def erase(self):
        DO_NOT_ERASE_AUXMEM_CODE = 8    # index for erasenoaux NVMCON code in EraseChip script
        preserveAux = (self.getCurrentOperationMask() & PRESERVE_AUXMEM) != 0
        self.enterTMOD()
        self.icd4commands.runScriptBasic("EraseChip", self.ERASE_TIMEOUT, [DO_NOT_ERASE_AUXMEM_CODE if preserveAux else self.getCodeGuardOption(), 0])
        # For 33EP devices, Moh had implemented user ID erase such that devices that don't
        # have worm will write blank values and the rest would be erased through EraseProgmemRange.
        # Since we don't have the worm info, we will do both the ways of erase. 
        userIDInfo = self.devInfo.getMemInfoType('UserID')
        if userIDInfo.getExists():
            start = userIDInfo.getStartAddr()
            sizeInBytes = self.devInfo.getMemSize('UserID')
            self.icd4commands.runScriptBasic("EraseProgmemRange", self.ERASE_TIMEOUT, [start, sizeInBytes])
            # TODO: UserID blank transfer to be programmed after this
        self.wrotePE = False
        self.exitTMOD()
        
