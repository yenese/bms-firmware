/** @file fake_hal.c
 *
 * @brief Sahte HAL gövdeleri. Flash alanı, BSP doğrudan adresten okuduğu için gerçek adresine (0x08040000) eşlenir.
 *
 * Geri çağrı yardımcıları (fake_hal_adc_complete, fake_hal_uart_receive_byte) zayıf bildirimle bağlanır; ilgili
 * BSP dosyasını derlemeyen süitlerde bağlantı hatası vermez.
 */

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#include "bms_test.h"
#include "fake_hal.h"
#include "adc.h"
#include "fdcan.h"
#include "i2c.h"
#include "iwdg.h"
#include "tim.h"
#include "usart.h"

extern void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) __attribute__((weak));
extern void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) __attribute__((weak));

fake_hal_t    fake_hal;
GPIO_TypeDef  fake_gpio_ports[5];
FLASH_TypeDef fake_flash_regs;

static I2C_TypeDef i2c1_regs;

ADC_HandleTypeDef   hadc1;
FDCAN_HandleTypeDef hfdcan1;
I2C_HandleTypeDef   hi2c1 = { &i2c1_regs };
IWDG_HandleTypeDef  hiwdg;
TIM_HandleTypeDef   htim1;
TIM_HandleTypeDef   htim7;
UART_HandleTypeDef  huart1;

static uint8_t *flash_memory;

