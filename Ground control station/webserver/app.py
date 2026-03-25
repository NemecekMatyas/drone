import eventlet
eventlet.monkey_patch()

from flask import Flask, render_template
from flask_socketio import SocketIO
import serial
import time
import threading

app = Flask(__name__)
socketio = SocketIO(app, cors_allowed_origins="*")

SERIAL_PORT = '/dev/ttyUSB0'
BAUD_RATE = 9600

class WioE5Telemetry:
    def __init__(self, port, baudrate):
        self.port = port
        self.baudrate = baudrate
        self.ser = None
        self.running = True

    def connect(self):
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=1)
            print(f"✅ Připojeno k {self.port}")
            self._send_cmd("AT")
            self._send_cmd("AT+MODE=TEST")
            self._send_cmd("AT+TEST=RFCFG,868,SF7,250,8,8,14,ON,OFF,OFF")
            self._send_cmd("AT+TEST=RXLRPKT")  # Zapnutí poslechu
            return True
        except serial.SerialException:
            print(f"⏳ Čekám na modul na {self.port}...")
            return False

    def _send_cmd(self, cmd, delay=0.2):
        if self.ser and self.ser.is_open:
            self.ser.write((cmd + "\r\n").encode('utf-8'))
            time.sleep(delay)

    def parse_and_emit(self, text):
        """Chytrý parser: zpracuje text a pošle ho do webu"""
        try:
            # 1. Zpracování "OK" - jen aktivace spojení
            if text == "OK":
                socketio.emit('telemetry', {'temp': '--', 'roll': 0, 'pitch': 0, 'yaw': 0, 'lat': 'Čekám...', 'lon': ''})
                return

            # 2. Zpracování čísel: TEPLOTA,ROLL,PITCH,YAW,LAT,LON
            parts = text.split(',')
            if len(parts) == 6:
                data = {
                    'temp': float(parts[0]),
                    'roll': float(parts[1]),
                    'pitch': float(parts[2]),
                    'yaw': float(parts[3]),
                    'lat': float(parts[4]),
                    'lon': float(parts[5])
                }
                socketio.emit('telemetry', data)
                print(f"📡 Odesláno do webu: {data}")
        except ValueError:
            print(f"⚠️ Nelze rozparsovat data: {text}")

    def _receive_loop(self):
        while self.running:
            if not self.ser or not self.ser.is_open:
                if not self.connect():
                    time.sleep(5)
                    continue

            try:
                if self.ser.in_waiting > 0:
                    line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                    if line:
                        print(f"[Z MODULU]: {line}")
                        
                        # Pokud modul přijal LoRa paket
                        if '+TEST: RX' in line:
                            try:
                                hex_data = line.split('"')[1]
                                decoded_text = bytes.fromhex(hex_data).decode('utf-8')
                                print(f"🔍 Dekódováno z Hex: {decoded_text}")
                                self.parse_and_emit(decoded_text)
                                
                                # POZOR: Wio-E5 po přijetí vypne poslech. Musíme ho znovu zapnout!
                                self._send_cmd("AT+TEST=RXLRPKT")
                            except IndexError:
                                pass
                        
                        # Fallback pro přímé zadání textu po kabelu
                        elif ',' in line or line == "OK":
                            self.parse_and_emit(line)
                            
            except Exception as e:
                print(f"Chyba čtení: {e}")
                if self.ser:
                    self.ser.close()
            
            time.sleep(0.05)

@app.route('/')
def index():
    return render_template('index.html')

if __name__ == '__main__':
    lora = WioE5Telemetry(SERIAL_PORT, BAUD_RATE)
    
    rx_thread = threading.Thread(target=lora._receive_loop, daemon=True)
    rx_thread.start()
    
    print("🚀 GCS Server běží na portu 5000...")
    socketio.run(app, host='0.0.0.0', port=5000, debug=False)
