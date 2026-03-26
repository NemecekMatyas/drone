/*
 * lora_payload.h
 *
 *      Author: matya
 */

#ifndef LORA_PAYLOAD_H
#define LORA_PAYLOAD_H

#include "main.h"

// Funkce, která posbírá všechna data a odešle je přes Wio-E5
void LoRa_Send_All_Data(UART_HandleTypeDef *huart);

#endif /* LORA_PAYLOAD_H */
