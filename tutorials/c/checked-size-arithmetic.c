#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static bool checked_mul_size(size_t a, size_t b, size_t *out)
{
    if (out == NULL || (a != 0 && b > SIZE_MAX / a))
        return false;
    *out = a * b;
    return true;
}

static bool checked_add_size(size_t a, size_t b, size_t *out)
{
    if (out == NULL || b > SIZE_MAX - a)
        return false;
    *out = a + b;
    return true;
}

static bool checked_total_size(size_t count, size_t element, size_t header,
                               size_t *out)
{
    size_t payload;
    size_t total;
    if (out == NULL ||
        !checked_mul_size(count, element, &payload) ||
        !checked_add_size(payload, header, &total))
        return false;
    *out = total;
    return true;
}

/* Explicit checks, including in builds with NDEBUG. */
#define CHECK(expr) do {                                      \
    if (!(expr)) {                                            \
        fprintf(stderr, "FAIL at line %d: %s\n",              \
                __LINE__, #expr);                              \
        return EXIT_FAILURE;                                  \
    }                                                         \
    ++checks;                                                 \
} while (0)

int main(void)
{
    const size_t sentinel = 37;
    const size_t half = SIZE_MAX / 2;
    size_t out = sentinel;
    unsigned checks = 0;

    CHECK(checked_mul_size(0, SIZE_MAX, &out) && out == 0);
    CHECK(checked_mul_size(SIZE_MAX, 0, &out) && out == 0);
    CHECK(checked_mul_size(SIZE_MAX, 1, &out) && out == SIZE_MAX);
    CHECK(checked_mul_size(1, SIZE_MAX, &out) && out == SIZE_MAX);
    CHECK(checked_mul_size(half, 2, &out) && out == SIZE_MAX - 1);
    out = sentinel;
    CHECK(!checked_mul_size(half + 1, 2, &out) && out == sentinel);
    CHECK(!checked_mul_size(2, half + 1, &out) && out == sentinel);
    CHECK(!checked_mul_size(SIZE_MAX, SIZE_MAX, &out) && out == sentinel);
    CHECK(!checked_mul_size(0, 0, NULL));
    CHECK(!checked_mul_size(half + 1, 2, NULL));

    CHECK(checked_add_size(0, SIZE_MAX, &out) && out == SIZE_MAX);
    CHECK(checked_add_size(SIZE_MAX, 0, &out) && out == SIZE_MAX);
    CHECK(checked_add_size(0, 0, &out) && out == 0);
    CHECK(checked_add_size(SIZE_MAX - 1, 1, &out) && out == SIZE_MAX);
    out = sentinel;
    CHECK(!checked_add_size(SIZE_MAX, 1, &out) && out == sentinel);
    CHECK(!checked_add_size(1, SIZE_MAX, &out) && out == sentinel);
    CHECK(!checked_add_size(SIZE_MAX, SIZE_MAX, &out) && out == sentinel);
    CHECK(!checked_add_size(0, 0, NULL));
    CHECK(!checked_add_size(SIZE_MAX, 1, NULL));

    CHECK(checked_total_size(4, 8, 16, &out) && out == 48);
    CHECK(checked_total_size(0, SIZE_MAX, 16, &out) && out == 16);
    CHECK(checked_total_size(SIZE_MAX, 0, 16, &out) && out == 16);
    CHECK(checked_total_size(0, 0, 0, &out) && out == 0);
    CHECK(checked_total_size(SIZE_MAX, 1, 0, &out) && out == SIZE_MAX);
    CHECK(checked_total_size(half, 2, 1, &out) && out == SIZE_MAX);
    out = sentinel;
    CHECK(!checked_total_size(half, 2, 2, &out) && out == sentinel);
    CHECK(!checked_total_size(SIZE_MAX, 1, 1, &out) && out == sentinel);
    CHECK(!checked_total_size(half + 1, 2, 0, &out) && out == sentinel);
    CHECK(!checked_total_size(half + 1, 2, SIZE_MAX, &out) && out == sentinel);
    CHECK(!checked_total_size(0, 0, 0, NULL));
    CHECK(!checked_total_size(half + 1, 2, 0, NULL));
    CHECK(!checked_total_size(SIZE_MAX, 1, 1, NULL));

    printf("%u checked-size cases passed\n", checks);
    return EXIT_SUCCESS;
}
