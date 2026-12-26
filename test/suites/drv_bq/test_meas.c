/** @file test_meas.c
 *
 * @brief Ölçüm ve durum okumaları: hücre, stack/PACK/LD gerilimi, akım, biriken yük, sıcaklık, alarm, safety ve PF;
 * ölçek, işaret, aralık sınırları ve hata yayılımı.
 *
 * PC'de sınanamayanlar (docs/KART_TESTLERI.md): 8 (akım işareti), 9 (hücre giriş listesi), 12, 13 (passed charge),
 * 14 (CC3 güncelleme periyodu), 15 (sıcaklıklar), 16 (PACK ve LD anlamlılığı), 18 (CC Gain kalibrasyonu).
 */

#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "bq_spy.h"
#include "fake_bq76952.h"

static bq76952_dev_t dev;

BMS_TEST_SETUP()
{
    memset(&dev, 0, sizeof(dev));
    dev_ready(&dev);
}

static void raw16(uint8_t reg, uint16_t value)
{
    fake_bq.reg_override[reg] = (int16_t)(value & 0xFFU);
    fake_bq.reg_override[reg + 1U] = (int16_t)(value >> 8);
}

static bms_status_t read_any(uint32_t which)
{
    static const uint8_t inputs[] = BOARD_AFE_CELL_INPUTS;
    bms_cell_mv_t cells[8];
    bms_pack_mv_t pack;
    bms_ma_t ma;
    bms_deci_degc_t t;
    int32_t q;
    uint32_t s;
    uint16_t alarm;
    bq76952_safety_t safety;
    bq76952_pf_t pf;

    switch (which)
    {
    case 0U:  return bq76952_read_cell_mv(&dev, 1U, &cells[0]);
    case 1U:  return bq76952_read_all_cells_mv(&dev, inputs, cells, 8U);
    case 2U:  return bq76952_read_stack_mv(&dev, &pack);
    case 3U:  return bq76952_read_pack_mv(&dev, &pack);
    case 4U:  return bq76952_read_ld_mv(&dev, &pack);
    case 5U:  return bq76952_read_current_ma(&dev, &ma);
    case 6U:  return bq76952_read_current_avg_ma(&dev, &ma);
    case 7U:  return bq76952_read_passed_charge(&dev, &q, &s);
    case 8U:  return bq76952_reset_passed_charge(&dev);
    case 9U:  return bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t);
    case 10U: return bq76952_read_alarm_status(&dev, &alarm);
    case 11U: return bq76952_clear_alarm(&dev, 0xFFFFU);
    case 12U: return bq76952_read_safety(&dev, &safety);
    default:  return bq76952_read_pf(&dev, &pf);
    }
}

BMS_TEST(bq_086, "T-DRV-BQ-086", "read_cell_mv her giriş (1-16) için 0x14 + 2*(n-1) adresinden o hücrenin değerini okur", "REQ-PRT-005, K-10")
{
    uint8_t n;

    for (n = 1U; n <= 16U; n++)
    {
        bms_cell_mv_t mv = 0U;

        fake_bq.cell_mv[n - 1U] = (int16_t)(3000 + n);
        spy_clear();
        CHECK_EQ_INT(bq76952_read_cell_mv(&dev, n, &mv), BMS_OK);
        CHECK_EQ_UINT(spy.log[0].reg, 0x14U + (2U * (n - 1U)));
        CHECK_EQ_UINT(mv, 3000U + n);
    }
}

BMS_TEST(bq_087, "T-DRV-BQ-087", "read_cell_mv: giriş 0 ve 17 ile NULL hedef BMS_ERR_PARAM verir, aktarım olmaz", "REQ-SW-010, REQ-SW-025")
{
    bms_cell_mv_t mv;

    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 0U, &mv), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 17U, &mv), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 1U, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_088, "T-DRV-BQ-088", "Hücre 0 mV ve 32767 mV olduğu gibi döner; koruma eşikleri 3650/2500 mV yuvarlanmaz", "REQ-PRT-005, K-10")
{
    static const int16_t values[] = { 0, 2499, 2500, 2501, 3649, 3650, 3651, 32767 };
    uint32_t i;

    for (i = 0U; i < (sizeof(values) / sizeof(values[0])); i++)
    {
        bms_cell_mv_t mv = 1U;

        fake_bq.cell_mv[0] = values[i];
        CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 1U, &mv), BMS_OK);
        CHECK_EQ_UINT(mv, (uint16_t)values[i]);
    }
}

