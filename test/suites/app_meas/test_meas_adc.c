/** @file test_meas_adc.c
 *
 * @brief measurement.c ADC yolu: akım ve PACK_N ölçekleme, geçersiz veri koşulları, 16 örneklik kayan ortalama.
 *
 * PC'de sınanamayan, kartta sınanacaklar (docs/KART_TESTLERI.md): 8 (akım işareti), 23 (1 ms örnekleme),
 * 24 (akım sıfır noktası), 25 (paket gerilimi ve akım ölçeği), 38 (akım yolunun doyması).
 */

#include <string.h>

#include "bms_test.h"
#include "fake_bsp.h"
#include "measurement.h"
#include "bms_limits.h"

#define VREF 1500U

static meas_adc_t adc;
static uint32_t   now;

BMS_TEST_SETUP()
{
    measurement_init();
    memset(&adc, 0, sizeof(adc));
    now = 100U;
}

static void sample(uint16_t pack, uint16_t current)
{
    now++;
    fake_adc_set(pack, current, VREF, now);
    measurement_adc_step(&adc);
}

static void check_zeroed_fields(void)
{
    CHECK_FALSE(adc.valid);
    CHECK_EQ_INT(adc.current_ma, 0);
    CHECK_EQ_INT(adc.current_avg_ma, 0);
    CHECK_EQ_UINT(adc.pack_n_mv, 0U);
}

BMS_TEST(m001, "T-APP-MEAS-001", "Sıfır ham değerde akım 0 mA, PACK_N 0 mV, ölçüm geçerli, seq ve zaman örneğinkidir", "REQ-PRT-006, K-25")
{
    sample(0U, 0U);

    CHECK_TRUE(adc.valid);
    CHECK_EQ_INT(adc.current_ma, 0);
    CHECK_EQ_UINT(adc.pack_n_mv, 0U);
    CHECK_EQ_UINT(adc.seq, 1U);
    CHECK_EQ_UINT(adc.time_ms, 101U);
}

BMS_TEST(m002, "T-APP-MEAS-002", "Akım ölçeği 175 A/V'tur ve deşarj eksi işaretlidir: tam skalada -577,5 A", "REQ-PRT-006, K-25")
{
    sample(0U, 4095U);

    CHECK_EQ_INT(adc.current_ma, -577500);
}

BMS_TEST(m003, "T-APP-MEAS-003", "Ara yuvarlama yapılmaz: 1 adım 141 mA, 710 adım 100 128 mA verir", "K-25")
{
    sample(0U, 1U);
    CHECK_EQ_INT(adc.current_ma, -141);
    sample(0U, 710U);
    CHECK_EQ_INT(adc.current_ma, -100128);
}

BMS_TEST(m004, "T-APP-MEAS-004", "Akım VDDA ile oranlanır: VDDA 3000 mV'ta tam skala -525 A", "K-25")
{
    fake_adc.vdda_mv = 3000U;
    sample(0U, 4095U);

    CHECK_EQ_INT(adc.current_ma, -525000);
}

BMS_TEST(m005, "T-APP-MEAS-005", "PACK_N bölücü 22,95 ile ölçeklenir: ham 1000, VDDA 3300 için 18 494 mV", "K-25")
{
    sample(1000U, 0U);

    CHECK_TRUE(adc.valid);
    CHECK_EQ_UINT(adc.pack_n_mv, 18494U);
}

BMS_TEST(m006, "T-APP-MEAS-006", "PACK_N tam 45 000 mV geçerli, 45 001 mV geçersizdir", "REQ-PRT-012, REQ-SW-025, K-25")
{
    fake_adc.vdda_mv = 3977U;
    sample(2019U, 0U);
    CHECK_TRUE(adc.valid);
    CHECK_EQ_UINT(adc.pack_n_mv, 45000U);

    fake_adc.vdda_mv = 3983U;
    sample(2016U, 100U);
    check_zeroed_fields();
}

BMS_TEST(m007, "T-APP-MEAS-007", "PACK_N aralık dışıysa akım da verilmez ama seq ve zaman yazılır", "REQ-PRT-012, K-25")
{
    sample(4095U, 500U);

    check_zeroed_fields();
    CHECK_EQ_UINT(adc.seq, 1U);
    CHECK_EQ_UINT(adc.time_ms, 101U);
}

BMS_TEST(m008, "T-APP-MEAS-008", "VDDA hesaplanamazsa (0) tur geçersizdir, seq ve zaman yazılır", "REQ-PRT-012, K-25")
{
    fake_adc.vdda_mv = 0U;
    sample(1000U, 1000U);

    check_zeroed_fields();
    CHECK_EQ_UINT(adc.seq, 1U);
    CHECK_EQ_UINT(adc.time_ms, 101U);
}

