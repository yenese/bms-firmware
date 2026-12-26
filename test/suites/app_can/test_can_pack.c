/** @file test_can_pack.c
 *
 * @brief can_msg paketleme: DBC yerleşimi, little-endian alanlar, işaret, ölçek, doyma, sıcaklık ofseti, SoC/SoH
 * yüzdesi ve tazeliği.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 57, 58, 61, 62, 68, 69, 70, 71, 75, 81.
 */

#include <math.h>
#include <string.h>

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
}

BMS_TEST(can_041, "T-APP-CAN-041", "0x100'ün sekiz baytı DBC yerleşimiyle birebir üretilir (BOTH, 26,4 V, 12,34 A deşarj, %76, %98)",
         "REQ-COM-004, Şartname §4.2")
{
    static const uint8_t expected[8] = { 5U, 0x20U, 0x67U, 0xD2U, 0x04U, 76U, 98U, 0x0BU };

    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    stubs.balancing_active = true;
    bq.current_ma = -12340;
    est.soc = 0.76f;
    est.soh = 0.98f;
    step(T0);

    CHECK_MEM_EQ(last(0x100U)->data, expected, 8U);
}

BMS_TEST(can_042, "T-APP-CAN-042", "0x100 paket akımı: 9 mA deşarj 10 mA çözünürlüğün altında kalır, 0 gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -9;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 0);
}

BMS_TEST(can_043, "T-APP-CAN-043", "0x100 paket akımı: 10 mA deşarj +1 gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -10;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 1);
}

BMS_TEST(can_044, "T-APP-CAN-044", "0x100 paket akımı: 10 mA şarj -1 gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = 10;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -1);
}

BMS_TEST(can_045, "T-APP-CAN-045", "0x100 paket akımı: 15 mA şarj sıfıra doğru kesilerek -1 gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = 15;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -1);
}

BMS_TEST(can_046, "T-APP-CAN-046", "0x100 paket akımı: 50 A şarj CAN'de -5000 (eksi) gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = 50000;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -5000);
}

BMS_TEST(can_047, "T-APP-CAN-047", "0x100 paket akımı: 50 A deşarj CAN'de +5000 (artı) gönderilir",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -50000;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 5000);
}

BMS_TEST(can_048, "T-APP-CAN-048", "0x100 paket akımı: 327,67 A deşarj int16 üst sınırına tam sığar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -327670;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 32767);
}

BMS_TEST(can_049, "T-APP-CAN-049", "0x100 paket akımı: 327,68 A deşarj 32767'de doyar, işaret değiştirmez",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -327680;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 32767);
}

BMS_TEST(can_050, "T-APP-CAN-050", "0x100 paket akımı: 1000 A deşarj 32767'de doyar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = -1000000;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 32767);
}

BMS_TEST(can_051, "T-APP-CAN-051", "0x100 paket akımı: 327,68 A şarj int16 alt sınırına tam sığar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = 327680;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -32768);
}

BMS_TEST(can_052, "T-APP-CAN-052", "0x100 paket akımı: 327,69 A şarj -32768'de doyar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = 327690;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -32768);
}

BMS_TEST(can_053, "T-APP-CAN-053", "0x100 paket akımı: En küçük int32 akımda taşma olmaz, 32767'de doyar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = INT32_MIN;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), 32767);
}

BMS_TEST(can_054, "T-APP-CAN-054", "0x100 paket akımı: En büyük int32 akımda taşma olmaz, -32768'de doyar",
         "K-25, Şartname §4.2")
{
    bq.current_ma = INT32_MAX;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x100U), 3U), -32768);
}

BMS_TEST(can_055, "T-APP-CAN-055", "0x101 INA akımı (ortalama): 99 mA deşarj 0 gönderilir",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = -99;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 0);
}

BMS_TEST(can_056, "T-APP-CAN-056", "0x101 INA akımı (ortalama): 100 mA deşarj +1 gönderilir",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = -100;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 1);
}

BMS_TEST(can_057, "T-APP-CAN-057", "0x101 INA akımı (ortalama): 84,3 A deşarj +843 gönderilir",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = -84300;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 843);
}

