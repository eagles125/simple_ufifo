#include "ringbuffer.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sched.h>

enum { ITEM_COUNT = 100000, CONSUMERS = 4, RB_SIZE = 1024 };

static struct ringbuffer rb;
static uint8_t storage[RB_SIZE];
static pthread_mutex_t consumer_lock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic uint32_t consumed_count;
static _Atomic uint64_t consumed_sum;
static uint64_t produced_sum;

static void *producer(void *arg)
{
    (void)arg;

    for (uint32_t value = 1; value <= ITEM_COUNT;) {
        if (rb_in(&rb, &value, sizeof(value)) == sizeof(value)) {
            produced_sum += value;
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
    pthread_t prod;
    pthread_t cons[CONSUMERS];

    if (rb_init(&rb, storage, sizeof(storage)) != 0)
        return 1;

    pthread_create(&prod, NULL, producer, NULL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_create(&cons[i], NULL, consumer, NULL);

    pthread_join(prod, NULL);
    for (int i = 0; i < CONSUMERS; i++)
        pthread_join(cons[i], NULL);

    printf("spmc: produced=%llu consumed=%llu count=%u\n",
           (unsigned long long)produced_sum,
           (unsigned long long)__atomic_load_n(&consumed_sum, __ATOMIC_RELAXED),
           __atomic_load_n(&consumed_count, __ATOMIC_RELAXED));
    return produced_sum == __atomic_load_n(&consumed_sum, __ATOMIC_RELAXED) ? 0 : 1;
}
