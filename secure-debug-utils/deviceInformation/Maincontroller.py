from ProgrammerToGo.programmer import Programmer
from ProgrammerToGo.ProgrammerPIC18F import Programmer18F
from ProgrammerToGo.ProgrammerPIC16 import ProgrammerPIC16
from ProgrammerToGo.ProgrammerHCS import ProgrammerHCS
from ProgrammerToGo.ProgrammerPIC32MZ import ProgrammerPIC32MZ
from ProgrammerToGo.ProgrammerEfc6450 import ProgrammerEfc6450
from ProgrammerToGo.ProgrammerPIC32MX_JTAG_ONLY import ProgrammerPIC32MX_JTAG_ONLY
from ProgrammerToGo.Programmer18J import Programmer18J
from ProgrammerToGo.Programmer24FJ import Programmer24FJ
from ProgrammerToGo.Programmer16Enhanced import Programmer16Enhanced
from ProgrammerToGo.Programmer33FJ import Programmer33FJ
from ProgrammerToGo.Programmer33EP import Programmer33EP
from ProgrammerToGo.Programmer30F import Programmer30F
from ProgrammerToGo.Programmer30F_SMPS import Programmer30F_SMPS
from ProgrammerToGo.ProgrammerBaseline import ProgrammerBaseline
from ProgrammerToGo.Programmer18Enhanced import Programmer18Enhanced
from ProgrammerToGo.ProgrammerAVR import ProgrammerAVR
from ProgrammerToGo.Programmer33A import Programmer33A
from ProgrammerToGo.DevInfo import DeviceInfo
from ProgrammerToGo.PowerInfo import PowerInfo
from ProgrammerToGo.ToolInfo import ToolInfo
from deviceInformation.ProgramExec import ProgramExec


