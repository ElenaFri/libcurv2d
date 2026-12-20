/*
 * libcurv2d - examples/hypotrochoid.c
 *
 * Samples a hypotrochoid over several windings using a caller-provided buffer
 * (the allocation-free path), then prints the points. This is the classic
 * "spirograph" curve.
 *
 * Because the library does not infer closure from floating-point ratios, the
 * caller decides how many base revolutions to trace. For an integer ratio
 * R : r (here 5 : 3), the pattern closes after r / gcd(R, r) = 3 revolutions.
 */
#include <curv2d/curv2d.h>

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    curv2d_hypotrochoid_params_t params = { .R = 5.0, .r = 3.0, .d = 2.0 };
    curv2d_curve_t *curve = NULL;
    curv2d_status_t status;
    curv2d_sample_params_t sample;
    curv2d_point_t *points;
    size_t needed = 0;
    size_t count = 0;
    size_t i;

    status = curv2d_hypotrochoid_create(&params, &curve);
    if (status != CURV2D_OK) {
        fprintf(stderr, "hypotrochoid create failed: %s\n",
                curv2d_status_string(status));
        return EXIT_FAILURE;
    }

    /* 3 base revolutions (closes for the 5:3 ratio), 60 points. */
    sample.mode = CURV2D_SAMPLE_BY_COUNT;
    sample.t_start = 0.0;
    sample.t_end = 3.0 * 2.0 * 3.14159265358979323846;
    sample.count = 60;
    sample.step = 0.0;

    /* Size the buffer deterministically, then reuse it as needed. */
    if (curv2d_sample_count(&sample, &needed) != CURV2D_OK) {
        curv2d_curve_destroy(curve);
        return EXIT_FAILURE;
    }
    points = malloc(needed * sizeof *points);
    if (points == NULL) {
        curv2d_curve_destroy(curve);
        return EXIT_FAILURE;
    }

    status = curv2d_curve_sample(curve, &sample, points, needed, &count);
    if (status != CURV2D_OK) {
        fprintf(stderr, "sampling failed: %s\n", curv2d_status_string(status));
        free(points);
        curv2d_curve_destroy(curve);
        return EXIT_FAILURE;
    }

    printf("hypotrochoid R=%.1f r=%.1f d=%.1f - %zu points:\n",
           params.R, params.r, params.d, count);
    for (i = 0; i < count; ++i) {
        printf("  [%2zu]  x = % .6f   y = % .6f\n",
               i, points[i].x, points[i].y);
    }

    free(points);
    curv2d_curve_destroy(curve);
    return EXIT_SUCCESS;
}
