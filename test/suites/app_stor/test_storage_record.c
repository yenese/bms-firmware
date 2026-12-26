/** @file test_storage_record.c
 *
 * @brief Kayıt katmanı: yuva biçimi, CRC, sıra numarası, sayfa dönüşümü, bozuk kayıt, ECC, güç kesilmesi.
 * Kartta sınanacak: gerçek flash silme/yazma süresi, gerçek ECC NMI yolu ve endurance (KART_TESTLERI 77).
 */

#include <string.h>

#include "stor_helpers.h"

BMS_TEST(stor_001, "T-APP-STOR-001",
         "Bağımsız CRC-32 yardımcısı standart denetim değerini verir (123456789 -> CBF43926)",
         "altyapı")
{
    CHECK_EQ_UINT(test_crc32((const uint8_t *)"123456789", 9U), 0xCBF43926UL);
}

BMS_TEST(stor_002, "T-APP-STOR-002",
         "Flash sürücüsü hazır değilken storage_init BMS_ERR_STATE döner ve yazma reddedilir",
         "REQ-SW-010, K-29")
{
    uint8_t v = 1U;

    CHECK_EQ_INT(storage_init(), BMS_ERR_STATE);
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_STATE);
    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_STATE);
}

BMS_TEST(stor_003, "T-APP-STOR-003",
         "Açılışta flash okuması parametre hatası verirse storage_init aynı hatayı döndürür",
         "REQ-SW-010, REQ-SW-025")
{
    CHECK_EQ_INT(bsp_flash_init(), BMS_OK);
    fake_flash.read_status = BMS_ERR_PARAM;

    CHECK_EQ_INT(storage_init(), BMS_ERR_PARAM);
}

BMS_TEST(stor_004, "T-APP-STOR-004",
         "Boş flash'ta storage_init BMS_OK döner, okuma BMS_ERR_STATE verir, hiçbir sayfa silinmez",
         "K-29, REQ-COM-005")
{
    uint8_t v = 0x5AU;

    boot();

    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_STATE);
    CHECK_EQ_UINT(v, 0x5AU);
    CHECK_EQ_UINT(fake_flash.erase_calls, 0U);
    CHECK_EQ_UINT(fake_flash.write_calls, 0U);
}

BMS_TEST(stor_005, "T-APP-STOR-005",
         "storage_init çağrılmadan okuma ve yazma BMS_ERR_STATE döner",
         "REQ-SW-010")
{
    uint8_t v = 1U;

    CHECK_EQ_INT(bsp_flash_init(), BMS_OK);
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_STATE);
    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_flash.write_calls, 0U);
}

