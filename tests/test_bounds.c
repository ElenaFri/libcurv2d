#include <curv2d/curv2d.h>

#include <math.h>

#include "test_util.h"

#define PI 3.14159265358979323846

/* --- Exact bounds -------------------------------------------------------- */

static void test_circle_exact(void)
{
    curv2d_circle_params_t cp = { 1.0, 2.0, 3.0 };
    curv2d_curve_t *c = NULL;
    curv2d_bounds_t b;

    CHECK(curv2d_circle_create(&cp, &c) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(c, &b) == CURV2D_OK);
    CHECK_APPROX(b.min.x, 1.0 - 3.0, 1e-12);
    CHECK_APPROX(b.max.x, 1.0 + 3.0, 1e-12);
    CHECK_APPROX(b.min.y, 2.0 - 3.0, 1e-12);
    CHECK_APPROX(b.max.y, 2.0 + 3.0, 1e-12);
    curv2d_curve_destroy(c);
}

static void test_ellipse_exact(void)
{
    curv2d_ellipse_params_t ep = { -2.0, 0.5, 4.0, 1.5 };
    curv2d_curve_t *c = NULL;
    curv2d_bounds_t b;

    CHECK(curv2d_ellipse_create(&ep, &c) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(c, &b) == CURV2D_OK);
    CHECK_APPROX(b.min.x, -2.0 - 4.0, 1e-12);
    CHECK_APPROX(b.max.x, -2.0 + 4.0, 1e-12);
    CHECK_APPROX(b.min.y, 0.5 - 1.5, 1e-12);
    CHECK_APPROX(b.max.y, 0.5 + 1.5, 1e-12);
    curv2d_curve_destroy(c);
}

static void test_exact_matches_sampled(void)
{
    /* For circle and ellipse the exact bounds must match a dense sampling. */
    curv2d_ellipse_params_t ep = { 1.0, -1.0, 3.0, 2.0 };
    curv2d_curve_t *c = NULL;
    curv2d_bounds_t exact, sampled;
    curv2d_sample_params_t sp;

    CHECK(curv2d_ellipse_create(&ep, &c) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(c, &exact) == CURV2D_OK);

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 20000;
    sp.step = 0.0;
    CHECK(curv2d_curve_bounds_sampled(c, &sp, &sampled) == CURV2D_OK);

    CHECK_APPROX(exact.min.x, sampled.min.x, 1e-3);
    CHECK_APPROX(exact.max.x, sampled.max.x, 1e-3);
    CHECK_APPROX(exact.min.y, sampled.min.y, 1e-3);
    CHECK_APPROX(exact.max.y, sampled.max.y, 1e-3);
    /* The exact box always contains (or equals) the sampled one. */
    CHECK(exact.min.x <= sampled.min.x + 1e-12);
    CHECK(exact.max.x >= sampled.max.x - 1e-12);
    curv2d_curve_destroy(c);
}

