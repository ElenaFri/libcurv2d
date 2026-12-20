/*
 * libcurv2d - examples/logarithmic_spiral.c
 *
 * Samples a logarithmic spiral (rho = a * exp(b * theta)) over a few turns using
 * library-managed allocation, then prints the points. Demonstrates that the
 * caller supplies the angular range, since a spiral has no canonical domain.
 */
#include <curv2d/curv2d.h>

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    curv2d_spiral_logarithmic_params_t params = {
        .cx = 0.0, .cy = 0.0,
        .a = 0.25, .b = 0.15,
        .theta_min = 0.0,
        .theta_max = 4.0 * 3.14159265358979323846, /* two turns */
    };
    curv2d_curve_t *curve = NULL;
    curv2d_status_t status;
    curv2d_sample_params_t sample;
    curv2d_point_buffer_t buffer;
    size_t i;

    status = curv2d_spiral_logarithmic_create(&params, &curve);
    if (status != CURV2D_OK) {
        fprintf(stderr, "spiral create failed: %s\n", curv2d_status_string(status));
        return EXIT_FAILURE;
    }

    sample.mode = CURV2D_SAMPLE_BY_COUNT;
    sample.t_start = params.theta_min;
    sample.t_end = params.theta_max;
    sample.count = 48;
    sample.step = 0.0;

    status = curv2d_curve_sample_alloc(curve, &sample, &buffer);
    if (status != CURV2D_OK) {
        fprintf(stderr, "sampling failed: %s\n", curv2d_status_string(status));
        curv2d_curve_destroy(curve);
        return EXIT_FAILURE;
    }

    printf("logarithmic spiral a=%.2f b=%.2f - %zu points:\n",
           params.a, params.b, buffer.count);
    for (i = 0; i < buffer.count; ++i) {
        printf("  [%2zu]  x = % .6f   y = % .6f\n",
               i, buffer.points[i].x, buffer.points[i].y);
    }

    curv2d_point_buffer_free(&buffer);
    curv2d_curve_destroy(curve);
    return EXIT_SUCCESS;
}
