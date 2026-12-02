/** @file bsp_gpio.h
 *
 * @brief GPIO erişimi: LED ve FET çıkışlarını sürme, FET pin durumunu okuma.
 *
 * Çıkışlar aktif-yüksektir (LOW = kapalı). Geçersiz enum değeri verilirse çağrı
 * hiçbir şey yapmaz, fet_is_on() false döner. Başlık HAL tipi içermez.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

typedef enum
{
    LED_GREEN,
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

void led_on(led_t led);
void led_off(led_t led);
void led_toggle(led_t led);

void fet_on(fet_t fet);
void fet_off(fet_t fet);
bool fet_is_on(fet_t fet);

#endif /* BSP_GPIO_H */
