/** @file fake_bq76952.c
 *
 * @brief BQ76952 emülatörü. CRC, checksum ve register hesapları sürücüden bağımsız olarak TRM'den yazılmıştır.
 */

#include <string.h>

#include "bms_test.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"

#define SUBCMD_RESET_DEVICE   0x0012U
#define REG_ALARM_RAW         0x64U
#define REG_ALARM_ENABLE      0x66U
#define REG_FET_STATUS        0x7FU
#define BATTERY_STATUS_POR    0x0008U
#define BATTERY_STATUS_SEC    0x0100U
#define DA_CONFIG_DEFAULT     0x05U
#define DASTATUS5_CC3_OFFSET  20U

fake_bq_t fake_bq;

static uint8_t crc8_byte(uint8_t crc, uint8_t value)
{
    int bit;

    crc ^= value;
    for (bit = 0; bit < 8; bit++)
    {
        crc = (uint8_t)(((uint32_t)crc << 1) ^ (((crc & 0x80U) != 0U) ? 0x07U : 0U));
    }
    return crc;
}

static void put16(uint8_t *out, int32_t value)
{
    out[0] = (uint8_t)((uint32_t)value & 0xFFU);
    out[1] = (uint8_t)(((uint32_t)value >> 8) & 0xFFU);
}

static void put32(uint8_t *out, uint32_t value)
{
    put16(out, (int32_t)(value & 0xFFFFU));
    put16(&out[2], (int32_t)(value >> 16));
}

static int32_t clamp16(int32_t value)
{
    return (value > INT16_MAX) ? INT16_MAX : ((value < INT16_MIN) ? INT16_MIN : value);
}

static uint8_t da_config(void)
{
    return fake_bq.dm[BQ76952_DM_DA_CONFIG - FAKE_BQ_DM_BASE];
}

static int32_t to_user_volts(int32_t mv)
{
    return clamp16(((da_config() & BQ76952_DA_USER_VOLTS_CV) != 0U) ? (mv / 10) : mv);
}

static int32_t to_user_amps(int32_t ma)
{
    switch (da_config() & BQ76952_DA_USER_AMPS_MASK)
    {
    case 0U:  return clamp16(ma * 10);
    case 1U:  return clamp16(ma);
    case 2U:  return clamp16(ma / 10);
    default:  return clamp16(ma / 100);
    }
}

static uint8_t register_value(uint8_t reg)
{
    uint8_t image[128];
    uint16_t battery;
    uint16_t mask;
    uint32_t i;

    memset(image, 0, sizeof(image));
    image[0x02] = fake_bq.safety_alert_a;
    image[0x03] = fake_bq.safety_status_a;
    image[0x04] = fake_bq.safety_alert_b;
    image[0x05] = fake_bq.safety_status_b;
    image[0x06] = fake_bq.safety_alert_c;
    image[0x07] = fake_bq.safety_status_c;
    memcpy(&image[BQ76952_CMD_PF_ALERT_A], fake_bq.pf, sizeof(fake_bq.pf));

    battery = (uint16_t)(fake_bq.battery_status_extra | BATTERY_STATUS_SEC);
    battery |= fake_bq.cfgupdate ? BQ76952_BATTERY_STATUS_CFGUPDATE : 0U;
    battery |= fake_bq.por ? BATTERY_STATUS_POR : 0U;
    put16(&image[BQ76952_CMD_BATTERY_STATUS], battery);

    for (i = 0U; i < FAKE_BQ_CELL_COUNT; i++)
    {
        put16(&image[BQ76952_CMD_CELL1_VOLTAGE + (2U * i)], fake_bq.cell_mv[i]);
    }
    put16(&image[BQ76952_CMD_STACK_VOLTAGE], to_user_volts(fake_bq.stack_mv));
    put16(&image[BQ76952_CMD_PACK_VOLTAGE], to_user_volts(fake_bq.pack_mv));
    put16(&image[BQ76952_CMD_LD_VOLTAGE], to_user_volts(fake_bq.ld_mv));
    put16(&image[BQ76952_CMD_CC2_CURRENT], to_user_amps(fake_bq.current_ma));

    mask = (uint16_t)(fake_bq.dm[BQ76952_DM_DEFAULT_ALARM_MASK - FAKE_BQ_DM_BASE] |
                      (fake_bq.dm[BQ76952_DM_DEFAULT_ALARM_MASK - FAKE_BQ_DM_BASE + 1U] << 8));
    put16(&image[BQ76952_CMD_ALARM_STATUS], fake_bq.alarm_status);
    put16(&image[REG_ALARM_RAW], fake_bq.alarm_status);
    put16(&image[REG_ALARM_ENABLE], mask);

    put16(&image[BQ76952_CMD_INT_TEMP], fake_bq.temp_dc[FAKE_BQ_TEMP_INT] + 2731);
    put16(&image[BQ76952_CMD_TS1_TEMP], fake_bq.temp_dc[FAKE_BQ_TEMP_TS1] + 2731);
    put16(&image[BQ76952_CMD_TS2_TEMP], fake_bq.temp_dc[FAKE_BQ_TEMP_TS2] + 2731);
    put16(&image[BQ76952_CMD_TS3_TEMP], fake_bq.temp_dc[FAKE_BQ_TEMP_TS3] + 2731);
    image[REG_FET_STATUS] = fake_bq.fet_status;

    if (reg == BQ76952_CMD_SUBCMD)
    {
        if (fake_bq.no_subcmd_echo)
        {
            return 0xFFU;
        }
        if (fake_bq.busy_left > 0U)
        {
            return 0xFFU;
        }
        return (uint8_t)(fake_bq.subcmd & 0xFFU);
    }
    if (reg == (BQ76952_CMD_SUBCMD + 1U))
    {
        if (fake_bq.no_subcmd_echo || (fake_bq.busy_left > 0U))
        {
            return 0xFFU;
        }
        return (uint8_t)(fake_bq.subcmd >> 8);
    }
    if ((reg >= BQ76952_CMD_XFER_BUF) && (reg < BQ76952_CMD_XFER_CHECKSUM))
    {
        return fake_bq.buffer[reg - BQ76952_CMD_XFER_BUF];
    }
    if (reg == BQ76952_CMD_XFER_CHECKSUM)
    {
        return fake_bq.checksum;
    }
    if (reg == BQ76952_CMD_XFER_LEN)
    {
        return fake_bq.length_reg;
    }
    if ((reg < 128U) && (fake_bq.reg_override[reg] >= 0))
    {
        return (uint8_t)fake_bq.reg_override[reg];
    }
    return (reg < 128U) ? image[reg] : 0U;
}

