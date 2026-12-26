/** @file test_bsp_iwdg.c
 *
 * @brief bsp_iwdg: başlatma (bir kez), besleme, reset nedeni bayrakları ve yazılım reset'i (sahte HAL üzerinde).
 * MX_IWDG_Init içinden yeniden giriş yolunu sınamak için kaynak dosya burada dahil edilir.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 30 (görev takılınca reset), 31 (gerçek süre),
 * 32 (debug'da donma), 35 (halt yolu), 74 (watchdog reset'i sonrası açılış).
 */

#include <stddef.h>

#include "bms_test.h"
#include "iwdg.h"

static bool reenter;
static int reentry_status;
static int init_calls;

static void spy_mx_iwdg_init(void);

#define MX_IWDG_Init spy_mx_iwdg_init
#include "bms/drivers/bsp/bsp_iwdg.c"

static void spy_mx_iwdg_init(void)
{
    init_calls++;
    if (reenter)
    {
        reenter = false;
        reentry_status = (int)bsp_iwdg_start();
    }
}

BMS_TEST(iwdg_001, "T-BSP-IWDG-001", "Başlatma debug'da donmayı açar ve CubeMX başlatmasını bir kez çağırır",
         "REQ-SW-016, K-21, KART_TESTLERI 32")
{
    CHECK_EQ_INT(bsp_iwdg_start(), BMS_OK);
    CHECK_EQ_INT(init_calls, 1);
    CHECK_TRUE(fake_hal.iwdg_frozen);
}

BMS_TEST(iwdg_002, "T-BSP-IWDG-002", "İkinci başlatma BMS_ERR_STATE döner ve donanımı yeniden kurmaz",
         "REQ-SW-016, K-21")
{
    (void)bsp_iwdg_start();
    CHECK_EQ_INT(bsp_iwdg_start(), BMS_ERR_STATE);
    CHECK_EQ_INT(init_calls, 1);
}

BMS_TEST(iwdg_003, "T-BSP-IWDG-003", "MX_IWDG_Init içinden (hata yolu) yeniden giriş BMS_ERR_STATE alır, döngü olmaz",
         "REQ-SW-004, K-24, KART_TESTLERI 35")
{
    reenter = true;
    CHECK_EQ_INT(bsp_iwdg_start(), BMS_OK);
    CHECK_EQ_INT(reentry_status, BMS_ERR_STATE);
    CHECK_EQ_INT(init_calls, 1);
}

BMS_TEST(iwdg_004, "T-BSP-IWDG-004", "Başlatılmadan besleme BMS_ERR_STATE döner ve sayaç yenilenmez",
         "REQ-SW-016, K-21")
{
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.iwdg_refresh_count, 0U);
}

BMS_TEST(iwdg_005, "T-BSP-IWDG-005", "Başladıktan sonra her besleme çağrısı watchdog'u bir kez yeniler",
         "REQ-SW-016, REQ-SW-023, KART_TESTLERI 30")
{
    (void)bsp_iwdg_start();
    CHECK_EQ_UINT(fake_hal.iwdg_refresh_count, 0U);
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_OK);
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.iwdg_refresh_count, 2U);
}

BMS_TEST(iwdg_006, "T-BSP-IWDG-006", "Besleme HAL hataları BMS durum koduna çevrilir", "REQ-SW-010")
{
    (void)bsp_iwdg_start();
    fake_hal.iwdg_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_ERR_COMM);
    fake_hal.iwdg_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_ERR_BUSY);
    fake_hal.iwdg_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_iwdg_feed(), BMS_ERR_TIMEOUT);
}

static void check_cause(uint32_t flags, bool watchdog, bool power_loss)
{
    bool by_watchdog = !watchdog;
    bool by_power_loss = !power_loss;

    fake_hal.reset_flags = flags;
    bsp_iwdg_read_reset_cause(&by_watchdog, &by_power_loss);
    CHECK_EQ_INT(by_watchdog, watchdog);
    CHECK_EQ_INT(by_power_loss, power_loss);
    CHECK_EQ_UINT(fake_hal.reset_flags, 0U);
}

BMS_TEST(iwdg_007, "T-BSP-IWDG-007", "IWDG reset bayrağı yalnız by_watchdog'u true yapar ve bayraklar temizlenir",
         "REQ-SW-016, REQ-COM-005, KART_TESTLERI 74")
{
    check_cause(RCC_FLAG_IWDGRST, true, false);
}

BMS_TEST(iwdg_008, "T-BSP-IWDG-008", "BOR (güç açılışı) bayrağı yalnız by_power_loss'u true yapar",
         "REQ-COM-005, K-29")
{
    check_cause(RCC_FLAG_BORRST, false, true);
}

BMS_TEST(iwdg_009, "T-BSP-IWDG-009", "İki bayrak birlikteyse ikisi de true döner", "K-29")
{
    check_cause(RCC_FLAG_IWDGRST | RCC_FLAG_BORRST, true, true);
}

BMS_TEST(iwdg_010, "T-BSP-IWDG-010", "Bayrak yoksa (ör. NRST ya da yazılım reset'i) ikisi de false döner",
         "K-29")
{
    check_cause(0U, false, false);
}

BMS_TEST(iwdg_011, "T-BSP-IWDG-011", "Reset nedeni ikinci okumada görünmez (bayraklar ilk okumada silinir)", "K-21")
{
    bool by_watchdog = false;

    fake_hal.reset_flags = RCC_FLAG_IWDGRST;
    bsp_iwdg_read_reset_cause(&by_watchdog, NULL);
    CHECK_TRUE(by_watchdog);
    bsp_iwdg_read_reset_cause(&by_watchdog, NULL);
    CHECK_FALSE(by_watchdog);
}

BMS_TEST(iwdg_012, "T-BSP-IWDG-012", "NULL parametreler atlanır, bayraklar yine temizlenir", "REQ-SW-010")
{
    bool by_power_loss = false;

    fake_hal.reset_flags = RCC_FLAG_BORRST;
    bsp_iwdg_read_reset_cause(NULL, &by_power_loss);
    CHECK_TRUE(by_power_loss);
    fake_hal.reset_flags = RCC_FLAG_BORRST;
    bsp_iwdg_read_reset_cause(NULL, NULL);
    CHECK_EQ_UINT(fake_hal.reset_flags, 0U);
}

BMS_TEST(iwdg_013, "T-BSP-IWDG-013", "bsp_iwdg_reset_mcu yazılım reset'ini bir kez ister", "K-31")
{
    bsp_iwdg_reset_mcu();
    CHECK_EQ_UINT(fake_hal.system_reset_count, 1U);
}
