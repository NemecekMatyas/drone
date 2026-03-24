# Telemetry

Iam using wio-e5 modul for communication with ground controll station and the drone itself.
WIO-e5 has its own way for communicating with other wio modules, so all we need to do is to setup UART commuication with STM32

#include <stdio.h>   // Pro sprintf
#include <string.h>  // Pro strlen
#include "wioe5.h"

/* USER CODE BEGIN PV */
extern DMA_HandleTypeDef hdma_usart3_rx;
/* USER CODE END PV */

/* USER CODE BEGIN 0 */
void blink(int n) {
    for (int i = 0; i < n; i++) {
        HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_SET);
        HAL_Delay(200);
        HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);
        HAL_Delay(200);
    }
    HAL_Delay(800);  // pauza mezi skupinami bliknutí
}
/* USER CODE END 0 */

  /* USER CODE BEGIN 2 */
  Telemetry_Init(&huart3);
  /* USER CODE END 2 */

   /* USER CODE BEGIN 3 */

    Telemetry_SendTest(&huart3); // Odeslání testovací zprávy
        // Počkáme sekundu a pošleme znovu
        HAL_Delay(1000); // V BUDOUCNU SMAZAT - MOC DLOUHÁ DOBA ČEKÁNÍ

/* USER CODE BEGIN 4 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART3) {
        // Přesměrujeme zpracování k nám do modulu
        Telemetry_RxCallback(huart, Size);
    }
}
/* USER CODE END 4 */