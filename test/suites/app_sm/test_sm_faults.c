/** @file test_sm_faults.c
 *
 * @brief Her koruma bitinin hangi yönü kapattığı ve arıza geçince kendiliğinden mi komutla mı açıldığı.
 * Beklenen tablo koddaki maskelerden değil karar kayıtlarından yazılmıştır.
 * Kartta sınanacaklar: KART_TESTLERI 44 (sensör arızaları), 47 (kendiliğinden açılan / komut bekleyen arızalar).
 */

#include "sm_helpers.h"

BMS_TEST(sm_034, "T-APP-SM-034", "CELL_OV biti CHG'yi kapatır, DSG açık kalır",
         "REQ-PRT-003, REQ-PRT-002, K-15, K-28")
{
    sm_open_all();
    sm.faults = PROT_CELL_OV;

    sm_step(1U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_035, "T-APP-SM-035", "CELL_OV geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-003, REQ-PRT-002, K-15, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CELL_OV;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_036, "T-APP-SM-036", "CELL_UV biti DSG'yi kapatır, CHG açık kalır",
         "REQ-PRT-004, K-15, K-28")
{
    sm_open_all();
    sm.faults = PROT_CELL_UV;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_037, "T-APP-SM-037", "CELL_UV geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-004, K-15, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CELL_UV;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_038, "T-APP-SM-038", "CHG_UT biti CHG'yi kapatır, DSG açık kalır",
         "REQ-PRT-009, K-15, K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_UT;

    sm_step(1U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_039, "T-APP-SM-039", "CHG_UT geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-009, K-15, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CHG_UT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_040, "T-APP-SM-040", "CHG_OT biti CHG'yi kapatır, DSG açık kalır",
         "REQ-PRT-009, REQ-PRT-002, K-15, K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_OT;

    sm_step(1U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_041, "T-APP-SM-041", "CHG_OT geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-009, REQ-PRT-002, K-15, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CHG_OT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_042, "T-APP-SM-042", "DSG_UT biti iki yönü de kapatır",
         "REQ-PRT-007, K-28")
{
    sm_open_all();
    sm.faults = PROT_DSG_UT;

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_043, "T-APP-SM-043", "DSG_UT geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-007, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_DSG_UT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_044, "T-APP-SM-044", "DSG_OT biti iki yönü de kapatır",
         "REQ-PRT-007, REQ-PRT-002, K-28")
{
    sm_open_all();
    sm.faults = PROT_DSG_OT;

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_045, "T-APP-SM-045", "DSG_OT geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-007, REQ-PRT-002, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_DSG_OT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_046, "T-APP-SM-046", "I2T biti DSG'yi kapatır, CHG açık kalır",
         "REQ-PRT-010, K-28")
{
    sm_open_all();
    sm.faults = PROT_I2T;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_047, "T-APP-SM-047", "I2T geçince kapanan yön komutsuz yeniden açılır",
         "REQ-PRT-010, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_I2T;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_048, "T-APP-SM-048", "OC_INST biti DSG'yi kapatır, CHG açık kalır",
         "REQ-PRT-006, K-28")
{
    sm_open_all();
    sm.faults = PROT_OC_INST;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_049, "T-APP-SM-049", "OC_INST geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-006, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_OC_INST;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_050, "T-APP-SM-050", "ADC_FAULT biti DSG'yi kapatır, CHG açık kalır",
         "REQ-PRT-012, K-28")
{
    sm_open_all();
    sm.faults = PROT_ADC_FAULT;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_051, "T-APP-SM-051", "ADC_FAULT geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-012, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_ADC_FAULT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_052, "T-APP-SM-052", "SHUNT_OPEN biti iki yönü de kapatır",
         "REQ-PRT-012, K-28")
{
    sm_open_all();
    sm.faults = PROT_SHUNT_OPEN;

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_053, "T-APP-SM-053", "SHUNT_OPEN geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-012, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_SHUNT_OPEN;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_054, "T-APP-SM-054", "CHG_OC biti CHG'yi kapatır, DSG açık kalır",
         "REQ-PRT-011, K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_OC;

    sm_step(1U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_055, "T-APP-SM-055", "CHG_OC geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-011, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CHG_OC;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(0, 1, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_056, "T-APP-SM-056", "CHG_TIMEOUT biti CHG'yi kapatır, DSG açık kalır",
         "REQ-PRT-008, K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_TIMEOUT;

    sm_step(1U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_057, "T-APP-SM-057", "CHG_TIMEOUT geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-008, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_CHG_TIMEOUT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(0, 1, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_058, "T-APP-SM-058", "BQ_FAULT biti iki yönü de kapatır",
         "REQ-SW-017, REQ-PRT-012, K-28")
{
    sm_open_all();
    sm.faults = PROT_BQ_FAULT;

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_059, "T-APP-SM-059", "BQ_FAULT geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-SW-017, REQ-PRT-012, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_BQ_FAULT;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_060, "T-APP-SM-060", "BQ_ALARM biti iki yönü de kapatır",
         "REQ-PRT-012, K-28, K-32")
{
    sm_open_all();
    sm.faults = PROT_BQ_ALARM;

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_061, "T-APP-SM-061", "BQ_ALARM geçince kapanan yön kendiliğinden açılmaz, komut bekler",
         "REQ-PRT-012, K-28, K-32, KART_TESTLERI 47")
{
    sm_open_all();
    sm.faults = PROT_BQ_ALARM;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);
    sm_step(5U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_062, "T-APP-SM-062", "Bit sürdükçe FET kapalı kalır: 10 s boyunca hiç yeniden açılmaz",
         "REQ-PRT-002, K-28")
{
    sm_open_all();
    sm.faults = PROT_CELL_OV | PROT_CELL_UV;

    sm_run(10000U);

    CHECK_FETS(0, 0, 0);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_CHG], 1U);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_DSG], 1U);
}

BMS_TEST(sm_063, "T-APP-SM-063", "Koruma maskesinde tanımsız bitler hiçbir FET'i kapatmaz",
         "altyapı")
{
    sm_open_all();
    sm.faults = ~(PROT_I2T | PROT_OC_INST | PROT_ADC_FAULT | PROT_SHUNT_OPEN | UINT32_C(0x0003FF00));

    sm_step(1U);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_064, "T-APP-SM-064", "CELL_OV ve CELL_UV birlikteyken biri geçince yalnız o yön geri açılır",
         "REQ-PRT-003, REQ-PRT-004, K-28")
{
    sm_open_all();
    sm.faults = PROT_CELL_OV | PROT_CELL_UV;
    sm_step(1U);

    sm.faults = PROT_CELL_UV;
    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_065, "T-APP-SM-065", "Komut bekleyen arıza geçici arızadan önce geçse de o yön komutsuz açılmaz",
         "K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_OC | PROT_CELL_OV;
    sm_step(1U);
    sm.faults = PROT_CELL_OV;
    sm_step(1U);

    sm.faults = 0U;
    sm_run(100U);

    CHECK_FETS(0, 1, 0);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_066, "T-APP-SM-066", "Bir çağrılık kısa OC_INST darbesi de mandallanır",
         "REQ-PRT-006, K-28")
{
    sm_open_all();
    sm.faults = PROT_OC_INST;
    sm_step(1U);
    sm.faults = 0U;

    sm_run(5000U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_067, "T-APP-SM-067", "Arıza sürerken gelen ON reddedilir; arıza geçince ikinci ON gerekir",
         "REQ-SYS-024, K-28")
{
    sm_open_all();
    sm.faults = PROT_BQ_FAULT;
    sm_command(CMD_ALL_ON);
    CHECK_FETS(0, 0, 0);

    sm.faults = 0U;
    sm_run(100U);
    CHECK_FETS(0, 0, 0);

    sm_command(CMD_ALL_ON);
    sm_step(5U);
    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_068, "T-APP-SM-068", "Arıza ile ON aynı çağrıda gelirse FET açılmaz",
         "REQ-SYS-024, K-28")
{
    sm_boot();
    sm.faults = PROT_CELL_OV | PROT_CELL_UV;
    sm.command = CMD_ALL_ON;

    sm_step(0U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
}

BMS_TEST(sm_069, "T-APP-SM-069", "Şarj tarafı komut beklemesi CHG ON ile silinir, DSG ON ile silinmez",
         "K-28")
{
    sm_open_all();
    sm.faults = PROT_CHG_OC;
    sm_step(1U);
    sm.faults = 0U;

    sm_command(CMD_DSG_ON);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_CHG_ON);
    CHECK_FALSE(statemachine_fault_waiting());
    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_070, "T-APP-SM-070", "Deşarj tarafı komut beklemesi DSG ON ile silinir, CHG ON ile silinmez",
         "K-28")
{
    sm_open_all();
    sm.faults = PROT_OC_INST;
    sm_step(1U);
    sm.faults = 0U;

    sm_command(CMD_CHG_ON);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_DSG_ON);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_071, "T-APP-SM-071", "Arıza beklemesi sırasında gelen OFF bekleme göstergesini silmez",
         "K-28")
{
    sm_open_all();
    sm.faults = PROT_BQ_FAULT;
    sm_step(1U);
    sm.faults = 0U;

    sm_command(CMD_ALL_OFF);

    CHECK_TRUE(statemachine_fault_waiting());
}
