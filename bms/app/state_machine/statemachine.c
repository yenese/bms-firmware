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
 * statemachine_init(wait_command, calibrate): wait_command true ise (watchdog reseti) iki yön ON komutu bekler, false ise
 * ilk geçerli veride açılır. calibrate true ise (kayıtta öğrenilmiş akım ofseti yok) ve watchdog reseti değilse ilk geçerli
 * veriden sonra LIM_BOOT_CAL_MS (20 s) hiçbir FET açılmaz. Bu sürede akım yolu kesik olduğu için estimation akım
 * sensörünün ofsetini öğrenir (update_boot_cal); süre, ölçüm gelmeden başlamaz. Bekleme açılışta bir kez yapılır; süre
 * dolmadan gelen ON kabul edilir ama FET süre dolunca açılır, OFF ve arızalar her zamanki gibi işlenir.
 * 3. adımda DSG doğrudan açılmaz, ön şarj başlar (PRECHG). update_dsg_step: PACK_N 2 V altına inince (ADC geçerli)
 * DSG açılır, 5 ms birlikte açık kalır, sonra PRECHG kapanır; 100 ms'de bitmezse PRECHG kapanır ve DSG komut bekler.
 * DSG'nin kapandığı her yerde ön şarj iptal edilir (dsg_step = DSG_OFF).
 * CMD_LATCH_RESET Katman 2 mandalını siler (update_latch_reset): PC10 10 ms HIGH, LOW, 5 ms bekle. PC10 HIGH iken 102 A
 * donanım koruması çalışmaz; bu yüzden sıra bitene kadar hiçbir FET açılmaz. Koşullar latch_reset_ok'ta; sayaç yalnız
 * reset'te sıfırlanır, 3 denemeden sonra komut reddedilir. Silinen mandal FET açmaz, iki yön ON komutu bekler.
 * Ön şarj zaman aşımı prechg_timeout'ta tutulur (CAN 0x101), kabul edilen DSG açma komutu siler. */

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
static volatile bool prechg_timeout = false;

typedef enum
{
    DSG_OFF,
    DSG_PRECHG,
    DSG_HANDOVER,
    DSG_ON
} dsg_step_t;

static dsg_step_t dsg_step = DSG_OFF;
static sw_timer_t step_timer;

typedef enum
{
    LATCH_IDLE,
    LATCH_PULSE,
    LATCH_SETTLE
} latch_step_t;

static latch_step_t latch_step = LATCH_IDLE;
static volatile uint8_t latch_reset_count = 0U;
static sw_timer_t latch_timer;
static sw_timer_t latch_wait_timer;     /* tetiklenmeden ya da son denemeden beri */
static bool l2_was_tripped = false;

static bool boot_cal = false;
static sw_timer_t boot_cal_timer;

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
            prechg_timeout = false;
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
            prechg_timeout = false;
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
            prechg_timeout = true;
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

static bool latch_reset_ok(const sm_data_t *data, bool l2_tripped)
{
    return l2_tripped &&
           (latch_reset_count < LIM_LATCH_RST_MAX_COUNT) &&
           sw_timer_expired(&latch_wait_timer, data->now_ms, LIM_LATCH_RST_WAIT_MS) &&
           data->adc_valid && data->bq_valid && (data->faults == 0U) &&
           (data->adc_current_ma < LIM_LATCH_RST_CURRENT_MA) &&
           (data->adc_current_ma > -LIM_LATCH_RST_CURRENT_MA) &&
           !bsp_fet_is_on(FET_CHG) && !bsp_fet_is_on(FET_DSG) && !bsp_fet_is_on(FET_PRECHG);
}

static void update_latch_reset(const sm_data_t *data, bool l2_tripped)
{
    switch (latch_step)
    {
    case LATCH_IDLE:
        if ((data->command == CMD_LATCH_RESET) && latch_reset_ok(data, l2_tripped))
        {
            latch_reset_count++;
            bsp_latch_reset_on();
            latch_step = LATCH_PULSE;
            sw_timer_start(&latch_timer, data->now_ms);
        }
        break;

    case LATCH_PULSE:
        if (sw_timer_expired(&latch_timer, data->now_ms, LIM_LATCH_RST_PULSE_MS))
        {
            bsp_latch_reset_off();
            latch_step = LATCH_SETTLE;
            sw_timer_start(&latch_timer, data->now_ms);
        }
        break;

    case LATCH_SETTLE:
        if (sw_timer_expired(&latch_timer, data->now_ms, LIM_LATCH_RST_SETTLE_MS))
        {
            latch_step = LATCH_IDLE;
            sw_timer_stop(&latch_timer);
            sw_timer_start(&latch_wait_timer, data->now_ms);
        }
        break;

    default:
        bsp_latch_reset_off();
        latch_step = LATCH_IDLE;
        sw_timer_stop(&latch_timer);
        break;
    }
}

static void update_boot_cal(bms_time_ms_t now_ms, bool safe_to_open)
{
    if (!boot_cal)
    {
        return;
    }

    if (!boot_cal_timer.active)
    {
        if (safe_to_open)
        {
            sw_timer_start(&boot_cal_timer, now_ms);
        }
    }
    else if (sw_timer_expired(&boot_cal_timer, now_ms, LIM_BOOT_CAL_MS))
    {
        boot_cal = false;
        sw_timer_stop(&boot_cal_timer);
    }
}

void statemachine_init(bool wait_command, bool calibrate)
{
    chg_wait_cmd = wait_command;
    dsg_wait_cmd = wait_command;
    chg_fault_wait = wait_command;
    dsg_fault_wait = wait_command;
    boot_cal = calibrate && !wait_command;
    sw_timer_stop(&boot_cal_timer);
}

void statemachine_step(const sm_data_t *data)
{
    bool l2_tripped;
    bool safe_to_open;
    bool open_allowed;

    if (data == NULL)
    {
        return;
    }

    l2_tripped = (bsp_pin_read(PIN_L2_FAULT) == 1U);

    if (l2_tripped && !l2_was_tripped)
    {
        sw_timer_start(&latch_wait_timer, data->now_ms);
    }
    l2_was_tripped = l2_tripped;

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

    update_latch_reset(data, l2_tripped);
    safe_to_open = !l2_tripped && (latch_step == LATCH_IDLE) && data->adc_valid && data->bq_valid;

    handle_command(data->command, data->faults, safe_to_open);

    update_boot_cal(data->now_ms, safe_to_open);
    open_allowed = safe_to_open && !boot_cal;

    if (open_allowed && !chg_is_blocked(data->faults) && !chg_wait_cmd)
    {
        bsp_fet_on(FET_CHG);
    }

    if (open_allowed && !dsg_is_blocked(data->faults) && !dsg_wait_cmd && (dsg_step == DSG_OFF))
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

bool statemachine_prechg_timed_out(void)
{
    return prechg_timeout;
}

bool statemachine_latch_reset_busy(void)
{
    return latch_step != LATCH_IDLE;
}

uint8_t statemachine_latch_reset_count(void)
{
    return latch_reset_count;
}
