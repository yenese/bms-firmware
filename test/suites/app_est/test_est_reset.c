/** @file test_est_reset.c
 *
 * @brief est_reset isteği (K-29) ve kestirim kaydının storage üzerinden gidiş-dönüşü.
 * system.c'deki görev akışı (reset_and_restart, est_save_pending, toplam deşarjın sıfırlanması) burada sınanmaz.
 */

#include "est_helpers.h"
#include "fake_bsp.h"
#include "storage.h"

static void persist(void)
{
    storage_image_t image;

    CHECK_EQ_INT(bsp_flash_init(), BMS_OK);
    CHECK_EQ_INT(storage_init(), BMS_OK);
    memset(&image, 0, sizeof(image));
    image.version = STORAGE_IMAGE_VERSION;
    image.log.boot_count = 7U;
    image.log.discharged_mah = 1234U;
    CHECK_EQ_INT(estimation_save(image.est, sizeof(image.est)), BMS_OK);
    image.est_len = STORAGE_EST_SIZE;
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);
}

static void reload(storage_image_t *image)
{
    CHECK_EQ_INT(storage_init(), BMS_OK);
    CHECK_EQ_INT(storage_image_load(image), BMS_OK);
}

BMS_TEST(est_097, "T-APP-EST-097",
         "İstek yokken apply_reset false döner",
         "K-29, REQ-SW-026")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);

    CHECK_FALSE(estimation_apply_reset(true));
    CHECK_FALSE(estimation_apply_reset(false));
}

BMS_TEST(est_098, "T-APP-EST-098",
         "init çağrılmadan istek uygulanmaz",
         "REQ-SW-010, K-29")
{
    estimation_request_reset();

    CHECK_FALSE(estimation_apply_reset(true));
}

BMS_TEST(est_099, "T-APP-EST-099",
         "init, öncesinde bırakılmış sıfırlama isteğini siler",
         "REQ-SW-026, K-29")
{
    estimation_request_reset();
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);

    CHECK_FALSE(estimation_apply_reset(true));
}

BMS_TEST(est_100, "T-APP-EST-100",
         "FET'ler kapalıyken istek bir kez uygulanır",
         "K-29, REQ-SYS-024")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    estimation_request_reset();

    CHECK_TRUE(estimation_apply_reset(true));
    CHECK_FALSE(estimation_apply_reset(true));
}

BMS_TEST(est_101, "T-APP-EST-101",
         "FET açıkken gelen istek düşer, sonradan FET'ler kapanınca uygulanmaz",
         "K-29, REQ-SYS-024")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    steps(600U, false);
    estimation_request_reset();

    CHECK_FALSE(estimation_apply_reset(false));
    CHECK_FALSE(estimation_apply_reset(true));
    step(false);
    CHECK(out.soc < 0.94f);
}

BMS_TEST(est_102, "T-APP-EST-102",
         "Sıfırlama SoC, SoH, kapasite ve ofseti varsayılanlara döndürür",
         "K-29")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.37f);
        set_float(rec, REC_CAPACITY + i, 2.0f);
    }
    set_float(rec, REC_SOH_SHOWN, 0.8f);
    set_float(rec, REC_OFFSET, -0.02f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    boot_from(rec);
    step(false);
    estimation_request_reset();

    CHECK_TRUE(estimation_apply_reset(true));
    CHECK_FALSE(estimation_offset_learned());
    bq.measured_while_balancing = true;
    step(true);

    CHECK_NEAR(out.soc, 0.95, 0.001);
    CHECK_NEAR(out.soh, 1.0, 1e-6);
    CHECK_NEAR(out.soh_min, 1.0, 1e-6);
    CHECK_EQ_INT(out.offset_ma, 0);
}

BMS_TEST(est_103, "T-APP-EST-103",
         "Sıfırlamadan sonraki ilk adımda yeni (varsayılan) kayıt istenir ve flash'takinin yerine geçebilir",
         "K-29, REQ-COM-005")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    estimation_request_reset();
    CHECK_TRUE(estimation_apply_reset(true));
    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_ERR_STATE);
    CHECK_FALSE(estimation_save_due(&out));
    bq.measured_while_balancing = true;
    step(true);

    CHECK_TRUE(estimation_save_due(&out));
    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_OK);
    CHECK_NEAR(get_float(rec, REC_SOC), 0.95, 0.001);
    CHECK_NEAR(get_float(rec, REC_CAPACITY), 2.5, 0.001);
    CHECK_EQ_UINT(get_word(rec, REC_LEARNED), 0U);
}

BMS_TEST(est_104, "T-APP-EST-104",
         "Sıfırlama geçersiz adım sayacını da sıfırlar",
         "K-29, altyapı")
{
    uint32_t i;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    for (i = 0U; i < 10U; i++)
    {
        estimation_step(NULL, true, i, &out);
    }
    estimation_request_reset();
    CHECK_TRUE(estimation_apply_reset(true));
    estimation_step(NULL, true, i, &out);

    CHECK_EQ_UINT(out.fail_count, 1U);
}

BMS_TEST(est_105, "T-APP-EST-105",
         "Kestirim kaydı kalıcı kayda konup flash'tan geri okununca SoC kaldığı yerden sürer",
         "K-29, K-31, REQ-COM-005")
{
    storage_image_t image;
    float saved_soc;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    steps(1000U, false);
    estimation_prepare_shutdown();
    step(false);
    saved_soc = out.soc;
    persist();

    reload(&image);
    boot_from(image.est);
    step(false);

    CHECK_NEAR(out.soc, saved_soc, 0.0005);
}

BMS_TEST(est_106, "T-APP-EST-106",
         "Ofset sıfırlama akışı: saklanan blokta bilgi silinip yazılınca açılışta ofset öğrenilmemiş, SoC ve sayaçlar aynı",
         "K-29, K-31, REQ-COM-005")
{
    storage_image_t image;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(154U, true);
    persist();
    reload(&image);
    CHECK_EQ_INT(estimation_clear_offset_learned(image.est, image.est_len), BMS_OK);
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    reload(&image);
    CHECK_EQ_INT(estimation_init(image.est, image.est_len), BMS_OK);
    CHECK_FALSE(estimation_offset_learned());
    CHECK_EQ_UINT(image.log.boot_count, 7U);
    CHECK_EQ_UINT(image.log.discharged_mah, 1234U);
}

BMS_TEST(est_107, "T-APP-EST-107",
         "Genel sıfırlama akışı: kestirim bloğu boş kayıttan açılışta her şey varsayılan, ofset öğrenilmemiş",
         "K-31, REQ-COM-005")
{
    storage_image_t image;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(154U, true);
    persist();
    reload(&image);
    image.est_len = 0U;
    memset(image.est, 0, sizeof(image.est));
    image.log.discharged_mah = 0U;
    CHECK_EQ_INT(storage_write(&image, sizeof(image)), BMS_OK);

    reload(&image);
    CHECK_EQ_UINT(image.est_len, 0U);
    CHECK_EQ_UINT(image.log.boot_count, 7U);
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    CHECK_FALSE(estimation_offset_learned());
}