BMS_TEST(stor_006, "T-APP-STOR-006",
         "Yazmada NULL veri, 0 ya da 501 bayt BMS_ERR_PARAM döner ve flash'a dokunulmaz",
         "REQ-SW-010, K-29")
{
    uint8_t data[501] = { 0 };

    boot();

    CHECK_EQ_INT(storage_write(NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(storage_write(data, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(storage_write(data, 501U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_flash.write_calls, 0U);
    CHECK_EQ_UINT(fake_flash.erase_calls, 0U);
}

BMS_TEST(stor_007, "T-APP-STOR-007",
         "Okumada NULL tampon, 0 ya da 501 bayt BMS_ERR_PARAM döner",
         "REQ-SW-010")
{
    uint8_t data[501] = { 0 };

    boot();
    write_byte_record(7U);

    CHECK_EQ_INT(storage_read(NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(storage_read(data, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(storage_read(data, 501U), BMS_ERR_PARAM);
}

BMS_TEST(stor_008, "T-APP-STOR-008",
         "500 baytlık (en büyük) kayıt yazılır ve aynen okunur",
         "K-29")
{
    uint8_t in[500];
    uint8_t out[500] = { 0 };
    uint32_t i;

    for (i = 0U; i < sizeof(in); i++)
    {
        in[i] = (uint8_t)(i * 7U);
    }
    boot();

    CHECK_EQ_INT(storage_write(in, 500U), BMS_OK);
    CHECK_EQ_INT(storage_read(out, 500U), BMS_OK);
    CHECK_MEM_EQ(out, in, sizeof(in));
}

BMS_TEST(stor_009, "T-APP-STOR-009",
         "Yazılan yuva biçimi: seq 1, uzunluk, ayrılmış 0, veri, kalanı 0, ilk 508 baytın CRC-32'si",
         "K-29, altyapı")
{
    const uint8_t in[3] = { 0x11U, 0x22U, 0x33U };
    uint32_t i;

    boot();
    CHECK_EQ_INT(storage_write(in, 3U), BMS_OK);

    CHECK_EQ_UINT(slot_u32(0U, 0U), 1U);
    CHECK_EQ_UINT(slot_u32(0U, 4U), 3U);
    CHECK_MEM_EQ(slot_ptr(0U) + DATA_OFFSET, in, 3U);
    for (i = DATA_OFFSET + 3U; i < CRC_OFFSET; i++)
    {
        CHECK_EQ_UINT(slot_ptr(0U)[i], 0U);
    }
    CHECK_EQ_UINT(slot_u32(0U, CRC_OFFSET), test_crc32(slot_ptr(0U), CRC_OFFSET));
}

BMS_TEST(stor_010, "T-APP-STOR-010",
         "Okuma uzunluğu kayıttakinden bir eksik ya da bir fazlaysa BMS_ERR_PARAM döner, tampon değişmez",
         "K-29, REQ-SW-025")
{
    const uint8_t in[10] = { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U };
    uint8_t out[11];
    uint8_t untouched[11];

    memset(out, 0xA5, sizeof(out));
    memset(untouched, 0xA5, sizeof(untouched));
    boot();
    CHECK_EQ_INT(storage_write(in, 10U), BMS_OK);

    CHECK_EQ_INT(storage_read(out, 9U), BMS_ERR_PARAM);
    CHECK_EQ_INT(storage_read(out, 11U), BMS_ERR_PARAM);
    CHECK_MEM_EQ(out, untouched, sizeof(out));
}

BMS_TEST(stor_011, "T-APP-STOR-011",
         "Yazılan son kayıt yeniden açılışta bulunur",
         "K-29, REQ-COM-005")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    write_byte_record(3U);

    boot();

    CHECK_EQ_UINT(read_byte_record(), 3U);
}

BMS_TEST(stor_012, "T-APP-STOR-012",
         "Ardışık yazımlar sıradaki yuvalara artan sıra numarasıyla gider",
         "K-29")
{
    uint32_t i;

    boot();
    for (i = 0U; i < 6U; i++)
    {
        write_byte_record((uint8_t)i);
    }

    for (i = 0U; i < 6U; i++)
    {
        CHECK_EQ_UINT(slot_u32(i, 0U), i + 1U);
    }
    CHECK_EQ_UINT(fake_flash.erase_count[0], 1U);
    CHECK_EQ_UINT(fake_flash.erase_count[1], 1U);
    CHECK_EQ_UINT(fake_flash.erase_count[2], 0U);
}

BMS_TEST(stor_013, "T-APP-STOR-013",
         "Yeniden açılıştan sonra yazım kaldığı yuvadan ve sıra numarasından sürer",
         "K-29")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);

    boot();
    write_byte_record(3U);

    CHECK_EQ_UINT(slot_u32(2U, 0U), 3U);
    CHECK_EQ_UINT(fake_flash.erase_count[0], 1U);
}

BMS_TEST(stor_014, "T-APP-STOR-014",
         "64 yuva dolunca 65. kayıt ilk yuvaya döner ve yalnız ilk sayfa ikinci kez silinir",
         "K-29")
{
    uint32_t i;

    boot();
    for (i = 0U; i < 65U; i++)
    {
        write_byte_record((uint8_t)i);
    }

    CHECK_EQ_UINT(slot_u32(0U, 0U), 65U);
    CHECK_EQ_UINT(fake_flash.erase_count[0], 2U);
    CHECK_EQ_UINT(fake_flash.erase_count[1], 1U);
    CHECK_EQ_UINT(fake_flash.erase_count[15], 1U);
    CHECK_EQ_UINT(fake_flash.erase_count[16], 0U);
    boot();
    CHECK_EQ_UINT(read_byte_record(), 64U);
}

BMS_TEST(stor_015, "T-APP-STOR-015",
         "Üç tam turda 16 sayfa eşit sayıda silinir, ayrılan alanın dışına yazılmaz",
         "K-29, altyapı")
{
    uint32_t i;

    boot();
    for (i = 0U; i < (3U * SLOT_COUNT); i++)
    {
        write_byte_record((uint8_t)i);
    }

    for (i = 0U; i < 16U; i++)
    {
        CHECK_EQ_UINT(fake_flash.erase_count[i], 3U);
    }
    for (i = SLOT_COUNT * SLOT_SIZE; i < (SLOT_COUNT * SLOT_SIZE) + 4096U; i++)
    {
        CHECK_EQ_UINT(fake_flash.memory[i], 0xFFU);
    }
    CHECK_EQ_UINT(fake_flash.unerased_write_count, 0U);
}

BMS_TEST(stor_016, "T-APP-STOR-016",
         "Her yazımdan sonra yeniden açılsa da iki turdan uzun dizide hep en son kayıt okunur",
         "K-29, REQ-COM-005")
{
    uint32_t i;

    for (i = 0U; i < 140U; i++)
    {
        boot();
        write_byte_record((uint8_t)i);
        boot();
        CHECK_EQ_UINT(read_byte_record(), (uint8_t)i);
    }
}

BMS_TEST(stor_017, "T-APP-STOR-017",
         "Sıra numarası en büyük kayıt yuva konumundan bağımsız seçilir",
         "K-29")
{
    put_record(3U, 200U, 1U, 0xAAU);
    put_record(10U, 100U, 1U, 0xBBU);
    put_record(40U, 150U, 1U, 0xCCU);

    boot();

    CHECK_EQ_UINT(read_byte_record(), 0xAAU);
}

BMS_TEST(stor_018, "T-APP-STOR-018",
         "Uzunluğu 0 olan kayıt CRC'si doğru olsa da kayıt sayılmaz",
         "K-29, REQ-SW-025")
{
    put_record(0U, 9U, 0U, 0x11U);

    boot();

    uint8_t v;
    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_STATE);
}

BMS_TEST(stor_019, "T-APP-STOR-019",
         "Uzunluğu 501 olan kayıt CRC'si doğru olsa da kayıt sayılmaz, 500 olan sayılır",
         "K-29, REQ-SW-025")
{
    uint8_t out[500];

    put_record(0U, 1U, 500U, 0x22U);
    put_record(1U, 2U, 501U, 0x33U);

    boot();

    CHECK_EQ_INT(storage_read(out, 500U), BMS_OK);
    CHECK_EQ_UINT(out[0], 0x22U);
}

BMS_TEST(stor_020, "T-APP-STOR-020",
         "Son kaydın sıra numarasında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[0U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_021, "T-APP-STOR-021",
         "Son kaydın uzunluk alanında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[4U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_022, "T-APP-STOR-022",
         "Son kaydın ayrılmış alanda tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[6U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_023, "T-APP-STOR-023",
         "Son kaydın verinin ilk baytında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[8U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_024, "T-APP-STOR-024",
         "Son kaydın verinin son dolgu baytında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[507U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_025, "T-APP-STOR-025",
         "Son kaydın CRC alanında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    slot_ptr(1U)[508U] ^= 0x01U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_026, "T-APP-STOR-026",
         "Açılıştan sonra son kayıt bozulursa okuma BMS_ERR_CRC döner, tampon değişmez",
         "REQ-SW-025, K-29")
{
    uint8_t v = 0x5AU;

    boot();
    write_byte_record(1U);
    slot_ptr(0U)[DATA_OFFSET] ^= 0x80U;

    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_CRC);
    CHECK_EQ_UINT(v, 0x5AU);
}

BMS_TEST(stor_027, "T-APP-STOR-027",
         "Açılışta son kaydın yuvası ECC hatası verirse bir önceki kayıt seçilir",
         "REQ-SW-025, K-29")
{
    boot();
    write_byte_record(1U);
    write_byte_record(2U);
    fake_flash.read_fail_offset = SLOT_SIZE;
    fake_flash.read_fail_length = 8U;

    boot();

    CHECK_EQ_UINT(read_byte_record(), 1U);
}

BMS_TEST(stor_028, "T-APP-STOR-028",
         "Sıradaki yuva ECC hatalıysa atlanır, kayıt bir sonraki yuvaya yazılır",
         "REQ-SW-025, K-29")
{
    boot();
    write_byte_record(1U);
    fake_flash.read_fail_offset = SLOT_SIZE;
    fake_flash.read_fail_length = 8U;

    write_byte_record(2U);

    CHECK_EQ_UINT(slot_u32(2U, DATA_OFFSET), 2U);
    CHECK_EQ_UINT(read_byte_record(), 2U);
}

BMS_TEST(stor_029, "T-APP-STOR-029",
         "Sıradaki yuva boş değilse atlanır ve üzerine yazılmaz",
         "K-29, REQ-SW-025")
{
    boot();
    write_byte_record(1U);
    slot_ptr(1U)[300] = 0x00U;

    write_byte_record(2U);

    CHECK_EQ_UINT(slot_u32(2U, DATA_OFFSET), 2U);
    CHECK_EQ_UINT(slot_ptr(1U)[300], 0U);
    CHECK_EQ_UINT(fake_flash.unerased_write_count, 0U);
}

BMS_TEST(stor_030, "T-APP-STOR-030",
         "Sayfanın kalan bütün yuvaları doluysa sonraki sayfa silinip ilk yuvasına yazılır, son kaydın sayfası silinmez",
         "K-29")
{
    boot();
    write_byte_record(1U);
    slot_ptr(1U)[0] = 0x00U;
    slot_ptr(2U)[0] = 0x00U;
    slot_ptr(3U)[0] = 0x00U;
    slot_ptr(4U)[0] = 0x00U;

    write_byte_record(2U);

    CHECK_EQ_UINT(slot_u32(4U, DATA_OFFSET), 2U);
    CHECK_EQ_UINT(fake_flash.erase_count[0], 1U);
    CHECK_EQ_UINT(fake_flash.erase_count[1], 1U);
}

BMS_TEST(stor_031, "T-APP-STOR-031",
         "Kayıt yokken ilk sayfada eski çöp varsa sayfa silinip ilk yuvaya yazılır",
         "K-29")
{
    memset(fake_flash.memory, 0x00, SLOT_SIZE * 4U);
    boot();

    write_byte_record(9U);

    CHECK_EQ_UINT(fake_flash.erase_count[0], 1U);
    CHECK_EQ_UINT(slot_u32(0U, DATA_OFFSET), 9U);
}

BMS_TEST(stor_032, "T-APP-STOR-032",
         "Sayfa silme hatasında hata kodu döner, flash'a yazılmaz; hata geçince yazım başarılı olur",
         "REQ-SW-025, K-29")
{
    uint8_t v = 5U;

    boot();
    fake_flash.erase_status = BMS_ERR_TIMEOUT;

    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_flash.write_calls, 0U);
    CHECK_EQ_INT(storage_read(&v, 1U), BMS_ERR_STATE);

    fake_flash.erase_status = BMS_OK;
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_OK);
    CHECK_EQ_UINT(read_byte_record(), 5U);
}

BMS_TEST(stor_033, "T-APP-STOR-033",
         "Sayfa sınırında silme başarısızsa önceki kayıt okunmaya devam eder",
         "REQ-SW-025, K-29")
{
    uint8_t v = 99U;
    uint32_t i;

    boot();
    for (i = 0U; i < 4U; i++)
    {
        write_byte_record((uint8_t)i);
    }
    fake_flash.erase_status = BMS_ERR_COMM;

    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_COMM);
    CHECK_EQ_UINT(read_byte_record(), 3U);
    boot();
    CHECK_EQ_UINT(read_byte_record(), 3U);
}

BMS_TEST(stor_034, "T-APP-STOR-034",
         "Yazma hatasında hata kodu döner ve son kayıt değişmez; sonraki yazım başarılı olur",
         "REQ-SW-025, K-29")
{
    uint8_t v = 2U;

    boot();
    write_byte_record(1U);
    fake_flash.write_status = BMS_ERR_BUSY;

    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_BUSY);
    CHECK_EQ_UINT(read_byte_record(), 1U);

    fake_flash.write_status = BMS_OK;
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_OK);
    CHECK_EQ_UINT(read_byte_record(), 2U);
}