uint8_t *fake_hal_flash_memory(void)
{
    if (flash_memory == NULL)
    {
#ifdef _WIN32
        flash_memory = VirtualAlloc((void *)(uintptr_t)FAKE_HAL_FLASH_BASE, FAKE_HAL_FLASH_SIZE,
                                    MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
        flash_memory = mmap((void *)(uintptr_t)FAKE_HAL_FLASH_BASE, FAKE_HAL_FLASH_SIZE, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
#endif
        if ((uintptr_t)flash_memory != (uintptr_t)FAKE_HAL_FLASH_BASE)
        {
            fprintf(stderr, "fake_hal: flash alanı 0x%lX adresine eşlenemedi\n", FAKE_HAL_FLASH_BASE);
            exit(3);
        }
    }
    return flash_memory;
}

void fake_hal_reset(void)
{
    memset(&fake_hal, 0, sizeof(fake_hal));
    memset(fake_gpio_ports, 0, sizeof(fake_gpio_ports));
    memset(fake_hal_flash_memory(), 0xFF, FAKE_HAL_FLASH_SIZE);
    memset(&hfdcan1, 0, sizeof(hfdcan1));
    memset(&htim1, 0, sizeof(htim1));
    memset(&htim7, 0, sizeof(htim7));
    htim1.channel_state = HAL_TIM_CHANNEL_STATE_READY;
    i2c1_regs.CR1 = I2C_CR1_PE;
    fake_flash_regs.OPTR = FLASH_OPTR_DBANK;
    fake_flash_regs.ECCR = 0U;
    fake_hal.vrefint_cal = 1652U;
    fake_hal.flash_program_fail_after = -1;
    fake_hal.can_tx_free = 3U;
}

__attribute__((constructor)) static void fake_hal_register(void)
{
    bms_test_add_reset(fake_hal_reset);
}

uint32_t HAL_GetTick(void)
{
    return fake_hal.tick_ms;
}

void HAL_Delay(uint32_t ms)
{
    fake_hal.delay_calls++;
    fake_hal.delay_total_ms += ms;
    fake_hal.tick_ms += ms;
}

void fake_hal_set_tick(uint32_t ms)
{
    fake_hal.tick_ms = ms;
}

void fake_hal_advance_tick(uint32_t ms)
{
    fake_hal.tick_ms += ms;
}

void Error_Handler(void)
{
    bms_test_fail(__FILE__, __LINE__, "Error_Handler çağrıldı");
}

uint32_t __get_PRIMASK(void)
{
    return fake_hal.primask;
}

void __set_PRIMASK(uint32_t primask)
{
    fake_hal.primask = primask;
}

void __disable_irq(void)
{
    fake_hal.primask = 1U;
    fake_hal.irq_disable_count++;
}

void __enable_irq(void)
{
    fake_hal.primask = 0U;
}

void __DSB(void)
{
    if (fake_hal.dsb_hook != NULL)
    {
        fake_hal.dsb_hook();
    }
}

void NVIC_SystemReset(void)
{
    fake_hal.system_reset_count++;
    if (fake_hal.system_reset_hook != NULL)
    {
        fake_hal.system_reset_hook();
    }
}

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    fake_hal.gpio_write_count++;
    if (state == GPIO_PIN_SET)
    {
        port->ODR |= pin;
        port->IDR |= pin;
    }
    else
    {
        port->ODR &= ~(uint32_t)pin;
        port->IDR &= ~(uint32_t)pin;
    }
}

GPIO_PinState HAL_GPIO_ReadPin(const GPIO_TypeDef *port, uint16_t pin)
{
    return ((port->IDR & pin) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin)
{
    fake_hal.gpio_toggle_count++;
    port->ODR ^= pin;
    port->IDR ^= pin;
}

void fake_hal_gpio_set_input(GPIO_TypeDef *port, uint16_t pin, bool high)
{
    if (high)
    {
        port->IDR |= pin;
    }
    else
    {
        port->IDR &= ~(uint32_t)pin;
    }
}

bool fake_hal_gpio_output(const GPIO_TypeDef *port, uint16_t pin)
{
    return (port->ODR & pin) != 0U;
}

uint32_t fake_hal_vdda_mv(uint32_t vrefint_data, uint32_t resolution)
{
    (void)resolution;
    return (FAKE_VREFINT_CAL_VREF_MV * (uint32_t)fake_hal.vrefint_cal) / vrefint_data;
}

HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *hadc, uint32_t single_diff)
{
    (void)hadc;
    (void)single_diff;
    fake_hal.adc_calibration_count++;
    return fake_hal.adc_calibration_status;
}

HAL_StatusTypeDef HAL_ADC_Start_DMA(ADC_HandleTypeDef *hadc, uint32_t *data, uint32_t length)
{
    (void)hadc;
    if (fake_hal.adc_dma_status == HAL_OK)
    {
        fake_hal.adc_dma_buffer = (uint16_t *)data;
        fake_hal.adc_dma_length = length;
    }
    return fake_hal.adc_dma_status;
}

void fake_hal_adc_complete(uint16_t pack, uint16_t current, uint16_t vrefint)
{
    if ((fake_hal.adc_dma_buffer == NULL) || (fake_hal.adc_dma_length < 3U) || (HAL_ADC_ConvCpltCallback == NULL))
    {
        bms_test_fail(__FILE__, __LINE__, "fake_hal_adc_complete: ADC DMA başlatılmamış");
    }
    fake_hal.adc_dma_buffer[0] = pack;
    fake_hal.adc_dma_buffer[1] = current;
    fake_hal.adc_dma_buffer[2] = vrefint;
    HAL_ADC_ConvCpltCallback(&hadc1);
}

HAL_StatusTypeDef HAL_TIM_Base_Start(TIM_HandleTypeDef *htim)
{
    (void)htim;
    fake_hal.tim_base_start_count++;
    return fake_hal.tim_base_status;
}

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel)
{
    (void)channel;
    fake_hal.pwm_start_count++;
    if (fake_hal.pwm_start_status == HAL_OK)
    {
        htim->channel_state = HAL_TIM_CHANNEL_STATE_BUSY;
    }
    return fake_hal.pwm_start_status;
}

HAL_StatusTypeDef HAL_TIM_PWM_Stop(TIM_HandleTypeDef *htim, uint32_t channel)
{
    (void)channel;
    fake_hal.pwm_stop_count++;
    if (fake_hal.pwm_stop_status == HAL_OK)
    {
        htim->channel_state = HAL_TIM_CHANNEL_STATE_READY;
    }
    return fake_hal.pwm_stop_status;
}

