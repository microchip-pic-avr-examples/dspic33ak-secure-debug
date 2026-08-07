# dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit and PICkit 5 Connection  

#### Curiosity Nano Board and PICkit 5 Debugger Setup

To set up the Curiosity Nano board with the PICkit 5 debugger, follow the connection diagram below:

![Curiosity PICkit Connection](../images/Curiosity_pickit_Connection.png)

**Image #1:** PICkit 5 Connector Pinout and Connection to Curiosity Nano Board

The diagram shows:
- **PICkit 5 Header Pins:**
  - Pin 1: MCLR (Master Clear)
  - Pin 2: VDD (Power Supply)
  - Pin 3: Ground
  - Pin 4: PGD (Data)
  - Pin 5: PGC (Clock)
  - Pins 6-8: Unused


**Hardware Setup and Debugger Configuration**
1. Make the connections between the board and the PICkit 5 debugger tool as shown in the image above.
2. Ensure that all connections between the dsPIC33AK512MPS506 Curiosity Nano Evaluation Kit and the debugger tool are secure and properly connected. Loose connections may cause communication or programming failures.
3. After connecting the debugger tool, open MPLAB X IDE and configure the debugger for the project:
   - Right-click on the project and select Properties
   - Navigate to Conf [default] → Connected Hardware Tool
   - Select the PICkit 5 debugger tool from the available options

- Note: The PICkit 5 option will only appear if the debugger tool is properly connected to the system.


---
