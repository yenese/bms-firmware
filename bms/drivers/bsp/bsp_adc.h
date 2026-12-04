/** @file bsp_adc.h
 *
 * @brief Ham ADC verisi: PACK_N, akım yükseltecinin çıkışı ve VREFINT.
 *
 * Zamanlayıcı tetiklemeli 1 ms tarama; alanlar ham 12 bit sayılardır, ölçekleme ve ortalama
 * çağıranın işidir. seq her tamamlanan taramada bir artar, time_ms örneğin alındığı zamandır (ms).
 * Son örnek 10 ms'den eskiyse okuma BMS_ERR_TIMEOUT, henüz örnek yoksa BMS_ERR_STATE döndürür ve
 * çıkışa yazmaz. bsp_adc_init yalnızca bir kez çağrılır. bsp_adc_set_callback ile kaydedilen
 * fonksiyon DMA kesmesinde, her taramadan sonra çağrılır; NULL ile kaldırılır.
 */

#ifndef BSP_ADC_H
#define BSP_ADC_H

#include <stdint.h>

#include "bms_status.h"
#include "bms_types.h"

typedef struct
{
    uint16_t pack;
    uint16_t current;
    uint16_t vrefint;
    uint32_t seq;
    bms_time_ms_t time_ms;
} adc_raw_t;

bms_status_t bsp_adc_init(void);

bms_status_t bsp_adc_read_raw(adc_raw_t *raw);
void bsp_adc_set_callback(void (*cb)(void));
uint32_t bsp_adc_vdda_mv(uint16_t vrefint);

#endif /* BSP_ADC_H */
