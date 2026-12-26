/** @file fake_hal.h
 *
 * @brief BSP kaynaklarını host'ta derlemek için sahte STM32 HAL: tipler, sabitler, fonksiyonlar ve test kontrolü.
 *
 * Yalnız bms/ altındaki kodun kullandığı kadarı vardır. Durum `fake_hal` yapısındadır ve her testten önce
 * kendiliğinden sıfırlanır. HAL geri çağrıları (HAL_xxx_Callback) gerçek BSP dosyalarındadır; test onları
 * doğrudan çağırarak kesmeyi benzetir.
 */

#ifndef FAKE_HAL_H
#define FAKE_HAL_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef enum
{
    HAL_OK      = 0,
    HAL_ERROR   = 1,
    HAL_BUSY    = 2,
    HAL_TIMEOUT = 3
} HAL_StatusTypeDef;

uint32_t HAL_GetTick(void);
void     HAL_Delay(uint32_t ms);

uint32_t __get_PRIMASK(void);
void     __set_PRIMASK(uint32_t primask);
void     __disable_irq(void);
void     __enable_irq(void);
void     __DSB(void);
void     NVIC_SystemReset(void);

typedef struct
{
    uint32_t IDR;
    uint32_t ODR;
} GPIO_TypeDef;

typedef enum
{
    GPIO_PIN_RESET = 0,
    GPIO_PIN_SET   = 1
} GPIO_PinState;

extern GPIO_TypeDef fake_gpio_ports[5];

#define GPIOA (&fake_gpio_ports[0])
#define GPIOB (&fake_gpio_ports[1])
#define GPIOC (&fake_gpio_ports[2])
#define GPIOD (&fake_gpio_ports[3])
#define GPIOE (&fake_gpio_ports[4])

#define GPIO_PIN_0   ((uint16_t)0x0001U)
#define GPIO_PIN_1   ((uint16_t)0x0002U)
#define GPIO_PIN_2   ((uint16_t)0x0004U)
#define GPIO_PIN_3   ((uint16_t)0x0008U)
#define GPIO_PIN_4   ((uint16_t)0x0010U)
#define GPIO_PIN_5   ((uint16_t)0x0020U)
#define GPIO_PIN_6   ((uint16_t)0x0040U)
#define GPIO_PIN_7   ((uint16_t)0x0080U)
#define GPIO_PIN_8   ((uint16_t)0x0100U)
#define GPIO_PIN_9   ((uint16_t)0x0200U)
#define GPIO_PIN_10  ((uint16_t)0x0400U)
#define GPIO_PIN_11  ((uint16_t)0x0800U)
#define GPIO_PIN_12  ((uint16_t)0x1000U)
#define GPIO_PIN_13  ((uint16_t)0x2000U)
#define GPIO_PIN_14  ((uint16_t)0x4000U)
#define GPIO_PIN_15  ((uint16_t)0x8000U)

void          HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
GPIO_PinState HAL_GPIO_ReadPin(const GPIO_TypeDef *port, uint16_t pin);
void          HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin);
void          HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

typedef struct
{
    uint32_t unused;
} ADC_HandleTypeDef;

typedef enum
{
    HAL_TIM_CHANNEL_STATE_RESET = 0,
    HAL_TIM_CHANNEL_STATE_READY = 1,
    HAL_TIM_CHANNEL_STATE_BUSY  = 2
} HAL_TIM_ChannelStateTypeDef;

typedef struct
{
    HAL_TIM_ChannelStateTypeDef channel_state;
} TIM_HandleTypeDef;

#define ADC_SINGLE_ENDED      0x0000007FU
#define ADC_RESOLUTION_12B    0x00000000U
#define ADC_CHANNEL_1         1U
#define ADC_CHANNEL_2         2U
#define TIM_CHANNEL_1         0x00000000U

#define FAKE_VREFINT_CAL_VREF_MV 3000U

#define __HAL_ADC_CALC_VREFANALOG_VOLTAGE(vrefint_data, resolution) \
    fake_hal_vdda_mv((vrefint_data), (resolution))

uint32_t fake_hal_vdda_mv(uint32_t vrefint_data, uint32_t resolution);

HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *hadc, uint32_t single_diff);
HAL_StatusTypeDef HAL_ADC_Start_DMA(ADC_HandleTypeDef *hadc, uint32_t *data, uint32_t length);
void              HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc);

HAL_StatusTypeDef           HAL_TIM_Base_Start(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef           HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel);
HAL_StatusTypeDef           HAL_TIM_PWM_Stop(TIM_HandleTypeDef *htim, uint32_t channel);
HAL_TIM_ChannelStateTypeDef HAL_TIM_GetChannelState(const TIM_HandleTypeDef *htim, uint32_t channel);

