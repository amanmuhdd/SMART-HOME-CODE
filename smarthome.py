import serial
import time
import requests

# ------------------- THINGSPEAK SETTINGS --------------------
WRITE_API_KEY = "UJ9B0IMM8U252Z3J"
CHANNEL_ID = 3144063
THINGSPEAK_URL = "https://api.thingspeak.com/update"

# ------------------- ARDUINO SERIAL PORT --------------------
ser = serial.Serial('COM4', 9600)
time.sleep(2)

door_open_total = 0
wrong_pass_total = 0
rain_detected_total = 0

print("Listening to Arduino...")

def update_thingspeak(door_count, wrong_count, rain_count):
    try:
        payload = {
            "api_key": WRITE_API_KEY,
            "field1": door_count,
            "field2": wrong_count,
            "field3": rain_count
        }
        response = requests.post(THINGSPEAK_URL, data=payload)
        if response.status_code == 200:
            print("ThingSpeak updated:", response.text)
        else:
            print("Failed to update ThingSpeak:", response.text)
    except Exception as e:
        print("Error updating ThingSpeak:", e)

try:
    while True:
        if ser.in_waiting:
            line = ser.readline().decode().strip()
            print("Arduino:", line)

            if line.startswith("DOOR_OPEN:"):
                door_open_total = int(line.split(":")[1])
                update_thingspeak(door_open_total, wrong_pass_total, rain_detected_total)

            elif line.startswith("WRONG_PASS:"):
                wrong_pass_total = int(line.split(":")[1])
                update_thingspeak(door_open_total, wrong_pass_total, rain_detected_total)

            elif line.startswith("RAIN_DETECTED"):
                rain_detected_total += 1
                update_thingspeak(door_open_total, wrong_pass_total, rain_detected_total)

        time.sleep(0.1)

except KeyboardInterrupt:
    print("Stopped by user.")

finally:
    ser.close()