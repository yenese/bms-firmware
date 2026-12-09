/** @file pack_cells.h
 *
 * @brief Paylaşılan 8 hücre nesne tablosu: statik mutex korumalı okuma ve güncelleme.
 *
 * `_all` fonksiyonları 8 hücrenin hepsine, `_by_id` fonksiyonları ID'si verilen tek hücreye erişir; ID tabloda
 * aranır, yoksa BMS_ERR_PARAM döner. Hücre ID'leri (0xC1-0xC8) ve BQ giriş eşlemesi board.h'taki listelerden açılışta
 * kurulur. Her erişim yalnızca kopyalama süresince mutex'i tutar ve en fazla PACK_CELLS_LOCK_TIMEOUT_MS bekler (dolarsa
 * BMS_ERR_TIMEOUT). Gerilim yazımı ölçüm zamanını ve geçerlilik bayrağını da taşır; okuyan bunlara bakar. App katmanı bu
 * modülü doğrudan görmez.
 */

#ifndef PACK_CELLS_H
#define PACK_CELLS_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_status.h"
#include "bms_types.h"

bms_status_t pack_cells_init(void);

bms_status_t pack_cells_read_all(bms_cell_t out[BMS_CELLS_IN_SERIES]);
bms_status_t pack_cells_read_by_id(uint8_t id, bms_cell_t *out);

bms_status_t pack_cells_write_voltages_all(const bms_cell_mv_t mv[BMS_CELLS_IN_SERIES], bms_time_ms_t time_ms,
                                           bool valid);
bms_status_t pack_cells_write_voltage_by_id(uint8_t id, bms_cell_mv_t mv, bms_time_ms_t time_ms, bool valid);

bms_status_t pack_cells_write_est_all(const bms_soc_t soc[BMS_CELLS_IN_SERIES],
                                      const bms_soh_t soh[BMS_CELLS_IN_SERIES]);
bms_status_t pack_cells_write_est_by_id(uint8_t id, bms_soc_t soc, bms_soh_t soh);

#endif /* PACK_CELLS_H */
