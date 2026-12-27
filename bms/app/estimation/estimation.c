/** @file estimation.c
 *
 * @brief meas_bq_t -> üretilen kestirim kodunun girişi, kodun çıkışı -> est_out_t.
 *
 * Algoritma core/ altındadır; Simulink modelinden (bms_karta_giden.slx) Simulink Coder ve Embedded Coder ile
 * üretilir, elle değiştirilmez. Bu dosya yalnızca bağlantıdır: BQ76952 ölçümünü (mV, mA şarj +, 0,1 °C) kodun
 * birimlerine çevirir (V, A deşarj +, °C), 100 ms'lik adımı çalıştırır ve sonucu kopyalar. Geçersiz ya da
 * EST_MAX_AGE_MS'den eski örnekte NaN verilir: kod son geçerli akımla saymayı sürdürür, gerilimi kullanmaz.
 * Balans saati çalışırken ölçülmüş örnekte (measured_while_balancing) yalnız hücre gerilimleri NaN verilir: kod
 * ölçülen akımı sayar, gerilim düzeltmesi yapmaz ve örneği geçerli sayar (EST_F_MEAS_INVALID kurulmaz).
 *
 * Kart tüketimi (50 mA), MOSFET'ler kapandıktan sonraki 500 ms bekleme, 60 s ofset kalibrasyonu, kayıt zamanı ve
 * kaydın içeriği üretilen kodun içindedir; burada tekrar eklenmez. Kod eski kaydı ilk adımda yükler. Akım kaynağı
 * BQ76952 CC2'dir (iki yönü görür; ADC/INA240 yolu şarjı göremez).
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "estimation.h"
#include "core/bms_karta_giden.h"
#include "bms_status.h"
#include "bms_types.h"
#include "measurement.h"

#define EST_MAX_AGE_MS       200U          /* BQ örneği bundan eskiyse kullanılmaz (Afe 63 ms) */
#define EST_MA_LIMIT         1.0e6f        /* offset_ma dönüşümünde taşma sınırı */
#define EST_REC_WORDS        (EST_SAVE_BYTES / 4U)
#define EST_REC_VERSION      5U            /* kaydın ilk sözcüğü */
#define EST_CRC_POLY         0xEDB88320UL

#define REC_SOC              1U
#define REC_CAPACITY         9U
#define REC_CAPACITY_VAR     17U
#define REC_SOC_VAR          25U
#define REC_REF_SOC          62U
#define REC_REF_AGE          78U
#define REC_CAPACITY_MIN_AH  0.1f
#define REC_CAPACITY_MAX_AH  100.0f
#define REC_CAPACITY_VAR_MAX 1.0e4f
#define REC_REF_AGE_MAX      1.0e10f

/* bms_karta_giden_Y.cikislar[] sırası */
#define Y_SOC                0U
#define Y_CELL_SOC           1U            /* 8 hücre */
#define Y_SOH                9U
#define Y_CELL_AH            10U           /* 8 hücre, Ah */
#define REC_OFFSET_LEARNED   37U           /* kayıtta 38. sözcük: 1 ise akım ofseti öğrenilmiş */
#define Y_OFFSET_A           18U
#define Y_R0_RATIO           19U
#define Y_REMAINING_AH       20U
#define Y_REMAINING_CYCLES   21U
#define Y_SOC_SIGMA          22U
#define Y_FLAGS              23U

_Static_assert(EST_PERIOD_MS == 100U, "uretilen kod 100 ms adimla calisir");
_Static_assert(sizeof(bms_karta_giden_U.eski_kayit) == EST_SAVE_BYTES, "EST_SAVE_BYTES kayit boyutuyla ayni olmali");
_Static_assert(sizeof(bms_karta_giden_Y.kayit) == EST_SAVE_BYTES, "EST_SAVE_BYTES kayit boyutuyla ayni olmali");
_Static_assert((EST_SAVE_BYTES % 8U) == 0U, "bsp_flash_write 8 baytin katini yazar");
_Static_assert((sizeof(bms_karta_giden_U.hucre_gerilimi) / sizeof(bms_karta_giden_U.hucre_gerilimi[0])) == MEAS_CELL_COUNT,
               "kestirim ve olcum hucre sayisi ayni olmali");
_Static_assert((sizeof(bms_karta_giden_Y.cikislar) / sizeof(bms_karta_giden_Y.cikislar[0])) == (Y_FLAGS + 1U),
               "cikis sirasi modelle ayni olmali");

static bool ready;
static bool save_pending;    /* üretilen kod kayıt istedi, estimation_save_due henüz bildirmedi */
static bool have_record;     /* bms_karta_giden_Y.kayit dolu */
static bool offset_learned;
static uint16_t fail_count;
static volatile bool reset_requested;

