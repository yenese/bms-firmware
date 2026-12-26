/** @file test_xfer.c
 *
 * @brief Haberleşme katmanı: direct command, subcommand, subcommand/veri belleği okuma-yazma, CRC-8 çerçevesi,
 * checksum, uzunluk denetimi, parametre ve I2C hata yolları.
 *
 * PC'de sınanamayanlar (docs/KART_TESTLERI.md): 5 (veri belleği yazma sonrası bekleme), 6, 7 (CRC çerçevesinin
 * gerçek çipte doğrulanması), 54 (I2C hızı ve kararlılığı).
 */

#include <string.h>

#include "bms_test.h"
#include "bq_spy.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"

static bq76952_dev_t dev;
static uint8_t patch_value;
static uint32_t flip_index;
static uint32_t flip_bit;
static uint32_t fail_index;
static bms_status_t fail_code;
static uint32_t echo_reads;

BMS_TEST_SETUP()
{
    memset(&dev, 0, sizeof(dev));
    spy_install();
}

static void patch_xfer_len(uint8_t reg, uint8_t *rx, uint16_t len)
{
    (void)len;
    if (reg == 0x61U)
    {
        rx[0] = patch_value;
    }
}

static void flip_rx(uint8_t reg, uint8_t *rx, uint16_t len)
{
    (void)reg;
    if (flip_index < len)
    {
        rx[flip_index] ^= (uint8_t)(1U << flip_bit);
    }
}

static void high_echo_wrong_once(uint8_t reg, uint8_t *rx, uint16_t len)
{
    if ((reg == 0x3EU) && (len == 2U))
    {
        echo_reads++;
        if (echo_reads == 1U)
        {
            rx[1] ^= 0x01U;
        }
    }
}

static void low_echo_wrong_once(uint8_t reg, uint8_t *rx, uint16_t len)
{
    if ((reg == 0x3EU) && (len == 2U))
    {
        echo_reads++;
        if (echo_reads == 1U)
        {
            rx[0] ^= 0x01U;
        }
    }
}

static bms_status_t fail_nth(const spy_event_t *event)
{
    (void)event;
    return ((spy.count - 1U) == fail_index) ? fail_code : BMS_OK;
}

static void preset_dm32(uint16_t address)
{
    uint8_t data[32];
    uint32_t i;

    for (i = 0U; i < sizeof(data); i++)
    {
        data[i] = (uint8_t)(0xA0U + i);
    }
    fake_bq_dm_set(address, data, sizeof(data));
}

BMS_TEST(bq_056, "T-DRV-BQ-056", "Test CRC-8'i (poli 0x07, başlangıç 0) standart denetim dizisinde 0xF4 verir", "K-10")
{
    CHECK_EQ_UINT(ref_crc8((const uint8_t *)"123456789", 9U), 0xF4U);
}

BMS_TEST(bq_057, "T-DRV-BQ-057", "CRC kapalıyken direct command okuması istenen uzunlukta ham bayt okur", "K-10")
{
    uint8_t buf[2] = { 0U, 0U };

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 2U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].len, 2U);
    CHECK_EQ_UINT(buf[0] | (buf[1] << 8), 3300U);
}

BMS_TEST(bq_058, "T-DRV-BQ-058", "CRC açıkken okuma hattan iki kat bayt alır ve yalnız veri baytlarını döndürür", "REQ-SW-017, K-10")
{
    uint8_t buf[2] = { 0U, 0U };

    dev_ready(&dev);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 2U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].len, 4U);
    CHECK_EQ_UINT(buf[0] | (buf[1] << 8), 3300U);
}

BMS_TEST(bq_059, "T-DRV-BQ-059", "CRC'li okumada herhangi bir veri ya da CRC baytının herhangi bir biti bozulursa BMS_ERR_CRC döner ve tampon değişmez", "REQ-SW-017, REQ-SW-025")
{
    dev_ready(&dev);
    spy.after_read = flip_rx;
    for (flip_index = 0U; flip_index < 8U; flip_index++)
    {
        for (flip_bit = 0U; flip_bit < 8U; flip_bit++)
        {
            uint8_t buf[4] = { 0x5AU, 0x5AU, 0x5AU, 0x5AU };

            spy_clear();
            CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 4U), BMS_ERR_CRC);
            CHECK_EQ_UINT(buf[0], 0x5AU);
            CHECK_EQ_UINT(buf[3], 0x5AU);
        }
    }
}

