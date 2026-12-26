/** @file can_msg.c
 *
 * @brief CAN mesajlarının paketlenmesi, gönderme zamanlaması ve 0x200 komutları.
 *
 * Çok baytlı alanlar little-endian. Akım içeride şarj +, CAN'de deşarj +. Geçersiz ölçümün alanları 0 gönderilir
 * (sıcaklıkta 0 = -40 °C); şartnamede "veri yok" değeri tanımlı değil.
 * Warning_Bitmask'ta bit sırası şartnamede yazmaz, sayılış sırası (OV, UV, OT, OC) b0'dan alındı. Uyarı FET kapatmaz.
 * Fault_Bitmask'ta b11 ADC_FAULT, b12 BQ_ALARM, b13 CHG_TIMEOUT şartnamede yoktur, bizim eklememizdir; b14-b15 boş.
 * Sıfırlama komutları yalnız bu açılışta SAFE_OFF gelmiş, ardından ENABLE gelmemiş ve üç FET kapalıyken kabul edilir;
 * böylece yinelenen mesaj yeniden başlayan kartı tekrar başlatmaz.
 * CAN_WD_TIMEOUT, en az bir geçerli 0x200 geldikten sonra HOST_TIMEOUT_MS boyunca gelmezse konur; FET'e dokunmaz.
 */

#include <stddef.h>
#include <stdint.h>

#include "can_msg.h"
#include "balancing.h"
#include "bms_limits.h"
#include "bsp_can.h"
#include "bsp_gpio.h"
#include "storage.h"
#include "sw_timer.h"

#define ID_STATUS            0x100U
#define ID_FAULTS            0x101U
#define ID_CELLS_1_4         0x102U
#define ID_CELLS_5_8         0x103U
#define ID_TEMP_DIAG         0x104U

#define HOST_KEY             0xA5U
#define HOST_COMMAND_DLC_MIN 2U
#define HOST_ENABLE_DSG      0x01U
#define HOST_ENABLE_CHG      0x02U
#define HOST_ENABLE_BOTH     0x03U
#define HOST_SAFE_OFF        0x04U
#define HOST_RESET_HW_LATCH  0x05U
#define HOST_BAL_AUTO        0x06U
#define HOST_BAL_FORCE_OFF   0x07U
#define HOST_OFFSET_RESET    0x08U
#define HOST_FULL_RESET      0x09U

#define FLT_HW_LATCH         (1U << 0)
#define FLT_CELL_OVP         (1U << 1)
#define FLT_CELL_UVP         (1U << 2)
#define FLT_SW_OCP_DSG       (1U << 3)
#define FLT_SW_OCP_CHG       (1U << 4)
#define FLT_OTP              (1U << 5)
#define FLT_UTP_CHG          (1U << 6)
#define FLT_PRECHG_TIMEOUT   (1U << 7)
#define FLT_SHUNT_OPEN       (1U << 8)
#define FLT_AFE_LOST         (1U << 9)
#define FLT_CAN_WD_TIMEOUT   (1U << 10)
#define FLT_ADC_FAULT        (1U << 11)
#define FLT_BQ_ALARM         (1U << 12)
#define FLT_CHG_TIMEOUT      (1U << 13)

#define WARN_OV              (1U << 0)
#define WARN_UV              (1U << 1)
#define WARN_OT              (1U << 2)
#define WARN_OC              (1U << 3)

#define PACK_CURRENT_MA_LSB  10
#define INA_CURRENT_MA_LSB   100
#define PACK_N_MV_LSB        200U
#define TEMP_OFFSET_DC       400
#define CELLS_PER_MSG        4U
#define ALIVE_MASK           0x0FU

#define EST_STALE_MS         500U       /* kestirim bu süre yenilenmezse SoC ve SoH 0 gönderilir */
#define HOST_TIMEOUT_MS      3000U      /* 1 Hz heartbeat'in üç turu; şartnamede süre yok */
#define RECOVER_PERIOD_MS    100U

