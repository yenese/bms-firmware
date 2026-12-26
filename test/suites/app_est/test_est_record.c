/** @file test_est_record.c
 *
 * @brief Kayıt yükleme, kayıt isteme zamanı, kaydın alınması ve ofset bilgisinin silinmesi (K-31).
 */

#include "est_helpers.h"

BMS_TEST(est_059, "T-APP-EST-059",
         "Kayıt NULL ise kayıtsız başlar ve BMS_OK döner (len ne olursa olsun)",
         "REQ-SW-010, REQ-SW-025, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    CHECK_EQ_INT(estimation_init(NULL, 352U), BMS_OK);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_060, "T-APP-EST-060",
         "Kayıt uzunluğu 0 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES + 1U] = { 0 };

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, 0U), BMS_ERR_PARAM);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_TRUE(out.valid);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_061, "T-APP-EST-061",
         "Kayıt uzunluğu 351 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES + 1U] = { 0 };

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, 351U), BMS_ERR_PARAM);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_TRUE(out.valid);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_062, "T-APP-EST-062",
         "Kayıt uzunluğu 353 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES + 1U] = { 0 };

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, 353U), BMS_ERR_PARAM);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_TRUE(out.valid);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_063, "T-APP-EST-063",
         "CRC'si bozuk kayıt BMS_ERR_CRC ile reddedilir, SoC varsayılandan başlar",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    rec[20] ^= 0x01U;

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_064, "T-APP-EST-064",
         "CRC sözcüğü bozuk kayıt reddedilir",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    rec[REC_BYTES - 1U] ^= 0x80U;

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_065, "T-APP-EST-065",
         "Sürümü 4 olan (CRC'si doğru) kayıt reddedilir",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    set_word(rec, 0U, 4U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_066, "T-APP-EST-066",
         "Sürümü 6 olan (CRC'si doğru) kayıt reddedilir",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    set_word(rec, 0U, 6U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_067, "T-APP-EST-067",
         "Tamamı sıfır kayıt reddedilir",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    memset(rec, 0, sizeof(rec));

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_068, "T-APP-EST-068",
         "Silinmiş flash deseni (tamamı 0xFF) kayıt reddedilir",
         "REQ-SW-025, REQ-COM-005, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.30f);
    }
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    memset(rec, 0xFF, sizeof(rec));

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    CHECK_NEAR(out.soc, 0.95, 0.001);
}

BMS_TEST(est_069, "T-APP-EST-069",
         "CRC'si doğru ama SoC 1'den büyük olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar",
         "REQ-SW-025, REQ-SW-010, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_SOC, 1.5f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_070, "T-APP-EST-070",
         "CRC'si doğru ama SoC NaN olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar",
         "REQ-SW-025, REQ-SW-010, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_SOC + 7U, NAN);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_071, "T-APP-EST-071",
         "CRC'si doğru ama hücre kapasitesi 0 olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar",
         "REQ-SW-025, REQ-SW-010, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_CAPACITY + 3U, 0.0f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_072, "T-APP-EST-072",
         "CRC'si doğru ama SoC varyansı negatif olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar",
         "REQ-SW-025, REQ-SW-010, K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_P11, -0.1f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);

    CHECK_EQ_INT(estimation_init(rec, REC_BYTES), BMS_ERR_CRC);
    CHECK_FALSE(estimation_offset_learned());
}

BMS_TEST(est_073, "T-APP-EST-073",
         "Aralık dışı değerli kaydı çekirdek yüklemez: SoC varsayılandan başlar",
         "REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);
    set_float(rec, REC_SOC, 1.5f);
    seal(rec);
    (void)estimation_init(rec, REC_BYTES);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    step(false);

    CHECK_NEAR(out.cell_soc[0], 0.95, 0.001);
    CHECK_NEAR(out.cell_soc[1], 0.95, 0.001);
}

