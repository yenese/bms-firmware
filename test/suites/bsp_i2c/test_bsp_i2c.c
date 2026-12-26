/** @file test_bsp_i2c.c
 *
 * @brief bsp_i2c: dört okuma/yazma fonksiyonu, parametre denetimi, HAL hata dönüşleri ve birimin yazılımla
 * sıfırlanması (sahte HAL üzerinde).
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 54 (I2C hızı ve kararlılığı), 73 (takılan BQ kurtarma).
 */

#include <stddef.h>

#include "bms_test.h"
#include "bsp_i2c.h"

static const bsp_i2c_dev_t afe = { &hi2c1, 0x08U, 10U };

static void check_no_bus_traffic(void)
{
    CHECK_EQ_UINT(fake_hal.i2c_count, 0U);
}

BMS_TEST(i2c_001, "T-BSP-I2C-001", "Yazma: 7 bit adres sola kaydırılır, veri ve zaman aşımı aynen iletilir",
         "REQ-SW-003, K-10, KART_TESTLERI 54")
{
    const uint8_t data[3] = { 0x3EU, 0x01U, 0x02U };

    CHECK_EQ_INT(bsp_i2c_write(&afe, data, 3U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.i2c_last_op, FAKE_HAL_I2C_TRANSMIT);
    CHECK_EQ_UINT(fake_hal.i2c_address, 0x10U);
    CHECK_EQ_UINT(fake_hal.i2c_size, 3U);
    CHECK_EQ_UINT(fake_hal.i2c_timeout, 10U);
    CHECK_MEM_EQ(fake_hal.i2c_tx, data, 3U);
}

BMS_TEST(i2c_002, "T-BSP-I2C-002", "Okuma: alınan baytlar tampona yazılır", "K-10")
{
    uint8_t rx[2] = { 0U };

    fake_hal.i2c_rx[0] = 0xA5U;
    fake_hal.i2c_rx[1] = 0x5AU;
    CHECK_EQ_INT(bsp_i2c_read(&afe, rx, 2U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.i2c_last_op, FAKE_HAL_I2C_RECEIVE);
    CHECK_EQ_UINT(fake_hal.i2c_address, 0x10U);
    CHECK_EQ_UINT(rx[0], 0xA5U);
    CHECK_EQ_UINT(rx[1], 0x5AU);
}

BMS_TEST(i2c_003, "T-BSP-I2C-003", "Yazmaç okuma: yazmaç adresi ve uzunluk doğru iletilir", "K-10")
{
    uint8_t rx[2] = { 0U };

    fake_hal.i2c_rx[0] = 0x34U;
    CHECK_EQ_INT(bsp_i2c_read_reg(&afe, 0x14U, rx, 2U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.i2c_last_op, FAKE_HAL_I2C_MEM_READ);
    CHECK_EQ_UINT(fake_hal.i2c_address, 0x10U);
    CHECK_EQ_UINT(fake_hal.i2c_mem_address, 0x14U);
    CHECK_EQ_UINT(fake_hal.i2c_size, 2U);
    CHECK_EQ_UINT(fake_hal.i2c_timeout, 10U);
    CHECK_EQ_UINT(rx[0], 0x34U);
}

BMS_TEST(i2c_004, "T-BSP-I2C-004", "Yazmaç yazma: yazmaç adresi ve veri doğru iletilir", "K-10")
{
    const uint8_t data[2] = { 0x92U, 0x34U };

    CHECK_EQ_INT(bsp_i2c_write_reg(&afe, 0x3EU, data, 2U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.i2c_last_op, FAKE_HAL_I2C_MEM_WRITE);
    CHECK_EQ_UINT(fake_hal.i2c_mem_address, 0x3EU);
    CHECK_EQ_UINT(fake_hal.i2c_size, 2U);
    CHECK_MEM_EQ(fake_hal.i2c_tx, data, 2U);
}

BMS_TEST(i2c_005, "T-BSP-I2C-005", "En büyük 7 bit adres (0x7F) 0xFE olarak gönderilir", "REQ-SW-012")
{
    const bsp_i2c_dev_t dev = { &hi2c1, 0x7FU, 10U };
    uint8_t byte = 0U;

    CHECK_EQ_INT(bsp_i2c_read(&dev, &byte, 1U), BMS_OK);
    CHECK_EQ_UINT(fake_hal.i2c_address, 0xFEU);
}

BMS_TEST(i2c_006, "T-BSP-I2C-006", "NULL nesne dört fonksiyonda da BMS_ERR_PARAM döner, hatta işlem olmaz",
         "REQ-SW-010")
{
    uint8_t byte = 0U;

    CHECK_EQ_INT(bsp_i2c_write(NULL, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read(NULL, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read_reg(NULL, 0U, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_write_reg(NULL, 0U, &byte, 1U), BMS_ERR_PARAM);
    check_no_bus_traffic();
}

BMS_TEST(i2c_007, "T-BSP-I2C-007", "NULL HAL tutamacı dört fonksiyonda da BMS_ERR_PARAM döner", "REQ-SW-010")
{
    const bsp_i2c_dev_t dev = { NULL, 0x08U, 10U };
    uint8_t byte = 0U;

    CHECK_EQ_INT(bsp_i2c_write(&dev, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read(&dev, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read_reg(&dev, 0U, &byte, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_write_reg(&dev, 0U, &byte, 1U), BMS_ERR_PARAM);
    check_no_bus_traffic();
}

BMS_TEST(i2c_008, "T-BSP-I2C-008", "NULL tampon dört fonksiyonda da BMS_ERR_PARAM döner", "REQ-SW-010")
{
    CHECK_EQ_INT(bsp_i2c_write(&afe, NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read(&afe, NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read_reg(&afe, 0U, NULL, 1U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_write_reg(&afe, 0U, NULL, 1U), BMS_ERR_PARAM);
    check_no_bus_traffic();
}

BMS_TEST(i2c_009, "T-BSP-I2C-009", "Uzunluk 0 dört fonksiyonda da BMS_ERR_PARAM döner", "REQ-SW-010")
{
    uint8_t byte = 0U;

    CHECK_EQ_INT(bsp_i2c_write(&afe, &byte, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read(&afe, &byte, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_read_reg(&afe, 0U, &byte, 0U), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_i2c_write_reg(&afe, 0U, &byte, 0U), BMS_ERR_PARAM);
    check_no_bus_traffic();
}

static void check_mapping(HAL_StatusTypeDef hal, bms_status_t expected)
{
    uint8_t byte = 0U;

    fake_hal.i2c_status = hal;
    CHECK_EQ_INT(bsp_i2c_write(&afe, &byte, 1U), expected);
    CHECK_EQ_INT(bsp_i2c_read(&afe, &byte, 1U), expected);
    CHECK_EQ_INT(bsp_i2c_read_reg(&afe, 0U, &byte, 1U), expected);
    CHECK_EQ_INT(bsp_i2c_write_reg(&afe, 0U, &byte, 1U), expected);
    CHECK_EQ_UINT(fake_hal.i2c_count, 4U);
}

BMS_TEST(i2c_010, "T-BSP-I2C-010", "HAL_ERROR (NACK) BMS_ERR_COMM döner, BSP tekrar denemez",
         "REQ-SW-017, REQ-SW-025")
{
    check_mapping(HAL_ERROR, BMS_ERR_COMM);
}

BMS_TEST(i2c_011, "T-BSP-I2C-011", "HAL_BUSY (takılı hat) BMS_ERR_BUSY döner",
         "REQ-SW-017, REQ-SW-025, KART_TESTLERI 73")
{
    check_mapping(HAL_BUSY, BMS_ERR_BUSY);
}

BMS_TEST(i2c_012, "T-BSP-I2C-012", "HAL_TIMEOUT BMS_ERR_TIMEOUT döner", "REQ-SW-003, REQ-SW-017")
{
    check_mapping(HAL_TIMEOUT, BMS_ERR_TIMEOUT);
}

BMS_TEST(i2c_013, "T-BSP-I2C-013", "Sıfırlama PE'yi kapatıp açar, diğer CR1 ayarlarını korur",
         "K-28, REQ-SW-025, KART_TESTLERI 73")
{
    hi2c1.Instance->CR1 = I2C_CR1_PE | (1UL << 4);
    bsp_i2c_reset(&afe);
    CHECK_EQ_UINT(fake_hal.i2c_disable_count, 1U);
    CHECK_EQ_UINT(fake_hal.i2c_enable_count, 1U);
    CHECK_EQ_UINT(hi2c1.Instance->CR1, I2C_CR1_PE | (1UL << 4));
    check_no_bus_traffic();
}

BMS_TEST(i2c_014, "T-BSP-I2C-014", "NULL nesne ya da NULL tutamaçla sıfırlama hiçbir şey yapmaz", "REQ-SW-010")
{
    const bsp_i2c_dev_t dev = { NULL, 0x08U, 10U };

    bsp_i2c_reset(NULL);
    bsp_i2c_reset(&dev);
    CHECK_EQ_UINT(fake_hal.i2c_disable_count, 0U);
    CHECK_EQ_UINT(fake_hal.i2c_enable_count, 0U);
}
