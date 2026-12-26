/** @file test_cli_print.c
 *
 * @brief cli çıktıları: status, cells ve log satırlarının biçimi ve sınır değerleri.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 28, 51, 79, 81.
 */

#include <stdio.h>
#include <string.h>

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
    silence_telemetry();
}

BMS_TEST(cli_069, "T-APP-CLI-069", "'status' bütün alanları tek satırda, 'ok' eklemeden yazar",
         "K-29, Şartname §4.3")
{
    faults = PROT_CELL_OV | PROT_I2T;
    fake_gpio.fet[FET_CHG] = true;
    (void)type("status\r");

    CHECK_STR_EQ(output(), "status\r\r\nt=1000 state=CHG soc=76% chg=1 dsg=0 pre=0 bal=0 bal_to=0 Vbq=26428 "
                           "I_AFE=-1234 I_SH=-1200 packn=150 flt=0x00000101 L2=0 adc=1 bq=1\r\n");
}

BMS_TEST(cli_070, "T-APP-CLI-070", "'status' en geniş değerlerle satır kesilmeden sonlanır",
         "REQ-SW-025")
{
    fake_gpio.fet[FET_CHG] = true;
    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_PRECHG] = true;
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    fake_pwm.on = true;
    stubs.balancing_timed_out = true;
    bq.stack_mv = UINT16_MAX;
    bq.current_ma = INT32_MIN;
    adc.current_avg_ma = INT32_MIN;
    adc.pack_n_mv = UINT16_MAX;
    faults = UINT32_MAX;
    est.soc = 1.0f;
    est.time_ms = UINT32_MAX;
    fake_uart_push_rx("status\r");
    (void)step(UINT32_MAX);

    CHECK_STR_EQ(output(), "status\r\r\nt=4294967295 state=PRECHG soc=100% chg=1 dsg=1 pre=1 bal=1 bal_to=1 Vbq=65535 "
                           "I_AFE=-2147483648 I_SH=-2147483648 packn=65535 flt=0xFFFFFFFF L2=1 adc=1 bq=1\r\n");
}

BMS_TEST(cli_071, "T-APP-CLI-071", "status: ölçüm verisi henüz işlenmemişken durum INIT",
         "REQ-SW-026, K-29")
{
    
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=INIT ");
}

BMS_TEST(cli_072, "T-APP-CLI-072", "status: veri geldikten sonra arızasız ve FET kapalıyken IDLE",
         "REQ-SW-026, K-29")
{
    CHECK_EQ_INT(bsp_can_init(CAN_MSG_HOST_ID), BMS_OK);
    can_msg_step(&adc, &bq, &est, 0U, T0);
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=IDLE ");
}

BMS_TEST(cli_073, "T-APP-CLI-073", "status: DSG FET durumu adıyla yazılır",
         "K-29, Şartname §4.3")
{
    fake_gpio.fet[FET_DSG] = true;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=DSG ");
}

BMS_TEST(cli_074, "T-APP-CLI-074", "status: BOTH FET durumu adıyla yazılır",
         "K-29, Şartname §4.3")
{
    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=BOTH ");
}

BMS_TEST(cli_075, "T-APP-CLI-075", "status: PRECHG FET durumu adıyla yazılır",
         "K-29, Şartname §4.3")
{
    fake_gpio.fet[FET_PRECHG] = true;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=PRECHG ");
}

BMS_TEST(cli_076, "T-APP-CLI-076", "status: arıza varken FET kapalıysa FAULT",
         "K-29, Şartname §4.3")
{
    faults = PROT_BQ_FAULT;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "state=FAULT ");
}

BMS_TEST(cli_077, "T-APP-CLI-077", "status: kestirim 500 ms eskiyken SoC yazılır",
         "K-29")
{
    est.time_ms = 500U;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "soc=76% ");
}

BMS_TEST(cli_078, "T-APP-CLI-078", "status: kestirim 501 ms eskiyken SoC 'yok' yazılır",
         "K-29")
{
    est.time_ms = 499U;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "soc=yok ");
}

BMS_TEST(cli_079, "T-APP-CLI-079", "status: kestirim hiç gelmemişse SoC 'yok'",
         "K-29")
{
    est.time_ms = 0U;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "soc=yok ");
}

BMS_TEST(cli_080, "T-APP-CLI-080", "status: dengeleme saati açıksa bal=1",
         "K-29, Şartname §4.3")
{
    fake_pwm.on = true;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "bal=1 bal_to=0 ");
}

BMS_TEST(cli_081, "T-APP-CLI-081", "status: dengeleme zaman aşımı bal_to=1 ile görünür",
         "K-29, REQ-PRT-008")
{
    stubs.balancing_timed_out = true;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "bal=0 bal_to=1 ");
}

