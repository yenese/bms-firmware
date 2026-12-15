/** @file statemachine.c
 *
 * @brief Durum makinesi: FET'leri koruma bitlerine ve komutlara göre sürer.
 * CHG_BLOCKING / DSG_BLOCKING hangi bitin hangi FET'i kapattığını tutar. LATCHED_FAULTS hangilerinin
 * komut beklediğini tutar; diğerleri geçince yön kendiliğinden açılır.
 * Protection bitleri koşul geçince silindiği için "komut bekliyor" bilgisi chg_wait_cmd / dsg_wait_cmd'de tutulur.
 * statemachine_step her çalışmada sırayla:
 * 1) Kapat: PC6 = 1 ise üç FET ve iki bayrak; engelli yön kapanır, komut bekleyen arızaysa bayrağı kurulur.
 * 2) Komut: ON, bayrağı yalnız açmak o an güvenliyse (safe_to_open: PC6 = 0, ADC+BQ geçerli) ve o yön engelli değilse siler;
 *    değilse komut reddedilir. OFF kapatır ve bayrağı kurar.
 * 3) Aç: PC6 = 0, ADC+BQ geçerli, yön engelli değil ve bayrağı yoksa.
 * Açılışta bayraklar false olduğu için ilk geçerli veride iki yön açılır.
 * 3. adımda DSG doğrudan açılmaz, ön şarj başlar (PRECHG). update_dsg_step: PACK_N 2 V altına inince (ADC geçerli)
 * DSG açılır, 5 ms birlikte açık kalır, sonra PRECHG kapanır; 100 ms'de bitmezse PRECHG kapanır ve DSG komut bekler.
 * DSG'nin kapandığı her yerde ön şarj iptal edilir (dsg_step = DSG_OFF). */

#include <stddef.h>
#include "statemachine.h"
#include "bms_limits.h"
#include "bsp_gpio.h"
#include "sw_timer.h"

#define CHG_BLOCKING (PROT_CELL_OV     | \
                      PROT_CHG_UT      | \
                      PROT_CHG_OT      | \
                      PROT_CHG_OC      | \
                      PROT_CHG_TIMEOUT | \
                      PROT_DSG_UT      | \
                      PROT_DSG_OT      | \
                      PROT_SHUNT_OPEN  | \
                      PROT_BQ_FAULT    | \
                      PROT_BQ_ALARM)

#define DSG_BLOCKING (PROT_CELL_UV     | \
                      PROT_I2T         | \
                      PROT_OC_INST     | \
                      PROT_ADC_FAULT   | \
                      PROT_DSG_UT      | \
                      PROT_DSG_OT      | \
                      PROT_SHUNT_OPEN  | \
                      PROT_BQ_FAULT    | \
                      PROT_BQ_ALARM)

#define LATCHED_FAULTS (PROT_OC_INST     | \
                        PROT_CHG_OC      | \
                        PROT_CHG_TIMEOUT | \
                        PROT_ADC_FAULT   | \
                        PROT_SHUNT_OPEN  | \
                        PROT_BQ_FAULT    | \
                        PROT_BQ_ALARM)

static bool chg_wait_cmd = false;
static bool dsg_wait_cmd = false;
static volatile bool chg_fault_wait = false;
static volatile bool dsg_fault_wait = false;

typedef enum
{
    DSG_OFF,
    DSG_PRECHG,
    DSG_HANDOVER,
    DSG_ON
} dsg_step_t;

static dsg_step_t dsg_step = DSG_OFF;
static sw_timer_t step_timer;

static bool chg_is_blocked(prot_faults_t faults)
{
    return (faults & CHG_BLOCKING) != 0U;
}

static bool dsg_is_blocked(prot_faults_t faults)
{
    return (faults & DSG_BLOCKING) != 0U;
}

static bool chg_needs_command(prot_faults_t faults)
{
    return (faults & CHG_BLOCKING & LATCHED_FAULTS) != 0U;
}

static bool dsg_needs_command(prot_faults_t faults)
{
    return (faults & DSG_BLOCKING & LATCHED_FAULTS) != 0U;
}

