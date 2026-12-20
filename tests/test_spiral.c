#include <curv2d/curv2d.h>

#include <math.h>
#include <string.h>

#include "test_util.h"

#define PI 3.14159265358979323846

static double dist(curv2d_point_t p, double cx, double cy)
{
    double dx = p.x - cx;
    double dy = p.y - cy;
    return sqrt(dx * dx + dy * dy);
}

/* --- Archimedean --------------------------------------------------------- */

static void test_archimedean_basic(void)
{
    curv2d_spiral_archimedean_params_t p = {
        2.0, -1.0, 1.0, 0.5, 0.0, 6.0 * PI
    };
    curv2d_curve_t *c = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;

    CHECK(curv2d_spiral_archimedean_create(&p, &c) == CURV2D_OK);
    CHECK(c != NULL);

    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_SPIRAL);
    CHECK(strcmp(info.name, "archimedean spiral") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_OPEN);
    CHECK_APPROX(info.suggested_domain.t_min, 0.0, 0.0);
    CHECK_APPROX(info.suggested_domain.t_max, 6.0 * PI, 1e-12);

    /* At theta = 0: rho = a, so the point is (cx + a, cy). */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 2.0 + 1.0, 1e-12);
    CHECK_APPROX(pt.y, -1.0, 1e-12);

    curv2d_curve_destroy(c);
}

static void test_archimedean_radius_law(void)
{
    /* Distance from the centre is |rho| = |a + b*theta|; successive turns are
     * spaced by exactly b * 2*pi (defining property of the Archimedean spiral). */
    const double cx = 2.0, cy = -1.0, a = 1.0, b = 0.5;
    curv2d_spiral_archimedean_params_t p = { cx, cy, a, b, 0.0, 6.0 * PI };
    curv2d_curve_t *c = NULL;
    curv2d_point_t pt;
    int i;

    CHECK(curv2d_spiral_archimedean_create(&p, &c) == CURV2D_OK);

    for (i = 0; i <= 600; ++i) {
        double theta = (double)i * (6.0 * PI) / 600.0;
        double expected = a + b * theta; /* > 0 over this range */
        CHECK(curv2d_curve_evaluate(c, theta, &pt) == CURV2D_OK);
        CHECK_APPROX(dist(pt, cx, cy), expected, 1e-9);
    }

    /* Equal spacing between consecutive turns. */
    {
        curv2d_point_t p0, p1, p2;
        CHECK(curv2d_curve_evaluate(c, 1.0, &p0) == CURV2D_OK);
        CHECK(curv2d_curve_evaluate(c, 1.0 + 2.0 * PI, &p1) == CURV2D_OK);
        CHECK(curv2d_curve_evaluate(c, 1.0 + 4.0 * PI, &p2) == CURV2D_OK);
        CHECK_APPROX(dist(p1, cx, cy) - dist(p0, cx, cy), b * 2.0 * PI, 1e-9);
        CHECK_APPROX(dist(p2, cx, cy) - dist(p1, cx, cy), b * 2.0 * PI, 1e-9);
    }

    curv2d_curve_destroy(c);
}

/* --- Logarithmic --------------------------------------------------------- */

static void test_logarithmic_basic_and_selfsimilar(void)
{
    const double cx = 0.0, cy = 0.0, a = 0.5, b = 0.2;
    curv2d_spiral_logarithmic_params_t p = { cx, cy, a, b, 0.0, 4.0 * PI };
    curv2d_curve_t *c = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;
    int i;

    CHECK(curv2d_spiral_logarithmic_create(&p, &c) == CURV2D_OK);
    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_SPIRAL);
    CHECK(strcmp(info.name, "logarithmic spiral") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_OPEN);

    /* theta = 0: rho = a. */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, a, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    /* Distance from the centre is a * exp(b*theta). */
    for (i = 0; i <= 400; ++i) {
        double theta = (double)i * (4.0 * PI) / 400.0;
        CHECK(curv2d_curve_evaluate(c, theta, &pt) == CURV2D_OK);
        CHECK_APPROX(dist(pt, cx, cy), a * exp(b * theta), 1e-9);
    }

    /* Self-similarity: rho(theta + 2*pi) / rho(theta) == exp(b * 2*pi). */
    {
        curv2d_point_t p0, p1;
        double ratio_expected = exp(b * 2.0 * PI);
        CHECK(curv2d_curve_evaluate(c, 1.0, &p0) == CURV2D_OK);
        CHECK(curv2d_curve_evaluate(c, 1.0 + 2.0 * PI, &p1) == CURV2D_OK);
        CHECK_APPROX(dist(p1, cx, cy) / dist(p0, cx, cy), ratio_expected, 1e-9);
    }

    curv2d_curve_destroy(c);
}

