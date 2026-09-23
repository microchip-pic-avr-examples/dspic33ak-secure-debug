import sys
import subprocess

def install(package):
    subprocess.run(
        [sys.executable, "-m", "pip", "install", package],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=True
    )

required_packages = {
    "cryptography": "cryptography",
    "pyusb": "usb",
    "libusb-package": "libusb_package",
    "lxml": "lxml"
}

for pip_name, import_name in required_packages.items():
    try:
        __import__(import_name)
    except ImportError:
        install(pip_name)

from pyicdscript import *
import time
import struct
from crypto import Crypto
import os
import argparse

def parse_arguments():
    parser = argparse.ArgumentParser(
        description="secure-debug-utils Authentication tool"
    )

    parser.add_argument(
        "-t",
        "--tool",
        required=True,
        choices=["PICkit5", "PICkit4", "PKOB4", "ICD5"],
        help="Debugger tool name"
    )

    parser.add_argument(
        "-d",
        "--device",
        required=True,
        help="Target device name"
    )

    parser.add_argument(
        "-k",
        "--privateKeyPath",
        required=True,
        default="private_key.pem",
        help="Path to private key PEM file"
    )

    parser.add_argument(
        "--ptgDevicePath",
        required=False,
        default=None,
        help="Optional PTG device template path"
    )

    return parser.parse_args()

#################################################################
# Supported Scripts
###### EnterTMOD_LV
###### ExitTMOD
###### GetDeviceID
###### ReadProgmem
###### ReadProgmemWords
###### EraseProgmemRange
###### EraseTestmemRange
###### WriteProgmem
###### WriteProgmemWords
###### ReadConfigmem
###### SetSpeedFromDevice
###### GetVersionDE
###### ReadRAM
###### ReadProgmemDE
###### WriteProgmemDE
#################################################################


INVALID_KEY_CODE = 0x55
AUTHENTICATION_SUCCESSFUL_CODE = 0xAB
DEBUG = False
PUBLIC_KEY_PEM = "public_key.pem"
RANDOM_NUMBER_SIZE_IN_BYTES = 260
RANDOM_NUMBER_SIZE_IN_4BYTES = 65;
DEBUGGER_TOOL_MAP = {
    "PICkit5": "pk5",
    "PICkit4": "pk4",
    "PKOB4": "pkob4",
    "ICD5": "icd5",
}