BMS_TEST(bq_089, "T-DRV-BQ-089", "Negatif hücre değeri (-1 mV ve -32768) BMS_ERR_RANGE verir, sıfıra kırpılmaz", "REQ-PRT-012, K-10")
{
    bms_cell_mv_t mv = 1234U;

    fake_bq.cell_mv[0] = -1;
    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 1U, &mv), BMS_ERR_RANGE);
    fake_bq.cell_mv[0] = INT16_MIN;
    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 1U, &mv), BMS_ERR_RANGE);
    CHECK_EQ_UINT(mv, 1234U);
}

BMS_TEST(bq_090, "T-DRV-BQ-090", "Blok okuma 16 girişi tek aktarımda alır ve 8 hücreyi board listesi sırasıyla verir (8. hücre VC16)", "REQ-PRT-005, K-10")
{
    static const uint8_t inputs[] = BOARD_AFE_CELL_INPUTS;
    bms_cell_mv_t mv[8];
    uint32_t i;

    for (i = 0U; i < 7U; i++)
    {
        fake_bq.cell_mv[i] = (int16_t)(3100 + i);
    }
    fake_bq.cell_mv[15] = 3399;
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, inputs, mv, 8U), BMS_OK);
    CHECK_EQ_UINT(spy.count, 1U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x14U);
    CHECK_EQ_UINT(spy.log[0].len, 64U);
    for (i = 0U; i < 7U; i++)
    {
        CHECK_EQ_UINT(mv[i], 3100U + i);
    }
    CHECK_EQ_UINT(mv[7], 3399U);
}

BMS_TEST(bq_091, "T-DRV-BQ-091", "Blok okuma girişleri verilen sırayla döndürür (ters liste)", "K-10")
{
    static const uint8_t inputs[] = { 16U, 3U, 1U };
    bms_cell_mv_t mv[3];

    fake_bq.cell_mv[15] = 3016;
    fake_bq.cell_mv[2] = 3003;
    fake_bq.cell_mv[0] = 3001;
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, inputs, mv, 3U), BMS_OK);
    CHECK_EQ_UINT(mv[0], 3016U);
    CHECK_EQ_UINT(mv[1], 3003U);
    CHECK_EQ_UINT(mv[2], 3001U);
}

BMS_TEST(bq_092, "T-DRV-BQ-092", "Listede olmayan (kısa devre) girişlerdeki negatif değer okumayı bozmaz", "REQ-PRT-012, K-10")
{
    static const uint8_t inputs[] = BOARD_AFE_CELL_INPUTS;
    bms_cell_mv_t mv[8];
    uint32_t i;

    for (i = 7U; i < 15U; i++)
    {
        fake_bq.cell_mv[i] = -3;
    }
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, inputs, mv, 8U), BMS_OK);
}

BMS_TEST(bq_093, "T-DRV-BQ-093", "Listedeki herhangi bir girişte negatif değer blok okumayı BMS_ERR_RANGE ile düşürür", "REQ-PRT-012, K-10")
{
    static const uint8_t inputs[] = BOARD_AFE_CELL_INPUTS;
    bms_cell_mv_t mv[8];
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        fake_bq_set_all_cells(3300);
        fake_bq.cell_mv[inputs[i] - 1U] = -1;
        CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, inputs, mv, 8U), BMS_ERR_RANGE);
    }
}

