/** @file fake_bsp_i2c.c
 *
 * @brief bsp_i2c.h sahtesi: çağrıları bağlı I2C hattına (ör. sahte BQ76952) iletir.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_i2c_t fake_i2c;

void fake_i2c_reset_state(void)
{
    memset(&fake_i2c, 0, sizeof(fake_i2c));
    fake_i2c.status = BMS_ERR_COMM;
}

__attribute__((constructor)) static void fake_i2c_reset_state_register(void)
{
    bms_test_add_reset(fake_i2c_reset_state);
}

static bool params_ok(const bsp_i2c_dev_t *self, const void *buf, uint16_t len)
{
    if ((self == NULL) || (self->hi2c == NULL) || (buf == NULL) || (len == 0U))
    {
        return false;
    }
    fake_i2c.last_timeout_ms = self->timeout_ms;
    return true;
}

bms_status_t bsp_i2c_write(const bsp_i2c_dev_t *self, const uint8_t *tx_buf, uint16_t len)
{
    if (!params_ok(self, tx_buf, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_i2c.write_count++;
    if (fake_i2c.bus.write == NULL)
    {
        return fake_i2c.status;
    }
    return fake_i2c.bus.write(fake_i2c.bus.context, self->dev_addr_7b, tx_buf, len);
}

bms_status_t bsp_i2c_read(const bsp_i2c_dev_t *self, uint8_t *rx_buf, uint16_t len)
{
    if (!params_ok(self, rx_buf, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_i2c.read_count++;
    if (fake_i2c.bus.read == NULL)
    {
        return fake_i2c.status;
    }
    return fake_i2c.bus.read(fake_i2c.bus.context, self->dev_addr_7b, rx_buf, len);
}

bms_status_t bsp_i2c_read_reg(const bsp_i2c_dev_t *self, uint8_t reg, uint8_t *rx_buf, uint16_t len)
{
    if (!params_ok(self, rx_buf, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_i2c.read_count++;
    if (fake_i2c.bus.read_reg == NULL)
    {
        return fake_i2c.status;
    }
    return fake_i2c.bus.read_reg(fake_i2c.bus.context, self->dev_addr_7b, reg, rx_buf, len);
}

bms_status_t bsp_i2c_write_reg(const bsp_i2c_dev_t *self, uint8_t reg, const uint8_t *tx_buf, uint16_t len)
{
    if (!params_ok(self, tx_buf, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_i2c.write_count++;
    if (fake_i2c.bus.write_reg == NULL)
    {
        return fake_i2c.status;
    }
    return fake_i2c.bus.write_reg(fake_i2c.bus.context, self->dev_addr_7b, reg, tx_buf, len);
}

void bsp_i2c_reset(const bsp_i2c_dev_t *self)
{
    if ((self == NULL) || (self->hi2c == NULL))
    {
        return;
    }
    fake_i2c.reset_count++;
    if (fake_i2c.bus.reset != NULL)
    {
        fake_i2c.bus.reset(fake_i2c.bus.context);
    }
}
