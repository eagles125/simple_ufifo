#include "ringbuffer.h"

#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <sched.h>
#include <stdatomic.h>
#include <string.h>

enum {
    TOTAL = 20000,
    PRODUCERS = 4,
    CONSUMERS = 4,
    ITEMS_PER_PRODUCER = TOTAL / PRODUCERS,
    RB_SIZE = 1024
};

static struct ringbuffer rb;
static uint8_t storage[RB_SIZE];
static pthread_mutex_t producer_lock;
static pthread_mutex_t consumer_lock;
static atomic_uint consumed_count;
static atomic_uint seen[TOTAL + 1];

static void reset_state(void)
{
    assert(rb_init(&rb, storage, sizeof(storage)) == 0);
    pthread_mutex_init(&producer_lock, NULL);
    pthread_mutex_init(&consumer_lock, NULL);
    atomic_store(&consumed_count, 0);
    memset(seen, 0, sizeof(seen));
}

static void destroy_state(void)
{
    pthread_mutex_destroy(&producer_lock);
    pthread_mutex_destroy(&consumer_lock);
}

static void mark_seen(uint32_t value)
{
    assert(value > 0 && value <= TOTAL);
    assert(atomic_fetch_add_explicit(&seen[value], 1, memory_order_relaxed) == 0);
    atomic_fetch_add_explicit(&consumed_count, 1, memory_order_release);
}

static void verify_seen(uint32_t total)
{
    assert(atomic_load_explicit(&consumed_count, memory_order_acquire) == total);
    for (uint32_t i = 1; i <= total; i++)
        assert(atomic_load_explicit(&seen[i], memory_order_relaxed) == 1);
}

static void *spsc_producer(void *arg)
{
    uint32_t total = (uint32_t)(uintptr_t)arg;

    for (uint32_t value = 1; value <= total;) {
        if (rb_in(&rb, &value, sizeof(value)) == sizeof(value))
            value++;
        else
            sched_yield();
    }

    return NULL;
}

static void *spsc_consumer(void *arg)
{
    uint32_t total = (uint32_t)(uintptr_t)arg;

    while (atomic_load_explicit(&consumed_count, memory_order_acquire) < total) {
        uint32_t value;

        if (rb_out(&rb, &value, sizeof(value)) == sizeof(value))
            mark_seen(value);
        else
            sched_yield();
    }

    return NULL;
}

static void *spmc_consumer(void *arg)
{
    uint32_t total = (uint32_t)(uintptr_t)arg;

    while (atomic_load_explicit(&consumed_count, memory_order_acquire) < total) {
        uint32_t value;
        size_t got;

        pthread_mutex_lock(&consumer_lock);
        got = rb_out(&rb, &value, sizeof(value));
        pthread_mutex_unlock(&consumer_lock);

        if (got == sizeof(value))
            mark_seen(value);
        else
            sched_yield();
    }

    return NULL;
}

static void *mpmc_producer(void *arg)
{
    uint32_t id = (uint32_t)(uintptr_t)arg;
    uint32_t begin = id * ITEMS_PER_PRODUCER + 1;
    uint32_t end = begin + ITEMS_PER_PRODUCER;

    for (uint32_t value = begin; value < end;) {
        size_t put;

        pthread_mutex_lock(&producer_lock);
        put = rb_in(&rb, &value, sizeof(value));
        pthread_mutex_unlock(&producer_lock);

        if (put == sizeof(value))
            value++;
        else
            sched_yield();
    }

    return NULL;
}

static void test_spsc_threads(void)
{
    pthread_t prod;
    pthread_t cons;

    reset_state();
    pthread_create(&prod, NULL, spsc_producer, (void *)(uintptr_t)TOTAL);
    pthread_create(&cons, NULL, spsc_consumer, (void *)(uintptr_t)TOTAL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    verify_seen(TOTAL);
    destroy_state();
}

static void test_spmc_threads(void)
{
    pthread_t prod;
    pthread_t cons[CONSUMERS];

    reset_state();
    pthread_create(&prod, NULL, spsc_producer, (void *)(uintptr_t)TOTAL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_create(&cons[i], NULL, spmc_consumer, (void *)(uintptr_t)TOTAL);

    pthread_join(prod, NULL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_join(cons[i], NULL);
    verify_seen(TOTAL);
    destroy_state();
}

static void test_mpmc_threads(void)
{
    pthread_t prod[PRODUCERS];
    pthread_t cons[CONSUMERS];

    reset_state();
    for (uintptr_t i = 0; i < PRODUCERS; i++)
        pthread_create(&prod[i], NULL, mpmc_producer, (void *)i);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_create(&cons[i], NULL, spmc_consumer, (void *)(uintptr_t)TOTAL);

    for (int i = 0; i < PRODUCERS; i++)
        pthread_join(prod[i], NULL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_join(cons[i], NULL);
    verify_seen(TOTAL);
    destroy_state();
}

int main(void)
{
    test_spsc_threads();
    test_spmc_threads();
    test_mpmc_threads();
    return 0;
}
