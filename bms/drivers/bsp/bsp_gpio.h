/** @file bsp_gpio.h
 *
 * @brief GPIO erişimi: LED ve FET çıkışlarını sürme, FET pin durumunu okuma, ham pin okuma.
 *
 * Çıkışlar aktif-yüksektir (LOW = kapalı). Geçersiz enum değeri verilirse çağrı
 * hiçbir şey yapmaz, bsp_fet_is_on() false, bsp_pin_read() 0 döner. bsp_pin_read() ham seviyeyi verir (HIGH 1, LOW 0), aktif seviye çevirisi yoktur. Başlık HAL tipi içermez.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>
#include <stdint.h>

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

typedef enum
{
    PIN_L2_FAULT,
    PIN_BQ_ALERT,
    PIN_COUNT
} pin_t;

void bsp_led_on(led_t led);
void bsp_led_off(led_t led);
void bsp_led_toggle(led_t led);

void bsp_fet_on(fet_t fet);
void bsp_fet_off(fet_t fet);
bool bsp_fet_is_on(fet_t fet);

uint8_t bsp_pin_read(pin_t pin);

#endif /* BSP_GPIO_H */
