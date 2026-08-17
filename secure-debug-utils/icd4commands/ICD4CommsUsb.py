import time
from icd4commands.CommandResult import CommandResult

class ICD4CommsUsb():
    def __init__(self,usbtool):
        self.usbtool = usbtool
        self.HEADER_SIZE = 16
        self.SCRIPT_NO_DATA         = 0x00000100
        self.SCRIPT_WITH_DOWNLOAD   = 0xC0000101
        self.SCRIPT_WITH_UPLOAD     = 0x80000102
        self.FAST_COMMAND_TIMEOUT = 10000
        self.GLOBAL_MAX_TIMEOUT = 0x7FFFFFFF
        self.FAST_COMMAND_TIMEOUT_WRITE_DONE = 30000
        self.MAX_POSSIBLE_RETURN_SIDE_CHANNEL  = 1024
        self.MAX_POSSIBLE_DATA_CHANNEL  = 0x1000
        self.useGlobalTimeout = False
        self.COMMAND_PROGRESS                = 0x84
        self.COMMAND_ABORT_READ              = 0x85
        self.COMMAND_NUCLEAR_RESET           = 0x86
        self.COMMAND_DETACH                  = 0x87
        self.COMMAND_GET_STATUS_FROM_KEY     = 0x105
        self.COMMAND_ABORT_SCRIPTING_ENGINE  = 0x107
        self.COMMAND_FLUSH_DATA_DOWNLOAD     = 0x110
        self.COMMAND_FLUSH_DATA_UPLOAD       = 0x111
        self.BCOUNT_INDEX = 8
        self.VARIABLE_LENGTH_DATA_READ = -1
        self.MAX_VARIABLE_LENGTH_DATA_READ_BYTES = 16*1024
        self.HEADER_SIZE = 16
        self.RESULT = 13
        self.ACK = self.RESULT
        self.SCRDONE = 0x00000103
        self.PACKET_SIZE = 512

    def create_header(self,type,commandPayload,transferLength):
        payLoadSize = 0 if (commandPayload == None) else len(commandPayload)
        bcount = payLoadSize + self.HEADER_SIZE; 
        ocount = transferLength
        seq = 0
        header = bytearray(self.HEADER_SIZE)
        header[0] = (type & 0xFF)
        header[1] = ((type >> 8) & 0xFF)
        header[2] = ((type >> 16) & 0xFF)
        header[3] = ((type >> 24) & 0xFF)
        
        header[4] = (seq & 0xFF)
        header[5] = ((seq >> 8) & 0xFF)
        header[6] = ((seq >> 16) & 0xFF)
        header[7] = ((seq >> 24) & 0xFF)
        
        header[8] = (bcount & 0xFF)
        header[9] = ((bcount >> 8) & 0xFF)
        header[10] =((bcount >> 16) & 0xFF)
        header[11] =((bcount >> 24) & 0xFF)
        
        header[12] = (ocount & 0xFF)
        header[13] = ((ocount >> 8) & 0xFF)
        header[14] = ((ocount >> 16) & 0xFF)
        header[15] = ((ocount >> 24) & 0xFF)
        if payLoadSize != 0:
            header = header + commandPayload
        return header
    def getStatus(self,job):
        commandProgress = [self.COMMAND_PROGRESS]
        self.writeSideChannel(commandProgress)
        retval = self.readSideChannel(self.MAX_POSSIBLE_RETURN_SIDE_CHANNEL)
        return retval
    def sendShortCommand(self,command):
        commandArray = [command]
        self.writeSideChannel(command)
    def getIntFromByteArray(self,bA,index):
        c = 0
        c |= (bA[index] & 0xff) << 0
        c |= (bA[index + 1] & 0xff) << 8
        c |= (bA[index + 2] & 0xff) << 16
        c |= (bA[index + 3] & 0xff) << 24
        return c
    def handleAck(self,ack):
        if len(ack) < self.HEADER_SIZE:
            raise Exception("Ack not handled %d" % len(ack))
        bcount = self.getIntFromByteArray(ack,self.BCOUNT_INDEX)
        if bcount > len(ack):
            raise Exception("bcount is too large %d" % len(ack))
        elif(bcount == self.HEADER_SIZE):
            return 0
        elif(bcount < self.HEADER_SIZE + 4):
            raise Exception("bcount is too small %d" % bcount)
        
        status =  self.getIntFromByteArray(ack,self.HEADER_SIZE)
        if status !=0:
            raise Exception("PROTOCOL_FAILURE")
    def handleResult(self,response):
        if len(response) < self.HEADER_SIZE:
            raise Exception("bcount is too large %d" % len(ack))
        bcount = self.getIntFromByteArray(response,self.BCOUNT_INDEX)
        if bcount > len(response):
            raise Exception("bcount is too large %d" % len(response))
        elif(bcount == self.HEADER_SIZE):
            return 0
        elif(bcount < self.HEADER_SIZE + 8):
            raise Exception("bcount is too small %d" % bcount)
        status =  self.getIntFromByteArray(response,self.HEADER_SIZE)
        statusLength =  self.getIntFromByteArray(response,self.HEADER_SIZE+4)
        if statusLength !=0:
            return status
    def writeHeaderAndGetAck(self,header,timeout):
        return self.writeHeaderAndGetResponse(header,self.ACK,timeout)
    def writeHeaderAndGetResult(self,header,timeout):
        return self.writeHeaderAndGetResponse(header,self.RESULT,timeout)
    def readTransfer(self,commandPayload,transferDataLength):
        type = self.SCRIPT_WITH_UPLOAD
        isVarLen = False
        transferData = []
        if transferDataLength == self.VARIABLE_LENGTH_DATA_READ:
            transferDataLength = self.MAX_VARIABLE_LENGTH_DATA_READ_BYTES
            isVarLen = True
        
        header = self.create_header(type,commandPayload,transferDataLength)
        response = self.writeHeaderAndGetAck(header,self.FAST_COMMAND_TIMEOUT)
        cr = self.handleAck(response)

        if (transferDataLength != 0):
            transferData = self.readDataChannel(transferDataLength)
        if len(transferData) == transferDataLength:
            response = self.sendScriptDone(self.FAST_COMMAND_TIMEOUT)
            cr = self.handleResult(response)
        else:
            raise Exception("Data length != requested data length")
        return [cr,transferData]
    def sendScriptDone(self,timeout):
        header = self.create_header(self.SCRDONE,None, 0)
        response = self.writeHeaderAndGetResult(header,self.FAST_COMMAND_TIMEOUT if timeout == -1 else timeout)
        return response
    def writeHeaderAndGetResponse(self,header,response,timeout):
        self.writeSideChannel(header,timeout)
        ack = self.readSideChannel(self.MAX_POSSIBLE_RETURN_SIDE_CHANNEL,timeout)
        if len(ack) < self.HEADER_SIZE:
            raise Exception("ack length is too small")
        res = self.getIntFromByteArray(ack,0)
        if res != response:
            raise Exception("response does not match")
        return ack
    def writeTransfer(self,commandPayload,transferData):
        type = self.SCRIPT_WITH_DOWNLOAD
        return self.writeTransferBasic(type,commandPayload,transferData)
    def writeTransferBasic(self,type,commandPayload,transferData,status=None):
        header = self.create_header(type,commandPayload,len(transferData))
        response = self.writeHeaderAndGetAck(header,self.FAST_COMMAND_TIMEOUT)
        cr = self.handleAck(response)
        if transferData != None and len(transferData) != 0:
            self.writeDataChannel(transferData)
        response = self.sendScriptDone(self.FAST_COMMAND_TIMEOUT)
        cr = self.handleResult(response)
        return cr
    def transfer(self,scriptWithParams, timeout = -1):
        header = self.create_header(self.SCRIPT_NO_DATA,scriptWithParams,0)
        response = self.writeHeaderAndGetResult(header,self.FAST_COMMAND_TIMEOUT if timeout == -1 else timeout)
        cr = self.handleResult(response)
        return cr
    def writeSideChannel(self,data,timeout):
        self.usbtool.write_command_with_timeout(data,timeout)
    def readSideChannel(self,length,timeout):
        pkt = self.usbtool.read_command_with_timeout(length,timeout)
        return pkt
    def readDataChannel(self,length,timeout = None):
        pkt = self.usbtool.read_data(length)
        return pkt
    def writeDataChannel(self,data,timeout = None):
        if data == None:
            raise Exception("Data Channel received None data")
        doSendZeroLengthPacket = (len(data) % self.PACKET_SIZE) == 0
        i = 0
        while i < len(data):
            length = (len(data) - i) if (i + self.MAX_POSSIBLE_DATA_CHANNEL) > len(data) else self.MAX_POSSIBLE_DATA_CHANNEL
            pkt = self.usbtool.write_data(data[i: i+length])
            i = i + length
        return pkt
    def handleResult(self,response):
        if (len(response) < self.HEADER_SIZE):
            raise Exception("response.length < HEADER_SIZE")
        # see if status is present (look at bcount)
        bcount = self.getIntFromByteArray(response, self.BCOUNT_INDEX)
        if (bcount > len(response)):
            raise Exception("bcount too large")
        elif (bcount == 16):
            # no status is sent, we assume good things happened (same 
            # as if we had received a status of 0.
            return CommandResult(0, None)
        # the return data (after the HEADER) must have at least a status length
        # and a status. Both fields are 32 bits.
        elif (bcount < self.HEADER_SIZE + 8):
            raise Exception("bcount too small")
        status = self.getIntFromByteArray(response, self.HEADER_SIZE)
        statusLength = self.getIntFromByteArray(response, self.HEADER_SIZE + 4)
        res = None
        res = bytearray(statusLength)
        
        if (statusLength != 0):
            res[:] = response[self.HEADER_SIZE + 8:self.HEADER_SIZE + 8 + statusLength]
        return CommandResult(status, res)
