/*
 * wioe5.h
 *
 *  Created on: Mar 24, 2026
 *      Author: matya
 */

#ifndef INC_WIOE5_H_
#define INC_WIOE5_H_

#include "main.h" // Obsahuje definice HAL a UARTu

// Inicializuje LoRa modul a nastaví DMA poslech
void Telemetry_Init(UART_HandleTypeDef *huart);

// Odešle testovací zprávu "AABB" přes DMA
void Telemetry_SendTest(UART_HandleTypeDef *huart);

// Tuto funkci zavoláme z přerušení, když přijdou data
void Telemetry_RxCallback(UART_HandleTypeDef *huart, uint16_t Size);

#endif /* INC_WIOE5_H_ */
