class CommandResult():
    def __init__(self,status,data):
        self.status = status
        self.data = data
    def getStatus(self):
        return self.status
    def setStatus(self,status):
        self.status = status
    def getData(self):
        return self.data
    def setData(self, data):
        self.data = data
