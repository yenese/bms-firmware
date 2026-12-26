/** @file test_bsp_uart.c
 *
 * @brief bsp_uart: alma kesmesinin kurulması, bloklayan gönderme, alma kuyruğu, taşma ve hata kesmesi
 * (sahte HAL ve gerçek byte_queue üzerinde).
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 28 (açılış mesajları), 51 (UART komutları).
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "bsp_uart.h"
#include "fake_hal.h"
#include "usart.h"

static void init_ok(void)
{
    CHECK_EQ_INT(bsp_uart_init(), BMS_OK);
}

static void receive(const char *text)
{
    while (*text != '\0')
    {
        fake_hal_uart_receive_byte((uint8_t)*text);
        text++;
    }
}

BMS_TEST(uart_001, "T-BSP-UART-001", "Başlatma ilk alma kesmesini kurar", "K-17")
{
    init_ok();
    CHECK_EQ_UINT(fake_hal.uart_rx_arm_count, 1U);
    CHECK_TRUE(fake_hal.uart_rx_target != NULL);
}

BMS_TEST(uart_002, "T-BSP-UART-002", "Alma kurulamazsa başlatma HAL hatasını döner", "REQ-SW-010, K-17")
{
    fake_hal.uart_rx_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_uart_init(), BMS_ERR_BUSY);
}

BMS_TEST(uart_003, "T-BSP-UART-003", "Gönderme baytları 100 ms zaman aşımıyla aynen iletir",
         "REQ-SW-003, K-17, KART_TESTLERI 28")
{
    const uint8_t data[4] = { 'a', 0U, 'b', 0xFFU };

    CHECK_EQ_INT(bsp_uart_write(data, 4U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.uart_tx_len, 4U);
    CHECK_EQ_UINT(fake_hal.uart_tx_timeout, 100U);
    CHECK_MEM_EQ(fake_hal.uart_tx, data, 4U);
}

BMS_TEST(uart_004, "T-BSP-UART-004", "NULL veri ve uzunluk 0 BMS_ERR_PARAM döner", "REQ-SW-010")
{
    const uint8_t byte = 1U;

    CHECK_EQ_INT(bsp_uart_write(NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_uart_write(&byte, 0U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.uart_tx_len, 0U);
}

BMS_TEST(uart_005, "T-BSP-UART-005", "Gönderme HAL hataları BMS durum koduna çevrilir", "REQ-SW-010")
{
    fake_hal.uart_tx_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_uart_write_str("x"), BMS_ERR_TIMEOUT);
    fake_hal.uart_tx_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_uart_write_str("x"), BMS_ERR_BUSY);
    fake_hal.uart_tx_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_uart_write_str("x"), BMS_ERR_COMM);
}

BMS_TEST(uart_006, "T-BSP-UART-006", "Metin gönderme sonlandırıcı sıfır hariç bütün karakterleri yollar", "K-17")
{
    CHECK_EQ_INT(bsp_uart_write_str("BMS acilis\r\n"), BMS_OK);
    CHECK_EQ_UINT(fake_hal.uart_tx_len, 12U);
    CHECK_STR_EQ((const char *)fake_hal.uart_tx, "BMS acilis\r\n");
}

BMS_TEST(uart_007, "T-BSP-UART-007", "NULL ve boş metin BMS_ERR_PARAM döner, hatta bir şey çıkmaz", "REQ-SW-010")
{
    CHECK_EQ_INT(bsp_uart_write_str(NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_uart_write_str(""), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.uart_tx_len, 0U);
}

BMS_TEST(uart_008, "T-BSP-UART-008", "65535 karakter gönderilir; 65536 karakter uzunluk taşmadan reddedilir",
         "REQ-SW-025")
{
    static char text[65537];

    memset(text, 'a', 65536U);
    CHECK_EQ_INT(bsp_uart_write_str(text), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.uart_tx_len, 0U);
    text[65535] = '\0';
    CHECK_EQ_INT(bsp_uart_write_str(text), BMS_OK);
}

BMS_TEST(uart_009, "T-BSP-UART-009", "Alınan baytlar sırayla okunur ve her bayttan sonra alma yeniden kurulur",
         "K-17, KART_TESTLERI 51")
{
    uint8_t buffer[8] = { 0U };

    init_ok();
    receive("dsg 1");
    CHECK_EQ_UINT(fake_hal.uart_rx_arm_count, 6U);
    CHECK_EQ_UINT(bsp_uart_read(buffer, 8U), 5U);
    CHECK_MEM_EQ(buffer, "dsg 1", 5U);
    CHECK_EQ_UINT(bsp_uart_read(buffer, 8U), 0U);
}

BMS_TEST(uart_010, "T-BSP-UART-010", "Kısmi okuma kalan baytları sonraki okumaya bırakır", "K-17")
{
    uint8_t buffer[4] = { 0U };

    init_ok();
    receive("abcdef");
    CHECK_EQ_UINT(bsp_uart_read(buffer, 4U), 4U);
    CHECK_MEM_EQ(buffer, "abcd", 4U);
    CHECK_EQ_UINT(bsp_uart_read(buffer, 4U), 2U);
    CHECK_MEM_EQ(buffer, "ef", 2U);
}

BMS_TEST(uart_011, "T-BSP-UART-011", "Veri yokken okuma beklemeden 0 döner; NULL ve 0 uzunluk 0 döner",
         "REQ-SW-010, K-17")
{
    uint8_t byte = 0U;

    init_ok();
    CHECK_EQ_UINT(bsp_uart_read(&byte, 1U), 0U);
    receive("z");
    CHECK_EQ_UINT(bsp_uart_read(NULL, 1U), 0U);
    CHECK_EQ_UINT(bsp_uart_read(&byte, 0U), 0U);
    CHECK_EQ_UINT(bsp_uart_read(&byte, 1U), 1U);
    CHECK_EQ_UINT(byte, 'z');
}

BMS_TEST(uart_012, "T-BSP-UART-012", "Kuyruk 255 baytta dolar; fazlası atılır, eskiler korunur, alma sürer",
         "REQ-SW-008, K-17")
{
    uint8_t buffer[300];
    uint32_t i;

    init_ok();
    for (i = 0U; i < 300U; i++)
    {
        fake_hal_uart_receive_byte((uint8_t)i);
    }
    CHECK_EQ_UINT(fake_hal.uart_rx_arm_count, 301U);
    CHECK_EQ_UINT(bsp_uart_read(buffer, 300U), 255U);
    CHECK_EQ_UINT(buffer[0], 0U);
    CHECK_EQ_UINT(buffer[254], 254U);
    receive("q");
    CHECK_EQ_UINT(bsp_uart_read(buffer, 300U), 1U);
    CHECK_EQ_UINT(buffer[0], 'q');
}

BMS_TEST(uart_013, "T-BSP-UART-013", "Yeniden başlatma bekleyen baytları siler", "K-17")
{
    uint8_t byte = 0U;

    init_ok();
    receive("abc");
    init_ok();
    CHECK_EQ_UINT(bsp_uart_read(&byte, 1U), 0U);
}

BMS_TEST(uart_014, "T-BSP-UART-014", "Hata kesmesi ORE/FE/NE/PE bayraklarını temizler ve almayı yeniden kurar",
         "REQ-SW-025, K-17")
{
    init_ok();
    HAL_UART_ErrorCallback(&huart1);
    CHECK_EQ_UINT(fake_hal.uart_clear_flags,
                  UART_CLEAR_OREF | UART_CLEAR_FEF | UART_CLEAR_NEF | UART_CLEAR_PEF);
    CHECK_EQ_UINT(fake_hal.uart_rx_arm_count, 2U);
}

BMS_TEST(uart_015, "T-BSP-UART-015", "Başka bir UART'ın alma ve hata kesmeleri yok sayılır", "REQ-SW-025")
{
    static UART_HandleTypeDef other;
    uint8_t byte = 0U;

    init_ok();
    HAL_UART_RxCpltCallback(&other);
    HAL_UART_ErrorCallback(&other);
    CHECK_EQ_UINT(fake_hal.uart_rx_arm_count, 1U);
    CHECK_EQ_UINT(fake_hal.uart_clear_flags, 0U);
    CHECK_EQ_UINT(bsp_uart_read(&byte, 1U), 0U);
}

BMS_TEST(uart_016, "T-BSP-UART-016", "Kesmede yeniden kurma başarısız olsa da alınan bayt kuyrukta kalır",
         "REQ-SW-025")
{
    uint8_t byte = 0U;

    init_ok();
    fake_hal.uart_rx_status = HAL_ERROR;
    receive("k");
    CHECK_EQ_UINT(bsp_uart_read(&byte, 1U), 1U);
    CHECK_EQ_UINT(byte, 'k');
}