BMS_TEST(can_058, "T-APP-CAN-058", "0x101 INA akımı (ortalama): 100 mA şarj yönlü değer -1 gönderilir",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = 100;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), -1);
}

BMS_TEST(can_059, "T-APP-CAN-059", "0x101 INA akımı (ortalama): 3276,7 A tam üst sınır",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = -3276700;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 32767);
}

BMS_TEST(can_060, "T-APP-CAN-060", "0x101 INA akımı (ortalama): Üst sınır aşılınca 32767'de doyar",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = -3276800;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 32767);
}

BMS_TEST(can_061, "T-APP-CAN-061", "0x101 INA akımı (ortalama): Alt sınır aşılınca -32768'de doyar",
         "K-25, K-29, Şartname §4.2")
{
    adc.current_avg_ma = 3276900;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), -32768);
}

BMS_TEST(can_062, "T-APP-CAN-062", "0x101 akım alanı ham örnekten değil 16 örneklik ortalamadan alınır",
         "K-29")
{
    adc.current_ma = -50000;
    adc.current_avg_ma = -20000;
    step(T0);

    CHECK_EQ_INT((int16_t)le16(last(0x101U), 4U), 200);
}

BMS_TEST(can_063, "T-APP-CAN-063", "0x101 PACK_N 0 mV, 200 mV/LSB ile 0 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 0U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 0U);
}

BMS_TEST(can_064, "T-APP-CAN-064", "0x101 PACK_N 199 mV, 200 mV/LSB ile 0 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 199U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 0U);
}

BMS_TEST(can_065, "T-APP-CAN-065", "0x101 PACK_N 200 mV, 200 mV/LSB ile 1 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 200U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 1U);
}

BMS_TEST(can_066, "T-APP-CAN-066", "0x101 PACK_N 399 mV, 200 mV/LSB ile 1 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 399U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 1U);
}

BMS_TEST(can_067, "T-APP-CAN-067", "0x101 PACK_N 26400 mV, 200 mV/LSB ile 132 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 26400U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 132U);
}

BMS_TEST(can_068, "T-APP-CAN-068", "0x101 PACK_N 51000 mV, 200 mV/LSB ile 255 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 51000U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 255U);
}

BMS_TEST(can_069, "T-APP-CAN-069", "0x101 PACK_N 51199 mV, 200 mV/LSB ile 255 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 51199U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 255U);
}

BMS_TEST(can_070, "T-APP-CAN-070", "0x101 PACK_N 51200 mV, 200 mV/LSB ile 255 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 51200U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 255U);
}

BMS_TEST(can_071, "T-APP-CAN-071", "0x101 PACK_N 65535 mV, 200 mV/LSB ile 255 gönderilir",
         "Şartname §4.2")
{
    adc.pack_n_mv = 65535U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[6], 255U);
}

BMS_TEST(can_072, "T-APP-CAN-072", "0x101 bayt 7 mandal silme deneme sayısını (0) taşır",
         "Şartname §4.2")
{
    stubs.latch_reset_count = 0U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[7], 0U);
}

BMS_TEST(can_073, "T-APP-CAN-073", "0x101 bayt 7 mandal silme deneme sayısını (3) taşır",
         "Şartname §4.2")
{
    stubs.latch_reset_count = 3U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[7], 3U);
}

BMS_TEST(can_074, "T-APP-CAN-074", "0x101 bayt 7 mandal silme deneme sayısını (255) taşır",
         "Şartname §4.2")
{
    stubs.latch_reset_count = 255U;
    step(T0);

    CHECK_EQ_UINT(last(0x101U)->data[7], 255U);
}

BMS_TEST(can_075, "T-APP-CAN-075", "0x101'in sekiz baytı DBC yerleşimiyle birebir üretilir",
         "REQ-COM-002, Şartname §4.2")
{
    static const uint8_t expected[8] = { 0x08U, 0x20U, 0x05U, 0x00U, 0x4BU, 0x03U, 0x83U, 0x02U };

    faults = PROT_I2T | PROT_CHG_TIMEOUT;
    bq.cell_mv[0] = 3600U;
    bq.temp_dc[MEAS_TEMP_TS1] = 420;
    adc.current_avg_ma = -84300;
    adc.pack_n_mv = 26399U;
    stubs.latch_reset_count = 2U;
    step(T0);

    CHECK_MEM_EQ(last(0x101U)->data, expected, 8U);
}

