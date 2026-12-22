#include <curv2d/curv2d.h>

#include <math.h>

#include "test_util.h"

#define PI 3.14159265358979323846

/* A unit circle centred at the origin: point(t) == (cos t, sin t). */
static curv2d_curve_t *make_unit_circle(void)
{
    curv2d_circle_params_t p = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *c = NULL;
    (void)curv2d_circle_create(&p, &c);
    return c;
}

static void test_by_count(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_t buf[16];
    size_t n = 0;

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.count = 5;
    sp.step = 0.0;

    /* sample_count agrees */
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 5);

    /* actual sampling produces exactly 5 points with both endpoints included */
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 5);
    /* evenly spaced t_i = i/4 ; compare against cos/sin directly */
    {
        size_t i;
        for (i = 0; i < n; ++i) {
            double t = (double)i / 4.0;
            CHECK_APPROX(buf[i].x, cos(t), 1e-12);
            CHECK_APPROX(buf[i].y, sin(t), 1e-12);
        }
    }
    /* endpoints are exact */
    CHECK_APPROX(buf[0].x, cos(0.0), 1e-15);
    CHECK_APPROX(buf[4].x, cos(1.0), 1e-12);
    CHECK_APPROX(buf[4].y, sin(1.0), 1e-12);

    /* count == 1 -> single point at t_start */
    sp.count = 1;
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 1);
    CHECK_APPROX(buf[0].x, cos(0.0), 1e-15);

    /* descending interval is allowed */
    sp.count = 3;
    sp.t_start = 1.0;
    sp.t_end = 0.0;
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 3);
    CHECK_APPROX(buf[0].x, cos(1.0), 1e-12);
    CHECK_APPROX(buf[2].x, cos(0.0), 1e-12);
}

static void test_by_step(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_t buf[16];
    size_t n = 0;

    /* step does NOT divide the interval: [0,1] step 0.3 -> {0,0.3,0.6,0.9} */
    sp.mode = CURV2D_SAMPLE_BY_STEP;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.count = 0;
    sp.step = 0.3;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 4);
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 4);
    {
        size_t i;
        for (i = 0; i < n; ++i) {
            double t = (double)i * 0.3;
            CHECK_APPROX(buf[i].x, cos(t), 1e-12);
            CHECK_APPROX(buf[i].y, sin(t), 1e-12);
        }
    }

    /* step divides the interval exactly: [0,1] step 0.25 -> {0,.25,.5,.75,1} */
    sp.step = 0.25;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 5);
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 5);
    CHECK_APPROX(buf[4].x, cos(1.0), 1e-12); /* final sample lands on t_end */
    CHECK_APPROX(buf[4].y, sin(1.0), 1e-12);

    /* near-exact division (0.1 is not exact in binary) still includes t_end */
    sp.t_end = 1.0;
    sp.step = 0.1;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 11);

    /* t_end == t_start -> exactly one point */
    sp.t_start = 2.0;
    sp.t_end = 2.0;
    sp.step = 0.3;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 1);

    /* A ratio within SAMPLE_EPS of an integer snaps up, so the last computed
     * parameter can overshoot t_end by a rounding hair: it must be clamped
     * back to t_end exactly, never beyond it. */
    sp.t_start = 0.0;
    sp.t_end = 0.999999999999;
    sp.step = 0.5;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_OK);
    CHECK(n == 3);
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 16, &n) == CURV2D_OK);
    CHECK(n == 3);
    CHECK_APPROX(buf[2].x, cos(sp.t_end), 1e-12);
    CHECK_APPROX(buf[2].y, sin(sp.t_end), 1e-12);
}

static void test_buffer_contract(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_t buf[8];
    size_t n = 0;

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 8;
    sp.step = 0.0;

    /* buffer too small: reports required count, does not overrun */
    buf[0].x = 42.0; /* sentinel */
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 7, &n) == CURV2D_ERR_BUFFER_TOO_SMALL);
    CHECK(n == 8);
    CHECK(buf[0].x == 42.0); /* untouched */

    /* capacity == 0 with NULL buffer is a valid sizing query */
    n = 0;
    CHECK(curv2d_curve_sample(c, &sp, NULL, 0, &n) == CURV2D_ERR_BUFFER_TOO_SMALL);
    CHECK(n == 8);

    /* out_points NULL while capacity != 0 is an error */
    CHECK(curv2d_curve_sample(c, &sp, NULL, 4, &n) == CURV2D_ERR_NULL_POINTER);

    /* NULL curve / params / out_count */
    CHECK(curv2d_curve_sample(NULL, &sp, buf, 8, &n) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_sample(c, NULL, buf, 8, &n) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_sample(c, &sp, buf, 8, NULL) == CURV2D_ERR_NULL_POINTER);
}

