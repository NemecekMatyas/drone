/*
 * neo7m.c
 *
 *  Created on: Mar 24, 2026
 *      Author: matya
 */
#include "neo7m.h"
#include <string.h>
#include <stdlib.h>

// Skutečné vytvoření proměnných v paměti
char last_raw_sentence[100];
float latitude = 0.0f;
float longitude = 0.0f;
uint8_t fix_quality = 0;
uint8_t satellites_tracked = 0;

// Privátní proměnné pro chod UARTu
uint8_t rx_byte;
char rx_buffer[100];
uint8_t rx_index = 0;
uint8_t msg_ready = 0;

// Pointer na UART, který modulu předáme z main.c
static UART_HandleTypeDef *gps_huart;

// Původní funkce pro rozkouskování dat (ponecháno přesně jak jsi měl)
void get_nmea_field(char* sentence, uint8_t field_num, char* output) {
    uint8_t current_field = 0;
    uint16_t i = 0, j = 0;

    while(sentence[i] != '\0' && sentence[i] != '*') {
        if (sentence[i] == ',') {
            current_field++;
            if (current_field > field_num) break;
        } else if (current_field == field_num) {
            output[j++] = sentence[i];
        }
        i++;
    }
    output[j] = '\0';
}

// Původní funkce pro převod souřadnic
float convert_to_degrees(char* raw_coord) {
    if (strlen(raw_coord) < 4) return 0.0f;
    float raw = atof(raw_coord);
    int degrees = raw / 100;
    float minutes = raw - (degrees * 100);
    return degrees + (minutes / 60.0f);
}

// Původní hlavní parsovací funkce
void parse_gpgga() {
    char temp[20];


    get_nmea_field(rx_buffer, 6, temp);
    fix_quality = atoi(temp);

    get_nmea_field(rx_buffer, 7, temp);
    satellites_tracked = atoi(temp);

    if (fix_quality > 0) {
        get_nmea_field(rx_buffer, 2, temp);
        latitude = convert_to_degrees(temp);
        get_nmea_field(rx_buffer, 3, temp);
        if (temp[0] == 'S') latitude = -latitude;

        get_nmea_field(rx_buffer, 4, temp);
        longitude = convert_to_degrees(temp);
        get_nmea_field(rx_buffer, 5, temp);
        if (temp[0] == 'W') longitude = -longitude;
    }
}

// Inicializace
void NEO7M_Init(UART_HandleTypeDef *huart) {
    gps_huart = huart; // Uložíme si, který UART používáme (huart6)
    __HAL_UART_CLEAR_OREFLAG(gps_huart);
    HAL_UART_Receive_IT(gps_huart, &rx_byte, 1);
}

// Tuto funkci budeme točit ve while(1)
void NEO7M_Process(void) {
    if (msg_ready) {
        msg_ready = 0;

        // PŘIDÁNO: Zkopíruje každou přijatou větu do Live Expressions,
        // ať vidíme, co si modul povídá, i když to není zrovna GPGGA.
        strcpy(last_raw_sentence, rx_buffer);

        // Zpracuje polohu jen ze zprávy GPGGA
        if (strncmp(rx_buffer, "$GPGGA", 6) == 0) {
            parse_gpgga();
        }
    }
}

// Zavolá se z HAL_UART_RxCpltCallback v main.c
void NEO7M_RxCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == gps_huart->Instance) {
        if (rx_byte == '\n') {
            rx_buffer[rx_index] = '\0';
            msg_ready = 1;
            rx_index = 0;
        } else if (rx_byte != '\r') {
            if (rx_index < sizeof(rx_buffer) - 1) {
                rx_buffer[rx_index++] = rx_byte;
            } else {
                rx_index = 0;
            }
        }
        HAL_UART_Receive_IT(gps_huart, &rx_byte, 1);
    }
}

// Zavolá se z HAL_UART_ErrorCallback v main.c
void NEO7M_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == gps_huart->Instance) {
        __HAL_UART_CLEAR_OREFLAG(huart);
        HAL_UART_Receive_IT(gps_huart, &rx_byte, 1);
    }
}