static uint8_t block_checksum(const uint8_t *data, uint8_t length)
{
    uint8_t sum = (uint8_t)((fake_bq.subcmd & 0xFFU) + (fake_bq.subcmd >> 8));
    uint8_t i;

    for (i = 0U; i < length; i++)
    {
        sum = (uint8_t)(sum + data[i]);
    }
    return (uint8_t)~sum;
}

static void load_buffer(uint8_t length)
{
    fake_bq.buffer_length = length;
    fake_bq.length_reg = (uint8_t)(length + 4U);
    fake_bq.checksum = block_checksum(fake_bq.buffer, length);
}

static bool is_dm_address(uint16_t address)
{
    return (address >= FAKE_BQ_DM_BASE) && (address < (FAKE_BQ_DM_BASE + FAKE_BQ_DM_SIZE));
}

static void apply_comm_type(void)
{
    uint8_t type = fake_bq.dm[BQ76952_DM_COMM_TYPE - FAKE_BQ_DM_BASE];

    if (type == BQ76952_COMM_TYPE_I2C_FAST_CRC)
    {
        fake_bq.crc_active = true;
    }
    else if (type != 0U)
    {
        fake_bq.crc_active = false;
    }
}

static void execute_subcmd(uint16_t subcmd)
{
    uint32_t i;

    fake_bq.subcmd = subcmd;
    fake_bq.busy_left = fake_bq.subcmd_busy_reads;
    if (fake_bq.subcmd_count < FAKE_BQ_SUBCMD_LOG_SIZE)
    {
        fake_bq.subcmd_log[fake_bq.subcmd_count] = subcmd;
    }
    fake_bq.subcmd_count++;
    memset(fake_bq.buffer, 0, sizeof(fake_bq.buffer));
    fake_bq.buffer_length = 0U;
    fake_bq.length_reg = 0U;
    fake_bq.checksum = 0U;

    if (is_dm_address(subcmd))
    {
        for (i = 0U; i < sizeof(fake_bq.buffer); i++)
        {
            uint32_t offset = (uint32_t)(subcmd - FAKE_BQ_DM_BASE) + i;

            fake_bq.buffer[i] = (offset < FAKE_BQ_DM_SIZE) ? fake_bq.dm[offset] : 0U;
        }
        if (subcmd == fake_bq.corrupt_dm_address)
        {
            fake_bq.buffer[0] ^= 0x01U;
        }
        load_buffer(sizeof(fake_bq.buffer));
        return;
    }

    switch (subcmd)
    {
    case BQ76952_SUBCMD_DEVICE_NUMBER:
        put16(fake_bq.buffer, fake_bq.device_number);
        load_buffer(2U);
        break;
    case BQ76952_SUBCMD_DASTATUS5:
        put16(&fake_bq.buffer[DASTATUS5_CC3_OFFSET], to_user_amps(fake_bq.current_avg_ma));
        load_buffer(32U);
        break;
    case BQ76952_SUBCMD_DASTATUS6:
        put32(&fake_bq.buffer[0], (uint32_t)fake_bq.passq_userah);
        put32(&fake_bq.buffer[4], fake_bq.passq_fraction);
        put32(&fake_bq.buffer[8], fake_bq.passq_time_s);
        load_buffer(32U);
        break;
    case BQ76952_SUBCMD_RESET_PASSQ:
        fake_bq.passq_userah = 0;
        fake_bq.passq_fraction = 0x80000000U;
        fake_bq.passq_time_s = 0U;
        break;
    case BQ76952_SUBCMD_SET_CFGUPDATE:
        if (!fake_bq.ignore_cfg_enter)
        {
            fake_bq.cfgupdate = true;
        }
        break;
    case BQ76952_SUBCMD_EXIT_CFGUPDATE:
        if (!fake_bq.ignore_cfg_exit)
        {
            fake_bq.cfgupdate = false;
            fake_bq.por = false;
            if (fake_bq.crc_applies_on_cfg_exit)
            {
                apply_comm_type();
            }
        }
        break;
    case BQ76952_SUBCMD_SWAP_COMM_MODE:
        if (!fake_bq.ignore_swap)
        {
            apply_comm_type();
        }
        break;
    case SUBCMD_RESET_DEVICE:
        fake_bq_chip_reset();
        break;
    default:
        break;
    }
}

