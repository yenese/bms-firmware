/** @file bq76952_prot.h
 *
 * @brief BQ76952 yedek donanım koruma eşiklerini bms_limits.h'den türetir, yazar ve geri okuyarak doğrular.
 */

#ifndef BQ76952_PROT_H
#define BQ76952_PROT_H

#include "bq76952.h"

bms_status_t bq76952_prot_write(const bq76952_dev_t *self);

#endif /* BQ76952_PROT_H */
