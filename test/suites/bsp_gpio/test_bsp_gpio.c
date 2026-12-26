/** @file test_bsp_gpio.c
 *
 * @brief bsp_gpio: LED, FET, ham pin okuma, PC10 mandal sıfırlama, PC12 BQ darbesi ve EXTI geri çağrıları
 * (sahte HAL üzerinde; port ve pinler şartname pin tablosundaki sayılarla yazılır).
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 36 (reset sırasında FET pinleri), 48 (PC6 tepki süresi),
 * 53 (LED'ler), 71 (PC10 darbesi ve mandal), 73 (PC12 darbesi), 55 (pin ayarları).
 */

#include <stddef.h>

#include "bms_test.h"
#include "bsp_gpio.h"
#include "fake_hal.h"

static int fault_calls;
static int alert_calls;
static int other_fault_calls;
static int delay_calls;
static uint32_t delay_value;
static bool bq_pin_high_in_delay;

static void on_fault(void)
{
    fault_calls++;
}

static void on_other_fault(void)
{
    other_fault_calls++;
}

static void on_alert(void)
{
    alert_calls++;
}

static void on_delay(uint32_t ms)
{
    delay_calls++;
    delay_value = ms;
    bq_pin_high_in_delay = fake_hal_gpio_output(GPIOC, GPIO_PIN_12);
}

static void check_only_output(const GPIO_TypeDef *port, uint16_t pin)
{
    size_t i;

    for (i = 0U; i < 5U; i++)
    {
        CHECK_EQ_UINT(fake_gpio_ports[i].ODR, (&fake_gpio_ports[i] == port) ? pin : 0U);
    }
}

static void check_led(led_t led, const GPIO_TypeDef *port, uint16_t pin)
{
    bsp_led_on(led);
    check_only_output(port, pin);
    bsp_led_off(led);
    check_only_output(port, 0U);
}

static void check_fet(fet_t fet, uint16_t pin)
{
    bsp_fet_on(fet);
    check_only_output(GPIOC, pin);
    CHECK_TRUE(bsp_fet_is_on(fet));
    bsp_fet_off(fet);
    check_only_output(GPIOC, 0U);
    CHECK_FALSE(bsp_fet_is_on(fet));
}

BMS_TEST(gpio_001, "T-BSP-GPIO-001", "Heartbeat LED'i aç/kapa yalnız PB10'u sürer", "K-16, K-24, Şartname §1")
{
    check_led(LED_HEARTBEAT, GPIOB, GPIO_PIN_10);
}

BMS_TEST(gpio_002, "T-BSP-GPIO-002", "Arıza LED'i aç/kapa yalnız PB11'i sürer", "REQ-COM-002, K-24, Şartname §1")
{
    check_led(LED_FAULT, GPIOB, GPIO_PIN_11);
}

BMS_TEST(gpio_003, "T-BSP-GPIO-003", "DSG LED'i aç/kapa yalnız PE2'yi sürer", "K-16, K-28")
{
    check_led(LED_DSG, GPIOE, GPIO_PIN_2);
}

BMS_TEST(gpio_004, "T-BSP-GPIO-004", "CHG LED'i aç/kapa yalnız PE3'ü sürer", "K-16, K-28")
{
    check_led(LED_CHG, GPIOE, GPIO_PIN_3);
}

BMS_TEST(gpio_005, "T-BSP-GPIO-005", "BAL LED'i aç/kapa yalnız PE4'ü sürer", "K-16, K-28")
{
    check_led(LED_BAL, GPIOE, GPIO_PIN_4);
}

BMS_TEST(gpio_006, "T-BSP-GPIO-006", "LED toggle her çağrıda pini tersler", "K-16, K-24")
{
    bsp_led_toggle(LED_HEARTBEAT);
    check_only_output(GPIOB, GPIO_PIN_10);
    bsp_led_toggle(LED_HEARTBEAT);
    check_only_output(GPIOB, 0U);
    CHECK_EQ_UINT(fake_hal.gpio_toggle_count, 2U);
}

