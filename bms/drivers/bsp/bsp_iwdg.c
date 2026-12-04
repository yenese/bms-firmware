/** @file bsp_iwdg.c
 *
 * @brief IWDG başlatma ve besleme, HAL üzerinden. Başladı bilgisi dosya içi bayraktadır.
 *
 * Başlatma bir kez denenir; MX_IWDG_Init içinden hata yoluyla yeniden çağrılırsa BMS_ERR_STATE döner
 * (IWDG HAL_IWDG_Init'in ilk adımında başlamış olur).
 */

#include "bsp_iwdg.h"
#include "board.h"

static bool started = false;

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

bms_status_t bsp_iwdg_start(void)
{
    __HAL_DBGMCU_FREEZE_IWDG();

    bms_status_t status = BMS_ERR_STATE;

    if (!started)
    {
        started = true;
        MX_IWDG_Init();
        status = BMS_OK;
    }
    return status;
}

bms_status_t bsp_iwdg_feed(void)
{
    bms_status_t status = BMS_ERR_STATE;

    if (started)
    {
        status = hal_to_status(HAL_IWDG_Refresh(BSP_IWDG_HANDLE));
    }
    return status;
}

bool bsp_iwdg_caused_reset(void)
{
    bool caused = (0U != __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST));

    __HAL_RCC_CLEAR_RESET_FLAGS();
    return caused;
}
