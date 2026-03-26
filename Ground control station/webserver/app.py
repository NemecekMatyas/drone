import eventlet
eventlet.monkey_patch()

from flask import Flask, render_template
from flask_socketio import SocketIO
import serial
import time
import threading
import math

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
            # Nastavení LoRa (868 MHz, SF7 atd.)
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
        """Chytrý parser: zpracuje 18 hodnot z CSV, vypočítá úhly a pošle do webu"""
        try:
            if text == "OK":
                return # Jen potvrzení AT příkazu

            parts = text.split(',')
            
            # Očekáváme formát z C: LAT, LON, FIX, SAT, AX, AY, AZ, GX, GY, GZ, MX, MY, MZ, TEMP, CH0, CH1, CH2, CH3
            if len(parts) >= 14: # Kontrolujeme alespoň po teplotu
                lat = float(parts[0])
                lon = float(parts[1])
                # fix = int(parts[2]) # Zatím neposíláme do frontendu, ale můžeme
                # sat = int(parts[3])
                ax = float(parts[4])
                ay = float(parts[5])
                az = float(parts[6])
                temp = float(parts[13])

                # --- Výpočet Roll a Pitch z akcelerometru pro 3D model ---
                # Převod na stupně pomocí goniometrických funkcí
                roll = math.degrees(math.atan2(ay, az)) if az != 0 else 0
                pitch = math.degrees(math.atan2(-ax, math.sqrt(ay*ay + az*az)))
                yaw = 0 # Pro Yaw bychom museli fúzovat magnetometr, pro začátek dáme 0

                data = {
                    'temp': round(temp, 1),
                    'roll': round(roll, 1),
                    'pitch': round(pitch, 1),
                    'yaw': yaw,
                    'lat': lat,
                    'lon': lon
                }
                
                socketio.emit('telemetry', data)
                print(f"📡 Odesláno do webu: {data}")
            else:
                print(f"⚠️ Málo dat v paketu ({len(parts)} hodnot): {text}")
                
        except Exception as e:
            print(f"⚠️ Nelze rozparsovat data: {text} | Chyba: {e}")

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
                        
                        # Pokud modul přijal LoRa P2P paket (Hexadecimální formát)
                        if '+TEST: RX' in line:
                            try:
                                # Vytáhne HEX string, který je v uvozovkách
                                hex_data = line.split('"')[1]
                                # Převede HEX zpět na náš CSV text
                                decoded_text = bytes.fromhex(hex_data).decode('utf-8')
                                print(f"🔍 Dekódováno: {decoded_text}")
                                
                                # Pošle text k rozřezání a odeslání na web
                                self.parse_and_emit(decoded_text)
                                
                                # POZOR: Wio-E5 po přijetí vypne poslech. Musíme ho znovu zapnout!
                                self._send_cmd("AT+TEST=RXLRPKT")
                            except Exception as e:
                                print(f"❌ Chyba dekódování HEXu: {e}")
                        
                        # Fallback pro přímé zadání textu po kabelu
                        elif ',' in line:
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