HAL_TIM_ChannelStateTypeDef HAL_TIM_GetChannelState(const TIM_HandleTypeDef *htim, uint32_t channel)
{
    (void)channel;
    return htim->channel_state;
}

void fake_hal_flash_clear_flag(uint32_t flag)
{
    fake_hal.flash_clear_flags |= flag;
    if (flag == FLASH_FLAG_ECCD)
    {
        fake_flash_regs.ECCR &= ~FLASH_ECCR_ECCD;
    }
}

HAL_StatusTypeDef HAL_FLASH_Unlock(void)
{
    if (fake_hal.flash_unlock_status == HAL_OK)
    {
        fake_hal.flash_unlocked = true;
    }
    return fake_hal.flash_unlock_status;
}

HAL_StatusTypeDef HAL_FLASH_Lock(void)
{
    fake_hal.flash_unlocked = false;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *init, uint32_t *page_error)
{
    fake_hal.flash_erase_count++;
    fake_hal.flash_last_erase = *init;
    *page_error = 0xFFFFFFFFU;
    if (!fake_hal.flash_unlocked)
    {
        return HAL_ERROR;
    }
    if (fake_hal.flash_erase_status != HAL_OK)
    {
        *page_error = init->Page;
        return fake_hal.flash_erase_status;
    }
    if (init->Banks == FLASH_BANK_2)
    {
        memset(&fake_hal_flash_memory()[init->Page * 2048U], 0xFF, init->NbPages * 2048U);
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data)
{
    static const uint64_t erased = UINT64_MAX;
    uint32_t offset = address - (uint32_t)FAKE_HAL_FLASH_BASE;

    (void)type;
    if (!fake_hal.flash_unlocked || ((address % 8U) != 0U) || (offset >= FAKE_HAL_FLASH_SIZE))
    {
        return HAL_ERROR;
    }
    if (fake_hal.flash_program_status != HAL_OK)
    {
        return fake_hal.flash_program_status;
    }
    if (fake_hal.flash_program_fail_after == 0)
    {
        return HAL_ERROR;
    }
    if (memcmp(&fake_hal_flash_memory()[offset], &erased, sizeof(erased)) != 0)
    {
        return HAL_ERROR;
    }
    memcpy(&fake_hal_flash_memory()[offset], &data, sizeof(data));
    fake_hal.flash_program_count++;
    if (fake_hal.flash_program_fail_after > 0)
    {
        fake_hal.flash_program_fail_after--;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FDCAN_Init(FDCAN_HandleTypeDef *hfdcan)
{
    (void)hfdcan;
    return fake_hal.can_init_status;
}

HAL_StatusTypeDef HAL_FDCAN_ConfigFilter(FDCAN_HandleTypeDef *hfdcan, const FDCAN_FilterTypeDef *filter)
{
    (void)hfdcan;
    fake_hal.can_filter = *filter;
    return fake_hal.can_filter_status;
}

HAL_StatusTypeDef HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef *hfdcan, uint32_t non_matching_std,
                                               uint32_t non_matching_ext, uint32_t reject_remote_std,
                                               uint32_t reject_remote_ext)
{
    (void)hfdcan;
    (void)non_matching_std;
    (void)non_matching_ext;
    (void)reject_remote_std;
    (void)reject_remote_ext;
    return fake_hal.can_global_filter_status;
}

HAL_StatusTypeDef HAL_FDCAN_ActivateNotification(FDCAN_HandleTypeDef *hfdcan, uint32_t its, uint32_t buffers)
{
    (void)hfdcan;
    (void)buffers;
    fake_hal.can_notification_its = its;
    return fake_hal.can_notification_status;
}

HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef *hfdcan)
{
    (void)hfdcan;
    fake_hal.can_start_count++;
    if (fake_hal.can_start_status == HAL_OK)
    {
        fake_hal.can_protocol.BusOff = 0U;
    }
    return fake_hal.can_start_status;
}

HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef *hfdcan)
{
    (void)hfdcan;
    fake_hal.can_stop_count++;
    return fake_hal.can_stop_status;
}

