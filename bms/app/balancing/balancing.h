/** @file balancing.h
 *
 * @brief Share Bus aktif dengeleme: ölçüme ve arıza maskesine göre balans saatini açar/kapatır.
 *
 * Kesintisiz LIM_BAL_MAX_RUN_MS süren dengeleme kapanır ve balancing_set_enabled(true) çağrılana kadar kapalı kalır.
 * balancing_cells_are_clean(): balans saati en az LIM_BAL_SETTLE_MS süredir kapalı, hücre gerilimi ölçümü temiz.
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
bool balancing_is_timed_out(void);
bool balancing_cells_are_clean(void);

#endif /* BALANCING_H */
