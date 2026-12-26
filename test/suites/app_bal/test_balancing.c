/** @file test_balancing.c
 *
 * @brief Share Bus dengeleme kuralı: eşikler, engeller, 10 s / 100 ms döngüsü, temiz ölçüm, 2 saat sınırı, PWM.
 * Kartta sınanacaklar: KART_TESTLERI 26 (debug durdurmada PA8), 27 (200 kHz / %40), 49 (saat durunca ölçümün
 * temizlenme süresi), 50 (aç/kapa kuralları), 78 (2 saat sınırı).
 */

#include <string.h>

#include "bms_test.h"
#include "balancing.h"
#include "bsp_gpio.h"
#include "fake_bsp.h"

static meas_bq_t bq;

BMS_TEST_SETUP()
{
    uint32_t i;

    memset(&bq, 0, sizeof(bq));
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = 3350U;
    }
    bq.temp_dc[MEAS_TEMP_INT] = 250;
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.valid = true;
}

static void set_cells(uint16_t min_mv, uint16_t max_mv)
{
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = min_mv;
    }
    bq.cell_mv[3] = max_mv;
}

static void step_at(bms_time_ms_t now_ms)
{
    bq.time_ms = now_ms;
    balancing_step(&bq, 0U, now_ms);
}

static void start_balancing(void)
{
    set_cells(3350U, 3370U);
    step_at(0U);
    CHECK_TRUE(fake_pwm.on);
}

static void run_every(bms_time_ms_t from_ms, bms_time_ms_t to_ms, bms_time_ms_t period_ms)
{
    bms_time_ms_t now;

    for (now = from_ms; now <= to_ms; now += period_ms)
    {
        step_at(now);
    }
}

BMS_TEST(bal_001, "T-APP-BAL-001", "Açılışta dengeleme kapalıdır, zaman aşımı yoktur ve hücre ölçümü temiz sayılır",
         "REQ-HW-013, K-28")
{
    CHECK_FALSE(balancing_is_active());
    CHECK_FALSE(balancing_is_timed_out());
    CHECK_TRUE(balancing_cells_are_clean());
    CHECK_EQ_UINT(fake_pwm.on_count, 0U);
}

BMS_TEST(bal_002, "T-APP-BAL-002", "ΔV = 19 mV iken dengeleme açılmaz",
         "REQ-HW-007, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    set_cells(3350U, 3369U);
    step_at(0U);

    CHECK_FALSE(balancing_is_active());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_003, "T-APP-BAL-003", "ΔV = 20 mV iken dengeleme açılır ve balans saati çalışır",
         "REQ-HW-007, REQ-HW-008, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    set_cells(3350U, 3370U);
    step_at(0U);

    CHECK_TRUE(balancing_is_active());
    CHECK_TRUE(fake_pwm.on);
    CHECK_FALSE(balancing_cells_are_clean());
}

BMS_TEST(bal_004, "T-APP-BAL-004", "Açıkken duraklamada ΔV = 11 mV görülürse dengeleme sürer",
         "K-28, Şartname §3.3")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3361U);

    step_at(10050U);

    CHECK_TRUE(balancing_is_active());
}

BMS_TEST(bal_005, "T-APP-BAL-005", "Açıkken duraklamada ΔV = 10 mV görülürse dengeleme kapanır",
         "K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3360U);

    step_at(10050U);

    CHECK_FALSE(balancing_is_active());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_006, "T-APP-BAL-006", "Kapalıyken ΔV 11-19 mV aralığında dengeleme kapalı kalır",
         "K-28")
{
    uint16_t delta;

    for (delta = 11U; delta < 20U; delta++)
    {
        set_cells(3350U, (uint16_t)(3350U + delta));
        step_at(delta);
        CHECK_FALSE(balancing_is_active());
    }
}

BMS_TEST(bal_007, "T-APP-BAL-007", "En yüksek hücre 3299 mV ise ΔV büyük olsa da dengeleme açılmaz",
         "REQ-HW-008, K-28, Şartname §3.3")
{
    set_cells(3200U, 3299U);
    step_at(0U);

    CHECK_FALSE(balancing_is_active());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_008, "T-APP-BAL-008", "En yüksek hücre 3300 mV ve ΔV = 20 mV ise dengeleme açılır",
         "K-28, Şartname §3.3")
{
    set_cells(3280U, 3300U);
    step_at(0U);

    CHECK_TRUE(balancing_is_active());
}

