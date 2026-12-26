/** @file storage.c
 *
 * @brief 512 baytlık kayıtları bank 2'nin ilk 16 sayfasına sırayla yazar.
 *
 * Geçerli (uzunluk ve CRC-32) kayıtlar arasında sıra numarası en büyük olan son kayıttır. Sıradaki yuva sayfa
 * başıysa o sayfa silinir, değilse boş olmayan ya da okunamayan yuva atlanır; son kaydın sayfası silinmez.
 * Kayıtlar büyük olduğu için yığında değil statik alanda tutulur.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "storage.h"
#include "board.h"
#include "bsp_flash.h"

#define STORAGE_PAGE_COUNT     16U
#define STORAGE_RECORD_SIZE    512U
#define STORAGE_SLOTS_PER_PAGE (BSP_FLASH_PAGE_SIZE / STORAGE_RECORD_SIZE)
#define STORAGE_SLOT_COUNT     (STORAGE_PAGE_COUNT * STORAGE_SLOTS_PER_PAGE)
#define MA_MS_PER_MAH          3600000U

typedef struct
{
    uint32_t seq;
    uint16_t len;
    uint16_t reserved;
    uint8_t  data[STORAGE_DATA_MAX];
    uint32_t crc;
} storage_record_t;

_Static_assert(sizeof(storage_record_t) == STORAGE_RECORD_SIZE, "kayit boyutu yuva boyutuyla ayni olmali");
_Static_assert(sizeof(storage_image_t) <= STORAGE_DATA_MAX, "kalici kayit yuvaya sigmali");

static storage_record_t record;
static storage_record_t readback;

static bool     initialized = false;
static bool     has_record  = false;
static uint32_t last_slot   = 0U;
static uint32_t last_seq    = 0U;

static volatile storage_reset_t reset_request = STORAGE_RESET_NONE;

static uint32_t record_crc(const storage_record_t *rec)
{
    const uint8_t *bytes = (const uint8_t *)rec;
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < offsetof(storage_record_t, crc); i++)
    {
        crc ^= bytes[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 1U) != 0U)
            {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            }
            else
            {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFUL;
}

static bms_status_t read_record(uint32_t slot, storage_record_t *rec)
{
    bms_status_t status;

    status = bsp_flash_read(slot * STORAGE_RECORD_SIZE, (uint8_t *)rec, sizeof(*rec));
    if (status == BMS_OK)
    {
        if ((rec->len == 0U) || (rec->len > STORAGE_DATA_MAX) || (rec->crc != record_crc(rec)))
        {
            status = BMS_ERR_CRC;
        }
    }

    return status;
}

bms_status_t storage_init(void)
{
    bms_status_t status;
    uint32_t slot;

    initialized = false;
    has_record = false;
    last_slot = 0U;
    last_seq = 0U;

    for (slot = 0U; slot < STORAGE_SLOT_COUNT; slot++)
    {
        status = read_record(slot, &record);
        if ((status == BMS_ERR_STATE) || (status == BMS_ERR_PARAM))
        {
            return status;
        }
        if ((status == BMS_OK) && (!has_record || (record.seq > last_seq)))
        {
            has_record = true;
            last_slot = slot;
            last_seq = record.seq;
        }
    }

    initialized = true;
    return BMS_OK;
}

bms_status_t storage_write(const void *data, uint16_t len)
{
    bms_status_t status;
    uint32_t slot;
    uint32_t i;

    if ((data == NULL) || (len == 0U) || (len > STORAGE_DATA_MAX))
    {
        return BMS_ERR_PARAM;
    }
    if (!initialized)
    {
        return BMS_ERR_STATE;
    }

    slot = has_record ? ((last_slot + 1U) % STORAGE_SLOT_COUNT) : 0U;
    (void)memset(&record, 0xFF, sizeof(record));

    for (i = 0U; i < STORAGE_SLOTS_PER_PAGE; i++)
    {
        if ((slot % STORAGE_SLOTS_PER_PAGE) == 0U)
        {
            status = bsp_flash_erase(slot / STORAGE_SLOTS_PER_PAGE);
            if (status != BMS_OK)
            {
                return status;
            }
            break;
        }

        status = bsp_flash_read(slot * STORAGE_RECORD_SIZE, (uint8_t *)&readback, sizeof(readback));
        if ((status == BMS_OK) && (memcmp(&readback, &record, sizeof(record)) == 0))
        {
            break;
        }

        slot = (slot + 1U) % STORAGE_SLOT_COUNT;
    }

    (void)memset(&record, 0, sizeof(record));
    last_seq++;
    record.seq = last_seq;
    record.len = len;
    (void)memcpy(record.data, data, len);
    record.crc = record_crc(&record);

    status = bsp_flash_write(slot * STORAGE_RECORD_SIZE, (const uint8_t *)&record, sizeof(record));
    if (status != BMS_OK)
    {
        return status;
    }

    status = bsp_flash_read(slot * STORAGE_RECORD_SIZE, (uint8_t *)&readback, sizeof(readback));
    if ((status != BMS_OK) || (memcmp(&readback, &record, sizeof(record)) != 0))
    {
        return BMS_ERR_CRC;
    }

    has_record = true;
    last_slot = slot;
    return BMS_OK;
}

bms_status_t storage_read(void *data, uint16_t len)
{
    bms_status_t status;

    if ((data == NULL) || (len == 0U) || (len > STORAGE_DATA_MAX))
    {
        return BMS_ERR_PARAM;
    }
    if (!initialized || !has_record)
    {
        return BMS_ERR_STATE;
    }

    status = read_record(last_slot, &record);
    if (status != BMS_OK)
    {
        return status;
    }
    if (record.len != len)
    {
        return BMS_ERR_PARAM;
    }

    (void)memcpy(data, record.data, len);
    return BMS_OK;
}

bms_status_t storage_image_load(storage_image_t *image)
{
    bms_status_t status;

    if (image == NULL)
    {
        return BMS_ERR_PARAM;
    }

    status = storage_read(image, (uint16_t)sizeof(*image));
    if ((status == BMS_OK) &&
        ((image->version != STORAGE_IMAGE_VERSION) || (image->est_len > STORAGE_EST_SIZE)))
    {
        status = BMS_ERR_CRC;
    }
    if (status == BMS_OK)
    {
        return BMS_OK;
    }

    (void)memset(image, 0, sizeof(*image));
    image->version = STORAGE_IMAGE_VERSION;

    if (status == BMS_ERR_PARAM)
    {
        status = storage_read(image->est, STORAGE_EST_SIZE);
        if (status == BMS_OK)
        {
            image->est_len = STORAGE_EST_SIZE;
        }
    }

    return status;
}

void storage_log_add_fault(storage_log_t *log, uint32_t mask, bms_time_ms_t uptime_ms)
{
    storage_fault_t *fault;

    if (log == NULL)
    {
        return;
    }

    fault = &log->faults[log->fault_total % LIM_LOG_FAULT_COUNT];
    fault->mask = mask;
    fault->boot_count = log->boot_count;
    fault->uptime_ms = uptime_ms;
    log->fault_total++;
}

void storage_log_count_discharge(uint32_t *total_mah, uint32_t *rest_ma_ms, bms_ma_t current_ma,
                                 bms_time_ms_t dt_ms)
{
    uint64_t sum;

    if ((total_mah == NULL) || (rest_ma_ms == NULL) || (current_ma >= 0))
    {
        return;
    }

    sum = (uint64_t)(-(int64_t)current_ma) * dt_ms + *rest_ma_ms;
    *total_mah += (uint32_t)(sum / MA_MS_PER_MAH);
    *rest_ma_ms = (uint32_t)(sum % MA_MS_PER_MAH);
}

void storage_request_reset(storage_reset_t reset)
{
    reset_request = reset;
}

storage_reset_t storage_take_reset_request(void)
{
    storage_reset_t reset = reset_request;

    if (reset != STORAGE_RESET_NONE)
    {
        reset_request = STORAGE_RESET_NONE;
    }
    return reset;
}
