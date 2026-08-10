import lxml.etree as ET

class toolFileInfo():
    def __init__(self,tool,tool_file_location):
        """  This class takes care of the tool.tool file from the selected tool pack"""
        self.tool = tool
        self.tool_file_location = tool_file_location
        self.tree = None
    def decode_tool_tool_file(self,device_name):
        """  Decodes the tool.tool file from the selected tool pack"""
        if self.tree == None:
            tool_file = open(self.tool_file_location, "rb")
            xml_code = tool_file.read()
            self.tree  = ET.fromstring(xml_code)
        namespaces = self.tree.nsmap
        prefix = self.tree.prefix
        xpath_expression = f'/{prefix}:{prefix}/{prefix}:device[@{prefix}:name="{device_name}"]/{prefix}:basicinfo/@{prefix}:programmertype'
        programmer_type = self.tree.xpath(xpath_expression,namespaces=namespaces)
        if programmer_type:
            return programmer_type[0]
        return None
    
