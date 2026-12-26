/** @file test_sm_l2.c
 *
 * @brief Katman 2 (PC6) tepkisi ve mandal silme (PC10): koşullar, süreler, deneme sınırı, darbe sırasında kapalılık.
 * Kartta sınanacaklar: KART_TESTLERI 48 (PC6 tepki süresi), 71 (PC10 darbesi ve mandalın silinmesi).
 */

#include "sm_helpers.h"

static void open_and_trip(void)
{
    sm_open_all();
    sm_latch_trip_and_wait();
}

BMS_TEST(sm_101, "T-APP-SM-101", "PC6 = 1 olduğu çağrıda üç FET kapanır ve iki yön komut bekler",
         "REQ-SYS-003, REQ-HW-011, K-28, KART_TESTLERI 48")
{
    sm_open_all();
    sm_l2(true);

    sm_step(1U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_102, "T-APP-SM-102", "PC6 düşse de hiçbir FET kendiliğinden açılmaz",
         "REQ-HW-010, K-28, KART_TESTLERI 48")
{
    sm_open_all();
    sm_l2(true);
    sm_step(1U);
    sm_l2(false);

    sm_run(5000U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_103, "T-APP-SM-103", "PC6 düştükten sonra ALL ON iki yönü ön şarjla açar", "REQ-HW-010, K-28")
{
    sm_open_all();
    sm_l2(true);
    sm_step(1U);
    sm_l2(false);
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_command(CMD_ALL_ON);

    CHECK_FETS(1, 0, 1);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_104, "T-APP-SM-104", "Tetiklenmeden 2999 ms sonra LATCH_RESET reddedilir",
         "REQ-HW-010, REQ-SYS-024, K-28, KART_TESTLERI 71")
{
    sm_open_all();
    sm_l2(true);
    sm_step(1U);
    sm.command = CMD_LATCH_RESET;

    sm_step(2999U);

    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
}

BMS_TEST(sm_105, "T-APP-SM-105", "Tetiklenmeden 3000 ms sonra LATCH_RESET kabul edilir ve PC10 yükselir",
         "REQ-HW-010, REQ-HW-011, K-28, KART_TESTLERI 71")
{
    sm_open_all();
    sm_l2(true);
    sm_step(1U);
    sm.command = CMD_LATCH_RESET;

    sm_step(3000U);

    CHECK_TRUE(fake_gpio.latch_reset);
    CHECK_TRUE(statemachine_latch_reset_busy());
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_106, "T-APP-SM-106", "PC10 darbesi 9 ms'de sürer, 10 ms'de biter",
         "REQ-HW-010, K-28, KART_TESTLERI 71")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);

    sm_step(9U);
    CHECK_TRUE(fake_gpio.latch_reset);
    sm_step(1U);

    CHECK_FALSE(fake_gpio.latch_reset);
    CHECK_EQ_UINT(fake_gpio.latch_reset_pulse_count, 1U);
    CHECK_TRUE(statemachine_latch_reset_busy());
}

BMS_TEST(sm_107, "T-APP-SM-107", "Darbeden sonra 4 ms'de sıra sürer, 5 ms'de biter",
         "REQ-HW-010, K-28")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);
    sm_step(10U);

    sm_step(4U);
    CHECK_TRUE(statemachine_latch_reset_busy());
    sm_step(1U);

    CHECK_FALSE(statemachine_latch_reset_busy());
}

BMS_TEST(sm_108, "T-APP-SM-108", "Mandal darbe sırasında silinince sıra bitmeden gelen ON reddedilir, FET açılmaz",
         "REQ-HW-011, REQ-SYS-024, K-28, KART_TESTLERI 71")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);
    sm_l2(false);

    sm_command(CMD_ALL_ON);
    sm_step(10U);
    sm_command(CMD_ALL_ON);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_latch_reset_busy());
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_109, "T-APP-SM-109", "Silinen mandal FET açmaz; iki yön ON komutu bekler",
         "REQ-HW-010, K-28, KART_TESTLERI 71")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);
    sm_l2(false);
    sm_step(10U);
    sm_step(5U);

    sm_run(5000U);

    CHECK_FETS(0, 0, 0);
    CHECK_TRUE(statemachine_fault_waiting());

    sm_command(CMD_ALL_ON);
    sm_step(5U);
    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_110, "T-APP-SM-110", "Sıranın bittiği çağrıda gelen ON kabul edilir", "K-28")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);
    sm_l2(false);
    sm_step(10U);

    sm.command = CMD_CHG_ON;
    sm_step(5U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_111, "T-APP-SM-111", "Başarısız denemeden sonra 2999 ms'de yeni deneme reddedilir, 3000 ms'de kabul edilir",
         "REQ-HW-010, K-28, KART_TESTLERI 71")
{
    open_and_trip();
    sm_latch_full_sequence();

    sm.command = CMD_LATCH_RESET;
    sm_step(2999U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
    sm.command = CMD_LATCH_RESET;
    sm_step(1U);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 2U);
    CHECK_TRUE(fake_gpio.latch_reset);
}

