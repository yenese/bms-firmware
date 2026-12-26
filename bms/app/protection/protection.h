/** @file protection.h
 *
 * @brief Katman 1 koruma: ölçümleri eşiklerle karşılaştırıp aktif arızaları bit maskesi olarak verir.
 *
 * protection_adc_step ProtFast'ta (ADC akımı; şönt kontrolü için BQ76952 akımını da alır),
 * protection_bq_step Afe'de (BQ76952 verisi) çağrılır; her biri yalnızca kendi bitlerini günceller ve
 * faults'a o tarafın güncel maskesini yazar. NULL parametrede hiçbir şey yapmaz. FET'e dokunmaz.
 *
 * I²t kovası ve PROT_I2T durumu reset'te silinmeyen RAM'dedir. protection_init(true) doğrulama değeri tutuyorsa
 * oradan devam eder; false (güç açılışı, BOR) ya da bozuk değerde kova sıfırdan başlar.
 */

#ifndef PROTECTION_H
#define PROTECTION_H

#include <stdbool.h>
#include <stdint.h>

#include "measurement.h"

typedef uint32_t prot_faults_t;

#define PROT_I2T          (UINT32_C(1) << 0)
#define PROT_OC_INST      (UINT32_C(1) << 1)
#define PROT_ADC_FAULT    (UINT32_C(1) << 2)
#define PROT_SHUNT_OPEN   (UINT32_C(1) << 3)
#define PROT_CELL_OV      (UINT32_C(1) << 8)
#define PROT_CELL_UV      (UINT32_C(1) << 9)
#define PROT_CHG_UT       (UINT32_C(1) << 10)
#define PROT_CHG_OT       (UINT32_C(1) << 11)
#define PROT_DSG_UT       (UINT32_C(1) << 12)
#define PROT_DSG_OT       (UINT32_C(1) << 13)
#define PROT_CHG_OC       (UINT32_C(1) << 14)
#define PROT_CHG_TIMEOUT  (UINT32_C(1) << 15)
#define PROT_BQ_FAULT     (UINT32_C(1) << 16)
#define PROT_BQ_ALARM     (UINT32_C(1) << 17)

void protection_init(bool keep_i2t);

void protection_adc_step(const meas_adc_t *adc_data, const meas_bq_t *bq_data, prot_faults_t *faults);
void protection_bq_step(const meas_bq_t *bq_data, prot_faults_t *faults);

#endif /* PROTECTION_H */
