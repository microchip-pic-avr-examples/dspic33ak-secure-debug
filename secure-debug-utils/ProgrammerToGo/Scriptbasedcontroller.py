# oi needs to be filled with operation info 
oi = []

class ScriptBasedController():
    def __init__(self):
        self.SWD = 0x1
        self.JTAG = 0x2
        self.ICSP = 0x3
        self.RESET = 0x81
        self.SWCLK = 0x1
    def Connect(self,tif,speed):
        if tif == self.SWD:
            runScript("InitSWD")
        elif tif == self.JTAG:
            runScript("InitSWD")
        else:
            raise Exception("Cannot connect with TIF")
    def SetApiLogging(self,level):
        pass
    def Write(self, start, data, offset, length):
        runScriptWithDownloadOffset("WriteEmu",data,start,length,offset)
    def Read(self, start, data, offset, length):
        pass
    def Write8(self, addr, value):
        data = value.to_bytes(1, 'little')
        runScriptWithDownload("WriteEmu8",data,addr,UNUSED_PARAMETER)
    def Write16(self, addr, value):
        data = value.to_bytes(2, 'little')
        runScriptWithDownload("WriteEmu16",data,addr,UNUSED_PARAMETER)
    def Write32(self, addr, value):
        data = value.to_bytes(4, 'little')
        runScriptWithDownload("WriteEmu32",data,addr,UNUSED_PARAMETER)
    def Disconnect(self):
        runScript("UnInitSWD")
    def SetInterface(self,tif):
        #TODO: ONce we have JTAG enabled for ARM devices
        pass
    def Pins(self,pinout,pinselect,wait):
        self.runScriptSBC("DAP_SWJ_Pins", pinout, pinselect, wait)
    def Read8(self,addr):
        data = runScriptWithUpload("ReadEmu8", 0x1, addr, 0x1)
        dat = int.from_bytes(data[0],'little')
        return dat
    def Read16(self,addr):
        data = runScriptWithUpload("ReadEmu16", 0x2, addr, 0x2)
        dat = int.from_bytes(data[0:2],'little')
        return dat
    def Read32(self,addr):
        data = runScriptWithUpload("ReadEmu32", 0x4, addr, 0x4)
        dat = int.from_bytes(data[0:4],'little')
        return dat
    def WriteReg64(self,id,val):
        if id >= arm.AP_0 and id < arm.AP_LAST:
            WriteAP(((id - arm.AP_0)<<2), val)
        elif id >= arm.AP_0 and id < arm.AP_LAST:
            WriteDP(((id - arm.DP_0)<<2), val)
        else:
            va = int.from_bytes(val[0:4],'little')
            runScriptWithDownload("SetCoreRegsRange",va, id, 0x1)
    def ReadReg64(self,id):
        if id >= arm.AP_0 and id < arm.AP_LAST:
            ReadAP(((id - arm.AP_0)<<2))
        elif id >= arm.AP_0 and id < arm.AP_LAST:
            ReadDP(((id - arm.DP_0)<<2))
        else:
            va = int.from_bytes(val[0:4],'little')
            return runScriptWithUpload("GetCoreRegsRange", 0x4, id, 0x1)
    def Delay(self,d):
        delay.delay_us(d)
    def runScriptSBC(self,script,param1,param2,param3):
        try:
            exec("script_bytes = %s" % script)
        except:
            print("Script not found %s \n" % script)
            raise Exception("Script not found\n")
        param = bytearray()
        if param1 != UNUSED_PARAMETER:
            p1 = param1.to_bytes(1, 'little')
            param = param + p1
        if param2 != UNUSED_PARAMETER:
            p2 = param2.to_bytes(1, 'little')
            param = param + p2
        if param3 != UNUSED_PARAMETER:
            p3 = param3.to_bytes(4, 'little')
            param = param + p3
        icd4commands.runScriptBasic(script_bytes,param)

class logging():
    def __init__(self):
        self.enable = False
    def info(self,s):
        if self.enable:
            print(s)
    def debug(self,s):
        if self.enable:
            print(s)
    def error(self,s):
        print(s)
    def setShowOutput(self,en):
        self.enable = en

class ArmConstants():
    def __init__(self):
        self.DHCSR = 0xe000edf0
        self.DEMCR = 0xe000edfc
        self.AIRCR = 0xe000ed0c
        self.PC = 15
        self.PC_A = 9
        self.AP_0 = 128+0
        self.AP_1 = 128+1
        self.AP_2 = 128+2
        self.AP_3 = 128+3
        self.AP_LAST = 128+64
        self.DP_0 = self.AP_LAST+0
        self.DP_1 = self.AP_LAST+1
        self.DP_2 = self.AP_LAST+2
        self.DP_3 = self.AP_LAST+3
        self.DP_LAST = self.AP_LAST+4
    def getDHCSRString(self,d):
        pass

# Defined objects
dev = ScriptBasedController()
log = logging()
arm = ArmConstants()

def dummy():
    pass

def SendOperationSBC(programmer):
    global oi
    programmer.setPowerInfo(power)
    _begin_programming_operation()
    if _read_device_id() != devInf.deviceID:
        raise Exception("Failed to read device ID")
    else:
        print("Device ID successfully verified")
    for i in range(len(oi)):
        o = oi[i]
        print("Execute Op ", o.opType)
        if o.opType == "erase":
            _erase()
        elif o.opType == "write":
            for j in range(len(o.tInfo)):
                t = o.tInfo[j]
                length = programmer.getLength(t)
                _prog_write_internal(t.type,t.start,length,t.data)
        elif o.opType == "holdinreset":
            _hold_in_reset()
        elif o.opType == "read":
            dummy()
        elif o.opType == "releasefromreset":
            _release_from_reset()
        elif o.opType == "verify":
            dummy()
        _end_of_operations()

