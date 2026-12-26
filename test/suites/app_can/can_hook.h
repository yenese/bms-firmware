/** @file can_hook.h
 *
 * @brief can_msg.c'nin gönderme çağrısına takılan kanca: sınırlı sayıda boş gönderme yuvası benzetir.
 */

#ifndef CAN_HOOK_H
#define CAN_HOOK_H

#include <stdint.h>

#include "bsp_can.h"

#define CAN_SLOTS_UNLIMITED (-1)

extern int32_t can_free_slots;

bms_status_t hooked_can_send(const can_frame_t *frame);

#endif /* CAN_HOOK_H */
