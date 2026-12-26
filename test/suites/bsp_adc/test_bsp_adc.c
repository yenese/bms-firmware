/** @file test_bsp_adc.c
 *
 * @brief bsp_adc: başlatma sırası ve hata yolları, ham örnek okuma, 10 ms bayatlık sınırı, DMA geri çağrısı,
 * VDDA hesabı (sahte HAL üzerinde). HAL_TIM_Base_Start'a verilen tutamacı görmek için kaynak dosya burada
 * dahil edilir. Akım/gerilim ölçekleme bu modülde değildir.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 23 (1 ms tetikleme), 24 (sıfır noktası), 25 (ölçek), 38 (doyma).
 */

#include <stddef.h>

#include "bms_test.h"
#include "adc.h"
#include "tim.h"

static TIM_HandleTypeDef *started_timer;

static HAL_StatusTypeDef spy_tim_base_start(TIM_HandleTypeDef *htim)
{
    started_timer = htim;
    return HAL_TIM_Base_Start(htim);
}

#define HAL_TIM_Base_Start spy_tim_base_start
#include "bms/drivers/bsp/bsp_adc.c"

static int callback_calls;
static uint32_t seq_in_callback;

static void on_sample(void)
{
    adc_raw_t raw;

    callback_calls++;
    if (bsp_adc_read_raw(&raw) == BMS_OK)
    {
        seq_in_callback = raw.seq;
    }
}

static void init_ok(void)
{
    CHECK_EQ_INT(bsp_adc_init(), BMS_OK);
}

BMS_TEST(adc_001, "T-BSP-ADC-001", "Başlatma: kalibrasyon, 3 kanallı DMA ve TIM7 başlatılır",
         "REQ-SW-019, K-18")
{
    init_ok();
    CHECK_EQ_UINT(fake_hal.adc_calibration_count, 1U);
    CHECK_TRUE(fake_hal.adc_dma_buffer != NULL);
    CHECK_EQ_UINT(fake_hal.adc_dma_length, 3U);
    CHECK_EQ_UINT(fake_hal.tim_base_start_count, 1U);
    CHECK_TRUE(started_timer == &htim7);
}

BMS_TEST(adc_002, "T-BSP-ADC-002", "İkinci başlatma BMS_ERR_STATE döner ve donanıma yeniden dokunmaz", "K-18")
{
    init_ok();
    CHECK_EQ_INT(bsp_adc_init(), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.adc_calibration_count, 1U);
    CHECK_EQ_UINT(fake_hal.tim_base_start_count, 1U);
}

BMS_TEST(adc_003, "T-BSP-ADC-003", "Kalibrasyon hatası BMS_ERR_COMM döner; DMA ve zamanlayıcı başlatılmaz",
         "REQ-SW-010, K-18")
{
    fake_hal.adc_calibration_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_adc_init(), BMS_ERR_COMM);
    CHECK_TRUE(fake_hal.adc_dma_buffer == NULL);
    CHECK_EQ_UINT(fake_hal.tim_base_start_count, 0U);
}

BMS_TEST(adc_004, "T-BSP-ADC-004", "DMA başlatma BUSY ise BMS_ERR_BUSY döner; zamanlayıcı başlatılmaz",
         "REQ-SW-010, K-18")
{
    fake_hal.adc_dma_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_adc_init(), BMS_ERR_BUSY);
    CHECK_EQ_UINT(fake_hal.tim_base_start_count, 0U);
}

BMS_TEST(adc_005, "T-BSP-ADC-005", "Zamanlayıcı zaman aşımında BMS_ERR_TIMEOUT döner ve okuma BMS_ERR_STATE kalır",
         "REQ-SW-010, K-18")
{
    adc_raw_t raw;

    fake_hal.tim_base_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_adc_init(), BMS_ERR_TIMEOUT);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_STATE);
}

