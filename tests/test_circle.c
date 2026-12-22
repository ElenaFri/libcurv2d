#include <curv2d/curv2d.h>

#include <math.h>
#include <string.h>

#include "test_util.h"

#define PI 3.14159265358979323846

int main(void)
{
    const double cx = 1.0, cy = 2.0, r = 3.0;
    curv2d_circle_params_t p = { cx, cy, r };
    curv2d_curve_t *c = NULL;
    curv2d_curve_t *valid = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;
    curv2d_circle_params_t bad;
    curv2d_circle_params_t ok = { 0.0, 0.0, 1.0 };
    int i;

    /* --- valid creation --- */
    CHECK(curv2d_circle_create(&p, &c) == CURV2D_OK);
    CHECK(c != NULL);

    /* --- introspection --- */
    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_CIRCLE);
    CHECK(strcmp(info.name, "circle") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_CLOSED);
    CHECK_APPROX(info.suggested_domain.t_min, 0.0, 0.0);
    CHECK_APPROX(info.suggested_domain.t_max, 2.0 * PI, 1e-12);
    CHECK(curv2d_curve_type(c) == CURV2D_CURVE_CIRCLE);

    /* --- introspection rejects NULL arguments --- */
    CHECK(curv2d_curve_get_info(NULL, &info) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_get_info(c, NULL) == CURV2D_ERR_NULL_POINTER);

    /* --- suggested-domain accessor --- */
    {
        curv2d_interval_t dom;
        CHECK(curv2d_curve_suggested_domain(c, &dom) == CURV2D_OK);
        CHECK_APPROX(dom.t_min, 0.0, 0.0);
        CHECK_APPROX(dom.t_max, 2.0 * PI, 1e-12);
        CHECK(curv2d_curve_suggested_domain(NULL, &dom) == CURV2D_ERR_NULL_POINTER);
        CHECK(curv2d_curve_suggested_domain(c, NULL) == CURV2D_ERR_NULL_POINTER);
    }

    /* --- evaluation at known angles --- */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, cx + r, 1e-12);
    CHECK_APPROX(pt.y, cy, 1e-12);

    CHECK(curv2d_curve_evaluate(c, PI / 2.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, cx, 1e-12);
    CHECK_APPROX(pt.y, cy + r, 1e-12);

    CHECK(curv2d_curve_evaluate(c, PI, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, cx - r, 1e-12);
    CHECK_APPROX(pt.y, cy, 1e-12);

    /* --- invariant: distance from centre is always r --- */
    for (i = 0; i < 720; ++i) {
        double t = (double)i * PI / 180.0;
        double dx, dy;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        dx = pt.x - cx;
        dy = pt.y - cy;
        CHECK_APPROX(sqrt(dx * dx + dy * dy), r, 1e-12);
    }

    /* --- periodicity: f(t) == f(t + 2*pi) --- */
    {
        curv2d_point_t a, b;
        CHECK(curv2d_curve_evaluate(c, 0.37, &a) == CURV2D_OK);
        CHECK(curv2d_curve_evaluate(c, 0.37 + 2.0 * PI, &b) == CURV2D_OK);
        CHECK_APPROX(a.x, b.x, 1e-9);
        CHECK_APPROX(a.y, b.y, 1e-9);
    }

    /* --- non-finite parameter is surfaced --- */
    CHECK(curv2d_curve_evaluate(c, INFINITY, &pt) == CURV2D_ERR_NON_FINITE);

    /* --- NULL arguments to evaluate --- */
    CHECK(curv2d_curve_evaluate(NULL, 0.0, &pt) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_evaluate(c, 0.0, NULL) == CURV2D_ERR_NULL_POINTER);

    /* done with the main curve */
    curv2d_curve_destroy(c);
    c = NULL;

    /* --- constructor sets *out_curve to NULL on error --- */
    CHECK(curv2d_circle_create(&ok, &valid) == CURV2D_OK);
    c = valid; /* make the out-param non-NULL before a failing call */
    bad.cx = 0.0;
    bad.cy = 0.0;
    bad.r = 0.0;
    CHECK(curv2d_circle_create(&bad, &c) == CURV2D_ERR_DOMAIN);
    CHECK(c == NULL);
    curv2d_curve_destroy(valid);

    /* --- degenerate / invalid geometry --- */
    bad.r = -1.0;
    CHECK(curv2d_circle_create(&bad, &c) == CURV2D_ERR_DOMAIN);
    bad.r = NAN;
    CHECK(curv2d_circle_create(&bad, &c) == CURV2D_ERR_DOMAIN);
    bad.r = 1.0;
    bad.cx = INFINITY;
    CHECK(curv2d_circle_create(&bad, &c) == CURV2D_ERR_DOMAIN);

    /* --- NULL arguments to constructor --- */
    CHECK(curv2d_circle_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_circle_create(&ok, NULL) == CURV2D_ERR_NULL_POINTER);

    /* --- destroy(NULL) is safe --- */
    curv2d_curve_destroy(NULL);

    TEST_RETURN();
}
