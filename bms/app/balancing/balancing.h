/** @file balancing.h
 *
 * @brief Share Bus aktif dengeleme: ölçüme ve arıza maskesine göre balans saatini açar/kapatır.
 */

#ifndef BALANCING_H
#define BALANCING_H

#include <stdbool.h>

#include "bms_types.h"
#include "measurement.h"
#include "protection.h"

void balancing_set_enabled(bool enable);
void balancing_step(const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms);
bool balancing_is_active(void);

#endif /* BALANCING_H */