typedef enum
{
    MSG_FAULTS,
    MSG_STATUS,
    MSG_CELLS_1_4,
    MSG_CELLS_5_8,
    MSG_TEMP_DIAG,
    MSG_COUNT
} msg_index_t;

typedef struct
{
    const meas_adc_t *adc;
    const meas_bq_t  *bq;
    const est_out_t  *est;
    uint16_t          fault_bits;
    uint8_t           state;
    bms_time_ms_t     now_ms;
} msg_data_t;

typedef struct
{
    uint16_t      id;
    bms_time_ms_t period_ms;
    void        (*pack)(const msg_data_t *in, uint8_t *data);
    sw_timer_t    timer;
    bool          pending;
} tx_msg_t;

static void pack_status(const msg_data_t *in, uint8_t *data);
static void pack_faults(const msg_data_t *in, uint8_t *data);
static void pack_cells_1_4(const msg_data_t *in, uint8_t *data);
static void pack_cells_5_8(const msg_data_t *in, uint8_t *data);
static void pack_temp_diag(const msg_data_t *in, uint8_t *data);

static tx_msg_t messages[MSG_COUNT] =
{
    [MSG_FAULTS]    = { .id = ID_FAULTS,    .period_ms = 100U, .pack = pack_faults },
    [MSG_STATUS]    = { .id = ID_STATUS,    .period_ms = 100U, .pack = pack_status },
    [MSG_CELLS_1_4] = { .id = ID_CELLS_1_4, .period_ms = 200U, .pack = pack_cells_1_4 },
    [MSG_CELLS_5_8] = { .id = ID_CELLS_5_8, .period_ms = 200U, .pack = pack_cells_5_8 },
    [MSG_TEMP_DIAG] = { .id = ID_TEMP_DIAG, .period_ms = 500U, .pack = pack_temp_diag }
};

static sw_timer_t host_timer;
static sw_timer_t recover_timer;
static uint16_t   sent_fault_bits = 0U;
static uint8_t    alive_counter   = 0U;
static bool       data_seen       = false;
static bool       safe_off_seen   = false;

static void put_u16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value & 0xFFU);
    data[1] = (uint8_t)(value >> 8);
}

static void put_current(uint8_t *data, bms_ma_t current_ma, int32_t ma_per_lsb)
{
    int32_t value = -(current_ma / ma_per_lsb);

    if (value > INT16_MAX)
    {
        value = INT16_MAX;
    }
    else if (value < INT16_MIN)
    {
        value = INT16_MIN;
    }
    put_u16(data, (uint16_t)(int16_t)value);
}

uint8_t can_msg_to_percent(float ratio)
{
    uint8_t percent = 0U;

    if (ratio >= 1.0f)
    {
        percent = 100U;
    }
    else if (ratio > 0.0f)
    {
        percent = (uint8_t)((ratio * 100.0f) + 0.5f);
    }
    return percent;
}

static uint8_t to_can_temp(bms_deci_degc_t temp_dc)
{
    int32_t value = ((int32_t)temp_dc + TEMP_OFFSET_DC + 5) / 10;

    if (value < 0)
    {
        value = 0;
    }
    else if (value > UINT8_MAX)
    {
        value = UINT8_MAX;
    }
    return (uint8_t)value;
}

static bool any_set(prot_faults_t faults, prot_faults_t mask)
{
    return (faults & mask) != 0U;
}