static void test_invalid_params(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_t buf[8];
    size_t n = 0;

    /* BY_COUNT with count == 0 */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.count = 0;
    sp.step = 0.0;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);
    CHECK(curv2d_curve_sample(c, &sp, buf, 8, &n) == CURV2D_ERR_INVALID_PARAM);

    /* non-finite t_start */
    sp.count = 4;
    sp.t_start = NAN;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);

    /* BY_STEP with step <= 0 */
    sp.mode = CURV2D_SAMPLE_BY_STEP;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.step = 0.0;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);
    sp.step = -0.1;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);

    /* BY_STEP with t_end < t_start */
    sp.step = 0.1;
    sp.t_start = 1.0;
    sp.t_end = 0.0;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);

    /* unknown sampling mode */
    sp.mode = (curv2d_sample_mode_t)999;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.count = 4;
    sp.step = 0.1;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_INVALID_PARAM);

    /* NULL params / out_count */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    CHECK(curv2d_sample_count(NULL, &n) == CURV2D_ERR_NULL_POINTER);
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    CHECK(curv2d_sample_count(&sp, NULL) == CURV2D_ERR_NULL_POINTER);
}

static void test_overflow(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_t buf[8];
    size_t n = 0;

    /* huge range / tiny step -> count would overflow */
    sp.mode = CURV2D_SAMPLE_BY_STEP;
    sp.t_start = 0.0;
    sp.t_end = 1.0e18;
    sp.count = 0;
    sp.step = 1.0e-10;
    CHECK(curv2d_sample_count(&sp, &n) == CURV2D_ERR_OVERFLOW);
    CHECK(curv2d_curve_sample(c, &sp, buf, 8, &n) == CURV2D_ERR_OVERFLOW);
}

static void test_alloc(curv2d_curve_t *c)
{
    curv2d_sample_params_t sp;
    curv2d_point_buffer_t pb;

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 32;
    sp.step = 0.0;

    CHECK(curv2d_curve_sample_alloc(c, &sp, &pb) == CURV2D_OK);
    CHECK(pb.points != NULL);
    CHECK(pb.count == 32);
    /* first point of a full unit-circle sweep */
    CHECK_APPROX(pb.points[0].x, 1.0, 1e-12);
    CHECK_APPROX(pb.points[0].y, 0.0, 1e-12);

    curv2d_point_buffer_free(&pb);
    CHECK(pb.points == NULL);
    CHECK(pb.count == 0);

    /* double-free / free of zeroed buffer is a safe no-op */
    curv2d_point_buffer_free(&pb);
    curv2d_point_buffer_free(NULL);

    /* error path zeroes the out buffer */
    pb.points = (curv2d_point_t *)0; /* already NULL, but be explicit */
    sp.count = 0; /* invalid */
    CHECK(curv2d_curve_sample_alloc(c, &sp, &pb) == CURV2D_ERR_INVALID_PARAM);
    CHECK(pb.points == NULL);
    CHECK(pb.count == 0);

    /* NULL out_buffer */
    sp.count = 4;
    CHECK(curv2d_curve_sample_alloc(c, &sp, NULL) == CURV2D_ERR_NULL_POINTER);

    /* NULL curve / params */
    CHECK(curv2d_curve_sample_alloc(NULL, &sp, &pb) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_sample_alloc(c, NULL, &pb) == CURV2D_ERR_NULL_POINTER);
    CHECK(pb.points == NULL);
    CHECK(pb.count == 0);
}

/* The batch fast path (trig recurrence) must agree with direct evaluation
 * on the same double grid, and keep the partial-result and exact-endpoint
 * contracts. */