BMS_TEST(bal_009, "T-APP-BAL-009", "Açıkken en yüksek hücre 3299 mV'a inince duraklamada dengeleme kapanır",
         "K-28, KART_TESTLERI 50")
{
    start_balancing();
    step_at(10000U);
    set_cells(3250U, 3299U);

    step_at(10050U);

    CHECK_FALSE(balancing_is_active());
}

BMS_TEST(bal_010, "T-APP-BAL-010", "En yüksek hücre sekiz konumun hangisinde olursa olsun ΔV bulunur",
         "REQ-PRT-005, K-28")
{
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        set_cells(3350U, 3350U);
        bq.cell_mv[i] = 3370U;
        balancing_set_enabled(false);
        step_at(i * 100U);
        balancing_set_enabled(true);
        step_at((i * 100U) + 1U);
        CHECK_TRUE(balancing_is_active());
    }
}

BMS_TEST(bal_011, "T-APP-BAL-011", "En düşük hücre sekiz konumun hangisinde olursa olsun ΔV bulunur",
         "REQ-PRT-005, K-28")
{
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        set_cells(3370U, 3370U);
        bq.cell_mv[i] = 3350U;
        balancing_set_enabled(false);
        step_at(i * 100U);
        balancing_set_enabled(true);
        step_at((i * 100U) + 1U);
        CHECK_TRUE(balancing_is_active());
    }
}

BMS_TEST(bal_012, "T-APP-BAL-012", "TS1 = 0,1 °C iken dengeleme açılır",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = 1;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 1);
    CHECK_EQ_INT(fake_pwm.on, 1);
}

BMS_TEST(bal_013, "T-APP-BAL-013", "TS1 = 0,0 °C iken dengeleme açılmaz",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = 0;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 0);
    CHECK_EQ_INT(fake_pwm.on, 0);
}

BMS_TEST(bal_014, "T-APP-BAL-014", "TS1 = -10,0 °C iken dengeleme açılmaz",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = -100;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 0);
    CHECK_EQ_INT(fake_pwm.on, 0);
}

BMS_TEST(bal_015, "T-APP-BAL-015", "TS1 = 49,9 °C iken dengeleme açılır",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = 499;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 1);
    CHECK_EQ_INT(fake_pwm.on, 1);
}

BMS_TEST(bal_016, "T-APP-BAL-016", "TS1 = 50,0 °C iken dengeleme açılmaz",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = 500;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 0);
    CHECK_EQ_INT(fake_pwm.on, 0);
}

BMS_TEST(bal_017, "T-APP-BAL-017", "TS1 = 80,0 °C iken dengeleme açılmaz",
         "REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(1U);
    balancing_set_enabled(true);
    bq.temp_dc[MEAS_TEMP_TS1] = 800;

    step_at(2U);

    CHECK_EQ_INT(balancing_is_active(), 0);
    CHECK_EQ_INT(fake_pwm.on, 0);
}

BMS_TEST(bal_018, "T-APP-BAL-018", "Kart içi sıcaklık sınır dışı olsa da karar TS1'e göre verilir",
         "K-28")
{
    bq.temp_dc[MEAS_TEMP_INT] = 900;

    start_balancing();
}