uint32_t HAL_FDCAN_GetTxFifoFreeLevel(const FDCAN_HandleTypeDef *hfdcan)
{
    (void)hfdcan;
    return fake_hal.can_tx_free;
}

HAL_StatusTypeDef HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef *hfdcan, const FDCAN_TxHeaderTypeDef *header,
                                                const uint8_t *data)
{
    (void)hfdcan;
    if ((fake_hal.can_add_status == HAL_OK) && (fake_hal.can_tx_count < FAKE_HAL_CAN_LOG_SIZE))
    {
        fake_hal_can_tx_t *slot = &fake_hal.can_tx[fake_hal.can_tx_count++];

        slot->header = *header;
        memcpy(slot->data, data, (header->DataLength <= 8U) ? header->DataLength : 8U);
    }
    return fake_hal.can_add_status;
}

void fake_hal_can_push_rx(uint32_t id, uint32_t dlc_code, const uint8_t *data, uint32_t id_type, uint32_t frame_type)
{
    fake_hal_can_rx_t *slot = &fake_hal.can_rx[fake_hal.can_rx_head % FAKE_HAL_CAN_RX_SIZE];
    uint32_t length = (dlc_code <= 8U) ? dlc_code : 64U;

    memset(slot, 0, sizeof(*slot));
    slot->header.Identifier = id;
    slot->header.IdType = id_type;
    slot->header.RxFrameType = frame_type;
    slot->header.DataLength = dlc_code;
    if (data != NULL)
    {
        memcpy(slot->data, data, length);
    }
    fake_hal.can_rx_head++;
}

uint32_t HAL_FDCAN_GetRxFifoFillLevel(const FDCAN_HandleTypeDef *hfdcan, uint32_t fifo)
{
    (void)hfdcan;
    (void)fifo;
    return fake_hal.can_rx_head - fake_hal.can_rx_tail;
}

