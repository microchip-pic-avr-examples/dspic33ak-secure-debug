from usbcommunication.UsbComms import UsbComms
from usbcommunication.microchiptool import microchipDebugTools
from usbcommunication.UsbTool import UsbTool
from toolInformation.firmwareInfo import firmware_info
from deviceInformation.tool_pack_finder import tool_pack_finder
from deviceInformation.DeviceHandler import DeviceHandler
from ProgrammerToGo.programmer import Programmer
from icd4commands.ICD4CommsUsb import ICD4CommsUsb
from icd4commands.Commands import Commands
from deviceInformation.Maincontroller import Maincontroller
from deviceInformation.PtgDataPlayer import PtgDataPlayer
from ProgrammerToGo.DevInfo import *
from icd4commands.fwcommands import firmware_commands
from icd4commands.ProgrammerToGoCommands import ProgrammerToGoCommands

STATUS_SUCCESS = 0
STATUS_FAILURE = 1

try:
    import usb.core
    import libusb_package
except ImportError as exc:
    MSG = "This transport class requires https://github.com/pyusb/pyusb:\r\n"
    raise ImportError(MSG) from exc


def device_arg_available(args, do_print):
    """Is the device argument available"""
    if args.device == None:
        if do_print:
            print("     !!!!!!!!!! Provide a device name to connect with -d option !!!!!!!!!!")
        return False
    return True


def tool_arg_available(args, do_print):
    """Is the tool argument available"""
    if args.tool == None:
        if do_print:
            print("     !!!!!!!!!! Provide a tool name to connect with -t option !!!!!!!!!!")
        return False
    else:
        args.tool = args.tool.lower()
    return True


def tool_support_ptg(args):
    """Does the tool support PTG"""
    if args.tool == 'pk4' or args.tool == 'pk5':
        return True
    else:
        return False

def device_ptg_path_available(args):
    """Is the device pack path available"""
    if args.device_ptg_path == None:
        return False
    return True


def setup_device(tools, device_handle, com, ptg_device_path=None):
    """Sets up the objects"""
    commands = Commands(tools, device_handle, com)
    main_controller = Maincontroller()
    main_controller.set_commands(commands)
    if ptg_device_path == None:
        device_handle.set_ptgdata_player(PtgDataPlayer(device_handle.get_device(),main_controller))
    else:
        device_handle.set_ptgdata_player(PtgDataPlayer(device_handle.get_device(),main_controller,ptg_device_path))
    main_controller.createProgrammer()
    main_controller.programmer.setCommands(commands)
    main_controller.programmer.setDevInfo(main_controller.devInfo)
    main_controller.programmer.setPowerInfo(main_controller.PowerInfo)
    main_controller.programmer.setToolInfo(main_controller.ToolInfo)
    main_controller.programmer.setProgramExec(main_controller.getProgramExec())
    return main_controller

class PyIcdScriptPlayground:
    """Creates the object to be used for Python REPL debugging"""
    def __init__(self, tool, serial_number=None, use_scripts_xml=None, ptg_device_path=None):
        self.mchp_tools = microchipDebugTools()
        self.tools = UsbComms(self.mchp_tools, tool)
        self.fw_commands = firmware_commands(self.tools, tool, serial_number)
        self.fw_commands.get_firmware_info()
        self.com = ICD4CommsUsb(self.tools)
        self.device_handle = DeviceHandler('GENERIC_MIPS')
        if use_scripts_xml:
            self.device_handle.find_tool_packs(tool, True)
        self.commands = Commands(self.tools, self.device_handle, self.com)

    def __del__(self):
        #self.main_controller.PowerInfo.setShutDownSystem(True)
        #self.main_controller.programmer.setPowerInfo(self.main_controller.PowerInfo)
        if self.fw_commands is not None:
            #self.fw_commands.software_reset()
            pass

    def get_command_object(self):
        """Returns the command object"""
        return self.commands

    def get_fw_command_object(self):
        """Returns the firmware command object"""
        return self.fw_commands
    
    def write_usb_command(self, command):
        """Writes commands to the usb device"""
        self.tools.write_command(command)
    
    def read_usb_command(self, length):
        """Reads from the usb device"""
        read = self.tools.read_command(1024)
        return read


class PyIcdScriptCli:
    """Creates the object to be used for Python REPL debugging"""
    def __init__(self, tool, device, serial_number=None, use_scripts_xml=None, ptg_device_path=None):
        self.mchp_tools = microchipDebugTools()
        self.tools = UsbComms(self.mchp_tools, tool)
        self.fw_commands = firmware_commands(self.tools, tool, serial_number)
        self.fw_commands.get_firmware_info()
        self.com = ICD4CommsUsb(self.tools)
        self.device_handle = DeviceHandler(device)
        if use_scripts_xml:
            self.device_handle.find_tool_packs(tool, True)
        self.main_controller = setup_device(self.tools, self.device_handle, self.com, ptg_device_path)
        self.commands = self.main_controller.get_commands()
        self.ptg_commands = ProgrammerToGoCommands(self.tools, tool, self.commands)

    def __del__(self):
        #self.main_controller.PowerInfo.setShutDownSystem(True)
        #self.main_controller.programmer.setPowerInfo(self.main_controller.PowerInfo)
        if self.fw_commands is not None:
            #self.fw_commands.software_reset()
            pass

    def get_command_object(self):
        """Returns the command object"""
        return self.commands

    def get_fw_command_object(self):
        """Returns the firmware command object"""
        return self.fw_commands


