/** @file test_sw_timer.c
 *
 * @brief sw_timer: başlatma, durdurma, süre dolma sınırı, uint32 taşması ve NULL parametre.
 */

#include "bms_test.h"
#include "sw_timer.h"

static sw_timer_t timer;

BMS_TEST_SETUP()
{
    timer.active = false;
    timer.start_ms = 0U;
}

BMS_TEST(tmr_001, "T-COM-TMR-001", "Başlatılan zamanlayıcı etkin olur ve başlangıç anını saklar", "altyapı")
{
    sw_timer_start(&timer, 1234U);

    CHECK_TRUE(timer.active);
    CHECK_EQ_UINT(timer.start_ms, 1234U);
    CHECK_EQ_UINT(sw_timer_elapsed(&timer, 1234U), 0U);
}

BMS_TEST(tmr_002, "T-COM-TMR-002", "Geçen süre, şimdiki zaman ile başlangıcın farkıdır", "altyapı")
{
    sw_timer_start(&timer, 1000U);

    CHECK_EQ_UINT(sw_timer_elapsed(&timer, 1001U), 1U);
    CHECK_EQ_UINT(sw_timer_elapsed(&timer, 3500U), 2500U);
}

BMS_TEST(tmr_003, "T-COM-TMR-003", "Sürenin 1 ms eksiğinde süre dolmuş sayılmaz", "K-15")
{
    sw_timer_start(&timer, 1000U);

    CHECK_FALSE(sw_timer_expired(&timer, 1999U, 1000U));
}

BMS_TEST(tmr_004, "T-COM-TMR-004", "Tam süre dolduğu anda süre dolmuş sayılır (eşik dahil)", "K-15")
{
    sw_timer_start(&timer, 1000U);

    CHECK_TRUE(sw_timer_expired(&timer, 2000U, 1000U));
}

BMS_TEST(tmr_005, "T-COM-TMR-005", "Süre 1 ms aşılınca süre dolmuş kalır", "K-15")
{
    sw_timer_start(&timer, 1000U);

    CHECK_TRUE(sw_timer_expired(&timer, 2001U, 1000U));
}

BMS_TEST(tmr_006, "T-COM-TMR-006", "Süresi 0 olan zamanlayıcı başlatıldığı anda dolar", "altyapı")
{
    sw_timer_start(&timer, 500U);

    CHECK_TRUE(sw_timer_expired(&timer, 500U, 0U));
}

BMS_TEST(tmr_007, "T-COM-TMR-007", "uint32 taşmasında (0xFFFFFFF0 -> 0x10) geçen süre 32 ms hesaplanır", "altyapı")
{
    sw_timer_start(&timer, 0xFFFFFFF0U);

    CHECK_EQ_UINT(sw_timer_elapsed(&timer, 0x10U), 32U);
}

BMS_TEST(tmr_008, "T-COM-TMR-008", "Taşma üzerinden süre sınırı doğru: 31 ms dolmaz, 32 ms dolar", "altyapı")
{
    sw_timer_start(&timer, 0xFFFFFFF0U);

    CHECK_FALSE(sw_timer_expired(&timer, 0x0FU, 32U));
    CHECK_TRUE(sw_timer_expired(&timer, 0x10U, 32U));
}

BMS_TEST(tmr_009, "T-COM-TMR-009", "Taşmadan hemen önce süre dolmamışsa yanlışlıkla dolmuş görünmez", "altyapı")
{
    sw_timer_start(&timer, 0xFFFFFFF0U);

    CHECK_FALSE(sw_timer_expired(&timer, 0xFFFFFFFFU, 100U));
}

BMS_TEST(tmr_010, "T-COM-TMR-010", "Durdurulan zamanlayıcı etkin değildir, geçen süresi 0'dır", "altyapı")
{
    sw_timer_start(&timer, 1000U);
    sw_timer_stop(&timer);

    CHECK_FALSE(timer.active);
    CHECK_EQ_UINT(timer.start_ms, 0U);
    CHECK_EQ_UINT(sw_timer_elapsed(&timer, 5000U), 0U);
}

BMS_TEST(tmr_011, "T-COM-TMR-011", "Durdurulan ya da hiç başlatılmayan zamanlayıcının süresi dolmaz", "altyapı")
{
    CHECK_FALSE(sw_timer_expired(&timer, 5000U, 0U));

    sw_timer_start(&timer, 1000U);
    sw_timer_stop(&timer);

    CHECK_FALSE(sw_timer_expired(&timer, 5000U, 10U));
}

BMS_TEST(tmr_012, "T-COM-TMR-012", "Yeniden başlatma süreyi baştan saydırır", "K-15")
{
    sw_timer_start(&timer, 1000U);
    sw_timer_start(&timer, 1800U);

    CHECK_FALSE(sw_timer_expired(&timer, 2000U, 1000U));
    CHECK_TRUE(sw_timer_expired(&timer, 2800U, 1000U));
}

BMS_TEST(tmr_013, "T-COM-TMR-013", "NULL zamanlayıcıyla çağrılar çökmez, süre 0 ve dolmamış döner", "REQ-SW (parametre denetimi)")
{
    sw_timer_start(NULL, 10U);
    sw_timer_stop(NULL);

    CHECK_EQ_UINT(sw_timer_elapsed(NULL, 100U), 0U);
    CHECK_FALSE(sw_timer_expired(NULL, 100U, 0U));
}
