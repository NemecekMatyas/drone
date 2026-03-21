#include "mpu9250.h"

/* ─── Globální proměnné ──────────────────────────────────────────────────── */
volatile MPU9250_RawData_t  mpu_raw  = {0};
volatile MPU9250_Data_t     mpu_data = {0};

/* DMA buffery — musí být globální, DMA přistupuje přímo do RAM bez CPU */
uint8_t mpu_dma_buf[MPU_BURST_SIZE];
uint8_t ak_dma_buf[AK_BURST_SIZE];

/* Stavový automat — I2C není stream, každé zařízení čteme zvlášť */
typedef enum {
    DMA_STATE_IDLE = 0,
    DMA_STATE_READING_MPU,
    DMA_STATE_READING_AK,
} DMA_State_t;

static volatile DMA_State_t dma_state = DMA_STATE_IDLE;

/* ─── Interní helpery ────────────────────────────────────────────────────── */
static HAL_StatusTypeDef write_reg(uint16_t dev_addr, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = {reg, value};
    return HAL_I2C_Master_Transmit(&hi2c1, dev_addr, buf, 2, 100);
}

static HAL_StatusTypeDef read_reg(uint16_t dev_addr, uint8_t reg, uint8_t *out)
{
    HAL_StatusTypeDef ret;
    ret = HAL_I2C_Master_Transmit(&hi2c1, dev_addr, &reg, 1, 100);
    if (ret != HAL_OK) return ret;
    return HAL_I2C_Master_Receive(&hi2c1, dev_addr, out, 1, 100);
}

/* ─── beginAccel — inicializace akcelerometru ───────────────────────────── */
/*
 * Inspirováno Arduino knihovnou MPU9250_asukiaaa: beginAccel()
 * Nastavuje sample rate, DLPF a rozsah.
 */
static HAL_StatusTypeDef beginAccel(void)
{
    HAL_StatusTypeDef ret;

    /* Sample rate divider: 1000Hz / (1+9) = 100 Hz */
    ret = write_reg(MPU9250_ADDR, MPU_REG_SMPLRT_DIV, 0x09);
    if (ret != HAL_OK) return ret;

    /* DLPF 41 Hz — snižuje šum, zpoždění ~5ms */
    ret = write_reg(MPU9250_ADDR, MPU_REG_CONFIG, 0x03);
    if (ret != HAL_OK) return ret;

    /* Rozsah ±4g → ACCEL_CFG = 0x08 */
    ret = write_reg(MPU9250_ADDR, MPU_REG_ACCEL_CFG, 0x08);
    if (ret != HAL_OK) return ret;

    /* Accel DLPF 41 Hz */
    ret = write_reg(MPU9250_ADDR, MPU_REG_ACCEL_CFG2, 0x03);
    if (ret != HAL_OK) return ret;

    return HAL_OK;
}

/* ─── beginGyro — inicializace gyroskopu ────────────────────────────────── */
/*
 * Inspirováno Arduino knihovnou MPU9250_asukiaaa: beginGyro()
 */
static HAL_StatusTypeDef beginGyro(void)
{
    /* Rozsah ±500°/s → GYRO_CFG = 0x08 */
    return write_reg(MPU9250_ADDR, MPU_REG_GYRO_CFG, 0x08);
}


static HAL_StatusTypeDef beginMag(void)
{
    HAL_StatusTypeDef ret;
    uint8_t ak_who = 0;

    /* Krok 1+2: Bypass enable + dostatečný delay */
    ret = write_reg(MPU9250_ADDR, MPU_REG_INT_PIN_CFG, 0x02);  /* BYPASS_EN=1 */
    if (ret != HAL_OK) return ret;
    HAL_Delay(100);   /* Arduino knihovna také čeká — 10ms nestačí */

    /* Krok 3: Ověř AK8963 WHO_AM_I */
    ret = read_reg(AK8963_ADDR, AK_REG_WIA, &ak_who);
    if (ret != HAL_OK || ak_who != 0x48) return HAL_ERROR;

    /* Krok 4+5: Power-down před nastavením módu */
    ret = write_reg(AK8963_ADDR, AK_REG_CNTL1, 0x00);  /* power down */
    if (ret != HAL_OK) return ret;
    HAL_Delay(10);

    /* Krok 6: Continuous measurement mode 2, 16-bit
     * CNTL1: bit[3:0]=0110 → 100Hz continuous
     *        bit4=1        → 16-bit output
     * = 0x16                                          */
    ret = write_reg(AK8963_ADDR, AK_REG_CNTL1, 0x16);
    if (ret != HAL_OK) return ret;
    HAL_Delay(10);

    return HAL_OK;
}

