/** @file test_est_input.c
 *
 * @brief meas_bq_t -> çekirdek girişi: birim ve işaret çevirme, bayat/geçersiz ölçüm, geçersiz adım sayacı.
 */

#include "est_helpers.h"

BMS_TEST(est_001, "T-APP-EST-001",
         "Adım süresi 100 ms ve kalıcı kayıt 352 bayttır",
         "K-29, K-30")
{
    CHECK_EQ_UINT(EST_PERIOD_MS, 100U);
    CHECK_EQ_UINT(EST_SAVE_BYTES, 352U);
}

BMS_TEST(est_002, "T-APP-EST-002",
         "Deşarj akımı (mA, eksi) çekirdeğe artı amper olarak verilir",
         "K-30, REQ-SW-012")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    step(false);

    CHECK_NEAR(bms_karta_giden_U.akim, 2.5, 1e-12);
}

BMS_TEST(est_003, "T-APP-EST-003",
         "Şarj akımı (mA, artı) çekirdeğe eksi amper olarak verilir",
         "K-30, REQ-SW-012")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(10000, 3300U);
    step(false);

    CHECK_NEAR(bms_karta_giden_U.akim, -10.0, 1e-12);
}

BMS_TEST(est_004, "T-APP-EST-004",
         "Sekiz hücre gerilimi mV'den V'a sırayla çevrilir",
         "K-30, REQ-SW-012")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    for (i = 0U; i < 8U; i++)
    {
        bq.cell_mv[i] = (uint16_t)(3201U + (i * 11U));
    }
    step(false);

    for (i = 0U; i < 8U; i++)
    {
        CHECK_NEAR(bms_karta_giden_U.hucre_gerilimi[i], (3201.0 + (i * 11.0)) / 1000.0, 1e-12);
    }
}

BMS_TEST(est_005, "T-APP-EST-005",
         "Sıcaklık hücre NTC'sinden (TS1) 0,1 °C'den °C'ye çevrilir, kart içi sıcaklık kullanılmaz",
         "K-30, REQ-SW-012")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.temp_dc[MEAS_TEMP_INT] = 700;
    bq.temp_dc[MEAS_TEMP_TS1] = -123;
    step(false);

    CHECK_NEAR(bms_karta_giden_U.sicaklik, -12.3, 1e-9);
}

BMS_TEST(est_006, "T-APP-EST-006",
         "Üç FET kapalıyken mosfet_kapali 1, biri açıkken 0 verilir ve her adımda güncellenir",
         "K-23, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);

    step(true);
    CHECK_NEAR(bms_karta_giden_U.mosfet_kapali, 1.0, 0.0);
    step(false);
    CHECK_NEAR(bms_karta_giden_U.mosfet_kapali, 0.0, 0.0);
}

BMS_TEST(est_007, "T-APP-EST-007",
         "Henüz BQ örneği yokken (bq NULL) akım, gerilim ve sıcaklık NaN verilir, adım geçersiz sayılır",
         "REQ-SW-010, REQ-SW-025")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    estimation_step(NULL, false, 100U, &out);

    CHECK_TRUE(isnan(bms_karta_giden_U.akim));
    CHECK_TRUE(isnan(bms_karta_giden_U.sicaklik));
    for (i = 0U; i < 8U; i++)
    {
        CHECK_TRUE(isnan(bms_karta_giden_U.hucre_gerilimi[i]));
    }
    CHECK_FALSE(out.valid);
    CHECK_TRUE((out.flags & EST_F_MEAS_INVALID) != 0U);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_008, "T-APP-EST-008",
         "valid = false örnekte bütün ölçümler NaN verilir ve adım geçersiz sayılır",
         "REQ-SW-025, REQ-PRT-012")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.valid = false;
    step(false);

    CHECK_TRUE(isnan(bms_karta_giden_U.akim));
    CHECK_TRUE(isnan(bms_karta_giden_U.sicaklik));
    for (i = 0U; i < 8U; i++)
    {
        CHECK_TRUE(isnan(bms_karta_giden_U.hucre_gerilimi[i]));
    }
    CHECK_FALSE(out.valid);
    CHECK_TRUE((out.flags & EST_F_MEAS_INVALID) != 0U);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_009, "T-APP-EST-009",
         "201 ms yaşındaki örnek bayat sayılır ve NaN verilir",
         "REQ-SW-025, K-30")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.time_ms = 1000U;
    estimation_step(&bq, false, 1201U, &out);

    CHECK_TRUE(isnan(bms_karta_giden_U.akim));
    CHECK_TRUE(isnan(bms_karta_giden_U.sicaklik));
    for (i = 0U; i < 8U; i++)
    {
        CHECK_TRUE(isnan(bms_karta_giden_U.hucre_gerilimi[i]));
    }
    CHECK_FALSE(out.valid);
    CHECK_TRUE((out.flags & EST_F_MEAS_INVALID) != 0U);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_010, "T-APP-EST-010",
         "Aynı anda alınmış örnek kullanılır",
         "REQ-SW-025, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.time_ms = 1000U;
    estimation_step(&bq, false, 1000U, &out);

    CHECK_TRUE(out.valid);
    CHECK_NEAR(bms_karta_giden_U.akim, 1.0, 1e-12);
    CHECK_EQ_UINT(out.fail_count, 0U);
}

