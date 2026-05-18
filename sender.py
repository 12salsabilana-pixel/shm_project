import serial
import json
import time
import requests

# ===== KONFIGURASI =====
SERIAL_PORT  = "COM6"        # ganti sesuai COM Arduino kamu
BAUD_RATE    = 9600
RAILWAY_URL  = "https://NAMA-PROJECT.up.railway.app/update"  # ganti setelah deploy

ser = None

def connect_serial():
    global ser
    while True:
        try:
            if ser is None or not ser.is_open:
                ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
                print("Serial terhubung ke", SERIAL_PORT)
                return True
        except Exception as e:
            print("Gagal konek serial:", e)
            time.sleep(2)
    return False

def send_to_railway(data):
    try:
        res = requests.post(RAILWAY_URL, json=data, timeout=5)
        print("Terkirim ke Railway:", res.status_code)
    except Exception as e:
        print("Gagal kirim ke Railway:", e)

def main():
    connect_serial()
    while True:
        try:
            if ser is None or not ser.is_open:
                connect_serial()
                continue

            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line.startswith("{"):
                try:
                    data = json.loads(line)
                    print("Data:", data)
                    send_to_railway(data)
                except json.JSONDecodeError:
                    pass

        except Exception as e:
            print("Error:", e)
            time.sleep(1)

if __name__ == "__main__":
    main()