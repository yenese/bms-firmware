/** @file bq_spy.c
 *
 * @brief I2C kayıt ve arıza enjeksiyon katmanı; bağımsız CRC-8 (polinom 0x07, başlangıç 0).
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "bq_spy.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"

spy_t spy;

static fake_i2c_bus_t inner;

static spy_event_t *record(char op, uint8_t reg, const uint8_t *data, uint16_t len)
{
    spy_event_t *event;

    if (spy.count >= SPY_LOG_SIZE)
    {
        bms_test_fail(__FILE__, __LINE__, "spy kaydı doldu");
    }
    event = &spy.log[spy.count++];
    memset(event, 0, sizeof(*event));
    event->op = op;
    event->reg = reg;
    event->len = len;
    event->chip_crc = fake_bq.crc_active;
    event->chip_cfgupdate = fake_bq.cfgupdate;
    if (data != NULL)
    {
        memcpy(event->data, data, (len <= SPY_DATA_SIZE) ? len : SPY_DATA_SIZE);
    }
    return event;
}

static bms_status_t spy_read(void *context, uint8_t address, uint8_t reg, uint8_t *rx, uint16_t len)
{
    spy_event_t *event = record('R', reg, NULL, len);
    bms_status_t status = BMS_OK;

    if (spy.inject != NULL)
    {
        status = spy.inject(event);
    }
    if (status != BMS_OK)
    {
        return status;
    }
    status = inner.read_reg(context, address, reg, rx, len);
    if (status == BMS_OK)
    {
        if (spy.after_read != NULL)
        {
            spy.after_read(reg, rx, len);
        }
        memcpy(event->data, rx, (len <= SPY_DATA_SIZE) ? len : SPY_DATA_SIZE);
    }
    return status;
}

static bms_status_t spy_write(void *context, uint8_t address, uint8_t reg, const uint8_t *tx, uint16_t len)
{
    spy_event_t *event = record('W', reg, tx, len);
    uint8_t copy[SPY_DATA_SIZE];
    bms_status_t status = BMS_OK;

    if (spy.inject != NULL)
    {
        status = spy.inject(event);
    }
    if (status != BMS_OK)
    {
        return status;
    }
    if ((spy.mutate_write != NULL) && (len <= sizeof(copy)))
    {
        memcpy(copy, tx, len);
        spy.mutate_write(reg, copy, len);
        return inner.write_reg(context, address, reg, copy, len);
    }
    return inner.write_reg(context, address, reg, tx, len);
}

void spy_install(void)
{
    if (fake_i2c.bus.read_reg != spy_read)
    {
        inner = fake_i2c.bus;
        fake_i2c.bus.read_reg = spy_read;
        fake_i2c.bus.write_reg = spy_write;
    }
}

void spy_clear(void)
{
    spy.count = 0U;
}

int32_t spy_find_subcmd(uint16_t subcmd, uint32_t from)
{
    uint32_t i;

    for (i = from; i < spy.count; i++)
    {
        const spy_event_t *event = &spy.log[i];
        uint16_t plain_len = event->chip_crc ? 4U : 2U;
        uint8_t high = event->data[event->chip_crc ? 2 : 1];

        if ((event->op == 'W') && (event->reg == 0x3EU) && (event->len >= plain_len) &&
            (event->data[0] == (uint8_t)(subcmd & 0xFFU)) && (high == (uint8_t)(subcmd >> 8)))
        {
            return (int32_t)i;
        }
    }
    return -1;
}

uint32_t spy_count_reads(uint8_t reg, uint32_t from)
{
    uint32_t i;
    uint32_t count = 0U;

    for (i = from; i < spy.count; i++)
    {
        count += ((spy.log[i].op == 'R') && (spy.log[i].reg == reg)) ? 1U : 0U;
    }
    return count;
}

uint8_t ref_crc8(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0U;
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < len; i++)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            crc = ((crc & 0x80U) != 0U) ? (((crc << 1) ^ 0x07U) & 0xFFU) : ((crc << 1) & 0xFFU);
        }
    }
    return (uint8_t)crc;
}

void dev_plain(bq76952_dev_t *dev)
{
    dev->i2c.hi2c = BSP_I2C_AFE_HANDLE;
    dev->i2c.dev_addr_7b = 0x08U;
    dev->i2c.timeout_ms = 10U;
    dev->crc_on = false;
    spy_install();
}

void dev_ready(bq76952_dev_t *dev)
{
    spy_install();
    CHECK_EQ_INT(bq76952_init(dev), BMS_OK);
    spy_clear();
}
