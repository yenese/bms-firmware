/** @file test_leds.c
 *
 * @brief Durum LED'leri: DSG, CHG, BAL ve arıza LED'inin desenleri ve önceliği; gerçek statemachine ve
 * balancing modülleriyle birlikte.
 * Kartta sınanacaklar: KART_TESTLERI 53 (LED davranışları; PE2-PE4 şemada henüz bağlı değil).
 */

#include <string.h>

#include "bms_test.h"
#include "balancing.h"
#include "bsp_gpio.h"
#include "fake_bsp.h"
#include "leds.h"
#include "statemachine.h"

static sm_data_t sm;

BMS_TEST_SETUP()
{
    memset(&sm, 0, sizeof(sm));
    sm.now_ms = 1000U;
    sm.adc_valid = true;
    sm.bq_valid = true;
}

static void sm_step(uint32_t dt_ms, prot_faults_t faults, sm_command_t command)
{
    sm.now_ms += dt_ms;
    sm.faults = faults;
    sm.command = command;
    statemachine_step(&sm);
}

static void latch_fault_and_clear(void)
{
    statemachine_init(false, false);
    sm_step(0U, 0U, CMD_NONE);
    sm_step(5U, PROT_OC_INST, CMD_NONE);
    sm_step(5U, 0U, CMD_NONE);
}

static bool fault_led_at(prot_faults_t faults, bms_time_ms_t now_ms)
{
    leds_step(faults, now_ms);
    return fake_gpio.led[LED_FAULT];
}

static void check_wait_blink(void)
{
    CHECK_TRUE(fault_led_at(0U, 0U));
    CHECK_TRUE(fault_led_at(0U, 499U));
    CHECK_FALSE(fault_led_at(0U, 500U));
    CHECK_FALSE(fault_led_at(0U, 999U));
    CHECK_TRUE(fault_led_at(0U, 1000U));
}

BMS_TEST(led_001, "T-APP-LED-001", "Sorun yokken arıza, DSG, CHG ve BAL LED'leri sönüktür",
         "REQ-COM-002, K-28, KART_TESTLERI 53")
{
    uint32_t now;

    for (now = 0U; now < 2000U; now += 100U)
    {
        leds_step(0U, now);
        CHECK_FALSE(fake_gpio.led[LED_FAULT]);
        CHECK_FALSE(fake_gpio.led[LED_DSG]);
        CHECK_FALSE(fake_gpio.led[LED_CHG]);
        CHECK_FALSE(fake_gpio.led[LED_BAL]);
    }
}

BMS_TEST(led_002, "T-APP-LED-002", "DSG FET açıkken yalnız DSG LED'i sabit yanar, kapanınca söner",
         "K-28, KART_TESTLERI 53")
{
    fake_gpio.fet[FET_DSG] = true;
    leds_step(0U, 0U);
    CHECK_TRUE(fake_gpio.led[LED_DSG]);
    CHECK_FALSE(fake_gpio.led[LED_CHG]);
    leds_step(0U, 700U);
    CHECK_TRUE(fake_gpio.led[LED_DSG]);
    fake_gpio.fet[FET_DSG] = false;

    leds_step(0U, 800U);

    CHECK_FALSE(fake_gpio.led[LED_DSG]);
}

BMS_TEST(led_003, "T-APP-LED-003", "CHG FET açıkken yalnız CHG LED'i sabit yanar, kapanınca söner",
         "K-28, KART_TESTLERI 53")
{
    fake_gpio.fet[FET_CHG] = true;
    leds_step(0U, 0U);
    CHECK_TRUE(fake_gpio.led[LED_CHG]);
    CHECK_FALSE(fake_gpio.led[LED_DSG]);
    fake_gpio.fet[FET_CHG] = false;

    leds_step(0U, 100U);

    CHECK_FALSE(fake_gpio.led[LED_CHG]);
}

BMS_TEST(led_004, "T-APP-LED-004", "Yalnız PRECHG açıkken DSG ve CHG LED'leri sönüktür", "K-28")
{
    fake_gpio.fet[FET_PRECHG] = true;

    leds_step(0U, 0U);

    CHECK_FALSE(fake_gpio.led[LED_DSG]);
    CHECK_FALSE(fake_gpio.led[LED_CHG]);
}

BMS_TEST(led_005, "T-APP-LED-005", "Dengeleme aktifken BAL LED'i ölçüm duraklamasında da yanık kalır",
         "REQ-HW-007, K-28, KART_TESTLERI 53")
{
    meas_bq_t bq;
    uint32_t i;

    memset(&bq, 0, sizeof(bq));
    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        bq.cell_mv[i] = 3350U;
    }
    bq.cell_mv[0] = 3380U;
    bq.temp_dc[MEAS_TEMP_TS1] = 250;
    bq.valid = true;
    balancing_step(&bq, 0U, 0U);
    leds_step(0U, 0U);
    CHECK_TRUE(fake_gpio.led[LED_BAL]);

    balancing_step(&bq, 0U, 10000U);
    CHECK_FALSE(fake_pwm.on);
    leds_step(0U, 10000U);
    CHECK_TRUE(fake_gpio.led[LED_BAL]);

    balancing_step(&bq, PROT_CELL_OV, 10001U);
    leds_step(0U, 10001U);

    CHECK_FALSE(fake_gpio.led[LED_BAL]);
}

BMS_TEST(led_006, "T-APP-LED-006", "Herhangi bir arıza biti varken arıza LED'i sabit yanar",
         "REQ-COM-002, K-28, KART_TESTLERI 53")
{
    uint32_t bit;
    uint32_t now;

    for (bit = 0U; bit < 32U; bit++)
    {
        for (now = 0U; now < 1200U; now += 100U)
        {
            CHECK_TRUE(fault_led_at(UINT32_C(1) << bit, now));
        }
    }
}

