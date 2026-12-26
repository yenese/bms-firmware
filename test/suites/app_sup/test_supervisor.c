/** @file test_supervisor.c
 *
 * @brief supervisor: IWDG başlatma ve besleme, 1 Hz nabız LED'i, görevler canlı değilken davranış.
 * Heartbeat bitlerinin (ProtFast, Afe, StateMachine, Estimation) birleştirilmesi bms/system/system.c'dedir ve
 * PC'de sınanmaz; burada yalnız birleşik sonucun etkisi sınanır.
 * Kartta sınanacaklar: KART_TESTLERI 29 (nabız LED'i), 30 (görev takılınca reset), 31 (IWDG süresi),
 * 32 (debug durdurma), 56 (Afe - Supervisor zaman payı).
 */

#include "bms_test.h"
#include "bsp_gpio.h"
#include "fake_bsp.h"
#include "supervisor.h"

static void run_turns(bool alive, uint32_t turns)
{
    uint32_t i;

    for (i = 0U; i < turns; i++)
    {
        supervisor_step(alive, 0U, i * 100U);
    }
}

BMS_TEST(sup_001, "T-APP-SUP-001", "supervisor_init IWDG'yi bir kez başlatır ve beslemez",
         "REQ-SW-016, K-24")
{
    CHECK_EQ_INT(supervisor_init(), BMS_OK);

    CHECK_EQ_UINT(fake_iwdg.start_count, 1U);
    CHECK_EQ_UINT(fake_iwdg.feed_count, 0U);
}

BMS_TEST(sup_002, "T-APP-SUP-002", "IWDG başlatılamazsa hata kodu çağırana döner", "REQ-SW-010, REQ-SW-016")
{
    fake_iwdg.start_status = BMS_ERR_TIMEOUT;

    CHECK_EQ_INT(supervisor_init(), BMS_ERR_TIMEOUT);
}

BMS_TEST(sup_003, "T-APP-SUP-003", "Kritik görevler canlıyken her turda IWDG bir kez beslenir",
         "REQ-SW-016, REQ-SW-023, K-24")
{
    (void)supervisor_init();

    run_turns(true, 7U);

    CHECK_EQ_UINT(fake_iwdg.feed_count, 7U);
}

BMS_TEST(sup_004, "T-APP-SUP-004", "Kritik görev biti eksikken IWDG hiç beslenmez",
         "REQ-SW-016, REQ-SYS-018, K-24, KART_TESTLERI 30")
{
    (void)supervisor_init();

    run_turns(false, 50U);

    CHECK_EQ_UINT(fake_iwdg.feed_count, 0U);
}

BMS_TEST(sup_005, "T-APP-SUP-005", "Görevler canlı değilken nabız LED'i durur", "K-24, KART_TESTLERI 30")
{
    (void)supervisor_init();

    run_turns(false, 50U);

    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 0U);
}

BMS_TEST(sup_006, "T-APP-SUP-006", "Nabız LED'i 4 turda değişmez, 5. turda bir kez değişir",
         "K-24, KART_TESTLERI 29")
{
    (void)supervisor_init();

    run_turns(true, 4U);
    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 0U);
    run_turns(true, 1U);

    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 1U);
    CHECK_TRUE(fake_gpio.led[LED_HEARTBEAT]);
}

BMS_TEST(sup_007, "T-APP-SUP-007", "100 ms turla 10 s'de LED 20 kez değişir (1 Hz)", "K-24, KART_TESTLERI 29")
{
    (void)supervisor_init();

    run_turns(true, 100U);

    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 20U);
    CHECK_FALSE(fake_gpio.led[LED_HEARTBEAT]);
}

BMS_TEST(sup_008, "T-APP-SUP-008", "Eksik heartbeat turu nabız sayacını ilerletmez, sıfırlamaz da", "K-24")
{
    (void)supervisor_init();
    run_turns(true, 3U);
    run_turns(false, 10U);
    run_turns(true, 1U);
    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 0U);

    run_turns(true, 1U);

    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 1U);
}

BMS_TEST(sup_009, "T-APP-SUP-009", "Heartbeat geri gelince besleme yeniden başlar", "REQ-SW-016, K-24")
{
    (void)supervisor_init();
    run_turns(true, 2U);
    run_turns(false, 3U);

    run_turns(true, 2U);

    CHECK_EQ_UINT(fake_iwdg.feed_count, 4U);
}

BMS_TEST(sup_010, "T-APP-SUP-010", "Aktif koruma arızaları IWDG beslemesini durdurmaz", "REQ-SW-016, K-24")
{
    (void)supervisor_init();

    supervisor_step(true, ~UINT32_C(0), 0U);

    CHECK_EQ_UINT(fake_iwdg.feed_count, 1U);
}

BMS_TEST(sup_011, "T-APP-SUP-011", "supervisor_init yeniden çağrılınca nabız sayacı sıfırlanır", "altyapı")
{
    (void)supervisor_init();
    run_turns(true, 4U);

    (void)supervisor_init();
    run_turns(true, 4U);

    CHECK_EQ_UINT(fake_gpio.led_toggle_count[LED_HEARTBEAT], 0U);
}

BMS_TEST(sup_012, "T-APP-SUP-012", "Besleme hatası LED güncellemesini durdurmaz", "REQ-SW-010, REQ-SW-016")
{
    (void)supervisor_init();
    fake_iwdg.feed_status = BMS_ERR_STATE;

    supervisor_step(true, PROT_CELL_OV, 0U);

    CHECK_EQ_UINT(fake_iwdg.feed_count, 0U);
    CHECK_TRUE(fake_gpio.led[LED_FAULT]);
}

BMS_TEST(sup_013, "T-APP-SUP-013", "Görevler canlı değilken de durum LED'leri güncellenir",
         "REQ-COM-002, K-28")
{
    (void)supervisor_init();
    fake_gpio.fet[FET_DSG] = true;

    supervisor_step(false, PROT_CELL_OV, 0U);

    CHECK_TRUE(fake_gpio.led[LED_DSG]);
    CHECK_TRUE(fake_gpio.led[LED_FAULT]);
}

BMS_TEST(sup_014, "T-APP-SUP-014", "supervisor_step hiçbir FET'e ve PC10'a dokunmaz", "REQ-SYS-003, K-28")
{
    (void)supervisor_init();

    run_turns(true, 20U);

    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_off_count[FET_DSG], 0U);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_CHG] + fake_gpio.fet_off_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}
