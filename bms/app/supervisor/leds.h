/** @file leds.h
 *
 * @brief Durum LED'leri: FET, dengeleme ve arıza durumunu gösterir.
 */

#ifndef LEDS_H
#define LEDS_H

#include "bms_types.h"
#include "protection.h"

void leds_step(prot_faults_t faults, bms_time_ms_t now_ms);

#endif /* LEDS_H */
