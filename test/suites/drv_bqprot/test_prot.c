/** @file test_prot.c
 *
 * @brief bq76952_prot_write: yedek koruma eşiklerinin adresi, kodu ve fiziksel karşılığı, MCU eşiklerine göre sıra,
 * etkin koruma maskeleri, geri okuma doğrulaması ve hata yolları.
 *
 * PC'de sınanamayanlar (docs/KART_TESTLERI.md): 5 (veri belleği yazma sonrası bekleme), 19 (ALERT), 20 (ayarların
 * çipte yerinde olması), 40, 41 (eşiklerin gerçek tetiklenmesi). BQ'nun koruma algoritmaları emülatörde yoktur.
 */

#include <string.h>

#include "bms_test.h"
#include "bms_limits.h"
#include "../drv_bq/bq_spy.h"
#include "bq76952_prot.h"
#include "fake_bq76952.h"

#define ENTRY_COUNT 17U

typedef struct
{
    uint16_t address;
    uint8_t  length;
    uint16_t value;
} expected_t;

static const expected_t expected[ENTRY_COUNT] =
{
    { 0x9275U, 1U, 47U }, { 0x9276U, 2U, 605U }, { 0x927BU, 1U, 2U },
    { 0x9278U, 1U, 74U }, { 0x9279U, 2U, 605U }, { 0x927CU, 1U, 2U },
    { 0x9280U, 1U, 4U },  { 0x9281U, 1U, 127U },
    { 0x929AU, 1U, 50U }, { 0x929BU, 1U, 3U },   { 0x929CU, 1U, 40U },
    { 0x929DU, 1U, 58U }, { 0x929EU, 1U, 3U },   { 0x929FU, 1U, 50U },
    { 0x9261U, 1U, 0x1CU }, { 0x9262U, 1U, 0x30U }, { 0x9263U, 1U, 0x00U }
};

static bq76952_dev_t dev;
static uint16_t target_address;
static uint32_t fail_index;
static bms_status_t fail_code;

BMS_TEST_SETUP()
{
    memset(&dev, 0, sizeof(dev));
    dev_plain(&dev);
    fake_bq.cfgupdate = true;
}

static void write_ok(void)
{
    CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_OK);
}

static float volt_mv(uint16_t address)
{
    return (float)fake_bq_dm_u8(address) * 50.6f;
}

static float volt_delay_ms(uint16_t code)
{
    return ((float)code + 2.0f) * 3.3f;
}

static bms_status_t fail_nth(const spy_event_t *event)
{
    (void)event;
    return ((spy.count - 1U) == fail_index) ? fail_code : BMS_OK;
}

static void corrupt_high_byte(uint8_t reg, uint8_t *rx, uint16_t len)
{
    (void)len;
    if (fake_bq.subcmd == target_address)
    {
        if (reg == 0x40U)
        {
            rx[1] ^= 0x01U;
        }
        if (reg == 0x60U)
        {
            rx[0] = (uint8_t)(rx[0] + ((fake_bq.buffer[1] & 0x01U) != 0U ? 1U : 0xFFU));
        }
    }
}

static void reject_write(uint8_t reg, uint8_t *tx, uint16_t len)
{
    (void)len;
    if ((reg == 0x60U) && (fake_bq.subcmd == target_address))
    {
        tx[0] ^= 0xFFU;
    }
}

static uint32_t index_of_write(uint16_t address)
{
    uint32_t i;

    for (i = 0U; i < fake_bq.dm_write_count; i++)
    {
        if (fake_bq.dm_log[i].address == address)
        {
            return i;
        }
    }
    bms_test_fail(__FILE__, __LINE__, "0x%04X yazılmadı", address);
}

static void check_entry(uint16_t address)
{
    uint32_t i;

    write_ok();
    for (i = 0U; i < ENTRY_COUNT; i++)
    {
        if (expected[i].address == address)
        {
            const fake_bq_dm_write_t *entry = &fake_bq.dm_log[index_of_write(address)];
            uint16_t value = entry->data[0];

            CHECK_EQ_UINT(entry->length, expected[i].length);
            if (entry->length == 2U)
            {
                value |= (uint16_t)(entry->data[1] << 8);
            }
            CHECK_EQ_UINT(value, expected[i].value);
            return;
        }
    }
    bms_test_fail(__FILE__, __LINE__, "beklenen listede yok: 0x%04X", address);
}