BMS_TEST(est_074, "T-APP-EST-074",
         "Geçerli kayıttan açılışta SoC, kapasite ve SoH kayıttan devam eder",
         "REQ-COM-005, K-29, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.37f);
        set_float(rec, REC_CAPACITY + i, 2.25f);
    }
    set_float(rec, REC_SOH_SHOWN, 0.9f);
    seal(rec);
    boot_from(rec);
    step(false);

    CHECK_NEAR(out.soc, 0.37, 0.001);
    CHECK_NEAR(out.soh, 0.9, 0.001);
    CHECK_NEAR(out.soh_min, 0.9, 0.001);
    CHECK_NEAR(out.remaining_ah, 0.37 * 2.25, 0.01);
}

BMS_TEST(est_075, "T-APP-EST-075",
         "estimation_init kendisine verilen tamponu kopyalar: sonradan değişmesi yüklemeyi etkilemez",
         "altyapı, K-30")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.37f);
    }
    seal(rec);
    boot_from(rec);
    memset(rec, 0, sizeof(rec));
    step(false);

    CHECK_NEAR(out.soc, 0.37, 0.001);
}

BMS_TEST(est_076, "T-APP-EST-076",
         "init çağrılmadan save BMS_ERR_STATE döner",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_ERR_STATE);
}

BMS_TEST(est_077, "T-APP-EST-077",
         "Henüz kayıt istenmeden save BMS_ERR_STATE döner ve tampon değişmez",
         "REQ-SW-010, REQ-SW-025, K-30")
{
    uint8_t rec[REC_BYTES];

    memset(rec, 0xA5, sizeof(rec));
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(10U, false);

    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_ERR_STATE);
    CHECK_EQ_UINT(rec[0], 0xA5U);
}

BMS_TEST(est_078, "T-APP-EST-078",
         "save NULL tampon ya da 351 bayt ile BMS_ERR_PARAM döner",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);

    CHECK_EQ_INT(estimation_save(NULL, REC_BYTES), BMS_ERR_PARAM);
    CHECK_EQ_INT(estimation_save(rec, 351U), BMS_ERR_PARAM);
}

BMS_TEST(est_079, "T-APP-EST-079",
         "save büyük ve hizasız tampona tam 352 bayt yazar, taşmaz",
         "REQ-SW-010, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];
    uint8_t big[REC_BYTES + 3U];

    make_record(rec);
    memset(big, 0xA5, sizeof(big));

    CHECK_EQ_INT(estimation_save(&big[1], REC_BYTES + 2U), BMS_OK);
    CHECK_MEM_EQ(&big[1], rec, REC_BYTES);
    CHECK_EQ_UINT(big[0], 0xA5U);
    CHECK_EQ_UINT(big[REC_BYTES + 1U], 0xA5U);
}

BMS_TEST(est_080, "T-APP-EST-080",
         "Üretilen kayıt sürüm 5 ve bağımsız hesaplanan CRC-32 ile mühürlüdür",
         "K-30, REQ-SW-025")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);

    CHECK_EQ_UINT(get_word(rec, 0U), 5U);
    CHECK_EQ_UINT(get_word(rec, REC_CRC), crc32_bytes(rec, REC_CRC * 4U));
}

BMS_TEST(est_081, "T-APP-EST-081",
         "İlk adımda kayıt istenmez",
         "K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    step(false);

    CHECK_FALSE(estimation_save_due(&out));
}

BMS_TEST(est_082, "T-APP-EST-082",
         "Kayıt isteği yalnız bir kez bildirilir; kayıt sonra yine alınabilir",
         "K-30")
{
    uint8_t rec[REC_BYTES];

    make_record(rec);

    CHECK_FALSE(estimation_save_due(&out));
    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_OK);
}

BMS_TEST(est_083, "T-APP-EST-083",
         "Kayıt isteği sorulmazsa sonraki adımlarda da saklanır",
         "K-30, altyapı")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    step(false);
    estimation_prepare_shutdown();
    steps(20U, false);

    CHECK_TRUE(estimation_save_due(&out));
}

