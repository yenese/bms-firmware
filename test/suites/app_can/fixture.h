/** @file fixture.h
 *
 * @brief can_msg testlerinin ortak girdileri ve yardımcıları.
 */

#ifndef FIXTURE_H
#define FIXTURE_H

#include <stdint.h>

#include "bms_test.h"
#include "can_hook.h"
#include "can_msg.h"
#include "fake_bsp.h"
#include "stubs.h"

#define T0 1000U

extern meas_adc_t    adc;
extern meas_bq_t     bq;
extern est_out_t     est;
extern prot_faults_t faults;

void               fixture_init(void);
void               step(bms_time_ms_t now_ms);
void               run(bms_time_ms_t from_ms, bms_time_ms_t to_ms, bms_time_ms_t period_ms);
const can_frame_t *last(uint16_t id);
uint32_t           count(uint16_t id);
uint16_t           le16(const can_frame_t *frame, uint32_t offset);
uint16_t           fault_word(void);
uint16_t           warning_word(void);
void               push_frame(uint16_t id, uint8_t dlc, uint8_t cmd, uint8_t key);
sm_command_t       host(uint8_t cmd, bms_time_ms_t now_ms);

#endif /* FIXTURE_H */
