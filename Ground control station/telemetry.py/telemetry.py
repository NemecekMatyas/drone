import serial
import time
import threading

SERIAL_PORT = '/dev/ttyUSB0' 
BAUD_RATE = 9600

class WioE5Telemetry:
    def __init__(self, port, baudrate):
        self.ser = serial.Serial(port, baudrate, timeout=1)
        
        self.running = True
        self.rx_thread = threading.Thread(target=self._receive_loop, daemon=True)
        self.rx_thread.start()

    def _send_cmd(self, cmd, delay=0.2):
        """Pomocná funkce pro odeslání AT příkazu s koncem řádku"""
        full_cmd = cmd + "\r\n"
        self.ser.write(full_cmd.encode('utf-8'))
        time.sleep(delay)

    def init_module(self):
        print("--- Start inicializace modulu ---")
    
        self._send_cmd("AT")
        
    
        self._send_cmd("AT+MODE=TEST")
        
      
        self._send_cmd("AT+TEST=RFCFG,868,SF7,250,8,8,14,ON,OFF,OFF")
        print("--- Modul je připraven ---")

    def send_test_msg(self):
  
        self._send_cmd('AT+TEST=TXLRPKT,"AABB"')

    def _receive_loop(self):
        """Tohle běží neustále na pozadí a chytá příchozí data z modulu (jako Callback)"""
        while self.running:
            if self.ser.in_waiting > 0:
 
                line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    print(f"[Z MODULU]: {line}")

if __name__ == "__main__":
    try:

        lora = WioE5Telemetry(SERIAL_PORT, BAUD_RATE)
        lora.init_module()

        print("Spouštím odesílání... (pro ukončení stiskni CTRL+C)")
        while True:
            lora.send_test_msg()
            time.sleep(1) # Počkáme 1 sekundu
            
    except KeyboardInterrupt:
        print("\nUkončuji program...")
        lora.running = False
    except serial.SerialException as e:
        print(f"Chyba sériového portu: {e}")
        print("Tip: Zkus spustit program přes 'sudo' nebo ověř název portu (/dev/ttyUSB0).")

