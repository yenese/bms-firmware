/** @file bsp_uart.h
 *
 * @brief Hata ayıklama UART'ı: bloklayan gönderme, kesmeyle alma.
 *
 * Yalnızca geliştirme aracıdır; hiçbir koruma ya da işlev buna bağlanmaz.
 */

#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>

#include "bms_status.h"

bms_status_t bsp_uart_init(void);
bms_status_t bsp_uart_write(const uint8_t *data, uint16_t len);
bms_status_t bsp_uart_write_str(const char *str);
uint16_t bsp_uart_read(uint8_t *buffer, uint16_t len);

#endif /* BSP_UART_H */
