/** @file cli.h
 *
 * @brief UART test komut satırı: komutları okur, durum yazdırır, StateMachine komutunu döndürür.
 */

#ifndef CLI_H
#define CLI_H

#include "bms_types.h"
#include "measurement.h"
#include "protection.h"
#include "statemachine.h"

sm_command_t cli_step(const meas_adc_t *adc, const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms);

#endif /* CLI_H */