BMS_TEST(bal_019, "T-APP-BAL-019", "Dengeleme sürerken TS1 50,0 °C'ye çıkarsa saat aynı turda durur, düşünce yeniden açılır",
         "REQ-HW-013, K-28")
{
    start_balancing();
    bq.temp_dc[MEAS_TEMP_TS1] = 500;
    step_at(100U);
    CHECK_FALSE(fake_pwm.on);
    CHECK_FALSE(balancing_is_active());
    bq.temp_dc[MEAS_TEMP_TS1] = 250;

    step_at(200U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_020, "T-APP-BAL-020", "Arıza maskesinde herhangi bir bit varken dengeleme açılmaz",
         "REQ-HW-013, K-28, KART_TESTLERI 50")
{
    uint32_t bit;

    set_cells(3350U, 3400U);
    for (bit = 0U; bit < 32U; bit++)
    {
        bq.time_ms = bit;
        balancing_step(&bq, UINT32_C(1) << bit, bit);
        CHECK_FALSE(balancing_is_active());
    }
    CHECK_EQ_UINT(fake_pwm.on_count, 0U);
}

BMS_TEST(bal_021, "T-APP-BAL-021", "Dengeleme sürerken arıza gelince saat aynı turda durur, arıza geçince komutsuz sürer",
         "REQ-HW-013, K-28")
{
    start_balancing();
    balancing_step(&bq, PROT_CHG_OC, 100U);
    CHECK_FALSE(fake_pwm.on);
    CHECK_FALSE(balancing_is_active());

    step_at(200U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_022, "T-APP-BAL-022", "Katman 2 FAULT pini 1 iken dengeleme durur, pin düşünce yeniden açılır",
         "REQ-HW-013, REQ-HW-011, K-28")
{
    start_balancing();
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    step_at(100U);
    CHECK_FALSE(fake_pwm.on);
    CHECK_FALSE(balancing_is_active());
    fake_gpio.pin[PIN_L2_FAULT] = 0U;

    step_at(200U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_023, "T-APP-BAL-023", "BQ verisi geçersizken dengeleme durur, veri düzelince yeniden açılır",
         "REQ-HW-013, REQ-SW-025, K-28")
{
    start_balancing();
    bq.valid = false;
    step_at(100U);
    CHECK_FALSE(fake_pwm.on);
    CHECK_FALSE(balancing_is_active());
    bq.valid = true;

    step_at(200U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_024, "T-APP-BAL-024", "balancing_step(NULL) hiçbir şey yapmaz",
         "REQ-SW-010")
{
    start_balancing();

    balancing_step(NULL, PROT_CELL_OV, 100U);

    CHECK_TRUE(fake_pwm.on);
    CHECK_TRUE(balancing_is_active());
    CHECK_EQ_UINT(fake_pwm.off_count, 0U);
}

BMS_TEST(bal_025, "T-APP-BAL-025", "bal 0 sonraki turda saati keser ve ΔV büyük olsa da kapalı tutar",
         "REQ-HW-013, K-29, KART_TESTLERI 50")
{
    start_balancing();

    balancing_set_enabled(false);
    run_every(100U, 30000U, 100U);

    CHECK_FALSE(fake_pwm.on);
    CHECK_FALSE(balancing_is_active());
}

BMS_TEST(bal_026, "T-APP-BAL-026", "bal 1 otomatik kurala döndürür: ΔV yeterliyse yeniden açılır",
         "REQ-HW-013, K-29")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(100U);

    balancing_set_enabled(true);
    step_at(200U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_027, "T-APP-BAL-027", "bal 1 tek başına dengelemeyi zorlamaz: ΔV küçükse kapalı kalır",
         "K-28, K-29")
{
    balancing_set_enabled(true);
    step_at(0U);

    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_028, "T-APP-BAL-028", "10 s dolmadan (9999 ms) balans saati kesintisiz çalışır",
         "REQ-HW-015, K-28, Şartname §3.3")
{
    start_balancing();

    step_at(9999U);

    CHECK_TRUE(fake_pwm.on);
    CHECK_EQ_UINT(fake_pwm.stop_count, 0U);
}

BMS_TEST(bal_029, "T-APP-BAL-029", "10000 ms'de ölçüm için saat durur, dengeleme aktif sayılmaya devam eder",
         "REQ-HW-015, K-28, Şartname §3.3, KART_TESTLERI 50")
{
    start_balancing();

    step_at(10000U);

    CHECK_FALSE(fake_pwm.on);
    CHECK_TRUE(balancing_is_active());
}

BMS_TEST(bal_030, "T-APP-BAL-030", "Duraklama 99 ms'de sürer, 100 ms'de saat yeniden başlar",
         "REQ-HW-015, K-28, Şartname §3.3")
{
    start_balancing();
    step_at(10000U);

    step_at(10099U);
    CHECK_FALSE(fake_pwm.on);
    step_at(10100U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_031, "T-APP-BAL-031", "Döngü yinelenir: 25 s'de saat iki kez durur ve iki kez yeniden başlar",
         "K-28")
{
    start_balancing();

    run_every(10U, 25000U, 10U);

    CHECK_EQ_UINT(fake_pwm.stop_count, 2U);
    CHECK_EQ_UINT(fake_pwm.start_count, 3U);
    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_032, "T-APP-BAL-032", "Saat çalışırken gelen ölçüm ΔV = 0 gösterse de karar değiştirmez",
         "REQ-HW-015, K-28")
{
    start_balancing();
    set_cells(3350U, 3350U);

    step_at(5000U);

    CHECK_TRUE(balancing_is_active());
    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_033, "T-APP-BAL-033", "Duraklamanın 29 ms'sinde alınan ölçüm karar için kullanılmaz",
         "REQ-HW-015, K-28, KART_TESTLERI 49")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3350U);

    step_at(10029U);

    CHECK_TRUE(balancing_is_active());
}

BMS_TEST(bal_034, "T-APP-BAL-034", "Duraklamanın 30 ms'sinde alınan ölçüm karar için kullanılır",
         "REQ-HW-015, K-28, KART_TESTLERI 49")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3350U);

    step_at(10030U);

    CHECK_FALSE(balancing_is_active());
}

BMS_TEST(bal_035, "T-APP-BAL-035", "Duraklamadan önce alınmış bayat ölçüm, duraklama ilerlemiş olsa da kullanılmaz",
         "REQ-HW-015, K-28")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3350U);
    bq.time_ms = 9990U;

    balancing_step(&bq, 0U, 10080U);

    CHECK_TRUE(balancing_is_active());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_036, "T-APP-BAL-036", "Duraklamada kapanan dengeleme sonraki temiz ölçümde ΔV büyürse yeniden açılır",
         "K-28")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3350U);
    step_at(10050U);
    set_cells(3350U, 3375U);

    step_at(11000U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_037, "T-APP-BAL-037", "Yeniden açılan dengelemenin 10 s süresi baştan sayılır",
         "K-28")
{
    start_balancing();
    balancing_step(&bq, PROT_CELL_OV, 8000U);
    step_at(9000U);

    step_at(18999U);
    CHECK_TRUE(fake_pwm.on);
    step_at(19000U);

    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_038, "T-APP-BAL-038", "Saat durunca ölçüm 29 ms sonra henüz temiz değil, 30 ms sonra temiz sayılır",
         "REQ-HW-015, REQ-PRT-013, K-29, KART_TESTLERI 49")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(100U);
    CHECK_FALSE(balancing_cells_are_clean());

    step_at(129U);
    CHECK_FALSE(balancing_cells_are_clean());
    step_at(130U);

    CHECK_TRUE(balancing_cells_are_clean());
}