static void commit_write(uint8_t checksum, uint8_t length)
{
    uint8_t data_length = (uint8_t)(length - 4U);
    uint32_t offset;
    uint32_t i;

    if ((length < 4U) || (data_length > sizeof(fake_bq.buffer)) ||
        (checksum != block_checksum(fake_bq.buffer, data_length)))
    {
        fake_bq.bad_checksum_count++;
        return;
    }
    if (!is_dm_address(fake_bq.subcmd) || (data_length == 0U))
    {
        return;
    }
    offset = (uint32_t)(fake_bq.subcmd - FAKE_BQ_DM_BASE);
    for (i = 0U; (i < data_length) && ((offset + i) < FAKE_BQ_DM_SIZE); i++)
    {
        fake_bq.dm[offset + i] = fake_bq.buffer[i];
    }
    if (fake_bq.dm_write_count < FAKE_BQ_DM_LOG_SIZE)
    {
        fake_bq_dm_write_t *entry = &fake_bq.dm_log[fake_bq.dm_write_count];

        entry->address = fake_bq.subcmd;
        entry->length = data_length;
        memcpy(entry->data, fake_bq.buffer, data_length);
        entry->in_cfgupdate = fake_bq.cfgupdate;
    }
    fake_bq.dm_write_count++;
    fake_bq.dm_writes_outside_cfgupdate += fake_bq.cfgupdate ? 0U : 1U;
}

static void write_registers(uint8_t reg, const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((reg == BQ76952_CMD_SUBCMD) && (len >= 2U))
    {
        execute_subcmd((uint16_t)(data[0] | (data[1] << 8)));
        if (len > 2U)
        {
            uint16_t extra = (uint16_t)(len - 2U);

            fake_bq.busy_left = 0U;
            memset(fake_bq.buffer, 0, sizeof(fake_bq.buffer));
            memcpy(fake_bq.buffer, &data[2], (extra <= 32U) ? extra : 32U);
        }
        return;
    }
    if ((reg == BQ76952_CMD_XFER_CHECKSUM) && (len == 2U))
    {
        commit_write(data[0], data[1]);
        return;
    }
    if (reg == BQ76952_CMD_ALARM_STATUS)
    {
        uint16_t bits = data[0];

        if (len >= 2U)
        {
            bits |= (uint16_t)(data[1] << 8);
        }
        fake_bq.alarm_status &= (uint16_t)~bits;
        fake_bq.alarm_clear_count++;
        fake_bq.last_alarm_clear = bits;
        return;
    }
    for (i = 0U; i < len; i++)
    {
        uint16_t target = (uint16_t)(reg + i);

        if ((target >= BQ76952_CMD_XFER_BUF) && (target < BQ76952_CMD_XFER_CHECKSUM))
        {
            fake_bq.buffer[target - BQ76952_CMD_XFER_BUF] = data[i];
        }
    }
}

