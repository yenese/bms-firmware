/** @file test_init.c
 *
 * @brief bq76952_init ve bq76952_recover: haberleşme kipi tespiti, CONFIG_UPDATE sırası, veri belleği ayarları,
 * CRC'ye geçiş, deneme sınırları ve hata yolları.
 *
 * PC'de sınanamayanlar (docs/KART_TESTLERI.md): 1, 2 (CRC'ye geçiş anı ve süresi), 3 (DEVICE_NUMBER), 4 (FULLACCESS),
 * 5 (yazma sonrası bekleme), 6, 7 (CRC çerçevesi), 10, 11 (MCU reset senaryoları), 19, 20 (ALERT ve ayarların yerinde
 * olması), 37 (init süresi), 73 (takılan hattın PC12 ile açılması).
 */

#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "bq_spy.h"
#include "bsp_gpio.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"

#define SUB_DEVICE_NUMBER 0x0001U
#define SUB_SET_CFG       0x0090U
#define SUB_EXIT_CFG      0x0092U
#define SUB_SWAP          0x29BCU

static bq76952_dev_t dev;
static uint32_t late_polls;
static uint32_t polls;
static uint32_t fail_index;
static bms_status_t fail_code;
static char order[16];

BMS_TEST_SETUP()
{
    memset(&dev, 0, sizeof(dev));
    memset(order, 0, sizeof(order));
    late_polls = 0U;
    polls = 0U;
    spy_install();
}

static bms_status_t fail_nth(const spy_event_t *event)
{
    (void)event;
    return ((spy.count - 1U) == fail_index) ? fail_code : BMS_OK;
}

static bool is_status_poll(uint8_t reg, uint16_t len)
{
    return (reg == 0x12U) && ((len == 1U) || (len == 2U));
}

static void enter_late(uint8_t reg, uint8_t *rx, uint16_t len)
{
    if (is_status_poll(reg, len) && (len == 1U) && (fake_bq_subcmd_seen(SUB_SET_CFG) == 1U))
    {
        polls++;
        if (polls == late_polls)
        {
            fake_bq.cfgupdate = true;
            rx[0] |= 0x01U;
        }
    }
}

static void exit_late(uint8_t reg, uint8_t *rx, uint16_t len)
{
    if ((reg == 0x12U) && (len == 1U) && (fake_bq_subcmd_seen(SUB_EXIT_CFG) == 1U))
    {
        polls++;
        if (polls == late_polls)
        {
            fake_bq.cfgupdate = false;
            rx[0] &= (uint8_t)~0x01U;
        }
    }
}

static bms_status_t crc_late(const spy_event_t *event)
{
    if ((event->op == 'R') && (event->reg == 0x12U) && (event->len == 4U) &&
        (fake_bq_subcmd_seen(SUB_EXIT_CFG) == 1U))
    {
        polls++;
        if (polls == late_polls)
        {
            fake_bq.crc_active = true;
        }
    }
    return BMS_OK;
}

static void wrong_id_after_exit(uint8_t reg, uint8_t *rx, uint16_t len)
{
    (void)rx;
    (void)len;
    if ((reg == 0x12U) && (fake_bq_subcmd_seen(SUB_EXIT_CFG) == 1U))
    {
        fake_bq.device_number = 0x1234U;
    }
}

static void bad_checksum_byte_for_da(uint8_t reg, uint8_t *rx, uint16_t len)
{
    (void)len;
    if ((reg == 0x60U) && (fake_bq.subcmd == 0x9303U))
    {
        rx[0] ^= 0x01U;
    }
}

static void note_pulse(void)
{
    strcat(order, "P");
    fake_bq_chip_reset();
}

static void note_i2c_reset(void *context)
{
    (void)context;
    strcat(order, "R");
}

static void check_config_complete(void)
{
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9239U), 0x12U);
    CHECK_EQ_UINT(fake_bq_dm_u16(0x9304U), 0x807FU);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9261U), 0x1CU);
    CHECK_FALSE(fake_bq.cfgupdate);
    CHECK_TRUE(fake_bq.crc_active);
    CHECK_TRUE(dev.crc_on);
}

