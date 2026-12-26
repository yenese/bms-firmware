/** @file test_sm_boot.c
 *
 * @brief statemachine açılışı: normal açılış, watchdog resetinde komut bekleme, geçersiz veri, NULL.
 * Kartta sınanacaklar: KART_TESTLERI 36 (reset sırasında FET pinleri), 45 (açılış sırası), 74 (watchdog reseti).
 */

#include "sm_helpers.h"

BMS_TEST(sm_001, "T-APP-SM-001", "Yalnız init çağrılınca hiçbir FET'e dokunulmaz, hepsi kapalı kalır",
         "REQ-SYS-018, REQ-SW-026, K-28, KART_TESTLERI 45")
{
    sm_boot();

    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_CHG] + fake_gpio.fet_on_count[FET_DSG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.fet_off_count[FET_CHG] + fake_gpio.fet_off_count[FET_DSG] +
                  fake_gpio.fet_off_count[FET_PRECHG], 0U);
    CHECK_FALSE(statemachine_fault_waiting());
    CHECK_FALSE(statemachine_prechg_timed_out());
    CHECK_FALSE(statemachine_latch_reset_busy());
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
}

BMS_TEST(sm_002, "T-APP-SM-002", "Normal açılışta ilk geçerli veride CHG açılır ve DSG ön şarjla açılmaya başlar",
         "REQ-SW-026, K-28, KART_TESTLERI 45")
{
    sm_boot();
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_step(0U);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_003, "T-APP-SM-003", "Ölçüm hiç geçerli olmazsa 60 s sonunda da hiçbir FET açılmaz",
         "REQ-SW-025, REQ-SW-026, K-28, KART_TESTLERI 45")
{
    sm_boot();
    sm.adc_valid = false;
    sm.bq_valid = false;

    sm_run(60000U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
}

BMS_TEST(sm_004, "T-APP-SM-004", "Yalnız ADC verisi geçersizken hiçbir FET açılmaz, geçerli olunca açılır",
         "REQ-SW-025, K-28")
{
    sm_boot();
    sm.adc_valid = false;
    sm_run(100U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm.adc_valid = true;
    sm.pack_n_mv = PACK_UNCHARGED_MV;
    sm_step(1U);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_005, "T-APP-SM-005", "Yalnız BQ verisi geçersizken hiçbir FET açılmaz, geçerli olunca açılır",
         "REQ-SW-025, REQ-SW-017, K-28")
{
    sm_boot();
    sm.bq_valid = false;
    sm_run(100U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm.bq_valid = true;
    sm.pack_n_mv = PACK_UNCHARGED_MV;
    sm_step(1U);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_006, "T-APP-SM-006", "Watchdog resetinden sonra geçerli veride de iki yön kapalı kalır, ON bekler",
         "REQ-SYS-018, REQ-SW-016, K-28, KART_TESTLERI 74")
{
    statemachine_init(true, false);

    sm_run(5000U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_007, "T-APP-SM-007", "Watchdog resetinden sonra CHG ON yalnız şarjı açar, deşarj komut beklemeye devam eder",
         "K-28, KART_TESTLERI 74")
{
    statemachine_init(true, false);

    sm_command(CMD_CHG_ON);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_008, "T-APP-SM-008", "Watchdog resetinden sonra DSG ON deşarjı ön şarjla açar, şarj komut bekler",
         "K-28, KART_TESTLERI 74")
{
    statemachine_init(true, false);
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_command(CMD_DSG_ON);

    CHECK_FETS(0, 0, 1);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_009, "T-APP-SM-009", "Watchdog resetinden sonra ALL ON iki yönü açar ve bekleme bayrağı silinir",
         "K-28, KART_TESTLERI 74")
{
    statemachine_init(true, false);

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_010, "T-APP-SM-010", "Watchdog resetinden sonra veri geçersizken gelen ON reddedilir ve hatırlanmaz",
         "REQ-SW-025, K-28")
{
    statemachine_init(true, false);
    sm.bq_valid = false;
    sm_command(CMD_ALL_ON);

    sm.bq_valid = true;
    sm_run(100U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_011, "T-APP-SM-011", "statemachine_step(NULL) hiçbir pini okumaz ve hiçbir FET'e dokunmaz",
         "REQ-SW-010, K-28")
{
    sm_boot();
    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    statemachine_step(NULL);

    CHECK_EQ_UINT(fake_gpio.pin_read_count[PIN_L2_FAULT], 0U);
    CHECK_EQ_UINT(fake_gpio.fet_off_count[FET_DSG], 0U);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG], 0U);
}

BMS_TEST(sm_012, "T-APP-SM-012", "Açılışta engelli yön açılmaz, diğer yön açılır",
         "REQ-SW-026, K-28")
{
    sm_boot();
    sm.faults = PROT_CELL_OV;

    sm_step(0U);
    sm_step(5U);

    CHECK_FETS(0, 1, 0);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_CHG], 0U);
}

BMS_TEST(sm_013, "T-APP-SM-013", "Açılışta Katman 2 tetikliyse hiçbir FET açılmaz ve PC6 düşse de komut beklenir",
         "REQ-HW-010, REQ-HW-011, K-28")
{
    sm_boot();
    sm_l2(true);
    sm_step(0U);
    sm_l2(false);

    sm_run(1000U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    CHECK_TRUE(statemachine_fault_waiting());
}
