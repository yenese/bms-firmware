/** @file sm_helpers.c
 *
 * @brief app_sm süitinin ortak girdi yapısı ve adım yardımcıları.
 */

#include <string.h>

#include "sm_helpers.h"

sm_data_t sm;

void sm_reset_data(void)
{
    memset(&sm, 0, sizeof(sm));
    sm.now_ms = 1000U;
    sm.adc_valid = true;
    sm.bq_valid = true;
    sm.pack_n_mv = PACK_CHARGED_MV;
    sm.command = CMD_NONE;
}

BMS_SUITE_SETUP()
{
    sm_reset_data();
}

void sm_step(uint32_t dt_ms)
{
    sm.now_ms += dt_ms;
    statemachine_step(&sm);
    sm.command = CMD_NONE;
}

void sm_run(uint32_t duration_ms)
{
    uint32_t i;

    for (i = 0U; i < duration_ms; i++)
    {
        sm_step(1U);
    }
}

void sm_command(sm_command_t command)
{
    sm.command = command;
    sm_step(1U);
}

void sm_boot(void)
{
    statemachine_init(false, false);
}

void sm_open_all(void)
{
    sm_boot();
    sm_step(0U);
    sm_step(5U);
    CHECK_FETS(1, 1, 0);
}

void sm_l2(bool tripped)
{
    fake_gpio.pin[PIN_L2_FAULT] = tripped ? 1U : 0U;
}

void sm_latch_trip_and_wait(void)
{
    sm_l2(true);
    sm_step(1U);
    sm_step(3000U);
}

void sm_latch_full_sequence(void)
{
    sm_command(CMD_LATCH_RESET);
    sm_step(10U);
    sm_step(5U);
}
