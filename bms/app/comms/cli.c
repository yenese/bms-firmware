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
#include "bsp_gpio.h"
#include "bsp_pwm.h"
#include "bsp_uart.h"
#include "sw_timer.h"

#define CLI_LINE_SIZE           32U
#define CLI_TEXT_SIZE           160U
#define CLI_READ_MAX            256U
#define CLI_DELETE_CHAR         0x7FU
#define CLI_TELEMETRY_PERIOD_MS 1000U

static char       line[CLI_LINE_SIZE];
static uint32_t   line_length       = 0U;
static bool       line_too_long     = false;
static bool       telemetry_enabled = true;
static sw_timer_t telemetry_timer;
static char       tx_text[CLI_TEXT_SIZE];

static void print_status(const meas_adc_t *adc, const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms)
{
    (void)snprintf(tx_text, sizeof(tx_text),
                   "t=%lu chg=%u dsg=%u pre=%u bal=%u Vbq=%u I_AFE=%ld I_SH=%ld packn=%u "
                   "flt=0x%08lX L2=%u adc=%u bq=%u\r\n",
                   (unsigned long)now_ms,
                   (unsigned int)bsp_fet_is_on(FET_CHG),
                   (unsigned int)bsp_fet_is_on(FET_DSG),
                   (unsigned int)bsp_fet_is_on(FET_PRECHG),
                   (unsigned int)bsp_pwm_is_on(),
                   (unsigned int)bq->stack_mv,
                   (long)bq->current_ma,
                   (long)adc->current_ma,
                   (unsigned int)adc->pack_n_mv,
                   (unsigned long)faults,
                   (unsigned int)bsp_pin_read(PIN_L2_FAULT),
                   (unsigned int)adc->valid,
                   (unsigned int)bq->valid);
    (void)bsp_uart_write_str(tx_text);
}

static void print_cells(const meas_bq_t *bq)
{
    const char *sign;
    int32_t temp_dc;
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        (void)snprintf(tx_text, sizeof(tx_text), "C%lu=%u ", (unsigned long)(i + 1U), (unsigned int)bq->cell_mv[i]);
        (void)bsp_uart_write_str(tx_text);
    }

    for (i = 0U; i < MEAS_TEMP_COUNT; i++)
    {
        temp_dc = bq->temp_dc[i];
        sign = "";
        if (temp_dc < 0)
        {
            sign = "-";
            temp_dc = -temp_dc;
        }
        (void)snprintf(tx_text, sizeof(tx_text), "%s=%s%ld.%ld ", (i == MEAS_TEMP_TS1) ? "TS1" : "Tkart", sign,
                       (long)(temp_dc / 10), (long)(temp_dc % 10));
        (void)bsp_uart_write_str(tx_text);
    }

    (void)bsp_uart_write_str("\r\n");
}

static sm_command_t run_line(const meas_adc_t *adc, const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms)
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
    else if (strcmp(line, "dsg 1") == 0)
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
        print_status(adc, bq, faults, now_ms);
        reply = NULL;
    }
    else if (strcmp(line, "cells") == 0)
    {
        print_cells(bq);
        reply = NULL;
    }
    else if (strcmp(line, "help") == 0)
    {
        reply = "help status cells chg 1|0 dsg 1|0 bal 1|0 tel 1|0\r\n";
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

sm_command_t cli_step(const meas_adc_t *adc, const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms)
{
    sm_command_t command = CMD_NONE;
    bool line_ready = false;
    uint8_t byte;
    uint32_t i;

    if ((adc == NULL) || (bq == NULL))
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
            command = run_line(adc, bq, faults, now_ms);
        }

        line_length = 0U;
        line_too_long = false;
    }

    if (telemetry_enabled)
    {
        if (!telemetry_timer.active || sw_timer_expired(&telemetry_timer, now_ms, CLI_TELEMETRY_PERIOD_MS))
        {
            sw_timer_start(&telemetry_timer, now_ms);
            print_status(adc, bq, faults, now_ms);
        }
    }

    return command;
}