HAL_StatusTypeDef HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef *hfdcan, uint32_t location,
                                         FDCAN_RxHeaderTypeDef *header, uint8_t *data)
{
    const fake_hal_can_rx_t *slot;

    (void)hfdcan;
    (void)location;
    if ((fake_hal.can_get_rx_status != HAL_OK) || (fake_hal.can_rx_head == fake_hal.can_rx_tail))
    {
        return HAL_ERROR;
    }
    slot = &fake_hal.can_rx[fake_hal.can_rx_tail % FAKE_HAL_CAN_RX_SIZE];
    *header = slot->header;
    memcpy(data, slot->data, (slot->header.DataLength <= 8U) ? slot->header.DataLength : 64U);
    fake_hal.can_rx_tail++;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FDCAN_GetProtocolStatus(const FDCAN_HandleTypeDef *hfdcan, FDCAN_ProtocolStatusTypeDef *status)
{
    (void)hfdcan;
    *status = fake_hal.can_protocol;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FDCAN_GetErrorCounters(const FDCAN_HandleTypeDef *hfdcan, FDCAN_ErrorCountersTypeDef *counters)
{
    (void)hfdcan;
    *counters = fake_hal.can_errors;
    return HAL_OK;
}

void fake_hal_i2c_enable(I2C_HandleTypeDef *hi2c, bool on)
{
    if (on)
    {
        hi2c->Instance->CR1 |= I2C_CR1_PE;
        fake_hal.i2c_enable_count++;
    }
    else
    {
        hi2c->Instance->CR1 &= ~I2C_CR1_PE;
        fake_hal.i2c_disable_count++;
    }
}

static HAL_StatusTypeDef i2c_record(fake_hal_i2c_op_t op, uint16_t address, uint16_t mem_address, uint16_t size,
                                    uint32_t timeout)
{
    fake_hal.i2c_count++;
    fake_hal.i2c_last_op = op;
    fake_hal.i2c_address = address;
    fake_hal.i2c_mem_address = mem_address;
    fake_hal.i2c_size = size;
    fake_hal.i2c_timeout = timeout;
    return fake_hal.i2c_status;
}

static uint16_t i2c_clip(uint16_t size)
{
    return (size < FAKE_HAL_I2C_BUF_SIZE) ? size : (uint16_t)FAKE_HAL_I2C_BUF_SIZE;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint16_t address, uint8_t *data, uint16_t size,
                                          uint32_t timeout)
{
    (void)hi2c;
    memcpy(fake_hal.i2c_tx, data, i2c_clip(size));
    return i2c_record(FAKE_HAL_I2C_TRANSMIT, address, 0U, size, timeout);
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint16_t address, uint8_t *data, uint16_t size,
                                         uint32_t timeout)
{
    HAL_StatusTypeDef status = i2c_record(FAKE_HAL_I2C_RECEIVE, address, 0U, size, timeout);

    (void)hi2c;
    if (status == HAL_OK)
    {
        memcpy(data, fake_hal.i2c_rx, i2c_clip(size));
    }
    return status;
}

HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *hi2c, uint16_t address, uint16_t mem_address,
                                   uint16_t mem_size, uint8_t *data, uint16_t size, uint32_t timeout)
{
    HAL_StatusTypeDef status = i2c_record(FAKE_HAL_I2C_MEM_READ, address, mem_address, size, timeout);

    (void)hi2c;
    (void)mem_size;
    if (status == HAL_OK)
    {
        memcpy(data, fake_hal.i2c_rx, i2c_clip(size));
    }
    return status;
}

HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *hi2c, uint16_t address, uint16_t mem_address,
                                    uint16_t mem_size, uint8_t *data, uint16_t size, uint32_t timeout)
{
    (void)hi2c;
    (void)mem_size;
    memcpy(fake_hal.i2c_tx, data, i2c_clip(size));
    return i2c_record(FAKE_HAL_I2C_MEM_WRITE, address, mem_address, size, timeout);
}

HAL_StatusTypeDef HAL_IWDG_Refresh(IWDG_HandleTypeDef *handle)
{
    (void)handle;
    fake_hal.iwdg_refresh_count++;
    return fake_hal.iwdg_status;
}

void MX_IWDG_Init(void)
{
    fake_hal.iwdg_init_count++;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t size, uint32_t timeout)
{
    uint32_t i;

    (void)huart;
    fake_hal.uart_tx_timeout = timeout;
    if (fake_hal.uart_tx_status == HAL_OK)
    {
        for (i = 0U; (i < size) && (fake_hal.uart_tx_len < (FAKE_HAL_UART_BUF_SIZE - 1U)); i++)
        {
            fake_hal.uart_tx[fake_hal.uart_tx_len++] = data[i];
        }
    }
    return fake_hal.uart_tx_status;
}

HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *huart, uint8_t *data, uint16_t size)
{
    (void)huart;
    (void)size;
    fake_hal.uart_rx_arm_count++;
    if (fake_hal.uart_rx_status == HAL_OK)
    {
        fake_hal.uart_rx_target = data;
    }
    return fake_hal.uart_rx_status;
}

void fake_hal_uart_receive_byte(uint8_t byte)
{
    if ((fake_hal.uart_rx_target == NULL) || (HAL_UART_RxCpltCallback == NULL))
    {
        bms_test_fail(__FILE__, __LINE__, "fake_hal_uart_receive_byte: alma kurulmamış");
    }
    *fake_hal.uart_rx_target = byte;
    HAL_UART_RxCpltCallback(&huart1);
}

void fake_hal_uart_clear_flag(UART_HandleTypeDef *huart, uint32_t flags)
{
    (void)huart;
    fake_hal.uart_clear_flags |= flags;
}