BMS_TEST(stor_035, "T-APP-STOR-035",
         "Yazımdan sonraki geri okuma tutmazsa BMS_ERR_CRC döner ve yazılan yuva son kayıt sayılmaz",
         "REQ-SW-025, K-29")
{
    uint8_t v = 99U;
    uint32_t i;

    boot();
    for (i = 0U; i < 4U; i++)
    {
        write_byte_record((uint8_t)i);
    }
    fake_flash.read_fail_offset = (4U * SLOT_SIZE) + CRC_OFFSET;
    fake_flash.read_fail_length = 4U;

    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_CRC);
    CHECK_EQ_UINT(read_byte_record(), 3U);
}

BMS_TEST(stor_036, "T-APP-STOR-036",
         "Yazımın 8 baytlık her adımında güç kesilirse yeniden açılışta eski kayıt okunur",
         "REQ-SYS-017, REQ-SW-025, K-29")
{
    uint8_t v = 2U;
    uint32_t cut_at;

    for (cut_at = 0U; cut_at < SLOT_SIZE; cut_at += 8U)
    {
        fake_flash_reset();
        boot();
        write_byte_record(1U);

        fake_flash.write_budget_bytes = (int32_t)cut_at;
        CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_COMM);

        fake_flash.write_budget_bytes = -1;
        boot();
        CHECK_EQ_UINT(read_byte_record(), 1U);
    }
}

