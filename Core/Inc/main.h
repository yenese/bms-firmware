/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_DSG_Pin GPIO_PIN_2
#define LED_DSG_GPIO_Port GPIOE
#define LED_CHG_Pin GPIO_PIN_3
#define LED_CHG_GPIO_Port GPIOE
#define LED_BAL_Pin GPIO_PIN_4
#define LED_BAL_GPIO_Port GPIOE
#define PACK_SENSE_Pin GPIO_PIN_0
#define PACK_SENSE_GPIO_Port GPIOA
#define INA_ADC_Pin GPIO_PIN_1
#define INA_ADC_GPIO_Port GPIOA
#define LED_HEARTHBEAT_Pin GPIO_PIN_10
#define LED_HEARTHBEAT_GPIO_Port GPIOB
#define LED_FAULT_Pin GPIO_PIN_11
#define LED_FAULT_GPIO_Port GPIOB
#define FAULT_MCU_Pin GPIO_PIN_6
#define FAULT_MCU_GPIO_Port GPIOC
#define FAULT_MCU_EXTI_IRQn EXTI9_5_IRQn
#define MCU_EN_Pin GPIO_PIN_7
#define MCU_EN_GPIO_Port GPIOC
#define CHG_EN_Pin GPIO_PIN_8
#define CHG_EN_GPIO_Port GPIOC
#define PRECHG_EN_Pin GPIO_PIN_9
#define PRECHG_EN_GPIO_Port GPIOC
#define BAL_CLK_Pin GPIO_PIN_8
#define BAL_CLK_GPIO_Port GPIOA
#define DBG_UART_TX_Pin GPIO_PIN_9
#define DBG_UART_TX_GPIO_Port GPIOA
#define DBG_UART_RX_Pin GPIO_PIN_10
#define DBG_UART_RX_GPIO_Port GPIOA
#define CAN_RX_Pin GPIO_PIN_11
#define CAN_RX_GPIO_Port GPIOA
#define CAN_TX_Pin GPIO_PIN_12
#define CAN_TX_GPIO_Port GPIOA
#define AFE_SCL_Pin GPIO_PIN_15
#define AFE_SCL_GPIO_Port GPIOA
#define MCU_LATCH_RST_Pin GPIO_PIN_10
#define MCU_LATCH_RST_GPIO_Port GPIOC
#define BQ_ALERT_Pin GPIO_PIN_11
#define BQ_ALERT_GPIO_Port GPIOC
#define BQ_ALERT_EXTI_IRQn EXTI15_10_IRQn
#define BQ_RST_SHUT_Pin GPIO_PIN_12
#define BQ_RST_SHUT_GPIO_Port GPIOC
#define AFE_SDA_Pin GPIO_PIN_7
#define AFE_SDA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