/* ─── MPU9250_Init ───────────────────────────────────────────────────────── */
HAL_StatusTypeDef MPU9250_Init(void)
{
    HAL_StatusTypeDef ret;
    uint8_t who_am_i = 0;

    /* 1. Ověř WHO_AM_I MPU */
    ret = read_reg(MPU9250_ADDR, MPU_REG_WHO_AM_I, &who_am_i);
    if (ret != HAL_OK || who_am_i != 0x71) return HAL_ERROR;

    /* 2. Hard reset MPU do výchozího stavu */
    ret = write_reg(MPU9250_ADDR, MPU_REG_PWR_MGMT_1, 0x80);  /* DEVICE_RESET */
    if (ret != HAL_OK) return ret;
    HAL_Delay(100);  /* po resetu musíme počkat */

    /* 3. Probuzení + nejlepší dostupné hodiny (PLL) */
    ret = write_reg(MPU9250_ADDR, MPU_REG_PWR_MGMT_1, 0x01);  /* CLKSEL=1 */
    if (ret != HAL_OK) return ret;
    HAL_Delay(10);

    /* 4. Povol všechny osy */
    ret = write_reg(MPU9250_ADDR, MPU_REG_PWR_MGMT_2, 0x00);
    if (ret != HAL_OK) return ret;

    /* 5. Inicializuj akcelerometr */
    ret = beginAccel();
    if (ret != HAL_OK) return ret;

    /* 6. Inicializuj gyroskop */
    ret = beginGyro();
    if (ret != HAL_OK) return ret;

    /* 7. Inicializuj magnetometr (AK8963 přes bypass mode) */
    ret = beginMag();
    if (ret != HAL_OK) return ret;

    dma_state = DMA_STATE_IDLE;
    mpu_raw.data_ready = 0;

    return HAL_OK;
}

/* ─── MPU9250_StartDMA ───────────────────────────────────────────────────── */
void MPU9250_StartDMA(void)
{
    if (dma_state != DMA_STATE_IDLE) return;  /* předchozí přenos ještě běží */

    dma_state = DMA_STATE_READING_MPU;

    HAL_I2C_Mem_Read_DMA(
        &hi2c1,
        MPU9250_ADDR,
        MPU_REG_ACCEL_XOUT_H,
        I2C_MEMADD_SIZE_8BIT,
        mpu_dma_buf,
        MPU_BURST_SIZE           /* čti 14 bytů: accel(6)+temp(2)+gyro(6) */
    );
}

/* ─── MPU9250_DMA_RxCpltCallback ────────────────────────────────────────── */
/*
 * Volej z HAL_I2C_MasterRxCpltCallback v main.c:
 *
 *   void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c) {
 *       MPU9250_DMA_RxCpltCallback(hi2c);
 *   }
 */
