/** @file test_est_output.c
 *
 * @brief Çıkışın (est_out_t) doldurulması, varsayılanlar, Coulomb sayımının yönü ve dengelemede ölçülen örnek.
 * Çekirdeğin EKF/SoH algoritması burada sınanmaz. Kartta sınanacak: KART_TESTLERI 63, 64, 65.
 */

#include "est_helpers.h"

BMS_TEST(est_018, "T-APP-EST-018",
         "init çağrılmadan adım: çıkış sıfır, valid false, yalnız zaman damgası yazılır",
         "REQ-SW-010, REQ-SW-026")
{
    est_out_t expected;

    memset(&out, 0xA5, sizeof(out));
    memset(&expected, 0, sizeof(expected));
    expected.time_ms = 4321U;
    make_bq(0, 3300U);

    estimation_step(&bq, false, 4321U, &out);

    CHECK_MEM_EQ(&out, &expected, sizeof(out));
}

BMS_TEST(est_019, "T-APP-EST-019",
         "out NULL ise adım hiçbir şey yapmaz (çekirdek ilerlemez, giriş değişmez)",
         "REQ-SW-010")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);

    estimation_step(&bq, false, 100U, NULL);

    CHECK_NEAR(bms_karta_giden_U.akim, 0.0, 0.0);
    CHECK_FALSE(bms_karta_giden_DW.b_not_empty);
}

BMS_TEST(est_020, "T-APP-EST-020",
         "Çıkış yapısı çağıranın verdiği adım zamanını taşır",
         "REQ-SW-019, altyapı")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.time_ms = 987654U;

    estimation_step(&bq, false, 987700U, &out);

    CHECK_EQ_UINT(out.time_ms, 987700U);
}

BMS_TEST(est_021, "T-APP-EST-021",
         "Kayıtsız açılışta SoH 1, kapasite 2,5 Ah, ofset 0, R0 oranı 1, SoC %95 varsayılanıdır",
         "REQ-EST-001, K-29")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);

    CHECK_NEAR(out.soc, 0.95, 0.001);
    CHECK_NEAR(out.soh, 1.0, 1e-6);
    CHECK_NEAR(out.soh_min, 1.0, 1e-6);
    CHECK_NEAR(out.r0_ratio, 1.0, 1e-6);
    CHECK_EQ_INT(out.offset_ma, 0);
    CHECK_NEAR(out.remaining_ah, 0.95 * 2.5, 0.01);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_NEAR(out.cell_soc[i], 0.95, 0.001);
        CHECK_NEAR(out.cell_soh[i], 1.0, 1e-6);
    }
    CHECK_EQ_UINT(out.weakest_cell, 0U);
}

BMS_TEST(est_022, "T-APP-EST-022",
         "Çıkış alanları çekirdeğin çıkış vektöründen doğru sırayla kopyalanır",
         "REQ-EST-001, K-30")
{
    const float *y = bms_karta_giden_Y.cikislar;
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    steps(5U, false);

    CHECK_NEAR(out.soc, y[0], 0.0);
    CHECK_NEAR(out.soh, y[9], 0.0);
    CHECK_NEAR(out.r0_ratio, y[19], 0.0);
    CHECK_NEAR(out.remaining_ah, y[20], 0.0);
    CHECK_NEAR(out.remaining_cycles, y[21], 0.0);
    CHECK_NEAR(out.soc_sigma, y[22], 0.0);
    CHECK_EQ_UINT(out.flags, (uint8_t)y[23]);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_NEAR(out.cell_soc[i], y[1U + i], 0.0);
        CHECK_NEAR(out.cell_soh[i], y[10U + i] / 2.5f, 1e-7);
    }
}

BMS_TEST(est_023, "T-APP-EST-023",
         "Hücre SoC'leri farklıyken soc_min, soc_max ve ortalama SoC doğru bulunur",
         "REQ-EST-001, REQ-EST-002")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;
    const float soc[8] = { 0.50f, 0.61f, 0.42f, 0.73f, 0.55f, 0.88f, 0.66f, 0.47f };

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, soc[i]);
    }
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_NEAR(out.soc_min, 0.42, 0.001);
    CHECK_NEAR(out.soc_max, 0.88, 0.001);
    CHECK_NEAR(out.soc, 4.82 / 8.0, 0.001);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_NEAR(out.cell_soc[i], soc[i], 0.001);
    }
}

BMS_TEST(est_024, "T-APP-EST-024",
         "En düşük kapasiteli ilk hücre (indeks 0) weakest_cell ve soh_min olarak bildirilir",
         "REQ-EST-003")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_CAPACITY + 0U, 2.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_UINT(out.weakest_cell, 0U);
    CHECK_NEAR(out.soh_min, 0.8, 0.001);
    CHECK_NEAR(out.cell_soh[0], 0.8, 0.001);
}

BMS_TEST(est_025, "T-APP-EST-025",
         "En düşük kapasiteli ortadaki hücre (indeks 5) weakest_cell ve soh_min olarak bildirilir",
         "REQ-EST-003")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_CAPACITY + 5U, 2.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_UINT(out.weakest_cell, 5U);
    CHECK_NEAR(out.soh_min, 0.8, 0.001);
    CHECK_NEAR(out.cell_soh[5], 0.8, 0.001);
}

BMS_TEST(est_026, "T-APP-EST-026",
         "En düşük kapasiteli son hücre (indeks 7) weakest_cell ve soh_min olarak bildirilir",
         "REQ-EST-003")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_CAPACITY + 7U, 2.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_UINT(out.weakest_cell, 7U);
    CHECK_NEAR(out.soh_min, 0.8, 0.001);
    CHECK_NEAR(out.cell_soh[7], 0.8, 0.001);
}

