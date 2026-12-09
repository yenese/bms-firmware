/** @file bsp_uart.c
 *
 * @brief Hata ayıklama UART'ı, HAL üzerinden. Alınan baytlar kesmede halka tampona yazılır.
 *
 * HAL'in alma ve hata geri çağrıları buradadır. Gönderme zaman aşımı 100 ms'dir.
 */

#include <string.h>

#include "bsp_uart.h"
#include "board.h"
#include "byte_queue.h"

#define UART_TX_TIMEOUT_MS 100U

static queue_t rx_queue;
static uint8_t rx_byte;

static bms_status_t hal_to_status(HAL_StatusTypeDef hal)
{
    switch (hal)
    {
    case HAL_OK:      return BMS_OK;
    case HAL_TIMEOUT: return BMS_ERR_TIMEOUT;
    case HAL_BUSY:    return BMS_ERR_BUSY;
    default:          return BMS_ERR_COMM;
    }
}

static bms_status_t start_receive(void)
{
    return hal_to_status(HAL_UART_Receive_IT(BSP_UART_DBG_HANDLE, &rx_byte, 1U));
}

bms_status_t bsp_uart_init(void)
{
    queue_init(&rx_queue);

    return start_receive();
}

bms_status_t bsp_uart_write(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U))
    {
        return BMS_ERR_PARAM;
    }

    return hal_to_status(HAL_UART_Transmit(BSP_UART_DBG_HANDLE, data, len, UART_TX_TIMEOUT_MS));
}

bms_status_t bsp_uart_write_str(const char *str)
{
    size_t len;

    if (str == NULL)
    {
        return BMS_ERR_PARAM;
    }

    len = strlen(str);
    if (len > UINT16_MAX)
    {
        return BMS_ERR_PARAM;
    }

    return bsp_uart_write((const uint8_t *)str, (uint16_t)len);
}

uint16_t bsp_uart_read(uint8_t *buffer, uint16_t len)
{
    return queue_read_data(&rx_queue, buffer, len);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == BSP_UART_DBG_HANDLE)
    {
        (void)queue_write_data(&rx_queue, &rx_byte, 1U);
        (void)start_receive();
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == BSP_UART_DBG_HANDLE)
    {
        __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_FEF | UART_CLEAR_NEF | UART_CLEAR_PEF);
        (void)start_receive();
    }
}
