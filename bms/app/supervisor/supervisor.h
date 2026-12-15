/** @file supervisor.h
 *
 * @brief Sistem gözetmeni: watchdog besleme, nabız LED'i ve durum LED'leri.
 */

#ifndef SUPERVISOR_H
#define SUPERVISOR_H

#include <stdbool.h>

#include "bms_status.h"
#include "bms_types.h"
#include "protection.h"

bms_status_t supervisor_init(void);
void supervisor_step(bool critical_alive, prot_faults_t faults, bms_time_ms_t now_ms);

#endif /* SUPERVISOR_H */
