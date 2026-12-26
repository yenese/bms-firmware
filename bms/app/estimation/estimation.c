/** @file estimation.c
 *
 * @brief meas_bq_t -> çekirdek (bms_kestirim) girişi, çekirdek çıktısı -> est_out_t.
 *
 * Çekirdek (core/bms_kestirim.c, core/bms_tablo.c) simülasyondaki kodun birebir kopyasıdır ve burada
 * değiştirilmez; parametreler bms_param_varsayilan()'dan gelir, yalnızca Ts bu modülün periyodundan
 * yazılır. Akım kaynağı BQ76952 CC2'dir (iki yönü görür; ADC/INA240 yolu şarjı göremez). Geçersiz ya
 * da EST_MAX_AGE_MS'den eski örnekte çekirdeğe NaN verilir: çekirdek son geçerli akımla saymayı
 * sürdürür, gerilimi kullanmaz. Balans saati çalışırken ölçülmüş örnekte
 * (measured_while_balancing) yalnız hücre gerilimleri NaN verilir: çekirdek gerilim düzeltmesi yapmaz, akımı sayar;
 * bu örnek geçerli sayılır ve EST_F_MEAS_INVALID silinir. Akım yolu ancak üç FET de en az EST_OPEN_SETTLE_MS kapalıysa ve
 * ölçülen akım EST_OPEN_MAX_MA'den küçükse "açık" sayılır (bayat örnek ya da kısa devre FET ofset
 * kalibrasyonunu bozmasın). Kartın kendi akımı BQ şöntünden (R_SH2) geçmez: GND, yıldız noktasından
 * doğrudan BAT_N_PWR'a bağlıdır. Bu yüzden ölçülen akıma EST_STANDBY_MA eklenir. Çekirdek anahtar_acik
 * iken akımı 0 saydığı için yol açıldıktan sonra yalnızca EST_CAL_MS boyunca ofset kalibre edilir; sonra
 * anahtar_acik verilmez, akım olarak kart tüketimi verilip sayılır (öğrenilen ofset eklenir, çekirdek onu
 * geri çıkarır). Kalıcı kayıt hizalı statik bir yapı üzerinden kopyalanır (çekirdeğin
 * kayıt yapısında double var; hizasız adrese double yazmak Cortex-M4'te UsageFault verir).
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "estimation.h"
#include "core/bms_kestirim.h"
#include "bms_status.h"
#include "bms_types.h"
#include "measurement.h"
#include "sw_timer.h"

#define EST_MAX_AGE_MS       200U    /* BQ örneği bundan eskiyse kullanılmaz (Afe 63 ms) */
#define EST_OPEN_SETTLE_MS   500U    /* FET'ler kapandıktan sonra akım yolunu açık saymadan önce bekleme */
#define EST_CAL_MS           60000U  /* akım yolu açılınca ofset kalibrasyonu süresi, sonra kart tüketimi sayılır */
#define EST_OPEN_MAX_MA      500     /* akım yolu açıkken bundan büyük akım okunursa açık sayılmaz */
#define EST_MA_LIMIT         1.0e6f  /* offset_ma dönüşümünde taşma sınırı */

_Static_assert(BMS_NS == MEAS_CELL_COUNT, "kestirim ve olcum hucre sayisi ayni olmali");
_Static_assert(sizeof(BmsKalici) == EST_SAVE_BYTES, "EST_SAVE_BYTES kayit boyutuyla ayni olmali");
_Static_assert((EST_SAVE_BYTES % 8U) == 0U, "bsp_flash_write 8 baytin katini yazar");
_Static_assert((EST_STANDBY_MA >= 0) && (EST_STANDBY_MA < 300), "I_dinlenme (0,3 A) altinda olmali");
_Static_assert((EST_F_RESTED == BMS_B_DINLENMIS) && (EST_F_VOLTAGE_USED == BMS_B_GERILIM_KULL) &&
               (EST_F_MEAS_INVALID == BMS_B_OLCUM_HATASI) && (EST_F_CAPACITY_MEAS == BMS_B_KAPASITE_OLC) &&
               (EST_F_OFFSET_CAL == BMS_B_OFSET_KAL), "EST_F_* cekirdegin BMS_B_* degerleriyle ayni olmali");

static BmsKestirim core;     /* ~1,5 kB; yığına konmaz */
static BmsParam prm;
static BmsKalici rec;        /* kalıcı kayıt için hizalı ara bellek */
static bool ready;
static uint32_t open_ms;
static uint16_t fail_count;
static sw_timer_t save_timer;
static float saved_soc;
static volatile bool reset_requested;

static void count_fail(uint16_t *count)
{
    if (*count < UINT16_MAX)
    {
        (*count)++;
    }
}

static bool sample_ok(const meas_bq_t *bq, bms_time_ms_t now_ms)
{
    if ((bq == NULL) || !bq->valid)
    {
        return false;
    }
    return ((bms_time_ms_t)(now_ms - bq->time_ms) <= EST_MAX_AGE_MS);
}

static bool path_open(bool fets_off, bool ok, bms_ma_t current_ma)
{
    if (!fets_off)
    {
        open_ms = 0U;
        return false;
    }
    if (open_ms < (EST_OPEN_SETTLE_MS + EST_CAL_MS))
    {
        open_ms += EST_PERIOD_MS;
    }
    if (open_ms < EST_OPEN_SETTLE_MS)
    {
        return false;
    }
    if (ok && ((current_ma > EST_OPEN_MAX_MA) || (current_ma < -EST_OPEN_MAX_MA)))
    {
        return false;
    }
    return true;
}

