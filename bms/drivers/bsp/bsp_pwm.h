/** @file bsp_pwm.h
 *
 * @brief Share Bus balans saati (TIM1 CH1, PA8 BAL_CLK): aç / kapa.
 *
 * Frekans (200 kHz) ve doluluk (%40) CubeMX'te sabittir, ayar fonksiyonu yoktur. Açıkken tekrar
 * bsp_pwm_on() ve kapalıyken tekrar bsp_pwm_off() hata değildir, BMS_OK döner. Debug durdurmada
 * TIM1 donar. Başlık HAL tipi içermez.
 */

#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdbool.h>

#include "bms_status.h"

bms_status_t bsp_pwm_on(void);
bms_status_t bsp_pwm_off(void);
bool bsp_pwm_is_on(void);

#endif /* BSP_PWM_H */