static void test_exact_with_transform(void)
{
    /* Translating a circle shifts its exact bounds. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;
    curv2d_affine_t t = curv2d_affine_translation(10.0, -5.0);
    curv2d_bounds_t b;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(moved, &b) == CURV2D_OK);
    CHECK_APPROX(b.min.x, 9.0, 1e-12);
    CHECK_APPROX(b.max.x, 11.0, 1e-12);
    CHECK_APPROX(b.min.y, -6.0, 1e-12);
    CHECK_APPROX(b.max.y, -4.0, 1e-12);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(moved);
}

static void test_exact_with_scale_matches_sampled(void)
{
    /* A non-uniformly scaled, rotated circle: exact (transform-aware) bounds
     * must still agree with a dense sampling. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 2.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *scaled = NULL;
    curv2d_curve_t *rotated = NULL;
    curv2d_affine_t scale = curv2d_affine_scaling(3.0, 1.0);
    curv2d_affine_t rot = curv2d_affine_rotation(0.7);
    curv2d_bounds_t exact, sampled;
    curv2d_sample_params_t sp;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &scale, &scaled) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(scaled, &rot, &rotated) == CURV2D_OK);

    CHECK(curv2d_curve_bounds_exact(rotated, &exact) == CURV2D_OK);

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 40000;
    sp.step = 0.0;
    CHECK(curv2d_curve_bounds_sampled(rotated, &sp, &sampled) == CURV2D_OK);

    CHECK_APPROX(exact.min.x, sampled.min.x, 1e-2);
    CHECK_APPROX(exact.max.x, sampled.max.x, 1e-2);
    CHECK_APPROX(exact.min.y, sampled.min.y, 1e-2);
    CHECK_APPROX(exact.max.y, sampled.max.y, 1e-2);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(scaled);
    curv2d_curve_destroy(rotated);
}

static void test_exact_non_finite_transform(void)
{
    /* A finite but extreme scaling overflows the closed-form extents to Inf:
     * the library must surface CURV2D_ERR_NON_FINITE rather than report wrong
     * bounds. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_ellipse_params_t ep = { 0.0, 0.0, 1.0, 1.0 };
    curv2d_affine_t huge = curv2d_affine_scaling(1.0e308, 1.0e308);
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;
    curv2d_bounds_t b;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &huge, &moved) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(moved, &b) == CURV2D_ERR_NON_FINITE);
    curv2d_curve_destroy(moved);
    curv2d_curve_destroy(base);

    CHECK(curv2d_ellipse_create(&ep, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &huge, &moved) == CURV2D_OK);
    CHECK(curv2d_curve_bounds_exact(moved, &b) == CURV2D_ERR_NON_FINITE);
    curv2d_curve_destroy(moved);
    curv2d_curve_destroy(base);
}

/* --- Sampled bounds for families without a closed form ------------------- */

static void test_trochoid_unsupported_but_sampled(void)
{
    curv2d_hypotrochoid_params_t hp = { 5.0, 3.0, 2.0 };
    curv2d_curve_t *c = NULL;
    curv2d_bounds_t b;
    curv2d_sample_params_t sp;

    CHECK(curv2d_hypotrochoid_create(&hp, &c) == CURV2D_OK);

    /* No closed-form AABB for trochoids. */
    CHECK(curv2d_curve_bounds_exact(c, &b) == CURV2D_ERR_UNSUPPORTED);

    /* Sampled bounds work and lie within the envelope radius (R-r)+d = 4. */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI * 3.0; /* 3 windings (5:3 closes here) */
    sp.count = 6000;
    sp.step = 0.0;
    CHECK(curv2d_curve_bounds_sampled(c, &sp, &b) == CURV2D_OK);
    CHECK(b.min.x >= -4.0 - 1e-9);
    CHECK(b.max.x <= 4.0 + 1e-9);
    CHECK(b.min.y >= -4.0 - 1e-9);
    CHECK(b.max.y <= 4.0 + 1e-9);
    /* The maximum x (4) is reached at t = 0. */
    CHECK_APPROX(b.max.x, 4.0, 1e-6);
    curv2d_curve_destroy(c);
}

static void test_sampled_bounds_non_finite(void)
{
    /* A parameter so large the evaluation overflows: sampled bounds must
     * surface CURV2D_ERR_NON_FINITE instead of returning wrong bounds. */
    curv2d_hypotrochoid_params_t hp = { 3.0, 1.0, 1.0 }; /* ratio (R-r)/r = 2 */
    curv2d_curve_t *c = NULL;
    curv2d_sample_params_t sp;
    curv2d_bounds_t b;

    CHECK(curv2d_hypotrochoid_create(&hp, &c) == CURV2D_OK);
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 1.0e308; /* t = {0, 5e307, 1e308}; the last is non-finite */
    sp.count = 3;
    sp.step = 0.0;
    CHECK(curv2d_curve_bounds_sampled(c, &sp, &b) == CURV2D_ERR_NON_FINITE);
    curv2d_curve_destroy(c);
}

/* --- Validation ---------------------------------------------------------- */

static void test_invalid(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *c = NULL;
    curv2d_bounds_t b;
    curv2d_sample_params_t sp;

    CHECK(curv2d_circle_create(&cp, &c) == CURV2D_OK);

    CHECK(curv2d_curve_bounds_exact(NULL, &b) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_bounds_exact(c, NULL) == CURV2D_ERR_NULL_POINTER);

    CHECK(curv2d_curve_bounds_sampled(NULL, &sp, &b) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_bounds_sampled(c, NULL, &b) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_bounds_sampled(c, &sp, NULL) == CURV2D_ERR_NULL_POINTER);

    /* invalid sample params propagate. */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 1.0;
    sp.count = 0;
    sp.step = 0.0;
    CHECK(curv2d_curve_bounds_sampled(c, &sp, &b) == CURV2D_ERR_INVALID_PARAM);

    curv2d_curve_destroy(c);
}

int main(void)
{
    test_circle_exact();
    test_ellipse_exact();
    test_exact_matches_sampled();
    test_exact_with_transform();
    test_exact_with_scale_matches_sampled();
    test_exact_non_finite_transform();
    test_trochoid_unsupported_but_sampled();
    test_sampled_bounds_non_finite();
    test_invalid();
    TEST_RETURN();
}
