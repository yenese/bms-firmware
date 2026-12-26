/** @file can_msg_hooked.c
 *
 * @brief Gerçek can_msg.c'yi, bsp_can_send yerine kancayı çağıracak şekilde derler. Kanca sahte BSP'ye iletir.
 */

#include "can_hook.h"

#define bsp_can_send hooked_can_send
#include "bms/app/comms/can_msg.c"
#undef bsp_can_send

int32_t can_free_slots = CAN_SLOTS_UNLIMITED;

bms_status_t hooked_can_send(const can_frame_t *frame)
{
    if (can_free_slots == 0)
    {
        return BMS_ERR_BUSY;
    }
    if (can_free_slots > 0)
    {
        can_free_slots--;
    }
    return bsp_can_send(frame);
}