static void restart_chip(void)
{
    fake_bq_reset();
    spy_install();
    spy_clear();
    memset(&dev, 0, sizeof(dev));
}

BMS_TEST(bq_001, "T-DRV-BQ-001", "init(NULL) çağrılınca BMS_ERR_PARAM döner ve hatta hiçbir aktarım olmaz", "REQ-SW-010")
{
    CHECK_EQ_INT(bq76952_init(NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_002, "T-DRV-BQ-002", "Fabrika durumundaki çipte init başarılı olur: CONFIG_UPDATE kapalı, iki tarafta CRC açık", "REQ-SW-017, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
    CHECK_EQ_UINT(fake_bq.bad_write_crc_count, 0U);
    CHECK_EQ_UINT(fake_bq.bad_checksum_count, 0U);
    CHECK_EQ_UINT(fake_bq.nack_count, 0U);
}

BMS_TEST(bq_003, "T-DRV-BQ-003", "init aygıt nesnesini I2C1, 7 bit adres 0x08 ve 10 ms zaman aşımıyla kurar", "K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_TRUE(dev.i2c.hi2c == BSP_I2C_AFE_HANDLE);
    CHECK_EQ_UINT(dev.i2c.dev_addr_7b, 0x08U);
    CHECK_EQ_UINT(dev.i2c.timeout_ms, 10U);
    CHECK_EQ_UINT(fake_i2c.last_timeout_ms, 10U);
}

BMS_TEST(bq_004, "T-DRV-BQ-004", "İlk aktarım yan etkisiz CRC'li Battery Status okumasıdır; kip belli olmadan yazma yapılmaz", "REQ-SW-017, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_INT(spy.log[0].op, 'R');
    CHECK_EQ_UINT(spy.log[0].reg, 0x12U);
    CHECK_EQ_UINT(spy.log[0].len, 4U);
}

BMS_TEST(bq_005, "T-DRV-BQ-005", "CRC'siz çipte CONFIG_UPDATE bitene kadar bütün yazmalar CRC'sizdir ve belgesiz subcommand çalışmaz", "REQ-SW-017, K-10")
{
    uint32_t i;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    for (i = 0U; i < fake_bq.subcmd_count; i++)
    {
        uint16_t s = fake_bq.subcmd_log[i];

        CHECK(((s >= 0x9100U) && (s <= 0x93FFU)) || (s == SUB_DEVICE_NUMBER) || (s == SUB_SET_CFG) ||
              (s == SUB_EXIT_CFG) || (s == SUB_SWAP));
    }
    CHECK_EQ_UINT(fake_bq.bad_write_crc_count, 0U);
}

BMS_TEST(bq_006, "T-DRV-BQ-006", "MCU resetlenip BQ CRC kipinde kalmışsa init CRC ile devam eder ve başarılı olur", "REQ-SW-017, K-10, KART_TESTLERI 10")
{
    uint32_t i;

    fake_bq.crc_active = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
    for (i = 0U; i < spy.count; i++)
    {
        CHECK_TRUE(spy.log[i].chip_crc);
    }
    CHECK_EQ_UINT(fake_bq.bad_write_crc_count, 0U);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SWAP), 0U);
}

BMS_TEST(bq_007, "T-DRV-BQ-007", "Aynı nesneyle ikinci init de başarılı olur (nesnedeki eski crc_on kullanılmaz)", "K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
}

BMS_TEST(bq_008, "T-DRV-BQ-008", "Çip CONFIG_UPDATE içinde bulunursa önce EXIT_CFGUPDATE, sonra SET_CFGUPDATE gönderilir", "REQ-SW-020, K-10, KART_TESTLERI 11")
{
    int32_t first_exit;
    int32_t first_set;

    fake_bq.cfgupdate = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    first_exit = spy_find_subcmd(SUB_EXIT_CFG, 0U);
    first_set = spy_find_subcmd(SUB_SET_CFG, 0U);
    CHECK(first_exit >= 0);
    CHECK(first_set > first_exit);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_EXIT_CFG), 2U);
    check_config_complete();
}

