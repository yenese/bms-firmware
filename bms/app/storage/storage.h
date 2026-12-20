/** @file storage.h
 *
 * @brief İç flash üzerinde "en son kayıt" deposu; kaydın içeriğini bilmez.
 */

#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>

#include "bms_status.h"

#define STORAGE_DATA_MAX 500U

bms_status_t storage_init(void);
bms_status_t storage_write(const void *data, uint16_t len);
bms_status_t storage_read(void *data, uint16_t len);

#endif /* STORAGE_H */
