#include "ringbuffer.h"
#include "rb_arch.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

static int rb_is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

static size_t rb_min(size_t a, size_t b)
{
    return a < b ? a : b;
}

static void rb_copy_in(struct ringbuffer *rb, const uint8_t *src, size_t len,
                       size_t offset)
{
    size_t pos = offset & rb->mask;
    size_t first = rb_min(len, rb->size - pos);

    memcpy(rb->data + pos, src, first);
    memcpy(rb->data, src + first, len - first);
}

static void rb_copy_out(const struct ringbuffer *rb, uint8_t *dst, size_t len,
                        size_t offset)
{
    size_t pos = offset & rb->mask;
    size_t first = rb_min(len, rb->size - pos);

    memcpy(dst, rb->data + pos, first);
    memcpy(dst + first, rb->data, len - first);
}

int rb_init(struct ringbuffer *rb, void *buffer, size_t size)
{
    if (rb == NULL || buffer == NULL || !rb_is_power_of_two(size))
        return -1;

    rb->data = buffer;
    rb->size = size;
    rb->mask = size - 1;
    rb->owns_data = 0;
    atomic_init(&rb->in, 0);
    atomic_init(&rb->out, 0);
    return 0;
}

int rb_alloc(struct ringbuffer *rb, size_t size)
{
    void *buffer;

    if (rb == NULL || !rb_is_power_of_two(size))
        return -1;

    buffer = malloc(size);
    if (buffer == NULL)
        return -1;

    if (rb_init(rb, buffer, size) != 0) {
        free(buffer);
        return -1;
    }

    rb->owns_data = 1;
    return 0;
}

void rb_free(struct ringbuffer *rb)
{
    if (rb == NULL)
        return;

    if (rb->owns_data)
        free(rb->data);
    rb->data = NULL;
    rb->size = 0;
    rb->mask = 0;
    rb->owns_data = 0;
    atomic_store_explicit(&rb->in, 0, memory_order_relaxed);
    atomic_store_explicit(&rb->out, 0, memory_order_relaxed);
}

size_t rb_len(const struct ringbuffer *rb)
{
    size_t in = atomic_load_explicit(&rb->in, memory_order_acquire);
    size_t out = atomic_load_explicit(&rb->out, memory_order_acquire);

    return in - out;
}

size_t rb_avail(const struct ringbuffer *rb)
{
    return rb->size - rb_len(rb);
}

size_t rb_capacity(const struct ringbuffer *rb)
{
    return rb == NULL ? 0 : rb->size;
}

int rb_is_empty(const struct ringbuffer *rb)
{
    return rb_len(rb) == 0;
}

int rb_is_full(const struct ringbuffer *rb)
{
    return rb_avail(rb) == 0;
}

size_t rb_in(struct ringbuffer *rb, const void *src, size_t len)
{
    size_t in;
    size_t out;

    if (rb == NULL || src == NULL || rb->data == NULL)
        return 0;

    in = atomic_load_explicit(&rb->in, memory_order_relaxed);
    out = atomic_load_explicit(&rb->out, memory_order_acquire);
    len = rb_min(len, rb->size - (in - out));

    rb_copy_in(rb, src, len, in);

    rb_smp_wmb();
    atomic_store_explicit(&rb->in, in + len, memory_order_release);
    return len;
}

size_t rb_out(struct ringbuffer *rb, void *dst, size_t len)
{
    size_t in;
    size_t out;

    if (rb == NULL || dst == NULL || rb->data == NULL)
        return 0;

    out = atomic_load_explicit(&rb->out, memory_order_relaxed);
    in = atomic_load_explicit(&rb->in, memory_order_acquire);
    len = rb_min(len, in - out);

    rb_smp_rmb();
    rb_copy_out(rb, dst, len, out);

    rb_smp_mb();
    atomic_store_explicit(&rb->out, out + len, memory_order_release);
    return len;
}

size_t rb_peek(const struct ringbuffer *rb, void *dst, size_t len)
{
    size_t in;
    size_t out;

    if (rb == NULL || dst == NULL || rb->data == NULL)
        return 0;

    out = atomic_load_explicit(&rb->out, memory_order_relaxed);
    in = atomic_load_explicit(&rb->in, memory_order_acquire);
    len = rb_min(len, in - out);

    rb_smp_rmb();
    rb_copy_out(rb, dst, len, out);
    return len;
}

size_t rb_skip(struct ringbuffer *rb, size_t len)
{
    size_t in;
    size_t out;

    if (rb == NULL || rb->data == NULL)
        return 0;

    out = atomic_load_explicit(&rb->out, memory_order_relaxed);
    in = atomic_load_explicit(&rb->in, memory_order_acquire);
    len = rb_min(len, in - out);

    rb_smp_mb();
    atomic_store_explicit(&rb->out, out + len, memory_order_release);
    return len;
}

void rb_reset(struct ringbuffer *rb)
{
    if (rb == NULL)
        return;

    atomic_store_explicit(&rb->out, 0, memory_order_relaxed);
    atomic_store_explicit(&rb->in, 0, memory_order_release);
}
