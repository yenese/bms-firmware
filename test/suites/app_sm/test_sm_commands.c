/** @file test_sm_commands.c
 *
 * @brief statemachine komutları: her ON/OFF, reddedilme koşulları, bekleme bayrakları, tanımsız komut.
 * Kartta sınanacaklar: KART_TESTLERI 47 (komut bekleyen arızalar), 70 (CAN 0x200 komutları).
 */

#include "sm_helpers.h"

BMS_TEST(sm_014, "T-APP-SM-014", "CHG OFF yalnız şarj FET'ini hemen kapatır, deşarj açık kalır",
         "K-28, KART_TESTLERI 70")
{
    sm_open_all();

    sm_command(CMD_CHG_OFF);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_015, "T-APP-SM-015", "CHG OFF kalıcıdır: arıza olmasa da kendiliğinden açılmaz ve arıza beklemesi sayılmaz",
         "K-28")
{
    sm_open_all();
    sm_command(CMD_CHG_OFF);

    sm_run(10000U);

    CHECK_FETS(0, 1, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_016, "T-APP-SM-016", "CHG OFF sonrası CHG ON şarjı yeniden açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_CHG_OFF);

    sm_command(CMD_CHG_ON);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_017, "T-APP-SM-017", "DSG OFF deşarj FET'ini hemen kapatır, şarj açık kalır", "K-28, KART_TESTLERI 70")
{
    sm_open_all();

    sm_command(CMD_DSG_OFF);
    sm_run(1000U);

    CHECK_FETS(1, 0, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_018, "T-APP-SM-018", "DSG OFF sonrası DSG ON yine ön şarjdan geçer, DSG doğrudan açılmaz",
         "K-28, Şartname §2.2")
{
    sm_open_all();
    sm_command(CMD_DSG_OFF);
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_command(CMD_DSG_ON);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_019, "T-APP-SM-019", "ALL OFF üç FET'i de kapatır ve iki yön de kapalı kalır",
         "REQ-SYS-009, K-28, KART_TESTLERI 70")
{
    sm_open_all();

    sm_command(CMD_ALL_OFF);
    sm_run(1000U);

    CHECK_FETS(0, 0, 0);
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_020, "T-APP-SM-020", "ALL OFF sonrası CHG ON yalnız şarjı açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);

    sm_command(CMD_CHG_ON);
    sm_run(200U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_021, "T-APP-SM-021", "ALL OFF sonrası DSG ON yalnız deşarjı açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);

    sm_command(CMD_DSG_ON);
    sm_run(200U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_022, "T-APP-SM-022", "ALL OFF sonrası ALL ON iki yönü de açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);

    sm_command(CMD_ALL_ON);
    sm_step(5U);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_023, "T-APP-SM-023", "Şarj engelliyken gelen CHG ON reddedilir: arıza geçince komut bekleyen yön açılmaz",
         "REQ-SYS-024, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm_command(CMD_CHG_OFF);
    sm.faults = PROT_CELL_OV;
    sm_command(CMD_CHG_ON);

    sm.faults = 0U;
    sm_run(100U);

    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_024, "T-APP-SM-024", "Deşarj engelliyken gelen DSG ON reddedilir ve arıza geçince hatırlanmaz",
         "REQ-SYS-024, K-28, KART_TESTLERI 47")
{
    sm_open_all();
    sm_command(CMD_DSG_OFF);
    sm.faults = PROT_CELL_UV;
    sm_command(CMD_DSG_ON);

    sm.faults = 0U;
    sm_run(100U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_025, "T-APP-SM-025", "ADC verisi geçersizken gelen ON reddedilir", "REQ-SW-025, K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);
    sm.adc_valid = false;
    sm_command(CMD_ALL_ON);

    sm.adc_valid = true;
    sm_run(100U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_026, "T-APP-SM-026", "BQ verisi geçersizken gelen ON reddedilir", "REQ-SW-025, K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);
    sm.bq_valid = false;
    sm_command(CMD_ALL_ON);

    sm.bq_valid = true;
    sm_run(100U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_027, "T-APP-SM-027", "Katman 2 tetikliyken gelen ALL ON reddedilir ve PC6 düşünce hatırlanmaz",
         "REQ-HW-010, REQ-HW-011, K-28")
{
    sm_open_all();
    sm_l2(true);
    sm_command(CMD_ALL_ON);

    sm_l2(false);
    sm_run(100U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_028, "T-APP-SM-028", "ALL ON şarj engelliyken yalnız deşarjı açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);
    sm.faults = PROT_CELL_OV;

    sm_command(CMD_ALL_ON);
    sm_step(5U);
    CHECK_FETS(0, 1, 0);

    sm.faults = 0U;
    sm_run(100U);
    CHECK_FETS(0, 1, 0);
}

BMS_TEST(sm_029, "T-APP-SM-029", "ALL ON deşarj engelliyken yalnız şarjı açar", "K-28")
{
    sm_open_all();
    sm_command(CMD_ALL_OFF);
    sm.faults = PROT_CELL_UV;

    sm_command(CMD_ALL_ON);
    CHECK_FETS(1, 0, 0);

    sm.faults = 0U;
    sm_run(100U);
    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_030, "T-APP-SM-030", "OFF komutu veri geçersizken de uygulanır", "REQ-SYS-009, K-28")
{
    sm_open_all();
    sm.adc_valid = false;
    sm.bq_valid = false;

    sm_command(CMD_ALL_OFF);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_031, "T-APP-SM-031", "Açık FET'ler yalnız veri geçersizleşince kapanmaz; kapatmayı arıza biti yapar",
         "K-28")
{
    sm_open_all();
    sm.adc_valid = false;
    sm.bq_valid = false;
    sm_run(500U);
    CHECK_FETS(1, 1, 0);

    sm.faults = PROT_BQ_FAULT;
    sm_step(1U);

    CHECK_FETS(0, 0, 0);
}

BMS_TEST(sm_032, "T-APP-SM-032", "Tanımsız komut değeri ve CMD_NONE açık FET'leri değiştirmez",
         "REQ-SW-025, K-28")
{
    sm_open_all();

    sm_command((sm_command_t)99);
    sm_command(CMD_NONE);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_033, "T-APP-SM-033", "Katman 2 tetikli değilken LATCH_RESET yok sayılır: PC10 darbesi verilmez",
         "REQ-HW-010, K-28, KART_TESTLERI 71")
{
    sm_open_all();
    sm_step(5000U);

    sm_command(CMD_LATCH_RESET);

    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
    CHECK_EQ_UINT(statemachine_latch_reset_count(), 0U);
    CHECK_FETS(1, 1, 0);
}
