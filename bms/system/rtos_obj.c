/** @file rtos_obj.c
 *
 * @brief Statik FreeRTOS görev ve tek elemanlı kuyruk nesnelerinin gerçeklemesi.
 *
 * Modül yalnızca statik görev ve tek elemanlı kuyruk oluşturur; çalışma anı FreeRTOS çağrıları handle
 * üzerinden doğrudan yapılır.
 */

#include <stddef.h>

#include "rtos_obj.h"

bms_status_t rtos_task_create(rtos_task_t *self)
{
    if ((self == NULL) || (self->name == NULL) || (self->fn == NULL) ||
        (self->stack == NULL) || (self->stack_words == 0U))
    {
        return BMS_ERR_PARAM;
    }
    if (self->handle != NULL)
    {
        return BMS_ERR_STATE;
    }

    self->handle = xTaskCreateStatic(self->fn, self->name, self->stack_words, NULL,
                                     self->priority, self->stack, &self->tcb);
    if (self->handle == NULL)
    {
        return BMS_ERR_STATE;
    }
    return BMS_OK;
}

bms_status_t rtos_mailbox_init(rtos_mailbox_t *self)
{
    if ((self == NULL) || (self->storage == NULL) || (self->item_size == 0U))
    {
        return BMS_ERR_PARAM;
    }
    if (self->handle != NULL)
    {
        return BMS_ERR_STATE;
    }

    self->handle = xQueueCreateStatic(1U, self->item_size, self->storage, &self->buf);
    if (self->handle == NULL)
    {
        return BMS_ERR_STATE;
    }
    return BMS_OK;
}