#define __HAL_DBGMCU_FREEZE_TIM1() (fake_hal.tim1_frozen = true)

typedef struct
{
    uint32_t OPTR;
    uint32_t ECCR;
} FLASH_TypeDef;

extern FLASH_TypeDef fake_flash_regs;

#define FLASH (&fake_flash_regs)

#define FLASH_OPTR_DBANK               (1UL << 22)
#define FLASH_ECCR_BK_ECC              (1UL << 21)
#define FLASH_ECCR_SYSF_ECC            (1UL << 22)
#define FLASH_ECCR_ECCD                (1UL << 31)
#define FLASH_FLAG_ALL_ERRORS          0x0000C3FAUL
#define FLASH_FLAG_ECCD                FLASH_ECCR_ECCD
#define FLASH_TYPEERASE_PAGES          0x00000000U
#define FLASH_BANK_1                   0x00000001U
#define FLASH_BANK_2                   0x00000002U
#define FLASH_TYPEPROGRAM_DOUBLEWORD   0x00000001U

typedef struct
{
    uint32_t TypeErase;
    uint32_t Banks;
    uint32_t Page;
    uint32_t NbPages;
} FLASH_EraseInitTypeDef;

#define __HAL_FLASH_CLEAR_FLAG(flag) fake_hal_flash_clear_flag(flag)

void fake_hal_flash_clear_flag(uint32_t flag);

HAL_StatusTypeDef HAL_FLASH_Unlock(void);
HAL_StatusTypeDef HAL_FLASH_Lock(void);
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *init, uint32_t *page_error);
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data);

typedef struct
{
    uint32_t StdFiltersNbr;
} FDCAN_InitTypeDef;

typedef struct
{
    FDCAN_InitTypeDef Init;
} FDCAN_HandleTypeDef;

typedef struct
{
    uint32_t IdType;
    uint32_t FilterIndex;
    uint32_t FilterType;
    uint32_t FilterConfig;
    uint32_t FilterID1;
    uint32_t FilterID2;
} FDCAN_FilterTypeDef;

typedef struct
{
    uint32_t Identifier;
    uint32_t IdType;
    uint32_t TxFrameType;
    uint32_t DataLength;
    uint32_t ErrorStateIndicator;
    uint32_t BitRateSwitch;
    uint32_t FDFormat;
    uint32_t TxEventFifoControl;
    uint32_t MessageMarker;
} FDCAN_TxHeaderTypeDef;

typedef struct
{
    uint32_t Identifier;
    uint32_t IdType;
    uint32_t RxFrameType;
    uint32_t DataLength;
} FDCAN_RxHeaderTypeDef;

typedef struct
{
    uint32_t BusOff;
    uint32_t ErrorPassive;
    uint32_t Warning;
} FDCAN_ProtocolStatusTypeDef;

typedef struct
{
    uint32_t TxErrorCnt;
    uint32_t RxErrorCnt;
} FDCAN_ErrorCountersTypeDef;

#define FDCAN_STANDARD_ID                  0x00000000U
#define FDCAN_EXTENDED_ID                  0x40000000U
#define FDCAN_DATA_FRAME                   0x00000000U
#define FDCAN_REMOTE_FRAME                 0x20000000U
#define FDCAN_DLC_BYTES_0                  0x0U
#define FDCAN_DLC_BYTES_1                  0x1U
#define FDCAN_DLC_BYTES_2                  0x2U
#define FDCAN_DLC_BYTES_3                  0x3U
#define FDCAN_DLC_BYTES_4                  0x4U
#define FDCAN_DLC_BYTES_5                  0x5U
#define FDCAN_DLC_BYTES_6                  0x6U
#define FDCAN_DLC_BYTES_7                  0x7U
#define FDCAN_DLC_BYTES_8                  0x8U
#define FDCAN_DLC_BYTES_64                 0xFU
#define FDCAN_ESI_ACTIVE                   0x00000000U
#define FDCAN_BRS_OFF                      0x00000000U
#define FDCAN_CLASSIC_CAN                  0x00000000U
#define FDCAN_NO_TX_EVENTS                 0x00000000U
#define FDCAN_FILTER_MASK                  0x00000002U
#define FDCAN_FILTER_TO_RXFIFO0            0x00000001U
#define FDCAN_REJECT                       0x00000002U
#define FDCAN_REJECT_REMOTE                0x00000001U
#define FDCAN_RX_FIFO0                     0x00000040U
#define FDCAN_IT_RX_FIFO0_NEW_MESSAGE      0x00000001U
#define FDCAN_IT_RX_FIFO0_MESSAGE_LOST     0x00000004U
#define FDCAN_IT_BUS_OFF                   0x02000000U

