/** @file test_cli_tel.c
 *
 * @brief cli 1 Hz telemetri: açılış, periyot sınırı ve tel 1 / tel 0.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 28, 51, 79, 81.
 */

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
}

BMS_TEST(cli_107, "T-APP-CLI-107", "Telemetri açılışta açıktır: ilk çağrıda bir durum satırı yazılır",
         "Şartname §4.3, K-29")
{
    (void)step(T0);

    CHECK_EQ_UINT(occurrences(output(), "t=1000 state="), 1U);
}

BMS_TEST(cli_108, "T-APP-CLI-108", "Durum satırı 999 ms'de yinelenmez, 1000 ms'de yinelenir",
         "Şartname §4.3, K-29")
{
    (void)step(T0);
    (void)step(T0 + 999U);
    CHECK_EQ_UINT(occurrences(output(), "state="), 1U);

    (void)step(T0 + 1000U);
    CHECK_EQ_UINT(occurrences(output(), "state="), 2U);
}

BMS_TEST(cli_109, "T-APP-CLI-109", "100 ms'lik çağrılarla 10 s boyunca saniyede bir, toplam 11 satır yazılır",
         "Şartname §4.3, K-29")
{
    bms_time_ms_t now_ms;

    for (now_ms = T0; now_ms <= (T0 + 10000U); now_ms += 100U)
    {
        (void)step(now_ms);
    }

    CHECK_EQ_UINT(occurrences(output(), "state="), 11U);
}

BMS_TEST(cli_110, "T-APP-CLI-110", "Telemetri aralığı uint32 taşmasında korunur",
         "Şartname §4.3, K-29")
{
    (void)step(UINT32_MAX - 499U);
    (void)step(499U);
    CHECK_EQ_UINT(occurrences(output(), "state="), 1U);

    (void)step(500U);
    CHECK_EQ_UINT(occurrences(output(), "state="), 2U);
}

BMS_TEST(cli_111, "T-APP-CLI-111", "'tel 0' durum satırını kapatır (aynı çağrıda bile yazılmaz)",
         "Şartname §4.3, K-29")
{
    (void)type("tel 0\r");
    (void)step(T0 + 5000U);

    CHECK_STR_EQ(output(), "tel 0\r\r\nok\r\n");
}

BMS_TEST(cli_112, "T-APP-CLI-112", "'tel 1' bir saniyeden uzun aradan sonra hemen bir durum satırı yazar",
         "Şartname §4.3, K-29")
{
    (void)step(T0);
    (void)type("tel 0\r");
    fake_uart_clear_tx();
    fake_uart_push_rx("tel 1\r");
    (void)step(T0 + 5000U);

    CHECK_EQ_UINT(occurrences(output(), "t=6000 state="), 1U);
}

BMS_TEST(cli_113, "T-APP-CLI-113", "'tel 1' telemetri zaten açıkken 1 s dolmadan fazladan satır üretmez",
         "Şartname §4.3, K-29")
{
    (void)step(T0);
    fake_uart_clear_tx();
    fake_uart_push_rx("tel 1\r");
    (void)step(T0 + 100U);

    CHECK_EQ_UINT(occurrences(output(), "state="), 0U);
}

BMS_TEST(cli_114, "T-APP-CLI-114", "Telemetri açıkken komut yanıtı ve durum satırı aynı çağrıda ikisi de yazılır",
         "Şartname §4.3, K-29")
{
    CHECK_EQ_INT(type("chg 1\r"), CMD_CHG_ON);

    CHECK_CONTAINS(output(), "ok\r\nt=1000 state=");
}