static bool sample_ok(const meas_bq_t *bq, bms_time_ms_t now_ms)
{
    if ((bq == NULL) || !bq->valid)
    {
        return false;
    }
    return ((bms_time_ms_t)(now_ms - bq->time_ms) <= EST_MAX_AGE_MS);
}

static void fill_input(const meas_bq_t *bq, bool ok, bool fets_off)
{
    const bool cells_ok = ok && !bq->measured_while_balancing;
    uint32_t k;

    bms_karta_giden_U.akim = ok ? (-(double)bq->current_ma / 1000.0) : (double)NAN;
    for (k = 0U; k < MEAS_CELL_COUNT; k++)
    {
        bms_karta_giden_U.hucre_gerilimi[k] = cells_ok ? ((double)bq->cell_mv[k] / 1000.0) : (double)NAN;
    }
    bms_karta_giden_U.sicaklik = ok ? ((double)bq->temp_dc[MEAS_TEMP_TS1] / 10.0) : (double)NAN;
    bms_karta_giden_U.mosfet_kapali = fets_off ? 1.0 : 0.0;
}

static bms_ma_t amps_to_ma(float amps)
{
    float ma = amps * 1000.0f;

    if (!(ma > -EST_MA_LIMIT) || !(ma < EST_MA_LIMIT))
    {
        return 0;
    }
    return (bms_ma_t)ma;
}

static void fill_output(const float *y, est_out_t *out)
{
    const float nominal_ah = bms_karta_giden_DW.p.Qnom;
    uint32_t k;

    out->soc = y[Y_SOC];
    out->soc_sigma = y[Y_SOC_SIGMA];
    out->soh = y[Y_SOH];
    out->remaining_ah = y[Y_REMAINING_AH];
    out->remaining_cycles = y[Y_REMAINING_CYCLES];
    out->offset_ma = amps_to_ma(-y[Y_OFFSET_A]);
    out->r0_ratio = y[Y_R0_RATIO];
    out->flags = (uint8_t)y[Y_FLAGS];

    for (k = 0U; k < MEAS_CELL_COUNT; k++)
    {
        out->cell_soc[k] = y[Y_CELL_SOC + k];
        out->cell_soh[k] = y[Y_CELL_AH + k] / nominal_ah;
        if ((k == 0U) || (out->cell_soc[k] < out->soc_min))
        {
            out->soc_min = out->cell_soc[k];
        }
        if ((k == 0U) || (out->cell_soc[k] > out->soc_max))
        {
            out->soc_max = out->cell_soc[k];
        }
        if ((k == 0U) || (out->cell_soh[k] < out->soh_min))
        {
            out->soh_min = out->cell_soh[k];
            out->weakest_cell = (uint8_t)k;
        }
    }
}

static uint32_t record_word(const uint8_t *rec, uint32_t index)
{
    uint32_t word;

    (void)memcpy(&word, &rec[index * sizeof(word)], sizeof(word));
    return word;
}

static uint32_t record_crc(const uint8_t *rec)
{
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t k;
    uint32_t bit;

    for (k = 0U; k < (EST_REC_WORDS - 1U); k++)
    {
        crc ^= record_word(rec, k);
        for (bit = 0U; bit < 32U; bit++)
        {
            crc = ((crc & 1U) != 0U) ? ((crc >> 1) ^ EST_CRC_POLY) : (crc >> 1);
        }
    }
    return (uint32_t)~crc;
}

static float record_float(const uint8_t *rec, uint32_t index)
{
    const uint32_t word = record_word(rec, index);
    float value;

    (void)memcpy(&value, &word, sizeof(value));
    return value;
}

static bool record_values_ok(const uint8_t *rec)
{
    uint32_t k;

    for (k = 0U; k < MEAS_CELL_COUNT; k++)
    {
        const float soc = record_float(rec, REC_SOC + k);
        const float capacity = record_float(rec, REC_CAPACITY + k);
        const float capacity_var = record_float(rec, REC_CAPACITY_VAR + k);
        const float soc_var = record_float(rec, REC_SOC_VAR + k);
        const float ref_soc = record_float(rec, REC_REF_SOC + k);
        const float ref_age = record_float(rec, REC_REF_AGE + k);

        if (!((soc >= 0.0f) && (soc <= 1.0f)) ||
            !((capacity > REC_CAPACITY_MIN_AH) && (capacity < REC_CAPACITY_MAX_AH)) ||
            !((capacity_var >= 0.0f) && (capacity_var < REC_CAPACITY_VAR_MAX)) ||
            !((soc_var >= 0.0f) && (soc_var <= 1.0f)) ||
            !((ref_soc >= 0.0f) && (ref_soc <= 1.0f)) ||
            !((ref_age >= 0.0f) && (ref_age < REC_REF_AGE_MAX)))
        {
            return false;
        }
    }
    return true;
}