BMS_TEST(bq_009, "T-DRV-BQ-009", "Takılı CONFIG_UPDATE'ten çıkınca çip CRC'ye geçerse init kipi yeniden tespit edip tamamlar", "REQ-SW-017, K-10, KART_TESTLERI 1")
{
    uint8_t comm = 0x12U;

    fake_bq.cfgupdate = true;
    fake_bq.crc_applies_on_cfg_exit = true;
    fake_bq_dm_set(0x9239U, &comm, 1U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
}

BMS_TEST(bq_010, "T-DRV-BQ-010", "Takılı CONFIG_UPDATE'ten çıkılamazsa BMS_ERR_TIMEOUT döner ve SET_CFGUPDATE gönderilmez", "REQ-SW-003, K-10")
{
    fake_bq.cfgupdate = true;
    fake_bq.ignore_cfg_exit = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SET_CFG), 0U);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 0U);
}

BMS_TEST(bq_011, "T-DRV-BQ-011", "DEVICE_NUMBER 0x7695 değilse BMS_ERR_STATE döner ve çipe hiçbir ayar yazılmaz", "REQ-SW-020, K-10, KART_TESTLERI 3")
{
    fake_bq.device_number = 0x7694U;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SET_CFG), 0U);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 0U);
}

BMS_TEST(bq_012, "T-DRV-BQ-012", "Çip yanıt vermezse (NACK) init BMS_ERR_COMM döner ve tek aktarımdan sonra bırakır", "REQ-SW-017, REQ-SW-003")
{
    fake_bq.stuck = true;
    fake_bq.fail_status = BMS_ERR_COMM;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_COMM);
    CHECK_EQ_UINT(spy.count, 1U);
}

BMS_TEST(bq_013, "T-DRV-BQ-013", "I2C zaman aşımında init BMS_ERR_TIMEOUT döner", "REQ-SW-017")
{
    fake_bq.stuck = true;
    fake_bq.fail_status = BMS_ERR_TIMEOUT;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
}

BMS_TEST(bq_014, "T-DRV-BQ-014", "I2C meşgulse init BMS_ERR_BUSY döner", "REQ-SW-010")
{
    fake_bq.stuck = true;
    fake_bq.fail_status = BMS_ERR_BUSY;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_BUSY);
}

BMS_TEST(bq_015, "T-DRV-BQ-015", "init'in herhangi bir tek aktarımı hata verirse init başarısız olur; yalnız CRC kipi yoklaması yeniden denenir", "REQ-SW-017, REQ-SW-010, K-10")
{
    uint32_t total;
    uint32_t k;
    uint32_t tolerated = 0U;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    total = spy.count;
    for (k = 0U; k < total; k++)
    {
        bms_status_t st;
        spy_event_t event;

        restart_chip();
        spy.inject = fail_nth;
        fail_index = k;
        fail_code = BMS_ERR_TIMEOUT;
        st = bq76952_init(&dev);
        event = spy.log[k];
        if (st == BMS_OK)
        {
            CHECK_EQ_INT(event.op, 'R');
            CHECK_EQ_UINT(event.reg, 0x12U);
            CHECK_EQ_UINT(event.len, 4U);
            CHECK(k > 0U);
            check_config_complete();
            tolerated++;
        }
    }
    CHECK(tolerated > 0U);
    CHECK(tolerated <= 51U);
}

BMS_TEST(bq_016, "T-DRV-BQ-016", "Hat herhangi bir noktadan sonra kalıcı koparsa init hiçbir zaman BMS_OK dönmez", "REQ-SW-017, REQ-SW-025")
{
    uint32_t total;
    uint32_t k;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    total = spy.count;
    for (k = 0U; k < total; k++)
    {
        restart_chip();
        fake_bq.fail_after = (int32_t)k;
        fake_bq.stuck = false;
        CHECK(bq76952_init(&dev) != BMS_OK);
    }
}

BMS_TEST(bq_017, "T-DRV-BQ-017", "Ayar yazılırken hata olursa çip CONFIG_UPDATE'te kalır; sonraki init temizleyip tamamlar", "K-10, KART_TESTLERI 11")
{
    fake_bq.ignore_cfg_exit = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    CHECK_TRUE(fake_bq.cfgupdate);
    fake_bq.ignore_cfg_exit = false;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
}

