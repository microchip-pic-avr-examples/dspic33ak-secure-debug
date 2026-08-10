import os
from ProgrammerToGo.DevInfo import *
from ProgrammerToGo.PowerInfo import PowerInfo
from ProgrammerToGo.ToolInfo import ToolInfo
from ProgrammerToGo.dataInfos import *
from ProgrammerToGo.OperationInfo import *


class PtgDataPlayer():
    def __init__(self, device, main_controller, ptg_device_data_path=None):
        self.device = device
        self.ptgdata_file = 'ptgdata'
        self.pe_file = 'PE.dat'
        self.ptgdata_location = None
        if ptg_device_data_path is None:
             ptg_device_data_path = os.path.join(os.getcwd(), 'devices\\templates\\ptg_templates')
             if(os.path.exists(ptg_device_data_path) == False):
                 self.ptg_device_data_path = os.path.join(os.getcwd(), 'devices')
        self.ptgdata_template_file = ptg_device_data_path
        self.main_controller = main_controller
        self.operations = None
        self.ptgdata = None
        self.search_ptg_device_folder(device)

    def search_ptg_device_folder(self, device):
        """Finds the ptgdata directory for the device"""
        device = device.lower()
        for root, dirs, files in os.walk(self.ptgdata_template_file):
            directory_list = [string for string in dirs]
            directory_list_lower = [string.lower() for string in dirs]
            if device in directory_list_lower:
                index = directory_list_lower.index(device)
                self.ptgdata_template_file = os.path.join(root, directory_list[index],device+'_ptg')
                break
            if device + '_ptg' in directory_list:
                index = directory_list_lower.index(device)
                self.ptgdata_template_file = os.path.join(root, directory_list[index] + '_ptg')
                break
        self.ptgdata_location = self.ptgdata_template_file
        if os.path.exists(os.path.join(self.ptgdata_template_file, self.ptgdata_file)):
            self.ptgdata_template_file = os.path.join(self.ptgdata_template_file, self.ptgdata_file)
            print("----------------Device is supported----------------")
            print(self.ptgdata_template_file)
            self.initialize_device_data()
        else:
            raise Exception("ptgdata not found for device %s" % device.upper())

    def initialize_device_data(self):
        """Creates the ptgdata objects after parsing the ptgdata file based on namespace"""
        pe_len = None
        pe_address = None
        with open(self.ptgdata_template_file, 'r') as file:
            script_contents = file.read()
            # Execute the script using exec() and acquire namespace
            oi = []
            global_namespace = {}
            local_namespace = {}
            local_namespace['DeviceInfo'] = DeviceInfo
            local_namespace['MegaAvrJtagDeviceContext'] = MegaAvrJtagDeviceContext
            local_namespace['MemInfo'] = MemInfo
            local_namespace['PowerInfo'] = PowerInfo
            local_namespace['ToolInfo'] = ToolInfo
            local_namespace['Tinfo'] = Tinfo
            local_namespace['Opinfo'] = Opinfo
            local_namespace['Avr8XDeviceContext'] = Avr8XDeviceContext
            local_namespace['MegaAvrJtagDeviceContext'] = MegaAvrJtagDeviceContext
            local_namespace['XmegaPdiDeviceContext'] = XmegaPdiDeviceContext
            local_namespace['oi'] = oi
            local_namespace['pe_address'] = pe_address
            local_namespace['pe_len'] = pe_len
            local_namespace['AVRConfigTransferInfo'] = AVRConfigTransferInfo
            local_namespace['ArmM7TransferInfo'] = ArmM7TransferInfo
            exec(script_contents, global_namespace, local_namespace)
            self.ptgdata = local_namespace
            try:
                devInf = local_namespace['devInf']
            except:
                devInf = local_namespace['dev']
            power = local_namespace['power']
            tool = local_namespace['tool']
            operations = local_namespace['oi']
            try:
                pe_len = local_namespace['pe_len']
                pe_address = local_namespace['pe_address']
                if pe_len != 0:
                    pe_path = os.path.join(self.ptgdata_location,self.pe_file)
                    self.main_controller.setProgramExec(pe_address,pe_len,pe_path)
            except:
                pass
            if self.main_controller.commands.get_scripts() is None:
                self.main_controller.commands.set_scripts(self.scripts_from_namespace(self.ptgdata))
            if devInf is not None:
                self.main_controller.setDeviceInfo(devInf)
            if power is not None:
                self.main_controller.setPowerInfo(power)
            if tool is not None:
                self.main_controller.setToolInfo(tool)
            if oi is not None:
                self.operations = oi
            try:
                deviceContext = local_namespace['devCont']
                if isinstance(deviceContext, Avr8XDeviceContext) != None:
                    self.main_controller.getDeviceInfo().setAvr8XDeviceContext(deviceContext)
                if isinstance(deviceContext, MegaAvrJtagDeviceContext) != None:
                    self.main_controller.getDeviceInfo().setMegaAvrJtagDeviceContext(deviceContext)
                if isinstance(deviceContext, XmegaPdiDeviceContext) != None:
                    self.main_controller.getDeviceInfo().setXmegaPdiDeviceContext(deviceContext)
            except:
                pass

    def scripts_from_namespace(self, namespace):
        """Gets the scripts from the namespace, received from parsing ptgdata file"""
        scripts = dict()
        for key, value in namespace.items():
            if isinstance(value, bytearray) or isinstance(value, bytes):
                scripts.update({key: value})
        return scripts

    def get_ptgdata_template_file(self):
        """returns the ptgdata template file path"""
        return self.ptgdata_template_file

    def get_ptgdata_template_directory(self):
        """returns the ptgdata template file directory path"""
        return os.path.dirname(self.ptgdata_template_file)

    def get_ptg_data_path(self):
        """returns the ptgdata template file path """
        return self.ptgdata_location
