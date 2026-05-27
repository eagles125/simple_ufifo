#ifndef RINGBUFFER_H
#define RINGBUFFER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ringbuffer {
    uint8_t *data;
    size_t size;
    size_t mask;
    int owns_data;
    _Atomic size_t in;
    _Atomic size_t out;
};

int rb_init(struct ringbuffer *rb, void *buffer, size_t size);
int rb_alloc(struct ringbuffer *rb, size_t size);
void rb_free(struct ringbuffer *rb);

size_t rb_len(const struct ringbuffer *rb);
size_t rb_avail(const struct ringbuffer *rb);
size_t rb_capacity(const struct ringbuffer *rb);
int rb_is_empty(const struct ringbuffer *rb);
int rb_is_full(const struct ringbuffer *rb);
size_t rb_in(struct ringbuffer *rb, const void *src, size_t len);
size_t rb_out(struct ringbuffer *rb, void *dst, size_t len);
size_t rb_peek(const struct ringbuffer *rb, void *dst, size_t len);
size_t rb_skip(struct ringbuffer *rb, size_t len);

void rb_reset(struct ringbuffer *rb);

#ifdef __cplusplus
}
#endif

#endif