BMS_TEST(est_084, "T-APP-EST-084",
         "save_due NULL ile false döner ve bekleyen isteği tüketmez",
         "REQ-SW-010, REQ-SW-025")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    step(false);
    estimation_prepare_shutdown();
    step(false);

    CHECK_FALSE(estimation_save_due(NULL));
    CHECK_TRUE(estimation_save_due(&out));
}

BMS_TEST(est_085, "T-APP-EST-085",
         "init çağrılmadan save_due false döner",
         "REQ-SW-010, REQ-SW-025")
{
    CHECK_FALSE(estimation_save_due(&out));
}

BMS_TEST(est_086, "T-APP-EST-086",
         "10 dakika (6000 adım) dolmadan kayıt istenmez, dolunca istenir",
         "REQ-COM-005, K-29, K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    bq.measured_while_balancing = true;
    steps(6000U, false);
    CHECK_FALSE(estimation_save_due(&out));

    step(false);
    CHECK_TRUE(estimation_save_due(&out));
}

BMS_TEST(est_087, "T-APP-EST-087",
         "SoC kayıtlı değerden 1 puan uzaklaşınca kayıt istenir, daha önce istenmez",
         "REQ-COM-005, K-29, K-30")
{
    uint32_t i;
    float first;

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(-2500, 3300U);
    bq.measured_while_balancing = true;
    step(false);
    first = out.soc;
    for (i = 0U; i < 1000U; i++)
    {
        step(false);
        if (estimation_save_due(&out))
        {
            break;
        }
        CHECK(fabsf(out.soc - first) < 0.01f);
    }
    CHECK(fabsf(out.soc - first) >= 0.00999f);
    CHECK(i < 400U);
}

BMS_TEST(est_088, "T-APP-EST-088",
         "prepare_shutdown sonrası bir sonraki adım kayıt ister ve kapanış girişi tek adımlıktır",
         "K-30")
{
    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    step(false);
    estimation_prepare_shutdown();
    CHECK_FALSE(estimation_save_due(&out));
    step(false);

    CHECK_TRUE(estimation_save_due(&out));
    CHECK_FALSE(bms_karta_giden_U.kapanis);
    step(false);
    CHECK_FALSE(estimation_save_due(&out));
}

BMS_TEST(est_089, "T-APP-EST-089",
         "init çağrılmadan prepare_shutdown etkisizdir",
         "REQ-SW-010, REQ-SW-025")
{
    estimation_prepare_shutdown();

    CHECK_FALSE(bms_karta_giden_U.kapanis);
}

BMS_TEST(est_090, "T-APP-EST-090",
         "Ofset bilgisi silinince yalnız 38. sözcük 0 olur ve CRC yenilenir; diğer 86 sözcük aynı kalır",
         "K-31, REQ-SYS-024")
{
    uint8_t rec[REC_BYTES];
    uint8_t before[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.37f);
        set_float(rec, REC_CAPACITY + i, 2.25f);
    }
    set_float(rec, REC_OFFSET, 0.02f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    memcpy(before, rec, sizeof(rec));

    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_OK);

    CHECK_EQ_UINT(get_word(rec, REC_LEARNED), 0U);
    CHECK_EQ_UINT(get_word(rec, REC_CRC), crc32_bytes(rec, REC_CRC * 4U));
    for (i = 0U; i < 88U; i++)
    {
        if ((i != REC_LEARNED) && (i != REC_CRC))
        {
            CHECK_EQ_UINT(get_word(rec, i), get_word(before, i));
        }
    }
}

