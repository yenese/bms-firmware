/** @file protection.c
 *
 * @brief Katman 1 koruma: eşik aşılınca süre sayar, süre dolunca bit koyar, toparlanma eşiğinde biti kaldırır.
 */

#include <stddef.h>
#include <stdint.h>

#include "protection.h"
#include "bms_limits.h"

static prot_faults_t bq_bits;
static prot_faults_t adc_bits;

static uint32_t overvoltage_since_ms;
static uint32_t undervoltage_since_ms;
static uint32_t charge_cold_since_ms;
static uint32_t charge_hot_since_ms;
static uint32_t discharge_cold_since_ms;
static uint32_t discharge_hot_since_ms;
static uint32_t charge_overcurrent_since_ms;
static uint32_t charging_since_ms;
static uint32_t instant_overcurrent_since_ms;
static uint32_t bq_fault_since_ms;
static uint32_t adc_fault_since_ms;
static uint32_t shunt_since_ms;
static uint32_t last_adc_time_ms;
static int64_t  i2t_heat_bucket;

static int32_t highest_cell_mv(const meas_bq_t *bq_data);
static int32_t lowest_cell_mv(const meas_bq_t *bq_data);
static void check_voltage(const meas_bq_t *bq_data);
static void check_temperature(const meas_bq_t *bq_data);
static void check_charge_current(const meas_bq_t *bq_data);
static void check_discharge_current(const meas_adc_t *adc_data);
static void check_shunt(const meas_adc_t *adc_data, const meas_bq_t *bq_data);

void protection_init(void)
{
    bq_bits = 0U;
    adc_bits = 0U;
    overvoltage_since_ms = 0U;
    undervoltage_since_ms = 0U;
    charge_cold_since_ms = 0U;
    charge_hot_since_ms = 0U;
    discharge_cold_since_ms = 0U;
    discharge_hot_since_ms = 0U;
    charge_overcurrent_since_ms = 0U;
    charging_since_ms = 0U;
    instant_overcurrent_since_ms = 0U;
    bq_fault_since_ms = 0U;
    adc_fault_since_ms = 0U;
    shunt_since_ms = 0U;
    last_adc_time_ms = 0U;
    i2t_heat_bucket = 0;
}

void protection_bq_step(const meas_bq_t *bq_data, prot_faults_t *faults)
{
    if ((bq_data == NULL) || (faults == NULL))
    {
        return;
    }
    if (bq_data->valid)
    {
        check_voltage(bq_data);
        check_temperature(bq_data);
        check_charge_current(bq_data);
        bq_fault_since_ms = 0U;
        bq_bits &= ~PROT_BQ_FAULT;
    }
    else
    {
        if (bq_fault_since_ms == 0U)
        {
            bq_fault_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - bq_fault_since_ms) >= LIM_BQ_FAULT_MS)
        {
            bq_bits |= PROT_BQ_FAULT;
        }
    }
    *faults = bq_bits;
}

void protection_adc_step(const meas_adc_t *adc_data, const meas_bq_t *bq_data, prot_faults_t *faults)
{
    if ((adc_data == NULL) || (bq_data == NULL) || (faults == NULL))
    {
        return;
    }
    if (adc_data->valid)
    {
        check_discharge_current(adc_data);
        if (bq_data->valid)
        {
            check_shunt(adc_data, bq_data);
        }
        adc_fault_since_ms = 0U;
        adc_bits &= ~PROT_ADC_FAULT;
    }
    else
    {
        if (adc_fault_since_ms == 0U)
        {
            adc_fault_since_ms = adc_data->time_ms;
        }
        if ((adc_data->time_ms - adc_fault_since_ms) >= LIM_ADC_FAULT_MS)
        {
            adc_bits |= PROT_ADC_FAULT;
        }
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

    if (max_mv > LIM_CELL_OV_TRIP_MV)
    {
        if (overvoltage_since_ms == 0U)
        {
            overvoltage_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - overvoltage_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_CELL_OV;
        }
    }
    else
    {
        overvoltage_since_ms = 0U;
    }
    if (max_mv <= LIM_CELL_OV_CLEAR_MV)
    {
        bq_bits &= ~PROT_CELL_OV;
    }

    if (min_mv < LIM_CELL_UV_TRIP_MV)
    {
        if (undervoltage_since_ms == 0U)
        {
            undervoltage_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - undervoltage_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_CELL_UV;
        }
    }
    else
    {
        undervoltage_since_ms = 0U;
    }
    if (min_mv >= LIM_CELL_UV_CLEAR_MV)
    {
        bq_bits &= ~PROT_CELL_UV;
    }
}

static void check_temperature(const meas_bq_t *bq_data)
{
    int32_t temp = bq_data->temp_dc[MEAS_TEMP_TS1];

    if (temp < LIM_CHG_TEMP_LOW_TRIP_DC)
    {
        if (charge_cold_since_ms == 0U)
        {
            charge_cold_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - charge_cold_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_CHG_UT;
        }
    }
    else
    {
        charge_cold_since_ms = 0U;
    }
    if (temp >= LIM_CHG_TEMP_LOW_CLEAR_DC)
    {
        bq_bits &= ~PROT_CHG_UT;
    }

    if (temp > LIM_CHG_TEMP_HIGH_TRIP_DC)
    {
        if (charge_hot_since_ms == 0U)
        {
            charge_hot_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - charge_hot_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_CHG_OT;
        }
    }
    else
    {
        charge_hot_since_ms = 0U;
    }
    if (temp <= LIM_CHG_TEMP_HIGH_CLEAR_DC)
    {
        bq_bits &= ~PROT_CHG_OT;
    }

    if (temp < LIM_DSG_TEMP_LOW_TRIP_DC)
    {
        if (discharge_cold_since_ms == 0U)
        {
            discharge_cold_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - discharge_cold_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_DSG_UT;
        }
    }
    else
    {
        discharge_cold_since_ms = 0U;
    }
    if (temp >= LIM_DSG_TEMP_LOW_CLEAR_DC)
    {
        bq_bits &= ~PROT_DSG_UT;
    }

    if (temp > LIM_DSG_TEMP_HIGH_TRIP_DC)
    {
        if (discharge_hot_since_ms == 0U)
        {
            discharge_hot_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - discharge_hot_since_ms) >= LIM_VOLT_TEMP_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_DSG_OT;
        }
    }
    else
    {
        discharge_hot_since_ms = 0U;
    }
    if (temp <= LIM_DSG_TEMP_HIGH_CLEAR_DC)
    {
        bq_bits &= ~PROT_DSG_OT;
    }
}

