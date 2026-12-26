/** @file fixture.c
 *
 * @brief Sağlıklı bir ölçüm kümesi ve komut satırına yazma yardımcıları.
 */

#include <string.h>

#include "fixture.h"

meas_adc_t    adc;
meas_bq_t     bq;
est_out_t     est;
prot_faults_t faults;
storage_log_t storage_log;

void fixture_init(void)
{
    uint32_t i;

    memset(&adc, 0, sizeof(adc));
    memset(&bq, 0, sizeof(bq));
    memset(&est, 0, sizeof(est));
    memset(&storage_log, 0, sizeof(storage_log));
    faults = 0U;

    adc.valid = true;
    adc.current_avg_ma = -1200;
    adc.pack_n_mv = 150U;
    bq.valid = true;
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = (bms_cell_mv_t)(3300U + i);
    }
    bq.stack_mv = 26428U;
    bq.current_ma = -1234;
    bq.temp_dc[MEAS_TEMP_INT] = 312;
    bq.temp_dc[MEAS_TEMP_TS1] = 251;
    bq.ntc_dc[MEAS_NTC_TS2] = 260;
    bq.ntc_dc[MEAS_NTC_TS3] = 270;
    est.soc = 0.76f;
    est.soh = 1.0f;
    est.time_ms = T0;
}

sm_command_t step(bms_time_ms_t now_ms)
{
    return cli_step(&adc, &bq, &est, faults, &storage_log, now_ms);
}

void silence_telemetry(void)
{
    fake_uart_push_rx("tel 0\r");
    (void)step(T0);
    fake_uart_clear_tx();
}

sm_command_t type(const char *text)
{
    fake_uart_push_rx(text);
    return step(T0);
}

const char *output(void)
{
    return fake_uart_tx_text();
}

uint32_t occurrences(const char *text, const char *part)
{
    uint32_t count = 0U;
    const char *found = strstr(text, part);

    while (found != NULL)
    {
        count++;
        found = strstr(found + strlen(part), part);
    }
    return count;
}
