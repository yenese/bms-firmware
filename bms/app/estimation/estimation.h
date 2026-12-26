/** @file estimation.h
 *
 * @brief Kestirim modülü: BQ76952 ölçümünden hücre bazlı SoC (EKF) ve SoH (kapasite) kestirimi.
 *
 * Algoritma core/ altındadır ve Simulink modelinden (bms_karta_giden.slx) otomatik üretilir, elle değiştirilmez. Bu
 * modül yalnızca bağlantıdır: meas_bq_t'yi üretilen kodun birimlerine çevirir (mV -> V, mA şarj + -> A deşarj +,
 * 0,1 °C -> °C), geçersiz ya da bayat ölçümü "ölçüm yok" (NaN) olarak verir ve sonucu est_out_t'ye kopyalar. BQ'nun
 * göremediği kart tüketimi (50 mA) ve ofset kalibrasyonunun zamanlaması üretilen kodun içindedir; kart tüketimi
 * ölçülünce modelde değiştirilip kod yeniden üretilir. FreeRTOS ve HAL çağırmaz; kuyruk ve zamanlama system/'in işidir.
 *
 * estimation_step() tam EST_PERIOD_MS'de bir çağrılır (vTaskDelayUntil): Coulomb sayımı bu süreye
 * güvenir. Kestirim anahtar kararı vermez; est_out_t yalnızca okunur (Comms, StateMachine, Storage).
 * Başlık üretilen kodun tiplerini içermez; kalıcı kayıt dışarıya bayt dizisi olarak verilir.
 */

#ifndef ESTIMATION_H
#define ESTIMATION_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_status.h"
#include "bms_types.h"
#include "measurement.h"

#define EST_PERIOD_MS        100U   /* adım süresi; üretilen kod bu adımla çalışır, değiştirilemez */
#define EST_SAVE_BYTES       352U   /* kalıcı kayıt boyutu; 8'in katı (bsp_flash_write) */

/* est_out_t.flags: üretilen kodun bayrak çıkışıyla aynı değerler */
#define EST_F_RESTED         0x01U  /* hücreler dinlenmiş, SoC OCV'den okunabiliyor */
#define EST_F_VOLTAGE_USED   0x02U  /* bu adımda gerilim düzeltmesi yapıldı */
#define EST_F_MEAS_INVALID   0x04U  /* ölçüm geçersizdi: yalnızca sayım */
#define EST_F_CAPACITY_MEAS  0x08U  /* bu adımda yeni kapasite (SoH) ölçümü işlendi */
#define EST_F_OFFSET_CAL     0x10U  /* akım ofseti kalibre ediliyor (akım yolu açık) */

typedef struct
{
    bms_soc_t     soc;                          /* paket SoC = hücre ortalaması, 0-1 */
    bms_soc_t     soc_min;                      /* en boş hücre */
    bms_soc_t     soc_max;                      /* en dolu hücre */
    float         soc_sigma;                    /* SoC belirsizliği, 1 sigma, 0-1 */
    bms_soc_t     cell_soc[MEAS_CELL_COUNT];
    bms_soh_t     soh;                          /* gösterilen SoH (yumuşatılmış, yalnızca azalır) */
    bms_soh_t     soh_min;                      /* en zayıf hücrenin SoH'si */
    bms_soh_t     cell_soh[MEAS_CELL_COUNT];    /* hücre kapasitesi / anma kapasitesi */
    uint8_t       weakest_cell;                 /* 0..MEAS_CELL_COUNT-1 */
    float         remaining_ah;                 /* ilk hücre boşalana kadar çekilebilecek yük, Ah */
    float         remaining_cycles;             /* ömür sonuna (SoH 0,8) kalan eşdeğer tam çevrim */
    bms_ma_t      offset_ma;                    /* öğrenilen akım ofseti, mA (şarj +) */
    float         r0_ratio;                     /* ölçülen R0 / tablo R0 */
    uint8_t       flags;                        /* EST_F_* */
    bool          valid;                        /* bu adımda geçerli ölçüm kullanıldı */
    uint16_t      fail_count;                   /* art arda geçersiz adım, UINT16_MAX'ta doyar */
    bms_time_ms_t time_ms;                      /* adımın zamanı (çağıranın verdiği now_ms) */
} est_out_t;

/* Kayıt NULL ise kayıtsız başlar, BMS_OK. Kayıt verildiyse: len != EST_SAVE_BYTES BMS_ERR_PARAM,
 * geçersiz kayıt (sürüm, CRC, aralık) BMS_ERR_CRC; iki durumda da modül kayıtsız başlatılmıştır. */
bms_status_t estimation_init(const uint8_t *saved, uint32_t len);

/* bq NULL olabilir (henüz örnek yok). fets_off: DSG, CHG ve PRECHG pinlerinin üçü de kapalı.
 * out NULL ise hiçbir şey yapmaz; init yoksa out sıfır, valid false. */
void estimation_step(const meas_bq_t *bq, bool fets_off, bms_time_ms_t now_ms, est_out_t *out);

/* Yalnızca gerçek kapanıştan hemen önce. Bir sonraki estimation_step biriken kapasite ölçümünü işler ve kayıt ister:
 * ardından estimation_save_due true döner, kayıt estimation_save ile alınır. */
void estimation_prepare_shutdown(void);

/* request: herhangi bir görevden, yalnız istek bırakır. apply: Estimation görevinde her adımdan önce; istek varsa ve
 * fets_off ise kestirimi kayıtsız açılıştaki gibi baştan başlatıp true döner, FET açıksa isteği düşürür. Baştan
 * başlayınca bir sonraki estimation_step yeni kaydı hazırlar ve estimation_save_due true döner. */
/* Akım ofseti öğrenildiyse true (kayıttan gelmiş ya da bu çalışmada öğrenilmiş). estimation_init'ten sonra geçerlidir;
 * açılışta 20 s kalibrasyon gerekip gerekmediğine bununla karar verilir. */
bool estimation_offset_learned(void);

/* Saklanan bir kayıtta yalnız "ofset öğrenildi" bilgisini siler ve CRC'yi yeniler; modülün çalışan durumuna dokunmaz.
 * record NULL ya da len != EST_SAVE_BYTES BMS_ERR_PARAM, geçersiz kayıt BMS_ERR_CRC (tampon değişmez). */
bms_status_t estimation_clear_offset_learned(uint8_t *record, uint32_t len);

void estimation_request_reset(void);
bool estimation_apply_reset(bool fets_off);

/* Üretilen kod kayıt istediyse bir kez true döner: SoC 1 puan değişti, yeni kapasite ölçüldü, 10 dk geçti ya da
 * kapanış istendi. Çağrılmazsa istek saklanır. */
bool estimation_save_due(const est_out_t *out);

/* Üretilen kodun son hazırladığı kaydı buf'a kopyalar (CRC-32'li). buf NULL ya da len < EST_SAVE_BYTES BMS_ERR_PARAM,
 * init yok ya da henüz kayıt istenmedi BMS_ERR_STATE. buf'ın hizası önemli değildir. */
bms_status_t estimation_save(uint8_t *buf, uint32_t len);

#endif /* ESTIMATION_H */