BMS_TEST(can_076, "T-APP-CAN-076", "0x102 hücre 1-4'ü, 0x103 hücre 5-8'i little-endian mV olarak taşır",
         "REQ-COM-004, Şartname §4.2")
{
    static const uint8_t low[8]  = { 0xE9U, 0x03U, 0xD2U, 0x07U, 0xBBU, 0x0BU, 0xA4U, 0x0FU };
    static const uint8_t high[8] = { 0x8DU, 0x13U, 0x76U, 0x17U, 0x5FU, 0x1BU, 0xFFU, 0xFFU };
    static const uint16_t cells[8] = { 1001U, 2002U, 3003U, 4004U, 5005U, 6006U, 7007U, 65535U };
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        bq.cell_mv[i] = cells[i];
    }
    step(T0);

    CHECK_MEM_EQ(last(0x102U)->data, low, 8U);
    CHECK_MEM_EQ(last(0x103U)->data, high, 8U);
}

BMS_TEST(can_077, "T-APP-CAN-077", "0x104'ün sekiz baytı DBC yerleşimiyle üretilir (NTC1, NTC2, NTC3, iç sıcaklık, Vmax, Vmin)",
         "REQ-COM-004, Şartname §4.2")
{
    static const uint8_t expected[8] = { 65U, 70U, 30U, 85U, 0x16U, 0x0DU, 0xB2U, 0x0CU };

    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.ntc_dc[MEAS_NTC_TS2] = 300;
    bq.ntc_dc[MEAS_NTC_TS3] = -100;
    bq.temp_dc[MEAS_TEMP_INT] = 450;
    bq.cell_mv[3] = 3350U;
    bq.cell_mv[6] = 3250U;
    step(T0);

    CHECK_MEM_EQ(last(0x104U)->data, expected, 8U);
}

BMS_TEST(can_078, "T-APP-CAN-078", "0x104 sıcaklık +40 ofsetiyle kodlanır: 0 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 0;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 40U);
}

BMS_TEST(can_079, "T-APP-CAN-079", "0x104 sıcaklık +40 ofsetiyle kodlanır: +25 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 65U);
}

BMS_TEST(can_080, "T-APP-CAN-080", "0x104 sıcaklık +40 ofsetiyle kodlanır: +25,4 °C aşağı yuvarlanır",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 254;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 65U);
}

BMS_TEST(can_081, "T-APP-CAN-081", "0x104 sıcaklık +40 ofsetiyle kodlanır: +25,5 °C yukarı yuvarlanır",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 255;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 66U);
}

BMS_TEST(can_082, "T-APP-CAN-082", "0x104 sıcaklık +40 ofsetiyle kodlanır: -0,5 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -5;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 40U);
}

BMS_TEST(can_083, "T-APP-CAN-083", "0x104 sıcaklık +40 ofsetiyle kodlanır: -0,6 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -6;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 39U);
}

BMS_TEST(can_084, "T-APP-CAN-084", "0x104 sıcaklık +40 ofsetiyle kodlanır: -30 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -300;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 10U);
}

BMS_TEST(can_085, "T-APP-CAN-085", "0x104 sıcaklık +40 ofsetiyle kodlanır: -40 °C alt uç",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -400;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 0U);
}

BMS_TEST(can_086, "T-APP-CAN-086", "0x104 sıcaklık +40 ofsetiyle kodlanır: -50 °C 0'da doyar",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -500;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 0U);
}

BMS_TEST(can_087, "T-APP-CAN-087", "0x104 sıcaklık +40 ofsetiyle kodlanır: +100 °C",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 1000;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 140U);
}

BMS_TEST(can_088, "T-APP-CAN-088", "0x104 sıcaklık +40 ofsetiyle kodlanır: +215 °C üst uç",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 2150;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 255U);
}

