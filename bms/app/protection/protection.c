/** @file protection.c
 *
 * @brief Katman 1 koruma: eşik aşılınca süre sayar, süre dolunca bit koyar, toparlanma eşiğinde biti kaldırır.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "protection.h"
#include "bms_limits.h"
#include "sw_timer.h"

#define I2T_CHECK_KEY 0x49325421UL

static prot_faults_t bq_bits;
static prot_faults_t adc_bits;

static sw_timer_t ov_timer;
static sw_timer_t uv_timer;
static sw_timer_t chg_cold_timer;
static sw_timer_t chg_hot_timer;
static sw_timer_t dsg_cold_timer;
static sw_timer_t dsg_hot_timer;
static sw_timer_t chg_oc_timer;
static sw_timer_t chg_time_timer;
static sw_timer_t bq_fault_timer;

static sw_timer_t inst_oc_timer;
static sw_timer_t adc_fault_timer;
static sw_timer_t shunt_timer;

static uint32_t last_adc_time_ms;

typedef struct
{
    int64_t  heat;
    uint32_t tripped;
    uint32_t check;
} i2t_store_t;

static i2t_store_t i2t __attribute__((section(".noinit")));

static uint32_t i2t_check(void)
{
    return ~((uint32_t)i2t.heat ^ (uint32_t)((uint64_t)i2t.heat >> 32) ^ i2t.tripped ^ I2T_CHECK_KEY);
}

static bool i2t_store_valid(void)
{
    return (i2t.check == i2t_check()) && (i2t.tripped <= 1U) &&
           (i2t.heat >= 0) && (i2t.heat <= LIM_I2T_TRIP_MA2_MS);
}

static int32_t highest_cell_mv(const meas_bq_t *bq_data);
static int32_t lowest_cell_mv(const meas_bq_t *bq_data);
static void check_voltage(const meas_bq_t *bq_data);
static void check_temperature(const meas_bq_t *bq_data);
static void check_charge_current(const meas_bq_t *bq_data);
static void check_discharge_current(const meas_adc_t *adc_data);
static void check_shunt(const meas_adc_t *adc_data, const meas_bq_t *bq_data);

static void reset_bq_timers(void)
{
    sw_timer_stop(&ov_timer);
    sw_timer_stop(&uv_timer);
    sw_timer_stop(&chg_cold_timer);
    sw_timer_stop(&chg_hot_timer);
    sw_timer_stop(&dsg_cold_timer);
    sw_timer_stop(&dsg_hot_timer);
    sw_timer_stop(&chg_oc_timer);
    sw_timer_stop(&chg_time_timer);
}

static void reset_adc_timers(void)
{
    sw_timer_stop(&inst_oc_timer);
    sw_timer_stop(&shunt_timer);
}

static void update_fault(prot_faults_t *bits, prot_faults_t flag, sw_timer_t *timer,
                         bool trip, bool clear, uint32_t now_ms, uint32_t delay_ms)
{
    if (trip)
    {
        if (!timer->active)
        {
            sw_timer_start(timer, now_ms);
        }
        if (sw_timer_expired(timer, now_ms, delay_ms))
        {
            *bits |= flag;
        }
    }
    else
    {
        sw_timer_stop(timer);
    }

    if (clear)
    {
        *bits &= ~flag;
    }
}

void protection_init(bool keep_i2t)
{
    if (!keep_i2t || !i2t_store_valid())
    {
        i2t.heat = 0;
        i2t.tripped = 0U;
        i2t.check = i2t_check();
    }

    bq_bits = 0U;
    adc_bits = (i2t.tripped != 0U) ? PROT_I2T : 0U;

    reset_bq_timers();
    sw_timer_stop(&bq_fault_timer);
    reset_adc_timers();
    sw_timer_stop(&adc_fault_timer);

    last_adc_time_ms = 0U;
}

void protection_bq_step(const meas_bq_t *bq_data, prot_faults_t *faults)
{
    if ((bq_data == NULL) || (faults == NULL))
    {
        return;
    }

    update_fault(&bq_bits, PROT_BQ_FAULT, &bq_fault_timer,
                 !bq_data->valid, bq_data->valid, bq_data->time_ms, LIM_BQ_FAULT_MS);

    if (bq_data->valid)
    {
        check_voltage(bq_data);
        check_temperature(bq_data);
        check_charge_current(bq_data);
    }
    else
    {
        reset_bq_timers();
    }

    *faults = bq_bits;
}

void protection_adc_step(const meas_adc_t *adc_data, const meas_bq_t *bq_data, prot_faults_t *faults)
{
    if ((adc_data == NULL) || (bq_data == NULL) || (faults == NULL))
    {
        return;
    }

    update_fault(&adc_bits, PROT_ADC_FAULT, &adc_fault_timer,
                 !adc_data->valid, adc_data->valid, adc_data->time_ms, LIM_ADC_FAULT_MS);

    if (adc_data->valid)
    {
        check_discharge_current(adc_data);

        if (bq_data->valid)
        {
            check_shunt(adc_data, bq_data);
        }
        else
        {
            sw_timer_stop(&shunt_timer);
        }
    }
    else
    {
        reset_adc_timers();
    }

    *faults = adc_bits;
}

static int32_t highest_cell_mv(const meas_bq_t *bq_data)
{
    int32_t highest_mv = bq_data->cell_mv[0];
    uint32_t i;

    for (i = 1U; i < MEAS_CELL_COUNT; i++)
    {
        if ((int32_t)bq_data->cell_mv[i] > highest_mv)
        {
            highest_mv = bq_data->cell_mv[i];
        }
    }

    return highest_mv;
}

static int32_t lowest_cell_mv(const meas_bq_t *bq_data)
{
    int32_t lowest_mv = bq_data->cell_mv[0];
    uint32_t i;

    for (i = 1U; i < MEAS_CELL_COUNT; i++)
    {
        if ((int32_t)bq_data->cell_mv[i] < lowest_mv)
        {
            lowest_mv = bq_data->cell_mv[i];
        }
    }

    return lowest_mv;
}

static void check_voltage(const meas_bq_t *bq_data)
{
    int32_t max_mv = highest_cell_mv(bq_data);
    int32_t min_mv = lowest_cell_mv(bq_data);

    update_fault(&bq_bits, PROT_CELL_OV, &ov_timer,
                 max_mv > LIM_CELL_OV_TRIP_MV, max_mv <= LIM_CELL_OV_CLEAR_MV,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
    update_fault(&bq_bits, PROT_CELL_UV, &uv_timer,
                 min_mv < LIM_CELL_UV_TRIP_MV, min_mv >= LIM_CELL_UV_CLEAR_MV,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
}

static void check_temperature(const meas_bq_t *bq_data)
{
    int32_t temp = bq_data->temp_dc[MEAS_TEMP_TS1];

    update_fault(&bq_bits, PROT_CHG_UT, &chg_cold_timer,
                 temp < LIM_CHG_TEMP_LOW_TRIP_DC, temp >= LIM_CHG_TEMP_LOW_CLEAR_DC,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
    update_fault(&bq_bits, PROT_CHG_OT, &chg_hot_timer,
                 temp > LIM_CHG_TEMP_HIGH_TRIP_DC, temp <= LIM_CHG_TEMP_HIGH_CLEAR_DC,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
    update_fault(&bq_bits, PROT_DSG_UT, &dsg_cold_timer,
                 temp < LIM_DSG_TEMP_LOW_TRIP_DC, temp >= LIM_DSG_TEMP_LOW_CLEAR_DC,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
    update_fault(&bq_bits, PROT_DSG_OT, &dsg_hot_timer,
                 temp > LIM_DSG_TEMP_HIGH_TRIP_DC, temp <= LIM_DSG_TEMP_HIGH_CLEAR_DC,
                 bq_data->time_ms, LIM_VOLT_TEMP_TRIP_DELAY_MS);
}

static void check_charge_current(const meas_bq_t *bq_data)
{
    int32_t current = bq_data->current_ma;
    bool chg_active = (current > LIM_CHG_DIRECTION_MA);

    update_fault(&bq_bits, PROT_CHG_OC, &chg_oc_timer,
                 current > LIM_CHG_OC_TRIP_MA, current < LIM_CHG_OC_CLEAR_MA,
                 bq_data->time_ms, LIM_CHG_OC_TRIP_DELAY_MS);
    update_fault(&bq_bits, PROT_CHG_TIMEOUT, &chg_time_timer,
                 chg_active, !chg_active,
                 bq_data->time_ms, LIM_CHG_TIMEOUT_MS);
}

static void check_discharge_current(const meas_adc_t *adc_data)
{
    int64_t current = -(int64_t)adc_data->current_avg_ma;
    int64_t raw_current = -(int64_t)adc_data->current_ma;
    int64_t dt = 0;

    if (current < 0)
    {
        current = 0;
    }

    if (last_adc_time_ms != 0U)
    {
        dt = (int64_t)(adc_data->time_ms - last_adc_time_ms);
        if (dt > (int64_t)LIM_I2T_MAX_DT_MS)
        {
            dt = (int64_t)LIM_I2T_MAX_DT_MS;
        }
    }
    last_adc_time_ms = adc_data->time_ms;

    i2t.heat += ((current * current)
                 - ((int64_t)LIM_I2T_CONTINUOUS_MA * LIM_I2T_CONTINUOUS_MA)) * dt;

    if (i2t.heat < 0)
    {
        i2t.heat = 0;
    }
    if (i2t.heat > LIM_I2T_TRIP_MA2_MS)
    {
        i2t.heat = LIM_I2T_TRIP_MA2_MS;
    }

    if (i2t.heat >= LIM_I2T_TRIP_MA2_MS)
    {
        adc_bits |= PROT_I2T;
    }
    if (i2t.heat < LIM_I2T_CLEAR_MA2_MS)
    {
        adc_bits &= ~PROT_I2T;
    }
    i2t.tripped = ((adc_bits & PROT_I2T) != 0U) ? 1U : 0U;
    i2t.check = i2t_check();

    bool inst_over = (raw_current >= LIM_INST_OC_MA);

    update_fault(&adc_bits, PROT_OC_INST, &inst_oc_timer,
                 inst_over, !inst_over,
                 adc_data->time_ms, LIM_INST_OC_DELAY_MS);
}

static void check_shunt(const meas_adc_t *adc_data, const meas_bq_t *bq_data)
{
    int32_t sh_ma = (adc_data->current_avg_ma < 0) ? -adc_data->current_avg_ma : 0;
    int32_t afe_ma = (bq_data->current_ma < 0) ? -bq_data->current_ma : 0;
    int32_t diff_ma = (sh_ma > afe_ma) ? (sh_ma - afe_ma) : (afe_ma - sh_ma);
    bool mismatch = (diff_ma > LIM_SHUNT_DIFF_MA);

    update_fault(&adc_bits, PROT_SHUNT_OPEN, &shunt_timer,
                 mismatch, !mismatch,
                 adc_data->time_ms, LIM_SHUNT_DELAY_MS);
}
