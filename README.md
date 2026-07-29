

this project is my next step in working with microcontrollers. It's an ambitious long-term project. The goal is to create a fully-fledged drone firmware that rivals ArduPilot or Betaflight.

The project is structured so that I can always go back to a single sensor, which is why each sensor has its own main.c file where that individual sensor is brought up and tested. The integration of all sensors together is in the appropriate folder called "integration." Most sensors are also tested and brought up on the STM32F407g-disc1 board.

How to navigate the project:

Drone

**communication**:
    **protocols**:
        gps - WORKING - uses an external GPS neo7m module.
        i-bus - WORKING - protocol used for communication with the receiver on the board and the remote control. Can be used with any controller from the FLYSKY series.
    **telemetry**:
        WORKING - this folder contains the files for the wio5.c module. It's a LoRa module that lets me control the drone from a Raspberry Pi/computer over long distances. Everything has been tested — not yet over long range, but everything runs correctly. The second part of this section is in the Ground Control Station folder.
    **Ground Control Station**
        The project is built so that, in the future, it can be controlled via a computer just like ArduPilot — with the advantage that the drone should theoretically be controllable within the range of the LoRa module, i.e. around 3 km.
        A website runs on a Raspberry Pi, which is connected to a second LoRa module. After processing the signals, the drone can be controlled through that website — so far only to the extent that the connection works and blinking the microcontroller's built-in LED has been tested; any more demanding commands haven't been tested yet at all.
**    peripherals**
        The file purely for motor control using the i-bus protocol. Individual motors are controlled by simple PWM signal control to each motor.
    **sensors**
        WORKING - Currently only a single sensor is added here: mpu9250.c - a gyroscope, accelerometer, and magnetometer all in one, essentially forming a unified IMU unit.
    **Integration**
        This is the program that sends all useful sensor data over LoRa communication to the web application — position and tilt. Worth noting that the web app includes a map and a graphical display of the drone's current tilt.
    Stabilization - the actual program for PID stabilization and its implementation in main.c along with control logic. (ibus.c and ibus.h are still missing for it to work)