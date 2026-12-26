/** @file test_prot_bq.c
 *
 * @brief protection.c BQ yolu: hücre gerilimi, sıcaklık, şarj aşırı akımı, şarj zaman aşımı, BQ verisi arızası ve
 * geçersiz turların süre sayımına etkisi.
 *
 * PC'de sınanamayan, kartta sınanacaklar (docs/KART_TESTLERI.md): 40 (gerilim ve sıcaklık eşikleri, gecikmeler),
 * 41 (şarj aşırı akımı ve zaman aşımı), 44 (BQ I2C koparılınca arıza).
 */

#include <string.h>

#include "bms_test.h"
#include "protection.h"

#define T0 1000U

static meas_bq_t     bq;
static prot_faults_t faults;

static void bq_nominal(void)
{
    uint32_t i;

    memset(&bq, 0, sizeof(bq));
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = 3300U;
    }
    bq.stack_mv = 26400U;
    bq.temp_dc[MEAS_TEMP_INT] = 250;
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.valid = true;
}

static prot_faults_t step_at(uint32_t time_ms)
{
    bq.time_ms = time_ms;
    protection_bq_step(&bq, &faults);
    return faults;
}

static prot_faults_t invalid_at(uint32_t time_ms)
{
    meas_bq_t bad;

    memset(&bad, 0, sizeof(bad));
    bad.time_ms = time_ms;
    protection_bq_step(&bad, &faults);
    return faults;
}

static bool has(prot_faults_t flag)
{
    return (faults & flag) != 0U;
}

static void hold_1s(uint32_t start)
{
    (void)step_at(start);
    (void)step_at(start + 1000U);
}

BMS_TEST_SETUP()
{
    protection_init(false);
    bq_nominal();
    faults = 0U;
}

BMS_TEST(p001, "T-APP-PROT-001", "Nominal hücre, sıcaklık ve akımda uzun süre çalışınca hiçbir BQ arıza biti kurulmaz", "K-15")
{
    uint32_t t;

    for (t = T0; t < (T0 + 10000U); t += 63U)
    {
        CHECK_EQ_UINT(step_at(t), 0U);
    }
}

BMS_TEST(p002, "T-APP-PROT-002", "Arıza bit numaraları CAN ve kayıtta kullanılan sabit konumlardadır", "altyapı")
{
    CHECK_EQ_UINT(PROT_I2T, 0x00001U);
    CHECK_EQ_UINT(PROT_OC_INST, 0x00002U);
    CHECK_EQ_UINT(PROT_ADC_FAULT, 0x00004U);
    CHECK_EQ_UINT(PROT_SHUNT_OPEN, 0x00008U);
    CHECK_EQ_UINT(PROT_CELL_OV, 0x00100U);
    CHECK_EQ_UINT(PROT_CELL_UV, 0x00200U);
    CHECK_EQ_UINT(PROT_CHG_UT, 0x00400U);
    CHECK_EQ_UINT(PROT_CHG_OT, 0x00800U);
    CHECK_EQ_UINT(PROT_DSG_UT, 0x01000U);
    CHECK_EQ_UINT(PROT_DSG_OT, 0x02000U);
    CHECK_EQ_UINT(PROT_CHG_OC, 0x04000U);
    CHECK_EQ_UINT(PROT_CHG_TIMEOUT, 0x08000U);
    CHECK_EQ_UINT(PROT_BQ_FAULT, 0x10000U);
    CHECK_EQ_UINT(PROT_BQ_ALARM, 0x20000U);
}

BMS_TEST(p003, "T-APP-PROT-003", "Tek hücre 3,65 V'ta (tam eşik) süresiz kalınca CELL_OV kurulmaz", "REQ-PRT-003, K-15, K-26")
{
    bq.cell_mv[3] = 3650U;
    (void)step_at(T0);
    (void)step_at(T0 + 60000U);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p004, "T-APP-PROT-004", "Hücre 3,651 V'ta 999 ms'de CELL_OV yoktur, 1000 ms'de yalnız CELL_OV kurulur", "REQ-PRT-003, K-15")
{
    bq.cell_mv[3] = 3651U;
    CHECK_EQ_UINT(step_at(T0), 0U);
    CHECK_EQ_UINT(step_at(T0 + 999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 1000U), PROT_CELL_OV);
}

