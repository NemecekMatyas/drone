/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "spi.h"
#include "usart.h"
#include "usb_host.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t rx_byte;
char rx_buffer[100];
uint8_t rx_index = 0;
uint8_t msg_ready = 0;

// === PROMĚNNÉ PRO LIVE EXPRESSIONS ===
char last_raw_sentence[100]; // Poslední zachycená zpráva
float latitude = 0.0f;       // Zeměpisná šířka (v desetinných stupních pro Google Maps)
float longitude = 0.0f;      // Zeměpisná délka (v desetinných stupních)
uint8_t fix_quality = 0;     // 0 = bez signálu, 1 = GPS fix, 2 = DGPS fix
uint8_t satellites_tracked = 0; // Počet viditelných satelitů
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Funkce, která vytáhne N-té pole oddělené čárkou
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

// Funkce pro rozkódování souřadnic z formátu DDMM.MMMMM do standardních stupňů
float convert_to_degrees(char* raw_coord) {
    if (strlen(raw_coord) < 4) return 0.0f;
    float raw = atof(raw_coord);
    int degrees = raw / 100;
    float minutes = raw - (degrees * 100);
    return degrees + (minutes / 60.0f);
}

// Hlavní parsovací funkce
void parse_gpgga() {
    char temp[20];

    // Uložení surové zprávy pro Live Expressions
    strcpy(last_raw_sentence, rx_buffer);

    // Zjištění kvality signálu (Pole 6 v GPGGA)
    get_nmea_field(rx_buffer, 6, temp);
    fix_quality = atoi(temp);

    // Zjištění počtu satelitů (Pole 7 v GPGGA)
    get_nmea_field(rx_buffer, 7, temp);
    satellites_tracked = atoi(temp);

    // Pokud máme GPS Fix (kvalita > 0), můžeme parsovat souřadnice
    if (fix_quality > 0) {
        // Latitude (Pole 2 a 3)
        get_nmea_field(rx_buffer, 2, temp);
        latitude = convert_to_degrees(temp);
        get_nmea_field(rx_buffer, 3, temp);
        if (temp[0] == 'S') latitude = -latitude; // Jižní polokoule je mínusová

        // Longitude (Pole 4 a 5)
        get_nmea_field(rx_buffer, 4, temp);
        longitude = convert_to_degrees(temp);
        get_nmea_field(rx_buffer, 5, temp);
        if (temp[0] == 'W') longitude = -longitude; // Západní polokoule je mínusová
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_USB_HOST_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */
  __HAL_UART_CLEAR_OREFLAG(&huart6); // Tohle nás prve zachránilo!
    HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */
    if (msg_ready) {
          msg_ready = 0; // Shodíme vlajku

          // Zkontrolujeme, jestli zpráva začíná na $GPGGA
          if (strncmp(rx_buffer, "$GPGGA", 6) == 0) {
              parse_gpgga();
          }
      }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enables the Clock Security System
  */
  HAL_RCC_EnableCSS();
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART6) {
        if (rx_byte == '\n') {
            rx_buffer[rx_index] = '\0'; // Ukončíme textový řetězec
            msg_ready = 1;              // Řekneme main smyčce, že je hotovo
            rx_index = 0;               // Připravíme se na novou větu
        } else if (rx_byte != '\r') {
            if (rx_index < sizeof(rx_buffer) - 1) {
                rx_buffer[rx_index++] = rx_byte;
            } else {
                rx_index = 0; // Ochrana proti přetečení pole
            }
        }
        // Spustíme poslech dalšího znaku
        HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART6) {
        // Pokud dojde k chybě (např. Overrun), smažeme ji a nahodíme příjem znovu
        __HAL_UART_CLEAR_OREFLAG(huart);
        HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
