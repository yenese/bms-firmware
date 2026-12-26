/** @file test_storage_log.c
 *
 * @brief Arıza halkası, toplam deşarj sayacı ve sıfırlama isteği.
 * Sıfırlamayı uygulayan system.c (reset_and_restart, FET açıksa isteği düşürme, yazım aralığı 5 s) FreeRTOS
 * içindedir ve burada sınanmaz. Kartta sınanacak: KART_TESTLERI 77.
 */

#include <string.h>

#include "stor_helpers.h"

BMS_TEST(stor_060, "T-APP-STOR-060",
         "Arıza kaydında NULL log verilirse hiçbir şey olmaz",
         "REQ-SW-010")
{
    storage_log_add_fault(NULL, 1U, 1000U);
}

BMS_TEST(stor_061, "T-APP-STOR-061",
         "İlk arıza 0. konuma maske, açılış numarası ve süreyle yazılır",
         "K-29, REQ-COM-005")
{
    storage_log_t log = { 0 };

    log.boot_count = 12U;
    storage_log_add_fault(&log, 0x25U, 123456U);

    CHECK_EQ_UINT(log.fault_total, 1U);
    CHECK_EQ_UINT(log.faults[0].mask, 0x25U);
    CHECK_EQ_UINT(log.faults[0].boot_count, 12U);
    CHECK_EQ_UINT(log.faults[0].uptime_ms, 123456U);
    CHECK_EQ_UINT(log.faults[1].mask, 0U);
}

BMS_TEST(stor_062, "T-APP-STOR-062",
         "Sekiz arıza halkayı sırayla doldurur",
         "K-29, REQ-COM-005")
{
    storage_log_t log = { 0 };
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        storage_log_add_fault(&log, i + 1U, 10U * i);
    }

    CHECK_EQ_UINT(log.fault_total, 8U);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_EQ_UINT(log.faults[i].mask, i + 1U);
    }
}

BMS_TEST(stor_063, "T-APP-STOR-063",
         "Dokuzuncu arıza en eskisinin (0. konum) üzerine yazar, diğerleri kalır",
         "K-29, REQ-COM-005")
{
    storage_log_t log = { 0 };
    uint32_t i;

    for (i = 0U; i < 9U; i++)
    {
        storage_log_add_fault(&log, i + 1U, i);
    }

    CHECK_EQ_UINT(log.fault_total, 9U);
    CHECK_EQ_UINT(log.faults[0].mask, 9U);
    CHECK_EQ_UINT(log.faults[1].mask, 2U);
    CHECK_EQ_UINT(log.faults[7].mask, 8U);
}

BMS_TEST(stor_064, "T-APP-STOR-064",
         "Halka defalarca dönse de en yeni kayıt (fault_total - 1) mod 8 konumundadır",
         "K-29, REQ-COM-005")
{
    storage_log_t log = { 0 };
    uint32_t i;

    for (i = 0U; i < 100U; i++)
    {
        storage_log_add_fault(&log, i, i);
        CHECK_EQ_UINT(log.faults[(log.fault_total - 1U) % 8U].mask, i);
    }
    CHECK_EQ_UINT(log.fault_total, 100U);
}

BMS_TEST(stor_065, "T-APP-STOR-065",
         "Arıza halkası kaydedilip yeniden yüklenince aynen okunur",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_image_t image;

    boot();
    (void)storage_image_load(&image);
    image.log.boot_count = 3U;
    storage_log_add_fault(&image.log, 0x80U, 777U);
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    boot();
    memset(&image, 0, sizeof(image));

    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    CHECK_EQ_UINT(image.log.fault_total, 1U);
    CHECK_EQ_UINT(image.log.faults[0].mask, 0x80U);
    CHECK_EQ_UINT(image.log.faults[0].boot_count, 3U);
    CHECK_EQ_UINT(image.log.faults[0].uptime_ms, 777U);
}

BMS_TEST(stor_066, "T-APP-STOR-066",
         "Şarj akımı (artı) toplam deşarja eklenmez ve birikmiş kesri silmez",
         "K-29, REQ-COM-006")
{
    uint32_t total = 5U;
    uint32_t rest = 1000U;

    storage_log_count_discharge(&total, &rest, 10000, 3600000U);

    CHECK_EQ_UINT(total, 5U);
    CHECK_EQ_UINT(rest, 1000U);
}

BMS_TEST(stor_067, "T-APP-STOR-067",
         "Sıfır akım toplamı değiştirmez",
         "K-29, REQ-COM-006")
{
    uint32_t total = 5U;
    uint32_t rest = 3599999U;

    storage_log_count_discharge(&total, &rest, 0, 100U);

    CHECK_EQ_UINT(total, 5U);
    CHECK_EQ_UINT(rest, 3599999U);
}

BMS_TEST(stor_068, "T-APP-STOR-068",
         "1 mAh'ın 1 mA·ms eksiğinde toplam artmaz, kesir saklanır",
         "K-29, REQ-COM-006")
{
    uint32_t total = 0U;
    uint32_t rest = 0U;

    storage_log_count_discharge(&total, &rest, -1, 3599999U);

    CHECK_EQ_UINT(total, 0U);
    CHECK_EQ_UINT(rest, 3599999U);
}