BMS_TEST(adc_006, "T-BSP-ADC-006", "Başarısız başlatmadan sonra tekrar denemek BMS_ERR_STATE döner", "K-18")
{
    fake_hal.adc_calibration_status = HAL_ERROR;
    (void)bsp_adc_init();
    fake_hal.adc_calibration_status = HAL_OK;
    CHECK_EQ_INT(bsp_adc_init(), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.adc_calibration_count, 1U);
}

BMS_TEST(adc_007, "T-BSP-ADC-007", "Başlatılmadan okuma BMS_ERR_STATE döner", "REQ-SW-010, K-18")
{
    adc_raw_t raw;

    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_STATE);
}

BMS_TEST(adc_008, "T-BSP-ADC-008", "NULL çıkış işaretçisi BMS_ERR_PARAM döner", "REQ-SW-010")
{
    CHECK_EQ_INT(bsp_adc_read_raw(NULL), BMS_ERR_PARAM);
    init_ok();
    CHECK_EQ_INT(bsp_adc_read_raw(NULL), BMS_ERR_PARAM);
}

BMS_TEST(adc_009, "T-BSP-ADC-009", "Henüz örnek yokken okuma BMS_ERR_STATE döner ve çıkışa yazmaz", "K-18")
{
    adc_raw_t raw = { 11U, 22U, 33U, 44U, 55U };

    init_ok();
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_STATE);
    CHECK_EQ_UINT(raw.pack, 11U);
    CHECK_EQ_UINT(raw.seq, 44U);
}

BMS_TEST(adc_010, "T-BSP-ADC-010", "Tarama sonrası PACK, akım, VREFINT, sıra ve zaman doğru alanlarda okunur",
         "REQ-SW-019, K-18, Şartname §3.2")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_set_tick(123U);
    fake_hal_adc_complete(100U, 200U, 1500U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(raw.pack, 100U);
    CHECK_EQ_UINT(raw.current, 200U);
    CHECK_EQ_UINT(raw.vrefint, 1500U);
    CHECK_EQ_UINT(raw.seq, 1U);
    CHECK_EQ_UINT(raw.time_ms, 123U);
}

