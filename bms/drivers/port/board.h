/** @file board.h
 *
 * @brief Kart eşlemesi: mantıksal hat -> HAL tutamacı, port ve pin.
 *
 * Kaynak: donanım şartnamesi Rev 3.4 (29.11.2026). Kodun donanımla bağlandığı tek yer.
 */

#ifndef BOARD_H
#define BOARD_H

#include "main.h"
#include "adc.h"
#include "fdcan.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"

#define PORT_I2C_BUS_AFE_HANDLE         (&hi2c1)
#define PORT_SPI_FRAM_HANDLE            (&hspi1)
#define PORT_ADC_HANDLE                 (&hadc1)
#define PORT_CAN_HANDLE                 (&hfdcan1)
#define PORT_UART_DBG_HANDLE            (&huart1)
#define PORT_TIM_BAL_HANDLE             (&htim1)

#define BOARD_LED_OK_PORT               GPIOB
#define BOARD_LED_OK_PIN                GPIO_PIN_10
#define BOARD_LED_FAULT_PORT            GPIOB
#define BOARD_LED_FAULT_PIN             GPIO_PIN_11
#define BOARD_FRAM_CS_PORT              GPIOB
#define BOARD_FRAM_CS_PIN               GPIO_PIN_12
#define BOARD_MCU_EN_PORT               GPIOC
#define BOARD_MCU_EN_PIN                GPIO_PIN_7
#define BOARD_CHG_EN_PORT               GPIOC
#define BOARD_CHG_EN_PIN                GPIO_PIN_8
#define BOARD_PRECHG_EN_PORT            GPIOC
#define BOARD_PRECHG_EN_PIN             GPIO_PIN_9
#define BOARD_MCU_LATCH_RST_PORT        GPIOC
#define BOARD_MCU_LATCH_RST_PIN         GPIO_PIN_10
#define BOARD_BQ_RST_SHUT_PORT          GPIOC
#define BOARD_BQ_RST_SHUT_PIN           GPIO_PIN_12

#define BOARD_FAULT_MCU_PORT            GPIOC
#define BOARD_FAULT_MCU_PIN             GPIO_PIN_6
#define BOARD_BQ_ALERT_PORT             GPIOC
#define BOARD_BQ_ALERT_PIN              GPIO_PIN_11

#define BOARD_ADC_PACK_SENSE_CHANNEL    ADC_CHANNEL_1
#define BOARD_ADC_INA_CHANNEL           ADC_CHANNEL_2

#define BOARD_TIM_BAL_CHANNEL           TIM_CHANNEL_1

#define BOARD_AFE_CELL_INPUTS           { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 16U }

#endif /* BOARD_H */
