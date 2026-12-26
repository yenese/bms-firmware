/** @file semphr.h
 *
 * @brief Sahte FreeRTOS semphr arayüzü.
 */

#ifndef FAKE_SEMPHR_H
#define FAKE_SEMPHR_H

#include "FreeRTOS.h"

SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t *buffer);
BaseType_t        xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks);
BaseType_t        xSemaphoreGive(SemaphoreHandle_t semaphore);

#endif /* FAKE_SEMPHR_H */
