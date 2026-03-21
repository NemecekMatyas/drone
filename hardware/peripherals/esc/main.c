
/* USER CODE BEGIN PV */
volatile uint16_t raw_throttle = 1000;

//PWM for motors
float PWMMap;
/* USER CODE END PV */

  /* USER CODE BEGIN 2 */

	 //Timer for motor
	 HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */

    Update_Motor_PWM();

    HAL_Delay(10);
  }

/*USER CODE BEGIN 4*/
  // Ovládání motoru na základě aktuální hodnoty
void Update_Motor_PWM(void)
{
    uint16_t temp_throttle = raw_throttle;

    // Bezpečnostní limity (Safety Crop)
    if (temp_throttle < 1000) temp_throttle = 1000;
    if (temp_throttle > 2000) temp_throttle = 2000;

    // Zápis do Timeru (Timer 2, Kanál 2 dle vašeho CubeIDE)
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, temp_throttle);
}

/* USER CODE END 4 */