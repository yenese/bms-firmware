/** @file measurement.h
 *
 * @brief Ölçüm modülü: ADC ve BQ76952 ölçümlerini birime çevirip iki çıktı yapısına doldurur.
 *
 * Birimler tam sayıdır: gerilim mV, akım mA (şarj +, deşarj -), sıcaklık 0,1 °C. meas_adc_t ADC
 * yolundan (akım yalnızca deşarjı görür, şarjda 0), meas_bq_t BQ76952'den gelir. Geçersiz turda
 * ölçüm alanları 0 ve valid false olur. Her *_step çağrısı çıktı parametresi NULL ise hiçbir şey
 * yapmaz. meas_bq_t.time_ms ve measured_while_balancing alanlarını measurement doldurmaz, çağıran yazar.
 * measured_while_balancing: hücre gerilimleri balans saati çalışırken ölçüldü. meas_adc_t.current_ma ham örnektir,
 * current_avg_ma son LIM_ADC_AVG_SAMPLES örneğin ortalamasıdır (geçersiz turda ortalama baştan başlar). TS2 ve TS3 yalnız bilgi içindir (CAN 0x104):
 * korumada kullanılmaz, takılı değilse ya da aralık dışıysa MEAS_NTC_NONE olur, turu geçersiz yapmaz.
 */

#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_types.h"

#define MEAS_CELL_COUNT BMS_CELLS_IN_SERIES
#define MEAS_TEMP_COUNT 2U
#define MEAS_TEMP_INT   0U
#define MEAS_TEMP_TS1   1U
#define MEAS_NTC_COUNT  2U
#define MEAS_NTC_TS2    0U
#define MEAS_NTC_TS3    1U
#define MEAS_NTC_NONE   INT16_MIN

typedef struct
{
    bms_ma_t      current_ma;                   /* akım, mA; yalnızca deşarjı görür (eksi), şarjda 0 */
    bms_ma_t      current_avg_ma;
    bms_pack_mv_t pack_n_mv;                    /* PACK_N düğüm gerilimi, mV (PA0, R26/R27 bölücü); paket gerilimi değil, FET'ler açıkken ~0 V */
    uint32_t      seq;                          /* ADC tarama sayacı; kaçan örnek buradan anlaşılır */
    bms_time_ms_t time_ms;                      /* örneğin alındığı zaman, ms (açılıştan beri) */
    bool          valid;                        /* true: bu turun verisi düzgün */
} meas_adc_t;

typedef struct
{
    bms_cell_mv_t   cell_mv[MEAS_CELL_COUNT];   /* 8 hücrenin gerilimi, mV */
    bms_pack_mv_t   stack_mv;                   /* BQ'nun ölçtüğü paket gerilimi, mV */
    bms_ma_t        current_ma;                 /* akım, mA; şarj +, deşarj − */
    int32_t         passed_charge_mah;          /* BQ'nun saydığı geçen yük, mAh */
    uint32_t        passed_time_s;              /* geçen yükün sayıldığı süre, s */
    bms_deci_degc_t temp_dc[MEAS_TEMP_COUNT];   /* sıcaklık, 0,1 °C; [MEAS_TEMP_INT] kart içi, [MEAS_TEMP_TS1] hücre NTC'si */
    bms_deci_degc_t ntc_dc[MEAS_NTC_COUNT];     /* TS2 ve TS3, 0,1 °C; tur başına biri yenilenir; veri yoksa MEAS_NTC_NONE */
    bms_time_ms_t   time_ms;                    /* ölçümün alındığı zaman, ms (Afe görevi yazar) */
    bool            valid;                      /* true: bu turun verisi düzgün */
    bool            measured_while_balancing;
} meas_bq_t;

typedef struct
{
    uint16_t alarm_status;                      /* BQ76952 ALARM_STATUS */
    uint8_t  safety_a;                          /* Safety Status A */
    uint8_t  safety_b;                          /* Safety Status B */
    uint8_t  safety_c;                          /* Safety Status C */
    uint8_t  pf_a;                              /* PF Status A */
    uint8_t  pf_b;                              /* PF Status B */
    uint8_t  pf_c;                              /* PF Status C */
    uint8_t  pf_d;                              /* PF Status D */
    bool     valid;                             /* true: alarm durumu bu turda okunabildi */
} meas_bq_alarm_t;

void measurement_init(void);

void measurement_adc_step(meas_adc_t *adc_data);
void measurement_bq_step(meas_bq_t *bq_data);
void measurement_bq_alarm_step(meas_bq_alarm_t *alarm_data);

#endif /* MEASUREMENT_H */