static bms_status_t begin(uint8_t address)
{
    fake_bq.transaction_count++;
    if (address != BQ76952_I2C_ADDR_7B)
    {
        fake_bq.nack_count++;
        return BMS_ERR_COMM;
    }
    if (fake_bq.stuck)
    {
        return fake_bq.fail_status;
    }
    if (fake_bq.fail_after > 0)
    {
        fake_bq.fail_after--;
        return BMS_OK;
    }
    if (fake_bq.fail_after == 0)
    {
        return fake_bq.fail_status;
    }
    if (fake_bq.fail_count > 0U)
    {
        fake_bq.fail_count--;
        return fake_bq.fail_status;
    }
    return BMS_OK;
}

static bms_status_t bus_read_reg(void *context, uint8_t address, uint8_t reg, uint8_t *rx, uint16_t len)
{
    bms_status_t status = begin(address);
    uint16_t i;

    (void)context;
    if (status != BMS_OK)
    {
        return status;
    }
    fake_bq.read_count++;
    if (!fake_bq.crc_active)
    {
        for (i = 0U; i < len; i++)
        {
            rx[i] = register_value((uint8_t)(reg + i));
        }
    }
    else
    {
        for (i = 0U; i < len; i++)
        {
            uint8_t value = register_value((uint8_t)(reg + (i / 2U)));
            uint8_t crc = 0U;

            if ((i % 2U) == 0U)
            {
                rx[i] = value;
                continue;
            }
            value = rx[i - 1U];
            if (i == 1U)
            {
                crc = crc8_byte(crc, (uint8_t)(address << 1));
                crc = crc8_byte(crc, reg);
                crc = crc8_byte(crc, (uint8_t)((address << 1) | 1U));
            }
            rx[i] = crc8_byte(crc, value);
        }
        if ((fake_bq.corrupt_read_crc_count > 0U) && (len >= 2U))
        {
            fake_bq.corrupt_read_crc_count--;
            rx[1] ^= 0xFFU;
        }
    }
    if ((reg == BQ76952_CMD_SUBCMD) && (fake_bq.busy_left > 0U))
    {
        fake_bq.busy_left--;
    }
    if ((reg == BQ76952_CMD_XFER_CHECKSUM) && (fake_bq.corrupt_checksum_count > 0U))
    {
        fake_bq.corrupt_checksum_count--;
        rx[0] ^= 0xFFU;
        if (fake_bq.crc_active && (len >= 2U))
        {
            uint8_t crc = 0U;

            crc = crc8_byte(crc, (uint8_t)(address << 1));
            crc = crc8_byte(crc, reg);
            crc = crc8_byte(crc, (uint8_t)((address << 1) | 1U));
            rx[1] = crc8_byte(crc, rx[0]);
        }
    }
    return BMS_OK;
}

static bms_status_t bus_write_reg(void *context, uint8_t address, uint8_t reg, const uint8_t *tx, uint16_t len)
{
    uint8_t data[64];
    uint16_t count = 0U;
    bms_status_t status = begin(address);
    uint16_t i;

    (void)context;
    if (status != BMS_OK)
    {
        return status;
    }
    fake_bq.write_count++;
    if (!fake_bq.crc_active)
    {
        count = (len <= sizeof(data)) ? len : (uint16_t)sizeof(data);
        memcpy(data, tx, count);
    }
    else
    {
        if ((len % 2U) != 0U)
        {
            fake_bq.bad_write_crc_count++;
            return BMS_ERR_COMM;
        }
        for (i = 0U; (i < len) && (count < sizeof(data)); i += 2U)
        {
            uint8_t crc = 0U;

            if (i == 0U)
            {
                crc = crc8_byte(crc, (uint8_t)(address << 1));
                crc = crc8_byte(crc, reg);
            }
            if (crc8_byte(crc, tx[i]) != tx[i + 1U])
            {
                fake_bq.bad_write_crc_count++;
                return BMS_ERR_COMM;
            }
            data[count++] = tx[i];
        }
    }
    write_registers(reg, data, count);
    return BMS_OK;
}

static bms_status_t bus_raw(uint8_t address)
{
    bms_status_t status = begin(address);

    return (status != BMS_OK) ? status : BMS_ERR_COMM;
}

static bms_status_t bus_write(void *context, uint8_t address, const uint8_t *tx, uint16_t len)
{
    (void)context;
    (void)tx;
    (void)len;
    return bus_raw(address);
}

static bms_status_t bus_read(void *context, uint8_t address, uint8_t *rx, uint16_t len)
{
    (void)context;
    (void)rx;
    (void)len;
    return bus_raw(address);
}

