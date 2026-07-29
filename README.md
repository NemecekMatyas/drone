# Drone Firmware Project
 
This project is my next step in working with microcontrollers. It's an ambitious, long-term project with the goal of creating a fully-fledged drone firmware that rivals **ArduPilot** or **Betaflight**.
 
The project is structured so that I can always go back to a single sensor in isolation — that's why each sensor has its own `main.c` file, where that individual sensor is brought up and tested on its own. The integration of all sensors together lives in the appropriate `integration` folder. Most sensors are tested and brought up on the **STM32F407G-DISC1** board.
 
## Project Structure
 
**Drone**
- **communication**
	- **protocols**
		- **gps** — **Working** — uses an external GPS NEO-7M module
		- **i-bus** — **Working** — protocol used for communication with the on-board receiver and the remote control. Compatible with any controller from the FlySky series
	- **telemetry**
		- **Working** — contains the files for the `wio5.c` module, a LoRa module that lets me control the drone from a Raspberry Pi / computer over long distances. Everything has been tested (not yet over long range, but running correctly). The second part of this system lives in the **Ground Control Station** section
- **Ground Control Station**
	- The project is built so that, in the future, it can be controlled from a computer — similar to ArduPilot — with the advantage that the drone should theoretically be controllable within LoRa range, roughly **3 km**
	- A website runs on a Raspberry Pi, which is connected to a second LoRa module. After processing the signals, the drone can be controlled through that website. So far this only extends to confirming the connection works (e.g. blinking the microcontroller's built-in LED); more demanding commands haven't been tested yet
- **peripherals**
	- Contains the file for pure motor control via the i-bus protocol. Each motor is controlled with a simple PWM signal
- **sensors**
	- **Working** — currently contains a single sensor, `mpu9250.c`: a gyroscope, accelerometer, and magnetometer combined into one unit, effectively forming a full IMU
- **Integration**
	- Contains the program that sends all useful sensor data (position and tilt) over LoRa to the web application. The web app includes a map and a graphical display of the drone's current tilt
- **Stabilization**
	- Contains the PID stabilization program and its implementation in `main.c`, along with control logic
	- **Missing:** `ibus.c` and `ibus.h` are still required for this module to work
 