BMS_TEST(bq_094, "T-DRV-BQ-094", "Blok okuma: NULL, sayı 0/17 ve listede 0 ya da 17 BMS_ERR_PARAM verir, aktarım olmaz", "REQ-SW-010, REQ-SW-025")
{
    static const uint8_t good[] = { 1U };
    static const uint8_t zero[] = { 1U, 0U };
    static const uint8_t high[] = { 1U, 17U };
    uint8_t many[17];
    bms_cell_mv_t mv[17];

    memset(many, 1, sizeof(many));
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, NULL, mv, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, good, NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, good, mv, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, many, mv, 17U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, zero, mv, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, high, mv, 2U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_095, "T-DRV-BQ-095", "Blok okuma 16 girişin tamamını kabul eder", "K-10")
{
    uint8_t inputs[16];
    bms_cell_mv_t mv[16];
    uint32_t i;

    for (i = 0U; i < 16U; i++)
    {
        inputs[i] = (uint8_t)(i + 1U);
        fake_bq.cell_mv[i] = (int16_t)(2000 + i);
    }
    CHECK_EQ_INT(bq76952_read_all_cells_mv(&dev, inputs, mv, 16U), BMS_OK);
    CHECK_EQ_UINT(mv[0], 2000U);
    CHECK_EQ_UINT(mv[15], 2015U);
}

BMS_TEST(bq_096, "T-DRV-BQ-096", "Stack, PACK ve LD gerilimi kendi adresinden (0x34/0x36/0x38) 10 mV ölçeğiyle mV olarak okunur", "K-10")
{
    bms_pack_mv_t mv = 0U;

    fake_bq.stack_mv = 26400;
    fake_bq.pack_mv = 20010;
    fake_bq.ld_mv = 120;
    CHECK_EQ_INT(bq76952_read_stack_mv(&dev, &mv), BMS_OK);
    CHECK_EQ_UINT(mv, 26400U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x34U);
    CHECK_EQ_INT(bq76952_read_pack_mv(&dev, &mv), BMS_OK);
    CHECK_EQ_UINT(mv, 20010U);
    CHECK_EQ_UINT(spy.log[1].reg, 0x36U);
    CHECK_EQ_INT(bq76952_read_ld_mv(&dev, &mv), BMS_OK);
    CHECK_EQ_UINT(mv, 120U);
    CHECK_EQ_UINT(spy.log[2].reg, 0x38U);
}

BMS_TEST(bq_097, "T-DRV-BQ-097", "Gerilim ham 6553 (65530 mV) kabul edilir, 6554 (65540 mV) BMS_ERR_RANGE verir", "REQ-SW-012, K-10")
{
    bms_pack_mv_t mv = 7U;

    raw16(0x34U, 6553U);
    CHECK_EQ_INT(bq76952_read_stack_mv(&dev, &mv), BMS_OK);
    CHECK_EQ_UINT(mv, 65530U);
    mv = 7U;
    raw16(0x34U, 6554U);
    CHECK_EQ_INT(bq76952_read_stack_mv(&dev, &mv), BMS_ERR_RANGE);
    CHECK_EQ_UINT(mv, 7U);
}

BMS_TEST(bq_098, "T-DRV-BQ-098", "Gerilim ham 0 kabul edilir, negatif ham değer BMS_ERR_RANGE verir", "REQ-PRT-012, K-10")
{
    bms_pack_mv_t mv = 7U;

    raw16(0x36U, 0U);
    CHECK_EQ_INT(bq76952_read_pack_mv(&dev, &mv), BMS_OK);
    CHECK_EQ_UINT(mv, 0U);
    raw16(0x36U, 0xFFFFU);
    CHECK_EQ_INT(bq76952_read_pack_mv(&dev, &mv), BMS_ERR_RANGE);
    CHECK_EQ_UINT(mv, 0U);
}

