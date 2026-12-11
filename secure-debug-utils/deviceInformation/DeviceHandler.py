from deviceInformation.tool_pack_finder import tool_pack_finder


class DeviceHandler():
    """DeviceHandler class handles device specific details 
    Extracts device specific scripts from scripts.xml file within the tool pack
    Uses PtgDataPlayer to extract device specific details
    """
    def __init__(self, device, tool_pack_location=None):
        self.device_name = device
        self.script_version = None
        self.firmware_version = None
        self.tool_pack = None
        self.tool_pack_location = tool_pack_location
        self.deviceScripts = None
        self.device_found = False
        self.toolpack_found = False
        self.toolfileInfo = None
        self.deviceClass = None
        self.script_location = None
        self.PtgDataPlayer = None
        self.PtgDataCreator = None

    def get_device(self):
        """ Returns the device name """
        return self.device_name

    def set_toolpack(self, toolpack):
        """ Sets the tool pack """
        self.tool_pack = toolpack

    def set_scripts(self, scripts):
        """ Sets the gen4 scripts from the tool pack """
        self.deviceScripts = scripts

    def get_scripts(self):
        """ Returns the gen4 scripts """
        return self.deviceScripts

    def set_ptgdata_player(self, ptgdata):
        self.PtgDataPlayer = ptgdata

    def get_ptgdata_player(self):
        return self.PtgDataPlayer

    def find_tool_packs(self, tool, use_scripts):
        if not use_scripts:
            print("Warning: Scripts are going to be taken from the programmer to go database")
            print("Warning: Make sure this matches the firmware")
            return
        from deviceInformation.scriptInfo import ScriptInfo
        from deviceInformation.toolFileInfo import toolFileInfo
        self.tool_pack = tool_pack_finder(tool, self.tool_pack_location)
        self.tool_pack.find_toolpack()
        scriptsValue = ScriptInfo(self.device_name, self.tool_pack.get_selected_toolpack_script_location())
        self.toolfileInfo = toolFileInfo(tool, self.tool_pack.get_selected_toolpack_tool_tool_file_location(tool))
        self.deviceClass = self.toolfileInfo.decode_tool_tool_file(self.device_name)
        scriptsValue.decode_script()
        self.set_scripts(scriptsValue.scripts)

    def decode_script_path(self, path):
        print("Warning: Scripts are going to be taken from this scripts.xml PATH %s" %(path))
        print("Warning: Make sure this matches the firmware")
        self.script_location = path
        from deviceInformation.ScriptInfo import ScriptInfo
        scriptsValue = ScriptInfo(self.device_name, path)
        scriptsValue.decode_script()
        self.set_scripts(scriptsValue.scripts)

    def get_operations(self):
        operations = self.PtgDataPlayer.ptgdata['oi']
        return operations

    def get_device_info(self):
        try:
            devInfo = self.PtgDataPlayer.ptgdata['devInf']
        except:
            devInfo = self.PtgDataPlayer.ptgdata['dev']
        return devInfo

    def create_ptg_directory(self, operations):
        from ProgrammerToGo.PtgDataCreator import PtgDataCreator
        self.PtgDataCreator = PtgDataCreator(self.device_name, self.PtgDataPlayer.get_ptgdata_template_directory(), self.PtgDataPlayer.get_ptgdata_template_file(), self.get_device_info())
        return self.PtgDataCreator.create_ptg_directory(operations)