HAL_StatusTypeDef HAL_FDCAN_Init(FDCAN_HandleTypeDef *hfdcan);
HAL_StatusTypeDef HAL_FDCAN_ConfigFilter(FDCAN_HandleTypeDef *hfdcan, const FDCAN_FilterTypeDef *filter);
HAL_StatusTypeDef HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef *hfdcan, uint32_t non_matching_std,
                                               uint32_t non_matching_ext, uint32_t reject_remote_std,
                                               uint32_t reject_remote_ext);
HAL_StatusTypeDef HAL_FDCAN_ActivateNotification(FDCAN_HandleTypeDef *hfdcan, uint32_t its, uint32_t buffers);
HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef *hfdcan);
HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef *hfdcan);
uint32_t          HAL_FDCAN_GetTxFifoFreeLevel(const FDCAN_HandleTypeDef *hfdcan);
HAL_StatusTypeDef HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef *hfdcan, const FDCAN_TxHeaderTypeDef *header,
                                                const uint8_t *data);
uint32_t          HAL_FDCAN_GetRxFifoFillLevel(const FDCAN_HandleTypeDef *hfdcan, uint32_t fifo);
HAL_StatusTypeDef HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef *hfdcan, uint32_t location,
                                         FDCAN_RxHeaderTypeDef *header, uint8_t *data);
HAL_StatusTypeDef HAL_FDCAN_GetProtocolStatus(const FDCAN_HandleTypeDef *hfdcan, FDCAN_ProtocolStatusTypeDef *status);
HAL_StatusTypeDef HAL_FDCAN_GetErrorCounters(const FDCAN_HandleTypeDef *hfdcan, FDCAN_ErrorCountersTypeDef *counters);
void              HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs);
void              HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef *hfdcan, uint32_t ErrorStatusITs);

typedef struct
{
    uint32_t CR1;
} I2C_TypeDef;

typedef struct
{
    I2C_TypeDef *Instance;
} I2C_HandleTypeDef;

#define I2C_CR1_PE              (1UL << 0)
#define I2C_MEMADD_SIZE_8BIT    0x00000001U

#define __HAL_I2C_DISABLE(handle) fake_hal_i2c_enable((handle), false)
#define __HAL_I2C_ENABLE(handle)  fake_hal_i2c_enable((handle), true)

void fake_hal_i2c_enable(I2C_HandleTypeDef *hi2c, bool on);

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint16_t address, uint8_t *data, uint16_t size,
                                          uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint16_t address, uint8_t *data, uint16_t size,
                                         uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *hi2c, uint16_t address, uint16_t mem_address,
                                   uint16_t mem_size, uint8_t *data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *hi2c, uint16_t address, uint16_t mem_address,
                                    uint16_t mem_size, uint8_t *data, uint16_t size, uint32_t timeout);

typedef struct
{
    uint32_t unused;
} IWDG_HandleTypeDef;

#define RCC_FLAG_BORRST    0x01U
#define RCC_FLAG_IWDGRST   0x02U

#define __HAL_DBGMCU_FREEZE_IWDG()    (fake_hal.iwdg_frozen = true)
#define __HAL_RCC_GET_FLAG(flag)      (((fake_hal.reset_flags & (flag)) != 0U) ? 1U : 0U)
#define __HAL_RCC_CLEAR_RESET_FLAGS() (fake_hal.reset_flags = 0U)

HAL_StatusTypeDef HAL_IWDG_Refresh(IWDG_HandleTypeDef *hiwdg);

typedef struct
{
    uint32_t unused;
} UART_HandleTypeDef;

#define UART_CLEAR_PEF    0x00000001U
#define UART_CLEAR_FEF    0x00000002U
#define UART_CLEAR_NEF    0x00000004U
#define UART_CLEAR_OREF   0x00000008U

#define __HAL_UART_CLEAR_FLAG(handle, flags) fake_hal_uart_clear_flag((handle), (flags))

void fake_hal_uart_clear_flag(UART_HandleTypeDef *huart, uint32_t flags);

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *huart, uint8_t *data, uint16_t size);
void              HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void              HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);

#define FAKE_HAL_FLASH_BASE        0x08040000UL
#define FAKE_HAL_FLASH_SIZE        (128UL * 2048UL)
#define FAKE_HAL_CAN_LOG_SIZE      64U
#define FAKE_HAL_CAN_RX_SIZE       64U
#define FAKE_HAL_I2C_BUF_SIZE      128U
#define FAKE_HAL_UART_BUF_SIZE     4096U

typedef struct
{
    FDCAN_RxHeaderTypeDef header;
    uint8_t               data[64];
} fake_hal_can_rx_t;

typedef struct
{
    FDCAN_TxHeaderTypeDef header;
    uint8_t               data[8];
} fake_hal_can_tx_t;

