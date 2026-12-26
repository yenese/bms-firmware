/** @file test_est_offset.c
 *
 * @brief Ofset kalibrasyonunun sarmalayıcıdan görülen zamanlaması, işareti ve estimation_offset_learned.
 * Kartta sınanacak: KART_TESTLERI 64.
 */

#include "est_helpers.h"

BMS_TEST(est_043, "T-APP-EST-043",
         "FET'ler kapalıyken ofset kalibrasyonu 400 ms'de başlamaz, 500 ms'de başlar",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(4U, true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);

    step(true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, EST_F_OFFSET_CAL);
}

BMS_TEST(est_044, "T-APP-EST-044",
         "FET açıkken ofset kalibrasyonu yapılmaz",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(300U, false);

    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_045, "T-APP-EST-045",
         "Kalibrasyon sırasında FET açılırsa bekleme süresi baştan sayılır",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(10U, true);
    step(false);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
    steps(4U, true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
    step(true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, EST_F_OFFSET_CAL);
}

BMS_TEST(est_046, "T-APP-EST-046",
         "FET'ler kapalı ve akım 500 mA iken ofset kalibrasyonu yapılır",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(500, 3300U);
    steps(20U, true);

    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, EST_F_OFFSET_CAL);
}

BMS_TEST(est_047, "T-APP-EST-047",
         "FET'ler kapalı ve akım -500 mA iken ofset kalibrasyonu yapılır",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-500, 3300U);
    steps(20U, true);

    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, EST_F_OFFSET_CAL);
}

BMS_TEST(est_048, "T-APP-EST-048",
         "FET'ler kapalı ve akım 510 mA iken ofset kalibrasyonu yapılmaz",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(510, 3300U);
    steps(20U, true);

    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
}

BMS_TEST(est_049, "T-APP-EST-049",
         "FET'ler kapalı ve akım -510 mA iken ofset kalibrasyonu yapılmaz",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-510, 3300U);
    steps(20U, true);

    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
}

BMS_TEST(est_050, "T-APP-EST-050",
         "15 s ölçümden bir adım önce ofset öğrenilmiş sayılmaz, 150. ölçümde sayılır ve kayıt istenir",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(153U, true);
    CHECK_FALSE(estimation_offset_learned());
    CHECK_FALSE(estimation_save_due(&out));

    step(true);
    CHECK_TRUE(estimation_offset_learned());
    CHECK_TRUE(estimation_save_due(&out));
}

BMS_TEST(est_051, "T-APP-EST-051",
         "FET'ler kapalıyken 30 mA okunan akım 30 mA ofset olarak öğrenilir (işaret şarj +)",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(30, 3300U);
    steps(600U, true);

    CHECK_NEAR(out.offset_ma, 30, 2);
}

BMS_TEST(est_052, "T-APP-EST-052",
         "FET'ler kapalıyken -30 mA okunan akım -30 mA ofset olarak öğrenilir (işaret şarj +)",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-30, 3300U);
    steps(600U, true);

    CHECK_NEAR(out.offset_ma, -30, 2);
}

BMS_TEST(est_053, "T-APP-EST-053",
         "Ofset kalibrasyonu 60 s sonunda biter: 604. adımda sürer, 605. adımda kalkar",
         "K-30, REQ-EST-001")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(604U, true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, EST_F_OFFSET_CAL);

    step(true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
    steps(100U, true);
    CHECK_EQ_UINT(out.flags & EST_F_OFFSET_CAL, 0U);
}

BMS_TEST(est_054, "T-APP-EST-054",
         "Öğrenilmiş ofsetli kayıttan açılışta offset_learned daha ilk adımdan önce true'dur",
         "K-30, REQ-SYS-016")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_OK);

    CHECK_TRUE(estimation_offset_learned());
}

BMS_TEST(est_055, "T-APP-EST-055",
         "Kayıttaki 'ofset öğrenildi' sözcüğü 0 ise offset_learned false'tur",
         "K-30, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_word(rec, REC_LEARNED, 0U);
    seal(rec);
    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_OK);

    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_056, "T-APP-EST-056",
         "Kayıttaki 'ofset öğrenildi' sözcüğü 2 ise offset_learned false'tur",
         "K-30, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_word(rec, REC_LEARNED, 2U);
    seal(rec);
    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_OK);

    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_057, "T-APP-EST-057",
         "Ofset öğrenilmemiş kayıtta save sonrası offset_learned false kalır",
         "K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);

    CHECK_EQ_UINT(get_word(rec, REC_LEARNED), 0U);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_058, "T-APP-EST-058",
         "Ofset öğrenildikten sonra alınan kayıtla yeniden açılışta öğrenilmiş bilgisi ve ofset değeri korunur",
         "K-30, REQ-EST-001")
{
    uint8_t rec[REC_BYTES];

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(30, 3300U);
    steps(154U, true);
    CHECK_TRUE(estimation_save_due(&out));
    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_OK);
    CHECK_EQ_UINT(get_word(rec, REC_LEARNED), 1U);

    boot_from(rec);
    CHECK_TRUE(estimation_offset_learned());
    step(false);
    CHECK_NEAR(out.offset_ma, 30, 3);
}