BMS_TEST(p005, "T-APP-PROT-005", "OV süresi dolmadan hücre 3,65 V'a dönerse sayaç sıfırlanır, yeniden aşınca tam 1 s gerekir", "REQ-PRT-003, K-26")
{
    bq.cell_mv[0] = 3700U;
    (void)step_at(T0);
    (void)step_at(T0 + 900U);
    bq.cell_mv[0] = 3650U;
    (void)step_at(T0 + 950U);
    bq.cell_mv[0] = 3700U;
    (void)step_at(T0 + 1000U);

    CHECK_EQ_UINT(step_at(T0 + 1999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 2000U), PROT_CELL_OV);
}

BMS_TEST(p006, "T-APP-PROT-006", "Kurulan CELL_OV 3,451 V'ta kalır, 3,450 V'ta hemen kalkar", "REQ-PRT-003, K-15, K-26")
{
    bq.cell_mv[0] = 3700U;
    hold_1s(T0);
    CHECK_TRUE(has(PROT_CELL_OV));

    bq.cell_mv[0] = 3600U;
    (void)step_at(T0 + 1100U);
    CHECK_TRUE(has(PROT_CELL_OV));
    bq.cell_mv[0] = 3451U;
    (void)step_at(T0 + 60000U);
    CHECK_TRUE(has(PROT_CELL_OV));
    bq.cell_mv[0] = 3450U;
    (void)step_at(T0 + 60063U);
    CHECK_FALSE(has(PROT_CELL_OV));
}

BMS_TEST(p007, "T-APP-PROT-007", "8 hücrenin hangisi 3,66 V olursa olsun CELL_OV kurulur", "REQ-PRT-003, REQ-PRT-005, K-26")
{
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        protection_init(false);
        bq_nominal();
        bq.cell_mv[i] = 3660U;
        hold_1s(T0);
        CHECK_EQ_UINT(faults, PROT_CELL_OV);
    }
}

BMS_TEST(p008, "T-APP-PROT-008", "Hücre 2,50 V'ta (tam eşik) süresiz kalınca CELL_UV kurulmaz", "REQ-PRT-004, K-15")
{
    bq.cell_mv[7] = 2500U;
    (void)step_at(T0);
    (void)step_at(T0 + 60000U);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p009, "T-APP-PROT-009", "Hücre 2,499 V'ta 999 ms'de CELL_UV yoktur, 1000 ms'de yalnız CELL_UV kurulur", "REQ-PRT-004, K-15")
{
    bq.cell_mv[7] = 2499U;
    (void)step_at(T0);
    CHECK_EQ_UINT(step_at(T0 + 999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 1000U), PROT_CELL_UV);
}

BMS_TEST(p010, "T-APP-PROT-010", "Kurulan CELL_UV 2,899 V'ta kalır, 2,900 V'ta hemen kalkar", "REQ-PRT-004, K-15")
{
    bq.cell_mv[2] = 2000U;
    hold_1s(T0);
    bq.cell_mv[2] = 2899U;
    (void)step_at(T0 + 1100U);
    CHECK_TRUE(has(PROT_CELL_UV));
    bq.cell_mv[2] = 2900U;
    (void)step_at(T0 + 1163U);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p011, "T-APP-PROT-011", "8 hücrenin hangisi 2,4 V olursa olsun CELL_UV kurulur", "REQ-PRT-004, REQ-PRT-005, K-26")
{
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        protection_init(false);
        bq_nominal();
        bq.cell_mv[i] = 2400U;
        hold_1s(T0);
        CHECK_EQ_UINT(faults, PROT_CELL_UV);
    }
}