BMS_TEST(cli_082, "T-APP-CLI-082", "status: PC6 HIGH iken L2=1",
         "K-29, Şartname §4.3")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "L2=1 ");
}

BMS_TEST(cli_083, "T-APP-CLI-083", "status: geçersiz ADC ve BQ ölçümü adc=0 bq=0 ile görünür",
         "K-29, Şartname §4.3")
{
    adc.valid = false;
    bq.valid = false;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "adc=0 bq=0\r\n");
}

BMS_TEST(cli_084, "T-APP-CLI-084", "status: şarj akımı artı işaretsiz, iç işaretle yazılır (şarj +)",
         "K-25")
{
    bq.current_ma = 5000;
    (void)type("status\r");

    CHECK_CONTAINS(output(), "I_AFE=5000 ");
}

BMS_TEST(cli_085, "T-APP-CLI-085", "'cells' sekiz hücreyi, dV'yi ve dört sıcaklığı tek satırda yazar",
         "K-29, Şartname §4.3")
{
    (void)type("cells\r");

    CHECK_STR_EQ(output(), "cells\r\r\nC1=3300 C2=3301 C3=3302 C4=3303 C5=3304 C6=3305 C7=3306 C8=3307 dV=7 "
                           "NTC1=25.1 NTC2=26.0 NTC3=27.0 Tkart=31.2 \r\n");
}

BMS_TEST(cli_086, "T-APP-CLI-086", "'cells' takılı olmayan NTC2/NTC3 için 'yok' yazar",
         "K-29, Şartname §4.3")
{
    bq.ntc_dc[MEAS_NTC_TS2] = MEAS_NTC_NONE;
    bq.ntc_dc[MEAS_NTC_TS3] = MEAS_NTC_NONE;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=25.1 NTC2=yok NTC3=yok Tkart=31.2 ");
}

BMS_TEST(cli_087, "T-APP-CLI-087", "'cells' BQ geçersizken dV ve bütün sıcaklıkları 'yok' yazar",
         "REQ-PRT-012, REQ-SW-025")
{
    memset(&bq, 0, sizeof(bq));
    (void)type("cells\r");

    CHECK_STR_EQ(output(), "cells\r\r\nC1=0 C2=0 C3=0 C4=0 C5=0 C6=0 C7=0 C8=0 dV=yok "
                           "NTC1=yok NTC2=yok NTC3=yok Tkart=yok \r\n");
}

BMS_TEST(cli_088, "T-APP-CLI-088", "'cells' 0 deci-derece sıcaklığı 0.0 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 0;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=0.0 ");
}

BMS_TEST(cli_089, "T-APP-CLI-089", "'cells' 5 deci-derece sıcaklığı 0.5 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 5;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=0.5 ");
}

BMS_TEST(cli_090, "T-APP-CLI-090", "'cells' -5 deci-derece sıcaklığı -0.5 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -5;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=-0.5 ");
}

BMS_TEST(cli_091, "T-APP-CLI-091", "'cells' -10 deci-derece sıcaklığı -1.0 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -10;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=-1.0 ");
}

BMS_TEST(cli_092, "T-APP-CLI-092", "'cells' -105 deci-derece sıcaklığı -10.5 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -105;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=-10.5 ");
}

BMS_TEST(cli_093, "T-APP-CLI-093", "'cells' -400 deci-derece sıcaklığı -40.0 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -400;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=-40.0 ");
}

BMS_TEST(cli_094, "T-APP-CLI-094", "'cells' 1000 deci-derece sıcaklığı 100.0 olarak yazar",
         "K-29, Şartname §4.3")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 1000;
    (void)type("cells\r");

    CHECK_CONTAINS(output(), "NTC1=100.0 ");
}

BMS_TEST(cli_095, "T-APP-CLI-095", "'log' boş kayıtta yalnız sayaç satırını yazar",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    (void)type("log\r");

    CHECK_STR_EQ(output(), "log\r\r\nacilis=0 desarj=0 mAh dongu=0.00 ariza=0\r\n");
}

BMS_TEST(cli_096, "T-APP-CLI-096", "'log' toplam deşarj 24 mAh için döngü 0.00 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 24U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=24 mAh dongu=0.00 ");
}

BMS_TEST(cli_097, "T-APP-CLI-097", "'log' toplam deşarj 25 mAh için döngü 0.01 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 25U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=25 mAh dongu=0.01 ");
}

BMS_TEST(cli_098, "T-APP-CLI-098", "'log' toplam deşarj 2499 mAh için döngü 0.99 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 2499U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=2499 mAh dongu=0.99 ");
}

BMS_TEST(cli_099, "T-APP-CLI-099", "'log' toplam deşarj 2500 mAh için döngü 1.00 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 2500U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=2500 mAh dongu=1.00 ");
}

