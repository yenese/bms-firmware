/** @file bsp_gpio.h
 *
 * @brief GPIO erişimi: LED ve FET çıkışlarını sürme, FET pin durumunu okuma.
 *
 * Çıkışlar aktif-yüksektir (LOW = kapalı). Geçersiz enum değeri verilirse çağrı
 * hiçbir şey yapmaz, bsp_fet_is_on() false döner. Başlık HAL tipi içermez.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

typedef enum
{
    LED_HEARTBEAT,
    LED_RED,
    LED_COUNT
} led_t;

typedef enum
{
    FET_DSG,
    FET_CHG,
    FET_PRECHG,
    FET_COUNT
} fet_t;

void bsp_led_on(led_t led);
void bsp_led_off(led_t led);
void bsp_led_toggle(led_t led);

void bsp_fet_on(fet_t fet);
void bsp_fet_off(fet_t fet);
bool bsp_fet_is_on(fet_t fet);

#endif /* BSP_GPIO_H */