BMS_TEST(bq_060, "T-DRV-BQ-060", "CRC'li yazmada ilk CRC adres+register+veri, sonrakiler yalnız veri baytı üzerinden hesaplanır", "REQ-SW-017, K-10")
{
    static const uint8_t first[] = { 0x10U, 0x62U, 0x34U };
    static const uint8_t second[] = { 0x12U };
    static const uint8_t data[] = { 0x34U, 0x12U };

    dev_ready(&dev);
    CHECK_EQ_INT(bq76952_cmd_write(&dev, 0x62U, data, 2U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].len, 4U);
    CHECK_EQ_UINT(spy.log[0].data[0], 0x34U);
    CHECK_EQ_UINT(spy.log[0].data[1], ref_crc8(first, 3U));
    CHECK_EQ_UINT(spy.log[0].data[2], 0x12U);
    CHECK_EQ_UINT(spy.log[0].data[3], ref_crc8(second, 1U));
}

BMS_TEST(bq_061, "T-DRV-BQ-061", "32 baytlık CRC'li okuma 64 bayt aktarır ve veriyi sırasıyla döndürür", "REQ-SW-017, K-10")
{
    uint8_t buf[32];
    uint32_t i;

    dev_ready(&dev);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 32U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].len, 64U);
    for (i = 0U; i < 7U; i++)
    {
        CHECK_EQ_UINT(buf[2U * i] | (buf[(2U * i) + 1U] << 8), 3300U);
    }
    CHECK_EQ_UINT(buf[14] | (buf[15] << 8), 0U);
    CHECK_EQ_UINT(buf[30] | (buf[31] << 8), 3300U);
}

BMS_TEST(bq_062, "T-DRV-BQ-062", "cmd_read: NULL nesne/tampon, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve hatta aktarım olmaz", "REQ-SW-010")
{
    uint8_t buf[40];

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_cmd_read(NULL, 0x14U, buf, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, NULL, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_read(&dev, 0x14U, buf, 33U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_063, "T-DRV-BQ-063", "cmd_write: NULL nesne/veri, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve hatta aktarım olmaz", "REQ-SW-010")
{
    uint8_t data[40] = { 0U };

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_cmd_write(NULL, 0x40U, data, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_write(&dev, 0x40U, NULL, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_write(&dev, 0x40U, data, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_cmd_write(&dev, 0x40U, data, 33U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_064, "T-DRV-BQ-064", "cmd_write 32 baytı (CRC açıkken 64 bayt) tek aktarımda yazar", "K-10")
{
    uint8_t data[32];
    uint32_t i;

    dev_ready(&dev);
    for (i = 0U; i < sizeof(data); i++)
    {
        data[i] = (uint8_t)i;
    }
    CHECK_EQ_INT(bq76952_cmd_write(&dev, 0x40U, data, 32U), BMS_OK);
    CHECK_EQ_UINT(spy.count, 1U);
    CHECK_EQ_UINT(spy.log[0].len, 64U);
    for (i = 0U; i < sizeof(data); i++)
    {
        CHECK_EQ_UINT(spy.log[0].data[2U * i], data[i]);
    }
}

BMS_TEST(bq_065, "T-DRV-BQ-065", "subcmd komutu 0x3E'ye küçük uçtan (düşük bayt önce) 2 bayt yazar", "K-10")
{
    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_subcmd(&dev, 0x1234U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].reg, 0x3EU);
    CHECK_EQ_UINT(spy.log[0].len, 2U);
    CHECK_EQ_UINT(spy.log[0].data[0], 0x34U);
    CHECK_EQ_UINT(spy.log[0].data[1], 0x12U);
}

BMS_TEST(bq_066, "T-DRV-BQ-066", "subcmd(NULL) BMS_ERR_PARAM verir", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_subcmd(NULL, 0x0001U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_067, "T-DRV-BQ-067", "subcmd_read sırası: komut yaz, yankı oku, uzunluk, tampon, checksum", "K-10")
{
    static const uint8_t regs[] = { 0x3EU, 0x3EU, 0x61U, 0x40U, 0x60U };
    uint8_t buf[32];
    uint32_t i;

    preset_dm32(0x9200U);
    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x9200U, buf, 32U), BMS_OK);
    CHECK_EQ_UINT(spy.count, 5U);
    for (i = 0U; i < 5U; i++)
    {
        CHECK_EQ_UINT(spy.log[i].reg, regs[i]);
        CHECK_EQ_INT(spy.log[i].op, (i == 0U) ? 'W' : 'R');
    }
    CHECK_EQ_UINT(buf[0], 0xA0U);
    CHECK_EQ_UINT(buf[31], 0xBFU);
}

BMS_TEST(bq_068, "T-DRV-BQ-068", "Veri belleğinden 1 bayt istendiğinde checksum 32 baytlık bloğun tamamı üzerinden doğrulanır", "REQ-SW-017, K-10")
{
    uint8_t buf[2] = { 0U, 0x77U };

    preset_dm32(0x9200U);
    dev_ready(&dev);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x9200U, buf, 1U), BMS_OK);
    CHECK_EQ_UINT(buf[0], 0xA0U);
    CHECK_EQ_UINT(buf[1], 0x77U);
}

BMS_TEST(bq_069, "T-DRV-BQ-069", "subcmd_read: NULL nesne/tampon, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve komut yazılmaz", "REQ-SW-010")
{
    uint8_t buf[40];

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_subcmd_read(NULL, 0x0001U, buf, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, NULL, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 33U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_070, "T-DRV-BQ-070", "Uzunluk kaydı 36'yı aşarsa (37) BMS_ERR_COMM döner ve tampon okunmaz", "REQ-SW-025, K-10")
{
    uint8_t buf[2] = { 0x5AU, 0x5AU };

    dev_plain(&dev);
    patch_value = 37U;
    spy.after_read = patch_xfer_len;
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 2U), BMS_ERR_COMM);
    CHECK_EQ_UINT(spy_count_reads(0x40U, 0U), 0U);
    CHECK_EQ_UINT(buf[0], 0x5AU);
}

BMS_TEST(bq_071, "T-DRV-BQ-071", "Uzunluk kaydı 36 (en büyük blok) kabul edilir", "K-10")
{
    uint8_t buf[2];

    preset_dm32(0x9200U);
    dev_plain(&dev);
    patch_value = 36U;
    spy.after_read = patch_xfer_len;
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x9200U, buf, 2U), BMS_OK);
}

