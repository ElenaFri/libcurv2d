#include <curv2d/curv2d.h>

#include "test_util.h"

/* Parameter read-back for circle, ellipse and both spiral families. */

static void test_circle_params(void)
{
    curv2d_circle_params_t in = { 1.0, 2.0, 3.0 };
    curv2d_circle_params_t out;
    curv2d_ellipse_params_t wrong;
    curv2d_curve_t *c = NULL;

    CHECK(curv2d_circle_create(&in, &c) == CURV2D_OK);
    CHECK(curv2d_circle_get_params(c, &out) == CURV2D_OK);
    CHECK_APPROX(out.cx, 1.0, 0.0);
    CHECK_APPROX(out.cy, 2.0, 0.0);
    CHECK_APPROX(out.r, 3.0, 0.0);

    /* Wrong family / NULL. */
    CHECK(curv2d_ellipse_get_params(c, &wrong) == CURV2D_ERR_TYPE_MISMATCH);
    CHECK(curv2d_circle_get_params(NULL, &out) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_circle_get_params(c, NULL) == CURV2D_ERR_NULL_POINTER);

    curv2d_curve_destroy(c);
}

static void test_circle_params_through_transform(void)
{
    /* A transformed circle is still a circle; get_params returns the BASE shape
     * (the transform is separate). */
    curv2d_circle_params_t in = { 0.0, 0.0, 1.0 };
    curv2d_circle_params_t out;
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;
    curv2d_affine_t t = curv2d_affine_translation(10.0, 20.0);

    CHECK(curv2d_circle_create(&in, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_OK);
    CHECK(curv2d_circle_get_params(moved, &out) == CURV2D_OK);
    CHECK_APPROX(out.cx, 0.0, 0.0);
    CHECK_APPROX(out.cy, 0.0, 0.0);
    CHECK_APPROX(out.r, 1.0, 0.0);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(moved);
}

static void test_ellipse_params(void)
{
    curv2d_ellipse_params_t in = { -1.0, 0.5, 4.0, 2.0 };
    curv2d_ellipse_params_t out;
    curv2d_circle_params_t wrong;
    curv2d_curve_t *c = NULL;

    CHECK(curv2d_ellipse_create(&in, &c) == CURV2D_OK);
    CHECK(curv2d_ellipse_get_params(c, &out) == CURV2D_OK);
    CHECK_APPROX(out.cx, -1.0, 0.0);
    CHECK_APPROX(out.cy, 0.5, 0.0);
    CHECK_APPROX(out.a, 4.0, 0.0);
    CHECK_APPROX(out.b, 2.0, 0.0);

    /* An ellipse is not a circle; NULL arguments are rejected. */
    CHECK(curv2d_circle_get_params(c, &wrong) == CURV2D_ERR_TYPE_MISMATCH);
    CHECK(curv2d_ellipse_get_params(NULL, &out) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_ellipse_get_params(c, NULL) == CURV2D_ERR_NULL_POINTER);
    curv2d_curve_destroy(c);
}

static void test_spiral_params(void)
{
    curv2d_spiral_archimedean_params_t ain = { 0.0, 0.0, 1.0, 0.5, 0.0, 10.0 };
    curv2d_spiral_logarithmic_params_t lin = { 1.0, 2.0, 0.5, 0.2, 0.0, 8.0 };
    curv2d_spiral_archimedean_params_t aout;
    curv2d_spiral_logarithmic_params_t lout;
    curv2d_curve_t *a = NULL;
    curv2d_curve_t *l = NULL;

    CHECK(curv2d_spiral_archimedean_create(&ain, &a) == CURV2D_OK);
    CHECK(curv2d_spiral_logarithmic_create(&lin, &l) == CURV2D_OK);

    CHECK(curv2d_spiral_archimedean_get_params(a, &aout) == CURV2D_OK);
    CHECK_APPROX(aout.a, 1.0, 0.0);
    CHECK_APPROX(aout.b, 0.5, 0.0);
    CHECK_APPROX(aout.theta_max, 10.0, 0.0);

    CHECK(curv2d_spiral_logarithmic_get_params(l, &lout) == CURV2D_OK);
    CHECK_APPROX(lout.cx, 1.0, 0.0);
    CHECK_APPROX(lout.b, 0.2, 0.0);

    /* The two spiral kinds share a type tag but must not be confused. */
    CHECK(curv2d_spiral_archimedean_get_params(l, &aout) == CURV2D_ERR_TYPE_MISMATCH);
    CHECK(curv2d_spiral_logarithmic_get_params(a, &lout) == CURV2D_ERR_TYPE_MISMATCH);

    /* NULL arguments. */
    CHECK(curv2d_spiral_archimedean_get_params(NULL, &aout) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_spiral_archimedean_get_params(a, NULL) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_spiral_logarithmic_get_params(NULL, &lout) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_spiral_logarithmic_get_params(l, NULL) == CURV2D_ERR_NULL_POINTER);

    curv2d_curve_destroy(a);
    curv2d_curve_destroy(l);
}

int main(void)
{
    test_circle_params();
    test_circle_params_through_transform();
    test_ellipse_params();
    test_spiral_params();
    TEST_RETURN();
}
