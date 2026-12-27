/** @file cli.c
 *
 * @brief UART test komut satırı.
 *
 * Alınan her bayt geri yazılır; satır CR ya da LF ile biter, bir çağrıda en fazla bir satır işlenir. Sığmayan
 * satır bütünüyle atılır. Telemetri açıkken saniyede bir durum satırı yazılır.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cli.h"
#include "balancing.h"
#include "can_msg.h"
#include "bms_limits.h"
#include "bsp_gpio.h"
#include "bsp_pwm.h"
#include "bsp_uart.h"
#include "sw_timer.h"

#define CLI_LINE_SIZE           32U
#define CLI_TEXT_SIZE           192U
#define CLI_READ_MAX            256U
#define CLI_DELETE_CHAR         0x7FU
#define CLI_TELEMETRY_PERIOD_MS 1000U

static char       line[CLI_LINE_SIZE];
static uint32_t   line_length       = 0U;
static bool       line_too_long     = false;
static bool       telemetry_enabled = true;
static sw_timer_t telemetry_timer;
static char       tx_text[CLI_TEXT_SIZE];

static const char *const state_names[] =
{
    [STATE_INIT]   = "INIT",
    [STATE_IDLE]   = "IDLE",
    [STATE_PRECHG] = "PRECHG",
    [STATE_DSG]    = "DSG",
    [STATE_CHG]    = "CHG",
    [STATE_BOTH]   = "BOTH",
    [STATE_FAULT]  = "FAULT"
};

static bool any_fet_on(void)
{
    return bsp_fet_is_on(FET_CHG) || bsp_fet_is_on(FET_DSG) || bsp_fet_is_on(FET_PRECHG);
}

static void print_status(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                         bms_time_ms_t now_ms)
{
    char soc_text[8] = "yok";

    if (can_msg_est_fresh(est, now_ms))
    {
        (void)snprintf(soc_text, sizeof(soc_text), "%u%%", (unsigned int)can_msg_to_percent(est->soc));
    }

    (void)snprintf(tx_text, sizeof(tx_text),
                   "t=%lu state=%s soc=%s chg=%u dsg=%u pre=%u bal=%u bal_to=%u Vbq=%u I_AFE=%ld I_SH=%ld packn=%u "
                   "flt=0x%08lX L2=%u adc=%u bq=%u\r\n",
                   (unsigned long)now_ms,
                   state_names[can_msg_get_state(faults)],
                   soc_text,
                   (unsigned int)bsp_fet_is_on(FET_CHG),
                   (unsigned int)bsp_fet_is_on(FET_DSG),
                   (unsigned int)bsp_fet_is_on(FET_PRECHG),
                   (unsigned int)bsp_pwm_is_on(),
                   (unsigned int)balancing_is_timed_out(),
                   (unsigned int)bq->stack_mv,
                   (long)bq->current_ma,
                   (long)adc->current_avg_ma,
                   (unsigned int)adc->pack_n_mv,
                   (unsigned long)faults,
                   (unsigned int)bsp_pin_read(PIN_L2_FAULT),
                   (unsigned int)adc->valid,
                   (unsigned int)bq->valid);
    (void)bsp_uart_write_str(tx_text);
}

static void print_temp(const char *name, bool valid, bms_deci_degc_t value_dc)
{
    const char *sign = "";
    int32_t temp_dc = value_dc;

    if (!valid)
    {
        (void)snprintf(tx_text, sizeof(tx_text), "%s=yok ", name);
    }
    else
    {
        if (temp_dc < 0)
        {
            sign = "-";
            temp_dc = -temp_dc;
        }
        (void)snprintf(tx_text, sizeof(tx_text), "%s=%s%ld.%ld ", name, sign,
                       (long)(temp_dc / 10), (long)(temp_dc % 10));
    }
    (void)bsp_uart_write_str(tx_text);
}

static void print_cells(const meas_bq_t *bq)
{
    bms_cell_mv_t max_mv;
    bms_cell_mv_t min_mv;
    bms_deci_degc_t ntc2_dc = bq->ntc_dc[MEAS_NTC_TS2];
    bms_deci_degc_t ntc3_dc = bq->ntc_dc[MEAS_NTC_TS3];
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        (void)snprintf(tx_text, sizeof(tx_text), "C%lu=%u ", (unsigned long)(i + 1U), (unsigned int)bq->cell_mv[i]);
        (void)bsp_uart_write_str(tx_text);
    }

    if (bq->valid)
    {
        can_msg_get_cell_range(bq, &max_mv, &min_mv);
        (void)snprintf(tx_text, sizeof(tx_text), "dV=%u ", (unsigned int)(max_mv - min_mv));
        (void)bsp_uart_write_str(tx_text);
    }
    else
    {
        (void)bsp_uart_write_str("dV=yok ");
    }

    print_temp("NTC1", bq->valid, bq->temp_dc[MEAS_TEMP_TS1]);
    print_temp("NTC2", bq->valid && (ntc2_dc != MEAS_NTC_NONE), ntc2_dc);
    print_temp("NTC3", bq->valid && (ntc3_dc != MEAS_NTC_NONE), ntc3_dc);
    print_temp("Tkart", bq->valid, bq->temp_dc[MEAS_TEMP_INT]);

    (void)bsp_uart_write_str("\r\n");
}

static void print_log(const storage_log_t *log)
{
    uint32_t cycles_x100 = (uint32_t)(((uint64_t)log->discharged_mah * 100U) / LIM_CELL_CAPACITY_MAH);
    uint32_t stored = (log->fault_total < LIM_LOG_FAULT_COUNT) ? log->fault_total : LIM_LOG_FAULT_COUNT;
    const storage_fault_t *fault;
    uint32_t i;

    (void)snprintf(tx_text, sizeof(tx_text), "acilis=%lu desarj=%lu mAh dongu=%lu.%02lu ariza=%lu\r\n",
                   (unsigned long)log->boot_count,
                   (unsigned long)log->discharged_mah,
                   (unsigned long)(cycles_x100 / 100U),
                   (unsigned long)(cycles_x100 % 100U),
                   (unsigned long)log->fault_total);
    (void)bsp_uart_write_str(tx_text);

    for (i = 0U; i < stored; i++)
    {
        fault = &log->faults[(log->fault_total - 1U - i) % LIM_LOG_FAULT_COUNT];
        (void)snprintf(tx_text, sizeof(tx_text), "#%lu acilis=%lu t=%lu ms flt=0x%08lX\r\n",
                       (unsigned long)(log->fault_total - i),
                       (unsigned long)fault->boot_count,
                       (unsigned long)fault->uptime_ms,
                       (unsigned long)fault->mask);
        (void)bsp_uart_write_str(tx_text);
    }
}

static sm_command_t run_line(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                             const storage_log_t *log, bms_time_ms_t now_ms)
{
    sm_command_t command = CMD_NONE;
    const char *reply = "ok\r\n";

    if (strcmp(line, "chg 1") == 0)
    {
        command = CMD_CHG_ON;
    }
    else if (strcmp(line, "chg 0") == 0)
    {
        command = CMD_CHG_OFF;
    }
    else if ((strcmp(line, "dsg 1") == 0) || (strcmp(line, "prechg") == 0))
    {
        command = CMD_DSG_ON;
    }
    else if (strcmp(line, "dsg 0") == 0)
    {
        command = CMD_DSG_OFF;
    }
    else if (strcmp(line, "bal 1") == 0)
    {
        balancing_set_enabled(true);
    }
    else if (strcmp(line, "bal 0") == 0)
    {
        balancing_set_enabled(false);
    }
    else if (strcmp(line, "tel 1") == 0)
    {
        telemetry_enabled = true;
    }
    else if (strcmp(line, "tel 0") == 0)
    {
        telemetry_enabled = false;
    }
    else if (strcmp(line, "status") == 0)
    {
        print_status(adc, bq, est, faults, now_ms);
        reply = NULL;
    }
    else if (strcmp(line, "cells") == 0)
    {
        print_cells(bq);
        reply = NULL;
    }
    else if (strcmp(line, "log") == 0)
    {
        print_log(log);
        reply = NULL;
    }
    else if (strcmp(line, "est_reset") == 0)
    {
        if (any_fet_on())
        {
            reply = "reddedildi: FET acik\r\n";
        }
        else
        {
            estimation_request_reset();
        }
    }
    else if (strcmp(line, "ofs_reset") == 0)
    {
        if (any_fet_on())
        {
            reply = "reddedildi: FET acik\r\n";
        }
        else
        {
            storage_request_reset(STORAGE_RESET_OFFSET);
        }
    }
    else if (strcmp(line, "full_reset") == 0)
    {
        if (any_fet_on())
        {
            reply = "reddedildi: FET acik\r\n";
        }
        else
        {
            storage_request_reset(STORAGE_RESET_FULL);
        }
    }
    else if (strcmp(line, "latch_rst") == 0)
    {
        command = CMD_LATCH_RESET;
    }
    else if (strcmp(line, "can_tx") == 0)
    {
        can_msg_send_all();
    }
    else if (strcmp(line, "help") == 0)
    {
        reply = "help status cells log chg 1|0 dsg 1|0 prechg bal 1|0 tel 1|0 latch_rst can_tx est_reset ofs_reset full_reset\r\n";
    }
    else
    {
        reply = "bilinmeyen komut (help)\r\n";
    }

    if (reply != NULL)
    {
        (void)bsp_uart_write_str(reply);
    }

    return command;
}

sm_command_t cli_step(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                      const storage_log_t *log, bms_time_ms_t now_ms)
{
    sm_command_t command = CMD_NONE;
    bool line_ready = false;
    uint8_t byte;
    uint32_t i;

    if ((adc == NULL) || (bq == NULL) || (est == NULL) || (log == NULL))
    {
        return CMD_NONE;
    }

    for (i = 0U; (i < CLI_READ_MAX) && !line_ready; i++)
    {
        if (bsp_uart_read(&byte, 1U) == 0U)
        {
            break;
        }
        (void)bsp_uart_write(&byte, 1U);

        if ((byte == '\r') || (byte == '\n'))
        {
            line_ready = (line_length > 0U);
            if (!line_ready)
            {
                line_too_long = false;
            }
        }
        else if ((byte == '\b') || (byte == CLI_DELETE_CHAR))
        {
            if (line_length > 0U)
            {
                line_length--;
            }
        }
        else if (line_length < (CLI_LINE_SIZE - 1U))
        {
            line[line_length] = (char)byte;
            line_length++;
        }
        else
        {
            line_too_long = true;
        }
    }

    if (line_ready)
    {
        (void)bsp_uart_write_str("\r\n");

        if (line_too_long)
        {
            (void)bsp_uart_write_str("satir cok uzun\r\n");
        }
        else
        {
            line[line_length] = '\0';
            command = run_line(adc, bq, est, faults, log, now_ms);
        }

        line_length = 0U;
        line_too_long = false;
    }

    if (telemetry_enabled)
    {
        if (!telemetry_timer.active || sw_timer_expired(&telemetry_timer, now_ms, CLI_TELEMETRY_PERIOD_MS))
        {
            sw_timer_start(&telemetry_timer, now_ms);
            print_status(adc, bq, est, faults, now_ms);
        }
    }

    return command;
}
