#import xml.etree.ElementTree as ET
import lxml.etree as ET

import time



class ScriptInfo():
    def __init__(self, device, toolpack_script_path=None):
        self.device = device
        self.scripts = None
        self.script_version = None
        self.toolpack_script_path = toolpack_script_path
    def decode_script(self):
        if self.toolpack_script_path == None:
            raise Exception("tool pack script location not found")
        try:
            script_file = open(self.toolpack_script_path, "r")
        except:
            raise Exception("Unable to open scripts.xml")
        xml_code = script_file.read()
        
        root = ET.fromstring(xml_code)
        # Extract the script bytes by function and processor
        script_bytes = {}
        for script in root.findall("script"):
            function = script.find("function").text
            processor = script.find("processor").text
            if(processor.lower() != self.device.lower()):
                continue
            bytes_list = [
                int(byte.text, 16) for byte in script.find("scrbytes").iter("byte")
            ]
            if processor not in script_bytes:
                script_bytes[processor] = {}
            if function not in script_bytes[processor]:
                script_bytes[processor][function] = bytearray(bytes_list)
            else:
                script_bytes[processor][function] += bytearray(bytes_list)
        # Print the script bytes by processor and function
        device_scripts = {}
        for processor in script_bytes:
            for function, bytes in script_bytes[processor].items():
                scripts = {function : bytes}
                device_scripts.update(scripts)
        if len(device_scripts) == 0:
            raise Exception("%s device not found on scripts" % self.device)
        self.scripts = device_scripts