/** @file fixture.h
 *
 * @brief cli testlerinin ortak girdileri ve yardımcıları.
 */

#ifndef FIXTURE_H
#define FIXTURE_H

#include <stdint.h>

#include "bms_test.h"
#include "can_msg.h"
#include "cli.h"
#include "fake_bsp.h"
#include "stubs.h"

#define T0 1000U

extern meas_adc_t    adc;
extern meas_bq_t     bq;
extern est_out_t     est;
extern prot_faults_t faults;
extern storage_log_t storage_log;

void         fixture_init(void);
void         silence_telemetry(void);
sm_command_t step(bms_time_ms_t now_ms);
sm_command_t type(const char *text);
const char  *output(void);
uint32_t     occurrences(const char *text, const char *part);

#endif /* FIXTURE_H */
