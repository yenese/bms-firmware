/** @file fixture.c
 *
 * @brief Geçerli, sağlıklı bir ölçüm kümesi ve CAN çerçevesi okuma/yazma yardımcıları.
 */

#include <string.h>

#include "fixture.h"

meas_adc_t    adc;
meas_bq_t     bq;
est_out_t     est;
prot_faults_t faults;

void fixture_init(void)
{
    uint32_t i;

    memset(&adc, 0, sizeof(adc));
    memset(&bq, 0, sizeof(bq));
    memset(&est, 0, sizeof(est));
    faults = 0U;

    adc.valid = true;
    bq.valid = true;
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = 3300U;
    }
    bq.stack_mv = 26400U;
    bq.temp_dc[MEAS_TEMP_INT] = 250;
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.ntc_dc[MEAS_NTC_TS2] = 250;
    bq.ntc_dc[MEAS_NTC_TS3] = 250;
    est.soc = 0.5f;
    est.soh = 1.0f;
    est.time_ms = T0;

    CHECK_EQ_INT(bsp_can_init(CAN_MSG_HOST_ID), BMS_OK);
}

void step(bms_time_ms_t now_ms)
{
    can_msg_step(&adc, &bq, &est, faults, now_ms);
}

void run(bms_time_ms_t from_ms, bms_time_ms_t to_ms, bms_time_ms_t period_ms)
{
    bms_time_ms_t now_ms;

    for (now_ms = from_ms; now_ms <= to_ms; now_ms += period_ms)
    {
        step(now_ms);
    }
}

const can_frame_t *last(uint16_t id)
{
    const can_frame_t *frame = fake_can_last_tx(id);

    CHECK(frame != NULL);
    return frame;
}

uint32_t count(uint16_t id)
{
    return fake_can_tx_count_id(id);
}

uint16_t le16(const can_frame_t *frame, uint32_t offset)
{
    return (uint16_t)(frame->data[offset] | ((uint16_t)frame->data[offset + 1U] << 8));
}

uint16_t fault_word(void)
{
    return le16(last(0x101U), 0U);
}

uint16_t warning_word(void)
{
    return le16(last(0x101U), 2U);
}

void push_frame(uint16_t id, uint8_t dlc, uint8_t cmd, uint8_t key)
{
    can_frame_t *slot;

    CHECK(fake_can.rx_count < FAKE_CAN_RX_CAPACITY);
    slot = &fake_can.rx[fake_can.rx_count++];
    memset(slot, 0, sizeof(*slot));
    slot->id = id;
    slot->dlc = dlc;
    slot->data[0] = cmd;
    slot->data[1] = key;
}

sm_command_t host(uint8_t cmd, bms_time_ms_t now_ms)
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, cmd, 0xA5U);
    (void)can_msg_read_command(now_ms, &command);
    return command;
}
