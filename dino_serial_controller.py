"""
Optional USB Serial controller for playing chrome://dino (or any browser T-Rex game)
using the ESP32 ultrasonic sensor over USB instead of Wi-Fi.

Requirements:
    pip install pyserial pynput
"""

import sys
import serial
from pynput.keyboard import Key, Controller

PORT = "COM3"   # Update to match your ESP32 COM port (e.g. COM3 on Windows, /dev/ttyUSB0 on Linux)
BAUD = 115200


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else PORT
    try:
        ser = serial.Serial(port, BAUD, timeout=0.1)
    except serial.SerialException as e:
        print(f"Could not open serial port {port}: {e}")
        print("Pass your port as an argument, e.g.: python dino_serial_controller.py COM5")
        sys.exit(1)

    keyboard = Controller()
    ducking = False
    was_above_20 = False

    print(f"Listening on {port} at {BAUD} baud...")
    print("Rules: < 10 cm = Duck | 10-20 cm = Neutral | > 20 cm = Jump")
    print("Click on your T-Rex game window now!")

    try:
        while True:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue
            try:
                dist = float(line)
            except ValueError:
                continue

            if dist < 0:
                continue  # Ignore missed echoes

            if dist < 10.0:
                if not ducking:
                    keyboard.press(Key.down)
                    ducking = True
                was_above_20 = False
            elif dist > 20.0:
                if ducking:
                    keyboard.release(Key.down)
                    ducking = False
                if not was_above_20:
                    keyboard.press(Key.up)
                    keyboard.release(Key.up)
                    was_above_20 = True
            else:
                if ducking:
                    keyboard.release(Key.down)
                    ducking = False
                was_above_20 = False
    except KeyboardInterrupt:
        if ducking:
            keyboard.release(Key.down)
        ser.close()
        print("\nStopped.")


if __name__ == "__main__":
    main()
