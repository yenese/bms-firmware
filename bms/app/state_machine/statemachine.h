/** @file statemachine.h
 *
 * @brief Durum makinesi: FET'leri koruma bitlerine ve komutlara göre sürer.
 */

#ifndef STATEMACHINE_H
#define STATEMACHINE_H

#include <stdbool.h>
#include <stdint.h>
#include "bms_types.h"
#include "protection.h"

typedef enum
{
    CMD_NONE,
    CMD_CHG_ON,
    CMD_CHG_OFF,
    CMD_DSG_ON,
    CMD_DSG_OFF,
    CMD_ALL_ON,
    CMD_ALL_OFF,
    CMD_LATCH_RESET
} sm_command_t;

typedef struct
{
    bms_time_ms_t now_ms;
    prot_faults_t faults;
    bool          adc_valid;
    bool          bq_valid;
    bms_pack_mv_t pack_n_mv;
    bms_ma_t      adc_current_ma;
    sm_command_t  command;
} sm_data_t;

void statemachine_init(bool wait_command, bool calibrate);
void statemachine_step(const sm_data_t *data);
bool statemachine_fault_waiting(void);
bool statemachine_prechg_timed_out(void);
bool statemachine_latch_reset_busy(void);
uint8_t statemachine_latch_reset_count(void);

#endif /* STATEMACHINE_H */
