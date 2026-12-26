/** @file sm_helpers.h
 *
 * @brief app_sm süitinin ortak girdi yapısı ve adım yardımcıları.
 */

#ifndef SM_HELPERS_H
#define SM_HELPERS_H

#include "bms_test.h"
#include "bsp_gpio.h"
#include "fake_bsp.h"
#include "statemachine.h"

#define PACK_CHARGED_MV    0U
#define PACK_UNCHARGED_MV  26400U

extern sm_data_t sm;

void sm_reset_data(void);
void sm_step(uint32_t dt_ms);
void sm_run(uint32_t duration_ms);
void sm_command(sm_command_t command);
void sm_boot(void);
void sm_open_all(void);
void sm_l2(bool tripped);
void sm_latch_trip_and_wait(void);
void sm_latch_full_sequence(void);

#define CHECK_FETS(chg, dsg, prechg)                        \
    do                                                      \
    {                                                       \
        CHECK_EQ_INT(bsp_fet_is_on(FET_CHG), (chg));        \
        CHECK_EQ_INT(bsp_fet_is_on(FET_DSG), (dsg));        \
        CHECK_EQ_INT(bsp_fet_is_on(FET_PRECHG), (prechg));  \
    } while (0)

#endif /* SM_HELPERS_H */