BMS_TEST(est_091, "T-APP-EST-091",
         "Ofset bilgisi silinmiş kayıtla açılışta kalibrasyon istenir ama SoC ve ofset değeri korunur",
         "K-31, REQ-SYS-024")
{
    uint8_t rec[REC_BYTES];
    uint32_t i;

    make_record(rec);
    for (i = 0U; i < 8U; i++)
    {
        set_float(rec, REC_SOC + i, 0.37f);
    }
    set_float(rec, REC_OFFSET, -0.02f);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_OK);
    boot_from(rec);

    CHECK_FALSE(estimation_offset_learned());
    step(false);
    CHECK_NEAR(out.soc, 0.37, 0.001);
    CHECK_EQ_INT(out.offset_ma, 20);
}

BMS_TEST(est_092, "T-APP-EST-092",
         "Ofset bilgisi zaten 0 olan kayıtta silme BMS_OK döner ve kayıt değişmez",
         "K-31, REQ-SYS-024")
{
    uint8_t rec[REC_BYTES];
    uint8_t before[REC_BYTES];

    make_record(rec);
    memcpy(before, rec, sizeof(rec));

    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_OK);
    CHECK_MEM_EQ(rec, before, sizeof(rec));
}

BMS_TEST(est_093, "T-APP-EST-093",
         "Ofset silme çalışan modülün durumuna ve bekleyen kayda dokunmaz",
         "K-31, REQ-SYS-024")
{
    uint8_t rec[REC_BYTES];
    uint8_t live[REC_BYTES];

    CHECK_EQ_INT(estimation_init(NULL, 0U), BMS_OK);
    make_bq(0, 3300U);
    steps(154U, true);
    CHECK_EQ_INT(estimation_save(rec, sizeof(rec)), BMS_OK);
    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_OK);

    CHECK_TRUE(estimation_offset_learned());
    CHECK_TRUE(estimation_save_due(&out));
    CHECK_EQ_INT(estimation_save(live, sizeof(live)), BMS_OK);
    CHECK_EQ_UINT(get_word(live, REC_LEARNED), 1U);
}

BMS_TEST(est_094, "T-APP-EST-094",
         "Ofset silmede NULL ya da 352'den farklı uzunluk BMS_ERR_PARAM döner, kayıt değişmez",
         "REQ-SW-010, REQ-SW-025, K-31")
{
    uint8_t rec[REC_BYTES + 1U] = { 0 };
    uint8_t before[REC_BYTES + 1U];

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    memcpy(before, rec, sizeof(rec));

    CHECK_EQ_INT(estimation_clear_offset_learned(NULL, REC_BYTES), BMS_ERR_PARAM);
    CHECK_EQ_INT(estimation_clear_offset_learned(rec, 351U), BMS_ERR_PARAM);
    CHECK_EQ_INT(estimation_clear_offset_learned(rec, 353U), BMS_ERR_PARAM);
    CHECK_MEM_EQ(rec, before, sizeof(rec));
}

BMS_TEST(est_095, "T-APP-EST-095",
         "Ofset silmede CRC'si bozuk kayıt BMS_ERR_CRC döner ve tampon değişmez",
         "REQ-SW-010, REQ-SW-025, K-31")
{
    uint8_t rec[REC_BYTES];
    uint8_t before[REC_BYTES];

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    rec[8] ^= 0x01U;
    memcpy(before, rec, sizeof(rec));

    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_ERR_CRC);
    CHECK_MEM_EQ(rec, before, sizeof(rec));
}

BMS_TEST(est_096, "T-APP-EST-096",
         "Ofset silmede sürümü yanlış kayıt BMS_ERR_CRC döner ve tampon değişmez",
         "REQ-SW-010, REQ-SW-025, K-31")
{
    uint8_t rec[REC_BYTES];
    uint8_t before[REC_BYTES];

    make_record(rec);
    set_word(rec, REC_LEARNED, 1U);
    seal(rec);
    set_word(rec, 0U, 4U);
    seal(rec);
    memcpy(before, rec, sizeof(rec));

    CHECK_EQ_INT(estimation_clear_offset_learned(rec, sizeof(rec)), BMS_ERR_CRC);
    CHECK_MEM_EQ(rec, before, sizeof(rec));
}
