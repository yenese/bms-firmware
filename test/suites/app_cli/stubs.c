/** @file stubs.c
 *
 * @brief Stub gövdeleri. Her test ayrı süreçte koştuğu için durum her testte sıfırdan başlar.
 */

#include "stubs.h"
#include "balancing.h"
#include "statemachine.h"

stubs_t stubs;

bool statemachine_prechg_timed_out(void)
{
    return false;
}

bool statemachine_fault_waiting(void)
{
    return stubs.fault_waiting;
}

uint8_t statemachine_latch_reset_count(void)
{
    return 0U;
}

bool balancing_is_active(void)
{
    return false;
}

bool balancing_is_timed_out(void)
{
    return stubs.balancing_timed_out;
}

void balancing_set_enabled(bool enable)
{
    stubs.balancing_enabled = enable;
    stubs.balancing_set_count++;
}

void storage_request_reset(storage_reset_t reset)
{
    stubs.storage_last_request = reset;
    stubs.storage_request_count++;
}

void estimation_request_reset(void)
{
    stubs.estimation_reset_count++;
}
