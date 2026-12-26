/** @file test_bsp_flash.c
 *
 * @brief bsp_flash: DBANK kontrolü, sayfa silme, double word yazma, okuma, sınır/hizalama, HAL hata dönüşleri
 * ve ECC çift hata NMI'ı (sahte HAL üzerinde; bank 2 alanı 256 KB, sayfa 2 KB).
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 17 (DBANK biti), 21 (yeniden yüklemede bank 2),
 * 22 (yarım yazmada ECC/NMI).
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "bsp_flash.h"
#include "fake_hal.h"

#define AREA      262144UL
#define PAGE      2048UL

static uint32_t nmi_eccr;
static bool nmi_result;

static void raise_ecc_on_read(void)
{
    fake_flash_regs.ECCR = nmi_eccr;
    nmi_result = bsp_flash_nmi();
}

static void init_ok(void)
{
    CHECK_EQ_INT(bsp_flash_init(), BMS_OK);
}

static uint8_t *memory(void)
{
    return fake_hal_flash_memory();
}

static void check_locked_and_untouched(void)
{
    CHECK_EQ_UINT(fake_hal.flash_erase_count, 0U);
    CHECK_EQ_UINT(fake_hal.flash_program_count, 0U);
    CHECK_FALSE(fake_hal.flash_unlocked);
}

BMS_TEST(flash_001, "T-BSP-FLASH-001", "Başlatılmadan silme, yazma ve okuma BMS_ERR_STATE döner", "REQ-SW-010, K-22")
{
    uint8_t data[8] = { 0U };

    CHECK_EQ_INT(bsp_flash_erase(0U), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_flash_write(0U, data, 8U), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_flash_read(0U, data, 8U), BMS_ERR_STATE);
    check_locked_and_untouched();
}

BMS_TEST(flash_002, "T-BSP-FLASH-002", "DBANK biti kapalıysa başlatma ve sonraki işlemler BMS_ERR_STATE döner",
         "K-22, REQ-SW-020, KART_TESTLERI 17")
{
    uint8_t data[8] = { 0U };

    fake_flash_regs.OPTR = 0U;
    CHECK_EQ_INT(bsp_flash_init(), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_flash_erase(0U), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_flash_write(0U, data, 8U), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_flash_read(0U, data, 8U), BMS_ERR_STATE);
    check_locked_and_untouched();
}

BMS_TEST(flash_003, "T-BSP-FLASH-003", "DBANK açıksa başlatma BMS_OK döner, flash'a yazmaz", "K-22")
{
    init_ok();
    check_locked_and_untouched();
}

BMS_TEST(flash_004, "T-BSP-FLASH-004", "Silme bank 2'de istenen tek sayfayı siler, bayrakları temizler ve kilitler",
         "REQ-COM-005, K-22")
{
    init_ok();
    memset(memory(), 0x00, 4U * PAGE);
    CHECK_EQ_INT(bsp_flash_erase(1U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.flash_last_erase.TypeErase, FLASH_TYPEERASE_PAGES);
    CHECK_EQ_UINT(fake_hal.flash_last_erase.Banks, FLASH_BANK_2);
    CHECK_EQ_UINT(fake_hal.flash_last_erase.Page, 1U);
    CHECK_EQ_UINT(fake_hal.flash_last_erase.NbPages, 1U);
    CHECK_EQ_UINT(memory()[PAGE - 1U], 0x00U);
    CHECK_EQ_UINT(memory()[PAGE], 0xFFU);
    CHECK_EQ_UINT(memory()[2U * PAGE - 1U], 0xFFU);
    CHECK_EQ_UINT(memory()[2U * PAGE], 0x00U);
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, FLASH_FLAG_ALL_ERRORS);
    CHECK_FALSE(fake_hal.flash_unlocked);
}

BMS_TEST(flash_005, "T-BSP-FLASH-005", "Son sayfa (127) silinir; 128 ve üstü BMS_ERR_PARAM döner", "REQ-SW-010, K-22")
{
    init_ok();
    CHECK_EQ_INT(bsp_flash_erase(127U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_erase(128U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_erase(0xFFFFFFFFU), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.flash_erase_count, 1U);
}

BMS_TEST(flash_006, "T-BSP-FLASH-006", "Silmede kilit açma hatası: silme çağrılmaz, hata döner", "REQ-SW-010, K-22")
{
    init_ok();
    fake_hal.flash_unlock_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_flash_erase(0U), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.flash_erase_count, 0U);
}

BMS_TEST(flash_007, "T-BSP-FLASH-007", "Silme zaman aşımı BMS_ERR_TIMEOUT döner ve flash yine kilitlenir",
         "REQ-SW-010, K-22")
{
    init_ok();
    fake_hal.flash_erase_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_flash_erase(0U), BMS_ERR_TIMEOUT);
    CHECK_FALSE(fake_hal.flash_unlocked);
}

BMS_TEST(flash_008, "T-BSP-FLASH-008", "Yazılan double word'ler bank 2'de doğru offset'e gider ve geri okunur",
         "REQ-COM-005, K-22")
{
    uint8_t data[24];
    uint8_t back[24];
    uint32_t i;

    for (i = 0U; i < sizeof(data); i++)
    {
        data[i] = (uint8_t)(i + 1U);
    }
    init_ok();
    CHECK_EQ_INT(bsp_flash_write(PAGE + 8U, data, 24U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.flash_program_count, 3U);
    CHECK_MEM_EQ(&memory()[PAGE + 8U], data, 24U);
    CHECK_EQ_UINT(memory()[PAGE + 7U], 0xFFU);
    CHECK_EQ_UINT(memory()[PAGE + 32U], 0xFFU);
    CHECK_EQ_INT(bsp_flash_read(PAGE + 8U, back, 24U), BMS_OK);
    CHECK_MEM_EQ(back, data, 24U);
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, FLASH_FLAG_ALL_ERRORS);
    CHECK_FALSE(fake_hal.flash_unlocked);
}

BMS_TEST(flash_009, "T-BSP-FLASH-009", "Hizasız kaynak tamponundan yazma veriyi bozmaz", "REQ-SW-002, K-22")
{
    static const uint8_t source[9] = { 0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U };

    init_ok();
    CHECK_EQ_INT(bsp_flash_write(0U, &source[1], 8U), BMS_OK);
    CHECK_MEM_EQ(memory(), &source[1], 8U);
}

BMS_TEST(flash_010, "T-BSP-FLASH-010", "8'e hizalı olmayan offset ile yazma BMS_ERR_PARAM döner", "REQ-SW-010, K-22")
{
    uint8_t data[8] = { 0U };
    uint32_t offset;

    init_ok();
    for (offset = 1U; offset < 8U; offset++)
    {
        CHECK_EQ_INT(bsp_flash_write(offset, data, 8U), BMS_ERR_PARAM);
    }
    check_locked_and_untouched();
}

BMS_TEST(flash_011, "T-BSP-FLASH-011", "Uzunluk 0 ya da 8'in katı değilse yazma BMS_ERR_PARAM döner",
         "REQ-SW-010, K-22")
{
    uint8_t data[16] = { 0U };

    init_ok();
    CHECK_EQ_INT(bsp_flash_write(0U, data, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(0U, data, 7U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(0U, data, 9U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(0U, NULL, 8U), BMS_ERR_PARAM);
    check_locked_and_untouched();
}

BMS_TEST(flash_012, "T-BSP-FLASH-012", "Alanın son 8 baytı yazılır; sınırı aşan ya da taşan offset reddedilir",
         "REQ-SW-025, K-22")
{
    uint8_t data[16] = { 0U };

    init_ok();
    CHECK_EQ_INT(bsp_flash_write(AREA - 8U, data, 8U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_write(AREA, data, 8U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(AREA - 8U, data, 16U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(0xFFFFFFF8UL, data, 16U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(0U, data, AREA + 8U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_write(8U, data, 0xFFFFFFF8UL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.flash_program_count, 1U);
}

BMS_TEST(flash_013, "T-BSP-FLASH-013", "Yazmada kilit açma hatası: programlama yapılmaz", "REQ-SW-010, K-22")
{
    uint8_t data[8] = { 0U };

    init_ok();
    fake_hal.flash_unlock_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_flash_write(0U, data, 8U), BMS_ERR_BUSY);
    CHECK_EQ_UINT(fake_hal.flash_program_count, 0U);
}

BMS_TEST(flash_014, "T-BSP-FLASH-014", "Yazma ortasında hata: döngü durur, hata döner, flash kilitlenir",
         "REQ-SW-010, REQ-SW-025, K-22")
{
    uint8_t data[32] = { 0U };

    init_ok();
    fake_hal.flash_program_fail_after = 2;
    CHECK_EQ_INT(bsp_flash_write(0U, data, 32U), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.flash_program_count, 2U);
    CHECK_EQ_UINT(memory()[15], 0x00U);
    CHECK_EQ_UINT(memory()[16], 0xFFU);
    CHECK_FALSE(fake_hal.flash_unlocked);
}

BMS_TEST(flash_015, "T-BSP-FLASH-015", "Silinmemiş alana yazma hata döner, eski veri korunur", "K-22")
{
    const uint8_t first[8] = { 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U };
    const uint8_t second[8] = { 2U, 2U, 2U, 2U, 2U, 2U, 2U, 2U };

    init_ok();
    CHECK_EQ_INT(bsp_flash_write(0U, first, 8U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_write(0U, second, 8U), BMS_ERR_COMM);
    CHECK_MEM_EQ(memory(), first, 8U);
}

BMS_TEST(flash_016, "T-BSP-FLASH-016", "Okuma hizasız offset ve uzunlukla çalışır", "K-22")
{
    uint8_t back[3] = { 0U };

    init_ok();
    memory()[5] = 0x11U;
    memory()[6] = 0x22U;
    memory()[7] = 0x33U;
    CHECK_EQ_INT(bsp_flash_read(5U, back, 3U), BMS_OK);
    CHECK_EQ_UINT(back[0], 0x11U);
    CHECK_EQ_UINT(back[2], 0x33U);
}

BMS_TEST(flash_017, "T-BSP-FLASH-017", "Okuma sınırları: son bayt okunur; NULL, uzunluk 0 ve alan dışı reddedilir",
         "REQ-SW-010, K-22")
{
    uint8_t back[2] = { 0U };

    init_ok();
    CHECK_EQ_INT(bsp_flash_read(AREA - 1U, back, 1U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_read(AREA, back, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_read(AREA - 1U, back, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_read(0xFFFFFFFFUL, back, 2U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_read(0U, back, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_flash_read(0U, NULL, 1U), BMS_ERR_PARAM);
}

BMS_TEST(flash_018, "T-BSP-FLASH-018", "Okuma sırasında bank 2 ECC çift hatası NMI'da temizlenir ve BMS_ERR_CRC döner",
         "REQ-SW-024, REQ-SW-025, K-22, KART_TESTLERI 22")
{
    uint8_t back[8];

    init_ok();
    nmi_eccr = FLASH_ECCR_ECCD | FLASH_ECCR_BK_ECC;
    fake_hal.dsb_hook = raise_ecc_on_read;
    CHECK_EQ_INT(bsp_flash_read(0U, back, 8U), BMS_ERR_CRC);
    CHECK_TRUE(nmi_result);
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, FLASH_FLAG_ECCD);
    CHECK_EQ_UINT(fake_flash_regs.ECCR & FLASH_ECCR_ECCD, 0U);
}

BMS_TEST(flash_019, "T-BSP-FLASH-019", "ECC hatalı okumadan sonraki temiz okuma BMS_OK döner", "K-22")
{
    uint8_t back[8];

    init_ok();
    nmi_eccr = FLASH_ECCR_ECCD | FLASH_ECCR_BK_ECC;
    fake_hal.dsb_hook = raise_ecc_on_read;
    (void)bsp_flash_read(0U, back, 8U);
    fake_hal.dsb_hook = NULL;
    CHECK_EQ_INT(bsp_flash_read(0U, back, 8U), BMS_OK);
}

BMS_TEST(flash_020, "T-BSP-FLASH-020", "Bank 1'deki (program kodu) ECC hatası yutulmaz: false döner, bayrağa dokunulmaz",
         "K-22, REQ-SW-021")
{
    fake_flash_regs.ECCR = FLASH_ECCR_ECCD;
    CHECK_FALSE(bsp_flash_nmi());
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, 0U);
    CHECK_EQ_UINT(fake_flash_regs.ECCR, FLASH_ECCR_ECCD);
}

BMS_TEST(flash_021, "T-BSP-FLASH-021", "System flash ECC hatası yutulmaz: false döner", "K-22")
{
    fake_flash_regs.ECCR = FLASH_ECCR_ECCD | FLASH_ECCR_BK_ECC | FLASH_ECCR_SYSF_ECC;
    CHECK_FALSE(bsp_flash_nmi());
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, 0U);
}

BMS_TEST(flash_022, "T-BSP-FLASH-022", "ECC dışı NMI'da (ECCD temiz) false döner", "K-22")
{
    fake_flash_regs.ECCR = 0U;
    CHECK_FALSE(bsp_flash_nmi());
    fake_flash_regs.ECCR = FLASH_ECCR_BK_ECC;
    CHECK_FALSE(bsp_flash_nmi());
    CHECK_EQ_UINT(fake_hal.flash_clear_flags, 0U);
}

BMS_TEST(flash_023, "T-BSP-FLASH-023", "Silinen sayfa yeniden yazılabilir (silme-yazma-okuma turu)",
         "REQ-COM-005, K-22")
{
    const uint8_t first[8] = { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U };
    const uint8_t second[8] = { 9U, 9U, 9U, 9U, 9U, 9U, 9U, 9U };
    uint8_t back[8];

    init_ok();
    CHECK_EQ_INT(bsp_flash_write(3U * PAGE, first, 8U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_erase(3U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_write(3U * PAGE, second, 8U), BMS_OK);
    CHECK_EQ_INT(bsp_flash_read(3U * PAGE, back, 8U), BMS_OK);
    CHECK_MEM_EQ(back, second, 8U);
}
