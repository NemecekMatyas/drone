#include "wioe5.h"
#include <stdio.h>
#include <string.h>

// Proměnné jsou zamčené jen pro tento soubor
static char tx_buffer[100];
static uint8_t rx_buffer[100];

// Handle pro DMA z usart.c
extern DMA_HandleTypeDef hdma_usart3_rx;

void Telemetry_Init(UART_HandleTypeDef *huart) {
    // 0. BUDÍČEK: Pošleme prázdné AT. Modul se probere a srovná si rychlost linky.
    sprintf(tx_buffer, "AT\r\n");
    HAL_UART_Transmit(huart, (uint8_t*)tx_buffer, strlen(tx_buffer), 500);
    HAL_Delay(200);

    // 1. Přepnutí do P2P režimu
    sprintf(tx_buffer, "AT+MODE=TEST\r\n");
    HAL_UART_Transmit(huart, (uint8_t*)tx_buffer, strlen(tx_buffer), 500);
    HAL_Delay(200);

    // 2. Nastavení rádiových parametrů sítě
    sprintf(tx_buffer, "AT+TEST=RFCFG,868,SF7,250,8,8,14,ON,OFF,OFF\r\n");
    HAL_UART_Transmit(huart, (uint8_t*)tx_buffer, strlen(tx_buffer), 500);
    HAL_Delay(200);

    // 3. Tvrdé vyčištění přijímacích registrů STM32 (vymaže případné Overrun errory)
    uint32_t tmp = huart->Instance->SR;
    tmp = huart->Instance->DR;
    (void)tmp; // Jen abychom zabránili warningu od překladače

    // 4. Nastražíme DMA pošťáka pro poslech odpovědí z pozemní stanice
    HAL_UARTEx_ReceiveToIdle_DMA(huart, rx_buffer, sizeof(rx_buffer));
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
}

void Telemetry_SendTest(UART_HandleTypeDef *huart) {
    // Klasické odeslání zprávy s blokováním (na vysílání nemáme zapnuté DMA)
    sprintf(tx_buffer, "AT+TEST=TXLRPKT,\"AABB\"\r\n");
    HAL_UART_Transmit(huart, (uint8_t*)tx_buffer, strlen(tx_buffer), 1000);
}

void Telemetry_RxCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    // Tady přistanou data z pozemní stanice
    rx_buffer[Size] = '\0';

    // Znovu nastražíme DMA pro další příchozí zprávu
    HAL_UARTEx_ReceiveToIdle_DMA(huart, rx_buffer, sizeof(rx_buffer));
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
}
