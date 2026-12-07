/** @file measurement.h
 *
 * @brief Ölçüm modülü: ADC ve BQ76952 ölçümlerini birime çevirip iki çıktı yapısına doldurur.
 *
 * Birimler tam sayıdır: gerilim mV, akım mA (şarj +, deşarj -), sıcaklık 0,1 °C. meas_adc_t ADC
 * yolundan (akım yalnızca deşarjı görür, şarjda 0), meas_bq_t BQ76952'den gelir. Geçersiz turda
 * ölçüm alanları 0, valid false olur ve fail_count artar (UINT16_MAX'ta doyar). Her *_step çağrısı
 * out NULL ise hiçbir şey yapmaz. meas_bq_t.time_ms'i measurement doldurmaz, çağıran yazar.
 */

#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_types.h"

#define MEAS_CELL_COUNT 8U
#define MEAS_TEMP_COUNT 2U

typedef struct
{
    bms_ma_t      current_ma;
    bms_pack_mv_t pack_mv;
    uint32_t      seq;
    bms_time_ms_t time_ms;
    bool          valid;
    uint16_t      fail_count;
} meas_adc_t;

typedef struct
{
    bms_cell_mv_t   cell_mv[MEAS_CELL_COUNT];
    bms_pack_mv_t   stack_mv;
    bms_ma_t        current_ma;
    int32_t         passed_charge_mah;
    uint32_t        passed_time_s;
    bms_deci_degc_t temp_dc[MEAS_TEMP_COUNT];
    bms_time_ms_t   time_ms;
    bool            valid;
    uint16_t        fail_count;
} meas_bq_t;

void measurement_init(void);

void measurement_adc_step(meas_adc_t *out);
void measurement_bq_step(meas_bq_t *out);

#endif /* MEASUREMENT_H */