BMS_TEST(sm_112, "T-APP-SM-112", "Üç denemeden sonra dördüncü LATCH_RESET reddedilir",
         "REQ-HW-010, REQ-SYS-024, K-28, KART_TESTLERI 71")
{
    uint32_t i;

    open_and_trip();
    for (i = 0U; i < 3U; i++)
    {
        sm_latch_full_sequence();
        sm_step(3000U);
    }
    sm_command(CMD_LATCH_RESET);
    sm_step(100000U);
    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 3U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 3U);
    CHECK_FALSE(fake_gpio.latch_reset);
}

BMS_TEST(sm_113, "T-APP-SM-113", "Deneme sayacı mandal silinip yeniden tetiklense de sıfırlanmaz",
         "REQ-HW-010, K-28")
{
    uint32_t i;

    sm_open_all();
    for (i = 0U; i < 4U; i++)
    {
        sm_latch_trip_and_wait();
        sm_command(CMD_LATCH_RESET);
        sm_l2(false);
        sm_step(10U);
        sm_step(5U);
    }

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 3U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 3U);
}

BMS_TEST(sm_114, "T-APP-SM-114", "Yeni tetiklenme 3 s beklemeyi baştan başlatır", "REQ-HW-010, K-28")
{
    open_and_trip();
    sm_l2(false);
    sm_step(1U);
    sm_l2(true);
    sm_step(1U);

    sm.command = CMD_LATCH_RESET;
    sm_step(2999U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    sm.command = CMD_LATCH_RESET;
    sm_step(1U);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_115, "T-APP-SM-115", "Açılışta zaten tetikli mandal için 3 s ilk çağrıdan sayılır", "REQ-HW-010, K-28")
{
    sm_boot();
    sm_l2(true);
    sm_step(0U);

    sm.command = CMD_LATCH_RESET;
    sm_step(2999U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    sm.command = CMD_LATCH_RESET;
    sm_step(1U);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_116, "T-APP-SM-116", "Akım +1999 mA iken LATCH_RESET kabul edilir", "REQ-HW-011, K-28")
{
    open_and_trip();
    sm.adc_current_ma = 1999;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_117, "T-APP-SM-117", "Akım +2000 mA iken LATCH_RESET reddedilir", "REQ-HW-011, K-28")
{
    open_and_trip();
    sm.adc_current_ma = 2000;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    CHECK_FALSE(fake_gpio.latch_reset);
}

BMS_TEST(sm_118, "T-APP-SM-118", "Akım -1999 mA iken LATCH_RESET kabul edilir", "REQ-HW-011, K-28")
{
    open_and_trip();
    sm.adc_current_ma = -1999;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_119, "T-APP-SM-119", "Akım -2000 mA iken LATCH_RESET reddedilir", "REQ-HW-011, K-28")
{
    open_and_trip();
    sm.adc_current_ma = -2000;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
}

BMS_TEST(sm_120, "T-APP-SM-120", "Koruma maskesinde herhangi bir bit varken LATCH_RESET reddedilir",
         "REQ-HW-011, REQ-SYS-024, K-28")
{
    uint32_t bit;

    open_and_trip();
    for (bit = 0U; bit < 32U; bit++)
    {
        sm.faults = UINT32_C(1) << bit;
        sm_command(CMD_LATCH_RESET);
        CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    }
}

BMS_TEST(sm_121, "T-APP-SM-121", "ADC ölçümü geçersizken LATCH_RESET reddedilir", "REQ-HW-011, REQ-SW-025, K-28")
{
    open_and_trip();
    sm.adc_valid = false;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
}

BMS_TEST(sm_122, "T-APP-SM-122", "BQ ölçümü geçersizken LATCH_RESET reddedilir", "REQ-HW-011, REQ-SW-025, K-28")
{
    open_and_trip();
    sm.bq_valid = false;

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
}

BMS_TEST(sm_123, "T-APP-SM-123", "Reddedilen deneme sayaçtan düşmez ve sonradan hatırlanmaz", "K-28")
{
    open_and_trip();
    sm.faults = PROT_CELL_OV;
    sm_command(CMD_LATCH_RESET);

    sm.faults = 0U;
    sm_run(100U);

    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(sm_124, "T-APP-SM-124", "Sıra sürerken yinelenen LATCH_RESET yeni darbe başlatmaz ve sayacı artırmaz",
         "REQ-HW-010, K-28")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);

    sm_command(CMD_LATCH_RESET);
    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 1U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 1U);
}

BMS_TEST(sm_125, "T-APP-SM-125", "Darbe sürerken arıza gelse de PC10 süresinde LOW'a döner", "REQ-HW-011, K-28")
{
    open_and_trip();
    sm_command(CMD_LATCH_RESET);
    sm.faults = PROT_BQ_FAULT;
    sm.adc_valid = false;

    sm_step(10U);

    CHECK_FALSE(fake_gpio.latch_reset);
}

BMS_TEST(sm_126, "T-APP-SM-126", "Katman 2 işlenirken mandal silme darbesi kendiliğinden hiç verilmez",
         "REQ-HW-010, REQ-HW-011, K-28")
{
    sm_open_all();
    sm_l2(true);

    sm_run(60000U);

    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}