static uint16_t get_fault_bits(prot_faults_t faults, bms_time_ms_t now_ms)
{
    uint16_t bits = 0U;

    bits |= (bsp_pin_read(PIN_L2_FAULT) == 1U) ? FLT_HW_LATCH : 0U;
    bits |= any_set(faults, PROT_CELL_OV) ? FLT_CELL_OVP : 0U;
    bits |= any_set(faults, PROT_CELL_UV) ? FLT_CELL_UVP : 0U;
    bits |= any_set(faults, PROT_I2T | PROT_OC_INST) ? FLT_SW_OCP_DSG : 0U;
    bits |= any_set(faults, PROT_CHG_OC) ? FLT_SW_OCP_CHG : 0U;
    bits |= any_set(faults, PROT_CHG_OT | PROT_DSG_OT) ? FLT_OTP : 0U;
    bits |= any_set(faults, PROT_CHG_UT | PROT_DSG_UT) ? FLT_UTP_CHG : 0U;
    bits |= statemachine_prechg_timed_out() ? FLT_PRECHG_TIMEOUT : 0U;
    bits |= any_set(faults, PROT_SHUNT_OPEN) ? FLT_SHUNT_OPEN : 0U;
    bits |= any_set(faults, PROT_BQ_FAULT) ? FLT_AFE_LOST : 0U;
    bits |= sw_timer_expired(&host_timer, now_ms, HOST_TIMEOUT_MS) ? FLT_CAN_WD_TIMEOUT : 0U;
    bits |= any_set(faults, PROT_ADC_FAULT) ? FLT_ADC_FAULT : 0U;
    bits |= any_set(faults, PROT_BQ_ALARM) ? FLT_BQ_ALARM : 0U;
    bits |= any_set(faults, PROT_CHG_TIMEOUT) ? FLT_CHG_TIMEOUT : 0U;

    return bits;
}

void can_msg_get_cell_range(const meas_bq_t *bq, bms_cell_mv_t *max_mv, bms_cell_mv_t *min_mv)
{
    uint32_t i;

    *max_mv = bq->cell_mv[0];
    *min_mv = bq->cell_mv[0];

    for (i = 1U; i < MEAS_CELL_COUNT; i++)
    {
        if (bq->cell_mv[i] > *max_mv)
        {
            *max_mv = bq->cell_mv[i];
        }
        if (bq->cell_mv[i] < *min_mv)
        {
            *min_mv = bq->cell_mv[i];
        }
    }
}

static uint16_t get_warning_bits(const meas_bq_t *bq)
{
    bms_cell_mv_t max_mv;
    bms_cell_mv_t min_mv;
    uint16_t bits = 0U;

    if (bq->valid)
    {
        can_msg_get_cell_range(bq, &max_mv, &min_mv);

        bits |= (max_mv >= LIM_WARN_CELL_OV_MV) ? WARN_OV : 0U;
        bits |= (min_mv <= LIM_WARN_CELL_UV_MV) ? WARN_UV : 0U;
        bits |= (bq->temp_dc[MEAS_TEMP_TS1] >= LIM_WARN_TEMP_HIGH_DC) ? WARN_OT : 0U;
        bits |= ((bq->current_ma >= LIM_WARN_CHG_OC_MA) || (bq->current_ma <= -LIM_WARN_DSG_OC_MA)) ? WARN_OC : 0U;
    }
    return bits;
}

/* FET açıksa durum FET'lerden gelir: tek yönü kapatan arızada öbür yön çalışır, arıza 0x101'den okunur. */
can_state_t can_msg_get_state(prot_faults_t faults)
{
    bool dsg_on = bsp_fet_is_on(FET_DSG);
    bool chg_on = bsp_fet_is_on(FET_CHG);
    can_state_t state;

    if (bsp_fet_is_on(FET_PRECHG))
    {
        state = STATE_PRECHG;
    }
    else if (dsg_on && chg_on)
    {
        state = STATE_BOTH;
    }
    else if (dsg_on)
    {
        state = STATE_DSG;
    }
    else if (chg_on)
    {
        state = STATE_CHG;
    }
    else if ((bsp_pin_read(PIN_L2_FAULT) == 1U) || (faults != 0U) || statemachine_fault_waiting())
    {
        state = STATE_FAULT;
    }
    else if (!data_seen)
    {
        state = STATE_INIT;
    }
    else
    {
        state = STATE_IDLE;
    }
    return state;
}

bool can_msg_est_fresh(const est_out_t *est, bms_time_ms_t now_ms)
{
    return (est != NULL) && (est->time_ms != 0U) && ((now_ms - est->time_ms) <= EST_STALE_MS);
}

