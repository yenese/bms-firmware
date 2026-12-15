/** @file bq_protection.h
 *
 * @brief BQ76952 donanım Safety / PF alarm bayraklarını BMS koruma maskesine çevirir.
 */

#ifndef BQ_PROTECTION_H
#define BQ_PROTECTION_H

#include "measurement.h"
#include "protection.h"

void bq_protection_init(void);
void bq_protection_step(const meas_bq_alarm_t *alarm_data, prot_faults_t *faults);

#endif /* BQ_PROTECTION_H */