BMS_TEST(p012, "T-APP-PROT-012", "Bir hücre aşırı yüksek, bir hücre aşırı düşükken CELL_OV ve CELL_UV birlikte kurulur", "REQ-PRT-003, REQ-PRT-004")
{
    bq.cell_mv[0] = 3700U;
    bq.cell_mv[7] = 2300U;
    hold_1s(T0);

    CHECK_EQ_UINT(faults, PROT_CELL_OV | PROT_CELL_UV);
}

BMS_TEST(p013, "T-APP-PROT-013", "TS1 0,0 °C iken CHG_UT kurulmaz; -0,1 °C'de 999 ms'de yok, 1 s'de yalnız CHG_UT", "REQ-PRT-009, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 0;
    (void)step_at(T0);
    CHECK_EQ_UINT(step_at(T0 + 5000U), 0U);

    bq.temp_dc[MEAS_TEMP_TS1] = -1;
    (void)step_at(T0 + 6000U);
    CHECK_EQ_UINT(step_at(T0 + 6999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 7000U), PROT_CHG_UT);
}

BMS_TEST(p014, "T-APP-PROT-014", "CHG_UT +2,9 °C'de kalır, +3,0 °C'de hemen kalkar", "REQ-PRT-009, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -50;
    hold_1s(T0);
    bq.temp_dc[MEAS_TEMP_TS1] = 29;
    (void)step_at(T0 + 1100U);
    CHECK_EQ_UINT(faults, PROT_CHG_UT);
    bq.temp_dc[MEAS_TEMP_TS1] = 30;
    (void)step_at(T0 + 1163U);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p015, "T-APP-PROT-015", "TS1 45,0 °C'de CHG_OT yok; 45,1 °C'de 999 ms'de yok, 1 s'de yalnız CHG_OT", "REQ-PRT-009, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 450;
    (void)step_at(T0);
    CHECK_EQ_UINT(step_at(T0 + 5000U), 0U);

    bq.temp_dc[MEAS_TEMP_TS1] = 451;
    (void)step_at(T0 + 6000U);
    CHECK_EQ_UINT(step_at(T0 + 6999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 7000U), PROT_CHG_OT);
}

BMS_TEST(p016, "T-APP-PROT-016", "CHG_OT 40,1 °C'de kalır, 40,0 °C'de hemen kalkar", "REQ-PRT-009, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 480;
    hold_1s(T0);
    bq.temp_dc[MEAS_TEMP_TS1] = 401;
    (void)step_at(T0 + 1100U);
    CHECK_EQ_UINT(faults, PROT_CHG_OT);
    bq.temp_dc[MEAS_TEMP_TS1] = 400;
    (void)step_at(T0 + 1163U);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p017, "T-APP-PROT-017", "TS1 -30,0 °C'de DSG_UT yok; -30,1 °C'de 1 s sonra DSG_UT (CHG_UT ile birlikte)", "REQ-PRT-007, K-15, K-26")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -300;
    (void)step_at(T0);
    (void)step_at(T0 + 5000U);
    CHECK_EQ_UINT(faults, PROT_CHG_UT);

    bq.temp_dc[MEAS_TEMP_TS1] = -301;
    (void)step_at(T0 + 6000U);
    CHECK_EQ_UINT(step_at(T0 + 6999U), PROT_CHG_UT);
    CHECK_EQ_UINT(step_at(T0 + 7000U), PROT_CHG_UT | PROT_DSG_UT);
}

BMS_TEST(p018, "T-APP-PROT-018", "DSG_UT -25,1 °C'de kalır, -25,0 °C'de kalkar, CHG_UT sürer", "REQ-PRT-007, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = -350;
    hold_1s(T0);
    bq.temp_dc[MEAS_TEMP_TS1] = -251;
    (void)step_at(T0 + 1100U);
    CHECK_EQ_UINT(faults, PROT_CHG_UT | PROT_DSG_UT);
    bq.temp_dc[MEAS_TEMP_TS1] = -250;
    (void)step_at(T0 + 1163U);
    CHECK_EQ_UINT(faults, PROT_CHG_UT);
}