BMS_TEST(bal_039, "T-APP-BAL-039", "Temiz ölçüm bilgisi duraklamanın 30 ms'sinde kurulur, saat yeniden başlayınca düşer",
         "REQ-HW-015, K-29")
{
    start_balancing();
    step_at(10000U);
    step_at(10030U);
    CHECK_TRUE(balancing_cells_are_clean());

    step_at(10100U);

    CHECK_FALSE(balancing_cells_are_clean());
}

BMS_TEST(bal_040, "T-APP-BAL-040", "Temizlenme süresi dolmadan saat yeniden açılıp kapanırsa 30 ms baştan sayılır",
         "REQ-HW-015, K-29")
{
    start_balancing();
    balancing_step(&bq, PROT_CELL_OV, 100U);
    step_at(120U);
    balancing_step(&bq, PROT_CELL_OV, 121U);

    balancing_step(&bq, PROT_CELL_OV, 150U);
    CHECK_FALSE(balancing_cells_are_clean());
    balancing_step(&bq, PROT_CELL_OV, 151U);

    CHECK_TRUE(balancing_cells_are_clean());
}

BMS_TEST(bal_041, "T-APP-BAL-041", "Kesintisiz dengeleme 2 saatten 1 ms önce sürer",
         "REQ-PRT-008, K-29, KART_TESTLERI 78")
{
    start_balancing();

    step_at(7199999U);

    CHECK_TRUE(balancing_is_active());
    CHECK_FALSE(balancing_is_timed_out());
}