BMS_TEST(bq_018, "T-DRV-BQ-018", "CONFIG_UPDATE'e girilemezse 50 yoklamadan sonra BMS_ERR_TIMEOUT döner ve veri belleğine yazılmaz", "REQ-SW-003, K-10")
{
    int32_t set;

    fake_bq.ignore_cfg_enter = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    set = spy_find_subcmd(SUB_SET_CFG, 0U);
    CHECK(set >= 0);
    CHECK_EQ_UINT(spy_count_reads(0x12U, (uint32_t)set), 50U);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 0U);
}

BMS_TEST(bq_019, "T-DRV-BQ-019", "CONFIG_UPDATE biti 50. yoklamada gelirse init başarılı olur", "REQ-SW-003, K-10")
{
    fake_bq.ignore_cfg_enter = true;
    late_polls = 50U;
    spy.after_read = enter_late;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
}

BMS_TEST(bq_020, "T-DRV-BQ-020", "CONFIG_UPDATE biti 51. yoklamada gelecek olursa init zaman aşımına düşer", "REQ-SW-003, K-10")
{
    fake_bq.ignore_cfg_enter = true;
    late_polls = 51U;
    spy.after_read = enter_late;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
}

BMS_TEST(bq_021, "T-DRV-BQ-021", "CONFIG_UPDATE'ten çıkış olmazsa BMS_ERR_TIMEOUT döner ve alarm temizlenmez", "REQ-SW-003, K-10")
{
    fake_bq.ignore_cfg_exit = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, 0U);
}

BMS_TEST(bq_022, "T-DRV-BQ-022", "Çıkış biti 50. yoklamada düşerse init başarılı olur", "REQ-SW-003, K-10")
{
    fake_bq.ignore_cfg_exit = true;
    late_polls = 50U;
    spy.after_read = exit_late;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
}

BMS_TEST(bq_023, "T-DRV-BQ-023", "Subcommand yankısı 49 okuma gecikse de init başarılı olur", "REQ-SW-003, K-10")
{
    fake_bq.subcmd_busy_reads = 49U;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
}

BMS_TEST(bq_024, "T-DRV-BQ-024", "Subcommand yankısı 50 okumada gelmezse BMS_ERR_TIMEOUT döner", "REQ-SW-003, K-10")
{
    fake_bq.subcmd_busy_reads = 50U;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(spy_count_reads(0x3EU, 0U), 50U);
}

BMS_TEST(bq_025, "T-DRV-BQ-025", "Çip CRC'ye çıkışta geçmezse 50 CRC yoklamasından sonra bir kez SWAP_COMM_MODE gönderilir", "REQ-SW-017, K-10, KART_TESTLERI 1")
{
    int32_t exit_at;
    int32_t swap_at;
    uint32_t i;
    uint32_t probes = 0U;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SWAP), 1U);
    exit_at = spy_find_subcmd(SUB_EXIT_CFG, 0U);
    swap_at = spy_find_subcmd(SUB_SWAP, 0U);
    CHECK((exit_at >= 0) && (swap_at > exit_at));
    CHECK_FALSE(spy.log[swap_at].chip_crc);
    CHECK_EQ_UINT(spy.log[swap_at].len, 2U);
    for (i = (uint32_t)exit_at; i < (uint32_t)swap_at; i++)
    {
        probes += ((spy.log[i].op == 'R') && (spy.log[i].reg == 0x12U) && (spy.log[i].len == 4U)) ? 1U : 0U;
    }
    CHECK_EQ_UINT(probes, 50U);
    check_config_complete();
}

BMS_TEST(bq_026, "T-DRV-BQ-026", "Çip CRC'ye CONFIG_UPDATE çıkışında geçerse SWAP_COMM_MODE gönderilmez", "REQ-SW-017, K-10, KART_TESTLERI 1")
{
    fake_bq.crc_applies_on_cfg_exit = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SWAP), 0U);
    check_config_complete();
}

