#include "ringbuffer.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void test_basic_in_out(void)
{
    struct ringbuffer rb;
    uint8_t storage[8];
    uint8_t out[8] = {0};
    const uint8_t in[] = {1, 2, 3, 4};

    assert(rb_init(&rb, storage, sizeof(storage)) == 0);
    assert(rb_in(&rb, in, sizeof(in)) == 4);
    assert(rb_len(&rb) == 4);
    assert(rb_out(&rb, out, 2) == 2);
    assert(out[0] == 1 && out[1] == 2);
    assert(rb_len(&rb) == 2);
}

static void test_wraparound(void)
{
    struct ringbuffer rb;
    uint8_t storage[8];
    uint8_t out[8] = {0};
    const uint8_t first[] = {1, 2, 3, 4, 5, 6};
    const uint8_t second[] = {7, 8, 9, 10};
    const uint8_t expected[] = {4, 5, 6, 7, 8, 9, 10};

    assert(rb_init(&rb, storage, sizeof(storage)) == 0);
    assert(rb_in(&rb, first, sizeof(first)) == 6);
    assert(rb_out(&rb, out, 3) == 3);
    assert(rb_in(&rb, second, sizeof(second)) == 4);
    memset(out, 0, sizeof(out));
    assert(rb_out(&rb, out, sizeof(out)) == sizeof(expected));
    assert(memcmp(out, expected, sizeof(expected)) == 0);
}

static void test_power_of_two_required(void)
{
    struct ringbuffer rb;
    uint8_t storage[7];

    assert(rb_init(&rb, storage, sizeof(storage)) == -1);
}

int main(void)
{
    test_basic_in_out();
    test_wraparound();
    test_power_of_two_required();
    return 0;
}
