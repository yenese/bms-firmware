/** @file test_cli_line.c
 *
 * @brief cli satır düzenleme: yankı, CR/LF, backspace, uzun satır, okuma sınırı ve NULL girdiler.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 28, 51, 79, 81.
 */

#include <string.h>

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
    silence_telemetry();
}

BMS_TEST(cli_001, "T-APP-CLI-001", "Yazılan her bayt geri yankılanır, satır bitmeden komut çalışmaz",
         "altyapı")
{
    CHECK_EQ_INT(type("chg"), CMD_NONE);

    CHECK_STR_EQ(output(), "chg");
}

BMS_TEST(cli_002, "T-APP-CLI-002", "CR ile biten satır işlenir: yankı, yeni satır ve 'ok' yazılır",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);

    CHECK_STR_EQ(output(), "chg 1\r\r\nok\r\n");
}

BMS_TEST(cli_003, "T-APP-CLI-003", "Yalnız LF ile biten satır da işlenir",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 1\n"), CMD_CHG_ON);
}

BMS_TEST(cli_004, "T-APP-CLI-004", "CRLF ile biten komut bir kez çalışır, kalan LF boş satır sayılır",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("bal 1\r\n"), CMD_NONE);
    CHECK_EQ_INT(step(T0), CMD_NONE);

    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_UINT(occurrences(output(), "ok\r\n"), 1U);
    CHECK_EQ_UINT(occurrences(output(), "bilinmeyen"), 0U);
}

BMS_TEST(cli_005, "T-APP-CLI-005", "Boş satır yanıt üretmez",
         "altyapı")
{
    CHECK_EQ_INT(type("\r"), CMD_NONE);
    (void)step(T0);

    CHECK_STR_EQ(output(), "\r");
}

BMS_TEST(cli_006, "T-APP-CLI-006", "Harfler birkaç çağrıda parça parça gelse de komut birleşir",
         "altyapı")
{
    CHECK_EQ_INT(type("ds"), CMD_NONE);
    CHECK_EQ_INT(type("g "), CMD_NONE);
    CHECK_EQ_INT(type("1\r"), CMD_DSG_ON);
}

BMS_TEST(cli_007, "T-APP-CLI-007", "Bir çağrıda en fazla bir satır işlenir, ikinci satır sonraki çağrıda çalışır",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 1\rdsg 1\r"), CMD_CHG_ON);
    CHECK_EQ_INT(step(T0), CMD_DSG_ON);
    CHECK_EQ_INT(step(T0), CMD_NONE);
}

BMS_TEST(cli_008, "T-APP-CLI-008", "Backspace son karakteri siler",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 0\b1\r"), CMD_CHG_ON);
}

BMS_TEST(cli_009, "T-APP-CLI-009", "DEL (0x7F) son karakteri siler",
         "K-29, Şartname §4.3")
{
    CHECK_EQ_INT(type("chg 0\x7F" "1\r"), CMD_CHG_ON);
}

BMS_TEST(cli_010, "T-APP-CLI-010", "Boş satırda backspace taşma yapmaz, sonraki komut çalışır",
         "REQ-SW-025")
{
    CHECK_EQ_INT(type("\b\b\b\x7F" "chg 1\r"), CMD_CHG_ON);
}

BMS_TEST(cli_011, "T-APP-CLI-011", "31 karakterlik satır sığar ve (tanınmadığı için) bilinmeyen komut yanıtı alır",
         "REQ-SW-025")
{
    (void)type("abcdefghijklmnopqrstuvwxyz01234\r");

    CHECK_CONTAINS(output(), "bilinmeyen komut (help)\r\n");
}

BMS_TEST(cli_012, "T-APP-CLI-012", "32 karakterlik satır bütünüyle atılır ve 'satir cok uzun' yazılır",
         "REQ-SW-025")
{
    (void)type("abcdefghijklmnopqrstuvwxyz012345\r");

    CHECK_CONTAINS(output(), "satir cok uzun\r\n");
    CHECK_EQ_UINT(occurrences(output(), "bilinmeyen"), 0U);
}