BMS_TEST(bq_027, "T-DRV-BQ-027", "CRC 50. yoklamada etkinleşirse SWAP_COMM_MODE gerekmez", "REQ-SW-003, K-10")
{
    late_polls = 50U;
    spy.inject = crc_late;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SWAP), 0U);
}

BMS_TEST(bq_028, "T-DRV-BQ-028", "Çip SWAP sonrası da CRC'ye geçmezse BMS_ERR_COMM döner ve crc_on kapalı kalır", "REQ-SW-017, K-10")
{
    fake_bq.ignore_swap = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_COMM);
    CHECK_FALSE(dev.crc_on);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SWAP), 1U);
}

BMS_TEST(bq_029, "T-DRV-BQ-029", "CRC'ye geçtikten sonraki DEVICE_NUMBER yanlışsa BMS_ERR_COMM döner", "REQ-SW-017, K-10")
{
    spy.after_read = wrong_id_after_exit;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_COMM);
}

BMS_TEST(bq_030, "T-DRV-BQ-030", "DA Configuration okumasında subcommand checksum'ı bozuksa init BMS_ERR_CRC döner", "REQ-SW-017, K-10")
{
    spy.after_read = bad_checksum_byte_for_da;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_CRC);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(0x9304U), 0U);
}

BMS_TEST(bq_031, "T-DRV-BQ-031", "İlk DEVICE_NUMBER checksum'ı bozuksa init BMS_ERR_CRC döner ve ayar yazılmaz", "REQ-SW-017")
{
    fake_bq.corrupt_checksum_count = 1U;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_CRC);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 0U);
}

BMS_TEST(bq_032, "T-DRV-BQ-032", "CRC kipindeki çipte ilk yoklama bir kez bozulursa init başarılı sayılmaz; yeniden denemede tamamlanır", "REQ-SW-017, REQ-SW-025")
{
    fake_bq.crc_active = true;
    fake_bq.corrupt_read_crc_count = 1U;
    CHECK(bq76952_init(&dev) != BMS_OK);
    CHECK_EQ_UINT(fake_bq.dm_write_count, 0U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
}

BMS_TEST(bq_033, "T-DRV-BQ-033", "init'te sıra SET_CFGUPDATE, bütün veri belleği yazmaları, EXIT_CFGUPDATE'tir", "K-10")
{
    int32_t set;
    int32_t ex;
    uint32_t i;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    set = spy_find_subcmd(SUB_SET_CFG, 0U);
    ex = spy_find_subcmd(SUB_EXIT_CFG, 0U);
    CHECK((set >= 0) && (ex > set));
    for (i = 0U; i < spy.count; i++)
    {
        if ((spy.log[i].op == 'W') && (spy.log[i].reg == 0x60U))
        {
            CHECK((i > (uint32_t)set) && (i < (uint32_t)ex));
        }
    }
    CHECK_EQ_UINT(fake_bq.dm_writes_outside_cfgupdate, 0U);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_SET_CFG), 1U);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(SUB_EXIT_CFG), 1U);
}

BMS_TEST(bq_034, "T-DRV-BQ-034", "init yalnız beklenen 31 veri belleği adresini birer kez yazar (OTP, DFETOFF/CFETOFF ayarı yok)", "REQ-SYS-003, REQ-SW-020, K-10, K-28")
{
    static const uint16_t expected[] = {
        0x9239U, 0x9303U, 0x9304U, 0x9308U, 0x9309U, 0x9236U, 0x92FCU, 0x92FDU, 0x92FEU, 0x92FFU, 0x91A8U,
        0x91ACU, 0x926DU, 0x9275U, 0x9276U, 0x927BU, 0x9278U, 0x9279U, 0x927CU, 0x9280U, 0x9281U, 0x929AU,
        0x929BU, 0x929CU, 0x929DU, 0x929EU, 0x929FU, 0x9261U, 0x9262U, 0x9263U };
    uint32_t i;
    uint32_t j;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq.dm_write_count, sizeof(expected) / sizeof(expected[0]));
    for (i = 0U; i < (sizeof(expected) / sizeof(expected[0])); i++)
    {
        uint32_t hits = 0U;

        for (j = 0U; j < fake_bq.dm_write_count; j++)
        {
            hits += (fake_bq.dm_log[j].address == expected[i]) ? 1U : 0U;
        }
        CHECK_EQ_UINT(hits, 1U);
    }
}

