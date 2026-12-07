/** @file rtos_obj.h
 *
 * @brief Statik FreeRTOS görev ve tek elemanlı veri kutusu (mailbox) nesneleri.
 *
 * Modül yalnızca statik görev ve tek elemanlı kuyruk oluşturur; çalışma anı FreeRTOS çağrıları handle
 * üzerinden doğrudan yapılır.
 */

#ifndef RTOS_OBJ_H
#define RTOS_OBJ_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "bms_status.h"

typedef struct
{
    const char     *name;
    TaskFunction_t  fn;
    UBaseType_t     priority;
    uint32_t        stack_words;
    StackType_t    *stack;
    StaticTask_t    tcb;
    TaskHandle_t    handle;
} rtos_task_t;

typedef struct
{
    uint8_t       *storage;
    uint32_t       item_size;
    StaticQueue_t  buf;
    QueueHandle_t  handle;
} rtos_mailbox_t;

bms_status_t rtos_task_create(rtos_task_t *self);

bms_status_t rtos_mailbox_init(rtos_mailbox_t *self);

#endif /* RTOS_OBJ_H */