BMS_TEST(led_007, "T-APP-LED-007", "Geçici arıza geçince komut beklemesi yoksa arıza LED'i söner", "K-28")
{
    CHECK_TRUE(fault_led_at(PROT_CELL_OV, 0U));

    CHECK_FALSE(fault_led_at(0U, 100U));
}

BMS_TEST(led_008, "T-APP-LED-008", "PC6 = 1 iken arıza LED'i 100 ms yanık 100 ms sönük (5 Hz) yanıp söner",
         "REQ-HW-011, REQ-COM-002, K-28, KART_TESTLERI 53")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    CHECK_TRUE(fault_led_at(0U, 0U));
    CHECK_TRUE(fault_led_at(0U, 99U));
    CHECK_FALSE(fault_led_at(0U, 100U));
    CHECK_FALSE(fault_led_at(0U, 199U));
    CHECK_TRUE(fault_led_at(0U, 200U));
}

BMS_TEST(led_009, "T-APP-LED-009", "100 ms'lik Supervisor turunda 5 Hz deseni her turda değişir",
         "K-28, KART_TESTLERI 53")
{
    uint32_t turn;

    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    for (turn = 0U; turn < 20U; turn++)
    {
        CHECK_EQ_INT(fault_led_at(0U, 5000U + (turn * 100U)), (turn % 2U) == 0U);
    }
}

BMS_TEST(led_010, "T-APP-LED-010", "PC6 = 1 aktif arıza bitinden önceliklidir: 5 Hz sürer", "K-28")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    CHECK_FALSE(fault_led_at(PROT_BQ_FAULT, 100U));
    CHECK_TRUE(fault_led_at(PROT_BQ_FAULT, 200U));
}

BMS_TEST(led_011, "T-APP-LED-011", "PC6 = 1 komut beklemesinden önceliklidir: 5 Hz sürer", "K-28")
{
    latch_fault_and_clear();
    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    CHECK_FALSE(fault_led_at(0U, 100U));
    CHECK_TRUE(fault_led_at(0U, 200U));
    CHECK_FALSE(fault_led_at(0U, 300U));
}

BMS_TEST(led_012, "T-APP-LED-012", "Aktif arıza komut beklemesinden önceliklidir: sabit yanar", "K-28")
{
    latch_fault_and_clear();

    CHECK_TRUE(fault_led_at(PROT_CELL_OV, 500U));
    CHECK_TRUE(fault_led_at(PROT_CELL_OV, 999U));
}

BMS_TEST(led_013, "T-APP-LED-013", "Mandallı arıza geçip komut beklerken arıza LED'i 1 Hz yanıp söner",
         "REQ-COM-002, K-28, KART_TESTLERI 53")
{
    latch_fault_and_clear();

    check_wait_blink();
}

BMS_TEST(led_014, "T-APP-LED-014", "Beklenen ON komutu kabul edilince 1 Hz biter ve LED söner", "K-28")
{
    latch_fault_and_clear();

    sm_step(1U, 0U, CMD_DSG_ON);

    CHECK_FALSE(fault_led_at(0U, 0U));
}

BMS_TEST(led_015, "T-APP-LED-015", "PC6 düştükten sonra komut beklendiği için 1 Hz yanıp söner",
         "REQ-HW-011, K-28, KART_TESTLERI 53")
{
    statemachine_init(false, false);
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    sm_step(0U, 0U, CMD_NONE);
    fake_gpio.pin[PIN_L2_FAULT] = 0U;
    sm_step(5U, 0U, CMD_NONE);

    check_wait_blink();
}

BMS_TEST(led_016, "T-APP-LED-016", "Ön şarj zaman aşımından sonra arıza LED'i 1 Hz yanıp söner", "K-28")
{
    statemachine_init(false, false);
    sm.pack_n_mv = 26400U;
    sm_step(0U, 0U, CMD_NONE);
    sm_step(100U, 0U, CMD_NONE);

    check_wait_blink();
}

BMS_TEST(led_017, "T-APP-LED-017", "Watchdog resetinden sonra ON beklenirken arıza LED'i 1 Hz yanıp söner",
         "REQ-COM-002, K-28")
{
    statemachine_init(true, false);

    check_wait_blink();
}

BMS_TEST(led_018, "T-APP-LED-018", "Elle CHG/DSG OFF arıza sayılmaz: arıza LED'i sönük kalır",
         "K-28, KART_TESTLERI 53")
{
    statemachine_init(false, false);
    sm_step(0U, 0U, CMD_NONE);
    sm_step(5U, 0U, CMD_ALL_OFF);
    leds_step(0U, 0U);

    CHECK_FALSE(fake_gpio.led[LED_FAULT]);
    CHECK_FALSE(fake_gpio.led[LED_DSG]);
    CHECK_FALSE(fake_gpio.led[LED_CHG]);
}

BMS_TEST(led_019, "T-APP-LED-019", "Açılış kalibrasyonu sürerken arıza LED'i sönüktür", "K-30")
{
    statemachine_init(false, true);
    sm_step(0U, 0U, CMD_NONE);
    sm_step(1000U, 0U, CMD_NONE);

    CHECK_FALSE(fault_led_at(0U, 0U));
}

BMS_TEST(led_020, "T-APP-LED-020", "leds_step nabız LED'ine, FET'lere ve PC10'a dokunmaz", "REQ-SYS-003, K-24")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;

    leds_step(PROT_BQ_FAULT, 0U);

    CHECK_EQ_UINT(fake_gpio.led_on_count[LED_HEARTBEAT] + fake_gpio.led_off_count[LED_HEARTBEAT] +
                  fake_gpio.led_toggle_count[LED_HEARTBEAT], 0U);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_off_count[FET_DSG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}
