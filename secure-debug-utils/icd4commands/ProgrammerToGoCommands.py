class ProgrammerToGoCommands():
    def __init__(self,tool_connection,tool,commands):
        self.tool_connection = tool_connection
        self.tool = tool
        self.PTG_MODE_CONTROL_COMMAND               = 0x5E
        self.PTG_MODE_CONTROL_COMMAND_OFFSET        = 0
        self.PTG_MODE_CONTROL_COMMAND_LENGTH        = 5
        self.PTG_MODE_CONTROL_COMMAND_ARG_OFFSET    = 1
        self.PTG_MODE_ENABLE                        = 1
        self.PTG_MODE_DISABLE                       = 0
        self.PTG_MODE_CONTROL_COMMAND_RESULT_OFFSET = 0
        self.PTG_MODE_CONTROL_COMMAND_RESULT_LENGTH = 4
        self.PTG_MODE_CONTROL_COMMAND_SUCCESS       = 0
        self.PTG_SDCARD_IMAGE_TRANSFER_COMMAND_SUCCESS = 0

        self.PTG_COMMAND_INIT                 =  0x1
        self.PTG_COMMAND_UNINIT               =  0x2
        self.PTG_COMMAND_REINIT               =  0x3
        self.PTG_COMMAND_BROWSE_SDCARD        =  0x4
        self.PTG_COMMAND_LOAD_IMAG            =  0x5
        self.PTG_COMMAND_PROGRAM              =  0x6
        self.PTG_COMMAND_GET_PK_TOOL_INFO     =  0x7
        self.PTG_COMMAND_GET_ACTIVE_IMAGE     =  0x8
        self.PTG_COMMAND_GET_IMAGE_STATS      =  0x9
        self.PTG_COMMAND_SET_IMAGE_STATS      =  0xA
        self.PTG_COMMAND_DELETE_IMAGE_DIR     =  0xB
        self.PROGRAMMER_TO_GO_TEST_UTILS      =  0x12
        self.PTG_SDCARD_IMAGE_TRANSFER_COMMAND       = 0x5F
        self.PROGRAMMER_TO_GO_MODE_REPORT_LED_STATUS = 0xFF
        self.PTG_SDCARD_IMAGE_TRANSFER_GETRESULT_COMMAND  = 0x9F
        self.PROGRAMMER_TO_GO_MODE_SIMULATED_BUTTON_PRESS = 0xFE

        self.commands = commands
    def enabledPTG(self,enable):

        ptg_enable = bytearray()
        ptg_enable.append(self.PTG_MODE_CONTROL_COMMAND)
        
        if (enable):
            programmerToGoMode = self.PTG_MODE_ENABLE.to_bytes(4, 'little')
            ptg_enable = ptg_enable + (programmerToGoMode)
            print("Enable PTG mode command sent....")
        else :
            programmerToGoMode = self.PTG_MODE_DISABLE.to_bytes(4, 'little')
            ptg_enable = ptg_enable + (programmerToGoMode)
            print("Disable PTG mode command sent....")
        res = self.commands.runScriptWithUpload(ptg_enable,self.PTG_MODE_CONTROL_COMMAND_RESULT_LENGTH,[])
    def runPTG(self):
        ptg_run = bytearray()
        ptg_run.append(self.PROGRAMMER_TO_GO_TEST_UTILS)
        ptg_run.append(self.PROGRAMMER_TO_GO_MODE_SIMULATED_BUTTON_PRESS)
        print("Execute PTG command sent....")
        res = self.commands.runScript(ptg_run)
    def send_ptg_file(self, filename,buffer):
        encoded=filename.encode('utf-8')
        filename_array=bytearray(encoded)
        self.commands.runScriptWithDownload(self.PTG_SDCARD_IMAGE_TRANSFER_COMMAND, buffer, filename_array)
        result = self.commands.runScriptWithUpload(self.PTG_SDCARD_IMAGE_TRANSFER_GETRESULT_COMMAND, self.PTG_SDCARD_IMAGE_TRANSFER_COMMAND_RESULT_LENGTH,[])
        if result[0] != self.PTG_SDCARD_IMAGE_TRANSFER_COMMAND_SUCCESS:
            raise Exception("Failed to Transfer Programmer-To-Go Image")
    