def print_memory(address,dat,addrInc,width):
    if isinstance(dat,list):
        print(hex(address),end=': ')
        for i in dat:
            print(hex(i),end=' ')
        return
    iterator = 0
    if (len(dat)) // (4*width) != 0:
        for i in range((len(dat)) // (4*width)):
            print(hex(address), end=': ')
            for j in range((4*width)):
                if j % width == 0 and j != 0:
                    print("   ", end='')
                val = hex(dat[iterator+j])[2:].zfill(2)
                print(val, end=' ')
            iterator = iterator + (4*width)
            print('\n', end='')
            address = address + (4*addrInc)
    else:
        print(hex(address),end=': ')
        for i in range(len(dat)):
            val = hex(dat[i])[2:].zfill(2)
            print(val,end=' ')

class Maincontroller():
    def __init__(self):
        self.programmer = None
        self.devInfo = DeviceInfo()
        self.commands = None
        self.ToolInfo = ToolInfo()
        self.PowerInfo = PowerInfo()
        self.pe = None
    # Creates an instance of programmer class based on device type
    def createProgrammer(self):
        if self.devInfo is not None:
            programmerType = self.devInfo.getProgrammerType()
            if programmerType == "HCS":
                self.programmer = ProgrammerHCS()
            elif programmerType == "PIC32MZ":
                self.programmer = ProgrammerPIC32MZ()
            elif programmerType == "EFC_6450":
                self.programmer = ProgrammerEfc6450()
            elif programmerType == "CPG":
                self.programmer = ProgrammerEfc6450()
            elif programmerType == "NVMCTRL_U2207":
                self.programmer = ProgrammerEfc6450()
            elif programmerType == "NVMCTRL_U2409":
                self.programmer = ProgrammerEfc6450()
            elif programmerType == "PIC32MX_JTAG_ONLY":
                self.programmer = ProgrammerPIC32MX_JTAG_ONLY()
            elif programmerType == "PIC18F":
                self.programmer = Programmer18F()
            elif programmerType == "PIC18J":
                self.programmer = Programmer18J()
            elif programmerType == "PIC24FJ":
                self.programmer = Programmer24FJ()
            elif programmerType == "PIC16":
                self.programmer = ProgrammerPIC16()
            elif programmerType == "PIC16ENH":
                self.programmer = Programmer16Enhanced()
            elif programmerType == "DSPIC33FJ":
                self.programmer = Programmer33FJ()
            elif programmerType == "DSPIC33EP":
                self.programmer = Programmer33EP()
            elif programmerType == "DSPIC30F":
                self.programmer = Programmer30F()
            elif programmerType == "DSPIC30F_SMPS":
                self.programmer = Programmer30F_SMPS()
            elif programmerType == "BASELINE":
                self.programmer = ProgrammerBaseline()
            elif programmerType == "PIC18ENH" or programmerType == "PIC18ENH_V2":
                self.programmer = Programmer18Enhanced()
            elif programmerType == "PIC32MX_SSM":
                self.programmer = ProgrammerPIC32MX_JTAG_ONLY()
            elif programmerType == "AVR":
                self.programmer = ProgrammerAVR()
            elif programmerType == "DSPIC33A":
                self.programmer = Programmer33A()
        else:
            raise Exception("No Programmer type set")
    def set_commands(self, comm):
        self.commands = comm
    def get_commands(self):
        return self.commands
    def setDeviceInfo(self, devInfo):
        self.devInfo = devInfo
    def setPowerInfo(self, power):
        self.PowerInfo = power
    def setToolInfo(self, tool):
        self.ToolInfo = tool
    def getDeviceInfo(self):
        return self.devInfo
    def setProgramExec(self, pe_address,pe_len, pe_path):
        self.pe = ProgramExec(pe_address, pe_len, pe_path)
    def getProgramExec(self):
        return self.pe
    def read(self, operations, selected_memory=None):
        for i, operation in enumerate(operations):
            if operation.opType == "read":
                for index, transfer in enumerate(operation.tInfo):
                    print("\n------------Reading------------")
                    print("Type: ",transfer.type)
                    print("Start: ",hex(transfer.start))
                    print("End: ",hex(transfer.end))
                    print("Reading...")
                    self.programmer.startProgrammingCycle(False)
                    data = []
                    if transfer.type == "BootFlash":
                        transfer.data = self.programmer.readBoot(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type in ["Pgm", "Calibration", "DataFlash", "Test", "DIA", "DCI", "RWW"]:
                        transfer.data = self.programmer.readPgm(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "Cfg":
                        transfer.data = self.programmer.readConfig(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "EEData":
                        transfer.data = self.programmer.readEEData(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "FlashData":
                        transfer.data = self.programmer.readFlashData(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "UserID":
                        transfer.data = self.programmer.readUserIDs(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "UserOTP":
                        transfer.data = self.programmer.readUserOTP(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "FBoot":
                        transfer.data = self.programmer.readFBoot(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "OTPConfig":
                        transfer.data = self.programmer.readFBoot(transfer)
                    elif transfer.type == "RWW":
                        transfer.data = self.programmer.readOtpConfig(transfer)
                    elif transfer.type == "UDID":
                        self.programmer.readUDID(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start, transfer.data, mInf.getAddrInc(), mInf.getWidthProgram())
                    elif transfer.type == "DevID":
                        pass
                    else:
                        print("Unknown Operation type\n")
                    self.programmer.endProgrammingCycle()
    def copy(self,operations):
        for i, operation in enumerate(operations):
            if operation.opType == "read":
                for index, transfer in enumerate(operation.tInfo):
                    print("\r\n------------Copying------------")
                    print("Type: ",transfer.type)
                    print("Start: ",hex(transfer.start))
                    print("End: ",hex(transfer.end))
                    print("Reading...")
                    self.programmer.startProgrammingCycle(False)
                    if transfer.type == "BootFlash":
                        transfer.data = self.programmer.readBoot(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type in ["Pgm","Calibration","DataFlash","Test","DIA","DCI","RWW"]:
                        transfer.data = self.programmer.readPgm(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "Cfg":
                        transfer.data = self.programmer.readConfig(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "EEData":
                        transfer.data = self.programmer.readEEData(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "FlashData":
                        transfer.data = self.programmer.readFlashData(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "UserID":
                        transfer.data = self.programmer.readUserIDs(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "UserOTP":
                        transfer.data = self.programmer.readUserOTP(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "FBoot":
                        transfer.data = self.programmer.readFBoot(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "OTPConfig":
                        transfer.data = self.programmer.readFBoot(transfer)
                    elif transfer.type == "RWW":
                        transfer.data = self.programmer.readOtpConfig(transfer)
                    elif transfer.type == "UDID":
                        transfer.data = self.programmer.readUDID(transfer)
                        mInf = self.getDeviceInfo().getMemInfoType(transfer.type)
                        print_memory(transfer.start,transfer.data,mInf.getAddrInc(),mInf.getWidthProgram())
                    elif transfer.type == "DevID":
                        pass
                    else:
                        print("Unknown Operation type\n")
                    self.programmer.endProgrammingCycle()
        return operations
