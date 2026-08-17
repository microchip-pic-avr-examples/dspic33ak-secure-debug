class ProgramExec():
    def __init__(self, pe_addr, pe_len, pe_path):
        self.pe_len = pe_len
        self.pe_address = pe_addr
        self.pe_path = pe_path
        self.pe_buffer = None
        if pe_path is not None:
            self.pe_buffer = self.pe_buffer = self.getProgramExecBufferfromFile()

    def getProgramExecPath(self):
        """Get the path of the program exec file."""
        return self.pe_path

    def getProgramExecAddress(self):
        """Get the starting address of the program exec."""
        return self.pe_address

    def getProgramExecLength(self):
        """Get the length of the program exec."""
        return self.pe_len

    def getProgramExecBufferfromFile(self):
        """Read the program exec file into a buffer."""
        if self.pe_buffer is None:
            self.pe_buffer = bytearray(self.pe_len)
            with open(self.pe_path, 'rb') as f:
                f.readinto(self.pe_buffer)
                f.close()
        return self.pe_buffer