BMS_TEST(p019, "T-APP-PROT-019", "TS1 55,0 °C'de DSG_OT yok; 55,1 °C'de 1 s sonra DSG_OT (CHG_OT ile birlikte)", "REQ-PRT-007, K-15, K-26")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 550;
    (void)step_at(T0);
    (void)step_at(T0 + 5000U);
    CHECK_EQ_UINT(faults, PROT_CHG_OT);

    bq.temp_dc[MEAS_TEMP_TS1] = 551;
    (void)step_at(T0 + 6000U);
    CHECK_EQ_UINT(step_at(T0 + 6999U), PROT_CHG_OT);
    CHECK_EQ_UINT(step_at(T0 + 7000U), PROT_CHG_OT | PROT_DSG_OT);
}

BMS_TEST(p020, "T-APP-PROT-020", "DSG_OT 50,1 °C'de kalır, 50,0 °C'de kalkar, CHG_OT sürer", "REQ-PRT-007, K-15")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 600;
    hold_1s(T0);
    bq.temp_dc[MEAS_TEMP_TS1] = 501;
    (void)step_at(T0 + 1100U);
    CHECK_EQ_UINT(faults, PROT_CHG_OT | PROT_DSG_OT);
    bq.temp_dc[MEAS_TEMP_TS1] = 500;
    (void)step_at(T0 + 1163U);
    CHECK_EQ_UINT(faults, PROT_CHG_OT);
}

BMS_TEST(p021, "T-APP-PROT-021", "Sıcaklık korumaları akım yönünden bağımsızdır: deşarjda da şarj sıcaklık bitleri kurulur", "REQ-PRT-009, K-26")
{
    bq.current_ma = -20000;
    bq.temp_dc[MEAS_TEMP_TS1] = 500;
    hold_1s(T0);

    CHECK_EQ_UINT(faults, PROT_CHG_OT);
}

BMS_TEST(p022, "T-APP-PROT-022", "BQ iç sıcaklığı ve TS2/TS3 aşırı değerdeyken sıcaklık biti kurulmaz", "REQ-PRT-007, K-26")
{
    bq.temp_dc[MEAS_TEMP_INT] = 900;
    bq.ntc_dc[MEAS_NTC_TS2] = -350;
    bq.ntc_dc[MEAS_NTC_TS3] = 900;
    hold_1s(T0);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p023, "T-APP-PROT-023", "Şarj akımı tam 10,5 A'de süresiz kalınca CHG_OC kurulmaz", "REQ-PRT-011, K-15")
{
    bq.current_ma = 10500;
    (void)step_at(T0);
    (void)step_at(T0 + 60000U);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p024, "T-APP-PROT-024", "Şarj akımı 10,501 A'de 999 ms'de CHG_OC yok, 1 s'de kurulur", "REQ-PRT-011, K-15")
{
    bq.current_ma = 10501;
    (void)step_at(T0);
    CHECK_EQ_UINT(step_at(T0 + 999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 1000U), PROT_CHG_OC);
}

BMS_TEST(p025, "T-APP-PROT-025", "CHG_OC tam 10,0 A'de kalır, 9,999 A'de hemen kalkar", "REQ-PRT-011, K-15, K-26")
{
    bq.current_ma = 12000;
    hold_1s(T0);
    bq.current_ma = 10500;
    (void)step_at(T0 + 1100U);
    CHECK_TRUE(has(PROT_CHG_OC));
    bq.current_ma = 10000;
    (void)step_at(T0 + 1163U);
    CHECK_TRUE(has(PROT_CHG_OC));
    bq.current_ma = 9999;
    (void)step_at(T0 + 1226U);
    CHECK_FALSE(has(PROT_CHG_OC));
}

