/** @file stubs.h
 *
 * @brief can_msg'nin çağırdığı statemachine, balancing ve storage fonksiyonlarının stub kontrol arayüzü.
 */

#ifndef STUBS_H
#define STUBS_H

#include <stdbool.h>
#include <stdint.h>

#include "storage.h"

typedef struct
{
    bool            prechg_timed_out;
    bool            fault_waiting;
    uint8_t         latch_reset_count;
    bool            balancing_active;
    bool            balancing_enabled;
    uint32_t        balancing_set_count;
    uint32_t        storage_request_count;
    storage_reset_t storage_last_request;
} stubs_t;

extern stubs_t stubs;

#endif /* STUBS_H */
