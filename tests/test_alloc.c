#include <curv2d/curv2d.h>

#include "test_util.h"

/* Internal, test-only fault-injection hook defined in src/core/curve.c (not
 * installed, not public): the next internal curve allocation fails once. */
extern void curv2d_internal_inject_alloc_failure(void);

/* A helper wrapping the inject -> create -> expect ALLOC pattern for every
 * constructor. The failure must be one-shot: after it, allocation recovers. */
#define CHECK_ALLOC_FAILURE(create_expr, out)                \
    do {                                                     \
        curv2d_internal_inject_alloc_failure();               \
        CHECK((create_expr) == CURV2D_ERR_ALLOC);             \
        CHECK((out) == NULL);                                \
        CHECK((create_expr) == CURV2D_OK);                   \
        curv2d_curve_destroy(out);                           \
    } while (0)

static void test_create_alloc_failure(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_ellipse_params_t ep = { 0.0, 0.0, 1.0, 1.0 };
    curv2d_hypotrochoid_params_t hp = { 5.0, 3.0, 1.0 };
    curv2d_epitrochoid_params_t tp = { 5.0, 3.0, 1.0 };
    curv2d_spiral_archimedean_params_t ap = { 0.0, 0.0, 1.0, 0.5, 0.0, 10.0 };
    curv2d_spiral_logarithmic_params_t lp = { 0.0, 0.0, 1.0, 0.2, 0.0, 8.0 };
    curv2d_curve_t *c = NULL;

    CHECK_ALLOC_FAILURE(curv2d_circle_create(&cp, &c), c);
    CHECK_ALLOC_FAILURE(curv2d_ellipse_create(&ep, &c), c);
    CHECK_ALLOC_FAILURE(curv2d_hypotrochoid_create(&hp, &c), c);
    CHECK_ALLOC_FAILURE(curv2d_epitrochoid_create(&tp, &c), c);
    CHECK_ALLOC_FAILURE(curv2d_spiral_archimedean_create(&ap, &c), c);
    CHECK_ALLOC_FAILURE(curv2d_spiral_logarithmic_create(&lp, &c), c);
}

static void test_transformed_create_alloc_failure(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_affine_t t = curv2d_affine_translation(1.0, 1.0);
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);

    curv2d_internal_inject_alloc_failure();
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_ERR_ALLOC);
    CHECK(moved == NULL);
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_OK);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(moved);
}

int main(void)
{
    test_create_alloc_failure();
    test_transformed_create_alloc_failure();
    TEST_RETURN();
}