BMS_TEST(bq_072, "T-DRV-BQ-072", "Yanıt istenenden bir bayt kısa ise BMS_ERR_PARAM döner ve tampon değişmez", "REQ-SW-025, K-10")
{
    uint8_t buf[3] = { 0x5AU, 0x5AU, 0x5AU };

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 3U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(buf[0], 0x5AU);
}

BMS_TEST(bq_073, "T-DRV-BQ-073", "Uzunluk kaydı 0 gelirse hata döner (taşma ya da boş veri kabulü yok)", "REQ-SW-025")
{
    uint8_t buf[2] = { 0x5AU, 0x5AU };

    dev_plain(&dev);
    patch_value = 0U;
    spy.after_read = patch_xfer_len;
    CHECK(bq76952_subcmd_read(&dev, 0x0001U, buf, 2U) != BMS_OK);
    CHECK_EQ_UINT(buf[0], 0x5AU);
}

BMS_TEST(bq_074, "T-DRV-BQ-074", "Checksum uyuşmazsa BMS_ERR_CRC döner ve tampon değişmez", "REQ-SW-017, K-10")
{
    uint8_t buf[2] = { 0x5AU, 0x5AU };

    dev_ready(&dev);
    fake_bq.corrupt_checksum_count = 1U;
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 2U), BMS_ERR_CRC);
    CHECK_EQ_UINT(buf[0], 0x5AU);
    CHECK_EQ_UINT(buf[1], 0x5AU);
}

BMS_TEST(bq_075, "T-DRV-BQ-075", "Yankının yalnız yüksek baytı tutmazsa yanıt beklenmeye devam edilir", "REQ-SW-025, K-10")
{
    uint16_t id = 0U;

    dev_plain(&dev);
    spy.after_read = high_echo_wrong_once;
    CHECK_EQ_INT(bq76952_read_device_number(&dev, &id), BMS_OK);
    CHECK_EQ_UINT(echo_reads, 2U);
    CHECK_EQ_UINT(id, 0x7695U);
}

BMS_TEST(bq_076, "T-DRV-BQ-076", "Yankının yalnız düşük baytı tutmazsa yanıt beklenmeye devam edilir", "REQ-SW-025, K-10")
{
    uint16_t id = 0U;

    dev_plain(&dev);
    spy.after_read = low_echo_wrong_once;
    CHECK_EQ_INT(bq76952_read_device_number(&dev, &id), BMS_OK);
    CHECK_EQ_UINT(echo_reads, 2U);
}

BMS_TEST(bq_077, "T-DRV-BQ-077", "Yankı hiç gelmezse 50 okumadan sonra BMS_ERR_TIMEOUT döner (sonsuz döngü yok)", "REQ-SW-003, K-10")
{
    uint8_t buf[2];

    dev_plain(&dev);
    fake_bq.no_subcmd_echo = true;
    CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 2U), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(spy_count_reads(0x3EU, 0U), 50U);
}

