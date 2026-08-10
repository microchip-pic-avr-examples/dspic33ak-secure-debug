import os
import getpass
import re

class tool_pack_finder():
    def __init__(self, tool, tool_pack_location=None):
        self.tool_name = tool
        self.tool_pack_location = tool_pack_location
        self.directory = ".mchp_packs\Microchip"
        self.toolpack_names = {'icd4':"ICD4_TP",'icd5':"ICD5_TP",'pk4':"PICkit4_TP",'pk5':"PICkit5_TP",'pkob4':"PKOB4_TP",'ice4':"ICE4_TP",'snap':"Snap_TP"}
        self.toolpack_versions = None
        self.selected_toolpack = None
        self.selected_toolpack_version = None
        self.script_location = None
        self.script_version = None
        self.firmware_version = None
        self.fpga_version = None
        self.boot_version = None
    def find_toolpack(self):
        if self.tool_pack_location == None:
            # we need to find the tool packs from the default directory
            current_user = getpass.getuser()
            user_dir = os.path.expanduser("~" + current_user)
            folder_path = os.path.join(user_dir, self.directory)
            TP_path = os.path.join(folder_path,self.toolpack_names[self.tool_name])
            if os.path.exists(TP_path) and os.path.isdir(TP_path):
                self.toolpack_versions = sorted(next(os.walk(TP_path))[1])
                if len(self.toolpack_versions) == 0:
                    raise Exception("No supported toolpacks found in %s " % TP_path)
                self.selected_toolpack_version = self.toolpack_versions[len(self.toolpack_versions) - 1]
                self.selected_toolpack = os.path.join(TP_path,self.selected_toolpack_version)
                print("Toolpack Selected %s" % self.selected_toolpack)
                if os.path.exists(self.selected_toolpack) and os.path.isdir(self.selected_toolpack):
                    for root, dirs, files in os.walk(os.path.join(self.selected_toolpack,'firmware')):
                        for file in files:
                            if file.endswith(".jam"):
                                jam_file_path = (os.path.join(root, file))
                                self.find_versions(jam_file_path)
                self.print_versions()
            else:
                return False
        else:
            TP_path = os.path.join(self.tool_pack_location.replace("\"",""))
            if os.path.exists(TP_path) and os.path.isdir(TP_path):
                print("Toolpack folder exists")
                self.selected_toolpack_version = os.path.basename(TP_path)
                self.selected_toolpack = TP_path
                if os.path.exists(self.selected_toolpack) and os.path.isdir(self.selected_toolpack):
                    for root, dirs, files in os.walk(os.path.join(self.selected_toolpack,'firmware')):
                        for file in files:
                            if file.endswith(".jam"):
                                jam_file_path = (os.path.join(root, file))
                                self.find_versions(jam_file_path)
                self.print_versions()
            else:
                return False
        return True
    
    def find_versions(self,jam_file_path):
        jam_file = open(jam_file_path, 'r')
        Lines = jam_file.readlines()
        pattern_scripts = r"scripts\.xml,(\w{6})"
        pattern_boot = r"boot\.hex,(\w{6})"
        pattern_fpga = r"fpga\.hex,(\w{6})"
        pattern_app = r"app\.hex,(\w{6})"
        pattern_app1 = r"app1 (\w{6})"
        pattern_app2 = r"app2 (\w{6})"
        for line in Lines:
            matches = re.findall(pattern_scripts, line)
            if len(matches) > 0:
                matched_str = matches[0]
                self.script_version = matched_str[:2] + "." + matched_str[2:4] + "." + matched_str[4:]
            matches = re.findall(pattern_boot, line)
            if len(matches) > 0:
                matched_str = matches[0]
                self.boot_version = matched_str[:2] + "." + matched_str[2:4] + "." + matched_str[4:]
            matches = re.findall(pattern_fpga, line)
            if len(matches) > 0:
                matched_str = matches[0]
                self.fpga_version = matched_str[:2] + "." + matched_str[2:4] + "." + matched_str[4:]
            matches = re.findall(pattern_app, line)
            matches1 = re.findall(pattern_app1, line)
            if len(matches) > 0:
                matched_str = matches[0]
                self.firmware_version = matched_str[:2] + "." + matched_str[2:4] + "." + matched_str[4:]
            if len(matches1) > 0:
                self.firmware_version = matches1[0][:2] + "." + matches1[0][2:4] + "." + matches1[0][4:]
        jam_file.close()
    def print_versions(self):
        print("*****************************************************\r\n")
        print("Currently loaded versions:")
        if (self.firmware_version != None):
            print("Application version...........%s" % self.firmware_version)
        if (self.boot_version != None):
            print("Boot version..................%s" % self.boot_version)
        if (self.fpga_version != None):
            print("FPGA version..................%s" % self.fpga_version)
        if (self.script_version != None):
            print("Script version................%s" % self.script_version)
        if (self.selected_toolpack_version != None):
            print("Tool pack version ............%s" % self.selected_toolpack_version)
    def get_selected_toolpack_script_location(self):
        if self.selected_toolpack != None:
            if os.path.exists(os.path.join(self.selected_toolpack,'firmware/scripts.xml')):
                return os.path.join(self.selected_toolpack,'firmware/scripts.xml')
            else:
                raise Exception("scripts.xml not found in selected tool pack location : %s " % self.selected_toolpack)
        else:
            return None
    def get_selected_toolpack_tool_tool_file_location(self,tool):
        if tool == 'pkob4':
            toolFile = 'pk4.pk4'
        else:
            toolFile = tool+'.'+tool
        if self.selected_toolpack != None:
            if os.path.exists(os.path.join(self.selected_toolpack,'firmware/'+ toolFile)):
                return os.path.join(self.selected_toolpack,'firmware/'+ toolFile)
            else:
                raise Exception("tool file not found in selected tool pack location : %s " % self.selected_toolpack)
        else:
            return None