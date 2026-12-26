/** @file test_bq_protection.c
 *
 * @brief bq_protection.c: Safety A/B/C ve PF bayraklarının PROT_* bitlerine eşlenmesi, geçersiz veri, ve
 * measurement alarm okumasıyla birlikte PC11 yolu.
 *
 * PC'de sınanamayan, kartta sınanacaklar (docs/KART_TESTLERI.md): 19 (ALERT pini PC11'i düşürüyor mu). PC11 EXTI
 * kesmesinin Afe görevini uyandırması system.c'dedir, PC testinin kapsamı dışındadır.
 */

#include <string.h>

#include "bms_test.h"
#include "bq76952_regs.h"
#include "bq_protection.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"

static meas_bq_alarm_t alarm;
static prot_faults_t   faults;

BMS_TEST_SETUP()
{
    bq_protection_init();
    memset(&alarm, 0, sizeof(alarm));
    alarm.valid = true;
    faults = 0U;
}

static prot_faults_t run(uint8_t a, uint8_t b, uint8_t c)
{
    alarm.safety_a = a;
    alarm.safety_b = b;
    alarm.safety_c = c;
    bq_protection_step(&alarm, &faults);
    return faults;
}

BMS_TEST(q001, "T-APP-BQALM-001", "Bayrak yokken arıza maskesi 0'dır", "K-10")
{
    CHECK_EQ_UINT(run(0U, 0U, 0U), 0U);
}

BMS_TEST(q002, "T-APP-BQALM-002", "Safety A: COV CELL_OV, CUV CELL_UV, OCC CHG_OC olur", "REQ-PRT-003, REQ-PRT-004, REQ-PRT-011")
{
    CHECK_EQ_UINT(run(0x08U, 0U, 0U), PROT_CELL_OV);
    CHECK_EQ_UINT(run(0x04U, 0U, 0U), PROT_CELL_UV);
    CHECK_EQ_UINT(run(0x10U, 0U, 0U), PROT_CHG_OC);
}

BMS_TEST(q003, "T-APP-BQALM-003", "Safety A: OCD1, OCD2 ve SCD OC_INST olur", "REQ-PRT-006")
{
    CHECK_EQ_UINT(run(0x20U, 0U, 0U), PROT_OC_INST);
    CHECK_EQ_UINT(run(0x40U, 0U, 0U), PROT_OC_INST);
    CHECK_EQ_UINT(run(0x80U, 0U, 0U), PROT_OC_INST);
}

BMS_TEST(q004, "T-APP-BQALM-004", "Safety A'nın eşlenmemiş bitleri BQ_ALARM olur", "REQ-SW-025, K-28")
{
    CHECK_EQ_UINT(run(0x01U, 0U, 0U), PROT_BQ_ALARM);
    CHECK_EQ_UINT(run(0x02U, 0U, 0U), PROT_BQ_ALARM);
}

BMS_TEST(q005, "T-APP-BQALM-005", "Safety B: UTC, OTC, UTD, OTD kendi sıcaklık bitlerine eşlenir", "REQ-PRT-007, REQ-PRT-009")
{
    CHECK_EQ_UINT(run(0U, 0x01U, 0U), PROT_CHG_UT);
    CHECK_EQ_UINT(run(0U, 0x10U, 0U), PROT_CHG_OT);
    CHECK_EQ_UINT(run(0U, 0x02U, 0U), PROT_DSG_UT);
    CHECK_EQ_UINT(run(0U, 0x20U, 0U), PROT_DSG_OT);
}

BMS_TEST(q006, "T-APP-BQALM-006", "Safety B: UTINT, OTINT, OTF ve ayrılmış bit BQ_ALARM olur", "REQ-PRT-007, K-28")
{
    CHECK_EQ_UINT(run(0U, 0x04U, 0U), PROT_BQ_ALARM);
    CHECK_EQ_UINT(run(0U, 0x40U, 0U), PROT_BQ_ALARM);
    CHECK_EQ_UINT(run(0U, 0x80U, 0U), PROT_BQ_ALARM);
    CHECK_EQ_UINT(run(0U, 0x08U, 0U), PROT_BQ_ALARM);
}

BMS_TEST(q007, "T-APP-BQALM-007", "Safety C: OCD3, SCDL, OCDL OC_INST olur", "REQ-PRT-006")
{
    CHECK_EQ_UINT(run(0U, 0U, 0x80U), PROT_OC_INST);
    CHECK_EQ_UINT(run(0U, 0U, 0x40U), PROT_OC_INST);
    CHECK_EQ_UINT(run(0U, 0U, 0x20U), PROT_OC_INST);
}

BMS_TEST(q008, "T-APP-BQALM-008", "Safety C: COVL, PTO, HWDF ve eşlenmemiş bitler BQ_ALARM olur", "REQ-PRT-008, K-28")
{
    const uint8_t bits[5] = { 0x10U, 0x04U, 0x02U, 0x08U, 0x01U };
    uint32_t i;

    for (i = 0U; i < 5U; i++)
    {
        CHECK_EQ_UINT(run(0U, 0U, bits[i]), PROT_BQ_ALARM);
    }
}