BMS_TEST(gpio_007, "T-BSP-GPIO-007", "Geçersiz LED değeri (LED_COUNT, -1) için hiçbir pine yazılmaz",
         "REQ-SW-010, K-16")
{
    bsp_led_on(LED_COUNT);
    bsp_led_off(LED_COUNT);
    bsp_led_toggle(LED_COUNT);
    bsp_led_on((led_t)-1);
    bsp_led_off((led_t)-1);
    bsp_led_toggle((led_t)-1);
    CHECK_EQ_UINT(fake_hal.gpio_write_count, 0U);
    CHECK_EQ_UINT(fake_hal.gpio_toggle_count, 0U);
}

BMS_TEST(gpio_008, "T-BSP-GPIO-008", "DSG FET'i aç/kapa yalnız PC7'yi sürer, okuma aynı durumu verir",
         "REQ-SYS-018, K-16, Şartname §1")
{
    check_fet(FET_DSG, GPIO_PIN_7);
}

BMS_TEST(gpio_009, "T-BSP-GPIO-009", "CHG FET'i aç/kapa yalnız PC8'i sürer, okuma aynı durumu verir",
         "REQ-SYS-018, K-16, Şartname §1")
{
    check_fet(FET_CHG, GPIO_PIN_8);
}

BMS_TEST(gpio_010, "T-BSP-GPIO-010", "Ön şarj FET'i aç/kapa yalnız PC9'u sürer, okuma aynı durumu verir",
         "REQ-SYS-018, K-16, Şartname §1")
{
    check_fet(FET_PRECHG, GPIO_PIN_9);
}

BMS_TEST(gpio_011, "T-BSP-GPIO-011", "Hiçbir çağrı yapılmadan bütün FET'ler kapalı okunur", "REQ-SYS-018, K-28")
{
    CHECK_FALSE(bsp_fet_is_on(FET_DSG));
    CHECK_FALSE(bsp_fet_is_on(FET_CHG));
    CHECK_FALSE(bsp_fet_is_on(FET_PRECHG));
    CHECK_EQ_UINT(fake_hal.gpio_write_count, 0U);
}

BMS_TEST(gpio_012, "T-BSP-GPIO-012", "Bir FET kapatılınca diğer açık FET'ler açık kalır", "K-16, K-28")
{
    bsp_fet_on(FET_DSG);
    bsp_fet_on(FET_CHG);
    bsp_fet_on(FET_PRECHG);
    bsp_fet_off(FET_CHG);
    CHECK_TRUE(bsp_fet_is_on(FET_DSG));
    CHECK_FALSE(bsp_fet_is_on(FET_CHG));
    CHECK_TRUE(bsp_fet_is_on(FET_PRECHG));
}

BMS_TEST(gpio_013, "T-BSP-GPIO-013", "FET okuması pinin gerçek seviyesidir: pin dışarıdan LOW ise kapalı okunur",
         "K-28, REQ-SW-025")
{
    bsp_fet_on(FET_CHG);
    fake_hal_gpio_set_input(GPIOC, GPIO_PIN_8, false);
    CHECK_FALSE(bsp_fet_is_on(FET_CHG));
}

BMS_TEST(gpio_014, "T-BSP-GPIO-014", "Geçersiz FET değeri için yazılmaz ve okuma false döner", "REQ-SW-010, K-16")
{
    fake_gpio_ports[2].IDR = 0xFFFFU;
    bsp_fet_on(FET_COUNT);
    bsp_fet_off(FET_COUNT);
    bsp_fet_on((fet_t)-1);
    CHECK_FALSE(bsp_fet_is_on(FET_COUNT));
    CHECK_FALSE(bsp_fet_is_on((fet_t)-1));
    CHECK_EQ_UINT(fake_hal.gpio_write_count, 0U);
}