BMS_TEST(bq_099, "T-DRV-BQ-099", "Gerilim okumalarında NULL hedef BMS_ERR_PARAM verir", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_read_stack_mv(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_pack_mv(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_ld_mv(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_100, "T-DRV-BQ-100", "CC2 akımı 10 mA birimden mA'ya işaretiyle çevrilir (şarj +, deşarj -)", "REQ-PRT-006, K-10, KART_TESTLERI 8")
{
    static const int32_t values[] = { 0, 10, -10, 2500, -50000, -120000, 327670, -327680 };
    uint32_t i;

    for (i = 0U; i < (sizeof(values) / sizeof(values[0])); i++)
    {
        bms_ma_t ma = 1;

        fake_bq.current_ma = values[i];
        CHECK_EQ_INT(bq76952_read_current_ma(&dev, &ma), BMS_OK);
        CHECK_EQ_INT(ma, values[i]);
    }
}

BMS_TEST(bq_101, "T-DRV-BQ-101", "Akım 0x3A'dan okunur ve ham 500, 5000 mA eder", "REQ-PRT-006, K-10")
{
    bms_ma_t ma = 0;

    raw16(0x3AU, 500U);
    CHECK_EQ_INT(bq76952_read_current_ma(&dev, &ma), BMS_OK);
    CHECK_EQ_INT(ma, 5000);
    CHECK_EQ_UINT(spy.log[0].reg, 0x3AU);
}

BMS_TEST(bq_102, "T-DRV-BQ-102", "CC3 ortalama akımı DASTATUS5 (0x0075) bayt 20-21'den işaretli okunur", "REQ-PRT-006, K-10")
{
    bms_ma_t ma = 0;

    fake_bq.current_ma = 1000;
    fake_bq.current_avg_ma = -23450;
    CHECK_EQ_INT(bq76952_read_current_avg_ma(&dev, &ma), BMS_OK);
    CHECK_EQ_INT(ma, -23450);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(0x0075U), 1U);
}

BMS_TEST(bq_103, "T-DRV-BQ-103", "Akım okumalarında NULL hedef BMS_ERR_PARAM verir", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_read_current_ma(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_current_avg_ma(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_104, "T-DRV-BQ-104", "Biriken yük userAh x 10 mAh olarak işaretiyle, süre saniye olarak okunur; kesir kısmı kullanılmaz", "REQ-EST-002, K-10")
{
    int32_t mah = 0;
    uint32_t s = 0U;

    fake_bq.passq_userah = -123;
    fake_bq.passq_fraction = 0xFFFFFFFFU;
    fake_bq.passq_time_s = 4000000000U;
    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, &s), BMS_OK);
    CHECK_EQ_INT(mah, -1230);
    CHECK_EQ_UINT(s, 4000000000U);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(0x0076U), 1U);
}

BMS_TEST(bq_105, "T-DRV-BQ-105", "Biriken yük int32 mAh sınırındaki en büyük ve en küçük değer doğru çevrilir", "REQ-SW-012, K-10")
{
    int32_t mah = 0;
    uint32_t s = 0U;

    fake_bq.passq_userah = 214748364;
    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, &s), BMS_OK);
    CHECK_EQ_INT(mah, 2147483640);
    fake_bq.passq_userah = -214748364;
    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, &s), BMS_OK);
    CHECK_EQ_INT(mah, -2147483640);
}

BMS_TEST(bq_106, "T-DRV-BQ-106", "Biriken yük taşacaksa (sınır+1 ve INT32_MIN) BMS_ERR_RANGE döner, hedefler değişmez", "REQ-SW-012, REQ-SW-025")
{
    static const int32_t values[] = { 214748365, -214748365, INT32_MAX, INT32_MIN };
    uint32_t i;

    for (i = 0U; i < (sizeof(values) / sizeof(values[0])); i++)
    {
        int32_t mah = 5;
        uint32_t s = 6U;

        fake_bq.passq_userah = values[i];
        CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, &s), BMS_ERR_RANGE);
        CHECK_EQ_INT(mah, 5);
        CHECK_EQ_UINT(s, 6U);
    }
}