BMS_TEST(bq_035, "T-DRV-BQ-035", "Comm Type 0x12 (I2C Fast + CRC) olarak tek bayt yazılır", "REQ-SW-017, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq.dm_log[0].address, 0x9239U);
    CHECK_EQ_UINT(fake_bq.dm_log[0].length, 1U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9239U), 0x12U);
}

BMS_TEST(bq_036, "T-DRV-BQ-036", "DA Configuration varsayılanı 0x05, init sonrası 0x06 olur (akım 10 mA, gerilim 10 mV)", "K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9303U), 0x06U);
}

BMS_TEST(bq_037, "T-DRV-BQ-037", "DA Configuration'ın diğer bitleri (TINT) korunur, yalnız birim bitleri değişir", "K-10")
{
    uint8_t value = 0x1DU;

    fake_bq_dm_set(0x9303U, &value, 1U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9303U), 0x1EU);
}

BMS_TEST(bq_038, "T-DRV-BQ-038", "DA Configuration 0x00 iken init 0x06 yazar (cV biti kurulur)", "K-10")
{
    uint8_t value = 0x00U;

    fake_bq_dm_set(0x9303U, &value, 1U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9303U), 0x06U);
}

BMS_TEST(bq_039, "T-DRV-BQ-039", "Vcell Mode 0x807F yazılır: yalnız VC1-VC7 ve VC16 hücre sayılır", "REQ-PRT-005, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u16(0x9304U), 0x807FU);
}

BMS_TEST(bq_040, "T-DRV-BQ-040", "Vcell Mode bitleri board.h hücre giriş listesiyle aynıdır", "REQ-PRT-005, K-10")
{
    static const uint8_t inputs[] = BOARD_AFE_CELL_INPUTS;
    uint16_t mask = 0U;
    uint32_t i;

    for (i = 0U; i < sizeof(inputs); i++)
    {
        mask |= (uint16_t)(1U << (inputs[i] - 1U));
    }
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u16(0x9304U), mask);
}

BMS_TEST(bq_041, "T-DRV-BQ-041", "FET Options 0 yazılır: BQ FET süremez", "REQ-SYS-003, K-28")
{
    uint8_t preset = 0x0DU;

    fake_bq_dm_set(0x9308U, &preset, 1U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9308U), 0x00U);
}

BMS_TEST(bq_042, "T-DRV-BQ-042", "Charge pump kapatılır (0x9309 = 0)", "REQ-SYS-003, K-28")
{
    uint8_t preset = 0x01U;

    fake_bq_dm_set(0x9309U, &preset, 1U);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9309U), 0x00U);
}

BMS_TEST(bq_043, "T-DRV-BQ-043", "REG12 Config 0 yazılır (REG1/REG2 kapalı)", "K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x9236U), 0x00U);
}

BMS_TEST(bq_044, "T-DRV-BQ-044", "ALERT Pin Config 0x82 yazılır: ALERT işlevi, aktif-low", "K-11, KART_TESTLERI 19")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x92FCU), 0x82U);
}

BMS_TEST(bq_045, "T-DRV-BQ-045", "TS1, TS2 ve TS3 hücre sıcaklığı termistörü (0x07) olarak ayarlanır", "REQ-PRT-007, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x92FDU), 0x07U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x92FEU), 0x07U);
    CHECK_EQ_UINT(fake_bq_dm_u8(0x92FFU), 0x07U);
}

BMS_TEST(bq_046, "T-DRV-BQ-046", "CC Gain 0,5 mOhm şönt için 14,9536 float32 olarak yazılır", "REQ-PRT-006, K-10, KART_TESTLERI 18")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_NEAR(fake_bq_dm_f32(0x91A8U), 14.9536, 0.0001);
}