static void add_standby(BmsGiris *in, bool open)
{
    const float standby_a = (float)EST_STANDBY_MA / 1000.0f;

    in->anahtar_acik = open;
    if (EST_STANDBY_MA == 0)
    {
        return;
    }
    if (!open)
    {
        in->akim += standby_a;                  /* ölçüm yoksa NaN kalır */
    }
    else if (open_ms >= (EST_OPEN_SETTLE_MS + EST_CAL_MS))
    {
        in->akim = standby_a + core.ofset;
        in->anahtar_acik = false;
    }
}

static void fill_input(BmsGiris *in, const meas_bq_t *bq, bool ok, bool open)
{
    uint32_t k;

    if (ok)
    {
        in->akim = -(float)bq->current_ma / 1000.0f;
        for (k = 0U; k < MEAS_CELL_COUNT; k++)
        {
            in->v_hucre[k] = bq->measured_while_balancing ? NAN : ((float)bq->cell_mv[k] / 1000.0f);
        }
        in->sicaklik = (float)bq->temp_dc[MEAS_TEMP_TS1] / 10.0f;
    }
    else
    {
        in->akim = NAN;
        for (k = 0U; k < MEAS_CELL_COUNT; k++)
        {
            in->v_hucre[k] = NAN;
        }
        in->sicaklik = NAN;
    }
    add_standby(in, open);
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

static void fill_output(const BmsCikis *res, est_out_t *out)
{
    uint32_t k;

    out->soc = res->soc;
    out->soc_min = res->soc_min;
    out->soc_max = res->soc_max;
    out->soc_sigma = res->soc_sigma;
    for (k = 0U; k < MEAS_CELL_COUNT; k++)
    {
        out->cell_soc[k] = res->soc_hucre[k];
        out->cell_soh[k] = res->Q_hucre[k] / prm.Qnom;
    }
    out->soh = res->soh;
    out->soh_min = res->soh_min;
    out->weakest_cell = res->zayif_hucre;
    out->remaining_ah = res->kalan_Ah;
    out->remaining_cycles = res->kalan_cevrim;
    out->offset_ma = amps_to_ma(-res->ofset);
    out->r0_ratio = res->r0_oran;
    out->flags = res->bayrak;
}

static void start_core(const BmsKalici *saved_record)
{
    bms_baslat(&core, &prm, saved_record);
    open_ms = 0U;
    fail_count = 0U;
    sw_timer_stop(&save_timer);
}

bms_status_t estimation_init(const uint8_t *saved, uint32_t len)
{
    bms_status_t st = BMS_OK;
    const BmsKalici *use = NULL;

    bms_param_varsayilan(&prm);
    prm.Ts = (float)EST_PERIOD_MS / 1000.0f;

    if (saved != NULL)
    {
        if (len != EST_SAVE_BYTES)
        {
            st = BMS_ERR_PARAM;
        }
        else
        {
            (void)memcpy(&rec, saved, sizeof(rec));
            if (bms_kalici_gecerli(&rec))
            {
                use = &rec;
            }
            else
            {
                st = BMS_ERR_CRC;
            }
        }
    }

    start_core(use);
    reset_requested = false;
    ready = true;
    return st;
}

void estimation_step(const meas_bq_t *bq, bool fets_off, bms_time_ms_t now_ms, est_out_t *out)
{
    BmsGiris in;
    BmsCikis res;
    bool ok;
    bool open;
    bool cells_withheld;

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
    open = path_open(fets_off, ok, ok ? bq->current_ma : 0);
    fill_input(&in, bq, ok, open);

    bms_adim(&core, &in, &res);
    fill_output(&res, out);

    cells_withheld = ok && bq->measured_while_balancing;
    if (cells_withheld)
    {
        out->flags &= (uint8_t)~EST_F_MEAS_INVALID;
    }

    if (ok && (cells_withheld || ((res.bayrak & BMS_B_OLCUM_HATASI) == 0U)))
    {
        out->valid = true;
        fail_count = 0U;
    }
    else
    {
        count_fail(&fail_count);
    }
    out->fail_count = fail_count;
}

void estimation_prepare_shutdown(void)
{
    if (ready)
    {
        bms_kapanis_hazirla(&core);
    }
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
    start_core(NULL);
    return true;
}

bool estimation_save_due(const est_out_t *out)
{
    bool first;
    bool due;

    if ((out == NULL) || !ready || !out->valid)
    {
        return false;
    }

    first = !save_timer.active;
    due = !first && (sw_timer_expired(&save_timer, out->time_ms, EST_SAVE_PERIOD_MS) ||
                     (fabsf(out->soc - saved_soc) >= EST_SAVE_SOC_STEP) ||
                     ((out->flags & EST_F_CAPACITY_MEAS) != 0U));
    if (first || due)
    {
        sw_timer_start(&save_timer, out->time_ms);
        saved_soc = out->soc;
    }
    return due;
}

bms_status_t estimation_save(uint8_t *buf, uint32_t len)
{
    if ((buf == NULL) || (len < EST_SAVE_BYTES))
    {
        return BMS_ERR_PARAM;
    }
    if (!ready)
    {
        return BMS_ERR_STATE;
    }

    bms_kalici_al(&core, &rec);
    (void)memcpy(buf, &rec, EST_SAVE_BYTES);
    return BMS_OK;
}
