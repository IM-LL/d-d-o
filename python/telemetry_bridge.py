import serial
import requests
import json
import time
from getpass import getpass

API_URL = "https://didao-smart-agri.base44.app/api/public-routes/receive-telemetry"

API_KEY = getpass("Enter your API key: ")

arduino = serial.Serial("COM3", 9600, timeout=10)

time.sleep(3)

print("Arduino connected!")

headers = {
    "Content-Type": "application/json",
    "x-device-key": API_KEY
}

while True:
    try:
        line = arduino.readline().decode().strip()

        if not line:
            continue

        data = json.loads(line)

        data["device_id"] = "arduino-01"

        data["temperature_c"] = None
        data["humidity_percent"] = None

        response = requests.post(
            API_URL,
            json=data,
            headers=headers,
            timeout=10
        )

        print("Readings:", data)
        print("Status:", response.status_code)
        print("Response:", response.text)
        print("--------------------")

    except Exception as e:
        print("Error:", e)
        time.sleep(3)
