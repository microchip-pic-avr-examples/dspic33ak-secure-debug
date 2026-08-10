

class UsbTool(object):
    def __init__(self, deviceObject,short_product_name,in_use):
        self.in_use = in_use
        self.interface_number = -1
        self.devObj = deviceObject
        self.firmware_version = ""
        self.device_vendor_id = ""
        self.device_name = ""
        self.packet_size = 1024
        self.fw_info = None
        self.short_product_name = short_product_name
        self.product_id = deviceObject.idProduct
        if not self.in_use:
            self.vendor_id = deviceObject.idVendor
            self.serial_number = deviceObject.serial_number
            self.product_string = deviceObject.product
            self.manufacturer_string = deviceObject.manufacturer

    def set_packet_size(self, packet_size):
        self.packet_size = packet_size

    def set_product_string(self, product_string):
        self.product_string = product_string
    def get_product_id(self):
        return self.product_id
    def set_fw_info(self, fw_info):
        self.firmware_version = fw_info
    def set_in_use(self,in_use):
        self.in_use = in_use
    def usb_in_use(self):
        return self.in_use