class icd_cmd():
    def __init__(self, debugger_tool_name, device_name, private_key_pem="private_key.pem", ptg_device_path=None):
        self.inTMOD = False
        self.private_key_pem = private_key_pem
        script_dir = "\\".join(os.path.dirname(os.path.abspath(__file__)).split("\\"))
        if ptg_device_path is None:
            ptg_device_path = os.path.join(script_dir, 'devices', 'templates', 'ptg_templates')
        py = PyIcdScriptCli(DEBUGGER_TOOL_MAP.get(debugger_tool_name), device_name, ptg_device_path=ptg_device_path)

        
        self.cmd = py.get_command_object()
        print ("\n\n\n******************** STARTING PY-ICD PROGRAM *******************************")
        print ("Scripts Supported :: ", self.cmd.get_scripts())

    def readMemory(self, address, numWords):
        if not(self.inTMOD):
            self.enterTMOD1()
        count = 0
        ret_lst = []
        while(numWords - count):
            res = self.cmd.runScriptWithUpload("ReadProgmem", 4, [address + 4*count, 4])
            bytes_data = bytearray(res.tobytes())
            bytes_data.reverse()
            word_data = hex(int(bytes_data.hex(), 16))
            ret_lst.append(word_data)
            count += 1
        print ("Read memory(", hex(address),") = ", ret_lst)
        return (ret_lst)

    def writeMemory(self, address, data_in):
        length = 4*len(data_in)
        hex_string = ""
        for each_elem in data_in:
            hex_string = "{:08x}".format(each_elem) + hex_string
        data = bytearray(bytes.fromhex(hex_string))
        data.reverse()
        rowSizeInBytes = 512
        rows = (length // rowSizeInBytes) * rowSizeInBytes
        rem = length - rows
        if (rows > 0):
            self.cmd.runScriptWithDownload("WriteProgmem", data, [address, length])
        if (rem > 0):
            rembuf = data
            if rows > 0:
                rembuf = data[rows:]
            padding_size = 16 - (len(rembuf) % 16)
            rembuf = rembuf + bytearray(padding_size)
            self.cmd.runScriptWithDownload("WriteProgmemWords", rembuf, [address + rows, len(rembuf)])
        print("Write memory(", hex(address), ") = ", data, " :: len(data) = ", len(data))
        self.exitTMOD()
        self.enterTMOD1()


    def enterTMOD1(self):
        print ("Entering TMOD.................")
        self.cmd.runScript("EnterTMOD_LV")
        self.inTMOD = True

    def enterSecureDebugServiceMode(self):
        self.inTMOD = True
        EnterSecureDebugServiceMode = b'\xb1\xb2\x00\x94\x01\x00\xb0\xa0\x01\x00\xb1\xa0\xe8\x03\xb4\xb2\xc2\x12\x4a\xa0\xf4\x01\xb0\xa0\xf4\x01\xb5$\x00\x00\x00\x00\xb4\x00\x10\x80\x00'
        self.sendCustomCommand(EnterSecureDebugServiceMode)

    def exitTMOD(self):
        self.cmd.runScript("ExitTMOD")
        self.inTMOD = False
        self.release_from_reset()

    def getDeviceID(self):
        if not(self.inTMOD):
            self.enterTMOD1()
        self.cmd.runScript("GetDeviceID")
        devID = self.cmd.getLastResult().getData()
        devID.reverse()
        return hex(int(devID.hex(),16))

    # address of page erase.
    # range in number of pages.
    def pageErase(self, address, range):
        print ("Erasing Page : ", hex(address))
        if not(self.inTMOD):
            self.enterTMOD1()
        range = range*0x1000
        self.cmd.runScriptBasic("EraseProgmemRange", -1, [address, range])
        self.exitTMOD()
        self.enterTMOD1()
        return

    def sendCustomCommand(self, val, TMOD_entry = True, print_flag = False):
        if not(self.inTMOD) and TMOD_entry:
            self.enterTMOD1()
        if isinstance(val, bytes):
            val = bytearray(val)
        if not isinstance(val, bytearray):
            try:
                if isinstance(val, int):
                    val = hex(val)
                val = hex(int(val, 16))
                val = val.replace("0x", "")
            except:
                print ("Command not a hex :(")
                return
            if print_flag:
                print(val, type(val))
            val = bytes.fromhex(val)
        if print_flag:
            print(val)
        self.cmd.runScript(val)


    def release_from_reset(self):
        self.sendCustomCommand(b'\x42\xb0', TMOD_entry=False)

    def hold_in_reset(self):
        self.sendCustomCommand(b'\xb1', TMOD_entry=False)

    def read_32b_from_line(self):
        cmd = b'\x95\x1E\x95\x20\x97'
        # \x95 = SET_UPLOAD
        # \x1E\x95 = EXTCMD(0x95) = READ_LITERAL_32
        # \x20 = 32 bits
        # \x97 = UPLOAD_RESULT_32
        self.sendCustomCommand(cmd, print_flag=False)
        raw = self.cmd.getLastResult().getData()
        self.sendCustomCommand(b'\x96', print_flag=False)
        raw_bytes = bytes(raw)[::-1]
        # On a failed/invalid auth the device stops driving the line, so the
        # read can come back empty. int('', 16) would raise ValueError, so
        # treat "no data" as 0x0 instead of crashing.
        if not raw_bytes:
            return "0x0"
        return hex(int(raw_bytes.hex(), 16))


    # Sends 32-bit data to the device via ICD.
    def send(self, data):
        dataToBeValidated = hex(data)
        intData = int(dataToBeValidated, 16)
        msb = (intData >> 24) & 0xFF
        result = 0
        for i in range(0,4):
            val = 0xFF & (data >> 8*i)
            nibb_reverse = 0
            for j in range(0,8):
                nibb_reverse |= (((val >> j) & 0x1) << (7 - j))
            result |= (nibb_reverse << 8*i)
            hex_str = f"{result:x}"
            if len(hex_str) % 2 != 0:
                hex_str = "0" + hex_str
            payload = bytearray.fromhex(hex_str)
        if msb == 0 :
            payload = bytearray([0x00]) + payload
        self.sendCustomCommand(bytearray([0xB4]) + payload)

    def main(self):
        # print("Device ID = ", self.getDeviceID())

        ## SecureDebugServiceMode entry
        self.enterSecureDebugServiceMode()

        time.sleep(1)
        key = input("Press Y/y to continue or any other key to cancel for Authentication\n")
        ascii_value = ord(key)
        hex_val = hex(ascii_value)
        if hex_val == "0x59" or hex_val == "0x79":
            print("Entering Secure Debug Service Mode")
            try:
                self.send(int(hex_val, 16))
            except:
                print ("Entered key is not a valid hex value")
        else:
            #Exit the system
            sys.exit(1)

        #Wait....
        time.sleep(1)
        print("Receiving Acknowledgement...")
        arr = []

        while True :
            microseconds = 100
            #Adding 10ms of delay to match the speed
            time.sleep(microseconds / 10000.0)
            spiLineData = self.read_32b_from_line()
            #Number of 4 Bytes data to be recived is 65, i,e 4*65 = 260 Bytes of Data
            if(len(arr) >= RANDOM_NUMBER_SIZE_IN_4BYTES):
                break
            arr.append(spiLineData)
        if DEBUG:
            print(*arr, sep="\n")
        random_blob = b''.join(struct.pack('>I', int(word,16)) for word in arr)   # < = little-endian
        assert len(random_blob) == RANDOM_NUMBER_SIZE_IN_BYTES

        assert len(random_blob) == RANDOM_NUMBER_SIZE_IN_BYTES, f"Expected 256 bytes, got {len(random_blob)}"
        
        print("Recieved Data Succesfully...")
        
        #Sign the data
        try:
            signature = Crypto.sign(random_blob, self.private_key_pem)
            print("Signing Success...")
        except Exception as e:
            print("Signing failed:", e)
            sys.exit(1)

        # Verify the signature against the public key only when debug mode is
        # enabled. This is purely diagnostic and never gates the send below.
        if DEBUG:
            try:
                # is_valid = Crypto.verify_signature_with_public_key(random_blob, signature, PUBLIC_KEY_PEM)
                is_valid = Crypto.verify(random_blob, signature, PUBLIC_KEY_PEM)
                print("Verification:", "SUCCESS" if is_valid else "FAILED")
            except Exception as e:
                print("Verification error:", e)

        try:
            result = []
            print("Signature Length in Bytes",len(signature))
            for i in range(0, len(signature), 4):
                chunk = signature[i:i+4]
                # Convert to 32-bit int, big-endian
                value = int.from_bytes(chunk, 'big')
                # Format as 8-digit hex
                result.append(f"0x{value:08X}")

            for signData in result :
                if len(signData) % 2 != 0:
                    signData = "0" + signData
                while True :
                    time.sleep(0.001)
                    dataICD = self.read_32b_from_line();
                    if dataICD == "0xffffffff" :
                        break;
                # time.sleep(0.005)  # 5ms delay for target to switch SPI back to receive mode
                print("",signData);
                self.send(int(signData,16))
                time.sleep(0.001)

        except Exception as e:
            print("Signature send error:", e)

        time.sleep(2)
        # EnterTMODx = b'\xb1\xb2\x00\x94\x01\x00\xb0\xa0\x01\x00\xb1\xa0\xe8\x03\xb4\xb1\xc1\x12\x4a\xa0\xf4\x01\xb0\xa0\xf4\x01\xb5$\x00\x00\x00\x00\xb4\x00\x10\x80\x00'
        # self.sendCustomCommand(EnterTMODx)
        # self.exitTMOD()

        print ("**************************** END OF PROGRAM *****************************************")

if __name__ == "__main__":
    args = parse_arguments()

    if not os.path.exists(args.privateKeyPath):
        print(f"ERROR: Private key file not found: {args.privateKeyPath}")
        sys.exit(1)

    icd_cmd(
        debugger_tool_name=args.tool,
        device_name=args.device,
        private_key_pem = args.privateKeyPath,
        ptg_device_path=args.ptgDevicePath
    ).main()
    