BMS_TEST(bq_107, "T-DRV-BQ-107", "read_passed_charge: hedeflerden biri NULL ise BMS_ERR_PARAM", "REQ-SW-010")
{
    int32_t mah;
    uint32_t s;

    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, NULL, &s), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_108, "T-DRV-BQ-108", "reset_passed_charge RESET_PASSQ (0x0082) gönderir ve biriken yük sıfırlanır", "K-10")
{
    int32_t mah = 1;
    uint32_t s = 1U;

    fake_bq.passq_userah = 500;
    fake_bq.passq_time_s = 100U;
    CHECK_EQ_INT(bq76952_reset_passed_charge(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(0x0082U), 1U);
    CHECK_EQ_INT(bq76952_read_passed_charge(&dev, &mah, &s), BMS_OK);
    CHECK_EQ_INT(mah, 0);
    CHECK_EQ_UINT(s, 0U);
}

BMS_TEST(bq_109, "T-DRV-BQ-109", "Sıcaklık sensörleri INT/TS1/TS2/TS3 ayrı adreslerden (0x68/0x70/0x72/0x74) okunur", "REQ-PRT-007, K-10")
{
    static const bq76952_temp_t sensor[] = { BQ76952_TEMP_INT, BQ76952_TEMP_TS1, BQ76952_TEMP_TS2, BQ76952_TEMP_TS3 };
    static const uint8_t regs[] = { 0x68U, 0x70U, 0x72U, 0x74U };
    static const int16_t values[] = { 311, -123, 0, 599 };
    uint32_t i;

    for (i = 0U; i < 4U; i++)
    {
        fake_bq.temp_dc[i] = values[i];
    }
    for (i = 0U; i < 4U; i++)
    {
        bms_deci_degc_t t = 1;

        spy_clear();
        CHECK_EQ_INT(bq76952_read_temp(&dev, sensor[i], &t), BMS_OK);
        CHECK_EQ_UINT(spy.log[0].reg, regs[i]);
        CHECK_EQ_INT(t, values[i]);
    }
}

BMS_TEST(bq_110, "T-DRV-BQ-110", "Sıcaklık 0,1 K'den 2731 çıkarılarak 0,1 °C'ye çevrilir (ham 2731 = 0, ham 0 = -273,1 °C)", "REQ-PRT-007, K-10")
{
    bms_deci_degc_t t = 5;

    raw16(0x70U, 2731U);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t), BMS_OK);
    CHECK_EQ_INT(t, 0);
    raw16(0x70U, 3181U);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t), BMS_OK);
    CHECK_EQ_INT(t, 450);
    raw16(0x70U, 0U);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t), BMS_OK);
    CHECK_EQ_INT(t, -2731);
}

BMS_TEST(bq_111, "T-DRV-BQ-111", "int16 alt sınırına düşen dönüşüm: ham -30037 kabul, -30038 BMS_ERR_RANGE", "REQ-SW-012, REQ-SW-025")
{
    bms_deci_degc_t t = 5;

    raw16(0x70U, (uint16_t)(int16_t)-30037);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t), BMS_OK);
    CHECK_EQ_INT(t, -32768);
    t = 5;
    raw16(0x70U, (uint16_t)(int16_t)-30038);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &t), BMS_ERR_RANGE);
    CHECK_EQ_INT(t, 5);
}

