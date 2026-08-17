from usbcommunication.UsbTool import UsbTool
from usbcommunication.microchiptool import microchipDebugTools
import sys
import platform
try:
    import usb.core
    import libusb_package
except ImportError:
    MSG = "This transport class requires https://github.com/pyusb/pyusb:\r\n"
    raise ImportError(MSG)

backend = libusb_package.get_libusb1_backend()

class UsbComms(object):
    def __init__(self, microchiptools, tool= None):
        self.devices = []
        self.device = None
        self.requested_tool = tool
        self.microchiptools = microchiptools
        self.detect_devices()
        self.connected = False
        self.connected_tool = None
    def __del__(self):
        # Make sure we always disconnect the HID connection
        self.disconnect()
        pass

    def detect_devices(self):
        devices = usb.core.find(find_all=True, backend=backend)
        for device in devices:
            if device.idVendor in self.microchiptools.vid_list :
                if self.microchiptools.is_gen4_tool(device.idProduct) == None:
                    continue
            if self.requested_tool != None:
                if device.idProduct != self.microchiptools.gen4_tool_pid(self.requested_tool):
                    continue
            in_use = False
            try:
                if platform.system() != 'Linux':
                    device.set_configuration()
            except:
                in_use = True
            detected_device = UsbTool(device,self.microchiptools.is_gen4_tool(device.idProduct),in_use)
            detected_device.packet_size = 1024
            self.devices.append(detected_device)
            device._langids = (1033,)
        return len(self.devices)
    def search_tools(self):
        found = False
        print("Found following microchip development tools:")
        print("*****************************************************")
        for device in self.devices:
            if self.microchiptools.is_gen4_tool(device.get_product_id()):
                if (not device.in_use):
                    print("     Tool found %5s Serial Number %s" % (device.short_product_name.upper(),(device.serial_number.upper())))
                else:
                    print("     Tool found %5s !!!!!!!Tool is busy!!!!!!!" % (device.short_product_name.upper()))
                found = True
        if not found:
            print("           No supported microchip development tools found")
    
    

    def connect(self, product, serial_number=None):
        if self.connected:
            return True

        device_count = len(self.devices)
        if device_count == 0:
            print("No supported microchip development tools found")
            raise Exception("No supported microchip development tools found")

        matching_devices = self.get_matching_tools(product=product,serial_number=serial_number)
        number_of_matching_devices = len(matching_devices)

        # Did we find exactly 1 tool?
        if number_of_matching_devices != 1:
            log_str = "Found {:d} tools matching the filter serial = \"{}\" and product = \"{}\""
            print(log_str.format(number_of_matching_devices, serial_number, product))
            if number_of_matching_devices > 1:
                print("Too many products found. Please specify one of the following with -s and serial number:")
                for device in self.devices:
                    if not device.usb_in_use():
                        print(" > {:s} {:s}".format(device.product_string,
                                                            device.serial_number))
                    else:
                        print(product," : Tool in use\n")
                raise Exception("Too many products found. Please specify one")
            return False
        else:
            if matching_devices[0].usb_in_use():
                print(product," : Tool is in use/busy\n")
                sys.exit()
        # At this point we have identified a single usb device to which we want to connect
        self.device = matching_devices[0]
        print("*****************************************************")
        print("Connecting to %s Serial number %s " % (self.device.product_string,self.device.serial_number))
        self.connected = True
        self.connected_tool = self.device
        return True
    def write(self, ep, data,timeout):
        if not self.connected:
            raise Exception("No tool connected")
        num_bytes_written = 0
        try:
            num_bytes_written = self.device.devObj.write(ep, data, timeout)
        except usb.core.USBError as e:
            print (e.args)
        return num_bytes_written
    def read(self, ep, size, timeout):
        try:
            data = self.device.devObj.read(ep, size, timeout)
        except usb.core.USBError as e:
            print ("Error reading response: {}".format(e.args))
            return None
        return data
    def write_command(self,data):
        return self.write(self.microchiptools.command_out_ep,data,self.microchiptools.timeout)
    def write_command_with_timeout(self,data,timeout):
        return self.write(self.microchiptools.command_out_ep,data,timeout)
    def read_command(self, size):
        return self.read(self.microchiptools.command_in_ep, size,self.microchiptools.timeout)
    def read_command_with_timeout(self, size,timeout):
        return self.read(self.microchiptools.command_in_ep, size,timeout)
    def flush(self):
        pass
    def read_data(self,size,timeout = None):
        if timeout == None:
            res = self.read(self.microchiptools.data_in_ep,size,self.microchiptools.timeout)
        else:
            res = self.read(self.microchiptools.data_in_ep,size,timeout)
        return res
    def write_data(self,data,timeout = None):
        if timeout == None:
            res = self.write(self.microchiptools.data_out_ep,data,self.microchiptools.timeout)
        else:
            res = self.write(self.microchiptools.data_out_ep,data,timeout)
        return res
    def disconnect(self):
        if self.connected:
            self.connected = False

    def get_report_size(self):
        """
        Get the packet size in bytes

        :return: bytes per packet/report
        """
        return self.device.packet_size

    def get_matching_tools(self, product,serial_number=None):
        match_tools = []
        for device in self.devices:
            if (product == device.short_product_name):
                try:
                    if (serial_number is not None):
                        if device.serial_number == serial_number:
                            match_tools.append(device)
                    else:
                        match_tools.append(device)
                except:
                    pass
        return match_tools