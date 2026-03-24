GPS - Jedná se o modul gps-NEO-7M. Je nastaven na satelity GPS, tedy global positioning system. 


PINOUT - používám STM32F407G-DISCOVERY board1 - uart6

pinout je tedy:
    GND -> GND
    VCC -> 3V
    RX -> PC6
    TX -> PC7

Co se týče nastavení CubeMX
    USART6 - BR - 9600, vše ostatní default, NVIC interrut enabled

main.c soubor

/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdlib.h>
#include "neo7m.h"
/* USER CODE END Includes */

/* USER CODE BEGIN 2 */

    NEO7M_Init(&huart6);

/* USER CODE END 2 */

  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */

    NEO7M_Process();

  }
/* USER CODE BEGIN 4 */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    NEO7M_RxCallback(huart);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    NEO7M_ErrorCallback(huart);
}

/* USER CODE END 4 */



