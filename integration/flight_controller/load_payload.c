#include "lora_payload.h"
#include <stdio.h>
#include <string.h>

// --- EXTERNÍ PROMĚNNÉ Z TVÝCH OSTATNÍCH MODULŮ ---
extern float latitude;
extern float longitude;
extern uint8_t fix_quality;
extern uint8_t satellites_tracked;

#include "mpu9250.h"
extern volatile MPU9250_Data_t mpu_data;

#include "ibus.h"
extern uint16_t ibus_data[IBUS_USER_CHANNELS];

// --- HLAVNÍ FUNKCE PRO ODESLÁNÍ ---
void LoRa_Send_All_Data(UART_HandleTypeDef *huart) {
    char payload[256];      // Sem poskládáme text (CSV)
    char hex_payload[512];  // Sem uložíme převedený HEX (musí být 2x větší!)
    char at_command[600];   // Sem vložíme finální AT příkaz

    // 1. Zkompletujeme data do jednoho CSV stringu (stejné jako předtím)
    sprintf(payload, "%.5f,%.5f,%u,%u,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%u,%u,%u,%u",
            latitude, longitude, fix_quality, satellites_tracked,
            mpu_data.accel_x, mpu_data.accel_y, mpu_data.accel_z,
            mpu_data.gyro_x, mpu_data.gyro_y, mpu_data.gyro_z,
            mpu_data.mag_x, mpu_data.mag_y, mpu_data.mag_z,
            mpu_data.temp_c,
            ibus_data[0], ibus_data[1], ibus_data[2], ibus_data[3]);

    // 2. Převod textu na HEX (každý znak textu = 2 znaky v HEX)
    hex_payload[0] = '\0'; // Vyčistíme začátek
    for (int i = 0; i < strlen(payload); i++) {
        // Přidáme vždy dvoumístný HEX kód pro daný znak
        sprintf(&hex_payload[i * 2], "%02X", payload[i]);
    }

    // 3. Obalíme to do P2P formátu pro Wio-E5
    // Příkaz je: AT+TEST=TXLRPKT,"hex_data"
    sprintf(at_command, "AT+TEST=TXLRPKT,\"%s\"\r\n", hex_payload);

    // 4. Odešleme do UARTu modulu Wio-E5
    HAL_UART_Transmit(huart, (uint8_t*)at_command, strlen(at_command), 1000);
}
