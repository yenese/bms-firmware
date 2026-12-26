/** @file test_bsp_pwm.c
 *
 * @brief bsp_pwm: balans saatinin (TIM1 CH1) açılıp kapanması, tekrar çağrılar, HAL hata yolları ve kanal
 * durumundan okuma (sahte HAL üzerinde). Frekans ve doluluk CubeMX ayarıdır, burada sınanamaz.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 26 (debug durdurmada PA8), 27 (200 kHz / %40).
 */

#include "bms_test.h"
#include "bsp_pwm.h"
#include "tim.h"

BMS_TEST(pwm_001, "T-BSP-PWM-001", "Açılışta balans saati kapalı okunur ve kendiliğinden başlamaz",
         "REQ-HW-013, K-19")
{
    CHECK_FALSE(bsp_pwm_is_on());
    CHECK_EQ_UINT(fake_hal.pwm_start_count, 0U);
}

BMS_TEST(pwm_002, "T-BSP-PWM-002", "Açma TIM1 kanalını başlatır, debug'da donmayı kurar ve açık okunur",
         "REQ-HW-007, REQ-HW-013, K-19, KART_TESTLERI 26")
{
    CHECK_EQ_INT(bsp_pwm_on(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.pwm_start_count, 1U);
    CHECK_EQ_INT(htim1.channel_state, HAL_TIM_CHANNEL_STATE_BUSY);
    CHECK_TRUE(fake_hal.tim1_frozen);
    CHECK_TRUE(bsp_pwm_is_on());
}

BMS_TEST(pwm_003, "T-BSP-PWM-003", "Açıkken tekrar açma BMS_OK döner, HAL yeniden başlatılmaz", "K-19")
{
    (void)bsp_pwm_on();
    CHECK_EQ_INT(bsp_pwm_on(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.pwm_start_count, 1U);
}

BMS_TEST(pwm_004, "T-BSP-PWM-004", "Kapatma saati durdurur ve kapalı okunur", "REQ-HW-013, K-19")
{
    (void)bsp_pwm_on();
    CHECK_EQ_INT(bsp_pwm_off(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.pwm_stop_count, 1U);
    CHECK_FALSE(bsp_pwm_is_on());
}

BMS_TEST(pwm_005, "T-BSP-PWM-005", "Kapalıyken kapatma BMS_OK döner, HAL Stop çağrılmaz", "K-19")
{
    CHECK_EQ_INT(bsp_pwm_off(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.pwm_stop_count, 0U);
}

BMS_TEST(pwm_006, "T-BSP-PWM-006", "Kapatıp yeniden açma saati tekrar başlatır (10 s ölçüm duraklaması)",
         "REQ-HW-015, Şartname §3.3")
{
    (void)bsp_pwm_on();
    (void)bsp_pwm_off();
    CHECK_EQ_INT(bsp_pwm_on(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.pwm_start_count, 2U);
    CHECK_TRUE(bsp_pwm_is_on());
}

BMS_TEST(pwm_007, "T-BSP-PWM-007", "Başlatma HAL hatasında hata döner ve saat kapalı okunur", "REQ-SW-010, K-19")
{
    fake_hal.pwm_start_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_pwm_on(), BMS_ERR_COMM);
    CHECK_FALSE(bsp_pwm_is_on());
}

BMS_TEST(pwm_008, "T-BSP-PWM-008", "Durdurma HAL hatasında hata döner, saat açık okunmaya devam eder",
         "REQ-SW-010, REQ-HW-013")
{
    (void)bsp_pwm_on();
    fake_hal.pwm_stop_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_pwm_off(), BMS_ERR_TIMEOUT);
    CHECK_TRUE(bsp_pwm_is_on());
}

BMS_TEST(pwm_009, "T-BSP-PWM-009", "Açık/kapalı bilgisi HAL kanal durumundan okunur, ayrı bayraktan değil",
         "K-19, REQ-SW-025")
{
    (void)bsp_pwm_on();
    htim1.channel_state = HAL_TIM_CHANNEL_STATE_READY;
    CHECK_FALSE(bsp_pwm_is_on());
    htim1.channel_state = HAL_TIM_CHANNEL_STATE_RESET;
    CHECK_FALSE(bsp_pwm_is_on());
    htim1.channel_state = HAL_TIM_CHANNEL_STATE_BUSY;
    CHECK_TRUE(bsp_pwm_is_on());
}
