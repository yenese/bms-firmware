/** @file stor_helpers.h
 *
 * @brief Storage testlerinin ortak yardımcıları: flash'taki yuvaya elle kayıt yazma ve bağımsız CRC-32.
 */

#ifndef STOR_HELPERS_H
#define STOR_HELPERS_H

#include <stdint.h>
#include <string.h>

#include "bms_test.h"
#include "fake_bsp.h"
#include "storage.h"

#define SLOT_SIZE      512U
#define SLOT_COUNT     64U
#define CRC_OFFSET     508U
#define DATA_OFFSET    8U

static inline uint32_t test_crc32(const uint8_t *data, uint32_t len)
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

static inline void boot(void)
{
    CHECK_EQ_INT(bsp_flash_init(), BMS_OK);
    CHECK_EQ_INT(storage_init(), BMS_OK);
}

static inline uint8_t *slot_ptr(uint32_t slot)
{
    return &fake_flash.memory[slot * SLOT_SIZE];
}

static inline uint32_t slot_u32(uint32_t slot, uint32_t offset)
{
    uint32_t value;

    memcpy(&value, slot_ptr(slot) + offset, sizeof(value));
    return value;
}

static inline void put_record(uint32_t slot, uint32_t seq, uint16_t len, uint8_t fill)
{
    uint8_t raw[SLOT_SIZE];
    uint32_t crc;

    memset(raw, 0, sizeof(raw));
    memcpy(&raw[0], &seq, sizeof(seq));
    memcpy(&raw[4], &len, sizeof(len));
    memset(&raw[DATA_OFFSET], fill, (len <= STORAGE_DATA_MAX) ? len : STORAGE_DATA_MAX);
    crc = test_crc32(raw, CRC_OFFSET);
    memcpy(&raw[CRC_OFFSET], &crc, sizeof(crc));
    memcpy(slot_ptr(slot), raw, sizeof(raw));
}

static inline void write_byte_record(uint8_t value)
{
    CHECK_EQ_INT(storage_write(&value, 1U), BMS_OK);
}

static inline uint8_t read_byte_record(void)
{
    uint8_t value = 0U;

    CHECK_EQ_INT(storage_read(&value, 1U), BMS_OK);
    return value;
}

#endif /* STOR_HELPERS_H */
