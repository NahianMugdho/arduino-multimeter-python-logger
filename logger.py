import serial
import serial.tools.list_ports
import time
from datetime import datetime
import os

# ==== CONFIGURATION ====
BAUD_RATE = 115200
CSV_FILENAME = "ina219_log.csv"
RECONNECT_INTERVAL = 2  # seconds between reconnect attempts
# ========================

def find_arduino_port():
    """Auto-detect Arduino COM port"""
    ports = serial.tools.list_ports.comports()
    for port in ports:
        if "Arduino" in port.description or "CH340" in port.description or "USB Serial Device" in port.description:
            return port.device
    return None

# Log header only if file doesn't exist
file_exists = os.path.isfile(CSV_FILENAME)
with open(CSV_FILENAME, 'a') as file:
    if not file_exists:
        file.write("Timestamp,BusVoltage(V),ShuntVoltage(mV),LoadVoltage(V),Current(mA),Power(mW)\n")

print(f"📋 Logging to: {CSV_FILENAME}")
print("🔌 Waiting for Arduino to connect...\n")

ser = None

while True:
    try:
        if ser is None or not ser.is_open:
            port = find_arduino_port()
            if port:
                ser = serial.Serial(port, BAUD_RATE, timeout=1)
                time.sleep(2)
                print(f"✅ Arduino connected on {port}\n")
            else:
                print("❌ Arduino not detected. Retrying...")
                time.sleep(RECONNECT_INTERVAL)
                continue

        if ser.in_waiting > 0:
            line = ser.readline().decode('utf-8', errors='ignore').strip()

            # Expect comma-separated values from Arduino
            if line and line.count(',') == 4:
                try:
                    bus, shunt, load, current, power = map(float, line.split(','))
                    timestamp = datetime.now().strftime('%Y-%m-%d %H:%M:%S')

                    # Live terminal display (formatted)
                    print(f"\n⏰ {timestamp}")
                    print(f"🔋 Bus: {bus:.2f} V | Shunt: {shunt:.2f} mV | Load: {load:.2f} V")
                    print(f"⚡ Current: {current:.2f} mA | Power: {power:.2f} mW")
                    print("-" * 50)

                    # Save to CSV
                    with open(CSV_FILENAME, 'a') as file:
                        file.write(f"{timestamp},{bus:.3f},{shunt:.3f},{load:.3f},{current:.3f},{power:.3f}\n")

                except ValueError:
                    # Skip malformed line
                    continue

    except (serial.SerialException, OSError):
        print("⚠️  Connection lost. Waiting for Arduino to reconnect...")
        try:
            if ser:
                ser.close()
        except:
            pass
        ser = None
        time.sleep(RECONNECT_INTERVAL)

    except KeyboardInterrupt:
        print("\n🛑 Logging stopped by user.")
        if ser:
            ser.close()
        break