static void pack_status(const msg_data_t *in, uint8_t *data)
{
    bool est_ok = can_msg_est_fresh(in->est, in->now_ms);

    data[0] = in->state;
    put_u16(&data[1], in->bq->stack_mv);
    put_current(&data[3], in->bq->current_ma, PACK_CURRENT_MA_LSB);
    data[5] = est_ok ? can_msg_to_percent(in->est->soc) : 0U;
    data[6] = est_ok ? can_msg_to_percent(in->est->soh) : 0U;
    data[7] = (uint8_t)((bsp_fet_is_on(FET_DSG) ? 0x01U : 0U) |
                        (bsp_fet_is_on(FET_CHG) ? 0x02U : 0U) |
                        (bsp_fet_is_on(FET_PRECHG) ? 0x04U : 0U) |
                        (balancing_is_active() ? 0x08U : 0U) |
                        ((uint32_t)alive_counter << 4));
}

static void pack_faults(const msg_data_t *in, uint8_t *data)
{
    uint32_t pack_n = in->adc->pack_n_mv / PACK_N_MV_LSB;

    put_u16(&data[0], in->fault_bits);
    put_u16(&data[2], get_warning_bits(in->bq));
    put_current(&data[4], in->adc->current_avg_ma, INA_CURRENT_MA_LSB);
    data[6] = (pack_n > UINT8_MAX) ? UINT8_MAX : (uint8_t)pack_n;
    data[7] = statemachine_latch_reset_count();
}

static void pack_cells(const meas_bq_t *bq, uint32_t first, uint8_t *data)
{
    uint32_t i;

    for (i = 0U; i < CELLS_PER_MSG; i++)
    {
        put_u16(&data[i * 2U], bq->cell_mv[first + i]);
    }
}

static void pack_cells_1_4(const msg_data_t *in, uint8_t *data)
{
    pack_cells(in->bq, 0U, data);
}

static void pack_cells_5_8(const msg_data_t *in, uint8_t *data)
{
    pack_cells(in->bq, CELLS_PER_MSG, data);
}

static void pack_temp_diag(const msg_data_t *in, uint8_t *data)
{
    const meas_bq_t *bq = in->bq;
    bms_cell_mv_t max_mv;
    bms_cell_mv_t min_mv;

    can_msg_get_cell_range(bq, &max_mv, &min_mv);

    if (bq->valid)
    {
        data[0] = to_can_temp(bq->temp_dc[MEAS_TEMP_TS1]);
        data[1] = to_can_temp(bq->ntc_dc[MEAS_NTC_TS2]);
        data[2] = to_can_temp(bq->ntc_dc[MEAS_NTC_TS3]);
        data[3] = to_can_temp(bq->temp_dc[MEAS_TEMP_INT]);
    }
    put_u16(&data[4], max_mv);
    put_u16(&data[6], min_mv);
}

/* Kaymasız periyot: sonraki zaman öncekinin üstüne eklenir, bir turdan fazla geç kalındıysa şimdiden başlar. */
static bool period_due(sw_timer_t *timer, bms_time_ms_t now_ms, bms_time_ms_t period_ms)
{
    if (timer->active && !sw_timer_expired(timer, now_ms, period_ms))
    {
        return false;
    }

    if (timer->active && (sw_timer_elapsed(timer, now_ms) < (2U * period_ms)))
    {
        sw_timer_start(timer, timer->start_ms + period_ms);
    }
    else
    {
        sw_timer_start(timer, now_ms);
    }
    return true;
}

static void recover_step(bms_time_ms_t now_ms)
{
    can_status_t status;

    if ((bsp_can_get_status(&status) != BMS_OK) || !status.bus_off)
    {
        sw_timer_stop(&recover_timer);
    }
    else if (!recover_timer.active)
    {
        sw_timer_start(&recover_timer, now_ms);
    }
    else if (sw_timer_expired(&recover_timer, now_ms, RECOVER_PERIOD_MS))
    {
        (void)bsp_can_recover();
        sw_timer_start(&recover_timer, now_ms);
    }
    else
    {
        /* sonraki denemeyi bekle */
    }
}