BMS_TEST(bq_078, "T-DRV-BQ-078", "subcmd_read'in her aktarımındaki I2C hatası aynı kodla geri döner ve tampon değişmez", "REQ-SW-010, K-10")
{
    dev_ready(&dev);
    spy.inject = fail_nth;
    fail_code = BMS_ERR_BUSY;
    for (fail_index = 0U; fail_index < 5U; fail_index++)
    {
        uint8_t buf[2] = { 0x5AU, 0x5AU };

        spy_clear();
        CHECK_EQ_INT(bq76952_subcmd_read(&dev, 0x0001U, buf, 2U), BMS_ERR_BUSY);
        CHECK_EQ_UINT(spy.count, fail_index + 1U);
        CHECK_EQ_UINT(buf[0], 0x5AU);
    }
}

BMS_TEST(bq_079, "T-DRV-BQ-079", "subcmd_write komut+veriyi 0x3E'ye, checksum ve uzunluğu 0x60'a yazar", "K-10")
{
    static const uint8_t data[] = { 0x7FU, 0x80U };

    dev_plain(&dev);
    fake_bq.cfgupdate = true;
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9304U, data, 2U), BMS_OK);
    CHECK_EQ_UINT(spy.count, 2U);
    CHECK_EQ_UINT(spy.log[0].reg, 0x3EU);
    CHECK_EQ_UINT(spy.log[0].len, 4U);
    CHECK_EQ_UINT(spy.log[0].data[0], 0x04U);
    CHECK_EQ_UINT(spy.log[0].data[1], 0x93U);
    CHECK_EQ_UINT(spy.log[0].data[2], 0x7FU);
    CHECK_EQ_UINT(spy.log[0].data[3], 0x80U);
    CHECK_EQ_UINT(spy.log[1].reg, 0x60U);
    CHECK_EQ_UINT(spy.log[1].len, 2U);
    CHECK_EQ_UINT(spy.log[1].data[0], 0x69U);
    CHECK_EQ_UINT(spy.log[1].data[1], 6U);
    CHECK_EQ_UINT(fake_bq_dm_u16(0x9304U), 0x807FU);
}

BMS_TEST(bq_080, "T-DRV-BQ-080", "32 baytlık veri belleği yazması CRC açıkken eksiksiz kabul edilir", "REQ-SW-017, K-10")
{
    uint8_t data[32];
    uint32_t i;

    dev_ready(&dev);
    for (i = 0U; i < sizeof(data); i++)
    {
        data[i] = (uint8_t)(0xC0U + i);
    }
    fake_bq.cfgupdate = true;
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, data, 32U), BMS_OK);
    CHECK_EQ_UINT(spy.log[0].len, 68U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9200U), 0xC0U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x921FU), 0xDFU);
    CHECK_EQ_UINT(fake_bq.bad_checksum_count, 0U);
}

BMS_TEST(bq_081, "T-DRV-BQ-081", "subcmd_write: NULL nesne/veri, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve aktarım olmaz", "REQ-SW-010")
{
    uint8_t data[40] = { 0U };

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_subcmd_write(NULL, 0x9200U, data, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, data, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, data, 33U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_082, "T-DRV-BQ-082", "subcmd_write'ta veri yazımı hata verirse checksum hiç gönderilmez", "REQ-SW-010, K-10")
{
    uint8_t data = 0x55U;

    dev_plain(&dev);
    spy.inject = fail_nth;
    fail_index = 0U;
    fail_code = BMS_ERR_COMM;
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, &data, 1U), BMS_ERR_COMM);
    CHECK_EQ_UINT(spy.count, 1U);
}

BMS_TEST(bq_083, "T-DRV-BQ-083", "subcmd_write'ta checksum yazımının hatası çağırana döner", "REQ-SW-010, K-10")
{
    uint8_t data = 0x55U;

    dev_plain(&dev);
    spy.inject = fail_nth;
    fail_index = 1U;
    fail_code = BMS_ERR_TIMEOUT;
    CHECK_EQ_INT(bq76952_subcmd_write(&dev, 0x9200U, &data, 1U), BMS_ERR_TIMEOUT);
}

BMS_TEST(bq_084, "T-DRV-BQ-084", "read_device_number baytları küçük uçtan birleştirir (0x7695)", "K-10, KART_TESTLERI 3")
{
    uint16_t id = 0U;

    dev_ready(&dev);
    fake_bq.device_number = 0x1234U;
    CHECK_EQ_INT(bq76952_read_device_number(&dev, &id), BMS_OK);
    CHECK_EQ_UINT(id, 0x1234U);
}

BMS_TEST(bq_085, "T-DRV-BQ-085", "read_device_number: NULL hedef BMS_ERR_PARAM, hatada hedef değişmez", "REQ-SW-010")
{
    uint16_t id = 0xBEEFU;

    dev_plain(&dev);
    CHECK_EQ_INT(bq76952_read_device_number(&dev, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
    fake_bq.stuck = true;
    CHECK_EQ_INT(bq76952_read_device_number(&dev, &id), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(id, 0xBEEFU);
}
