/** @file test_storage_image.c
 *
 * @brief Kalıcı kayıt biçimi: 468 baytlık kayıt, eski 352 baytlık kayıt, sürüm ve uzunluk reddi, açılış sayacı.
 * Kartta sınanacak: enerji kesip verince kaydın korunması (KART_TESTLERI 77).
 */

#include <string.h>

#include "stor_helpers.h"

static void pattern(uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0U; i < len; i++)
    {
        data[i] = (uint8_t)((i * 13U) + 5U);
    }
}

static void fill_image(storage_image_t *image)
{
    memset(image, 0, sizeof(*image));
    image->version = 1U;
    image->est_len = 352U;
    image->log.boot_count = 41U;
    image->log.discharged_mah = 12345U;
    image->log.fault_total = 3U;
    image->log.faults[2].mask = 0x40U;
    image->log.faults[2].boot_count = 40U;
    image->log.faults[2].uptime_ms = 5000U;
    pattern(image->est, sizeof(image->est));
}

static int image_is_blank(const storage_image_t *image)
{
    storage_image_t blank;

    memset(&blank, 0, sizeof(blank));
    blank.version = 1U;
    return memcmp(image, &blank, sizeof(blank)) == 0;
}

BMS_TEST(stor_039, "T-APP-STOR-039",
         "Kalıcı kayıt 468 bayt, kestirim bloğu 352 bayt ve halka 8 elemanlıdır",
         "K-29")
{
    CHECK_EQ_UINT(sizeof(storage_image_t), 468U);
    CHECK_EQ_UINT(STORAGE_EST_SIZE, 352U);
    CHECK_EQ_UINT(LIM_LOG_FAULT_COUNT, 8U);
    CHECK_EQ_UINT(STORAGE_IMAGE_VERSION, 1U);
}

BMS_TEST(stor_040, "T-APP-STOR-040",
         "image_load NULL ile BMS_ERR_PARAM döner",
         "REQ-SW-010")
{
    boot();

    CHECK_EQ_INT(storage_image_load(NULL), BMS_ERR_PARAM);
}

BMS_TEST(stor_041, "T-APP-STOR-041",
         "Kayıt yokken image_load hata döner, image sıfırlanır ve sürüm 1 olur",
         "K-29, REQ-COM-005")
{
    storage_image_t image;

    memset(&image, 0xA5, sizeof(image));
    boot();

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_STATE);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_042, "T-APP-STOR-042",
         "Depo hazır değilken image_load BMS_ERR_STATE döner ve image yine sıfırlanır",
         "REQ-SW-025")
{
    storage_image_t image;

    memset(&image, 0xA5, sizeof(image));

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_STATE);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_043, "T-APP-STOR-043",
         "Yazılan kalıcı kayıt yeniden açılışta bayt bayt aynı yüklenir",
         "K-29, REQ-COM-005, REQ-COM-006")
{
    storage_image_t in;
    storage_image_t out;

    fill_image(&in);
    boot();
    CHECK_EQ_INT(storage_write(&in, sizeof(in)), BMS_OK);
    boot();

    CHECK_EQ_INT(storage_image_load(&out), BMS_OK);
    CHECK_MEM_EQ(&out, &in, sizeof(in));
}

BMS_TEST(stor_044, "T-APP-STOR-044",
         "Sürümü 0 olan 468 baytlık kayıt reddedilir (BMS_ERR_CRC) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    storage_image_t image;

    fill_image(&image);
    image.version = 0U;
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_CRC);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_045, "T-APP-STOR-045",
         "Sürümü 2 olan 468 baytlık kayıt reddedilir (BMS_ERR_CRC) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    storage_image_t image;

    fill_image(&image);
    image.version = 2U;
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_CRC);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_046, "T-APP-STOR-046",
         "Kestirim uzunluğu 353 olan kayıt reddedilir ve image sıfırlanır",
         "REQ-SW-025, K-29")
{
    storage_image_t image;

    fill_image(&image);
    image.est_len = 353U;
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_CRC);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_047, "T-APP-STOR-047",
         "Kestirim bloğu olmayan (est_len 0) kayıt kabul edilir, sayaçlar korunur",
         "K-29, K-31")
{
    storage_image_t image;

    fill_image(&image);
    image.est_len = 0U;
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    memset(&image, 0, sizeof(image));

    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    CHECK_EQ_UINT(image.est_len, 0U);
    CHECK_EQ_UINT(image.log.boot_count, 41U);
}

