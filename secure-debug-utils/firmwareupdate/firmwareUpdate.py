from pyicdscriptutils.icd4commands.Commands import Commands
from firmwareupdate.CommandErrors import CommandErrors

class firmwareUpdate():
    def __init__(self,toolpack_location,toolpack_version, ):
        self.toolpack = toolpack_location
        self.toolpack_version = toolpack_version