BMS_TEST(gpio_015, "T-BSP-GPIO-015", "Katman 2 pini PC6 ham okunur: HIGH 1, LOW 0",
         "REQ-HW-011, K-28, Şartname §2.1")
{
    CHECK_EQ_UINT(bsp_pin_read(PIN_L2_FAULT), 0U);
    fake_hal_gpio_set_input(GPIOC, GPIO_PIN_6, true);
    CHECK_EQ_UINT(bsp_pin_read(PIN_L2_FAULT), 1U);
    CHECK_EQ_UINT(bsp_pin_read(PIN_BQ_ALERT), 0U);
}

BMS_TEST(gpio_016, "T-BSP-GPIO-016", "BQ ALERT pini PC11 ham okunur, aktif seviyeye çevrilmez (HIGH 1, LOW 0)",
         "K-28, Şartname §1")
{
    fake_hal_gpio_set_input(GPIOC, GPIO_PIN_11, true);
    CHECK_EQ_UINT(bsp_pin_read(PIN_BQ_ALERT), 1U);
    CHECK_EQ_UINT(bsp_pin_read(PIN_L2_FAULT), 0U);
    fake_hal_gpio_set_input(GPIOC, GPIO_PIN_11, false);
    CHECK_EQ_UINT(bsp_pin_read(PIN_BQ_ALERT), 0U);
}

BMS_TEST(gpio_017, "T-BSP-GPIO-017", "Geçersiz pin değeri için okuma 0 döner", "REQ-SW-010, K-28")
{
    fake_gpio_ports[2].IDR = 0xFFFFU;
    CHECK_EQ_UINT(bsp_pin_read(PIN_COUNT), 0U);
    CHECK_EQ_UINT(bsp_pin_read((pin_t)-1), 0U);
}

BMS_TEST(gpio_018, "T-BSP-GPIO-018", "Mandal sıfırlama açma yalnız PC10'u HIGH yapar, kapatma LOW yapar",
         "REQ-HW-010, REQ-HW-011, Şartname §2.1, KART_TESTLERI 71")
{
    bsp_latch_reset_on();
    check_only_output(GPIOC, GPIO_PIN_10);
    bsp_latch_reset_off();
    check_only_output(GPIOC, 0U);
    CHECK_EQ_UINT(fake_hal.delay_calls, 0U);
}

BMS_TEST(gpio_019, "T-BSP-GPIO-019", "Bekleme fonksiyonu verilmemişse BQ darbesi HAL_Delay ile 10 ms sürer, PC12 LOW biter",
         "K-28, K-33, Şartname §3, KART_TESTLERI 73")
{
    bsp_bq_reset_pulse();
    CHECK_EQ_UINT(fake_hal.delay_calls, 1U);
    CHECK_EQ_UINT(fake_hal.delay_total_ms, 10U);
    CHECK_EQ_UINT(fake_hal.gpio_write_count, 2U);
    CHECK_FALSE(fake_hal_gpio_output(GPIOC, GPIO_PIN_12));
}

BMS_TEST(gpio_020, "T-BSP-GPIO-020", "Verilen bekleme fonksiyonu 10 ms ile bir kez, PC12 HIGH iken çağrılır; HAL_Delay kullanılmaz",
         "K-33, Şartname §3, KART_TESTLERI 73")
{
    bsp_gpio_set_delay_function(on_delay);
    bsp_bq_reset_pulse();
    CHECK_EQ_INT(delay_calls, 1);
    CHECK_EQ_UINT(delay_value, 10U);
    CHECK_TRUE(bq_pin_high_in_delay);
    CHECK_EQ_UINT(fake_hal.delay_calls, 0U);
    CHECK_FALSE(fake_hal_gpio_output(GPIOC, GPIO_PIN_12));
    check_only_output(GPIOC, 0U);
}

