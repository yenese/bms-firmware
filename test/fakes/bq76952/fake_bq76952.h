/** @file fake_bq76952.h
 *
 * @brief Sahte bsp_i2c'ye bağlanan küçük BQ76952 emülatörü (SLUUBY2B davranışı).
 *
 * Her testten önce (süit kurulumundan da önce) fabrika durumuna döner ve I2C hattına kendiliğinden bağlanır: CRC kapalı, Comm Type 0,
 * DA Configuration 0x05 (cV, 1 mA), hücreler 3300 mV, sıcaklıklar 25,0 °C, güvenlik bayrakları boş.
 * Alanlar fiziksel birimdedir (mV, mA, 0,1 °C); register kodlaması okuma anında DA Configuration'a göre yapılır,
 * yani DA ayarını yazmayan sürücü yanlış ölçekte okur.
 *
 * Comm Type yazımı hemen etkili olmaz; SWAP_COMM_MODE() ile (crc_applies_on_cfg_exit true ise CONFIG_UPDATE
 * çıkışında da) CRC açılır. PC12 darbesi (bsp_bq_reset_pulse) ve RESET() subcommand'ı veri belleğini ve
 * haberleşme kipini açılış haline döndürür.
 */

#ifndef FAKE_BQ76952_H
#define FAKE_BQ76952_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_status.h"
#include "bq76952_regs.h"

#define FAKE_BQ_CELL_COUNT      16U
#define FAKE_BQ_DM_BASE         0x9100U
#define FAKE_BQ_DM_SIZE         0x0300U
#define FAKE_BQ_DM_LOG_SIZE     128U
#define FAKE_BQ_SUBCMD_LOG_SIZE 1024U

typedef enum
{
    FAKE_BQ_TEMP_INT,
    FAKE_BQ_TEMP_TS1,
    FAKE_BQ_TEMP_TS2,
    FAKE_BQ_TEMP_TS3,
    FAKE_BQ_TEMP_COUNT
} fake_bq_temp_t;

typedef struct
{
    uint16_t address;
    uint8_t  length;
    uint8_t  data[32];
    bool     in_cfgupdate;
} fake_bq_dm_write_t;

typedef struct
{
    int16_t  cell_mv[FAKE_BQ_CELL_COUNT];
    int32_t  stack_mv;
    int32_t  pack_mv;
    int32_t  ld_mv;
    int32_t  current_ma;
    int32_t  current_avg_ma;
    int16_t  temp_dc[FAKE_BQ_TEMP_COUNT];

    uint8_t  safety_alert_a;
    uint8_t  safety_status_a;
    uint8_t  safety_alert_b;
    uint8_t  safety_status_b;
    uint8_t  safety_alert_c;
    uint8_t  safety_status_c;
    uint8_t  pf[8];

    uint16_t alarm_status;
    uint16_t battery_status_extra;
    uint8_t  fet_status;
    int32_t  passq_userah;
    uint32_t passq_fraction;
    uint32_t passq_time_s;
    uint16_t device_number;

    bool     crc_active;
    bool     power_on_crc;
    bool     crc_applies_on_cfg_exit;
    bool     cfgupdate;
    bool     por;
    bool     ignore_cfg_enter;
    bool     ignore_cfg_exit;
    bool     ignore_swap;
    bool     no_subcmd_echo;
    uint32_t subcmd_busy_reads;

    bms_status_t fail_status;
    uint32_t     fail_count;
    int32_t      fail_after;
    bool         stuck;
    bool         stuck_clears_on_i2c_reset;
    bool         stuck_clears_on_bq_reset;
    uint32_t     corrupt_read_crc_count;
    uint32_t     corrupt_checksum_count;
    uint16_t     corrupt_dm_address;
    int16_t      reg_override[128];

    uint32_t transaction_count;
    uint32_t write_count;
    uint32_t read_count;
    uint32_t nack_count;
    uint32_t bad_write_crc_count;
    uint32_t bad_checksum_count;
    uint32_t i2c_reset_count;
    uint32_t chip_reset_count;
    uint32_t alarm_clear_count;
    uint16_t last_alarm_clear;

    uint16_t           subcmd_log[FAKE_BQ_SUBCMD_LOG_SIZE];
    uint32_t           subcmd_count;
    fake_bq_dm_write_t dm_log[FAKE_BQ_DM_LOG_SIZE];
    uint32_t           dm_write_count;
    uint32_t           dm_writes_outside_cfgupdate;

    uint8_t  dm[FAKE_BQ_DM_SIZE];
    uint16_t subcmd;
    uint32_t busy_left;
    uint8_t  buffer[32];
    uint8_t  buffer_length;
    uint8_t  checksum;
    uint8_t  length_reg;
} fake_bq_t;

extern fake_bq_t fake_bq;

void     fake_bq_reset(void);
void     fake_bq_chip_reset(void);
void     fake_bq_set_all_cells(int16_t mv);
void     fake_bq_set_board_cells(const uint16_t mv[8]);
void     fake_bq_set_all_temps(int16_t deci_degc);
uint8_t  fake_bq_dm_u8(uint16_t address);
uint16_t fake_bq_dm_u16(uint16_t address);
float    fake_bq_dm_f32(uint16_t address);
void     fake_bq_dm_set(uint16_t address, const uint8_t *data, uint8_t length);
uint32_t fake_bq_subcmd_seen(uint16_t subcmd);

#endif /* FAKE_BQ76952_H */