static void test_logarithmic_overflow_nonfinite(void)
{
    /* rho = exp(theta) overflows to +Inf well before theta = 1000. */
    curv2d_spiral_logarithmic_params_t p = { 0.0, 0.0, 1.0, 1.0, 0.0, 10.0 };
    curv2d_curve_t *c = NULL;
    curv2d_point_t pt;

    CHECK(curv2d_spiral_logarithmic_create(&p, &c) == CURV2D_OK);
    CHECK(curv2d_curve_evaluate(c, 1000.0, &pt) == CURV2D_ERR_NON_FINITE);
    CHECK(curv2d_curve_evaluate(c, INFINITY, &pt) == CURV2D_ERR_NON_FINITE);
    curv2d_curve_destroy(c);
}

/* --- Validation ---------------------------------------------------------- */

static void test_invalid_params(void)
{
    curv2d_spiral_archimedean_params_t a = { 0.0, 0.0, 1.0, 0.5, 0.0, 10.0 };
    curv2d_spiral_logarithmic_params_t l = { 0.0, 0.0, 1.0, 0.5, 0.0, 10.0 };
    curv2d_curve_t *c = NULL;

    /* b == 0 (no growth) is rejected for both families. */
    a.b = 0.0;
    CHECK(curv2d_spiral_archimedean_create(&a, &c) == CURV2D_ERR_DOMAIN);
    CHECK(c == NULL);
    a.b = 0.5;

    /* theta_min > theta_max. */
    a.theta_min = 5.0;
    a.theta_max = 1.0;
    CHECK(curv2d_spiral_archimedean_create(&a, &c) == CURV2D_ERR_DOMAIN);
    a.theta_min = 0.0;
    a.theta_max = 10.0;

    /* non-finite parameter. */
    a.b = NAN;
    CHECK(curv2d_spiral_archimedean_create(&a, &c) == CURV2D_ERR_DOMAIN);
    a.b = INFINITY;
    CHECK(curv2d_spiral_archimedean_create(&a, &c) == CURV2D_ERR_DOMAIN);
    a.b = 0.5;

    /* NULL arguments. */
    CHECK(curv2d_spiral_archimedean_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_spiral_archimedean_create(&a, NULL) == CURV2D_ERR_NULL_POINTER);

    /* Logarithmic additionally requires a > 0. */
    l.a = 0.0;
    CHECK(curv2d_spiral_logarithmic_create(&l, &c) == CURV2D_ERR_DOMAIN);
    l.a = -1.0;
    CHECK(curv2d_spiral_logarithmic_create(&l, &c) == CURV2D_ERR_DOMAIN);
    l.a = 1.0;
    l.b = 0.0;
    CHECK(curv2d_spiral_logarithmic_create(&l, &c) == CURV2D_ERR_DOMAIN);
    l.b = 0.5;
    CHECK(curv2d_spiral_logarithmic_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_spiral_logarithmic_create(&l, NULL) == CURV2D_ERR_NULL_POINTER);
}

int main(void)
{
    test_archimedean_basic();
    test_archimedean_radius_law();
    test_logarithmic_basic_and_selfsimilar();
    test_logarithmic_overflow_nonfinite();
    test_invalid_params();
    TEST_RETURN();
}
