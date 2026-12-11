global devInf
global dev
# A kludge to work for dev and devInf structures to work as a devInfo object 
if "devInf" not in globals():
    if "dev" not in globals() or not isinstance(dev, DeviceInfo):
        raise Exception("devInfo obj not found")
    else:
        devInf = dev
if devInf is not None:
    createProgrammer()
    PTG.setDevInfo(devInf)
    # setPowerInfo is now going to be done with each button press for PTG
    #PTG.setPowerInfo(power)
    PTG.setToolInfo(tool)
    #SendOperation(PTG)