BMS_TEST(stor_069, "T-APP-STOR-069",
         "Tam 3 600 000 mA·ms 1 mAh sayılır ve kesir 0 olur",
         "K-29, REQ-COM-006")
{
    uint32_t total = 0U;
    uint32_t rest = 0U;

    storage_log_count_discharge(&total, &rest, -1000, 3600U);

    CHECK_EQ_UINT(total, 1U);
    CHECK_EQ_UINT(rest, 0U);
}

BMS_TEST(stor_070, "T-APP-STOR-070",
         "Önceki kesir yeni örnekle 1 mAh'ı 1 mA·ms aşınca 1 eklenir, kesir 1 kalır",
         "K-29, REQ-COM-006")
{
    uint32_t total = 0U;
    uint32_t rest = 3599999U;

    storage_log_count_discharge(&total, &rest, -2, 1U);

    CHECK_EQ_UINT(total, 1U);
    CHECK_EQ_UINT(rest, 1U);
}

BMS_TEST(stor_071, "T-APP-STOR-071",
         "100 ms'lik 144 adım 2,5 A deşarj tam 10 mAh eder (kesir kaybolmaz)",
         "K-29, REQ-COM-006")
{
    uint32_t total = 0U;
    uint32_t rest = 0U;
    uint32_t i;

    for (i = 0U; i < 144U; i++)
    {
        storage_log_count_discharge(&total, &rest, -2500, 100U);
    }

    CHECK_EQ_UINT(total, 10U);
    CHECK_EQ_UINT(rest, 0U);
}

BMS_TEST(stor_072, "T-APP-STOR-072",
         "Bir saat 2,5 A deşarj 2500 mAh (bir eşdeğer döngü) ekler",
         "K-29, REQ-COM-006")
{
    uint32_t total = 100U;
    uint32_t rest = 0U;

    storage_log_count_discharge(&total, &rest, -2500, 3600000U);

    CHECK_EQ_UINT(total, 2600U);
    CHECK_EQ_UINT(rest, 0U);
}

BMS_TEST(stor_073, "T-APP-STOR-073",
         "Süre 0 ise toplam ve kesir değişmez",
         "K-29, REQ-COM-006")
{
    uint32_t total = 7U;
    uint32_t rest = 123U;

    storage_log_count_discharge(&total, &rest, -50000, 0U);

    CHECK_EQ_UINT(total, 7U);
    CHECK_EQ_UINT(rest, 123U);
}

BMS_TEST(stor_074, "T-APP-STOR-074",
         "En negatif akım ve en uzun süre ara işlemde taşmaz",
         "REQ-SW-025, K-29")
{
    uint32_t total = 0U;
    uint32_t rest = 0U;
    uint64_t product = 2147483648ULL * 3600U;

    storage_log_count_discharge(&total, &rest, INT32_MIN, 3600U);

    CHECK_EQ_UINT(total, (uint32_t)(product / 3600000ULL));
    CHECK_EQ_UINT(rest, (uint32_t)(product % 3600000ULL));
}

BMS_TEST(stor_075, "T-APP-STOR-075",
         "Toplam ya da kesir işaretçisi NULL ise hiçbir değer değişmez",
         "REQ-SW-010")
{
    uint32_t total = 3U;
    uint32_t rest = 4U;

    storage_log_count_discharge(NULL, &rest, -1000, 100000U);
    storage_log_count_discharge(&total, NULL, -1000, 100000U);

    CHECK_EQ_UINT(total, 3U);
    CHECK_EQ_UINT(rest, 4U);
}

BMS_TEST(stor_076, "T-APP-STOR-076",
         "Açılışta bekleyen sıfırlama isteği yoktur",
         "K-31, REQ-SYS-024")
{
    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_NONE);
}

BMS_TEST(stor_077, "T-APP-STOR-077",
         "OFFSET sıfırlama isteği bir kez verilir, ikinci alışta NONE döner",
         "K-31, REQ-SYS-024")
{
    storage_request_reset(STORAGE_RESET_OFFSET);

    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_OFFSET);
    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_NONE);
}

BMS_TEST(stor_078, "T-APP-STOR-078",
         "FULL sıfırlama isteği bir kez verilir, ikinci alışta NONE döner",
         "K-31, REQ-SYS-024")
{
    storage_request_reset(STORAGE_RESET_FULL);

    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_FULL);
    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_NONE);
}

BMS_TEST(stor_079, "T-APP-STOR-079",
         "Alınmadan ikinci istek gelirse son istek geçerlidir",
         "K-31, REQ-SYS-024")
{
    storage_request_reset(STORAGE_RESET_FULL);
    storage_request_reset(STORAGE_RESET_OFFSET);

    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_OFFSET);
    CHECK_EQ_INT(storage_take_reset_request(), STORAGE_RESET_NONE);
}

BMS_TEST(stor_080, "T-APP-STOR-080",
         "İstek bırakmak tek başına flash'ı silmez ya da yazmaz",
         "K-31, altyapı")
{
    boot();
    write_byte_record(1U);

    storage_request_reset(STORAGE_RESET_FULL);

    CHECK_EQ_UINT(fake_flash.write_calls, 1U);
    CHECK_EQ_UINT(fake_flash.erase_calls, 1U);
    CHECK_EQ_UINT(read_byte_record(), 1U);
}
