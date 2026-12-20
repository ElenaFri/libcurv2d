/*
 * libcurv2d - tests/test_util.h
 *
 * Minimal, dependency-free test helpers. Each test is a standalone executable
 * that returns 0 on success and non-zero on failure (CTest convention).
 */
#ifndef CURV2D_TEST_UTIL_H
#define CURV2D_TEST_UTIL_H

#include <math.h>
#include <stdio.h>

static int curv2d_test_failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            curv2d_test_failures++;                                      \
        }                                                                \
    } while (0)

#define CHECK_APPROX(a, b, eps)                                         \
    do {                                                                \
        double curv2d_ca = (a);                                         \
        double curv2d_cb = (b);                                         \
        double curv2d_ce = (eps);                                       \
        if (!(fabs(curv2d_ca - curv2d_cb) <= curv2d_ce)) {             \
            fprintf(stderr, "FAIL %s:%d: |%.17g - %.17g| > %.17g\n",   \
                    __FILE__, __LINE__, curv2d_ca, curv2d_cb, curv2d_ce); \
            curv2d_test_failures++;                                     \
        }                                                               \
    } while (0)

#define TEST_RETURN() return (curv2d_test_failures == 0) ? 0 : 1

#endif /* CURV2D_TEST_UTIL_H */
