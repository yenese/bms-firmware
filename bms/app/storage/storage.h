/** @file storage.h
 *
 * @brief İç flash üzerinde "en son kayıt" deposu ve tek kalıcı kaydın biçimi.
 *
 * storage_read/write içeriği bilmez. storage_image_t kalıcı kaydın tamamıdır: açılış sayacı, toplam deşarj (mAh),
 * son LIM_LOG_FAULT_COUNT arıza halkası ve opak kestirim bloğu (est_len 0 ise blok yok). storage_image_load son
 * kaydı okur; yalnız kestirim bloğundan oluşan eski biçim (STORAGE_EST_SIZE bayt) de kabul edilir, sayaçlar 0
 * başlar. Kayıt yoksa ya da tanınmıyorsa image sıfırlanır. storage_log_add_fault halkaya o açılışın numarasıyla
 * yazar; en yeni kayıt fault_total - 1 (mod halka boyu) konumundadır. storage_log_count_discharge yalnız deşarj
 * akımını (eksi) toplam_mah'a ekler; mAh'ın kesri rest_ma_ms'de birikir.
 */

#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>

#include "bms_limits.h"
#include "bms_status.h"
#include "bms_types.h"

#define STORAGE_DATA_MAX      500U
#define STORAGE_EST_SIZE      352U
#define STORAGE_IMAGE_VERSION 1U

typedef struct
{
    uint32_t mask;
    uint32_t boot_count;
    uint32_t uptime_ms;
} storage_fault_t;

typedef struct
{
    uint32_t        boot_count;
    uint32_t        discharged_mah;
    uint32_t        fault_total;
    storage_fault_t faults[LIM_LOG_FAULT_COUNT];
} storage_log_t;

typedef struct
{
    uint32_t      version;
    uint32_t      est_len;
    storage_log_t log;
    uint8_t       est[STORAGE_EST_SIZE];
} storage_image_t;

bms_status_t storage_init(void);
bms_status_t storage_write(const void *data, uint16_t len);
bms_status_t storage_read(void *data, uint16_t len);

bms_status_t storage_image_load(storage_image_t *image);
void storage_log_add_fault(storage_log_t *log, uint32_t mask, bms_time_ms_t uptime_ms);
void storage_log_count_discharge(uint32_t *total_mah, uint32_t *rest_ma_ms, bms_ma_t current_ma,
                                 bms_time_ms_t dt_ms);

#endif /* STORAGE_H */
