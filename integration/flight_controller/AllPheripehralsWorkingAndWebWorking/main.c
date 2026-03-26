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
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "usb_host.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/*-------------wioe5-------------------*/
#include <stdio.h>   // Pro sprintf
#include <string.h>  // Pro strlen
#include "wioe5.h"
/*-------------wioe5-------------------*/

/*-------------ibus-------------------*/
#include "ibus.h"
/*-------------ibus-------------------*/

/*-------------mpu9250-------------------*/
#include "mpu9250.h"
/*-------------mpu9250-------------------*/

/*-------------neo7m-------------------*/
#include <stdlib.h>
#include "neo7m.h"
/*-------------neo7m-------------------*/

/*-------------lora_payload-------------------*/
#include "lora_payload.h"
/*-------------lora_payload-------------------*/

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


/*-------------wioe5-------------------*/
extern DMA_HandleTypeDef hdma_usart3_rx;
uint32_t telemetry_counter = 0; // Počítadlo pro zpomalení odesílání dat

/*-------------wioe5-------------------*/

/*-------------ibus-------------------*/
uint16_t ibus_data[IBUS_USER_CHANNELS];
/*-------------ibus-------------------*/

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */
/*-------------ibus-------------------*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
/*-------------ibus-------------------*/
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void blink(int n) {
    for (int i = 0; i < n; i++) {
        HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_SET);
        HAL_Delay(200);
        HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);
        HAL_Delay(200);
    }
    HAL_Delay(800);
}

volatile uint8_t ibus_rx_flag = 0; // Nová vlajka pro nová data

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
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_USB_HOST_Init();
  MX_USART3_UART_Init();
  MX_USART6_UART_Init();
  MX_TIM6_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  /*-------------neo7m-------------------*/
  NEO7M_Init(&huart6);
  /*-------------neo7m-------------------*/

  /*-------------ibus-------------------*/
  ibus_init();
  /*-------------ibus-------------------*/

  /*-------------wioe5-------------------*/
  Telemetry_Init(&huart3);
  /*-------------wioe5-------------------*/

  /*-------------mpu9250-------------------*/

  if (MPU9250_Init() != HAL_OK) {
      blink(1);  // 3x blik = Init selhal
      while(1) { blink(1); }
  }

  HAL_TIM_Base_Start_IT(&htim6);
  /*-------------mpu9250-------------------*/

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */

    /*-------------ibus-------------------*/
    Update_iBus_Data();
    /*-------------ibus-------------------*/

    /*-------------neo7m-------------------*/
    NEO7M_Process();
    /*-------------neo7m-------------------*/

    /*-------------wioe5-------------------*/

    if (mpu_raw.data_ready == 1) {

            telemetry_counter++;
            if (telemetry_counter >= 50) {

            	LoRa_Send_All_Data(&huart3);

                telemetry_counter = 0;
            }
            mpu_raw.data_ready = 0;
        }

      }

    /*-------------wioe5-------------------*/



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

/*-------------ibus-------------------*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	/*-------------neo7m-------------------*/
	NEO7M_RxCallback(huart);
	/*-------------neo7m-------------------*/

    if(huart == IBUS_UART) {
        ibus_rx_flag = 1;
    }
}

// Úprava 2: Zpracujeme data JEN když je vlajka nahoře
void Update_iBus_Data(void)
{
    static uint32_t error_count = 0;

    // Čekáme, dokud DMA nedopíše celých 32 bytů
    if (ibus_rx_flag == 1)
    {
        ibus_rx_flag = 0; // Vlajku hned stáhneme

        if (ibus_read(ibus_data))
        {
            ibus_reset_failsafe();
            error_count = 0;
        }
        else
        {
            // Pokud přišla data, ale checksum nesedí
            ibus_soft_failsafe(ibus_data, 10);

            if(++error_count > 10)
            {
                ibus_restart_prijmu();
                error_count = 0;
            }
        }
    }
}
/*-------------ibus-------------------*/


/*-------------wioe5-------------------*/
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART3) {
        // Přesměrujeme zpracování k nám do modulu
        Telemetry_RxCallback(huart, Size);
    }
}
/*-------------wioe5-------------------*/

/*-------------mpu9250-------------------*/
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c) {
    MPU9250_DMA_RxCpltCallback(hi2c);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM6) {
        MPU9250_TIM_PeriodCallback();
    }
}

/*-------------mpu9250-------------------*/

/*-------------neo7m-------------------*/
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    NEO7M_ErrorCallback(huart);
}
/*-------------neo7m-------------------*/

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