BMS_TEST(bqp_001, "T-DRV-BQPROT-001", "prot_write(NULL) BMS_ERR_PARAM verir ve hatta aktarım olmaz", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_prot_write(NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bqp_002, "T-DRV-BQPROT-002", "Tam olarak 17 koruma kaydı yazılır, başka adres yazılmaz (OCD/SCD eşiği yok)", "K-11, K-28")
{
    uint32_t i;

    write_ok();
    CHECK_EQ_UINT(fake_bq.dm_write_count, ENTRY_COUNT);
    for (i = 0U; i < ENTRY_COUNT; i++)
    {
        (void)index_of_write(expected[i].address);
    }
}

BMS_TEST(bqp_003, "T-DRV-BQPROT-003", "CUV eşiği kodu 47 (0x9275, 1 bayt)", "REQ-PRT-004, K-28")
{
    check_entry(0x9275U);
}

BMS_TEST(bqp_004, "T-DRV-BQPROT-004", "CUV gecikmesi kodu 605 (0x9276, 2 bayt, küçük uç)", "REQ-PRT-004, K-28")
{
    check_entry(0x9276U);
}

BMS_TEST(bqp_005, "T-DRV-BQPROT-005", "CUV toparlanma histerezisi 2 adım (0x927B)", "K-28")
{
    check_entry(0x927BU);
}

BMS_TEST(bqp_006, "T-DRV-BQPROT-006", "COV eşiği kodu 74 (0x9278, 1 bayt)", "REQ-PRT-003, K-28")
{
    check_entry(0x9278U);
}

BMS_TEST(bqp_007, "T-DRV-BQPROT-007", "COV gecikmesi kodu 605 (0x9279, 2 bayt, küçük uç)", "REQ-PRT-003, K-28")
{
    check_entry(0x9279U);
}

BMS_TEST(bqp_008, "T-DRV-BQPROT-008", "COV toparlanma histerezisi 2 adım (0x927C)", "K-28")
{
    check_entry(0x927CU);
}

BMS_TEST(bqp_009, "T-DRV-BQPROT-009", "OCC eşiği kodu 4 = 8 mV = 16 A (0x9280)", "REQ-PRT-011, K-28")
{
    check_entry(0x9280U);
}

BMS_TEST(bqp_010, "T-DRV-BQPROT-010", "OCC gecikmesi en uzun kod 127 (0x9281)", "REQ-PRT-011, K-28")
{
    check_entry(0x9281U);
}

BMS_TEST(bqp_011, "T-DRV-BQPROT-011", "OTC eşiği 50 °C (0x929A)", "REQ-PRT-009, K-28")
{
    check_entry(0x929AU);
}

BMS_TEST(bqp_012, "T-DRV-BQPROT-012", "OTC gecikmesi 3 s (0x929B)", "REQ-PRT-009, K-28")
{
    check_entry(0x929BU);
}

BMS_TEST(bqp_013, "T-DRV-BQPROT-013", "OTC toparlanma 40 °C (0x929C)", "REQ-PRT-009, K-28")
{
    check_entry(0x929CU);
}

BMS_TEST(bqp_014, "T-DRV-BQPROT-014", "OTD eşiği 58 °C (0x929D)", "REQ-PRT-007, K-28")
{
    check_entry(0x929DU);
}

BMS_TEST(bqp_015, "T-DRV-BQPROT-015", "OTD gecikmesi 3 s (0x929E)", "REQ-PRT-007, K-28")
{
    check_entry(0x929EU);
}

BMS_TEST(bqp_016, "T-DRV-BQPROT-016", "OTD toparlanma 50 °C (0x929F)", "REQ-PRT-007, K-28")
{
    check_entry(0x929FU);
}

BMS_TEST(bqp_017, "T-DRV-BQPROT-017", "Protections A yalnız OCC, COV, CUV etkin (0x1C); SCD ve OCD kapalı", "K-28")
{
    check_entry(0x9261U);
}

BMS_TEST(bqp_018, "T-DRV-BQPROT-018", "Protections B yalnız OTD ve OTC etkin (0x30)", "REQ-PRT-007, K-28")
{
    check_entry(0x9262U);
}

BMS_TEST(bqp_019, "T-DRV-BQPROT-019", "Protections C tümü kapalı (0x00)", "K-28")
{
    check_entry(0x9263U);
}

BMS_TEST(bqp_020, "T-DRV-BQPROT-020", "Çipte hazır gelen koruma maskeleri (A=0x88, B=0xFF, C=0xF4) üzerine yazılır", "K-28")
{
    static const uint8_t a = 0x88U;
    static const uint8_t b = 0xFFU;
    static const uint8_t c = 0xF4U;

    fake_bq_dm_set(0x9261U, &a, 1U);
    fake_bq_dm_set(0x9262U, &b, 1U);
    fake_bq_dm_set(0x9263U, &c, 1U);
    write_ok();
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9261U), 0x1CU);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9262U), 0x30U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9263U), 0x00U);
}

