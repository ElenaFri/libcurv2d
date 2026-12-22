/*
 * libcurv2d - curves/trochoid.c
 *
 * Hypotrochoid and epitrochoid implementations, plus their d == r special cases
 * (hypocycloid / epicycloid) and a rational-ratio period helper.
 *
 * Hypotrochoid:
 *   x(t) = (R - r) cos(t) + d cos(((R - r)/r) t)
 *   y(t) = (R - r) sin(t) - d sin(((R - r)/r) t)
 *
 * Epitrochoid:
 *   x(t) = (R + r) cos(t) - d cos(((R + r)/r) t)
 *   y(t) = (R + r) sin(t) - d sin(((R + r)/r) t)
 */
#include <curv2d/trochoid.h>

#include <math.h>

#include "internal/curve_internal.h"

static void curv2d_hypotrochoid_eval(const curv2d_curve_t *curve,
                                     double                t,
                                     curv2d_point_t       *out_point)
{
    const curv2d_hypotrochoid_params_t *p = &curve->params.hypotrochoid;
    const double base = curve->cached.hypotrochoid[0];  /* R - r, precomputed */
    const double ratio = curve->cached.hypotrochoid[1]; /* (R - r)/r, precomputed */

    out_point->x = base * cos(t) + p->d * cos(ratio * t);
    out_point->y = base * sin(t) - p->d * sin(ratio * t);
}

static void curv2d_epitrochoid_eval(const curv2d_curve_t *curve,
                                    double                t,
                                    curv2d_point_t       *out_point)
{
    const curv2d_epitrochoid_params_t *p = &curve->params.epitrochoid;
    const double base = curve->cached.epitrochoid[0];  /* R + r, precomputed */
    const double ratio = curve->cached.epitrochoid[1]; /* (R + r)/r, precomputed */

    out_point->x = base * cos(t) - p->d * cos(ratio * t);
    out_point->y = base * sin(t) - p->d * sin(ratio * t);
}

/* Shared parameter validation for both trochoid families. */
static curv2d_status_t curv2d_trochoid_validate(double R, double r, double d)
{
    if (!isfinite(R) || !isfinite(r) || !isfinite(d)) {
        return CURV2D_ERR_DOMAIN;
    }
    if (R <= 0.0 || r <= 0.0 || d < 0.0) {
        return CURV2D_ERR_DOMAIN;
    }
    return CURV2D_OK;
}

/* Builds a trochoid-family curve. The hypocycloid/epicycloid use the same eval
 * as their trochoid generalisation with d == r, distinguished only by `name`. */
static curv2d_status_t curv2d_build_hypotrochoid(double R, double r, double d,
                                                 const char *name,
                                                 curv2d_curve_t **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status = curv2d_trochoid_validate(R, r, d);
    if (status != CURV2D_OK) {
        return status;
    }
    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }
    curve->type = CURV2D_CURVE_HYPOTROCHOID;
    curve->name = name;
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_UNKNOWN;
    curve->eval = curv2d_hypotrochoid_eval;
    curve->params.hypotrochoid.R = R;
    curve->params.hypotrochoid.r = r;
    curve->params.hypotrochoid.d = d;
    /* Immutable curve: cache the eval constants once. */
    curve->cached.hypotrochoid[0] = R - r;
    curve->cached.hypotrochoid[1] = (R - r) / r;
    *out_curve = curve;
    return CURV2D_OK;
}

static curv2d_status_t curv2d_build_epitrochoid(double R, double r, double d,
                                                const char *name,
                                                curv2d_curve_t **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status = curv2d_trochoid_validate(R, r, d);
    if (status != CURV2D_OK) {
        return status;
    }
    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }
    curve->type = CURV2D_CURVE_EPITROCHOID;
    curve->name = name;
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_UNKNOWN;
    curve->eval = curv2d_epitrochoid_eval;
    curve->params.epitrochoid.R = R;
    curve->params.epitrochoid.r = r;
    curve->params.epitrochoid.d = d;
    /* Immutable curve: cache the eval constants once. */
    curve->cached.epitrochoid[0] = R + r;
    curve->cached.epitrochoid[1] = (R + r) / r;
    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_hypotrochoid_create(const curv2d_hypotrochoid_params_t *params,
                                           curv2d_curve_t                    **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    return curv2d_build_hypotrochoid(params->R, params->r, params->d,
                                     "hypotrochoid", out_curve);
}

curv2d_status_t curv2d_epitrochoid_create(const curv2d_epitrochoid_params_t *params,
                                          curv2d_curve_t                   **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    return curv2d_build_epitrochoid(params->R, params->r, params->d,
                                    "epitrochoid", out_curve);
}

curv2d_status_t curv2d_hypocycloid_create(const curv2d_hypocycloid_params_t *params,
                                          curv2d_curve_t                   **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    /* A hypocycloid is a hypotrochoid with d == r. */
    return curv2d_build_hypotrochoid(params->R, params->r, params->r,
                                     "hypocycloid", out_curve);
}

curv2d_status_t curv2d_epicycloid_create(const curv2d_epicycloid_params_t *params,
                                         curv2d_curve_t                  **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    /* An epicycloid is an epitrochoid with d == r. */
    return curv2d_build_epitrochoid(params->R, params->r, params->r,
                                    "epicycloid", out_curve);
}

curv2d_status_t curv2d_hypotrochoid_get_params(const curv2d_curve_t         *curve,
                                               curv2d_hypotrochoid_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->type != CURV2D_CURVE_HYPOTROCHOID) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.hypotrochoid;
    return CURV2D_OK;
}

curv2d_status_t curv2d_epitrochoid_get_params(const curv2d_curve_t        *curve,
                                              curv2d_epitrochoid_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->type != CURV2D_CURVE_EPITROCHOID) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.epitrochoid;
    return CURV2D_OK;
}

static long curv2d_gcd_long(long a, long b)
{
    while (b != 0) {
        long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

curv2d_status_t curv2d_trochoid_period_rational(long R_int, long r_int,
                                                curv2d_interval_t *out_domain,
                                                curv2d_closure_t  *out_closure)
{
    long g;
    long q;

    if (out_domain == NULL && out_closure == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (R_int <= 0 || r_int <= 0) {
        return CURV2D_ERR_INVALID_PARAM;
    }

    /* With R/r = p/q in lowest terms, the curve closes after q revolutions of
     * the base parameter, i.e. over t in [0, 2*pi*q]. q = r / gcd(R, r). */
    g = curv2d_gcd_long(R_int, r_int);
    q = r_int / g;

    if (out_domain != NULL) {
        out_domain->t_min = 0.0;
        out_domain->t_max = CURV2D_TWO_PI * (double)q;
    }
    if (out_closure != NULL) {
        *out_closure = CURV2D_CLOSURE_CLOSED;
    }
    return CURV2D_OK;
}
