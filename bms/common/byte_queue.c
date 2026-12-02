/** @file byte_queue.c
 *
 * @brief Bayt halka tamponu.
 */

#include <stddef.h>

#include "byte_queue.h"

#define QUEUE_CAPACITY (QUEUE_SIZE - 1U)

static uint16_t next_index(uint16_t index)
{
    return (uint16_t)(((uint32_t)index + 1U) % QUEUE_SIZE);
}

void queue_init(queue_t *self)
{
    if (NULL != self)
    {
        self->head = 0U;
        self->tail = 0U;
    }
}

uint16_t queue_write_data(queue_t *self, const uint8_t *data, uint16_t len)
{
    uint16_t count = 0U;

    if ((NULL == self) || (NULL == data))
    {
        return 0U;
    }

    while ((count < len) && (count < QUEUE_CAPACITY))
    {
        uint16_t head = self->head;
        uint16_t next = next_index(head);

        if (next == self->tail)
        {
            break;
        }
        self->buffer[head] = data[count];
        self->head = next;
        count++;
    }
    return count;
}

uint16_t queue_read_data(queue_t *self, uint8_t *buffer, uint16_t len)
{
    uint16_t count = 0U;

    if ((NULL == self) || (NULL == buffer))
    {
        return 0U;
    }

    while ((count < len) && (count < QUEUE_CAPACITY))
    {
        uint16_t tail = self->tail;

        if (tail == self->head)
        {
            break;
        }
        buffer[count] = self->buffer[tail];
        self->tail = next_index(tail);
        count++;
    }
    return count;
}
