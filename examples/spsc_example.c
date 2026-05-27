#include "ringbuffer.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sched.h>

enum { ITEM_COUNT = 100000, RB_SIZE = 1024 };

static struct ringbuffer rb;
static uint8_t storage[RB_SIZE];
static uint64_t produced_sum;
static uint64_t consumed_sum;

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

    for (uint32_t count = 0; count < ITEM_COUNT;) {
        uint32_t value;

        if (rb_out(&rb, &value, sizeof(value)) == sizeof(value)) {
            consumed_sum += value;
            count++;
        } else {
            sched_yield();
        }
    }

    return NULL;
}

int main(void)
{
    pthread_t prod;
    pthread_t cons;

    if (rb_init(&rb, storage, sizeof(storage)) != 0)
        return 1;

    pthread_create(&prod, NULL, producer, NULL);
    pthread_create(&cons, NULL, consumer, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);

    printf("spsc: produced=%llu consumed=%llu\n",
           (unsigned long long)produced_sum,
           (unsigned long long)consumed_sum);
    return produced_sum == consumed_sum ? 0 : 1;
}