BMS_TEST(est_027, "T-APP-EST-027",
         "İki hücre eşit derecede zayıfsa küçük indeksli olan bildirilir",
         "REQ-EST-003, altyapı")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_CAPACITY + 2U, 2.0f);
    set_float(rec, REC_CAPACITY + 6U, 2.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_UINT(out.weakest_cell, 2U);
}

BMS_TEST(est_028, "T-APP-EST-028",
         "Çekirdek ofseti +200 mA (deşarj yönünde 0,2 A) ise offset_ma -200 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, 0.2f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, -200);
}

BMS_TEST(est_029, "T-APP-EST-029",
         "Çekirdek ofseti -200 mA (şarj yönünde 0,2 A) ise offset_ma 200 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, -0.2f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 200);
}

BMS_TEST(est_030, "T-APP-EST-030",
         "Çekirdek ofseti sınır içinde 999 A ise offset_ma 999000 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, -999.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 999000);
}

BMS_TEST(est_031, "T-APP-EST-031",
         "Çekirdek ofseti 1000 A sınırında ise offset_ma 0 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, -1000.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 0);
}

BMS_TEST(est_032, "T-APP-EST-032",
         "Çekirdek ofseti -1000 A sınırında ise offset_ma 0 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, 1000.0f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 0);
}

BMS_TEST(est_033, "T-APP-EST-033",
         "Çekirdek ofseti NaN ise offset_ma 0 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, NAN);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 0);
}

BMS_TEST(est_034, "T-APP-EST-034",
         "Çekirdek ofseti sonsuz ise offset_ma 0 olarak verilir (işaret şarj +)",
         "REQ-SW-013, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_OFFSET, INFINITY);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_EQ_INT(out.offset_ma, 0);
}

BMS_TEST(est_035, "T-APP-EST-035",
         "360 s 2,5 A deşarjda (kart tüketimi 50 mA dahil) SoC yaklaşık 10,2 puan azalır",
         "REQ-EST-002, K-30")
{
    float first;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    first = out.soc;
    steps(3600U, false);

    CHECK_NEAR(first - out.soc, 0.102, 0.002);
}

BMS_TEST(est_036, "T-APP-EST-036",
         "360 s 2,5 A şarjda SoC yaklaşık 9,8 puan artar",
         "REQ-EST-002, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;
    float first;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.50f);
    }
    seal(rec);
    boot_from(rec);
    bq.current_ma = 2500;
    step(false);
    first = out.soc;
    steps(3600U, false);

    CHECK_NEAR(out.soc - first, 0.098, 0.002);
}

BMS_TEST(est_037, "T-APP-EST-037",
         "FET'ler açık ve ölçülen akım 0 iken yalnız 50 mA kart tüketimi sayılır",
         "K-30, REQ-EST-002")
{
    float first;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    first = out.soc;
    steps(3600U, false);

    CHECK_NEAR(first - out.soc, 0.002, 0.0002);
}

BMS_TEST(est_038, "T-APP-EST-038",
         "Ölçüm bayatlayınca son geçerli akımla saymaya devam edilir",
         "REQ-SW-025, K-30")
{
    uint32_t i;
    float first;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    first = out.soc;
    for (i = 0U; i < 3600U; i++)
    {
        estimation_step(NULL, false, now_ms + i, &out);
    }

    CHECK_NEAR(first - out.soc, 0.102, 0.002);
}

BMS_TEST(est_039, "T-APP-EST-039",
         "Dengelemede ölçülen örnekte hücre gerilimlerinin hepsi NaN, akım ve sıcaklık gerçek verilir",
         "REQ-EST-001, K-29, K-30")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    step(false);

    CHECK_NEAR(bms_karta_giden_U.akim, 2.5, 1e-12);
    CHECK_NEAR(bms_karta_giden_U.sicaklik, 25.0, 1e-9);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_TRUE(isnan(bms_karta_giden_U.hucre_gerilimi[i]));
    }
}

BMS_TEST(est_040, "T-APP-EST-040",
         "Dengelemede ölçülen örnek geçerli sayılır: MEAS_INVALID ve gerilim düzeltmesi bayrağı kurulmaz",
         "REQ-EST-001, K-29, K-30")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    for (i = 0U; i < 600U; i++)
    {
        step(false);
        CHECK_TRUE(out.valid);
        CHECK_EQ_UINT(out.flags & (EST_F_MEAS_INVALID | EST_F_VOLTAGE_USED), 0U);
    }
    CHECK_EQ_UINT(out.fail_count, 0U);
}

BMS_TEST(est_041, "T-APP-EST-041",
         "Dengeleme duraklamasındaki temiz örnekte hücre gerilimleri yeniden verilir",
         "REQ-EST-001, K-29, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    bq.measured_while_balancing = false;
    step(false);

    CHECK_NEAR(bms_karta_giden_U.hucre_gerilimi[0], 3.3, 1e-12);
    CHECK_NEAR(bms_karta_giden_U.hucre_gerilimi[7], 3.3, 1e-12);
}

BMS_TEST(est_042, "T-APP-EST-042",
         "Dengeleme bayrağı geçersiz örneği geçerli yapmaz",
         "REQ-SW-025, K-29")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    bq.valid = false;
    step(false);

    CHECK_FALSE(out.valid);
    CHECK_TRUE(isnan(bms_karta_giden_U.akim));
}