BMS_TEST(p026, "T-APP-PROT-026", "Deşarj yönünde -20 A şarj aşırı akımı sayılmaz", "REQ-PRT-011, K-25")
{
    bq.current_ma = -20000;
    hold_1s(T0);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p027, "T-APP-PROT-027", "Akım tam 0,1 A'de 90 dk kalınca şarj zaman aşımı başlamaz", "REQ-PRT-008, K-26")
{
    bq.current_ma = 100;
    (void)step_at(T0);
    (void)step_at(T0 + 6000000U);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p028, "T-APP-PROT-028", "Akım 0,101 A'de 5 399 999 ms'de CHG_TIMEOUT yok, tam 90 dk'da kurulur", "REQ-PRT-008, K-15")
{
    bq.current_ma = 101;
    (void)step_at(T0);
    CHECK_EQ_UINT(step_at(T0 + 5399999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 5400000U), PROT_CHG_TIMEOUT);
}

BMS_TEST(p029, "T-APP-PROT-029", "Şarj akımı kesilince CHG_TIMEOUT hemen kalkar ve yeni şarj 90 dk'yı baştan sayar", "REQ-PRT-008, K-26")
{
    bq.current_ma = 5000;
    (void)step_at(T0);
    (void)step_at(T0 + 5400000U);
    bq.current_ma = 0;
    CHECK_EQ_UINT(step_at(T0 + 5400063U), 0U);

    bq.current_ma = 5000;
    (void)step_at(T0 + 5500000U);
    CHECK_EQ_UINT(step_at(T0 + 10899999U), 0U);
    CHECK_EQ_UINT(step_at(T0 + 10900000U), PROT_CHG_TIMEOUT);
}

BMS_TEST(p030, "T-APP-PROT-030", "Geçersiz BQ verisi 999 ms'de BQ_FAULT vermez, 1 s'de verir", "REQ-PRT-012, K-15, K-26")
{
    (void)invalid_at(T0);
    CHECK_EQ_UINT(invalid_at(T0 + 999U), 0U);
    CHECK_EQ_UINT(invalid_at(T0 + 1000U), PROT_BQ_FAULT);
}

BMS_TEST(p031, "T-APP-PROT-031", "Tek geçerli tur BQ_FAULT bitini hemen kaldırır ve 1 s sayacını baştan başlatır", "REQ-PRT-012, K-26")
{
    (void)invalid_at(T0);
    (void)invalid_at(T0 + 1000U);
    CHECK_EQ_UINT(step_at(T0 + 1063U), 0U);

    (void)invalid_at(T0 + 1126U);
    CHECK_EQ_UINT(invalid_at(T0 + 2125U), 0U);
    CHECK_EQ_UINT(invalid_at(T0 + 2126U), PROT_BQ_FAULT);
}

BMS_TEST(p032, "T-APP-PROT-032", "Geçersiz turdaki sıfır alanlar yeni arıza üretmez (0 mV UV sayılmaz)", "REQ-PRT-012, REQ-SW-025, K-26")
{
    uint32_t t;

    for (t = T0; t <= (T0 + 3000U); t += 63U)
    {
        (void)invalid_at(t);
        CHECK_EQ_UINT(faults & ~PROT_BQ_FAULT, 0U);
    }
    CHECK_EQ_UINT(faults, PROT_BQ_FAULT);
}

BMS_TEST(p033, "T-APP-PROT-033", "Kurulmuş OV, OT ve CHG_OC bitleri geçersiz turlarda korunur", "REQ-PRT-012, K-26")
{
    bq.cell_mv[0] = 3700U;
    bq.temp_dc[MEAS_TEMP_TS1] = 480;
    bq.current_ma = 12000;
    hold_1s(T0);

    CHECK_EQ_UINT(invalid_at(T0 + 1063U), PROT_CELL_OV | PROT_CHG_OT | PROT_CHG_OC);
    CHECK_EQ_UINT(invalid_at(T0 + 2063U), PROT_CELL_OV | PROT_CHG_OT | PROT_CHG_OC | PROT_BQ_FAULT);
}