BMS_TEST(bq_112, "T-DRV-BQ-112", "read_temp: tanımsız sensör ve NULL hedef BMS_ERR_PARAM verir, aktarım olmaz", "REQ-SW-010")
{
    bms_deci_degc_t t;

    CHECK_EQ_INT(bq76952_read_temp(&dev, (bq76952_temp_t)4, &t), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_temp(&dev, BQ76952_TEMP_TS1, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_113, "T-DRV-BQ-113", "Alarm Status 0x62'den küçük uçtan okunur", "K-11, K-28")
{
    uint16_t status = 0U;

    fake_bq.alarm_status = 0xE234U;
    CHECK_EQ_INT(bq76952_read_alarm_status(&dev, &status), BMS_OK);
    CHECK_EQ_UINT(status, 0xE234U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x62U);
}

BMS_TEST(bq_114, "T-DRV-BQ-114", "clear_alarm yalnız verilen bitleri temizler, diğerleri kalır", "K-11")
{
    fake_bq.alarm_status = 0xE001U;
    CHECK_EQ_INT(bq76952_clear_alarm(&dev, 0x4000U), BMS_OK);
    CHECK_EQ_UINT(fake_bq.alarm_status, 0xA001U);
    CHECK_EQ_INT(bq76952_clear_alarm(&dev, 0x0001U), BMS_OK);
    CHECK_EQ_UINT(fake_bq.alarm_status, 0xA000U);
}

BMS_TEST(bq_115, "T-DRV-BQ-115", "Safety Alert/Status A-C 0x02'den tek aktarımda doğru alanlara dağıtılır", "K-11, K-28")
{
    bq76952_safety_t s;

    fake_bq.safety_alert_a = 0x11U;
    fake_bq.safety_status_a = 0x22U;
    fake_bq.safety_alert_b = 0x33U;
    fake_bq.safety_status_b = 0x44U;
    fake_bq.safety_alert_c = 0x55U;
    fake_bq.safety_status_c = 0x66U;
    CHECK_EQ_INT(bq76952_read_safety(&dev, &s), BMS_OK);
    CHECK_EQ_UINT(s.alert_a, 0x11U);
    CHECK_EQ_UINT(s.status_a, 0x22U);
    CHECK_EQ_UINT(s.alert_b, 0x33U);
    CHECK_EQ_UINT(s.status_b, 0x44U);
    CHECK_EQ_UINT(s.alert_c, 0x55U);
    CHECK_EQ_UINT(s.status_c, 0x66U);
    CHECK_EQ_UINT(spy.count, 1U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x02U);
}

BMS_TEST(bq_116, "T-DRV-BQ-116", "PF Alert/Status A-D 0x0A'dan tek aktarımda doğru alanlara dağıtılır", "K-11")
{
    bq76952_pf_t pf;
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        fake_bq.pf[i] = (uint8_t)(0x81U + i);
    }
    CHECK_EQ_INT(bq76952_read_pf(&dev, &pf), BMS_OK);
    CHECK_EQ_UINT(pf.alert_a, 0x81U);
    CHECK_EQ_UINT(pf.status_a, 0x82U);
    CHECK_EQ_UINT(pf.alert_b, 0x83U);
    CHECK_EQ_UINT(pf.status_b, 0x84U);
    CHECK_EQ_UINT(pf.alert_c, 0x85U);
    CHECK_EQ_UINT(pf.status_c, 0x86U);
    CHECK_EQ_UINT(pf.alert_d, 0x87U);
    CHECK_EQ_UINT(pf.status_d, 0x88U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x0AU);
}

BMS_TEST(bq_117, "T-DRV-BQ-117", "Alarm, safety ve PF okumalarında NULL hedef BMS_ERR_PARAM verir", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_read_alarm_status(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_safety(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_read_pf(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_118, "T-DRV-BQ-118", "Bütün okuma/komut fonksiyonları I2C hatasını aynı kodla çağırana iletir", "REQ-SW-010, REQ-SW-017")
{
    static const bms_status_t codes[] = { BMS_ERR_TIMEOUT, BMS_ERR_COMM, BMS_ERR_BUSY };
    uint32_t c;
    uint32_t i;

    for (c = 0U; c < 3U; c++)
    {
        fake_bq.stuck = true;
        fake_bq.fail_status = codes[c];
        for (i = 0U; i < 14U; i++)
        {
            CHECK_EQ_INT(read_any(i), codes[c]);
        }
    }
}

BMS_TEST(bq_119, "T-DRV-BQ-119", "CRC bozuk gelen her okuma fonksiyonu BMS_ERR_CRC döner", "REQ-SW-017")
{
    uint32_t i;

    for (i = 0U; i < 14U; i++)
    {
        if ((i == 8U) || (i == 11U))
        {
            continue;
        }
        fake_bq.corrupt_read_crc_count = 1U;
        CHECK_EQ_INT(read_any(i), BMS_ERR_CRC);
    }
}
