#include "ringbuf.h"

void ringbuf_init(ringbuf_t *rb, uint8_t *storage, size_t capacity)
{
    rb->buf = storage;
    rb->mask = (uint32_t)capacity - 1u;
    rb->head = 0;
    rb->tail = 0;
}

bool ringbuf_put(ringbuf_t *rb, uint8_t byte)
{
    if (rb->head - rb->tail > rb->mask) {
        return false;
    }
    rb->buf[rb->head & rb->mask] = byte;
    rb->head++;
    return true;
}

bool ringbuf_get(ringbuf_t *rb, uint8_t *byte)
{
    if (rb->head == rb->tail) {
        return false;
    }
    *byte = rb->buf[rb->tail & rb->mask];
    rb->tail++;
    return true;
}

uint32_t ringbuf_count(const ringbuf_t *rb)
{
    return rb->head - rb->tail;
}
