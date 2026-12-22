#include <curv2d/curv2d.h>

#include <math.h>
#include <string.h>

#include "test_util.h"

#define PI 3.14159265358979323846

static double dist_from_origin(curv2d_point_t p)
{
    return sqrt(p.x * p.x + p.y * p.y);
}

/* --- Hypotrochoid -------------------------------------------------------- */

static void test_hypotrochoid_basic(void)
{
    curv2d_hypotrochoid_params_t p = { 5.0, 3.0, 1.0 };
    curv2d_curve_t *c = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;

    CHECK(curv2d_hypotrochoid_create(&p, &c) == CURV2D_OK);
    CHECK(c != NULL);

    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_HYPOTROCHOID);
    CHECK(strcmp(info.name, "hypotrochoid") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_UNKNOWN); /* not auto-detected in v1 */
    CHECK_APPROX(info.suggested_domain.t_min, 0.0, 0.0);
    CHECK_APPROX(info.suggested_domain.t_max, 2.0 * PI, 1e-12);

    /* At t = 0: ((R - r) + d, 0). */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, (5.0 - 3.0) + 1.0, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    curv2d_curve_destroy(c);
}

static void test_hypotrochoid_envelope(void)
{
    /* Distance from the origin stays within [|(R-r)-d|, (R-r)+d]. */
    curv2d_hypotrochoid_params_t p = { 5.0, 3.0, 1.0 };
    curv2d_curve_t *c = NULL;
    const double r_max = (5.0 - 3.0) + 1.0; /* 3 */
    const double r_min = fabs((5.0 - 3.0) - 1.0); /* 1 */
    curv2d_point_t pt;
    int i;

    CHECK(curv2d_hypotrochoid_create(&p, &c) == CURV2D_OK);
    for (i = 0; i <= 4000; ++i) {
        double t = (double)i * (2.0 * PI) / 4000.0;
        double d;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        d = dist_from_origin(pt);
        CHECK(d <= r_max + 1e-9);
        CHECK(d >= r_min - 1e-9);
    }
    /* The maximum is reached exactly at t = 0. */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(dist_from_origin(pt), r_max, 1e-12);

    curv2d_curve_destroy(c);
}

static void test_hypotrochoid_degenerate_circle(void)
{
    /* d = 0 reduces the hypotrochoid to a circle of radius (R - r). */
    curv2d_hypotrochoid_params_t p = { 5.0, 3.0, 0.0 };
    curv2d_curve_t *c = NULL;
    curv2d_point_t pt;
    int i;

    CHECK(curv2d_hypotrochoid_create(&p, &c) == CURV2D_OK);
    for (i = 0; i < 360; ++i) {
        double t = (double)i * PI / 180.0;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        CHECK_APPROX(dist_from_origin(pt), 2.0, 1e-12);
    }
    curv2d_curve_destroy(c);
}

static void test_hypotrochoid_ellipse_case(void)
{
    /* For R = 2r the hypotrochoid is an ellipse with semi-axes (r+d), |r-d|. */
    curv2d_hypotrochoid_params_t p = { 2.0, 1.0, 0.5 };
    curv2d_curve_t *c = NULL;
    const double a = 1.0 + 0.5; /* 1.5 */
    const double b = fabs(1.0 - 0.5); /* 0.5 */
    curv2d_point_t pt;
    int i;

    CHECK(curv2d_hypotrochoid_create(&p, &c) == CURV2D_OK);
    for (i = 0; i < 720; ++i) {
        double t = (double)i * PI / 180.0;
        double nx, ny;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        nx = pt.x / a;
        ny = pt.y / b;
        CHECK_APPROX(nx * nx + ny * ny, 1.0, 1e-12);
    }
    curv2d_curve_destroy(c);
}

/* --- Epitrochoid --------------------------------------------------------- */

