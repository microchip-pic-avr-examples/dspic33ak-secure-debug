Files = ["misc", "PowerInfo", "DevInfo", "ToolInfo", "VoltagesInfo", "Programmer", "family", "sendOperation", "ptgdata", "connect" ]

# Check if the corresponding programmer Type and directory for programmer to go is already initialized
try:
    PTG
except:
    PTG = None

try:
    DIR
except:
    DIR = None
# Check if Directory is already assigned
if DIR is not None:
    if PTG is None:
        for i in range(len(Files)):
            File = DIR + Files[i]
            # Execute required python files
            if Files[i] is not "ptgdata":
                res = icd4commands.runMPythonScript(File)
            else:
                res = icd4commands.runPythonScript(File)
            if res != 0:
                raise Exception("File not found\n")
    else:
        # If Programmer object is already initialized, initiate programming
        File = DIR + "program"
        res = icd4commands.runMPythonScript(File)
        if res != 0:
            raise Exception("File not found\n")
else:
    raise Exception("Directory not found\n")



