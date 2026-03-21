This involves communication with the Flysky i6-ab remote control. 
I am not the author of ibus.c and ibus.h.

 Communication takes place via USART.

 Setting up Cubemx :

 USART 2 - Asynchronous DMA Circular mode - priority high

 Setting up main.c :

 #include ibus.h

 /* USER CODE BEGIN PV */

uint16_t ibus_data[IBUS_USER_CHANNELS];

 /* USER CODE END PV */
.
.
/* USER CODE BEGIN PFP */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

/* USER CODE END PFP */
.
.
  /* USER CODE BEGIN 2 */

	 ibus_init();

  /* USER CODE END 2 */
.
.
 while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();
    /* USER CODE BEGIN 3 */

    Update_iBus_Data();
    HAL_Delay(10);
  }
.
.
.
/*USER CODE BEGIN 4 */
void Update_iBus_Data(void)
{
    static uint32_t error_count = 0;

    if (ibus_read(ibus_data))
    {
        ibus_reset_failsafe();
        raw_throttle = ibus_data[2];
        error_count = 0;
    }
    else
    {
        ibus_soft_failsafe(ibus_data, 10);

        if(++error_count > 100)
        {
            ibus_restart_prijmu(); 
            error_count = 0;
        }
    }
}