BMS_TEST(q009, "T-APP-BQALM-009", "Dört PF baytının her biri BQ_ALARM üretir", "REQ-PRT-012, K-28")
{
    uint32_t i;

    for (i = 0U; i < 4U; i++)
    {
        alarm.pf_a = (i == 0U) ? 0x01U : 0U;
        alarm.pf_b = (i == 1U) ? 0x80U : 0U;
        alarm.pf_c = (i == 2U) ? 0x01U : 0U;
        alarm.pf_d = (i == 3U) ? 0x01U : 0U;
        CHECK_EQ_UINT(run(0U, 0U, 0U), PROT_BQ_ALARM);
    }
}

BMS_TEST(q010, "T-APP-BQALM-010", "Aynı anda gelen bayraklar birleşik maske verir", "K-10")
{
    alarm.pf_a = 1U;

    CHECK_EQ_UINT(run(0x0CU, 0x11U, 0x80U),
                  PROT_CELL_OV | PROT_CELL_UV | PROT_CHG_UT | PROT_CHG_OT | PROT_OC_INST | PROT_BQ_ALARM);
}

BMS_TEST(q011, "T-APP-BQALM-011", "Geçerli turda bayrak kalkınca bit hemen silinir", "K-26, K-28")
{
    (void)run(0x08U, 0U, 0U);

    CHECK_EQ_UINT(run(0U, 0U, 0U), 0U);
}

BMS_TEST(q012, "T-APP-BQALM-012", "Geçersiz turda son bilinen maske korunur, yapıdaki değerler yok sayılır", "REQ-PRT-012, REQ-SW-025")
{
    (void)run(0x08U, 0U, 0U);
    alarm.valid = false;

    CHECK_EQ_UINT(run(0U, 0U, 0U), PROT_CELL_OV);
    CHECK_EQ_UINT(run(0x04U, 0xFFU, 0xFFU), PROT_CELL_OV);
}

BMS_TEST(q013, "T-APP-BQALM-013", "bq_protection_init saklanan maskeyi siler", "REQ-SW (başlangıç durumu)")
{
    (void)run(0x08U, 0U, 0U);
    bq_protection_init();
    alarm.valid = false;

    CHECK_EQ_UINT(run(0U, 0U, 0U), 0U);
}

BMS_TEST(q014, "T-APP-BQALM-014", "NULL parametrede çıktıya yazılmaz ve saklanan maske değişmez", "REQ-SW-010")
{
    (void)run(0x08U, 0U, 0U);
    faults = 0x77U;
    bq_protection_step(NULL, &faults);
    CHECK_EQ_UINT(faults, 0x77U);
    alarm.safety_a = 0U;
    bq_protection_step(&alarm, NULL);
    alarm.valid = false;

    CHECK_EQ_UINT(run(0U, 0U, 0U), PROT_CELL_OV);
}

static void chain(void)
{
    measurement_bq_alarm_step(&alarm);
    bq_protection_step(&alarm, &faults);
}

static void chain_start(void)
{
    meas_bq_t bq;

    measurement_init();
    measurement_bq_step(&bq);
    CHECK_TRUE(bq.valid);
}

BMS_TEST(q015, "T-APP-BQALM-015", "PC11 düşük ve BQ'da COV varken zincir CELL_OV üretir, arıza bitince siler", "REQ-PRT-003, K-28")
{
    chain_start();
    fake_gpio.pin[PIN_BQ_ALERT] = 0U;
    fake_bq.alarm_status = BQ76952_ALARM_SSA;
    fake_bq.safety_status_a = BQ76952_SAFETY_A_COV;
    chain();
    CHECK_EQ_UINT(faults, PROT_CELL_OV);

    fake_gpio.pin[PIN_BQ_ALERT] = 1U;
    fake_bq.safety_status_a = 0U;
    chain();
    CHECK_EQ_UINT(faults, 0U);
    CHECK_EQ_UINT(fake_bq.alarm_status, 0U);
}

BMS_TEST(q016, "T-APP-BQALM-016", "Yalnız Safety Alert (henüz Status değil) arıza biti üretmez", "K-28")
{
    chain_start();
    fake_gpio.pin[PIN_BQ_ALERT] = 0U;
    fake_bq.safety_alert_a = 0xFFU;
    fake_bq.safety_alert_b = 0xFFU;
    fake_bq.safety_alert_c = 0xFFU;
    chain();

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(q017, "T-APP-BQALM-017", "BQ haberleşmesi kesilince zincir son BQ arıza maskesini korur", "REQ-PRT-012, K-28")
{
    chain_start();
    fake_bq.alarm_status = BQ76952_ALARM_SSA;
    fake_bq.safety_status_b = BQ76952_SAFETY_B_OTD;
    chain();
    fake_bq.stuck = true;
    chain();

    CHECK_EQ_UINT(faults, PROT_DSG_OT);
}