BMS_TEST(adc_011, "T-BSP-ADC-011", "Her taramada sıra bir artar ve son örnek okunur", "K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_adc_complete(1U, 2U, 3U);
    fake_hal_adc_complete(4095U, 0U, 4095U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(raw.seq, 2U);
    CHECK_EQ_UINT(raw.pack, 4095U);
    CHECK_EQ_UINT(raw.current, 0U);
}

BMS_TEST(adc_012, "T-BSP-ADC-012", "DMA tamponu değişse de tarama tamamlanmadan okunan değerler değişmez",
         "REQ-SW-014, K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_adc_complete(10U, 20U, 30U);
    fake_hal.adc_dma_buffer[0] = 999U;
    fake_hal.adc_dma_buffer[1] = 999U;
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(raw.pack, 10U);
    CHECK_EQ_UINT(raw.current, 20U);
}

BMS_TEST(adc_013, "T-BSP-ADC-013", "10 ms yaşındaki örnek hâlâ geçerlidir", "REQ-SW-025, REQ-PRT-012, K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_set_tick(1000U);
    fake_hal_adc_complete(1U, 2U, 3U);
    fake_hal_set_tick(1010U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
}

BMS_TEST(adc_014, "T-BSP-ADC-014", "11 ms yaşındaki örnek BMS_ERR_TIMEOUT döner ve çıkışa yazılmaz",
         "REQ-SW-025, REQ-PRT-012, K-18")
{
    adc_raw_t raw = { 7U, 7U, 7U, 7U, 7U };

    init_ok();
    fake_hal_set_tick(1000U);
    fake_hal_adc_complete(1U, 2U, 3U);
    fake_hal_set_tick(1011U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(raw.pack, 7U);
    CHECK_EQ_UINT(raw.seq, 7U);
}

BMS_TEST(adc_015, "T-BSP-ADC-015", "Hiç örnek gelmezse başlatmadan 10 ms sonra STATE, 11 ms sonra TIMEOUT döner",
         "K-18")
{
    adc_raw_t raw;

    fake_hal_set_tick(500U);
    init_ok();
    fake_hal_set_tick(510U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_STATE);
    fake_hal_set_tick(511U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_TIMEOUT);
}

BMS_TEST(adc_016, "T-BSP-ADC-016", "Bayat kalan ADC yeni örnek gelince yeniden okunur", "REQ-SW-025, K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_adc_complete(1U, 2U, 3U);
    fake_hal_set_tick(100U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_TIMEOUT);
    fake_hal_adc_complete(4U, 5U, 6U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(raw.pack, 4U);
}

BMS_TEST(adc_017, "T-BSP-ADC-017", "Tick sayacı taşarken 10 ms geçerli, 11 ms bayat sayılır", "REQ-SW-025, K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_set_tick(0xFFFFFFFBU);
    fake_hal_adc_complete(1U, 2U, 3U);
    fake_hal_set_tick(5U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    fake_hal_set_tick(6U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_TIMEOUT);
}

BMS_TEST(adc_018, "T-BSP-ADC-018", "Okuma kesmeleri kapatıp önceki PRIMASK değerini geri yükler",
         "REQ-SW-014, K-18")
{
    adc_raw_t raw;

    init_ok();
    fake_hal_adc_complete(1U, 2U, 3U);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(fake_hal.primask, 0U);
    CHECK_EQ_UINT(fake_hal.irq_disable_count, 1U);
    fake_hal.primask = 1U;
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
    CHECK_EQ_UINT(fake_hal.primask, 1U);
}

BMS_TEST(adc_019, "T-BSP-ADC-019", "Kayıtlı bildirim her taramada, yeni veri yazıldıktan sonra çağrılır",
         "REQ-SW-014, K-24")
{
    init_ok();
    bsp_adc_set_callback(on_sample);
    fake_hal_adc_complete(1U, 2U, 3U);
    CHECK_EQ_INT(callback_calls, 1);
    CHECK_EQ_UINT(seq_in_callback, 1U);
    fake_hal_adc_complete(1U, 2U, 3U);
    CHECK_EQ_INT(callback_calls, 2);
    CHECK_EQ_UINT(seq_in_callback, 2U);
}

BMS_TEST(adc_020, "T-BSP-ADC-020", "NULL ile kaldırılan bildirim çağrılmaz, örnek yine güncellenir", "K-24")
{
    adc_raw_t raw;

    init_ok();
    bsp_adc_set_callback(on_sample);
    bsp_adc_set_callback(NULL);
    fake_hal_adc_complete(1U, 2U, 3U);
    CHECK_EQ_INT(callback_calls, 0);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_OK);
}

BMS_TEST(adc_021, "T-BSP-ADC-021", "Başka bir ADC'nin tamamlanma kesmesi yok sayılır", "REQ-SW-025, K-18")
{
    static ADC_HandleTypeDef other;
    adc_raw_t raw;

    init_ok();
    bsp_adc_set_callback(on_sample);
    HAL_ADC_ConvCpltCallback(&other);
    CHECK_EQ_INT(callback_calls, 0);
    CHECK_EQ_INT(bsp_adc_read_raw(&raw), BMS_ERR_STATE);
}

BMS_TEST(adc_022, "T-BSP-ADC-022", "VREFINT 0 ise VDDA 0 döner (sıfıra bölme yok)", "REQ-SW-025, K-18")
{
    CHECK_EQ_UINT(bsp_adc_vdda_mv(0U), 0U);
}

BMS_TEST(adc_023, "T-BSP-ADC-023", "VDDA fabrika VREFINT kalibrasyonundan 3000 mV referansla hesaplanır", "K-18")
{
    fake_hal.vrefint_cal = 1650U;
    CHECK_EQ_UINT(bsp_adc_vdda_mv(1650U), 3000U);
    CHECK_EQ_UINT(bsp_adc_vdda_mv(1500U), 3300U);
}