class PyIcdScript:
    """Class taking CLI arguments to perform actions"""
    def __init__(self, args):
        print("*****************************************************")
        # Initialize Microchip tool information
        self.args = args
        self.mchp_tools = microchipDebugTools()
        self.tools = None
        self.fw_commands = None
        # Lets check the USB interface for microchip tools
        if tool_arg_available(args, False):
            self.tools = UsbComms(self.mchp_tools,args.tool)
        else:
            self.tools = UsbComms(self.mchp_tools)

        self.device_handle = None
        if tool_arg_available(args, True):
            self.fw_commands = firmware_commands(self.tools,args.tool,args.serialnumber)
            self.fw_commands.get_firmware_info()

        if device_arg_available(args, False):
            self.device_handle = DeviceHandler(args.device, args.packpath)
            if tool_arg_available(args, False):
                if hasattr(args, 'use_tool_pack'):
                    self.device_handle.find_tool_packs(args.tool, hasattr(args, 'use_tool_pack'))
                elif hasattr(args, 'scriptspath'):
                    self.device_handle.decode_script_path(args.scriptspath)

        if device_ptg_path_available(args):
            self.ptg_device_path = args.device_ptg_path
        else:
            self.ptg_device_path = None
        self.com = ICD4CommsUsb(self.tools)
    def __del__(self):
        if self.fw_commands is not None:
            #self.fw_commands.software_reset()
            pass
    def args_action(self,args):
        """args_action performs actions"""
        if args.action == 'search-tools':
            self.tools.search_tools()
        elif args.action == 'ping':
            if not device_arg_available(args, True):
                return 
            if not tool_arg_available(args, False):
                return
            main_controller = setup_device(self.tools, self.device_handle, self.com, self.ptg_device_path)
            main_controller.programmer.getTargetID()
            main_controller.PowerInfo.setShutDownSystem(True)
            main_controller.programmer.setPowerInfo(main_controller.PowerInfo)
        elif args.action == 'erase':
            if not device_arg_available(args, True):
                return
            if not tool_arg_available(args, False):
                return
            main_controller = setup_device(self.tools, self.device_handle, self.com, self.ptg_device_path)
            main_controller.programmer.getTargetID()
            print("Erasing....")
            main_controller.programmer.erase()
            print("Erase Successful")
            main_controller.PowerInfo.setShutDownSystem(True)
            main_controller.programmer.setPowerInfo(main_controller.PowerInfo)
        elif args.action == 'read':
            if not device_arg_available(args, True):
                return
            if not tool_arg_available(args, False):
                return
            main_controller = setup_device(self.tools, self.device_handle, self.com, self.ptg_device_path)
            main_controller.programmer.getTargetID()
            operations = self.device_handle.get_operations()
            main_controller.read(operations)
            main_controller.PowerInfo.setShutDownSystem(True)
            main_controller.programmer.setPowerInfo(main_controller.PowerInfo)
        elif args.action == 'ptg-mode-on':
            if not tool_arg_available(args, False):
                return
            if not tool_support_ptg(args):
                print("Tool does not support ptg mode")
            commands = Commands(self.tools,self.device_handle,self.com)
            ptg_commands = ProgrammerToGoCommands(self.tools, args.tool, commands)
            ptg_commands.enabledPTG(True)

        elif args.action == 'ptg-mode-off':
            if not tool_arg_available(args, False):
                return
            if not tool_support_ptg(args):
                print("Tool does not support ptg mode")
            commands = Commands(self.tools, self.device_handle, self.com)
            ptg_commands = ProgrammerToGoCommands(self.tools, args.tool, commands)
            ptg_commands.enabledPTG(False)
        elif args.action == 'do-ptg':
            if not tool_arg_available(args, False):
                return
            if not tool_support_ptg(args):
                print("Tool does not support ptg mode")
            commands = Commands(self.tools, self.device_handle, self.com)
            ptg_commands = ProgrammerToGoCommands(self.tools, args.tool, commands)
            ptg_commands.runPTG()
        elif args.action == 'copy-image':
            if not device_arg_available(args, True):
                return
            if not tool_arg_available(args, False):
                return
            main_controller = setup_device(self.tools, self.device_handle, self.com, self.ptg_device_path)
            main_controller.programmer.getTargetID()
            operations = self.device_handle.get_operations()
            operations_filled = main_controller.copy(operations)
            self.device_handle.create_ptg_directory(operations_filled)
            main_controller.PowerInfo.setShutDownSystem(True)
            main_controller.programmer.setPowerInfo(main_controller.PowerInfo)
        elif args.action == 'tool-reset':
            if not tool_arg_available(args, False):
                return
            commands = Commands(self.tools, self.device_handle, self.com)
            print("Tool Reset Command sent....")
            self.fw_commands.software_reset()