/*
 * libcurv2d - examples/basic_circle.c
 *
 * Minimal end-to-end example: create a curve, sample it, print the points and
 * clean up. Demonstrates the library-managed allocation sampling mode.
 */
#include <curv2d/curv2d.h>

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    curv2d_circle_params_t params = { 0.0, 0.0, 1.0 }; /* unit circle at origin */
    curv2d_curve_t *curve = NULL;
    curv2d_sample_params_t sample;
    curv2d_point_buffer_t buffer;
    curv2d_status_t status;
    size_t i;

    status = curv2d_circle_create(&params, &curve);
    if (status != CURV2D_OK) {
        fprintf(stderr, "circle create failed: %s\n", curv2d_status_string(status));
        return EXIT_FAILURE;
    }

    sample.mode = CURV2D_SAMPLE_BY_COUNT;
    sample.t_start = 0.0;
    sample.t_end = 2.0 * 3.14159265358979323846;
    sample.count = 8;
    sample.step = 0.0;

    status = curv2d_curve_sample_alloc(curve, &sample, &buffer);
    if (status != CURV2D_OK) {
        fprintf(stderr, "sampling failed: %s\n", curv2d_status_string(status));
        curv2d_curve_destroy(curve);
        return EXIT_FAILURE;
    }

    printf("libcurv2d %s - unit circle sampled at %zu points:\n",
           curv2d_version_string(), buffer.count);
    for (i = 0; i < buffer.count; ++i) {
        printf("  [%2zu]  x = % .6f   y = % .6f\n",
               i, buffer.points[i].x, buffer.points[i].y);
    }

    curv2d_point_buffer_free(&buffer);
    curv2d_curve_destroy(curve);
    return EXIT_SUCCESS;
}
