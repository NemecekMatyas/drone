/*
 * neo7m.h
 *
 *  Created on: Mar 24, 2026
 *      Author: matya
 */

#ifndef NEO7M_H
#define NEO7M_H

#include "stm32f4xx_hal.h"


extern char last_raw_sentence[100];
extern float latitude;
extern float longitude;
extern uint8_t fix_quality;
extern uint8_t satellites_tracked;


void NEO7M_Init(UART_HandleTypeDef *huart);
void NEO7M_Process(void);
void NEO7M_RxCallback(UART_HandleTypeDef *huart);
void NEO7M_ErrorCallback(UART_HandleTypeDef *huart);

#endif /* NEO7M_H */