BMS_TEST(bqp_021, "T-DRV-BQPROT-021", "BQ COV gerilimi MCU'nun 3650 mV eşiğinin üstünde: en az 3740 mV'a yukarı yuvarlanır, bir adımdan fazla aşmaz", "REQ-PRT-003, K-11, K-28")
{
    CHECK_EQ_INT(LIM_CELL_OV_TRIP_MV, 3650);
    write_ok();
    CHECK(volt_mv(0x9278U) >= 3740.0f);
    CHECK(volt_mv(0x9278U) < (3740.0f + 50.6f));
}

BMS_TEST(bqp_022, "T-DRV-BQPROT-022", "BQ CUV gerilimi MCU'nun 2500 mV eşiğinin altında: en çok 2410 mV'a aşağı yuvarlanır, bir adımdan fazla inmez", "REQ-PRT-004, K-11, K-28")
{
    CHECK_EQ_INT(LIM_CELL_UV_TRIP_MV, 2500);
    write_ok();
    CHECK(volt_mv(0x9275U) <= 2410.0f);
    CHECK(volt_mv(0x9275U) > (2410.0f - 50.6f));
}

BMS_TEST(bqp_023, "T-DRV-BQPROT-023", "BQ gerilim gecikmeleri MCU'nun 1 s'sine en az 1 s ekler (>= 2000 ms), bir adımdan fazla uzatmaz", "REQ-PRT-014, K-28")
{
    CHECK_EQ_UINT(LIM_VOLT_TEMP_TRIP_DELAY_MS, 1000U);
    write_ok();
    CHECK(volt_delay_ms(fake_bq_dm_u16(0x9276U)) >= 2000.0f);
    CHECK(volt_delay_ms(fake_bq_dm_u16(0x9276U)) < 2003.4f);
    CHECK(volt_delay_ms(fake_bq_dm_u16(0x9279U)) >= 2000.0f);
    CHECK(volt_delay_ms(fake_bq_dm_u16(0x9279U)) < 2003.4f);
}

BMS_TEST(bqp_024, "T-DRV-BQPROT-024", "BQ OCC akımı (0,5 mOhm, 2 mV adım) MCU'nun 10,5 A eşiği + 2 A'i karşılayan ilk adımdır (16 A)", "REQ-PRT-011, K-11, K-28")
{
    uint32_t ma;

    CHECK_EQ_INT(LIM_CHG_OC_TRIP_MA, 10500);
    write_ok();
    ma = (uint32_t)fake_bq_dm_u8(0x9280U) * 4000U;
    CHECK(ma >= 12500U);
    CHECK((ma - 4000U) < 12500U);
}

BMS_TEST(bqp_025, "T-DRV-BQPROT-025", "OCC gecikmesi (kod+2)x3,3 ms = 425,7 ms olup MCU'nun 1 s'sinden kısadır (bilinen sınır)", "K-28")
{
    write_ok();
    CHECK_NEAR(volt_delay_ms(fake_bq_dm_u8(0x9281U)), 425.7, 0.1);
    CHECK(volt_delay_ms(fake_bq_dm_u8(0x9281U)) < 1000.0f);
}

