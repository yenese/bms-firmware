/** @file bq_spy.h
 *
 * @brief Sahte BQ76952 ile sahte bsp_i2c arasına giren kayıt ve arıza enjeksiyon katmanı; ortak yardımcılar.
 */

#ifndef BQ_SPY_H
#define BQ_SPY_H

#include <stdbool.h>
#include <stdint.h>

#include "bq76952.h"

#define SPY_LOG_SIZE  4096U
#define SPY_DATA_SIZE 72U

typedef struct
{
    char         op;
    uint8_t      reg;
    uint16_t     len;
    bool         chip_crc;
    bool         chip_cfgupdate;
    uint8_t      data[SPY_DATA_SIZE];
} spy_event_t;

typedef struct
{
    spy_event_t  log[SPY_LOG_SIZE];
    uint32_t     count;
    bms_status_t (*inject)(const spy_event_t *event);
    void         (*after_read)(uint8_t reg, uint8_t *rx, uint16_t len);
    void         (*mutate_write)(uint8_t reg, uint8_t *tx, uint16_t len);
} spy_t;

extern spy_t spy;

void     spy_install(void);
void     spy_clear(void);
int32_t  spy_find_subcmd(uint16_t subcmd, uint32_t from);
uint32_t spy_count_reads(uint8_t reg, uint32_t from);

uint8_t  ref_crc8(const uint8_t *data, uint32_t len);

void     dev_plain(bq76952_dev_t *dev);
void     dev_ready(bq76952_dev_t *dev);

#endif /* BQ_SPY_H */
