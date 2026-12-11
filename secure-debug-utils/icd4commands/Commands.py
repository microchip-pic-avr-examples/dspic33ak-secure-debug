import os
class Commands():
    def __init__(self,usbtool,DeviceHandler,com,globaltimeout = -1, template_file_data_path=None):
        self.usbtool = usbtool
        if DeviceHandler!= None:
            self.scripts = DeviceHandler.get_scripts()
        else:
            self.scripts = None
        self.globaltimout = globaltimeout
        self.com = com
        self.SCRIPT_HEADER_SIZE = 8
        self.lastResult = 0
        self.interface =''
        self.template_file_data_path = template_file_data_path
    def setScriptFile(self,scripts):
        self.scripts = scripts
    def runScriptWithUpload(self,script,expectedLength,params):
        scriptWithParams = None
        if isinstance(script, bytearray):
            scriptWithParams = self.addParams(script,params)
        elif isinstance(script, str):
            if self.hasScript(script):
                scriptWithParams = self.addParams(self.scripts.get(self.scriptWithIface(script)),params)
        [self.lastResult,res] = self.doUpload(scriptWithParams,expectedLength)
        return res
    def runScriptWithDownload(self,script,data,params):
        scriptWithParams = None
        data = self.process_data(data)
        if isinstance(script, bytearray):
            if params != None:
                scriptWithParams = self.addParams(script,params)
            else:
                scriptWithParams = self.addParams(script)
        elif isinstance(script, str):
            if self.hasScript(script):
                scriptWithParams = self.addParams(self.scripts.get(self.scriptWithIface(script)),params)
        res = self.doDownload(scriptWithParams,data)
        return res
    def runScript(self,script,params=None):
        scriptWithParams = None
        if isinstance(script, bytes):
            script = bytearray(script)
        if isinstance(script, bytearray):
            if params != None:
                scriptWithParams = self.addParams(script,params)
            else:
                scriptWithParams = self.addParams(script)
        elif isinstance(script, str):
            if self.hasScript(script):
                scriptWithParams = self.addParams(self.scripts.get(self.scriptWithIface(script)),params)
        self.lastResult = self.com.transfer(scriptWithParams)
        if self.lastResult.getStatus() != 0:
            raise Exception("Script Failed")
    def hasScript(self,script):
        if self.scriptWithIface(script) != None:
                if self.scripts.get(self.scriptWithIface(script)) != None:
                    return True
        raise Exception("script not found %s" % script)
    def doUpload(self,scriptWithParams,expectedLength):
        read = self.com.readTransfer(scriptWithParams,expectedLength)
        return read
    def doDownload(self,scriptWithParams,data):
        self.lastResult = self.com.writeTransfer(scriptWithParams,data)
        if self.lastResult.getStatus() != 0:
            raise Exception("Script failure with status",(hex(self.lastResult.getStatus())))
        return self.lastResult.getStatus()
    def addParams(self,script,params = bytearray()):
        paramsValue = bytearray()
        param_len = 0
        scr_len = len(script)
        if isinstance(params, bytearray):
            param_len = len(params)
            paramsValue = params
            scr_len = len(script)
        elif isinstance(params, list):
            for x in params:
                if isinstance(x, int):
                    paramsValue = paramsValue + x.to_bytes(4, 'little')
                if isinstance(x, bytearray):
                    paramsValue = paramsValue + x
            param_len = len(paramsValue)
            scr_len = len(script)
        scriptwithparams = param_len.to_bytes(4, 'little') + scr_len.to_bytes(4, 'little') + paramsValue + script 
        return scriptwithparams
    def getLastResult(self):
        return self.lastResult
    def runScriptBasic(self,script,timeout,params=None):
        scriptWithParams = None
        if isinstance(script, bytes):
            script = bytearray(script)
        if isinstance(script, bytearray):
            if params != None:
                scriptWithParams = self.addParams(script,params)
            else:
                scriptWithParams = self.addParams(script)
        elif isinstance(script, str):
            if self.hasScript(script):
                scriptWithParams = self.addParams(self.scripts.get(self.scriptWithIface(script)),params)
        self.lastResult = self.com.transfer(scriptWithParams)
        return self.lastResult
    def setInterfaceSuffix(self,iface):
        self.interface = '_' + iface
    def scriptWithIface(self,script):
        return script+self.interface
    def process_data(self,data):
        if isinstance(data, bytearray):
            pass
        elif isinstance(data, str):
            if os.path.isfile(data):
                with open(data, 'rb') as file:
                    data = file.read()
                    file.close()
            elif self.template_file_data_path is not None and os.path.isfile(os.path.join(self.template_file_data_path, data)):
                with open(os.path.join(self.template_file_data_path, data), 'rb') as file:
                    data = file.read()
                    file.close()
        return bytearray(data)
    def get_scripts(self):
        return self.scripts
    def set_scripts(self,scripts):
        self.scripts = scripts