BMS_TEST(bal_042, "T-APP-BAL-042", "Kesintisiz dengeleme tam 2 saatte kapanır ve zaman aşımı bayrağı kurulur",
         "REQ-PRT-008, K-29, KART_TESTLERI 78")
{
    start_balancing();

    step_at(7200000U);

    CHECK_FALSE(balancing_is_active());
    CHECK_TRUE(balancing_is_timed_out());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_043, "T-APP-BAL-043", "2 saatlik süre ölçüm duraklamalarını da içerir (10 ms adımlı gerçek döngü)",
         "REQ-PRT-008, K-29")
{
    start_balancing();

    run_every(10U, 7199990U, 10U);
    CHECK_TRUE(balancing_is_active());
    step_at(7200000U);

    CHECK_TRUE(balancing_is_timed_out());
    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_044, "T-APP-BAL-044", "Zaman aşımından sonra ΔV büyük olsa da saat bir daha açılmaz",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    step_at(7200000U);

    run_every(7200100U, 7300000U, 100U);

    CHECK_FALSE(fake_pwm.on);
    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_045, "T-APP-BAL-045", "Arıza, geçersiz veri ya da bal 0 zaman aşımını silmez",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    step_at(7200000U);

    balancing_step(&bq, PROT_CELL_OV, 7200001U);
    bq.valid = false;
    step_at(7200002U);
    bq.valid = true;
    balancing_set_enabled(false);
    step_at(7200003U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_046, "T-APP-BAL-046", "bal 1 zaman aşımını siler, dengeleme yeni bir 2 saatlik süreyle döner",
         "REQ-PRT-008, K-29, KART_TESTLERI 78")
{
    start_balancing();
    step_at(7200000U);

    balancing_set_enabled(true);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(7300000U);
    CHECK_TRUE(fake_pwm.on);
    step_at(14499999U);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(14500000U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_047, "T-APP-BAL-047", "Arıza oturumu bitirir: 2 saat yeniden açılıştan sayılır",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    balancing_step(&bq, PROT_CELL_OV, 3600000U);
    step_at(3600001U);

    step_at(10800000U);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(10800001U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_048, "T-APP-BAL-048", "Geçersiz ölçüm oturumu bitirir: 2 saat yeniden açılıştan sayılır",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    bq.valid = false;
    step_at(3600000U);
    bq.valid = true;
    step_at(3600001U);

    step_at(10800000U);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(10800001U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_049, "T-APP-BAL-049", "bal 0 oturumu bitirir: 2 saat yeniden açılıştan sayılır",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    balancing_set_enabled(false);
    step_at(3600000U);
    balancing_set_enabled(true);
    step_at(3600001U);

    step_at(10800000U);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(10800001U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_050, "T-APP-BAL-050", "Gerilim kararıyla kapanma da oturumu bitirir, süre yeni açılıştan sayılır",
         "REQ-PRT-008, K-29")
{
    start_balancing();
    step_at(10000U);
    set_cells(3350U, 3350U);
    step_at(10050U);
    set_cells(3350U, 3370U);
    step_at(3600000U);

    step_at(10799999U);
    CHECK_FALSE(balancing_is_timed_out());
    step_at(10800000U);

    CHECK_TRUE(balancing_is_timed_out());
}

BMS_TEST(bal_051, "T-APP-BAL-051", "Zaman sayacı taşarken 10 s çalışma, 100 ms duraklama ve 30 ms temizlenme doğru ölçülür",
         "REQ-SW-025, K-28")
{
    set_cells(3350U, 3370U);
    step_at(UINT32_MAX - 10020U);

    step_at(UINT32_MAX - 20U);
    CHECK_FALSE(fake_pwm.on);
    set_cells(3350U, 3350U);
    step_at(8U);
    CHECK_TRUE(balancing_is_active());
    step_at(9U);

    CHECK_FALSE(balancing_is_active());
}

BMS_TEST(bal_052, "T-APP-BAL-052", "PWM açma hatasında saat çalışmaz ve sonraki turlarda yeniden denenir",
         "REQ-SW-010, REQ-SW-025")
{
    fake_pwm.on_status = BMS_ERR_STATE;
    set_cells(3350U, 3370U);
    step_at(0U);
    CHECK_FALSE(fake_pwm.on);
    fake_pwm.on_status = BMS_OK;

    step_at(1U);

    CHECK_TRUE(fake_pwm.on);
}

BMS_TEST(bal_053, "T-APP-BAL-053", "PWM durdurma hatasında durdurma sonraki turlarda yeniden denenir",
         "REQ-SW-010, REQ-HW-013")
{
    start_balancing();
    fake_pwm.off_status = BMS_ERR_STATE;
    balancing_set_enabled(false);
    step_at(1U);
    CHECK_TRUE(fake_pwm.on);
    fake_pwm.off_status = BMS_OK;

    step_at(2U);

    CHECK_FALSE(fake_pwm.on);
}

BMS_TEST(bal_054, "T-APP-BAL-054", "PWM durdurulamıyorsa saat hâlâ çalıştığı için hücre ölçümü temiz sayılmaz",
         "REQ-SW-010, REQ-HW-015")
{
    start_balancing();
    fake_pwm.off_status = BMS_ERR_STATE;
    balancing_set_enabled(false);

    run_every(1U, 100U, 1U);

    CHECK_TRUE(fake_pwm.on);
    CHECK_FALSE(balancing_cells_are_clean());
}
