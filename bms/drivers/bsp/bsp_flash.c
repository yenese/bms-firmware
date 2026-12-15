/** @file bsp_flash.c
 *
 * @brief İç flash bank 2 ham erişimi, HAL üzerinden. ECC çift hata bayrağı NMI'dan dosya içi değişkene yazılır.
 */

#include <string.h>

#include "bsp_flash.h"
#include "board.h"

#define FLASH_AREA_SIZE   (BSP_FLASH_PAGE_SIZE * BSP_FLASH_PAGE_COUNT)
#define FLASH_DW_SIZE     8U

static bool ready = false;
static volatile bool ecc_error = false;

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

static bool range_ok(uint32_t offset, uint32_t len)
{
    return (len <= FLASH_AREA_SIZE) && (offset <= (FLASH_AREA_SIZE - len));
}

bms_status_t bsp_flash_init(void)
{
    bms_status_t status = BMS_ERR_STATE;

    if ((FLASH->OPTR & FLASH_OPTR_DBANK) != 0U)
    {
        ready = true;
        status = BMS_OK;
    }
    return status;
}

bms_status_t bsp_flash_erase(uint32_t page)
{
    if (!ready)
    {
        return BMS_ERR_STATE;
    }
    if (page >= BSP_FLASH_PAGE_COUNT)
    {
        return BMS_ERR_PARAM;
    }

    FLASH_EraseInitTypeDef init;
    uint32_t page_error = 0U;

    init.TypeErase = FLASH_TYPEERASE_PAGES;
    init.Banks = FLASH_BANK_2;
    init.Page = page;
    init.NbPages = 1U;

    bms_status_t status = hal_to_status(HAL_FLASH_Unlock());

    if (status == BMS_OK)
    {
        __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
        status = hal_to_status(HAL_FLASHEx_Erase(&init, &page_error));
        (void)HAL_FLASH_Lock();
    }

    return status;
}

bms_status_t bsp_flash_write(uint32_t offset, const uint8_t *data, uint32_t len)
{
    if (!ready)
    {
        return BMS_ERR_STATE;
    }
    if ((data == NULL) || (len == 0U) ||
        ((offset % FLASH_DW_SIZE) != 0U) || ((len % FLASH_DW_SIZE) != 0U) ||
        !range_ok(offset, len))
    {
        return BMS_ERR_PARAM;
    }

    bms_status_t status = hal_to_status(HAL_FLASH_Unlock());

    if (status == BMS_OK)
    {
        __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

        for (uint32_t i = 0U; (i < len) && (status == BMS_OK); i += FLASH_DW_SIZE)
        {
            uint64_t dw;

            (void)memcpy(&dw, &data[i], FLASH_DW_SIZE);
            status = hal_to_status(HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                                                     BSP_FLASH_BASE + offset + i, dw));
        }
        (void)HAL_FLASH_Lock();
    }

    return status;
}

bms_status_t bsp_flash_read(uint32_t offset, uint8_t *buffer, uint32_t len)
{
    if (!ready)
    {
        return BMS_ERR_STATE;
    }
    if ((buffer == NULL) || (len == 0U) || !range_ok(offset, len))
    {
        return BMS_ERR_PARAM;
    }

    ecc_error = false;
    (void)memcpy(buffer, (const void *)(BSP_FLASH_BASE + offset), len);
    __DSB();

    return ecc_error ? BMS_ERR_CRC : BMS_OK;
}

bool bsp_flash_nmi(void)
{
    bool handled = false;

    uint32_t eccr = FLASH->ECCR;

    if (((eccr & FLASH_ECCR_ECCD) != 0U) &&
        ((eccr & FLASH_ECCR_BK_ECC) != 0U) &&
        ((eccr & FLASH_ECCR_SYSF_ECC) == 0U))
    {
        __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ECCD);
        ecc_error = true;
        handled = true;
    }

    return handled;
}
