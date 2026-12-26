/** @file task.h
 *
 * @brief Sahte FreeRTOS task arayüzü.
 */

#ifndef FAKE_TASK_H
#define FAKE_TASK_H

#include "FreeRTOS.h"

TaskHandle_t xTaskCreateStatic(TaskFunction_t fn, const char *name, uint32_t stack_words, void *parameter,
                               UBaseType_t priority, StackType_t *stack, StaticTask_t *tcb);

#endif /* FAKE_TASK_H */