BMS_TEST(stor_048, "T-APP-STOR-048",
         "Eski 352 baytlık kayıt tanınır: kestirim bloğu alınır, sayaçlar ve arıza halkası 0 başlar",
         "K-29, REQ-COM-006")
{
    uint8_t old[352];
    storage_image_t image;
    storage_log_t zero;

    pattern(old, sizeof(old));
    memset(&zero, 0, sizeof(zero));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(old, 352U), BMS_OK);
    boot();

    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    CHECK_EQ_UINT(image.version, 1U);
    CHECK_EQ_UINT(image.est_len, 352U);
    CHECK_MEM_EQ(image.est, old, sizeof(old));
    CHECK_MEM_EQ(&image.log, &zero, sizeof(zero));
}

BMS_TEST(stor_049, "T-APP-STOR-049",
         "Uzunluğu 1 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 1U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_050, "T-APP-STOR-050",
         "Uzunluğu 100 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 100U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_051, "T-APP-STOR-051",
         "Uzunluğu 351 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 351U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_052, "T-APP-STOR-052",
         "Uzunluğu 353 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 353U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_053, "T-APP-STOR-053",
         "Uzunluğu 467 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 467U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_054, "T-APP-STOR-054",
         "Uzunluğu 469 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 469U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_055, "T-APP-STOR-055",
         "Uzunluğu 500 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır",
         "K-29, REQ-SW-025")
{
    uint8_t data[500];
    storage_image_t image;

    pattern(data, sizeof(data));
    memset(&image, 0xA5, sizeof(image));
    boot();
    CHECK_EQ_INT(storage_write(data, 500U), BMS_OK);

    CHECK_EQ_INT(storage_image_load(&image), BMS_ERR_PARAM);
    CHECK_TRUE(image_is_blank(&image));
}

BMS_TEST(stor_056, "T-APP-STOR-056",
         "Eski kayıttan yüklenip ilk yazımda yeni biçime geçilir ve kestirim bloğu korunur",
         "K-29")
{
    uint8_t old[352];
    storage_image_t image;

    pattern(old, sizeof(old));
    boot();
    CHECK_EQ_INT(storage_write(old, 352U), BMS_OK);
    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    image.log.boot_count++;
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    boot();
    memset(&image, 0, sizeof(image));

    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    CHECK_EQ_UINT(image.log.boot_count, 1U);
    CHECK_MEM_EQ(image.est, old, sizeof(old));
}

BMS_TEST(stor_057, "T-APP-STOR-057",
         "Yeni 468 baytlık kayıt eski firmware'in 352 baytlık okumasında uzunluktan reddedilir",
         "K-29")
{
    storage_image_t image;
    uint8_t old[352];

    fill_image(&image);
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    CHECK_EQ_INT(storage_read(old, 352U), BMS_ERR_PARAM);
}

BMS_TEST(stor_058, "T-APP-STOR-058",
         "Son kalıcı kayıt bozulursa açılışta bir önceki kayıt yüklenir",
         "REQ-SW-025, REQ-COM-005")
{
    storage_image_t image;

    fill_image(&image);
    boot();
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    image.log.boot_count = 42U;
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    slot_ptr(1U)[100] ^= 0x01U;
    boot();

    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);
    CHECK_EQ_UINT(image.log.boot_count, 41U);
}

BMS_TEST(stor_059, "T-APP-STOR-059",
         "Açılış sayacı her açılışta yükle-artır-yaz akışıyla birer artar",
         "K-29, REQ-COM-006")
{
    storage_image_t image;
    uint32_t i;

    for (i = 1U; i <= 5U; i++)
    {
        boot();
        (void)storage_image_load(&image);
        image.log.boot_count++;
        CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
    }
    boot();
    CHECK_EQ_INT(storage_image_load(&image), BMS_OK);

    CHECK_EQ_UINT(image.log.boot_count, 5U);
}
