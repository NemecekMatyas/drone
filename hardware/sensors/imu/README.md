# IMU

MPU-9250 - Gyro + Accel + Mag

Cube MX setup -

I2C1 - Parameter settings - Fast mode
DMA mode - normal

TIM6 - Paremeter Settings - Prescaler = 8399
     -                    - Counter Period = 99


/*
 * CONNECTION
 * 3V = VCC
 * GND = GND, AD0
 * SDA = PB9
 * SCL = PB6
 * PB0 = INT
 */