/* Üretilen kod da aynı denetimi yapar; burada yalnızca estimation_init sonucu bildirebilsin diye var. */
static bool record_ok(const uint8_t *rec)
{
    return (record_word(rec, 0U) == EST_REC_VERSION) && (record_word(rec, EST_REC_WORDS - 1U) == record_crc(rec)) &&
           record_values_ok(rec);
}

/* Üretilen kodu kayıtsız açılış durumuna getirir. */
static void start_core(void)
{
    (void)memset(&bms_karta_giden_DW, 0, sizeof(bms_karta_giden_DW));
    (void)memset(&bms_karta_giden_U, 0, sizeof(bms_karta_giden_U));
    (void)memset(&bms_karta_giden_Y, 0, sizeof(bms_karta_giden_Y));
    bms_karta_giden_initialize();

    save_pending = false;
    have_record = false;
    offset_learned = false;
    fail_count = 0U;
}

bms_status_t estimation_init(const uint8_t *saved, uint32_t len)
{
    bms_status_t st = BMS_OK;

    start_core();

    if (saved != NULL)
    {
        if (len != EST_SAVE_BYTES)
        {
            st = BMS_ERR_PARAM;
        }
        else
        {
            (void)memcpy(bms_karta_giden_U.eski_kayit, saved, EST_SAVE_BYTES);
            if (!record_ok((const uint8_t *)bms_karta_giden_U.eski_kayit))
            {
                (void)memset(bms_karta_giden_U.eski_kayit, 0, EST_SAVE_BYTES);
                st = BMS_ERR_CRC;
            }
            offset_learned = (bms_karta_giden_U.eski_kayit[REC_OFFSET_LEARNED] == 1U);
        }
    }

    reset_requested = false;
    ready = true;
    return st;
}

void estimation_step(const meas_bq_t *bq, bool fets_off, bms_time_ms_t now_ms, est_out_t *out)
{
    bool ok;

    if (out == NULL)
    {
        return;
    }

    (void)memset(out, 0, sizeof(*out));
    out->time_ms = now_ms;
    if (!ready)
    {
        return;
    }

    ok = sample_ok(bq, now_ms);
    fill_input(bq, ok, fets_off);
    bms_karta_giden_step();
    bms_karta_giden_U.kapanis = false;
    fill_output(bms_karta_giden_Y.cikislar, out);

    if (bms_karta_giden_Y.kayit_yaz)
    {
        save_pending = true;
        have_record = true;
        offset_learned = (bms_karta_giden_Y.kayit[REC_OFFSET_LEARNED] == 1U);
    }

    if (ok && ((out->flags & EST_F_MEAS_INVALID) == 0U))
    {
        out->valid = true;
        fail_count = 0U;
    }
    else if (fail_count < UINT16_MAX)
    {
        fail_count++;
    }
    out->fail_count = fail_count;
}

void estimation_prepare_shutdown(void)
{
    if (ready)
    {
        bms_karta_giden_U.kapanis = true;
    }
}

bool estimation_offset_learned(void)
{
    return offset_learned;
}

bms_status_t estimation_clear_offset_learned(uint8_t *record, uint32_t len)
{
    const uint32_t not_learned = 0U;
    uint32_t crc;

    if ((record == NULL) || (len != EST_SAVE_BYTES))
    {
        return BMS_ERR_PARAM;
    }
    if (!record_ok(record))
    {
        return BMS_ERR_CRC;
    }

    (void)memcpy(&record[REC_OFFSET_LEARNED * sizeof(not_learned)], &not_learned, sizeof(not_learned));
    crc = record_crc(record);
    (void)memcpy(&record[(EST_REC_WORDS - 1U) * sizeof(crc)], &crc, sizeof(crc));
    return BMS_OK;
}

void estimation_request_reset(void)
{
    reset_requested = true;
}

bool estimation_apply_reset(bool fets_off)
{
    if (!ready || !reset_requested)
    {
        return false;
    }
    reset_requested = false;
    if (!fets_off)
    {
        return false;
    }
    start_core();
    bms_karta_giden_U.kapanis = true;    /* bir sonraki adımda yeni kayıt hazırlansın: flash'taki eski kaydın yerine geçecek */
    return true;
}

bool estimation_save_due(const est_out_t *out)
{
    bool due = save_pending;

    if ((out == NULL) || !ready)
    {
        return false;
    }
    save_pending = false;
    return due;
}

bms_status_t estimation_save(uint8_t *buf, uint32_t len)
{
    if ((buf == NULL) || (len < EST_SAVE_BYTES))
    {
        return BMS_ERR_PARAM;
    }
    if (!ready || !have_record)
    {
        return BMS_ERR_STATE;
    }

    (void)memcpy(buf, bms_karta_giden_Y.kayit, EST_SAVE_BYTES);
    return BMS_OK;
}
