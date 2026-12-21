#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *buf;
    uint32_t mask;         /* capacity - 1; capacity must be a power of two */
    uint32_t head;
    uint32_t tail;
} ringbuf_t;

void ringbuf_init(ringbuf_t *rb, uint8_t *storage, size_t capacity);
bool ringbuf_put(ringbuf_t *rb, uint8_t byte);   /* false when full */
bool ringbuf_get(ringbuf_t *rb, uint8_t *byte);  /* false when empty */
uint32_t ringbuf_count(const ringbuf_t *rb);