BMS_TEST(stor_037, "T-APP-STOR-037",
         "Yarım kalmış yuva sonraki açılışta atlanır ve yeni kayıt temiz yuvaya yazılır",
         "REQ-SYS-017, K-29")
{
    uint8_t v = 2U;

    boot();
    write_byte_record(1U);
    fake_flash.write_budget_bytes = 16;
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_COMM);
    fake_flash.write_budget_bytes = -1;

    boot();
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_OK);

    CHECK_EQ_UINT(slot_u32(2U, DATA_OFFSET), 2U);
    CHECK_EQ_UINT(fake_flash.unerased_write_count, 0U);
    boot();
    CHECK_EQ_UINT(read_byte_record(), 2U);
}

BMS_TEST(stor_038, "T-APP-STOR-038",
         "Yeni sayfa silindikten hemen sonra güç kesilirse önceki sayfadaki son kayıt korunur",
         "REQ-SYS-017, K-29")
{
    uint8_t v = 99U;
    uint32_t i;

    boot();
    for (i = 0U; i < 4U; i++)
    {
        write_byte_record((uint8_t)i);
    }
    fake_flash.write_budget_bytes = 8;
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_flash.erase_count[1], 1U);

    fake_flash.write_budget_bytes = -1;
    boot();
    CHECK_EQ_UINT(read_byte_record(), 3U);
    CHECK_EQ_INT(storage_write(&v, 1U), BMS_OK);
    CHECK_EQ_UINT(read_byte_record(), 99U);
}
