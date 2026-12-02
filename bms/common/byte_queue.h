/** @file byte_queue.h
 *
 * @brief Bayt halka tamponu: tek yazan, tek okuyan, kilitsiz.
 *
 * Kapasite QUEUE_SIZE - 1 bayttır; doluyken gelen bayt atılır. head yalnızca yazanın, tail yalnızca okuyanındır.
 */

#ifndef BYTE_QUEUE_H
#define BYTE_QUEUE_H

#include <stdint.h>

#define QUEUE_SIZE 256U

typedef struct
{
    volatile uint16_t head;
    volatile uint16_t tail;
    uint8_t           buffer[QUEUE_SIZE];
} queue_t;

void queue_init(queue_t *self);

uint16_t queue_write_data(queue_t *self, const uint8_t *data, uint16_t len);
uint16_t queue_read_data(queue_t *self, uint8_t *buffer, uint16_t len);

#endif /* BYTE_QUEUE_H */
