#ifndef MPU9250_H
#define MPU9250_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* ─── I2C handle (definován CubeMX v i2c.c) ─────────────────────────────── */
extern I2C_HandleTypeDef hi2c1;

/* ─── I2C adresy ────────────────────────────────────────────────────────── */
#define MPU9250_ADDR            (0x68 << 1)   /* AD0 = GND */
#define AK8963_ADDR             (0x0C << 1)   /* magnetometr, bypass mode */

/* ─── Registry MPU-9250 ─────────────────────────────────────────────────── */
#define MPU_REG_WHO_AM_I        0x75   /* očekávaná hodnota: 0x71 */
#define MPU_REG_PWR_MGMT_1      0x6B
#define MPU_REG_PWR_MGMT_2      0x6C
#define MPU_REG_SMPLRT_DIV      0x19
#define MPU_REG_CONFIG          0x1A
#define MPU_REG_GYRO_CFG        0x1B
#define MPU_REG_ACCEL_CFG       0x1C
#define MPU_REG_ACCEL_CFG2      0x1D
#define MPU_REG_INT_PIN_CFG     0x37   /* bit1 = BYPASS_EN */
#define MPU_REG_INT_ENABLE      0x38
#define MPU_REG_ACCEL_XOUT_H    0x3B   /* začátek burst čtení */

/* ─── Registry AK8963 ───────────────────────────────────────────────────── */
#define AK_REG_WIA              0x00   /* WHO AM I → očekáváno 0x48 */
#define AK_REG_ST1              0x02   /* status: bit0 = DRDY */
#define AK_REG_HXL              0x03   /* začátek dat (little-endian!) */
#define AK_REG_CNTL1            0x0A   /* mode register */

/* ─── Velikosti DMA bufferů ─────────────────────────────────────────────── */
#define MPU_BURST_SIZE          14     /* ACCEL(6) + TEMP(2) + GYRO(6) */
#define AK_BURST_SIZE           7      /* MAG(6) + ST2(1) */

/* ─── Citlivosti — odpovídají rozsahům nastaveným v Init ───────────────────
 *
 *  Rozsahy akcelerometru:  ±2g→16384  ±4g→8192  ±8g→4096  ±16g→2048
 *  Rozsahy gyroskopu:    ±250→131.0  ±500→65.5  ±1000→32.8  ±2000→16.4
 *  Magnetometr AK8963:   fixní 0.15 μT/LSB v 16-bit módu
 *  Teplota:              fixní dle datasheetu
 *
 *  Pokud změníš rozsah v Init, uprav příslušnou konstantu!
 * ─────────────────────────────────────────────────────────────────────────── */
#define ACCEL_SENSITIVITY       8192.0f   /* ±4g  */
#define GYRO_SENSITIVITY        65.5f     /* ±500°/s */
#define MAG_SENSITIVITY         0.15f     /* μT/LSB, fixní pro AK8963 16-bit */
#define TEMP_SENSITIVITY        333.87f
#define TEMP_OFFSET             21.0f

/* ─── Surová data (int16_t, přímo z DMA bufferu) ────────────────────────── */
typedef struct {
    int16_t  accel_x;
    int16_t  accel_y;
    int16_t  accel_z;
    int16_t  temp_raw;
    int16_t  gyro_x;
    int16_t  gyro_y;
    int16_t  gyro_z;
    int16_t  mag_x;
    int16_t  mag_y;
    int16_t  mag_z;
    uint8_t  data_ready;
} MPU9250_RawData_t;

/* ─── Parsovaná data (float, fyzikální jednotky) ────────────────────────── */
typedef struct {
    float accel_x;    /* [g]    */
    float accel_y;    /* [g]    */
    float accel_z;    /* [g]    */
    float gyro_x;     /* [°/s]  */
    float gyro_y;     /* [°/s]  */
    float gyro_z;     /* [°/s]  */
    float mag_x;      /* [μT]   */
    float mag_y;      /* [μT]   */
    float mag_z;      /* [μT]   */
    float temp_c;     /* [°C]   */
} MPU9250_Data_t;

/* ─── Globální proměnné (definovány v mpu9250.c) ────────────────────────── */
extern volatile MPU9250_RawData_t  mpu_raw;
extern volatile MPU9250_Data_t     mpu_data;
extern uint8_t                     mpu_dma_buf[MPU_BURST_SIZE];
extern uint8_t                     ak_dma_buf[AK_BURST_SIZE];

/* ─── Veřejné funkce ─────────────────────────────────────────────────────── */
HAL_StatusTypeDef MPU9250_Init(void);
void              MPU9250_StartDMA(void);
void              MPU9250_Parse(void);
void              MPU9250_DMA_RxCpltCallback(I2C_HandleTypeDef *hi2c);
void              MPU9250_TIM_PeriodCallback(void);

#endif /* MPU9250_H */
