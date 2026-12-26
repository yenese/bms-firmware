/** @file queue.h
 *
 * @brief Sahte FreeRTOS queue arayüzü.
 */

#ifndef FAKE_QUEUE_H
#define FAKE_QUEUE_H

#include "FreeRTOS.h"

QueueHandle_t xQueueCreateStatic(UBaseType_t length, UBaseType_t item_size, uint8_t *storage, StaticQueue_t *buffer);

#endif /* FAKE_QUEUE_H */
