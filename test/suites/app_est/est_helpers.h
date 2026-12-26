/** @file est_helpers.h
 *
 * @brief Kestirim testlerinin ortak yardımcıları: BQ örneği, adım sürücüsü, kayıt sözcükleri ve bağımsız CRC-32.
 */

#ifndef EST_HELPERS_H
#define EST_HELPERS_H

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "bms_test.h"
#include "bms_karta_giden.h"
#include "estimation.h"

#define REC_BYTES       352U
#define REC_SOC         1U
#define REC_CAPACITY    9U
#define REC_PQ          17U
#define REC_P11         25U
#define REC_OFFSET      33U
#define REC_SOH_SHOWN   36U
#define REC_LEARNED     37U
#define REC_REF_SOC     62U
#define REC_REF_AGE     78U
#define REC_CRC         87U

static meas_bq_t bq;
static est_out_t out;
static bms_time_ms_t now_ms;

static inline void make_bq(int32_t current_ma, uint16_t cell_mv)
{
    uint32_t i;

    memset(&bq, 0, sizeof(bq));
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = cell_mv;
    }
    bq.current_ma = current_ma;
    bq.temp_dc[MEAS_TEMP_INT] = 310;
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.valid = true;
}

static inline void step(bool fets_off)
{
    now_ms += EST_PERIOD_MS;
    bq.time_ms = now_ms;
    estimation_step(&bq, fets_off, now_ms, &out);
}

static inline void steps(uint32_t count, bool fets_off)
{
    uint32_t i;

    for (i = 0U; i < count; i++)
    {
        step(fets_off);
    }
}

static inline uint32_t crc32_bytes(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < len; i++)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            crc = (crc >> 1) ^ (0xEDB88320UL & (0U - (crc & 1U)));
        }
    }
    return ~crc;
}

static inline uint32_t get_word(const uint8_t *rec, uint32_t index)
{
    uint32_t value;

    memcpy(&value, &rec[index * 4U], sizeof(value));
    return value;
}

static inline void set_word(uint8_t *rec, uint32_t index, uint32_t value)
{
    memcpy(&rec[index * 4U], &value, sizeof(value));
}

static inline float get_float(const uint8_t *rec, uint32_t index)
{
    float value;

    memcpy(&value, &rec[index * 4U], sizeof(value));
    return value;
}

static inline void set_float(uint8_t *rec, uint32_t index, float value)
{
    memcpy(&rec[index * 4U], &value, sizeof(value));
}

static inline void seal(uint8_t *rec)
{
    set_word(rec, REC_CRC, crc32_bytes(rec, REC_CRC * 4U));
}

static inline void make_record(uint8_t *rec)
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    step(false);
    estimation_prepare_shutdown();
    step(false);
    CHECK_TRUE(estimation_save_due(&out));
    CHECK_EQ_INT(estimation_save(rec, REC_BYTES), BMS_OK);
}

static inline void boot_from(const uint8_t *rec)
{
    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_OK);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
}

#endif /* EST_HELPERS_H */