BMS_TEST(can_089, "T-APP-CAN-089", "0x104 sıcaklık +40 ofsetiyle kodlanır: +215,5 °C 255'te doyar",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 2155;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 255U);
}

BMS_TEST(can_090, "T-APP-CAN-090", "0x104 sıcaklık +40 ofsetiyle kodlanır: en büyük int16 255'te doyar",
         "Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 32767;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 255U);
}

BMS_TEST(can_091, "T-APP-CAN-091", "Takılı olmayan NTC2 ve NTC3 0 (-40 °C) gönderilir, NTC1 ve iç sıcaklık etkilenmez",
         "Şartname §4.2")
{
    bq.ntc_dc[MEAS_NTC_TS2] = MEAS_NTC_NONE;
    bq.ntc_dc[MEAS_NTC_TS3] = MEAS_NTC_NONE;
    step(T0);

    CHECK_EQ_UINT(last(0x104U)->data[0], 65U);
    CHECK_EQ_UINT(last(0x104U)->data[1], 0U);
    CHECK_EQ_UINT(last(0x104U)->data[2], 0U);
    CHECK_EQ_UINT(last(0x104U)->data[3], 65U);
}

BMS_TEST(can_092, "T-APP-CAN-092", "BQ ölçümü geçersizken 0x104'ün dört sıcaklığı 0 gönderilir",
         "REQ-PRT-012, REQ-SW-025")
{
    static const uint8_t zero[4] = { 0U, 0U, 0U, 0U };

    bq.valid = false;
    step(T0);

    CHECK_MEM_EQ(last(0x104U)->data, zero, 4U);
}

BMS_TEST(can_093, "T-APP-CAN-093", "Ölçüm modülünün geçersiz turda verdiği sıfır yapıyla 0x100-0x104'ün ölçüm alanları 0 gider",
         "REQ-SW-025, K-25")
{
    static const uint8_t zero[8] = { 0U };

    memset(&bq, 0, sizeof(bq));
    memset(&adc, 0, sizeof(adc));
    memset(&est, 0, sizeof(est));
    step(T0);

    CHECK_MEM_EQ(&last(0x100U)->data[1], zero, 6U);
    CHECK_MEM_EQ(&last(0x101U)->data[2], zero, 5U);
    CHECK_MEM_EQ(last(0x102U)->data, zero, 8U);
    CHECK_MEM_EQ(last(0x103U)->data, zero, 8U);
    CHECK_MEM_EQ(last(0x104U)->data, zero, 8U);
}

BMS_TEST(can_094, "T-APP-CAN-094", "SoC ve SoH oranı 0 iken 0 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 0.0f;
    est.soh = 0.0f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_095, "T-APP-CAN-095", "SoC ve SoH oranı 1,0 iken 100 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 1.0f;
    est.soh = 1.0f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 100U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 100U);
}

BMS_TEST(can_096, "T-APP-CAN-096", "SoC ve SoH oranı 1'den büyük (100'de doyar) iken 100 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 1.5f;
    est.soh = 1.5f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 100U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 100U);
}

BMS_TEST(can_097, "T-APP-CAN-097", "SoC ve SoH oranı negatif iken 0 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = -0.2f;
    est.soh = -0.2f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_098, "T-APP-CAN-098", "SoC ve SoH oranı 0,004 aşağı yuvarlanır iken 0 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 0.004f;
    est.soh = 0.004f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_099, "T-APP-CAN-099", "SoC ve SoH oranı 0,006 yukarı yuvarlanır iken 1 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 0.006f;
    est.soh = 0.006f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 1U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 1U);
}

BMS_TEST(can_100, "T-APP-CAN-100", "SoC ve SoH oranı 0,994 iken 99 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 0.994f;
    est.soh = 0.994f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 99U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 99U);
}

BMS_TEST(can_101, "T-APP-CAN-101", "SoC ve SoH oranı 0,996 iken 100 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = 0.996f;
    est.soh = 0.996f;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 100U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 100U);
}

