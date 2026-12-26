/** @file fake_freertos.c
 *
 * @brief Sahte FreeRTOS gövdeleri.
 */

#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "bms_test.h"

fake_rtos_t fake_rtos;

static void fake_rtos_reset(void)
{
    memset(&fake_rtos, 0, sizeof(fake_rtos));
}

__attribute__((constructor)) static void fake_rtos_register(void)
{
    bms_test_add_reset(fake_rtos_reset);
}

SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t *buffer)
{
    fake_rtos.mutex_create_count++;
    return fake_rtos.create_fails ? NULL : (SemaphoreHandle_t)buffer;
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks)
{
    (void)semaphore;
    fake_rtos.take_count++;
    fake_rtos.last_take_ticks = ticks;
    return fake_rtos.take_fails ? pdFALSE : pdTRUE;
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t semaphore)
{
    (void)semaphore;
    fake_rtos.give_count++;
    return pdTRUE;
}

QueueHandle_t xQueueCreateStatic(UBaseType_t length, UBaseType_t item_size, uint8_t *storage, StaticQueue_t *buffer)
{
    (void)storage;
    fake_rtos.queue_create_count++;
    fake_rtos.last_queue_length = length;
    fake_rtos.last_queue_item_size = item_size;
    return fake_rtos.create_fails ? NULL : (QueueHandle_t)buffer;
}

TaskHandle_t xTaskCreateStatic(TaskFunction_t fn, const char *name, uint32_t stack_words, void *parameter,
                               UBaseType_t priority, StackType_t *stack, StaticTask_t *tcb)
{
    (void)fn;
    (void)parameter;
    (void)stack;
    fake_rtos.task_create_count++;
    fake_rtos.last_task_name = name;
    fake_rtos.last_task_stack_words = stack_words;
    fake_rtos.last_task_priority = priority;
    return fake_rtos.create_fails ? NULL : (TaskHandle_t)tcb;
}
