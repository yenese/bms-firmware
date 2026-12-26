/** @file fake_bsp_uart.c
 *
 * @brief bsp_uart.h sahtesi: gönderilenler metin tamponunda, alınacaklar testin kuyruğunda.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_uart_t fake_uart;

void fake_uart_reset(void)
{
    memset(&fake_uart, 0, sizeof(fake_uart));
}

__attribute__((constructor)) static void fake_uart_reset_register(void)
{
    bms_test_add_reset(fake_uart_reset);
}

void fake_uart_push_rx(const char *text)
{
    while ((*text != '\0') && ((fake_uart.rx_head - fake_uart.rx_tail) < FAKE_UART_RX_SIZE))
    {
        fake_uart.rx[fake_uart.rx_head % FAKE_UART_RX_SIZE] = (uint8_t)*text;
        fake_uart.rx_head++;
        text++;
    }
}

void fake_uart_clear_tx(void)
{
    fake_uart.tx_len = 0U;
    fake_uart.tx[0] = '\0';
}

const char *fake_uart_tx_text(void)
{
    return fake_uart.tx;
}

bms_status_t bsp_uart_init(void)
{
    if (fake_uart.init_status == BMS_OK)
    {
        fake_uart.initialized = true;
        fake_uart.rx_head = 0U;
        fake_uart.rx_tail = 0U;
    }
    return fake_uart.init_status;
}

bms_status_t bsp_uart_write(const uint8_t *data, uint16_t len)
{
    uint32_t i;

    if ((data == NULL) || (len == 0U))
    {
        return BMS_ERR_PARAM;
    }
    fake_uart.write_count++;
    if (fake_uart.write_status != BMS_OK)
    {
        return fake_uart.write_status;
    }
    for (i = 0U; (i < len) && (fake_uart.tx_len < (FAKE_UART_TX_SIZE - 1U)); i++)
    {
        fake_uart.tx[fake_uart.tx_len++] = (char)data[i];
    }
    fake_uart.tx[fake_uart.tx_len] = '\0';
    return BMS_OK;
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
    uint16_t count = 0U;

    if (buffer == NULL)
    {
        return 0U;
    }
    while ((count < len) && (fake_uart.rx_tail != fake_uart.rx_head))
    {
        buffer[count++] = fake_uart.rx[fake_uart.rx_tail % FAKE_UART_RX_SIZE];
        fake_uart.rx_tail++;
    }
    return count;
}
