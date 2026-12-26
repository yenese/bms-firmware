/** @file test_sm_cal.c
 *
 * @brief Açılış kalibrasyonu: ofset kayıtlı değilken 20 s FET'lerin kapalı tutulması, komutlar ve arızalar.
 * Kartta sınanacaklar: KART_TESTLERI 80 (20 s ve ofsetin öğrenilmesi).
 */

#include "sm_helpers.h"

static void start_cal(void)
{
    statemachine_init(false, true);
    sm_step(0U);
}

BMS_TEST(sm_127, "T-APP-SM-127", "Kalibrasyonda 19999 ms'de hiçbir FET açık değildir",
         "REQ-EST-001, K-30, KART_TESTLERI 80")
{
    start_cal();

    sm_step(19999U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_128, "T-APP-SM-128", "Kalibrasyon 20000 ms'de biter ve iki yön ön şarjla açılır",
         "REQ-EST-001, K-30, KART_TESTLERI 80")
{
    start_cal();
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_step(20000U);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_129, "T-APP-SM-129", "Kalibrasyon süresi ilk geçerli ölçümden sayılır, açılıştan değil", "K-30")
{
    statemachine_init(false, true);
    sm.adc_valid = false;
    sm_step(0U);
    sm_step(30000U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    sm.adc_valid = true;
    sm_step(1U);

    sm_step(19999U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_130, "T-APP-SM-130", "Yalnız BQ geçersizken kalibrasyon süresi başlamaz", "K-30")
{
    statemachine_init(false, true);
    sm.bq_valid = false;
    sm_step(0U);
    sm_step(30000U);
    sm.bq_valid = true;
    sm_step(1U);

    sm_step(19999U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
}

BMS_TEST(sm_131, "T-APP-SM-131", "Kalibrasyon bir kez yapılır: sonraki arıza temizlenince bekleme yoktur", "K-30")
{
    start_cal();
    sm_step(20000U);
    sm.faults = PROT_CELL_OV;
    sm_step(1U);

    sm.faults = 0U;
    sm_step(1U);

    CHECK_TRUE(bsp_fet_is_on(FET_CHG));
}

BMS_TEST(sm_132, "T-APP-SM-132", "Süre içinde gelen ON kabul edilir ama FET süre dolunca açılır", "K-30")
{
    start_cal();
    sm_command(CMD_ALL_OFF);
    sm_command(CMD_ALL_ON);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    sm_step(19997U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_133, "T-APP-SM-133", "Süre içinde gelen OFF süre dolunca da geçerli kalır", "K-30")
{
    start_cal();
    sm_command(CMD_DSG_OFF);

    sm_step(20000U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_134, "T-APP-SM-134", "Süre içinde mandallanan arıza süre dolunca o yönü açtırmaz", "K-30, K-28")
{
    start_cal();
    sm.faults = PROT_CHG_OC;
    sm_step(10U);
    sm.faults = 0U;

    sm_step(20000U);

    CHECK_FETS(0, 1, 1);
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_135, "T-APP-SM-135", "Süre dolarken aktif olan arıza o yönü kapalı tutar", "K-30, K-28")
{
    start_cal();
    sm.faults = PROT_CELL_UV;

    sm_step(20000U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_136, "T-APP-SM-136", "Süre içinde geçici arıza gelip geçerse FET yine süre dolunca açılır", "K-30")
{
    start_cal();
    sm.faults = PROT_CELL_OV | PROT_CELL_UV;
    sm_step(10U);
    sm.faults = 0U;
    sm_step(10U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm_step(19980U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_137, "T-APP-SM-137", "Ölçüm süre ortasında geçersizleşip düzelirse süre baştan başlamaz", "K-30")
{
    start_cal();
    sm_step(10000U);
    sm.bq_valid = false;
    sm_step(5000U);
    sm.bq_valid = true;

    sm_step(5000U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_138, "T-APP-SM-138", "Süre ölçüm geçersizken dolarsa FET açılmaz, ölçüm düzelince beklemeden açılır",
         "K-30, REQ-SW-025")
{
    start_cal();
    sm.adc_valid = false;
    sm_step(25000U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm.adc_valid = true;
    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_139, "T-APP-SM-139", "Açılışta Katman 2 tetikliyken kalibrasyon süresi başlamaz", "K-30, K-28")
{
    statemachine_init(false, true);
    sm_l2(true);
    sm_step(0U);
    sm_step(30000U);
    sm_l2(false);
    sm_command(CMD_ALL_ON);

    sm_step(19999U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_140, "T-APP-SM-140", "Watchdog resetinde kalibrasyon yapılmaz: ON komutu FET'i hemen açar",
         "K-30, K-28, KART_TESTLERI 80")
{
    statemachine_init(true, true);
    sm_step(0U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);

    sm_command(CMD_CHG_ON);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_141, "T-APP-SM-141", "Ofset kayıtlıyken (calibrate false) bekleme yapılmaz", "K-30, KART_TESTLERI 80")
{
    statemachine_init(false, false);

    sm_step(0U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_142, "T-APP-SM-142", "Zaman sayacı taşarken de kalibrasyon tam 20 s sürer", "K-30, REQ-SW-025")
{
    sm.now_ms = UINT32_MAX - 10000U;
    start_cal();

    sm_step(19999U);
    CHECK_EQ_UINT(fake_gpio.fet_log_count, 0U);
    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}