BMS_TEST(p034, "T-APP-PROT-034", "OV sürerken tek geçersiz BQ turu süreyi sıfırlamaz: ilk aşmadan 1 s sonra CELL_OV kurulur", "REQ-PRT-003, REQ-SW-025, K-26")
{
    bq.cell_mv[0] = 3700U;
    (void)step_at(T0);
    (void)invalid_at(T0 + 500U);
    (void)step_at(T0 + 563U);
    (void)step_at(T0 + 1000U);

    CHECK_TRUE(has(PROT_CELL_OV));
}

BMS_TEST(p035, "T-APP-PROT-035", "Her 500 ms'de bir geçersiz tur gelirken süren aşırı gerilim 10 s içinde CELL_OV üretir", "REQ-PRT-003, REQ-PRT-014, K-26")
{
    uint32_t t;
    uint32_t n = 0U;

    bq.cell_mv[0] = 4000U;
    for (t = T0; t < (T0 + 10000U); t += 63U)
    {
        n++;
        if ((n % 8U) == 0U)
        {
            (void)invalid_at(t);
        }
        else
        {
            (void)step_at(t);
        }
    }

    CHECK_TRUE(has(PROT_CELL_OV));
}

BMS_TEST(p036, "T-APP-PROT-036", "Aşırı sıcaklık sürerken araya giren geçersiz tur süreyi sıfırlamaz", "REQ-PRT-007, K-26")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 700;
    (void)step_at(T0);
    (void)invalid_at(T0 + 900U);
    (void)step_at(T0 + 1000U);

    CHECK_TRUE(has(PROT_DSG_OT));
}

BMS_TEST(p037, "T-APP-PROT-037", "Şarjın 45. dakikasındaki tek geçersiz BQ turu 90 dk şarj zaman aşımını sıfırlamaz", "REQ-PRT-008, K-26")
{
    bq.current_ma = 5000;
    (void)step_at(T0);
    (void)invalid_at(T0 + 2700000U);
    (void)step_at(T0 + 2700063U);
    (void)step_at(T0 + 5400000U);

    CHECK_TRUE(has(PROT_CHG_TIMEOUT));
}

BMS_TEST(p038, "T-APP-PROT-038", "uint32 zaman taşmasında 1 s gecikme doğru sayılır", "K-26, altyapı")
{
    bq.cell_mv[0] = 3700U;
    (void)step_at(0xFFFFFE00U);
    CHECK_EQ_UINT(step_at(0xFFFFFE00U + 999U), 0U);
    CHECK_EQ_UINT(step_at(0xFFFFFE00U + 1000U), PROT_CELL_OV);
}

BMS_TEST(p039, "T-APP-PROT-039", "protection_bq_step NULL parametrede çıktıya yazmaz ve süre başlatmaz", "REQ-SW-010")
{
    faults = 0xABCDU;
    protection_bq_step(NULL, &faults);
    CHECK_EQ_UINT(faults, 0xABCDU);

    bq.cell_mv[0] = 3700U;
    bq.time_ms = T0;
    protection_bq_step(&bq, NULL);
    CHECK_EQ_UINT(step_at(T0 + 1000U), 0U);
}

BMS_TEST(p040, "T-APP-PROT-040", "protection_init bütün BQ bitlerini ve bekleyen süreleri siler", "REQ-SW (başlangıç durumu), K-26")
{
    bq.cell_mv[0] = 3700U;
    hold_1s(T0);
    bq.cell_mv[1] = 2000U;
    (void)step_at(T0 + 1063U);
    protection_init(false);

    CHECK_EQ_UINT(step_at(T0 + 2100U), 0U);
}
