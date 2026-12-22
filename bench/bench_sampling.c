/*
 * libcurv2d - bench/bench_sampling.c
 *
 * Micro-benchmark for the sampling engine. NOT registered with CTest: build
 * with -DCURV2D_BUILD_BENCH=ON and run ./bench/bench_sampling to compare
 * before/after an optimisation. Reports nanoseconds per sampled point.
 */
#include <curv2d/curv2d.h>

#include <stdio.h>
#include <time.h>

#define PI 3.14159265358979323846

#define POINTS 4000u
#define ROUNDS 2000u

/* Wall-clock milliseconds via ISO C timespec_get (C11). */
static double now_ms(void)
{
    struct timespec ts;
    (void)timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1.0e6;
}

static void bench(const char *name, const curv2d_curve_t *curve)
{
    static curv2d_point_t buf[POINTS];
    curv2d_sample_params_t sp;
    size_t n = 0;
    double t0;
    double t1;
    unsigned r;

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 6.0 * PI;
    sp.count = POINTS;
    sp.step = 0.0;

    (void)curv2d_curve_sample(curve, &sp, buf, POINTS, &n); /* warm-up */

    t0 = now_ms();
    for (r = 0; r < ROUNDS; ++r) {
        (void)curv2d_curve_sample(curve, &sp, buf, POINTS, &n);
    }
    t1 = now_ms();

    printf("%-32s %7.1f ns/point\n", name,
           (t1 - t0) * 1.0e6 / ((double)ROUNDS * (double)POINTS));
}

int main(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_hypotrochoid_params_t hp = { 5.0, 3.0, 1.0 };
    curv2d_affine_t move = curv2d_affine_translation(100.0, 50.0);
    curv2d_curve_t *circle = NULL;
    curv2d_curve_t *hypo = NULL;
    curv2d_curve_t *hypo_moved = NULL;

    (void)curv2d_circle_create(&cp, &circle);
    (void)curv2d_hypotrochoid_create(&hp, &hypo);
    (void)curv2d_curve_transformed_create(hypo, &move, &hypo_moved);

    bench("circle, 4000 pts", circle);
    bench("hypotrochoid, 4000 pts", hypo);
    bench("hypotrochoid + transform", hypo_moved);

    curv2d_curve_destroy(circle);
    curv2d_curve_destroy(hypo);
    curv2d_curve_destroy(hypo_moved);
    return 0;
}
