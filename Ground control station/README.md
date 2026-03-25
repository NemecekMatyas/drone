# Ground Control Station (GCS) - System Documentation

This document serves as the comprehensive technical documentation and architectural overview for the Drone Ground Control Station (GCS) project. The system is designed to receive real-time telemetry data via LoRa (using a Wio-E5 module), process it on a Raspberry Pi, and display it on a web-based dashboard.

The architecture is logically divided into three primary components:
1. **Hardware Communication Layer** (`telemetry.py` or equivalent class)
2. **Backend Server & WebSocket Bridge** (`app.py`)
3. **Frontend User Interface** (`index.html`)

---

## 1. System Architecture Overview

The GCS operates on an event-driven, non-blocking architecture to ensure real-time responsiveness. 

1. **Hardware Reception:** The Wio-E5 module receives LoRa packets from the drone and forwards them over a USB serial interface to the Raspberry Pi.
2. **Background Processing:** A dedicated Python thread continuously reads the serial port, decodes the incoming HEX payload into a CSV string, and parses it into a structured dictionary.
3. **Real-Time Bridging:** The backend server receives this structured data and immediately broadcasts it to all connected web clients using WebSockets.
4. **UI Update:** The frontend client receives the WebSocket event and instantly updates the visual instruments, 3D model, and GPS map.

---

## 2. Environment Setup & Prerequisites

### Hardware Requirements
* **Raspberry Pi** (functioning as the central server and serial host).
* **Wio-E5 LoRa Module** connected via USB (typically enumerated as `/dev/ttyUSB0`).

### Software Dependencies
The system relies on Python 3. The following libraries must be installed:

```bash
pip3 install flask flask-socketio eventlet pyserial

3. Component Breakdown (Deep Dive)
3.1. telemetry.py / WioE5Telemetry Class (Hardware Layer)
This segment is the low-level hardware driver for the LoRa module.

Core Responsibilities:

Serial Initialization: Establishes a robust connection to /dev/ttyUSB0 at a baud rate of 9600. It includes error handling to wait gracefully if the module is unplugged.

AT Command Configuration: Upon connection, it sends a strict sequence of commands to initialize the Wio-E5:

AT - Wakes up the module.

AT+MODE=TEST - Places the module into Point-to-Point (P2P) mode, bypassing the LoRaWAN MAC layer for direct communication.

AT+TEST=RFCFG,868,SF7,250,8,8,14,ON,OFF,OFF - Synchronizes radio parameters (868 MHz frequency, SF7, 250kHz bandwidth, 14dBm TX power). Both ends of the link must share these exact parameters.

AT+TEST=RXLRPKT - Commands the module to enter Continuous Receive Mode.

Asynchronous Receive Loop (_receive_loop): Runs in a daemon thread. It constantly polls the serial buffer. By isolating this in a separate thread, the main web server is never blocked by hardware I/O operations.

Data Decoding: When the Wio-E5 receives a packet, it outputs +TEST: RX "HEX_STRING". The script isolates the HEX string, converts it to standard ASCII text, and splits it into discrete telemetry variables.

Receiver Re-arming: The Wio-E5 module automatically exits receive mode after a successful packet reception. The code strictly enforces a re-arming mechanism by sending AT+TEST=RXLRPKT immediately after parsing, ensuring zero downtime in listening.

3.2. app.py (Backend Server Layer)
This file is the main entry point. It binds the hardware layer to the network layer.

Core Responsibilities:

Flask Web Server: Utilizes the Flask framework to serve the frontend application. A single route (/) is defined to serve index.html.

WebSocket Integration: Uses Flask-SocketIO to maintain persistent, full-duplex communication channels with the browser. Unlike standard HTTP polling, WebSockets push data to the UI with millisecond latency.

Concurrency Management: The inclusion of eventlet.monkey_patch() at the very top of the script is critical. It patches standard Python libraries to support asynchronous network operations, allowing the SocketIO server and the serial reading thread to run concurrently without deadlocks.

Data Broadcasting: Once the hardware layer parses a valid payload, it triggers socketio.emit('telemetry', data). This pushes a JSON object (e.g., {'temp': 24.5, 'roll': 15.0, ...}) to all connected screens.

3.3. index.html (Frontend UI Layer)
This file contains the HTML structure, CSS styling, and JavaScript logic responsible for the operator's dashboard.

Core Responsibilities:

Dashboard Rendering: Displays crucial flight data, including numerical telemetry, a 3D attitude indicator (rendering roll, pitch, and yaw), and a dynamic GPS map.

WebSocket Client (socket.io.js): Connects to the backend server and registers a listener for the telemetry event.

Dynamic DOM Manipulation: Upon receiving an event, the JavaScript extracts the JSON payload and updates the specific DOM elements without requiring a page refresh.

Safety Watchdog Timer: This is a vital aerospace feature. The script maintains a timeout function. Every time a new packet arrives, the timer resets. If the timer exceeds a set threshold (e.g., 1000 ms) without new data, it triggers a Loss of Signal (LOS) state. The UI automatically resets instruments to neutral and displays "N/A" to prevent the operator from making decisions based on frozen or outdated telemetry.

4. Communication Protocol & Payload Structure
To minimize airtime and maximize transmission speed over LoRa, the system utilizes a highly optimized, comma-separated payload structure instead of heavy formats like JSON or XML.

Data Format (Strict Order):
TEMP,ROLL,PITCH,YAW,LATITUDE,LONGITUDE

Example Payload:
24.5,15,25,30,49.1951,16.6068

Transmission Process (Drone Side):
Before the transmitting microcontroller sends this data to its onboard Wio-E5 module, the ASCII string must be converted to its Hexadecimal equivalent.
To send the string OK (Hex: 4F4B), the microcontroller sends the following command over its UART interface:

Plaintext
AT+TEST=TXLRPKT,"4F4B"
5. Execution Instructions
Follow these steps to deploy and run the Ground Control Station:

Physically connect the Wio-E5 module to the Raspberry Pi via USB.

Open a terminal session on the Raspberry Pi.

Navigate to the project directory:

Bash
cd ~/DroneGCS
Execute the main application:

Bash
python3 app.py
Verify the startup sequence in the terminal. Look for successful AT command acknowledgments (+AT: OK) and the server initialization message (Server running on port 5000).

On any device connected to the same local network, open a web browser and enter the Raspberry Pi's IP address followed by the port (e.g., http://192.168.1.45:5000).

6. Next Development Steps (Transmitter Side)
With the GCS fully operational, the subsequent phase involves developing the embedded firmware for the flight controller (e.g., STM32, ESP32, or similar MCU).

The firmware requirements are:

Sensor Integration: Continuously poll data from the onboard IMU (Roll, Pitch, Yaw), GPS (Lat, Lon), and environmental sensors (Temp).

String Formatting: Concatenate the float values into the standard CSV string defined in Section 4.

Hexadecimal Conversion: Implement an algorithm to convert the ASCII string into a continuous HEX string.

UART Transmission: Send the constructed AT+TEST=TXLRPKT,"<HEX_DATA>" string to the drone's Wio-E5 module via a hardware UART port at a steady frequency (e.g., 2Hz to 5Hz).