typedef enum
{
    FAKE_HAL_I2C_NONE,
    FAKE_HAL_I2C_TRANSMIT,
    FAKE_HAL_I2C_RECEIVE,
    FAKE_HAL_I2C_MEM_READ,
    FAKE_HAL_I2C_MEM_WRITE
} fake_hal_i2c_op_t;

typedef struct
{
    uint32_t tick_ms;
    uint32_t delay_calls;
    uint32_t delay_total_ms;

    uint32_t primask;
    uint32_t irq_disable_count;
    void   (*dsb_hook)(void);
    uint32_t system_reset_count;
    void   (*system_reset_hook)(void);

    uint32_t gpio_write_count;
    uint32_t gpio_toggle_count;

    HAL_StatusTypeDef adc_calibration_status;
    HAL_StatusTypeDef adc_dma_status;
    uint32_t          adc_calibration_count;
    uint16_t         *adc_dma_buffer;
    uint32_t          adc_dma_length;
    uint16_t          vrefint_cal;

    HAL_StatusTypeDef tim_base_status;
    HAL_StatusTypeDef pwm_start_status;
    HAL_StatusTypeDef pwm_stop_status;
    uint32_t          tim_base_start_count;
    uint32_t          pwm_start_count;
    uint32_t          pwm_stop_count;
    bool              tim1_frozen;

    bool              flash_unlocked;
    HAL_StatusTypeDef flash_unlock_status;
    HAL_StatusTypeDef flash_erase_status;
    HAL_StatusTypeDef flash_program_status;
    int32_t           flash_program_fail_after;
    uint32_t          flash_erase_count;
    uint32_t          flash_program_count;
    uint32_t          flash_clear_flags;
    FLASH_EraseInitTypeDef flash_last_erase;

    HAL_StatusTypeDef  can_init_status;
    HAL_StatusTypeDef  can_filter_status;
    HAL_StatusTypeDef  can_global_filter_status;
    HAL_StatusTypeDef  can_notification_status;
    HAL_StatusTypeDef  can_start_status;
    HAL_StatusTypeDef  can_stop_status;
    HAL_StatusTypeDef  can_add_status;
    HAL_StatusTypeDef  can_get_rx_status;
    uint32_t           can_start_count;
    uint32_t           can_stop_count;
    uint32_t           can_notification_its;
    FDCAN_FilterTypeDef can_filter;
    uint32_t           can_tx_free;
    fake_hal_can_tx_t  can_tx[FAKE_HAL_CAN_LOG_SIZE];
    uint32_t           can_tx_count;
    fake_hal_can_rx_t  can_rx[FAKE_HAL_CAN_RX_SIZE];
    uint32_t           can_rx_head;
    uint32_t           can_rx_tail;
    FDCAN_ProtocolStatusTypeDef can_protocol;
    FDCAN_ErrorCountersTypeDef  can_errors;

    HAL_StatusTypeDef i2c_status;
    fake_hal_i2c_op_t i2c_last_op;
    uint32_t          i2c_count;
    uint16_t          i2c_address;
    uint16_t          i2c_mem_address;
    uint16_t          i2c_size;
    uint32_t          i2c_timeout;
    uint8_t           i2c_tx[FAKE_HAL_I2C_BUF_SIZE];
    uint8_t           i2c_rx[FAKE_HAL_I2C_BUF_SIZE];
    uint32_t          i2c_disable_count;
    uint32_t          i2c_enable_count;

    HAL_StatusTypeDef iwdg_status;
    uint32_t          iwdg_refresh_count;
    uint32_t          iwdg_init_count;
    bool              iwdg_frozen;
    uint32_t          reset_flags;

    HAL_StatusTypeDef uart_tx_status;
    HAL_StatusTypeDef uart_rx_status;
    uint8_t           uart_tx[FAKE_HAL_UART_BUF_SIZE];
    uint32_t          uart_tx_len;
    uint32_t          uart_tx_timeout;
    uint8_t          *uart_rx_target;
    uint32_t          uart_rx_arm_count;
    uint32_t          uart_clear_flags;
} fake_hal_t;

extern fake_hal_t fake_hal;

void     fake_hal_reset(void);
void     fake_hal_set_tick(uint32_t ms);
void     fake_hal_advance_tick(uint32_t ms);
void     fake_hal_gpio_set_input(GPIO_TypeDef *port, uint16_t pin, bool high);
bool     fake_hal_gpio_output(const GPIO_TypeDef *port, uint16_t pin);
void     fake_hal_adc_complete(uint16_t pack, uint16_t current, uint16_t vrefint);
void     fake_hal_can_push_rx(uint32_t id, uint32_t dlc_code, const uint8_t *data, uint32_t id_type,
                              uint32_t frame_type);
void     fake_hal_uart_receive_byte(uint8_t byte);
uint8_t *fake_hal_flash_memory(void);

#endif /* FAKE_HAL_H */
