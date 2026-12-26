/** @file test_cli_cmd.c
 *
 * @brief cli komutları: StateMachine komutu dönüşümü, dengeleme, tanınmayan girdi, sıfırlama koşulları, can_tx.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 28, 51, 79, 81.
 */

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
    silence_telemetry();
}

BMS_TEST(cli_023, "T-APP-CLI-023", "'chg 1' → CHG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);

    CHECK_STR_EQ(output(), "chg 1\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_024, "T-APP-CLI-024", "'chg 0' → CHG kapatma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 0\r"), CMD_CHG_OFF);

    CHECK_STR_EQ(output(), "chg 0\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_025, "T-APP-CLI-025", "'dsg 1' → DSG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("dsg 1\r"), CMD_DSG_ON);

    CHECK_STR_EQ(output(), "dsg 1\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_026, "T-APP-CLI-026", "'dsg 0' → DSG kapatma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("dsg 0\r"), CMD_DSG_OFF);

    CHECK_STR_EQ(output(), "dsg 0\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_027, "T-APP-CLI-027", "'prechg' → dsg 1 ile aynı DSG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("prechg\r"), CMD_DSG_ON);

    CHECK_STR_EQ(output(), "prechg\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_028, "T-APP-CLI-028", "'latch_rst' → mandal silme komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("latch_rst\r"), CMD_LATCH_RESET);

    CHECK_STR_EQ(output(), "latch_rst\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG] +
                  fake_gpio.fet_on_count[FET_PRECHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(cli_029, "T-APP-CLI-029", "'bal 1' dengelemeyi açar ve StateMachine komutu üretmez",
         "K-29, Şartname §4.3")
{
    stubs.balancing_enabled = !true;

    CHECK_EQ_INT(type("bal 1\r"), CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_INT(stubs.balancing_enabled, true);
    CHECK_CONTAINS(output(), "ok\r\n");
}

BMS_TEST(cli_030, "T-APP-CLI-030", "'bal 0' dengelemeyi kapatır ve StateMachine komutu üretmez",
         "K-29, Şartname §4.3")
{
    stubs.balancing_enabled = !false;

    CHECK_EQ_INT(type("bal 0\r"), CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_INT(stubs.balancing_enabled, false);
    CHECK_CONTAINS(output(), "ok\r\n");
}

BMS_TEST(cli_031, "T-APP-CLI-031", "'xyz' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("xyz\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "xyz\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_032, "T-APP-CLI-032", "'CHG 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("CHG 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "CHG 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_033, "T-APP-CLI-033", "'Status' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("Status\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "Status\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_034, "T-APP-CLI-034", "'chg' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_035, "T-APP-CLI-035", "'chg 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg 2\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg 2\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_036, "T-APP-CLI-036", "'chg 11' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg 11\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg 11\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_037, "T-APP-CLI-037", "'chg  1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg  1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg  1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_038, "T-APP-CLI-038", "' chg 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type(" chg 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), " chg 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_039, "T-APP-CLI-039", "'chg 1 ' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg 1 \r"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg 1 \r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_040, "T-APP-CLI-040", "'dsg' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("dsg\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "dsg\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_041, "T-APP-CLI-041", "'dsg on' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("dsg on\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "dsg on\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_042, "T-APP-CLI-042", "'prechg 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("prechg 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "prechg 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_043, "T-APP-CLI-043", "'bal' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("bal\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "bal\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_044, "T-APP-CLI-044", "'bal 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("bal 2\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "bal 2\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_045, "T-APP-CLI-045", "'tel' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("tel\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "tel\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_046, "T-APP-CLI-046", "'tel 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("tel 2\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "tel 2\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_047, "T-APP-CLI-047", "'log 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("log 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "log 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_048, "T-APP-CLI-048", "'status now' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("status now\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "status now\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_049, "T-APP-CLI-049", "'est_reset 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("est_reset 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "est_reset 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_050, "T-APP-CLI-050", "'full_reset now' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("full_reset now\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "full_reset now\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_051, "T-APP-CLI-051", "'full' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("full\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "full\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_052, "T-APP-CLI-052", "'latch_rst 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("latch_rst 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "latch_rst 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_053, "T-APP-CLI-053", "'can_tx 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("can_tx 1\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "can_tx 1\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_054, "T-APP-CLI-054", "'?' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("?\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "?\r\r\nbilinmeyen komut (help)\r\n");
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_055, "T-APP-CLI-055", "'help' bütün komutları listeler",
         "Şartname §4.3")
{
    (void)type("help\r");

    CHECK_STR_EQ(output(), "help\r\r\nhelp status cells log chg 1|0 dsg 1|0 prechg bal 1|0 tel 1|0 latch_rst can_tx "
                           "est_reset ofs_reset full_reset\r\n");
}

BMS_TEST(cli_056, "T-APP-CLI-056", "'est_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir",
         "K-29, K-31")
{
    CHECK_EQ_INT(type("est_reset\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "est_reset\r\r\nok\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 1U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(cli_057, "T-APP-CLI-057", "'est_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_CHG] = true;

    CHECK_EQ_INT(type("est_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "est_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_CHG]);
}

BMS_TEST(cli_058, "T-APP-CLI-058", "'est_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_DSG] = true;

    CHECK_EQ_INT(type("est_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "est_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_DSG]);
}

BMS_TEST(cli_059, "T-APP-CLI-059", "'est_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_PRECHG] = true;

    CHECK_EQ_INT(type("est_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "est_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_PRECHG]);
}

BMS_TEST(cli_060, "T-APP-CLI-060", "'ofs_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir",
         "K-29, K-31")
{
    CHECK_EQ_INT(type("ofs_reset\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "ofs_reset\r\r\nok\r\n");
    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_OFFSET);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_061, "T-APP-CLI-061", "'ofs_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_CHG] = true;

    CHECK_EQ_INT(type("ofs_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "ofs_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_CHG]);
}

BMS_TEST(cli_062, "T-APP-CLI-062", "'ofs_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_DSG] = true;

    CHECK_EQ_INT(type("ofs_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "ofs_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_DSG]);
}

BMS_TEST(cli_063, "T-APP-CLI-063", "'ofs_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_PRECHG] = true;

    CHECK_EQ_INT(type("ofs_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "ofs_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_PRECHG]);
}

BMS_TEST(cli_064, "T-APP-CLI-064", "'full_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir",
         "K-29, K-31")
{
    CHECK_EQ_INT(type("full_reset\r"), CMD_NONE);

    CHECK_STR_EQ(output(), "full_reset\r\r\nok\r\n");
    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_FULL);
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
}

BMS_TEST(cli_065, "T-APP-CLI-065", "'full_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_CHG] = true;

    CHECK_EQ_INT(type("full_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "full_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_CHG]);
}

BMS_TEST(cli_066, "T-APP-CLI-066", "'full_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_DSG] = true;

    CHECK_EQ_INT(type("full_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "full_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_DSG]);
}

BMS_TEST(cli_067, "T-APP-CLI-067", "'full_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir",
         "K-29, K-31, REQ-SYS-024")
{
    fake_gpio.fet[FET_PRECHG] = true;

    CHECK_EQ_INT(type("full_reset\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "full_reset\r\r\nreddedildi: FET acik\r\n");
    CHECK_EQ_UINT(stubs.estimation_reset_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    CHECK_TRUE(fake_gpio.fet[FET_PRECHG]);
}

BMS_TEST(cli_068, "T-APP-CLI-068", "'can_tx' sonrası can_msg_step beş mesajı periyot dolmadan yeniden gönderir",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(bsp_can_init(CAN_MSG_HOST_ID), BMS_OK);
    can_msg_step(&adc, &bq, &est, faults, T0);
    fake_can_clear_tx();

    CHECK_EQ_INT(type("can_tx\r"), CMD_NONE);
    CHECK_STR_EQ(output(), "can_tx\r\r\nok\r\n");
    CHECK_EQ_UINT(fake_can.tx_count, 0U);
    can_msg_step(&adc, &bq, &est, faults, T0 + 1U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}