static void handle_command(sm_command_t command, prot_faults_t faults, bool safe_to_open)
{
    switch (command)
    {
    case CMD_CHG_ON:
        if (safe_to_open && !chg_is_blocked(faults))
        {
            chg_wait_cmd = false;
            chg_fault_wait = false;
        }
        break;

    case CMD_DSG_ON:
        if (safe_to_open && !dsg_is_blocked(faults))
        {
            dsg_wait_cmd = false;
            dsg_fault_wait = false;
        }
        break;

    case CMD_ALL_ON:
        if (safe_to_open && !chg_is_blocked(faults))
        {
            chg_wait_cmd = false;
            chg_fault_wait = false;
        }
        if (safe_to_open && !dsg_is_blocked(faults))
        {
            dsg_wait_cmd = false;
            dsg_fault_wait = false;
        }
        break;

    case CMD_CHG_OFF:
        bsp_fet_off(FET_CHG);
        chg_wait_cmd = true;
        break;

    case CMD_DSG_OFF:
        bsp_fet_off(FET_DSG);
        bsp_fet_off(FET_PRECHG);
        dsg_step = DSG_OFF;
        sw_timer_stop(&step_timer);
        dsg_wait_cmd = true;
        break;

    case CMD_ALL_OFF:
        bsp_fet_off(FET_CHG);
        bsp_fet_off(FET_DSG);
        bsp_fet_off(FET_PRECHG);
        dsg_step = DSG_OFF;
        sw_timer_stop(&step_timer);
        chg_wait_cmd = true;
        dsg_wait_cmd = true;
        break;

    default:
        break;
    }
}

static bool precharge_ok(const sm_data_t *data)
{
    return data->adc_valid && (data->pack_n_mv < LIM_PRECHG_DONE_MV);
}

static void update_dsg_step(const sm_data_t *data)
{
    switch (dsg_step)
    {
    case DSG_OFF:
        break;

    case DSG_PRECHG:
        if (precharge_ok(data))
        {
            bsp_fet_on(FET_DSG);
            dsg_step = DSG_HANDOVER;
            sw_timer_start(&step_timer, data->now_ms);
        }
        else if (sw_timer_expired(&step_timer, data->now_ms, LIM_PRECHG_TIMEOUT_MS))
        {
            bsp_fet_off(FET_PRECHG);
            dsg_step = DSG_OFF;
            sw_timer_stop(&step_timer);
            dsg_wait_cmd = true;
            dsg_fault_wait = true;
        }
        break;

    case DSG_HANDOVER:
        if (sw_timer_expired(&step_timer, data->now_ms, LIM_PRECHG_OVERLAP_MS))
        {
            bsp_fet_off(FET_PRECHG);
            dsg_step = DSG_ON;
            sw_timer_stop(&step_timer);
        }
        break;

    case DSG_ON:
        break;

    default:
        bsp_fet_off(FET_DSG);
        bsp_fet_off(FET_PRECHG);
        dsg_step = DSG_OFF;
        sw_timer_stop(&step_timer);
        break;
    }
}

void statemachine_step(const sm_data_t *data)
{
    bool l2_tripped;
    bool safe_to_open;

    if (data == NULL)
    {
        return;
    }

    l2_tripped = (bsp_pin_read(PIN_L2_FAULT) == 1U);
    safe_to_open = !l2_tripped && data->adc_valid && data->bq_valid;

    if (l2_tripped)
    {
        bsp_fet_off(FET_CHG);
        bsp_fet_off(FET_DSG);
        bsp_fet_off(FET_PRECHG);
        dsg_step = DSG_OFF;
        sw_timer_stop(&step_timer);
        chg_wait_cmd = true;
        dsg_wait_cmd = true;
        chg_fault_wait = true;
        dsg_fault_wait = true;
    }

    if (chg_is_blocked(data->faults))
    {
        bsp_fet_off(FET_CHG);
        if (chg_needs_command(data->faults))
        {
            chg_wait_cmd = true;
            chg_fault_wait = true;
        }
    }

    if (dsg_is_blocked(data->faults))
    {
        bsp_fet_off(FET_DSG);
        bsp_fet_off(FET_PRECHG);
        dsg_step = DSG_OFF;
        sw_timer_stop(&step_timer);
        if (dsg_needs_command(data->faults))
        {
            dsg_wait_cmd = true;
            dsg_fault_wait = true;
        }
    }

    handle_command(data->command, data->faults, safe_to_open);

    if (safe_to_open && !chg_is_blocked(data->faults) && !chg_wait_cmd)
    {
        bsp_fet_on(FET_CHG);
    }

    if (safe_to_open && !dsg_is_blocked(data->faults) && !dsg_wait_cmd && (dsg_step == DSG_OFF))
    {
        bsp_fet_on(FET_PRECHG);
        dsg_step = DSG_PRECHG;
        sw_timer_start(&step_timer, data->now_ms);
    }

    update_dsg_step(data);
}

bool statemachine_fault_waiting(void)
{
    return chg_fault_wait || dsg_fault_wait;
}