BMS_TEST(cli_013, "T-APP-CLI-013", "Başı geçerli komut olan uzun satır komutu çalıştırmaz",
         "REQ-SW-025, REQ-SYS-024")
{
    CHECK_EQ_INT(type("chg 1                              \r"), CMD_NONE);

    CHECK_CONTAINS(output(), "satir cok uzun");
}

BMS_TEST(cli_014, "T-APP-CLI-014", "Uzun satırdan sonraki komut normal çalışır",
         "REQ-SW-025")
{
    (void)type("abcdefghijklmnopqrstuvwxyz0123456789\r");

    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);
}

BMS_TEST(cli_015, "T-APP-CLI-015", "Taşan satırda backspace kullanılsa da satır atılır",
         "REQ-SW-025")
{
    CHECK_EQ_INT(type("chg 1                              \b\b\b\r"), CMD_NONE);

    CHECK_CONTAINS(output(), "satir cok uzun");
}

BMS_TEST(cli_016, "T-APP-CLI-016", "Taşan satır tümüyle backspace ile silinip Enter'a basılırsa sonraki geçerli komut çalışır",
         "REQ-SW-025, K-29")
{
    uint32_t i;

    fake_uart_push_rx("abcdefghijklmnopqrstuvwxyz012345");
    for (i = 0U; i < 31U; i++)
    {
        fake_uart_push_rx("\b");
    }
    fake_uart_push_rx("\r");
    (void)step(T0);
    fake_uart_clear_tx();

    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);
}

BMS_TEST(cli_017, "T-APP-CLI-017", "Bir çağrı en çok 256 bayt okur, kalanı sonraki çağrıda okunur",
         "REQ-SW-025")
{
    uint32_t i;

    for (i = 0U; i < 300U; i++)
    {
        fake_uart_push_rx("a");
    }
    fake_uart_push_rx("\r");
    (void)step(T0);
    CHECK_EQ_UINT(strlen(output()), 256U);

    (void)step(T0);
    CHECK_CONTAINS(output(), "satir cok uzun");
}

BMS_TEST(cli_018, "T-APP-CLI-018", "adc işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz",
         "REQ-SW-010")
{
    fake_uart_push_rx("chg 1\r");

    CHECK_EQ_INT(cli_step(NULL, &bq, &est, 0U, &storage_log, T0), CMD_NONE);
    CHECK_STR_EQ(output(), "");
    CHECK_EQ_INT(step(T0), CMD_CHG_ON);
}

BMS_TEST(cli_019, "T-APP-CLI-019", "bq işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz",
         "REQ-SW-010")
{
    fake_uart_push_rx("chg 1\r");

    CHECK_EQ_INT(cli_step(&adc, NULL, &est, 0U, &storage_log, T0), CMD_NONE);
    CHECK_STR_EQ(output(), "");
    CHECK_EQ_INT(step(T0), CMD_CHG_ON);
}

BMS_TEST(cli_020, "T-APP-CLI-020", "est işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz",
         "REQ-SW-010")
{
    fake_uart_push_rx("chg 1\r");

    CHECK_EQ_INT(cli_step(&adc, &bq, NULL, 0U, &storage_log, T0), CMD_NONE);
    CHECK_STR_EQ(output(), "");
    CHECK_EQ_INT(step(T0), CMD_CHG_ON);
}

BMS_TEST(cli_021, "T-APP-CLI-021", "log işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz",
         "REQ-SW-010")
{
    fake_uart_push_rx("chg 1\r");

    CHECK_EQ_INT(cli_step(&adc, &bq, &est, 0U, NULL, T0), CMD_NONE);
    CHECK_STR_EQ(output(), "");
    CHECK_EQ_INT(step(T0), CMD_CHG_ON);
}

BMS_TEST(cli_022, "T-APP-CLI-022", "UART yazımı hata verse de komut yine döner",
         "REQ-SW-010")
{
    fake_uart.write_status = BMS_ERR_TIMEOUT;

    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);
}
