/** @file bsp_adc.c
 *
 * @brief ADC ölçümü, HAL üzerinden: zamanlayıcı tetiklemeli tarama, dairesel DMA, son örnek.
 *
 * HAL'in dönüşüm tamamlama geri çağrısı buradadır; son örneği, sıra sayısını ve zamanını yazar.
 * Okuma, geri çağrıyla paylaşılan alanları kesmeleri kısa süre kapatarak tutarlı kopyalar.
 * Kayıtlı bildirim fonksiyonu DMA kesmesinde, her taramadan sonra çağrılır; NULL ile kaldırılır.
 */

#include <stdbool.h>
#include <stddef.h>

#include "bsp_adc.h"
#include "board.h"

#define STALE_TIMEOUT_MS 10U

static volatile uint16_t dma_buf[ADC_DMA_CHANNEL_COUNT];
static volatile uint16_t latest_pack;
static volatile uint16_t latest_current;
static volatile uint16_t latest_vrefint;
static volatile uint32_t latest_seq;
static volatile uint32_t latest_time_ms;
static void (*volatile adc_cb)(void);
static bool init_called;
static bool started;

static bms_status_t hal_to_status(HAL_StatusTypeDef hal)
{
    switch (hal)
    {
    case HAL_OK:      return BMS_OK;
    case HAL_TIMEOUT: return BMS_ERR_TIMEOUT;
    case HAL_BUSY:    return BMS_ERR_BUSY;
    default:          return BMS_ERR_COMM;
    }
}

bms_status_t bsp_adc_init(void)
{
    bms_status_t status;

    if (init_called)
    {
        return BMS_ERR_STATE;
    }
    init_called = true;

    status = hal_to_status(HAL_ADCEx_Calibration_Start(BSP_ADC_HANDLE, ADC_SINGLE_ENDED));
    if (BMS_OK != status)
    {
        return status;
    }

    status = hal_to_status(HAL_ADC_Start_DMA(BSP_ADC_HANDLE, (uint32_t *)dma_buf, ADC_DMA_CHANNEL_COUNT));
    if (BMS_OK != status)
    {
        return status;
    }

    latest_time_ms = HAL_GetTick();
    status = hal_to_status(HAL_TIM_Base_Start(BSP_ADC_TIM_HANDLE));
    if (BMS_OK == status)
    {
        started = true;
    }
    return status;
}

bms_status_t bsp_adc_read_raw(adc_raw_t *raw)
{
    adc_raw_t copy = { 0U, 0U, 0U, 0U, 0U };
    uint32_t primask;
    uint32_t age_ms;

    if (NULL == raw)
    {
        return BMS_ERR_PARAM;
    }
    if (!started)
    {
        return BMS_ERR_STATE;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    copy.pack = latest_pack;
    copy.current = latest_current;
    copy.vrefint = latest_vrefint;
    copy.seq = latest_seq;
    copy.time_ms = latest_time_ms;
    age_ms = HAL_GetTick() - latest_time_ms;
    __set_PRIMASK(primask);

    if (age_ms > STALE_TIMEOUT_MS)
    {
        return BMS_ERR_TIMEOUT;
    }
    if (0U == copy.seq)
    {
        return BMS_ERR_STATE;
    }

    *raw = copy;
    return BMS_OK;
}

void bsp_adc_set_callback(void (*cb)(void))
{
    adc_cb = cb;
}

uint32_t bsp_adc_vdda_mv(uint16_t vrefint)
{
    if (0U == vrefint)
    {
        return 0U;
    }
    return __HAL_ADC_CALC_VREFANALOG_VOLTAGE(vrefint, ADC_RESOLUTION_12B);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    void (*cb)(void);

    if (BSP_ADC_HANDLE == hadc)
    {
        latest_pack = dma_buf[ADC_DMA_IDX_PACK];
        latest_current = dma_buf[ADC_DMA_IDX_CURRENT];
        latest_vrefint = dma_buf[ADC_DMA_IDX_VREFINT];
        latest_seq++;
        latest_time_ms = HAL_GetTick();

        cb = adc_cb;
        if (NULL != cb)
        {
            cb();
        }
    }
}
