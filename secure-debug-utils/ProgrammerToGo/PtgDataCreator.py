import os, shutil
import crcmod
import binascii
from ProgrammerToGo.OperationInfo import ArmM7TransferInfo
from ProgrammerToGo.OperationInfo import AVRConfigTransferInfo


class PtgDataCreator():
    """Class helps in creating a new ptg image directory"""
    def __init__(self, device, ptgdata_file_directory_location, ptgdata_template_file_path, device_info):
        self.device_name = device
        self.device_info = device_info
        self.ptgdata_template_file_path = ptgdata_template_file_path
        self.ptgdata_file_directory_location = ptgdata_file_directory_location
        self.ptgdata_image_directory_for_created_image = None
        self.ptgdata_file_name = "ptgdata"
        self.CONFIG_IN_PROGRAM = 0x1

    def handle_write_programmer_type(self, programmer_type, transfer, datafile, filename):
        """Based on the programmer type create the new data file contents for operationInfos and transferInfos"""
        if programmer_type in ['PIC32MZ', 'PIC32MX_JTAG_ONLY', 'PIC32MX_SSM', 'PIC32MZ']:
            datafile += "t = Tinfo()\n"
            datafile += "t.start = 0x{:x}\n".format(transfer.start)
            datafile += "t.end = 0x{:x}\n".format(transfer.end)
            datafile += "t.data = \"{}\"\n".format(filename)
            datafile += "t.type = \"{}\"\n".format(transfer.type)
            datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
            if (self.is_program_memory(transfer)):
                datafile += "t.crc = 0x{:x}\n".format(self.add_crc_to_transfer(transfer))
        elif programmer_type in ['DSPIC33FJ', 'PIC24FJ', 'DSPIC30F', 'DSPIC30F_SMPS', 'DSPIC33EP']:
            datafile += "t = Tinfo()\n"
            datafile += "t.start = 0x{:x}\n".format(transfer.start)
            datafile += "t.end = 0x{:x}\n".format(transfer.end)
            datafile += "t.data = \"{}\"\n".format(filename)
            datafile += "t.type = \"{}\"\n".format(transfer.type)
            datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
            if (self.is_program_memory(transfer)):
                datafile += "t.crc = 0x{:x}\n".format( self.add_crc_to_transfer(transfer))
        elif programmer_type in ['NVMCTRL_U2409', 'NVMCTRL_U2409_PIC32CX_BZ2', 'EFC_6450', 'NVMCTRL_U2207']:
            if (self.is_config_memory(transfer) and isinstance(transfer, ArmM7TransferInfo)):
                datafile += "t = ArmM7TransferInfo()\n"
                datafile += "t.setConfigBitType({})\n".format(transfer.getConfigBitType())
                datafile += "t.start = 0x{:x}\n".format(transfer.start)
                datafile += "t.end = 0x{:x}\n".format( transfer.end)
                datafile += "t.data = {}\n".format([hex(data) for data in transfer.data]).replace('\'', '')
                datafile += "t.mask = {}\n".format([hex(data) for data in transfer.mask]).replace('\'', '')
                datafile += "t.type = \"{}\"\n".format(transfer.type)
            else:
                datafile += "t = Tinfo()\n"
                datafile += "t.start = 0x{:x}\n".format(transfer.start)
                datafile += "t.end = 0x{:x}\n".format(transfer.end)
                datafile += "t.data = \"{}\"\n".format(filename)
                datafile += "t.type = \"{}\"\n".format(transfer.type)
                datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
        elif programmer_type == 'AVR':
            if (self.is_config_memory(transfer) and isinstance(transfer, AVRConfigTransferInfo)):
                datafile += "t = AVRConfigTransferInfo()\n"
                datafile += "t.setConfigBitType(\"{}\")\n".format(transfer.getConfigBitType())
                datafile += "t.start = 0x{:x}\n".format(transfer.start)
                datafile += "t.end = 0x{:x}\n".format(transfer.end)
                datafile += "t.data = \"{}\"\n".format(filename)
                datafile += "t.type = \"{}\"\n".format(transfer.type)
                datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
            else:
                datafile += "t = Tinfo()\n"
                datafile += "t.start = 0x{:x}\n".format(transfer.start)
                datafile += "t.end = 0x{:x}\n".format(transfer.end)
                datafile += "t.data = \"{}\"\n".format(filename)
                datafile += "t.type = \"{}\"\n".format(transfer.type)
                datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
        else:
            datafile += "t = Tinfo()\n"
            datafile += "t.start = 0x{:x}\n".format(transfer.start)
            datafile += "t.end = 0x{:x}\n".format(transfer.end)
            datafile += "t.data = \"{}\"\n".format(filename)
            datafile += "t.type = \"{}\"\n".format(transfer.type)
            datafile += "t.mask = 0x{:x}\n".format(transfer.mask)
        self.write_transfer_to_file(filename, transfer)
        return datafile

    def write_transfer_to_file(self, filename, transfer):
        """Write the transfer.data to a file"""
        if transfer.data is not None and (not isinstance(transfer.data, list)):
            with open(os.path.join(self.ptgdata_image_directory_for_created_image, filename), 'wb') as data:
                data.write(transfer.data)
        elif (isinstance(transfer.data, list)):
            pass
        else:
            print("Transfer data missing: type: {} start addr: 0x{:x}".format(transfer.type, transfer.start))

    def handle_operation_infos(self, operations):
        """Handle operation Info structure passed to create the new ptgdata file contents"""
        datafile = ""
        opcount = 0
        programmer_type = self.device_info.getProgrammerType()
        for op in operations:
            if op.opType == 'read':
                datafile = datafile + "######################## Operation Info ########################\n"
                # datafile += "o = Opinfo(\"{}\",0x{:x})\r\n".format('write', op.GetFlags())
                datafile += "o = Opinfo(\"{}\",0x0)\n".format('write')
                for index, transfer in enumerate(op.tInfo):
                    filename = "{}_{}_st_0x{:x}_op{}_{}.dat".format(op.opType, transfer.type, transfer.start, opcount, index)
                    datafile = self.handle_write_programmer_type(programmer_type, transfer, datafile, filename)
                    datafile += "o.addTI(t)\n"
                datafile += "oi.append(o)\n"
        opcount = opcount + 1
        return datafile

    def add_erase_operation(self):
        """Add the erase operation lines signifying a ptg erase operation into the ptgdata file"""
        data = "######################## Operation Info ########################\n"
        data += "o = Opinfo(\"erase\",0x0)\n"
        data += "oi.append(o)\n"
        return data

    def add_release_from_reset_operation(self):
        """Add the release_from_reset_operation operation lines signifying a ptg release_from_reset_operation operation into the ptgdata file"""
        data = "######################## Operation Info ########################\n"
        data += "o = Opinfo(\"releasefromreset\",0x0)\n"
        data += "oi.append(o)\n"
        return data

    def add_hold_in_reset_operation(self):
        """Add the add_hold_in_reset_operation operation lines signifying a ptg add_hold_in_reset_operation operation into the ptgdata file"""
        data = "######################## Operation Info ########################\n"
        data += "o = Opinfo(\"holdinreset\",0x0)\n"
        data += "oi.append(o)\n"
        return data

    def create_ptg_directory(self, operations):
        """Create the new ptg directory based on the operations received and the existing ptg directory from the read template"""
        cwd = os.getcwd()
        self.ptgdata_image_directory_for_created_image = os.path.join(cwd, self.device_name.upper())
        if not os.path.isdir(self.ptgdata_image_directory_for_created_image):
            os.mkdir(self.ptgdata_image_directory_for_created_image)
        files = os.listdir(self.ptgdata_file_directory_location)
        for fname in files:
            # copying the files to the 
            # destination directory
            shutil.copy2(os.path.join(self.ptgdata_file_directory_location, fname), self.ptgdata_image_directory_for_created_image)
        self.create_ptgdata_file(operations, os.path.join(self.ptgdata_image_directory_for_created_image, self.ptgdata_file_name))
        print("\r\nCreated new ptg write image here : " + self.ptgdata_image_directory_for_created_image)
        return self.ptgdata_image_directory_for_created_image

    def create_ptgdata_file(self, operations, file_path):
        """Create the new ptg file based on the operations received and the existing ptg file from the read template"""
        with open(self.ptgdata_template_file_path, 'r') as file:
            content = file.read()
        # Find the index of the first occurrence of "######################## Operation Info ########################"
        index1 = content.find("######################## Operation Info ########################")
        index2 = content.find("######################## Scripts ########################")
        # Extract the content until the first operation info
        extracted_content = content[:index1]
        # Write the extracted content to a new file
        with open(file_path, 'w') as file:
            file.write(extracted_content)
        extracted_content = content[index2:]
        with open(file_path, 'a') as file:
            file.write(extracted_content)
        data = self.add_erase_operation()
        data = data + self.handle_operation_infos(operations)
        with open(file_path, 'a') as file:
            file.write(data)

    def is_program_memory(self, transfer):
        """Is the transfer type program memory?"""
        if transfer.type == "BootFlash" or transfer.type == "Pgm" or transfer.type == "DataFlash" or transfer.type == "Calibration":
            return True
        return False

    def is_config_memory(self, transfer):
        """Is the transfer type config memory?"""
        if transfer.type == "Cfg":
            return True
        return False

    def add_crc_to_transfer(self, transfer):
        """Add crc to the transfer received"""
        if transfer.type == "Pgm" and (transfer.mask & self.CONFIG_IN_PROGRAM == 0):
            return self.crc16(transfer.data)
        return 0

    def crc16(self, data):
        return self.CRC16_Calculate(0, data, len(data))


    def CRC16_Calculate(self, from_index, buffer, length):
        INITIAL_REMAINDER = 0xFFFF
        crc_table = [
            0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7, 0x8108,
            0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF, 0x1231, 0x0210, 0x3273,
            0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6, 0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD,
            0xC39C, 0xF3FF, 0xE3DE, 0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4,
            0x5485, 0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D, 0x3653,
            0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4, 0xB75B, 0xA77A, 0x9719,
            0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC, 0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840,
            0x1861, 0x2802, 0x3823, 0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A,
            0xB92B, 0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12, 0xDBFD,
            0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A, 0x6CA6, 0x7C87, 0x4CE4,
            0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41, 0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A,
            0xBD0B, 0x8D68, 0x9D49, 0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51,
            0x0E70, 0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78, 0x9188,
            0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F, 0x1080, 0x00A1, 0x30C2,
            0x20E3, 0x5004, 0x4025, 0x7046, 0x6067, 0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D,
            0xD31C, 0xE37F, 0xF35E, 0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277,
            0x7256, 0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D, 0x34E2,
            0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405, 0xA7DB, 0xB7FA, 0x8799,
            0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C, 0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657,
            0x7676, 0x4615, 0x5634, 0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A,
            0xA9AB, 0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3, 0xCB7D,
            0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A, 0x4A75, 0x5A54, 0x6A37,
            0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92, 0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA,
            0xAD8B, 0x9DE8, 0x8DC9, 0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0,
            0x0CC1, 0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8, 0x6E17,
            0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
        ]

        remainder = INITIAL_REMAINDER

        # ensure 32bits
        if from_index + length > len(buffer):
            raise Exception("RI4EnumExceptions.IncorrectParameterValue")
        elif length % 4 != 0 or from_index % 4 != 0:
            raise Exception("IncorrectParameterValue")
        else:
            for index in range(from_index, from_index + length):
                data = buffer[index]
                # Now calculate the CRC with the last data
                cbyte = (0xff & (data ^ (remainder >> 8)))
                test = crc_table[cbyte] & 0xFFFF
                remainder = 0xFFFF & (test ^ (remainder << 8))

        return remainder
