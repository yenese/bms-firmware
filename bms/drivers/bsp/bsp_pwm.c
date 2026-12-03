/** @file bsp_pwm.c
 *
 * @brief Balans saati, HAL üzerinden. Açık/kapalı bilgisi ayrı bayrakta değil, HAL'in kanal durumundadır.
 */

#include "bsp_pwm.h"
#include "board.h"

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

bool bsp_pwm_is_on(void)
{
    return (HAL_TIM_CHANNEL_STATE_BUSY == HAL_TIM_GetChannelState(BSP_TIM_BAL_HANDLE, BOARD_TIM_BAL_CHANNEL));
}

bms_status_t bsp_pwm_on(void)
{
    __HAL_DBGMCU_FREEZE_TIM1();

    bms_status_t status = BMS_OK;

    if (!bsp_pwm_is_on())
    {
        status = hal_to_status(HAL_TIM_PWM_Start(BSP_TIM_BAL_HANDLE, BOARD_TIM_BAL_CHANNEL));
    }
    return status;
}

bms_status_t bsp_pwm_off(void)
{
    bms_status_t status = BMS_OK;

    if (bsp_pwm_is_on())
    {
        status = hal_to_status(HAL_TIM_PWM_Stop(BSP_TIM_BAL_HANDLE, BOARD_TIM_BAL_CHANNEL));
    }
    return status;
}
