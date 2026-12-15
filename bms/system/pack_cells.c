/** @file pack_cells.c
 *
 * @brief Paylaşılan 8 hücre nesne tablosunun statik FreeRTOS mutex ile gerçeklemesi.
 *
 * `_all` fonksiyonları 8 hücrenin hepsine, `_by_id` fonksiyonları ID'si verilen tek hücreye erişir; ID tabloda
 * aranır, yoksa BMS_ERR_PARAM döner. ID'ler board.h'taki BOARD_CELL_IDS listesinden (0xC1-0xC8) gelir. Mutex sonlu süre
 * beklenir (PACK_CELLS_LOCK_TIMEOUT_MS), dolarsa BMS_ERR_TIMEOUT döner.
 * Gerilimle birlikte ölçüm zamanı ve geçerlilik bayrağı yazılır; son iyi gerilim saklanmaz.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "FreeRTOS.h"
#include "semphr.h"

#include "board.h"
#include "pack_cells.h"

#define PACK_CELLS_LOCK_TIMEOUT_MS 2U

static bms_cell_t cells[BMS_CELLS_IN_SERIES];
static StaticSemaphore_t cells_mutex_buf;
static SemaphoreHandle_t cells_mutex;

static bool find_cell_index(uint8_t id, uint8_t *index)
{
    uint8_t i;

    for (i = 0U; i < BMS_CELLS_IN_SERIES; i++)
    {
        if (cells[i].id == id)
        {
            *index = i;
            return true;
        }
    }

    return false;
}

bms_status_t pack_cells_init(void)
{
    static const uint8_t ids[BMS_CELLS_IN_SERIES] = BOARD_CELL_IDS;
    static const uint8_t inputs[BMS_CELLS_IN_SERIES] = BOARD_AFE_CELL_INPUTS;
    uint8_t i;

    if (cells_mutex != NULL)
    {
        return BMS_ERR_STATE;
    }

    cells_mutex = xSemaphoreCreateMutexStatic(&cells_mutex_buf);
    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }

    for (i = 0U; i < BMS_CELLS_IN_SERIES; i++)
    {
        cells[i].id = ids[i];
        cells[i].afe_input = inputs[i];
        cells[i].voltage_mv = 0U;
        cells[i].voltage_time_ms = 0U;
        cells[i].voltage_valid = false;
        cells[i].soc = 0.0f;
        cells[i].soh = 0.0f;
    }

    return BMS_OK;
}

bms_status_t pack_cells_read_all(bms_cell_t out[BMS_CELLS_IN_SERIES])
{
    if (out == NULL)
    {
        return BMS_ERR_PARAM;
    }

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    (void)memcpy(out, cells, sizeof(cells));
    (void)xSemaphoreGive(cells_mutex);

    return BMS_OK;
}

bms_status_t pack_cells_write_voltages_all(const bms_cell_mv_t mv[BMS_CELLS_IN_SERIES], bms_time_ms_t time_ms,
                                           bool valid)
{
    uint8_t i;

    if (mv == NULL)
    {
        return BMS_ERR_PARAM;
    }

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    for (i = 0U; i < BMS_CELLS_IN_SERIES; i++)
    {
        cells[i].voltage_mv = mv[i];
        cells[i].voltage_time_ms = time_ms;
        cells[i].voltage_valid = valid;
    }
    (void)xSemaphoreGive(cells_mutex);

    return BMS_OK;
}

bms_status_t pack_cells_write_est_all(const bms_soc_t soc[BMS_CELLS_IN_SERIES],
                                      const bms_soh_t soh[BMS_CELLS_IN_SERIES])
{
    uint8_t i;

    if ((soc == NULL) || (soh == NULL))
    {
        return BMS_ERR_PARAM;
    }

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    for (i = 0U; i < BMS_CELLS_IN_SERIES; i++)
    {
        cells[i].soc = soc[i];
        cells[i].soh = soh[i];
    }
    (void)xSemaphoreGive(cells_mutex);

    return BMS_OK;
}

bms_status_t pack_cells_read_by_id(uint8_t id, bms_cell_t *out)
{
    uint8_t index;

    if (out == NULL)
    {
        return BMS_ERR_PARAM;
    }

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    if (!find_cell_index(id, &index))
    {
        (void)xSemaphoreGive(cells_mutex);
        return BMS_ERR_PARAM;
    }

    *out = cells[index];
    (void)xSemaphoreGive(cells_mutex);
    return BMS_OK;
}

bms_status_t pack_cells_write_voltage_by_id(uint8_t id, bms_cell_mv_t mv, bms_time_ms_t time_ms, bool valid)
{
    uint8_t index;

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    if (!find_cell_index(id, &index))
    {
        (void)xSemaphoreGive(cells_mutex);
        return BMS_ERR_PARAM;
    }

    cells[index].voltage_mv = mv;
    cells[index].voltage_time_ms = time_ms;
    cells[index].voltage_valid = valid;
    (void)xSemaphoreGive(cells_mutex);
    return BMS_OK;
}

bms_status_t pack_cells_write_est_by_id(uint8_t id, bms_soc_t soc, bms_soh_t soh)
{
    uint8_t index;

    if (cells_mutex == NULL)
    {
        return BMS_ERR_STATE;
    }
    if (xSemaphoreTake(cells_mutex, pdMS_TO_TICKS(PACK_CELLS_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return BMS_ERR_TIMEOUT;
    }

    if (!find_cell_index(id, &index))
    {
        (void)xSemaphoreGive(cells_mutex);
        return BMS_ERR_PARAM;
    }

    cells[index].soc = soc;
    cells[index].soh = soh;
    (void)xSemaphoreGive(cells_mutex);
    return BMS_OK;
}