static void test_epitrochoid_basic(void)
{
    curv2d_epitrochoid_params_t p = { 5.0, 3.0, 1.0 };
    curv2d_curve_t *c = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;

    CHECK(curv2d_epitrochoid_create(&p, &c) == CURV2D_OK);
    CHECK(curv2d_curve_get_info(c, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_EPITROCHOID);
    CHECK(strcmp(info.name, "epitrochoid") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_UNKNOWN);

    /* At t = 0: ((R + r) - d, 0). */
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, (5.0 + 3.0) - 1.0, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    curv2d_curve_destroy(c);
}

static void test_epitrochoid_envelope_and_circle(void)
{
    curv2d_epitrochoid_params_t circle_case = { 5.0, 3.0, 0.0 };
    curv2d_epitrochoid_params_t p = { 5.0, 3.0, 1.0 };
    curv2d_curve_t *c = NULL;
    const double r_max = (5.0 + 3.0) + 1.0; /* 9 */
    const double r_min = fabs((5.0 + 3.0) - 1.0); /* 7 */
    curv2d_point_t pt;
    int i;

    /* d = 0 reduces the epitrochoid to a circle of radius (R + r). */
    CHECK(curv2d_epitrochoid_create(&circle_case, &c) == CURV2D_OK);
    for (i = 0; i < 360; ++i) {
        double t = (double)i * PI / 180.0;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        CHECK_APPROX(dist_from_origin(pt), 8.0, 1e-12);
    }
    curv2d_curve_destroy(c);

    /* Envelope [|(R+r)-d|, (R+r)+d]; minimum is reached exactly at t = 0. */
    CHECK(curv2d_epitrochoid_create(&p, &c) == CURV2D_OK);
    for (i = 0; i <= 4000; ++i) {
        double t = (double)i * (2.0 * PI) / 4000.0;
        double d;
        CHECK(curv2d_curve_evaluate(c, t, &pt) == CURV2D_OK);
        d = dist_from_origin(pt);
        CHECK(d <= r_max + 1e-9);
        CHECK(d >= r_min - 1e-9);
    }
    CHECK(curv2d_curve_evaluate(c, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(dist_from_origin(pt), r_min, 1e-12);
    curv2d_curve_destroy(c);
}

/* --- Validation ---------------------------------------------------------- */

static void test_invalid_params(void)
{
    curv2d_hypotrochoid_params_t h = { 5.0, 3.0, 1.0 };
    curv2d_epitrochoid_params_t e = { 5.0, 3.0, 1.0 };
    curv2d_curve_t *c = NULL;

    /* R <= 0 */
    h.R = 0.0;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    CHECK(c == NULL);
    h.R = 5.0;

    /* r <= 0 (also prevents division by zero in the (R-r)/r ratio) */
    h.r = 0.0;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    h.r = -1.0;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    h.r = 3.0;

    /* d < 0 and non-finite parameters */
    h.d = -0.5;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    h.d = NAN;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    h.d = 1.0;
    h.R = INFINITY;
    CHECK(curv2d_hypotrochoid_create(&h, &c) == CURV2D_ERR_DOMAIN);
    h.R = 5.0;

    /* NULL arguments */
    CHECK(curv2d_hypotrochoid_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_hypotrochoid_create(&h, NULL) == CURV2D_ERR_NULL_POINTER);

    /* Epitrochoid shares the same validation rules. */
    e.r = 0.0;
    CHECK(curv2d_epitrochoid_create(&e, &c) == CURV2D_ERR_DOMAIN);
    CHECK(c == NULL);
    e.r = 3.0;
    e.d = -1.0;
    CHECK(curv2d_epitrochoid_create(&e, &c) == CURV2D_ERR_DOMAIN);
    e.d = 1.0;
    CHECK(curv2d_epitrochoid_create(NULL, &c) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_epitrochoid_create(&e, NULL) == CURV2D_ERR_NULL_POINTER);
}

/* --- Numerical robustness for very large parameters ---------------------- */

static void test_large_parameter_nonfinite(void)
{
    /* With k = (R - r)/r = 2, a very large t makes k*t overflow to Inf, so
     * cos(k*t) becomes NaN: the library must surface this, not hide it. */
    curv2d_hypotrochoid_params_t p = { 3.0, 1.0, 1.0 };
    curv2d_curve_t *c = NULL;
    curv2d_point_t pt;
    curv2d_point_t buf[3];
    curv2d_point_buffer_t pb;
    curv2d_sample_params_t sp;
    size_t n = 0;

    CHECK(curv2d_hypotrochoid_create(&p, &c) == CURV2D_OK);

    /* Evaluation surfaces the non-finite result. */
    CHECK(curv2d_curve_evaluate(c, INFINITY, &pt) == CURV2D_ERR_NON_FINITE);
    CHECK(curv2d_curve_evaluate(c, 1.0e308, &pt) == CURV2D_ERR_NON_FINITE);

    /* Caller-buffer sampling keeps the finite prefix (partial result). */
    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 1.0e308;
    sp.count = 3; /* t = {0, 5e307, 1e308}; only the last is non-finite */
    sp.step = 0.0;
    CHECK(curv2d_curve_sample(c, &sp, buf, 3, &n) == CURV2D_ERR_NON_FINITE);
    CHECK(n == 2);
    CHECK(isfinite(buf[0].x) && isfinite(buf[0].y));
    CHECK(isfinite(buf[1].x) && isfinite(buf[1].y));

    /* The allocating variant is all-or-nothing on a non-finite result. */
    CHECK(curv2d_curve_sample_alloc(c, &sp, &pb) == CURV2D_ERR_NON_FINITE);
    CHECK(pb.points == NULL);
    CHECK(pb.count == 0);

    curv2d_curve_destroy(c);
}

/* --- Cycloids (trochoid d == r special case) ----------------------------- */

static void test_cycloids(void)
{
    curv2d_hypocycloid_params_t hp = { 4.0, 1.0 }; /* astroid-like */
    curv2d_epicycloid_params_t ep = { 3.0, 1.0 };
    curv2d_curve_t *hc = NULL;
    curv2d_curve_t *ec = NULL;
    curv2d_curve_info_t info;
    curv2d_point_t pt;
    curv2d_hypotrochoid_params_t hget;
    curv2d_epitrochoid_params_t eget;

    /* Hypocycloid: reports type HYPOTROCHOID, name "hypocycloid", d == r. */
    CHECK(curv2d_hypocycloid_create(&hp, &hc) == CURV2D_OK);
    CHECK(curv2d_curve_get_info(hc, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_HYPOTROCHOID);
    CHECK(strcmp(info.name, "hypocycloid") == 0);
    /* It must match the equivalent hypotrochoid with d = r exactly. */
    {
        curv2d_hypotrochoid_params_t tp = { 4.0, 1.0, 1.0 };
        curv2d_curve_t *equiv = NULL;
        curv2d_point_t a, b;
        int i;
        CHECK(curv2d_hypotrochoid_create(&tp, &equiv) == CURV2D_OK);
        for (i = 0; i < 100; ++i) {
            double t = (double)i * 0.1;
            CHECK(curv2d_curve_evaluate(hc, t, &a) == CURV2D_OK);
            CHECK(curv2d_curve_evaluate(equiv, t, &b) == CURV2D_OK);
            CHECK_APPROX(a.x, b.x, 1e-12);
            CHECK_APPROX(a.y, b.y, 1e-12);
        }
        curv2d_curve_destroy(equiv);
    }
    /* get_params on the hypocycloid yields d == r. */
    CHECK(curv2d_hypotrochoid_get_params(hc, &hget) == CURV2D_OK);
    CHECK_APPROX(hget.R, 4.0, 0.0);
    CHECK_APPROX(hget.r, 1.0, 0.0);
    CHECK_APPROX(hget.d, 1.0, 0.0);

    /* Epicycloid: type EPITROCHOID, name "epicycloid". t = 0 -> ((R+r)-d, 0). */
    CHECK(curv2d_epicycloid_create(&ep, &ec) == CURV2D_OK);
    CHECK(curv2d_curve_get_info(ec, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_EPITROCHOID);
    CHECK(strcmp(info.name, "epicycloid") == 0);
    CHECK(curv2d_curve_evaluate(ec, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, (3.0 + 1.0) - 1.0, 1e-12); /* (R+r)-d = 3 */
    CHECK_APPROX(pt.y, 0.0, 1e-12);
    CHECK(curv2d_epitrochoid_get_params(ec, &eget) == CURV2D_OK);
    CHECK_APPROX(eget.d, 1.0, 0.0);

    /* Invalid / NULL. */
    {
        curv2d_hypocycloid_params_t bad = { 0.0, 1.0 };
        curv2d_curve_t *out = NULL;
        CHECK(curv2d_hypocycloid_create(&bad, &out) == CURV2D_ERR_DOMAIN);
        CHECK(out == NULL);
        CHECK(curv2d_hypocycloid_create(NULL, &out) == CURV2D_ERR_NULL_POINTER);
        CHECK(curv2d_epicycloid_create(NULL, &out) == CURV2D_ERR_NULL_POINTER);
    }

    curv2d_curve_destroy(hc);
    curv2d_curve_destroy(ec);
}

static void test_get_params_mismatch(void)
{
    curv2d_epitrochoid_params_t ep = { 5.0, 3.0, 2.0 };
    curv2d_hypotrochoid_params_t hp_in = { 5.0, 3.0, 2.0 };
    curv2d_curve_t *c = NULL;
    curv2d_curve_t *h = NULL;
    curv2d_hypotrochoid_params_t hp;
    curv2d_epitrochoid_params_t eget;

    CHECK(curv2d_epitrochoid_create(&ep, &c) == CURV2D_OK);
    CHECK(curv2d_hypotrochoid_create(&hp_in, &h) == CURV2D_OK);
    /* An epitrochoid is not a hypotrochoid, and vice versa. */
    CHECK(curv2d_hypotrochoid_get_params(c, &hp) == CURV2D_ERR_TYPE_MISMATCH);
    CHECK(curv2d_epitrochoid_get_params(h, &eget) == CURV2D_ERR_TYPE_MISMATCH);
    CHECK(curv2d_hypotrochoid_get_params(NULL, &hp) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_hypotrochoid_get_params(c, NULL) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_epitrochoid_get_params(NULL, &eget) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_epitrochoid_get_params(c, NULL) == CURV2D_ERR_NULL_POINTER);
    curv2d_curve_destroy(c);
    curv2d_curve_destroy(h);
}

static void test_period_rational(void)
{
    curv2d_interval_t dom;
    curv2d_closure_t cl = CURV2D_CLOSURE_UNKNOWN;

    /* R:r = 5:3 (coprime) -> closes after 3 revolutions: [0, 6*pi]. */
    CHECK(curv2d_trochoid_period_rational(5, 3, &dom, &cl) == CURV2D_OK);
    CHECK_APPROX(dom.t_min, 0.0, 0.0);
    CHECK_APPROX(dom.t_max, 2.0 * PI * 3.0, 1e-12);
    CHECK(cl == CURV2D_CLOSURE_CLOSED);

    /* R:r = 4:2 -> reduces to 2:1 -> q = 1 -> [0, 2*pi]. */
    CHECK(curv2d_trochoid_period_rational(4, 2, &dom, NULL) == CURV2D_OK);
    CHECK_APPROX(dom.t_max, 2.0 * PI * 1.0, 1e-12);

    /* R:r = 6:4 -> reduces to 3:2 -> q = 2 -> [0, 4*pi]. */
    CHECK(curv2d_trochoid_period_rational(6, 4, &dom, NULL) == CURV2D_OK);
    CHECK_APPROX(dom.t_max, 2.0 * PI * 2.0, 1e-12);

    /* Invalid inputs. */
    CHECK(curv2d_trochoid_period_rational(0, 3, &dom, &cl) == CURV2D_ERR_INVALID_PARAM);
    CHECK(curv2d_trochoid_period_rational(5, -1, &dom, &cl) == CURV2D_ERR_INVALID_PARAM);
    CHECK(curv2d_trochoid_period_rational(5, 3, NULL, NULL) == CURV2D_ERR_NULL_POINTER);
}

int main(void)
{
    test_hypotrochoid_basic();
    test_hypotrochoid_envelope();
    test_hypotrochoid_degenerate_circle();
    test_hypotrochoid_ellipse_case();
    test_epitrochoid_basic();
    test_epitrochoid_envelope_and_circle();
    test_invalid_params();
    test_large_parameter_nonfinite();
    test_cycloids();
    test_get_params_mismatch();
    test_period_rational();
    TEST_RETURN();
}
