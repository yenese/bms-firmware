/** @file fake_bsp_flash.c
 *
 * @brief bsp_flash.h sahtesi: bellek dizisi. Silinmemiş yere yazma hata verir, güç kesilmesi benzetilebilir.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

#define FLASH_DW_SIZE 8U

fake_flash_t fake_flash;

void fake_flash_reset(void)
{
    memset(&fake_flash, 0, sizeof(fake_flash));
    memset(fake_flash.memory, 0xFF, sizeof(fake_flash.memory));
    fake_flash.write_budget_bytes = -1;
}

__attribute__((constructor)) static void fake_flash_reset_register(void)
{
    bms_test_add_reset(fake_flash_reset);
}

static bool range_ok(uint32_t offset, uint32_t len)
{
    return (len <= FAKE_FLASH_SIZE) && (offset <= (FAKE_FLASH_SIZE - len));
}

bms_status_t bsp_flash_init(void)
{
    if (fake_flash.init_status == BMS_OK)
    {
        fake_flash.initialized = true;
    }
    return fake_flash.init_status;
}

bms_status_t bsp_flash_erase(uint32_t page)
{
    if (!fake_flash.initialized)
    {
        return BMS_ERR_STATE;
    }
    if (page >= FAKE_FLASH_PAGE_COUNT)
    {
        return BMS_ERR_PARAM;
    }
    fake_flash.erase_calls++;
    if (fake_flash.erase_status != BMS_OK)
    {
        return fake_flash.erase_status;
    }
    if (fake_flash.write_budget_bytes == 0)
    {
        return BMS_ERR_COMM;
    }
    fake_flash.erase_count[page]++;
    memset(&fake_flash.memory[page * FAKE_FLASH_PAGE_SIZE], 0xFF, FAKE_FLASH_PAGE_SIZE);
    return BMS_OK;
}

bms_status_t bsp_flash_write(uint32_t offset, const uint8_t *data, uint32_t len)
{
    uint32_t i;
    uint32_t j;

    if (!fake_flash.initialized)
    {
        return BMS_ERR_STATE;
    }
    if ((data == NULL) || (len == 0U) || ((offset % FLASH_DW_SIZE) != 0U) || ((len % FLASH_DW_SIZE) != 0U) ||
        !range_ok(offset, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_flash.write_calls++;
    if (fake_flash.write_status != BMS_OK)
    {
        return fake_flash.write_status;
    }
    for (i = 0U; i < len; i += FLASH_DW_SIZE)
    {
        if (fake_flash.write_budget_bytes == 0)
        {
            return BMS_ERR_COMM;
        }
        for (j = 0U; j < FLASH_DW_SIZE; j++)
        {
            if (fake_flash.memory[offset + i + j] != 0xFFU)
            {
                fake_flash.unerased_write_count++;
                return BMS_ERR_COMM;
            }
        }
        memcpy(&fake_flash.memory[offset + i], &data[i], FLASH_DW_SIZE);
        if (fake_flash.write_budget_bytes > 0)
        {
            fake_flash.write_budget_bytes -= (fake_flash.write_budget_bytes >= (int32_t)FLASH_DW_SIZE)
                                                 ? (int32_t)FLASH_DW_SIZE
                                                 : fake_flash.write_budget_bytes;
        }
    }
    return BMS_OK;
}

bms_status_t bsp_flash_read(uint32_t offset, uint8_t *buffer, uint32_t len)
{
    if (!fake_flash.initialized)
    {
        return BMS_ERR_STATE;
    }
    if ((buffer == NULL) || (len == 0U) || !range_ok(offset, len))
    {
        return BMS_ERR_PARAM;
    }
    fake_flash.read_calls++;
    if (fake_flash.read_status != BMS_OK)
    {
        return fake_flash.read_status;
    }
    memcpy(buffer, &fake_flash.memory[offset], len);
    if ((fake_flash.read_fail_length != 0U) && (offset < (fake_flash.read_fail_offset + fake_flash.read_fail_length)) &&
        (fake_flash.read_fail_offset < (offset + len)))
    {
        return BMS_ERR_CRC;
    }
    return BMS_OK;
}

bool bsp_flash_nmi(void)
{
    fake_flash.nmi_count++;
    return fake_flash.nmi_result;
}