void MPU9250_DMA_RxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1) return;

    if (dma_state == DMA_STATE_READING_MPU)
    {
        /* ── MPU hotov → přeskládej big-endian byty do int16_t ── */
        mpu_raw.accel_x  = (int16_t)((mpu_dma_buf[0]  << 8) | mpu_dma_buf[1]);
        mpu_raw.accel_y  = (int16_t)((mpu_dma_buf[2]  << 8) | mpu_dma_buf[3]);
        mpu_raw.accel_z  = (int16_t)((mpu_dma_buf[4]  << 8) | mpu_dma_buf[5]);
        mpu_raw.temp_raw = (int16_t)((mpu_dma_buf[6]  << 8) | mpu_dma_buf[7]);
        mpu_raw.gyro_x   = (int16_t)((mpu_dma_buf[8]  << 8) | mpu_dma_buf[9]);
        mpu_raw.gyro_y   = (int16_t)((mpu_dma_buf[10] << 8) | mpu_dma_buf[11]);
        mpu_raw.gyro_z   = (int16_t)((mpu_dma_buf[12] << 8) | mpu_dma_buf[13]);

        /* Spusť čtení AK8963 */
        dma_state = DMA_STATE_READING_AK;

        HAL_I2C_Mem_Read_DMA(
            &hi2c1,
            AK8963_ADDR,
            AK_REG_HXL,
            I2C_MEMADD_SIZE_8BIT,
            ak_dma_buf,
            AK_BURST_SIZE        /* čti 7 bytů: mag(6)+ST2(1) */
        );
    }
    else if (dma_state == DMA_STATE_READING_AK)
    {
        /* ── AK8963 hotov → little-endian (opak MPU!) ── */
        /*
         * AK8963 výstupní formát: HXL, HXH, HYL, HYH, HZL, HZH, ST2
         * L byte je první → little-endian
         * ST2 MUSÍ být přečten → resetuje DRDY flag pro další měření
         */
        mpu_raw.mag_x = (int16_t)((ak_dma_buf[1] << 8) | ak_dma_buf[0]);
        mpu_raw.mag_y = (int16_t)((ak_dma_buf[3] << 8) | ak_dma_buf[2]);
        mpu_raw.mag_z = (int16_t)((ak_dma_buf[5] << 8) | ak_dma_buf[4]);
        /* ak_dma_buf[6] = ST2 — přečten DMA, DRDY flag resetován */

        dma_state = DMA_STATE_IDLE;
        mpu_raw.data_ready = 1;

        /* Parsuj ihned — výsledek bude v mpu_data viditelný v Live Expressions */
        MPU9250_Parse();
    }
}

/* ─── MPU9250_Parse ─────────────────────────────────────────────────────── */
/*
 * Převod surových int16_t hodnot na fyzikální jednotky:
 *
 *   accel [g]    = raw / ACCEL_SENSITIVITY
 *   gyro  [°/s]  = raw / GYRO_SENSITIVITY
 *   mag   [μT]   = raw * MAG_SENSITIVITY
 *   temp  [°C]   = (raw - 0) / 333.87 + 21.0   (dle MPU-9250 datasheetu)
 */
void MPU9250_Parse(void)
{
    mpu_data.accel_x = (float)mpu_raw.accel_x / ACCEL_SENSITIVITY;
    mpu_data.accel_y = (float)mpu_raw.accel_y / ACCEL_SENSITIVITY;
    mpu_data.accel_z = (float)mpu_raw.accel_z / ACCEL_SENSITIVITY;

    mpu_data.gyro_x  = (float)mpu_raw.gyro_x  / GYRO_SENSITIVITY;
    mpu_data.gyro_y  = (float)mpu_raw.gyro_y  / GYRO_SENSITIVITY;
    mpu_data.gyro_z  = (float)mpu_raw.gyro_z  / GYRO_SENSITIVITY;

    mpu_data.mag_x   = (float)mpu_raw.mag_x   * MAG_SENSITIVITY;
    mpu_data.mag_y   = (float)mpu_raw.mag_y   * MAG_SENSITIVITY;
    mpu_data.mag_z   = (float)mpu_raw.mag_z   * MAG_SENSITIVITY;

    mpu_data.temp_c  = ((float)mpu_raw.temp_raw / TEMP_SENSITIVITY) + TEMP_OFFSET;

    mpu_raw.data_ready = 0;
}

/* ─── MPU9250_TIM_PeriodCallback ────────────────────────────────────────── */
void MPU9250_TIM_PeriodCallback(void)
{
    MPU9250_StartDMA();
}
