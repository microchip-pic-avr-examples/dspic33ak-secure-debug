def IntToBuf(Num):
    buf = bytearray(4)
    buf[0] = (Num >> 0) & 0xff
    buf[1] = (Num >> 8) & 0xff
    buf[2] = (Num >> 16)  & 0xff
    buf[3] = (Num >> 24)  & 0xff
    return buf