BMS_TEST(bqp_026, "T-DRV-BQPROT-026", "BQ sıcaklık eşikleri MCU eşiklerinin dışındadır (+5 °C şarj, +3 °C deşarj), toparlanma eşiğin altında", "REQ-PRT-009, K-11, K-28")
{
    CHECK_EQ_INT(LIM_CHG_TEMP_HIGH_TRIP_DC, 450);
    CHECK_EQ_INT(LIM_DSG_TEMP_HIGH_TRIP_DC, 550);
    write_ok();
    CHECK_EQ_INT((int8_t)fake_bq_dm_u8(0x929AU) * 10, 450 + 50);
    CHECK_EQ_INT((int8_t)fake_bq_dm_u8(0x929DU) * 10, 550 + 30);
    CHECK((int8_t)fake_bq_dm_u8(0x929CU) < (int8_t)fake_bq_dm_u8(0x929AU));
    CHECK((int8_t)fake_bq_dm_u8(0x929FU) < (int8_t)fake_bq_dm_u8(0x929DU));
}

BMS_TEST(bqp_027, "T-DRV-BQPROT-027", "BQ sıcaklık gecikmeleri MCU'nun 1 s'sinden uzundur", "REQ-PRT-014, K-28")
{
    write_ok();
    CHECK(fake_bq_dm_u8(0x929BU) > 1U);
    CHECK(fake_bq_dm_u8(0x929EU) > 1U);
}

BMS_TEST(bqp_028, "T-DRV-BQPROT-028", "Yazılan her kod TRM'nin izin verdiği aralıktadır", "K-28")
{
    write_ok();
    CHECK((fake_bq_dm_u8(0x9275U) >= 20U) && (fake_bq_dm_u8(0x9275U) <= 80U));
    CHECK((fake_bq_dm_u8(0x9278U) >= 20U) && (fake_bq_dm_u8(0x9278U) <= 110U));
    CHECK((fake_bq_dm_u16(0x9276U) >= 1U) && (fake_bq_dm_u16(0x9276U) <= 2047U));
    CHECK((fake_bq_dm_u16(0x9279U) >= 1U) && (fake_bq_dm_u16(0x9279U) <= 2047U));
    CHECK((fake_bq_dm_u8(0x927BU) >= 2U) && (fake_bq_dm_u8(0x927BU) <= 20U));
    CHECK((fake_bq_dm_u8(0x927CU) >= 2U) && (fake_bq_dm_u8(0x927CU) <= 20U));
    CHECK((fake_bq_dm_u8(0x9280U) >= 2U) && (fake_bq_dm_u8(0x9280U) <= 62U));
    CHECK((fake_bq_dm_u8(0x9281U) >= 1U) && (fake_bq_dm_u8(0x9281U) <= 127U));
}

BMS_TEST(bqp_029, "T-DRV-BQPROT-029", "Her kayıt yazıldıktan sonra aynı adresten geri okunur", "REQ-SW-020, K-28")
{
    uint32_t from = 0U;
    uint32_t i;

    write_ok();
    for (i = 0U; i < ENTRY_COUNT; i++)
    {
        int32_t write_at = spy_find_subcmd(expected[i].address, from);
        int32_t read_at;

        CHECK(write_at >= 0);
        read_at = spy_find_subcmd(expected[i].address, (uint32_t)write_at + 1U);
        CHECK(read_at > (write_at + 1));
        CHECK_EQ_UINT(spy.log[read_at].len, 2U);
        from = (uint32_t)read_at + 1U;
    }
    CHECK_EQ_UINT(spy_count_reads(0x40U, 0U), ENTRY_COUNT);
}

BMS_TEST(bqp_030, "T-DRV-BQPROT-030", "Herhangi bir kayıt geri okumada farklı gelirse BMS_ERR_COMM döner ve sonraki kayıtlar yazılmaz", "REQ-SW-020, REQ-SW-025, K-28")
{
    uint32_t i;

    for (i = 0U; i < ENTRY_COUNT; i++)
    {
        fake_bq_reset();
        spy_install();
        spy_clear();
        fake_bq.cfgupdate = true;
        fake_bq.corrupt_dm_address = expected[i].address;
        CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_ERR_COMM);
        CHECK_EQ_UINT(fake_bq.dm_write_count, i + 1U);
    }
}

BMS_TEST(bqp_031, "T-DRV-BQPROT-031", "2 baytlık gecikme kaydının yalnız yüksek baytı farklı okunursa da BMS_ERR_COMM döner", "REQ-SW-020, K-28")
{
    target_address = 0x9276U;
    spy.after_read = corrupt_high_byte;
    CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 2U);
}

