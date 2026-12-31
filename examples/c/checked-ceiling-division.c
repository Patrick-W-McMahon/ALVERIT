// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick W. McMahon
// Standalone C17 / C++17 teaching example. No allocation or external data.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

// Inputs are already admitted nonnegative size_t values. A nonnull output
// points to one valid writable size_t. Refuse zero divisor and null output;
// every refusal leaves any supplied output untouched.
static bool checked_ceil_div_size(size_t n, size_t divisor, size_t *out) {
    if (out == NULL || divisor == 0) {
        return false;
    }
    const size_t quotient = n / divisor;
    const size_t remainder = n % divisor;
    // If remainder != 0, quotient < n <= SIZE_MAX; quotient + 1 fits.
    const size_t result = quotient + (size_t)(remainder != 0);
    *out = result;
    return true;
}

// unsigned long is at least 32 bits even when size_t is only 16 bits.
static unsigned long checks;
static unsigned long failures;

static void check(bool ok, const char *label, size_t n, size_t divisor) {
    ++checks;
    if (!ok) {
        ++failures;
        if (failures <= 8) {
            (void)fprintf(stderr, "FAIL %s (n=%zu, divisor=%zu)\n",
                          label, n, divisor);
        }
    }
}

static void expect_value(size_t n, size_t divisor, size_t expected) {
    size_t out = (size_t)0x5a;
    const bool ok = checked_ceil_div_size(n, divisor, &out);
    check(ok && out == expected, "exact ceiling", n, divisor);
}

static void expect_zero_divisor_refused(size_t n, size_t sentinel) {
    size_t out = sentinel;
    const bool ok = checked_ceil_div_size(n, 0, &out);
    check(!ok && out == sentinel, "refusal preserves output", n, 0);
}

// Independent bounded oracle for tiny values: count groups by removing
// at most one divisor at a time. It deliberately uses neither division
// nor the quotient/remainder formula, and runs only on n <= 255.
static size_t small_reference(size_t remaining, size_t divisor) {
    size_t groups = 0;
    while (remaining > 0) {
        if (remaining <= divisor) {
            remaining = 0;
        } else {
            remaining -= divisor;
        }
        ++groups;
    }
    return groups;
}

int main(void) {
    // Exhaust every pair in the tiny domain, and refuse every zero divisor.
    for (size_t n = 0; n < 256; ++n) {
        expect_zero_divisor_refused(n, SIZE_MAX - n);
        for (size_t d = 1; d < 256; ++d) {
            expect_value(n, d, small_reference(n, d));
        }
    }

    // Known boundaries independent of how many bits size_t has.
    const size_t m = SIZE_MAX;
    expect_value(0, 1, 0);
    expect_value(0, m, 0);
    expect_value(1, m, 1);
    expect_value(m, 1, m);
    expect_value(m, m, 1);
    expect_value(m, 2, m / 2 + 1);
    expect_value(m - 1, 2, (m - 1) / 2);
    expect_value(m - 1, m, 1);
    expect_value(m, m - 1, 2);
    expect_value(m / 2 + 1, m / 2, 2);
    expect_value(m / 2, m / 2 + 1, 1);
    expect_zero_divisor_refused(m, 0);
    expect_zero_divisor_refused(m, m);
    check(!checked_ceil_div_size(1, 1, NULL), "null output refusal", 1, 1);
    check(!checked_ceil_div_size(m, 0, NULL), "null output and zero divisor", m, 0);

    // Near the full-width ceiling, both operands exceed SIZE_MAX/2, so
    // exactly one group is enough when n <= divisor, otherwise exactly two.
    // This oracle does not multiply or add the two large operands.
    for (size_t a = 0; a < 64; ++a) {
        for (size_t b = 0; b < 64; ++b) {
            const size_t n = m - a;
            const size_t d = m - b;
            expect_value(n, d, (size_t)(n <= d ? 1 : 2));
        }
    }

    (void)printf("%lu checks, %lu failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