BMS_TEST(cli_100, "T-APP-CLI-100", "'log' toplam deşarj 2750 mAh için döngü 1.10 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 2750U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=2750 mAh dongu=1.10 ");
}

BMS_TEST(cli_101, "T-APP-CLI-101", "'log' toplam deşarj 4294967295 mAh için döngü 1717986.91 (2,5 Ah'ye bölüm)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.discharged_mah = 4294967295U;
    (void)type("log\r");

    CHECK_CONTAINS(output(), "desarj=4294967295 mAh dongu=1717986.91 ");
}

BMS_TEST(cli_102, "T-APP-CLI-102", "'log' arızaları en yeniden eskiye sıra, açılış no, zaman ve maskeyle yazar",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_log.boot_count = 4U;
    storage_log.discharged_mah = 5000U;
    storage_log.fault_total = 2U;
    storage_log.faults[0].boot_count = 3U;
    storage_log.faults[0].uptime_ms = 1500U;
    storage_log.faults[0].mask = 0x100U;
    storage_log.faults[1].boot_count = 4U;
    storage_log.faults[1].uptime_ms = 70000U;
    storage_log.faults[1].mask = 0x20000U;
    (void)type("log\r");

    CHECK_STR_EQ(output(), "log\r\r\nacilis=4 desarj=5000 mAh dongu=2.00 ariza=2\r\n"
                           "#2 acilis=4 t=70000 ms flt=0x00020000\r\n"
                           "#1 acilis=3 t=1500 ms flt=0x00000100\r\n");
}

BMS_TEST(cli_103, "T-APP-CLI-103", "'log' toplam 8 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#8..#1)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    char line[64];
    uint32_t n;
    const char *cursor;

    storage_log.fault_total = 8U;
    for (n = 1U; n <= 8U; n++)
    {
        storage_log.faults[(n - 1U) % 8U].uptime_ms = n * 10U;
    }
    (void)type("log\r");

    CHECK_EQ_UINT(occurrences(output(), "#"), 8U);
    cursor = output();
    for (n = 8U; n > (8U - 8U); n--)
    {
        (void)snprintf(line, sizeof(line), "#%u acilis=0 t=%u ms", (unsigned int)n, (unsigned int)(n * 10U));
        cursor = strstr(cursor, line);
        CHECK(cursor != NULL);
    }
}

BMS_TEST(cli_104, "T-APP-CLI-104", "'log' toplam 9 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#9..#2)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    char line[64];
    uint32_t n;
    const char *cursor;

    storage_log.fault_total = 9U;
    for (n = 1U; n <= 9U; n++)
    {
        storage_log.faults[(n - 1U) % 8U].uptime_ms = n * 10U;
    }
    (void)type("log\r");

    CHECK_EQ_UINT(occurrences(output(), "#"), 8U);
    cursor = output();
    for (n = 9U; n > (9U - 8U); n--)
    {
        (void)snprintf(line, sizeof(line), "#%u acilis=0 t=%u ms", (unsigned int)n, (unsigned int)(n * 10U));
        cursor = strstr(cursor, line);
        CHECK(cursor != NULL);
    }
}

BMS_TEST(cli_105, "T-APP-CLI-105", "'log' toplam 11 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#11..#4)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    char line[64];
    uint32_t n;
    const char *cursor;

    storage_log.fault_total = 11U;
    for (n = 1U; n <= 11U; n++)
    {
        storage_log.faults[(n - 1U) % 8U].uptime_ms = n * 10U;
    }
    (void)type("log\r");

    CHECK_EQ_UINT(occurrences(output(), "#"), 8U);
    cursor = output();
    for (n = 11U; n > (11U - 8U); n--)
    {
        (void)snprintf(line, sizeof(line), "#%u acilis=0 t=%u ms", (unsigned int)n, (unsigned int)(n * 10U));
        cursor = strstr(cursor, line);
        CHECK(cursor != NULL);
    }
}

BMS_TEST(cli_106, "T-APP-CLI-106", "'log' toplam 17 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#17..#10)",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    char line[64];
    uint32_t n;
    const char *cursor;

    storage_log.fault_total = 17U;
    for (n = 1U; n <= 17U; n++)
    {
        storage_log.faults[(n - 1U) % 8U].uptime_ms = n * 10U;
    }
    (void)type("log\r");

    CHECK_EQ_UINT(occurrences(output(), "#"), 8U);
    cursor = output();
    for (n = 17U; n > (17U - 8U); n--)
    {
        (void)snprintf(line, sizeof(line), "#%u acilis=0 t=%u ms", (unsigned int)n, (unsigned int)(n * 10U));
        cursor = strstr(cursor, line);
        CHECK(cursor != NULL);
    }
}
