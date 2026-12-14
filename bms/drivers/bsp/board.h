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
#include "iwdg.h"
#include "tim.h"
#include "usart.h"

#define BSP_I2C_AFE_HANDLE         	   (&hi2c1)
#define BSP_ADC_HANDLE                 (&hadc1)
#define BSP_ADC_TIM_HANDLE             (&htim7)
#define BSP_CAN_HANDLE                 (&hfdcan1)
#define BSP_UART_DBG_HANDLE            (&huart1)
#define BSP_TIM_BAL_HANDLE             (&htim1)
#define BSP_IWDG_HANDLE                (&hiwdg)

#define LED_HEARTBEAT_PORT              GPIOB
#define LED_HEARTBEAT_PIN               GPIO_PIN_10
#define LED_FAULT_PORT                  GPIOB
#define LED_FAULT_PIN                   GPIO_PIN_11
#define LED_DSG_PORT                    GPIOE
#define LED_DSG_PIN                     GPIO_PIN_2
#define LED_CHG_PORT                    GPIOE
#define LED_CHG_PIN                     GPIO_PIN_3
#define LED_BAL_PORT                    GPIOE
#define LED_BAL_PIN                     GPIO_PIN_4

#define FET_DSG_PORT                    GPIOC
#define FET_DSG_PIN                     GPIO_PIN_7
#define FET_CHG_PORT                    GPIOC
#define FET_CHG_PIN                     GPIO_PIN_8
#define FET_PRECHG_PORT                 GPIOC
#define FET_PRECHG_PIN                  GPIO_PIN_9

#define BOARD_MCU_LATCH_RST_PORT        GPIOC
#define BOARD_MCU_LATCH_RST_PIN         GPIO_PIN_10

#define BQ_RST_PORT                     GPIOC
#define BQ_RST_PIN                      GPIO_PIN_12
#define BQ_RST_PULSE_MS                 10U

#define L2_FAULT_PORT                   GPIOC
#define L2_FAULT_PIN                    GPIO_PIN_6
#define L2_FAULT_ACTIVE_LEVEL           GPIO_PIN_SET

#define BQ_ALERT_PORT                   GPIOC
#define BQ_ALERT_PIN                    GPIO_PIN_11
#define BQ_ALERT_ACTIVE_LEVEL           GPIO_PIN_RESET

#define BOARD_ADC_PACK_SENSE_CHANNEL    ADC_CHANNEL_1
#define BOARD_ADC_INA_CHANNEL           ADC_CHANNEL_2

#define ADC_DMA_IDX_PACK                0U
#define ADC_DMA_IDX_CURRENT             1U
#define ADC_DMA_IDX_VREFINT             2U
#define ADC_DMA_CHANNEL_COUNT           3U

#define ADC_CURRENT_OFFSET_MV           0U
#define ADC_CURRENT_MA_PER_PIN_MV       175U
#define ADC_PACK_SCALE_NUM              2295U
#define ADC_PACK_SCALE_DEN              100U

#define BOARD_TIM_BAL_CHANNEL           TIM_CHANNEL_1

/* Hücre ID'si ve BQ76952 hücre girişi. ID'nin son hanesi paketteki sıra:
 * 0xC1 = en alttaki hücre (paket eksi), 0xC8 = en üstteki. */
#define BOARD_CELL_1_ID                 0xC1U
#define BOARD_CELL_1_AFE_INPUT          1U      /* VC1  */
#define BOARD_CELL_2_ID                 0xC2U
#define BOARD_CELL_2_AFE_INPUT          2U      /* VC2  */
#define BOARD_CELL_3_ID                 0xC3U
#define BOARD_CELL_3_AFE_INPUT          3U      /* VC3  */
#define BOARD_CELL_4_ID                 0xC4U
#define BOARD_CELL_4_AFE_INPUT          4U      /* VC4  */
#define BOARD_CELL_5_ID                 0xC5U
#define BOARD_CELL_5_AFE_INPUT          5U      /* VC5  */
#define BOARD_CELL_6_ID                 0xC6U
#define BOARD_CELL_6_AFE_INPUT          6U      /* VC6  */
#define BOARD_CELL_7_ID                 0xC7U
#define BOARD_CELL_7_AFE_INPUT          7U      /* VC7  */
#define BOARD_CELL_8_ID                 0xC8U
#define BOARD_CELL_8_AFE_INPUT          16U     /* VC16 */

#define BOARD_CELL_IDS                  { BOARD_CELL_1_ID, BOARD_CELL_2_ID, BOARD_CELL_3_ID, BOARD_CELL_4_ID, \
                                          BOARD_CELL_5_ID, BOARD_CELL_6_ID, BOARD_CELL_7_ID, BOARD_CELL_8_ID }
#define BOARD_AFE_CELL_INPUTS           { BOARD_CELL_1_AFE_INPUT, BOARD_CELL_2_AFE_INPUT, BOARD_CELL_3_AFE_INPUT, \
                                          BOARD_CELL_4_AFE_INPUT, BOARD_CELL_5_AFE_INPUT, BOARD_CELL_6_AFE_INPUT, \
                                          BOARD_CELL_7_AFE_INPUT, BOARD_CELL_8_AFE_INPUT }

#define BOARD_AFE_SHUNT_UOHM            500U

#define BSP_FLASH_BASE                  0x08040000UL
#define BSP_FLASH_PAGE_SIZE             2048UL
#define BSP_FLASH_PAGE_COUNT            128UL

#endif /* BOARD_H */