static bms_status_t send_message(const tx_msg_t *msg, const msg_data_t *in)
{
    can_frame_t frame = { .id = msg->id, .dlc = CAN_DATA_MAX };

    msg->pack(in, frame.data);
    return bsp_can_send(&frame);
}

void can_msg_step(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                  bms_time_ms_t now_ms)
{
    msg_data_t in;
    uint32_t i;

    if ((adc == NULL) || (bq == NULL) || (est == NULL))
    {
        return;
    }

    data_seen = data_seen || (adc->valid && bq->valid);

    in.adc = adc;
    in.bq = bq;
    in.est = est;
    in.fault_bits = get_fault_bits(faults, now_ms);
    in.state = (uint8_t)can_msg_get_state(faults);
    in.now_ms = now_ms;

    recover_step(now_ms);

    for (i = 0U; i < MSG_COUNT; i++)
    {
        if (period_due(&messages[i].timer, now_ms, messages[i].period_ms))
        {
            messages[i].pending = true;
        }
    }
    if (in.fault_bits != sent_fault_bits)
    {
        messages[MSG_FAULTS].pending = true;
    }

    for (i = 0U; i < MSG_COUNT; i++)
    {
        if (messages[i].pending)
        {
            if (send_message(&messages[i], &in) != BMS_OK)
            {
                break;
            }
            messages[i].pending = false;

            if (i == MSG_FAULTS)
            {
                sent_fault_bits = in.fault_bits;
            }
            else if (i == MSG_STATUS)
            {
                alive_counter = (alive_counter + 1U) & ALIVE_MASK;
            }
            else
            {
                /* ek işlem yok */
            }
        }
    }
}

void can_msg_send_all(void)
{
    uint32_t i;

    for (i = 0U; i < MSG_COUNT; i++)
    {
        messages[i].pending = true;
    }
}

static void request_reset(storage_reset_t reset)
{
    if (safe_off_seen && !bsp_fet_is_on(FET_DSG) && !bsp_fet_is_on(FET_CHG) && !bsp_fet_is_on(FET_PRECHG))
    {
        storage_request_reset(reset);
    }
}

static sm_command_t run_host_command(uint8_t code)
{
    sm_command_t command = CMD_NONE;

    switch (code)
    {
    case HOST_ENABLE_DSG:
        command = CMD_DSG_ON;
        safe_off_seen = false;
        break;

    case HOST_ENABLE_CHG:
        command = CMD_CHG_ON;
        safe_off_seen = false;
        break;

    case HOST_ENABLE_BOTH:
        command = CMD_ALL_ON;
        safe_off_seen = false;
        break;

    case HOST_SAFE_OFF:
        command = CMD_ALL_OFF;
        safe_off_seen = true;
        break;

    case HOST_RESET_HW_LATCH:
        command = CMD_LATCH_RESET;
        break;

    case HOST_BAL_AUTO:
        balancing_set_enabled(true);
        break;

    case HOST_BAL_FORCE_OFF:
        balancing_set_enabled(false);
        break;

    case HOST_OFFSET_RESET:
        request_reset(STORAGE_RESET_OFFSET);
        break;

    case HOST_FULL_RESET:
        request_reset(STORAGE_RESET_FULL);
        break;

    default:
        break;
    }
    return command;
}

bool can_msg_read_command(bms_time_ms_t now_ms, sm_command_t *command)
{
    can_frame_t frame;

    if (command == NULL)
    {
        return false;
    }
    *command = CMD_NONE;

    while ((*command == CMD_NONE) && (bsp_can_read(&frame, 1U) == 1U))
    {
        if ((frame.id == CAN_MSG_HOST_ID) && (frame.dlc >= HOST_COMMAND_DLC_MIN) && (frame.data[1] == HOST_KEY))
        {
            sw_timer_start(&host_timer, now_ms);
            *command = run_host_command(frame.data[0]);
        }
    }
    return (*command != CMD_NONE);
}