BMS_TEST(gpio_021, "T-BSP-GPIO-021", "Bekleme fonksiyonu NULL ile kaldırılınca yeniden HAL_Delay kullanılır", "K-33")
{
    bsp_gpio_set_delay_function(on_delay);
    bsp_gpio_set_delay_function(NULL);
    bsp_bq_reset_pulse();
    CHECK_EQ_INT(delay_calls, 0);
    CHECK_EQ_UINT(fake_hal.delay_total_ms, 10U);
}

BMS_TEST(gpio_022, "T-BSP-GPIO-022", "BQ darbesi FET çıkışlarını değiştirmez", "K-28, Şartname §3")
{
    bsp_fet_on(FET_DSG);
    bsp_bq_reset_pulse();
    check_only_output(GPIOC, GPIO_PIN_7);
}

BMS_TEST(gpio_023, "T-BSP-GPIO-023", "PC6 kesmesi yalnız fault geri çağrısını bir kez çalıştırır",
         "REQ-HW-011, K-28, Şartname §2.1, KART_TESTLERI 48")
{
    bsp_gpio_set_fault_callback(on_fault);
    bsp_gpio_set_alert_callback(on_alert);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_6);
    CHECK_EQ_INT(fault_calls, 1);
    CHECK_EQ_INT(alert_calls, 0);
}

BMS_TEST(gpio_024, "T-BSP-GPIO-024", "PC11 kesmesi yalnız alert geri çağrısını bir kez çalıştırır",
         "K-28, Şartname §1")
{
    bsp_gpio_set_fault_callback(on_fault);
    bsp_gpio_set_alert_callback(on_alert);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_11);
    CHECK_EQ_INT(alert_calls, 1);
    CHECK_EQ_INT(fault_calls, 0);
}

BMS_TEST(gpio_025, "T-BSP-GPIO-025", "Tanımsız EXTI pini hiçbir geri çağrıyı çalıştırmaz", "REQ-SW-025")
{
    bsp_gpio_set_fault_callback(on_fault);
    bsp_gpio_set_alert_callback(on_alert);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_7);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_0);
    CHECK_EQ_INT(fault_calls + alert_calls, 0);
}

BMS_TEST(gpio_026, "T-BSP-GPIO-026", "Geri çağrı kaydedilmeden gelen PC6/PC11 kesmesi çökmeden yok sayılır",
         "REQ-SW-010")
{
    HAL_GPIO_EXTI_Callback(GPIO_PIN_6);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_11);
    CHECK_EQ_UINT(fake_hal.gpio_write_count, 0U);
}

BMS_TEST(gpio_027, "T-BSP-GPIO-027", "NULL ile kaldırılan geri çağrılar artık çağrılmaz", "K-28")
{
    bsp_gpio_set_fault_callback(on_fault);
    bsp_gpio_set_alert_callback(on_alert);
    bsp_gpio_set_fault_callback(NULL);
    bsp_gpio_set_alert_callback(NULL);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_6);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_11);
    CHECK_EQ_INT(fault_calls + alert_calls, 0);
}

BMS_TEST(gpio_028, "T-BSP-GPIO-028", "Yeniden kayıt eski geri çağrının yerine geçer", "altyapı (kesme bildirimi)")
{
    bsp_gpio_set_fault_callback(on_fault);
    bsp_gpio_set_fault_callback(on_other_fault);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_6);
    CHECK_EQ_INT(fault_calls, 0);
    CHECK_EQ_INT(other_fault_calls, 1);
}

BMS_TEST(gpio_029, "T-BSP-GPIO-029", "PC6 kesmesi BSP içinde FET pinlerine dokunmaz, yalnız bildirir",
         "K-28, REQ-SYS-003")
{
    bsp_fet_on(FET_DSG);
    bsp_fet_on(FET_CHG);
    bsp_gpio_set_fault_callback(on_fault);
    HAL_GPIO_EXTI_Callback(GPIO_PIN_6);
    check_only_output(GPIOC, GPIO_PIN_7 | GPIO_PIN_8);
}
