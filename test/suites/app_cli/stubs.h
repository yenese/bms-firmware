/** @file stubs.h
 *
 * @brief cli ve can_msg'nin çağırdığı statemachine, balancing, storage ve estimation stub'larının kontrol arayüzü.
 */

#ifndef STUBS_H
#define STUBS_H

#include <stdbool.h>
#include <stdint.h>

#include "storage.h"

typedef struct
{
    bool            fault_waiting;
    bool            balancing_timed_out;
    bool            balancing_enabled;
    uint32_t        balancing_set_count;
    uint32_t        storage_request_count;
    storage_reset_t storage_last_request;
    uint32_t        estimation_reset_count;
} stubs_t;

extern stubs_t stubs;

#endif /* STUBS_H */