BMS_TEST(bqp_032, "T-DRV-BQPROT-032", "Çip yazmayı reddederse (checksum tutmaz) geri okuma bunu yakalar", "REQ-SW-020, K-28")
{
    target_address = 0x9278U;
    spy.mutate_write = reject_write;
    CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_bq.bad_checksum_count, 1U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9278U), 0U);
}

BMS_TEST(bqp_033, "T-DRV-BQPROT-033", "Geri okumada checksum bozuksa BMS_ERR_CRC döner", "REQ-SW-017, K-28")
{
    fake_bq.corrupt_checksum_count = 1U;
    CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_ERR_CRC);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 1U);
}

BMS_TEST(bqp_034, "T-DRV-BQPROT-034", "Herhangi bir I2C aktarımı hata verirse prot_write aynı hata koduyla durur", "REQ-SW-010, REQ-SW-017")
{
    uint32_t total;

    write_ok();
    total = spy.count;
    spy.inject = fail_nth;
    fail_code = BMS_ERR_BUSY;
    for (fail_index = 0U; fail_index < total; fail_index++)
    {
        spy_clear();
        CHECK_EQ_INT(bq76952_prot_write(&dev), BMS_ERR_BUSY);
        CHECK_EQ_UINT(spy.count, fail_index + 1U);
    }
}

BMS_TEST(bqp_035, "T-DRV-BQPROT-035", "Başarısız yazımdan sonra hat düzelince yeniden çağrı bütün kayıtları doğru yazar", "REQ-SW-025")
{
    fake_bq.fail_after = 20;
    CHECK(bq76952_prot_write(&dev) != BMS_OK);
    fake_bq.fail_after = -1;
    write_ok();
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9261U), 0x1CU);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9278U), 74U);
}

BMS_TEST(bqp_036, "T-DRV-BQPROT-036", "prot_write yalnız veri belleği subcommand'ı gönderir (CONFIG_UPDATE, FET ya da mandal komutu yok)", "REQ-SYS-003, K-28")
{
    uint32_t i;

    write_ok();
    for (i = 0U; i < fake_bq.subcmd_count; i++)
    {
        CHECK((fake_bq.subcmd_log[i] >= 0x9100U) && (fake_bq.subcmd_log[i] <= 0x93FFU));
    }
}

BMS_TEST(bqp_037, "T-DRV-BQPROT-037", "CRC açık hatta da bütün kayıtlar yazılıp doğrulanır", "REQ-SW-017, K-28")
{
    fake_bq.cfgupdate = false;
    dev_ready(&dev);
    CHECK_TRUE(dev.crc_on);
    fake_bq.cfgupdate = true;
    write_ok();
    CHECK_EQ_UINT(fake_bq_dm_u16(0x9279U), 605U);
    CHECK_EQ_UINT(fake_bq.bad_write_crc_count, 0U);
}

BMS_TEST(bqp_038, "T-DRV-BQPROT-038", "init eşikleri CONFIG_UPDATE içinde yazar", "K-10, K-28")
{
    uint32_t i;
    uint32_t j;

    fake_bq.cfgupdate = false;
    dev_ready(&dev);
    for (i = 0U; i < ENTRY_COUNT; i++)
    {
        for (j = 0U; j < fake_bq.dm_write_count; j++)
        {
            if (fake_bq.dm_log[j].address == expected[i].address)
            {
                break;
            }
        }
        CHECK(j < fake_bq.dm_write_count);
        CHECK_TRUE(fake_bq.dm_log[j].in_cfgupdate);
    }
}

BMS_TEST(bqp_039, "T-DRV-BQPROT-039", "init'te eşik doğrulaması tutmazsa init BMS_ERR_COMM döner; çip CONFIG_UPDATE'te kalır, CRC açılmaz", "REQ-SW-020, K-10, K-28")
{
    fake_bq.cfgupdate = false;
    fake_bq.corrupt_dm_address = 0x9278U;
    spy_install();
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_COMM);
    CHECK_TRUE(fake_bq.cfgupdate);
    CHECK_FALSE(dev.crc_on);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(0x0092U), 0U);
}
