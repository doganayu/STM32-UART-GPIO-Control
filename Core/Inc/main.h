/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

void Error_Handler(void);

/* Private defines -----------------------------------------------------------*/
#define USART_TX_Pin        GPIO_PIN_2   // PA2, UART TX
#define USART_TX_GPIO_Port  GPIOA
#define USART_RX_Pin        GPIO_PIN_3   // PA3, UART RX
#define USART_RX_GPIO_Port  GPIOA
#define OUT1_Pin            GPIO_PIN_5   // 1. çıkış, LD2 ledi
#define OUT1_GPIO_Port      GPIOA
#define OUT2_Pin            GPIO_PIN_6   // 2. çıkış, D12
#define OUT2_GPIO_Port      GPIOA

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
