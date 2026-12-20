#include <curv2d/curv2d.h>

#include <math.h>
#include <string.h>

#include "test_util.h"

#define PI 3.14159265358979323846

int main(void)
{
    const double cx = -2.0, cy = 0.5, a = 4.0, b = 1.5;
    curv2d_ellipse_params_t p = { cx, cy, a, b };
    curv2d_curve_t *c = NULL;
    curv2d_curve_t *valid = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;
    curv2d_ellipse_params_t bad;
    curv2d_ellipse_params_t ok = { 0.0, 0.0, 1.0, 1.0 };
    int i;

    /* --- valid creation --- */
    CHECK(curv2d_ellipse_create(&p, &c) == CURV2D_OK);
    CHECK(c != NULL);

    /* --- introspection --- */
    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_ELLIPSE);
    CHECK(strcmp(info.name, "ellipse") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_CLOSED);
    CHECK_APPROX(info.suggested_domain.t_max, 2.0 * PI, 1e-12);

    /* --- evaluation at known angles --- */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, cx + a, 1e-12);
    CHECK_APPROX(pt.y, cy, 1e-12);

    CHECK(curv2d_curve_evaluate(c, PI / 2.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, cx, 1e-12);
    CHECK_APPROX(pt.y, cy + b, 1e-12);

    /* --- invariant: ((x-cx)/a)^2 + ((y-cy)/b)^2 == 1 --- */
    for (i = 0; i < 720; ++i) {
        double t = (double)i * PI / 180.0;
        double nx, ny;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        nx = (pt.x - cx) / a;
        ny = (pt.y - cy) / b;
        CHECK_APPROX(nx * nx + ny * ny, 1.0, 1e-12);
    }

    /* done with the main curve */
    curv2d_curve_destroy(c);
    c = NULL;

    /* --- constructor sets *out_curve to NULL on error --- */
    CHECK(curv2d_ellipse_create(&ok, &valid) == CURV2D_OK);
    c = valid;
    bad.cx = 0.0;
    bad.cy = 0.0;
    bad.a = 0.0;
    bad.b = 1.0;
    CHECK(curv2d_ellipse_create(&bad, &c) == CURV2D_ERR_DOMAIN);
    CHECK(c == NULL);
    curv2d_curve_destroy(valid);

    /* --- degenerate / invalid geometry --- */
    bad.a = 1.0;
    bad.b = -0.5;
    CHECK(curv2d_ellipse_create(&bad, &c) == CURV2D_ERR_DOMAIN);
    bad.b = NAN;
    CHECK(curv2d_ellipse_create(&bad, &c) == CURV2D_ERR_DOMAIN);

    /* --- NULL arguments --- */
    CHECK(curv2d_ellipse_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_ellipse_create(&ok, NULL) == CURV2D_ERR_NULL_POINTER);

    TEST_RETURN();
}