BMS_TEST(bq_047, "T-DRV-BQ-047", "Capacity Gain = CC Gain x 298261,6178 yazılır", "REQ-PRT-006, K-10")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_NEAR(fake_bq_dm_f32(0x91ACU), 14.9536 * 298261.6178, 2.0);
}

BMS_TEST(bq_048, "T-DRV-BQ-048", "Default Alarm Mask 0xE000 yazılır (SSBC, SSA, PF)", "K-11, K-28")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq_dm_u16(0x926DU), 0xE000U);
}

BMS_TEST(bq_049, "T-DRV-BQ-049", "init sonunda Alarm Status'un bütün bitleri temizlenir", "K-11")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, 1U);
    CHECK_EQ_UINT(fake_bq.last_alarm_clear, 0xFFFFU);
    CHECK_EQ_INT(spy.log[spy.count - 1U].op, 'W');
    CHECK_EQ_UINT(spy.log[spy.count - 1U].reg, 0x62U);
    CHECK_TRUE(spy.log[spy.count - 1U].chip_crc);
}

BMS_TEST(bq_050, "T-DRV-BQ-050", "init FET, mandal veya kapatma subcommand'ı göndermez", "REQ-SYS-003, REQ-SYS-018")
{
    static const uint16_t forbidden[] = { 0x0010U, 0x0012U, 0x0022U, 0x0093U, 0x0094U, 0x0095U, 0x0096U, 0x0097U };
    uint32_t i;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    for (i = 0U; i < (sizeof(forbidden) / sizeof(forbidden[0])); i++)
    {
        CHECK_EQ_UINT(fake_bq_subcmd_seen(forbidden[i]), 0U);
    }
    for (i = 0U; i < (uint32_t)FET_COUNT; i++)
    {
        CHECK_EQ_UINT(fake_gpio.fet_on_count[i], 0U);
        CHECK_EQ_UINT(fake_gpio.fet_off_count[i], 0U);
    }
}

BMS_TEST(bq_051, "T-DRV-BQ-051", "recover(NULL) hiçbir şey yapmaz", "REQ-SW-010")
{
    bq76952_recover(NULL);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 0U);
    CHECK_EQ_UINT(fake_i2c.reset_count, 0U);
}

BMS_TEST(bq_052, "T-DRV-BQ-052", "recover önce PC12 darbesini verir, sonra I2C birimini sıfırlar; hatta aktarım yapmaz", "K-28, K-33, KART_TESTLERI 73")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    spy_clear();
    fake_gpio.bq_reset_hook = note_pulse;
    fake_i2c.bus.reset = note_i2c_reset;
    bq76952_recover(&dev);
    CHECK_STR_EQ(order, "PR");
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 1U);
    CHECK_EQ_UINT(fake_i2c.reset_count, 1U);
    CHECK_EQ_UINT(spy.count, 0U);
}

BMS_TEST(bq_053, "T-DRV-BQ-053", "recover sonrası sıfırlanan çip init ile yeniden tam ayarlanır", "REQ-SW-017, K-28")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    bq76952_recover(&dev);
    CHECK_FALSE(fake_bq.crc_active);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    check_config_complete();
}

BMS_TEST(bq_054, "T-DRV-BQ-054", "Takılan hat (PC12 ile açılan) recover ve init ile geri gelir", "REQ-SW-017, K-28, KART_TESTLERI 73")
{
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    fake_bq.stuck = true;
    CHECK_EQ_INT(bq76952_init(&dev), BMS_ERR_TIMEOUT);
    bq76952_recover(&dev);
    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
}

BMS_TEST(bq_055, "T-DRV-BQ-055", "Çip çalışırken kendiliğinden resetlenirse CRC'li okuma BMS_ERR_CRC verir (bozuk veri kabul edilmez)", "REQ-SW-017, REQ-SW-025")
{
    bms_cell_mv_t mv = 1234U;

    CHECK_EQ_INT(bq76952_init(&dev), BMS_OK);
    fake_bq_chip_reset();
    CHECK_EQ_INT(bq76952_read_cell_mv(&dev, 1U, &mv), BMS_ERR_CRC);
    CHECK_EQ_UINT(mv, 1234U);
}