static void test_fast_path_consistency(void)
{
    curv2d_hypotrochoid_params_t hp = { 5.0, 3.0, 1.0 };
    curv2d_ellipse_params_t ep = { 1.0, -1.0, 3.0, 1.0 };
    curv2d_circle_params_t cp = { 0.0, 0.0, 2.0 };
    curv2d_sample_params_t sp;
    static curv2d_point_t buf[2000];
    curv2d_curve_t *hypo = NULL;
    curv2d_curve_t *el = NULL;
    size_t n = 0;
    size_t i;

    CHECK(curv2d_hypotrochoid_create(&hp, &hypo) == CURV2D_OK);
    CHECK(curv2d_ellipse_create(&ep, &el) == CURV2D_OK);

    /* Two-angle kernel, 2000 points over three windings: crosses several
     * recurrence segments. Every point must match a direct evaluation at
     * the same double-grid parameter to within the documented tolerance. */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 6.0 * PI;
    sp.count = 2000;
    sp.step = 0.0;
    {
        const double stride = (sp.t_end - sp.t_start) / 1999.0;
        CHECK(curv2d_curve_sample(hypo, &sp, buf, 2000, &n) == CURV2D_OK);
        CHECK(n == 2000);
        for (i = 0; i < 2000; ++i) {
            curv2d_point_t ref;
            double t = (i == 1999u) ? sp.t_end : sp.t_start + (double)i * stride;
            CHECK(curv2d_curve_evaluate(hypo, t, &ref) == CURV2D_OK);
            CHECK_APPROX(buf[i].x, ref.x, 1e-12);
            CHECK_APPROX(buf[i].y, ref.y, 1e-12);
        }
    }

    /* Single-angle kernel (ellipse), BY_STEP with a clamped final point. */
    sp.mode = CURV2D_SAMPLE_BY_STEP;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 0;
    sp.step = 0.013;
    CHECK(curv2d_curve_sample(el, &sp, buf, 2000, &n) == CURV2D_OK);
    {
        const size_t last = n - 1u;
        curv2d_point_t ref;
        double t;
        CHECK(curv2d_curve_evaluate(el, sp.t_start, &ref) == CURV2D_OK);
        CHECK_APPROX(buf[0].x, ref.x, 1e-12);
        CHECK_APPROX(buf[0].y, ref.y, 1e-12);
        t = sp.t_start + (double)last * sp.step;
        if (t > sp.t_end) {
            t = sp.t_end;
        }
        CHECK(curv2d_curve_evaluate(el, t, &ref) == CURV2D_OK);
        CHECK_APPROX(buf[last].x, ref.x, 1e-12);
        CHECK_APPROX(buf[last].y, ref.y, 1e-12);
        /* Interior points: recurrence vs direct evaluation. */
        for (i = 1; i < last; ++i) {
            double ti = sp.t_start + (double)i * sp.step;
            CHECK(curv2d_curve_evaluate(el, ti, &ref) == CURV2D_OK);
            CHECK_APPROX(buf[i].x, ref.x, 1e-12);
            CHECK_APPROX(buf[i].y, ref.y, 1e-12);
        }
    }

    curv2d_curve_destroy(hypo);
    curv2d_curve_destroy(el);

    /* Partial-result contracts on the fast path: interior overflow reports
     * the finite prefix; final-point overflow reports interior as the
     * prefix. A circle with extreme coefficients overflows only in x. */
    {
        curv2d_circle_params_t big_mid = { 1.7e308, 0.0, 1.0e308 };
        curv2d_circle_params_t big_last = { -1.7e308, 0.0, 1.0e308 };
        curv2d_curve_t *bc = NULL;

        /* t = 0 already overflows: empty prefix. */
        CHECK(curv2d_circle_create(&big_mid, &bc) == CURV2D_OK);
        sp.mode = CURV2D_SAMPLE_BY_COUNT;
        sp.t_start = 0.0;
        sp.t_end = PI;
        sp.count = 4;
        sp.step = 0.0;
        CHECK(curv2d_curve_sample(bc, &sp, buf, 2000, &n) == CURV2D_ERR_NON_FINITE);
        CHECK(n == 0);
        curv2d_curve_destroy(bc);

        /* Only the final point (t = pi) overflows: prefix is the interior. */
        CHECK(curv2d_circle_create(&big_last, &bc) == CURV2D_OK);
        sp.count = 3; /* t = {0, pi/2, pi} */
        CHECK(curv2d_curve_sample(bc, &sp, buf, 2000, &n) == CURV2D_ERR_NON_FINITE);
        CHECK(n == 2);
        curv2d_curve_destroy(bc);
    }

    /* Transformed curve through the fast path: same points as evaluating the
     * transformed curve directly. */
    {
        curv2d_curve_t *base = NULL;
        curv2d_curve_t *moved = NULL;
        curv2d_affine_t rot = curv2d_affine_rotation(0.4);
        curv2d_point_t ref;

        CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
        CHECK(curv2d_curve_transformed_create(base, &rot, &moved) == CURV2D_OK);
        sp.mode = CURV2D_SAMPLE_BY_COUNT;
        sp.t_start = 0.0;
        sp.t_end = 2.0 * PI;
        sp.count = 500;
        sp.step = 0.0;
        CHECK(curv2d_curve_sample(moved, &sp, buf, 2000, &n) == CURV2D_OK);
        CHECK(n == 500);
        {
            const double stride = (sp.t_end - sp.t_start) / 499.0;
            for (i = 0; i < 500; ++i) {
                double t = (i == 499u) ? sp.t_end : sp.t_start + (double)i * stride;
                CHECK(curv2d_curve_evaluate(moved, t, &ref) == CURV2D_OK);
                CHECK_APPROX(buf[i].x, ref.x, 1e-12);
                CHECK_APPROX(buf[i].y, ref.y, 1e-12);
            }
        }
        curv2d_curve_destroy(base);
        curv2d_curve_destroy(moved);
    }
}

int main(void)
{
    curv2d_curve_t *c = make_unit_circle();
    CHECK(c != NULL);
    if (c == NULL) {
        TEST_RETURN();
    }

    test_by_count(c);
    test_by_step(c);
    test_buffer_contract(c);
    test_invalid_params(c);
    test_overflow(c);
    test_alloc(c);
    test_fast_path_consistency();

    curv2d_curve_destroy(c);
    TEST_RETURN();
}
