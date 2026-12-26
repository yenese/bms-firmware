/** @file fake_bsp_can.c
 *
 * @brief bsp_can.h sahtesi. Gerçeği gibi init edilmeden gönderme, okuma ve durum BMS_ERR_STATE / 0 döner.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

#define CAN_STD_ID_MAX 0x7FFU

fake_can_t fake_can;

void fake_can_reset(void)
{
    memset(&fake_can, 0, sizeof(fake_can));
    fake_can.recover_clears_bus_off = true;
}

__attribute__((constructor)) static void fake_can_reset_register(void)
{
    bms_test_add_reset(fake_can_reset);
}

bool fake_can_push_rx(uint16_t id, uint8_t dlc, const uint8_t *data, bms_time_ms_t time_ms)
{
    can_frame_t *slot;
    uint8_t length = (dlc <= CAN_DATA_MAX) ? dlc : CAN_DATA_MAX;

    if (!fake_can.initialized || (id != fake_can.rx_id))
    {
        return false;
    }
    if (fake_can.rx_count >= FAKE_CAN_RX_CAPACITY)
    {
        fake_can.status.rx_dropped++;
        return false;
    }
    slot = &fake_can.rx[fake_can.rx_count++];
    memset(slot, 0, sizeof(*slot));
    slot->id = id;
    slot->dlc = length;
    if (data != NULL)
    {
        memcpy(slot->data, data, length);
    }
    slot->time_ms = time_ms;
    if (fake_can.rx_cb != NULL)
    {
        fake_can.rx_cb();
    }
    return true;
}

void fake_can_clear_tx(void)
{
    fake_can.tx_count = 0U;
}

uint32_t fake_can_tx_count_id(uint16_t id)
{
    uint32_t i;
    uint32_t count = 0U;

    for (i = 0U; i < fake_can.tx_count; i++)
    {
        count += (fake_can.tx[i].id == id) ? 1U : 0U;
    }
    return count;
}

const can_frame_t *fake_can_tx_nth(uint16_t id, uint32_t n)
{
    uint32_t i;

    for (i = 0U; i < fake_can.tx_count; i++)
    {
        if (fake_can.tx[i].id == id)
        {
            if (n == 0U)
            {
                return &fake_can.tx[i];
            }
            n--;
        }
    }
    return NULL;
}

const can_frame_t *fake_can_last_tx(uint16_t id)
{
    uint32_t i = fake_can.tx_count;

    while (i > 0U)
    {
        i--;
        if (fake_can.tx[i].id == id)
        {
            return &fake_can.tx[i];
        }
    }
    return NULL;
}

bms_status_t bsp_can_init(uint16_t rx_id)
{
    if (rx_id > CAN_STD_ID_MAX)
    {
        return BMS_ERR_PARAM;
    }
    if (fake_can.initialized)
    {
        return BMS_ERR_STATE;
    }
    if (fake_can.init_status == BMS_OK)
    {
        fake_can.initialized = true;
        fake_can.rx_id = rx_id;
    }
    return fake_can.init_status;
}

bms_status_t bsp_can_send(const can_frame_t *frame)
{
    fake_can.send_count++;
    if ((frame == NULL) || (frame->id > CAN_STD_ID_MAX) || (frame->dlc > CAN_DATA_MAX))
    {
        return BMS_ERR_PARAM;
    }
    if (!fake_can.initialized)
    {
        return BMS_ERR_STATE;
    }
    if (fake_can.status.bus_off)
    {
        return BMS_ERR_COMM;
    }
    if (fake_can.tx_full)
    {
        return BMS_ERR_BUSY;
    }
    if (fake_can.send_status != BMS_OK)
    {
        return fake_can.send_status;
    }
    if (fake_can.tx_count < FAKE_CAN_TX_LOG_SIZE)
    {
        fake_can.tx[fake_can.tx_count++] = *frame;
    }
    return BMS_OK;
}

uint16_t bsp_can_read(can_frame_t *frames, uint16_t max)
{
    uint16_t count = 0U;

    if ((frames == NULL) || !fake_can.initialized)
    {
        return 0U;
    }
    while ((count < max) && (fake_can.rx_count > 0U))
    {
        frames[count++] = fake_can.rx[0];
        fake_can.rx_count--;
        memmove(&fake_can.rx[0], &fake_can.rx[1], fake_can.rx_count * sizeof(fake_can.rx[0]));
    }
    return count;
}

bms_status_t bsp_can_get_status(can_status_t *status)
{
    if (status == NULL)
    {
        return BMS_ERR_PARAM;
    }
    if (!fake_can.initialized)
    {
        return BMS_ERR_STATE;
    }
    if (fake_can.status_status != BMS_OK)
    {
        return fake_can.status_status;
    }
    *status = fake_can.status;
    return BMS_OK;
}

bms_status_t bsp_can_recover(void)
{
    if (!fake_can.initialized)
    {
        return BMS_ERR_STATE;
    }
    fake_can.recover_count++;
    if ((fake_can.recover_status == BMS_OK) && fake_can.recover_clears_bus_off)
    {
        fake_can.status.bus_off = false;
    }
    return fake_can.recover_status;
}

void bsp_can_set_rx_callback(void (*cb)(void))
{
    fake_can.rx_cb = cb;
}
