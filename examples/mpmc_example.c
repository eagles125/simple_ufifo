#include "ringbuffer.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sched.h>

enum {
    PRODUCERS = 4,
    CONSUMERS = 4,
    ITEMS_PER_PRODUCER = 25000,
    ITEM_COUNT = PRODUCERS * ITEMS_PER_PRODUCER,
    RB_SIZE = 2048
};

static struct ringbuffer rb;
static uint8_t storage[RB_SIZE];
static pthread_mutex_t producer_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t consumer_lock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic uint32_t consumed_count;
static _Atomic uint64_t produced_sum;
static _Atomic uint64_t consumed_sum;

static void *producer(void *arg)
{
    uintptr_t id = (uintptr_t)arg;
    uint32_t begin = (uint32_t)(id * ITEMS_PER_PRODUCER + 1);
    uint32_t end = begin + ITEMS_PER_PRODUCER;

    for (uint32_t value = begin; value < end;) {
        size_t put;

        pthread_mutex_lock(&producer_lock);
        put = rb_in(&rb, &value, sizeof(value));
        pthread_mutex_unlock(&producer_lock);

        if (put == sizeof(value)) {
            __atomic_add_fetch(&produced_sum, value, __ATOMIC_RELAXED);
            value++;
        } else {
            sched_yield();
        }
    }

    return NULL;
}

static void *consumer(void *arg)
{
    (void)arg;

    while (__atomic_load_n(&consumed_count, __ATOMIC_ACQUIRE) < ITEM_COUNT) {
        uint32_t value;
        size_t got;

        pthread_mutex_lock(&consumer_lock);
        got = rb_out(&rb, &value, sizeof(value));
        pthread_mutex_unlock(&consumer_lock);

        if (got == sizeof(value)) {
            __atomic_add_fetch(&consumed_sum, value, __ATOMIC_RELAXED);
            __atomic_add_fetch(&consumed_count, 1, __ATOMIC_RELEASE);
        } else {
            sched_yield();
        }
    }

    return NULL;
}

int main(void)
{
    pthread_t prod[PRODUCERS];
    pthread_t cons[CONSUMERS];

    if (rb_init(&rb, storage, sizeof(storage)) != 0)
        return 1;

    for (uintptr_t i = 0; i < PRODUCERS; i++)
        pthread_create(&prod[i], NULL, producer, (void *)i);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_create(&cons[i], NULL, consumer, NULL);

    for (int i = 0; i < PRODUCERS; i++)
        pthread_join(prod[i], NULL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_join(cons[i], NULL);

    printf("mpmc: produced=%llu consumed=%llu count=%u\n",
           (unsigned long long)__atomic_load_n(&produced_sum, __ATOMIC_RELAXED),
           (unsigned long long)__atomic_load_n(&consumed_sum, __ATOMIC_RELAXED),
           __atomic_load_n(&consumed_count, __ATOMIC_RELAXED));
    return produced_sum == consumed_sum ? 0 : 1;
}