static void check_charge_current(const meas_bq_t *bq_data)
{
    int32_t current = bq_data->current_ma;

    if (current > LIM_CHG_OC_TRIP_MA)
    {
        if (charge_overcurrent_since_ms == 0U)
        {
            charge_overcurrent_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - charge_overcurrent_since_ms) >= LIM_CHG_OC_TRIP_DELAY_MS)
        {
            bq_bits |= PROT_CHG_OC;
        }
    }
    else
    {
        charge_overcurrent_since_ms = 0U;
    }
    if (current < LIM_CHG_OC_CLEAR_MA)
    {
        bq_bits &= ~PROT_CHG_OC;
    }

    if (current > LIM_CHG_DIRECTION_MA)
    {
        if (charging_since_ms == 0U)
        {
            charging_since_ms = bq_data->time_ms;
        }
        if ((bq_data->time_ms - charging_since_ms) >= LIM_CHG_TIMEOUT_MS)
        {
            bq_bits |= PROT_CHG_TIMEOUT;
        }
    }
    else
    {
        charging_since_ms = 0U;
        bq_bits &= ~PROT_CHG_TIMEOUT;
    }
}

static void check_discharge_current(const meas_adc_t *adc_data)
{
    int64_t current = -(int64_t)adc_data->current_ma;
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

    i2t_heat_bucket += ((current * current)
                        - ((int64_t)LIM_I2T_CONTINUOUS_MA * LIM_I2T_CONTINUOUS_MA)) * dt;
    if (i2t_heat_bucket < 0)
    {
        i2t_heat_bucket = 0;
    }
    if (i2t_heat_bucket > LIM_I2T_TRIP_MA2_MS)
    {
        i2t_heat_bucket = LIM_I2T_TRIP_MA2_MS;
    }
    if (i2t_heat_bucket >= LIM_I2T_TRIP_MA2_MS)
    {
        adc_bits |= PROT_I2T;
    }
    if (i2t_heat_bucket < LIM_I2T_CLEAR_MA2_MS)
    {
        adc_bits &= ~PROT_I2T;
    }

    if (current >= LIM_INST_OC_MA)
    {
        if (instant_overcurrent_since_ms == 0U)
        {
            instant_overcurrent_since_ms = adc_data->time_ms;
        }
        if ((adc_data->time_ms - instant_overcurrent_since_ms) >= LIM_INST_OC_DELAY_MS)
        {
            adc_bits |= PROT_OC_INST;
        }
    }
    else
    {
        instant_overcurrent_since_ms = 0U;
        adc_bits &= ~PROT_OC_INST;
    }
}

static void check_shunt(const meas_adc_t *adc_data, const meas_bq_t *bq_data)
{
    int32_t sh_ma = (adc_data->current_ma < 0) ? -adc_data->current_ma : 0;
    int32_t afe_ma = (bq_data->current_ma < 0) ? -bq_data->current_ma : 0;
    int32_t diff_ma = (sh_ma > afe_ma) ? (sh_ma - afe_ma) : (afe_ma - sh_ma);

    if (diff_ma > LIM_SHUNT_DIFF_MA)
    {
        if (shunt_since_ms == 0U)
        {
            shunt_since_ms = adc_data->time_ms;
        }
        if ((adc_data->time_ms - shunt_since_ms) >= LIM_SHUNT_DELAY_MS)
        {
            adc_bits |= PROT_SHUNT_OPEN;
        }
    }
    else
    {
        shunt_since_ms = 0U;
        adc_bits &= ~PROT_SHUNT_OPEN;
    }
}