static void bus_reset(void *context)
{
    (void)context;
    fake_bq.i2c_reset_count++;
    if (fake_bq.stuck_clears_on_i2c_reset)
    {
        fake_bq.stuck = false;
    }
}

static void on_reset_pin(void)
{
    fake_bq_chip_reset();
    if (fake_bq.stuck_clears_on_bq_reset)
    {
        fake_bq.stuck = false;
    }
}

void fake_bq_chip_reset(void)
{
    fake_bq.chip_reset_count++;
    memset(fake_bq.dm, 0, sizeof(fake_bq.dm));
    fake_bq.dm[BQ76952_DM_DA_CONFIG - FAKE_BQ_DM_BASE] = DA_CONFIG_DEFAULT;
    fake_bq.crc_active = fake_bq.power_on_crc;
    fake_bq.cfgupdate = false;
    fake_bq.por = true;
    fake_bq.alarm_status = 0U;
    fake_bq.subcmd = 0U;
    fake_bq.busy_left = 0U;
}

void fake_bq_reset(void)
{
    uint32_t i;

    memset(&fake_bq, 0, sizeof(fake_bq));
    fake_bq_chip_reset();
    fake_bq.chip_reset_count = 0U;
    fake_bq.device_number = BQ76952_DEVICE_NUMBER_ID;
    fake_bq_set_all_cells(0);
    for (i = 0U; i < 8U; i++)
    {
        fake_bq.cell_mv[(i == 7U) ? 15U : i] = 3300;
    }
    fake_bq.stack_mv = 26400;
    fake_bq.pack_mv = 26400;
    fake_bq.ld_mv = 26400;
    fake_bq_set_all_temps(250);
    fake_bq.fail_status = BMS_ERR_TIMEOUT;
    fake_bq.fail_after = -1;
    fake_bq.stuck_clears_on_bq_reset = true;
    for (i = 0U; i < 128U; i++)
    {
        fake_bq.reg_override[i] = -1;
    }

    fake_i2c.bus.write = bus_write;
    fake_i2c.bus.read = bus_read;
    fake_i2c.bus.read_reg = bus_read_reg;
    fake_i2c.bus.write_reg = bus_write_reg;
    fake_i2c.bus.reset = bus_reset;
    fake_gpio.bq_reset_hook = on_reset_pin;
}

__attribute__((constructor(200))) static void fake_bq_register(void)
{
    bms_test_add_setup(NULL, fake_bq_reset);
}

void fake_bq_set_all_cells(int16_t mv)
{
    uint32_t i;

    for (i = 0U; i < FAKE_BQ_CELL_COUNT; i++)
    {
        fake_bq.cell_mv[i] = mv;
    }
}

void fake_bq_set_board_cells(const uint16_t mv[8])
{
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        fake_bq.cell_mv[(i == 7U) ? 15U : i] = (int16_t)mv[i];
    }
}

void fake_bq_set_all_temps(int16_t deci_degc)
{
    uint32_t i;

    for (i = 0U; i < FAKE_BQ_TEMP_COUNT; i++)
    {
        fake_bq.temp_dc[i] = deci_degc;
    }
}

uint8_t fake_bq_dm_u8(uint16_t address)
{
    if (!is_dm_address(address))
    {
        bms_test_fail(__FILE__, __LINE__, "veri belleği dışı adres 0x%04X", address);
    }
    return fake_bq.dm[address - FAKE_BQ_DM_BASE];
}

uint16_t fake_bq_dm_u16(uint16_t address)
{
    return (uint16_t)(fake_bq_dm_u8(address) | (fake_bq_dm_u8((uint16_t)(address + 1U)) << 8));
}

float fake_bq_dm_f32(uint16_t address)
{
    uint32_t raw = (uint32_t)fake_bq_dm_u16(address) | ((uint32_t)fake_bq_dm_u16((uint16_t)(address + 2U)) << 16);
    float value;

    memcpy(&value, &raw, sizeof(value));
    return value;
}

void fake_bq_dm_set(uint16_t address, const uint8_t *data, uint8_t length)
{
    uint8_t i;

    for (i = 0U; i < length; i++)
    {
        (void)fake_bq_dm_u8((uint16_t)(address + i));
        fake_bq.dm[address + i - FAKE_BQ_DM_BASE] = data[i];
    }
}

uint32_t fake_bq_subcmd_seen(uint16_t subcmd)
{
    uint32_t i;
    uint32_t count = 0U;

    for (i = 0U; (i < fake_bq.subcmd_count) && (i < FAKE_BQ_SUBCMD_LOG_SIZE); i++)
    {
        count += (fake_bq.subcmd_log[i] == subcmd) ? 1U : 0U;
    }
    return count;
}
