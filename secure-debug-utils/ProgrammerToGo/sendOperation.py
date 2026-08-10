# oi needs to be filled with operation info 
oi = []
# Fill the PE address on getting send operation for PE mem type
global pe_address
global pe_len
pe_address = 0
pe_len = 0
global preserve_EE
preserve_EE = None
global preserve_EE_file
preserve_EE_file = None

def SendOperation(programmer):
    global preserve_EE
    global preserve_EE_file
    # uninitialize g_mode_state
    programmer.g_mode_state = programmer.MODE_STATE_UNINIT
    programmer.getTargetID()
    for i in range(len(oi)):
        o = oi[i]
        programmer.setCurrentOperationMask(o.opMask)
        o.tInfo = programmer.optimizeTransferOrder(o.tInfo)
        print("Execute Op ", o.opType)
        if o.opType == "write":
            programmer.startProgrammingCycle(False)
            for j in range(len(o.tInfo)):
                verifyIt = False
                t = o.tInfo[j]
                print("Executing ", o.opType, t.type)
                if t.type == "Pgm" or t.type == "BootFlash" or t.type == "Calibration" or t.type == "DataFlash":
                    if(programmer.getrequiresSpecialWormHandlingForCodeProtect() and (t.type == 'Pgm') and (t.mask & programmer.CONFIG_IN_PROGRAM) != 0):
                        programmer.programAndVerifyWormMemory(t)
                        verifyIt = False
                    else:
                        programmer.programFlash(t)
                        verifyIt = True
                elif t.type == "Cfg":
                    programmer.programConfig(t)
                    verifyIt = True
                elif t.type == "EEData":
                    programmer.programEEData(t)
                    verifyIt = True
                elif t.type == "FlashData":
                    programmer.programFlashData(t)
                    verifyIt = True
                elif t.type == "UserID":
                    programmer.programUserIDs(t)
                    verifyIt = True
                elif t.type == "UserOTP":
                    programmer.programUserOTP(t)
                    verifyIt = True
                elif t.type == "FBoot":
                    programmer.programFBoot(t)
                    verifyIt = True
                elif t.type == "RWW":
                    programmer.programRWW(t)
                    verifyIt = True
                elif t.type == "Periph":
                    programmer.programRAM(t)
                    verifyIt = False
                else:
                    print("Unknown sendOp type\n")
                if verifyIt == True:
                    programmer.verify(t)
            programmer.endProgrammingCycle()
        elif o.opType == "erase":
            for j in range(len(o.tInfo)):
                print("Executing ", o.opType, o.tInfo[j].type)
                if o.tInfo[j].type == "Calibration":
                    o.opMask = o.opMask | OVERWRITE_OSCCAL
                    programmer.setCurrentOperationMask(o.opMask)
            if o.doNotEraseAuxmem:
                programmer.setCurrentOperationMask(o.opMask | PRESERVE_AUXMEM)
            programmer.startProgrammingCycle(True)
            programmer.endProgrammingCycle()
        elif o.opType == "read":
            preserve_op = None
            # Traverse through the operation to check for preserve EEPROM flag
            # Obtain the operation info struct with preserve EEPROM flag
            for p in range(len(o.tInfo)):
                print("Read\n")
                t = o.tInfo[p]
                if t.type == "EEData":
                    if o.preserveEEPROM:
                        # Read from the device, the preserved range of EEPROM data
                        t.data = None # Make sure its None, so as to ensure a read from the device
                        t.data = programmer.readEEData(t)
                        #print(t.data)
                        # Find the opinfo that has the preserve EEPROM flag
                        # and safekeep this in preserve_op
                        preserve_op = o
            # Do we have to preserve EEPROM, then traverse through operations to find the write
            # to EEPROM. Make sure we are writing the entire range of EEPROM
            # replace the preserved ranges mentioned in preserve_op
            if preserve_op is not None:
                for k in range(len(oi)):
                    op = oi[k]
                    if op.opType == "write":
                        for l in range(len(op.tInfo)):
                            tr = op.tInfo[l]
                            # check for type, start and end address
                            if tr.type == "EEData":
                                eeDataInfo = programmer.devInfo.getMemInfoType('EEData')
                                # Check if we have a write to the entire range of EEPROM
                                if tr.start == eeDataInfo.startAddr and tr.end == eeDataInfo.endAddr:
                                    length = programmer.getLength(tr)
                                    if isinstance(tr.data, str):
                                        preserve_EE = bytearray(length)
                                        preserve_EE_file = tr.data
                                        readFile(tr.data,length,preserve_EE)
                                        #res = icd4utils.readFile(getFilePath(tr.data),length,preserve_EE)
                                        #print(preserve_EE)
                                    elif  isinstance(preserve_EE_file, str):
                                        preserve_EE = bytearray(length)
                                        #res = icd4utils.readFile(getFilePath(preserve_EE_file),length,preserve_EE)
                                        readFile(preserve_EE_file,length,preserve_EE)
                                        #print(preserve_EE)
                                    for p in range(len(preserve_op.tInfo)):
                                        t = preserve_op.tInfo[p]
                                        if t.type == "EEData":
                                            start = t.start - eeDataInfo.startAddr
                                            length_t = programmer.getLength(t)
                                            for s in range(length_t):
                                                preserve_EE[start] = t.data[s]
                                                start = start + 1
                                            tr.data = preserve_EE
                                            #print(tr.data)
                                else:
                                    print("Error in preserve EEPROM range")
        elif o.opType == "holdinreset":
            print("Executing ", o.opType, "holdinreset")
            programmer.cleanBeforeMclrChange()
            programmer.holdInReset()
        elif o.opType == "releasefromreset":
            print("Executing %s on type %s ", o.opType, "releasefromreset")
            programmer.cleanBeforeMclrChange()
            programmer.releaseFromReset()
def SendCodeGuardSetting(programmer,Setting):
        if Setting == "EraseProgramGeneral":
            programmer.setCodeGuardOption(0x4) # GENERAL_SEGMENT_ERASE
        elif Setting == "EraseProgramSecure":
            programmer.setCodeGuardOption(0x3) # SECURE_SEGMENT_ERASE
        elif Setting == "EraseProgramBoot":
            programmer.setCodeGuardOption(0x2) # BOOT_SEGMENT_ERASE
        else:
            # Option 0x1 (FULL_CHIP_ERASE) is the same as option 0x0 (DEFAULT_ERASE).
            # So skipping that option for now, until a necessity for FULL_CHIP_ERASE comes.
            programmer.setCodeGuardOption(0x0) # DEFAULT_ERASE
