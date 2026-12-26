/** @file bsp_gpio.h
 *
 * @brief GPIO erişimi: LED ve FET çıkışlarını sürme, FET pin durumunu okuma, ham pin okuma.
 *
 * Çıkışlar aktif-yüksektir (LOW = kapalı). Geçersiz enum değeri verilirse çağrı
 * hiçbir şey yapmaz, bsp_fet_is_on() false, bsp_pin_read() 0 döner. bsp_pin_read() ham seviyeyi verir (HIGH 1, LOW 0), aktif seviye çevirisi yoktur. Başlık HAL tipi içermez.
 * bsp_latch_reset_on() PC10'u HIGH yapar: Katman 2 mandalı silinir ama HIGH kaldıkça 102 A donanım koruması
 * çalışmaz; kısa darbe dışında kullanılmaz, süreyi çağıran tutar.
 * bsp_bq_reset_pulse() PC12'yi 10 ms HIGH tutup LOW yapar (BQ76952 yeniden başlar); 1 s'den uzun HIGH BQ'yu
 * tamamen kapatır. Fonksiyon 10 ms sürmeden dönmez, yalnız görevden çağrılır. Bekleme
 * bsp_gpio_set_delay_function ile verilen fonksiyonla, verilmemişse (ya da NULL ise) HAL_Delay ile yapılır.
 * bsp_gpio_set_fault_callback ile kaydedilen fonksiyon PC6 yükselen kenarında,
 * bsp_gpio_set_alert_callback ile kaydedilen fonksiyon PC11 düşen kenarında kesmede çağrılır
 * (NULL ile kaldırılır); FET'e burada dokunulmaz, yalnız bildirim yapılır.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    LED_HEARTBEAT,
    LED_FAULT,
    LED_DSG,
    LED_CHG,
    LED_BAL,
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

void bsp_latch_reset_on(void);
void bsp_latch_reset_off(void);

void bsp_bq_reset_pulse(void);

void bsp_gpio_set_fault_callback(void (*cb)(void));
void bsp_gpio_set_alert_callback(void (*cb)(void));
void bsp_gpio_set_delay_function(void (*delay_ms)(uint32_t ms));

#endif /* BSP_GPIO_H */