BMS_TEST(m009, "T-APP-MEAS-009", "Akım int32 sınırını aşarsa tur geçersizdir", "REQ-SW-025, K-25")
{
    fake_adc.vdda_mv = 800000U;
    sample(0U, 65535U);

    check_zeroed_fields();
}

BMS_TEST(m010, "T-APP-MEAS-010", "Bayat ADC (zaman aşımı) tur geçersiz, bütün alanlar 0 (seq ve zaman dahil)", "REQ-PRT-012, K-25")
{
    sample(1000U, 1000U);
    fake_adc.read_status = BMS_ERR_TIMEOUT;
    measurement_adc_step(&adc);

    check_zeroed_fields();
    CHECK_EQ_UINT(adc.seq, 0U);
    CHECK_EQ_UINT(adc.time_ms, 0U);
}

BMS_TEST(m011, "T-APP-MEAS-011", "Henüz örnek yokken ölçüm geçersizdir", "REQ-SW-020, K-25")
{
    memset(&adc, 0xA5, sizeof(adc));
    measurement_adc_step(&adc);

    check_zeroed_fields();
    CHECK_EQ_UINT(adc.time_ms, 0U);
}

BMS_TEST(m012, "T-APP-MEAS-012", "measurement_adc_step NULL ile çağrılınca ADC'yi okumaz", "REQ-SW-010")
{
    measurement_adc_step(NULL);

    CHECK_EQ_UINT(fake_adc.read_count, 0U);
}

BMS_TEST(m013, "T-APP-MEAS-013", "İlk örneklerde ortalama eldeki örneklerin ortalamasıdır", "K-29")
{
    sample(0U, 100U);
    CHECK_EQ_INT(adc.current_avg_ma, adc.current_ma);
    sample(0U, 0U);
    CHECK_EQ_INT(adc.current_avg_ma, -7051);
    sample(0U, 0U);
    CHECK_EQ_INT(adc.current_avg_ma, -4700);
}

BMS_TEST(m014, "T-APP-MEAS-014", "Ortalama penceresi 16 örnektir: tek darbe 16. örneğe kadar sayılır, 17.'de düşer", "K-29")
{
    uint32_t i;

    CHECK_EQ_UINT(LIM_ADC_AVG_SAMPLES, 16U);
    sample(0U, 4095U);
    for (i = 0U; i < 15U; i++)
    {
        sample(0U, 0U);
    }
    CHECK_EQ_INT(adc.current_avg_ma, -36093);
    sample(0U, 0U);
    CHECK_EQ_INT(adc.current_avg_ma, 0);
}

BMS_TEST(m015, "T-APP-MEAS-015", "Ham değer anlık kalır, ortalama basamağı 16 örnekte yakalar", "K-29, REQ-SW-019")
{
    uint32_t i;

    for (i = 0U; i < 16U; i++)
    {
        sample(0U, 0U);
    }
    sample(0U, 4095U);
    CHECK_EQ_INT(adc.current_ma, -577500);
    CHECK_EQ_INT(adc.current_avg_ma, -36093);
    for (i = 0U; i < 15U; i++)
    {
        sample(0U, 4095U);
    }
    CHECK_EQ_INT(adc.current_avg_ma, -577500);
}

BMS_TEST(m016, "T-APP-MEAS-016", "Aynı seq'li örnek iki kez okunursa ortalamaya bir kez girer", "K-29")
{
    sample(0U, 100U);
    sample(0U, 0U);
    measurement_adc_step(&adc);
    measurement_adc_step(&adc);

    CHECK_TRUE(adc.valid);
    CHECK_EQ_INT(adc.current_avg_ma, -7051);
}

BMS_TEST(m017, "T-APP-MEAS-017", "Geçersiz tur ortalama penceresini boşaltır", "K-29")
{
    sample(0U, 4095U);
    sample(0U, 4095U);
    fake_adc.read_status = BMS_ERR_TIMEOUT;
    measurement_adc_step(&adc);
    fake_adc.read_status = BMS_OK;
    sample(0U, 100U);

    CHECK_EQ_INT(adc.current_avg_ma, adc.current_ma);
}

BMS_TEST(m018, "T-APP-MEAS-018", "measurement_init ortalama penceresini boşaltır", "K-29")
{
    sample(0U, 4095U);
    measurement_init();
    sample(0U, 0U);

    CHECK_EQ_INT(adc.current_avg_ma, 0);
}