BMS_TEST(can_102, "T-APP-CAN-102", "SoC ve SoH oranı NaN iken 0 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = NAN;
    est.soh = NAN;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_103, "T-APP-CAN-103", "SoC ve SoH oranı +sonsuz iken 100 gönderilir",
         "REQ-SW-013, REQ-EST-001")
{
    est.soc = INFINITY;
    est.soh = INFINITY;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 100U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 100U);
}

BMS_TEST(can_104, "T-APP-CAN-104", "Kestirim 500 ms eskiyse SoC ve SoH gönderilir",
         "K-29, REQ-SW-025")
{
    step(T0 + 500U);

    CHECK_EQ_UINT(last(0x100U)->data[5], 50U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 100U);
}

BMS_TEST(can_105, "T-APP-CAN-105", "Kestirim 501 ms eskiyse SoC ve SoH 0 gönderilir",
         "K-29, REQ-SW-025")
{
    step(T0 + 501U);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_106, "T-APP-CAN-106", "Kestirim hiç üretilmediyse (time_ms 0) SoC ve SoH 0 gönderilir",
         "K-29")
{
    est.time_ms = 0U;
    step(100U);

    CHECK_EQ_UINT(last(0x100U)->data[5], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[6], 0U);
}

BMS_TEST(can_107, "T-APP-CAN-107", "Kestirim geçersiz ölçümle ama güncel yayımlanıyorsa SoC yine gönderilir (yalnız tazelik)",
         "K-29")
{
    est.valid = false;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[5], 50U);
}

BMS_TEST(can_108, "T-APP-CAN-108", "Kestirim tazeliği uint32 taşmasında da doğru hesaplanır",
         "K-29")
{
    est.time_ms = UINT32_MAX - 99U;

    CHECK_TRUE(can_msg_est_fresh(&est, 400U));
    CHECK_FALSE(can_msg_est_fresh(&est, 401U));
}

BMS_TEST(can_109, "T-APP-CAN-109", "can_msg_est_fresh NULL kestirim için false döner",
         "REQ-SW-010")
{
    CHECK_FALSE(can_msg_est_fresh(NULL, T0));
}

BMS_TEST(can_110, "T-APP-CAN-110", "0x100 bayt 7: DSG açık → bit 0 (DSG_ON), diğer bitler 0",
         "Şartname §4.2")
{
    fake_gpio.fet[FET_DSG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[7], 1U);
}

BMS_TEST(can_111, "T-APP-CAN-111", "0x100 bayt 7: CHG açık → bit 1 (CHG_ON), diğer bitler 0",
         "Şartname §4.2")
{
    fake_gpio.fet[FET_CHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[7], 2U);
}

BMS_TEST(can_112, "T-APP-CAN-112", "0x100 bayt 7: PRECHG açık → bit 2 (PRECHG_ON), diğer bitler 0",
         "Şartname §4.2")
{
    fake_gpio.fet[FET_PRECHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[7], 4U);
}

BMS_TEST(can_113, "T-APP-CAN-113", "0x100 bayt 7: dengeleme çalışıyor → bit 3 (BAL_ON), diğer bitler 0",
         "Şartname §4.2")
{
    stubs.balancing_active = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[7], 8U);
}

BMS_TEST(can_114, "T-APP-CAN-114", "En yüksek ve en düşük hücre ilk ve son sıradaki hücrede de doğru bulunur",
         "REQ-COM-004, Şartname §4.2")
{
    bms_cell_mv_t max_mv;
    bms_cell_mv_t min_mv;

    bq.cell_mv[0] = 3400U;
    bq.cell_mv[7] = 3200U;
    can_msg_get_cell_range(&bq, &max_mv, &min_mv);
    CHECK_EQ_UINT(max_mv, 3400U);
    CHECK_EQ_UINT(min_mv, 3200U);

    bq.cell_mv[0] = 3100U;
    bq.cell_mv[7] = 3500U;
    can_msg_get_cell_range(&bq, &max_mv, &min_mv);
    CHECK_EQ_UINT(max_mv, 3500U);
    CHECK_EQ_UINT(min_mv, 3100U);
}
