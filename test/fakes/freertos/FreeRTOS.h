/** @file FreeRTOS.h
 *
 * @brief pack_cells.c ve rtos_obj.c'yi host'ta derlemek için sahte FreeRTOS tipleri ve test kontrolü.
 *
 * Görev zamanlaması yoktur. `fake_rtos` ile mutex alma ve nesne oluşturma hataları benzetilir, çağrılar sayılır.
 */

#ifndef FAKE_FREERTOS_H
#define FAKE_FREERTOS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef long          BaseType_t;
typedef unsigned long UBaseType_t;
typedef uint32_t      TickType_t;
typedef uint32_t      StackType_t;

typedef struct
{
    uint32_t unused;
} StaticTask_t;

typedef struct
{
    uint32_t unused;
} StaticQueue_t;

typedef StaticQueue_t StaticSemaphore_t;
typedef void         *TaskHandle_t;
typedef void         *QueueHandle_t;
typedef void         *SemaphoreHandle_t;
typedef void        (*TaskFunction_t)(void *);

#define pdFALSE           ((BaseType_t)0)
#define pdTRUE            ((BaseType_t)1)
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))

typedef struct
{
    bool        create_fails;
    bool        take_fails;
    uint32_t    mutex_create_count;
    uint32_t    take_count;
    uint32_t    give_count;
    TickType_t  last_take_ticks;
    uint32_t    task_create_count;
    const char *last_task_name;
    uint32_t    last_task_stack_words;
    UBaseType_t last_task_priority;
    uint32_t    queue_create_count;
    UBaseType_t last_queue_length;
    UBaseType_t last_queue_item_size;
} fake_rtos_t;

extern fake_rtos_t fake_rtos;

#endif /* FAKE_FREERTOS_H */
