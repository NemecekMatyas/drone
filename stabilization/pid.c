#include "mpu6050.h"
#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>

// PID constants
#define KP 1.5
#define KI 0.01
#define KD 0.1

// Time step
#define DT 0.01

// PID variables
float pitch_error_integral = 0;
float roll_error_integral = 0;
float previous_pitch_error = 0;
float previous_roll_error = 0;

// Motor variables
float PL_DataP, PP_DataP, ZL_DataP, ZP_DataP;

// Constrain function
float constrain(float value, float min, float max) {
    if (value > max) return max;
    if (value < min) return min;
    return value;
}


// PID calculation
float pid_calculate(float setpoint, float measured, float *error_integral, float *previous_error) {
    float error = setpoint - measured;
    *error_integral += error * DT;
    float derivative = (error - *previous_error) / DT;
    *previous_error = error;
    return (KP * error) + (KI * (*error_integral)) + (KD * derivative);
}

int main2() {
    // Initialize MPU6050
    if (MPU6050_Init(&hi2c1) != 0) {
        printf("Failed to initialize MPU-6050\n");
        return -1;
    }

    printf("MPU-6050 initialized successfully\n");

    // Target angles
    float target_pitch = 0;
    float target_roll = 0;

    // MPU6050 data
    MPU6050_t mpu6050_data;

    while (1) {
        // Read MPU6050 data
        MPU6050_Read_All(&hi2c1, &mpu6050_data);

        // Calculate angles
        float pitch = atan2f(mpu6050_data.Ay, sqrtf(mpu6050_data.Ax * mpu6050_data.Ax + mpu6050_data.Az * mpu6050_data.Az)) * 180.0 / M_PI;
        float roll = atan2f(-mpu6050_data.Ax, mpu6050_data.Az) * 180.0 / M_PI;

        // Calculate PID corrections
        float pitch_correction = pid_calculate(target_pitch, pitch, &pitch_error_integral, &previous_pitch_error);
        float roll_correction = pid_calculate(target_roll, roll, &roll_error_integral, &previous_roll_error);

        // Set motor outputs
        PL_DataP = constrain(1000 + pitch_correction - roll_correction, 1000, 2000);
        PP_DataP = constrain(1000 - pitch_correction - roll_correction, 1000, 2000);
        ZL_DataP = constrain(1000 - pitch_correction + roll_correction, 1000, 2000);
        ZP_DataP = constrain(1000 + pitch_correction + roll_correction, 1000, 2000);

        printf("Motor1: %.2f Motor2: %.2f Motor3: %.2f Motor4: %.2f\n", PL_DataP, PP_DataP, ZL_DataP, ZP_DataP);

        usleep(DT * 1000000);
    }

    return 0;
}