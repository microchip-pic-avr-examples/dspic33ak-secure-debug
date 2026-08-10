import serial
import time

# --- Configure serial port ---
ser = serial.Serial(
    port='COM11',       # Replace with your COM port
    baudrate=115200,   # Match your device baudrate
    bytesize=8,
    parity='N',
    stopbits=1,
    timeout=1,
    write_timeout=2     
)

# --- 32-bit hex value ---
hex_value = 0x11223344

# Convert to bytes (big-endian or little-endian)
# Big-endian: MSB first
data_bytes = hex_value.to_bytes(4, byteorder='big')  

# Little-endian: LSB first
# data_bytes = hex_value.to_bytes(4, byteorder='little')

# --- Send once ---
ser.write(data_bytes)

# --- Optional: repeat sending in a loop ---
# while True:
#     ser.write(data_bytes)
#     time.sleep(1)  # send every 1 second

print(f"Sent: {data_bytes.hex()}")

ser.close()