BMS_TEST(est_011, "T-APP-EST-011",
         "199 ms yaşındaki örnek kullanılır",
         "REQ-SW-025, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.time_ms = 1000U;
    estimation_step(&bq, false, 1199U, &out);

    CHECK_TRUE(out.valid);
    CHECK_NEAR(bms_karta_giden_U.akim, 1.0, 1e-12);
    CHECK_EQ_UINT(out.fail_count, 0U);
}

BMS_TEST(est_012, "T-APP-EST-012",
         "Tam 200 ms yaşındaki örnek kullanılır",
         "REQ-SW-025, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.time_ms = 1000U;
    estimation_step(&bq, false, 1200U, &out);

    CHECK_TRUE(out.valid);
    CHECK_NEAR(bms_karta_giden_U.akim, 1.0, 1e-12);
    CHECK_EQ_UINT(out.fail_count, 0U);
}

BMS_TEST(est_013, "T-APP-EST-013",
         "Zaman sayacı taşarken (örnek taşmadan önce, adım sonra) yaş doğru hesaplanır",
         "REQ-SW-025, altyapı")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-1000, 3300U);
    bq.time_ms = 0xFFFFFFF0UL;

    estimation_step(&bq, false, 0x00000050UL, &out);
    CHECK_TRUE(out.valid);

    estimation_step(&bq, false, 0x000000C0UL, &out);
    CHECK_FALSE(out.valid);
}

BMS_TEST(est_014, "T-APP-EST-014",
         "Hücre gerilimi fiziksel sınır dışındaysa (0,9 V) adım geçersiz sayılır",
         "REQ-PRT-012, REQ-SW-025")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.cell_mv[4] = 900U;
    step(false);

    CHECK_FALSE(out.valid);
    CHECK_TRUE((out.flags & EST_F_MEAS_INVALID) != 0U);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_015, "T-APP-EST-015",
         "Akım fiziksel sınır dışındaysa (600 A) adım geçersiz sayılır",
         "REQ-PRT-012, REQ-SW-025")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-600000, 3300U);
    step(false);

    CHECK_FALSE(out.valid);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_016, "T-APP-EST-016",
         "Art arda geçersiz adımlar sayılır, tek geçerli adım sayacı sıfırlar",
         "REQ-SW-025, REQ-SW-017")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.valid = false;
    for (i = 1U; i <= 5U; i++)
    {
        step(false);
        CHECK_EQ_UINT(out.fail_count, i);
    }
    bq.valid = true;
    step(false);
    CHECK_EQ_UINT(out.fail_count, 0U);
    CHECK_TRUE(out.valid);
    bq.valid = false;
    step(false);
    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_017, "T-APP-EST-017",
         "Geçersiz adım sayacı 65535'te doyar, başa sarmaz",
         "REQ-SW-025")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    for (i = 0U; i < 65534U; i++)
    {
        estimation_step(NULL, false, i, &out);
    }
    CHECK_EQ_UINT(out.fail_count, 65534U);
    estimation_step(NULL, false, i, &out);
    CHECK_EQ_UINT(out.fail_count, 65535U);
    estimation_step(NULL, false, i, &out);
    CHECK_EQ_UINT(out.fail_count, 65535U);
}
