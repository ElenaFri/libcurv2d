/*
 * libcurv2d - core/curve.c
 *
 * Generic curve operations: allocation, evaluation, introspection, destruction,
 * and the family-agnostic sampling engine.
 */
#include <curv2d/curve.h>

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "internal/curve_internal.h"

/* Relative tolerance used by BY_STEP to snap span/step to an integer when the
 * step divides the span (near-)exactly. See API_DESIGN.md section 7.1. */
#define CURV2D_SAMPLE_EPS 1e-9

/* ---- Allocation ------------------------------------------------------------ */

/* Test-only fault injection (see curv2d_internal_inject_alloc_failure): when
 * set, the next curv2d_internal_curve_alloc() fails and the flag auto-resets.
 * Never part of the public API; tests run single-threaded, so no locking. */
static int curv2d_alloc_fail_once = 0;

void curv2d_internal_inject_alloc_failure(void)
{
    curv2d_alloc_fail_once = 1;
}

curv2d_curve_t *curv2d_internal_curve_alloc(void)
{
    curv2d_curve_t *curve;

    if (curv2d_alloc_fail_once) {
        curv2d_alloc_fail_once = 0;
        return NULL;
    }

    curve = (curv2d_curve_t *)calloc(1, sizeof(struct curv2d_curve));
    if (curve != NULL) {
        /* Identity transform (calloc already zeroed the off-diagonal terms). */
        curve->transform.m00 = 1.0;
        curve->transform.m11 = 1.0;
        curve->has_transform = 0;
    }
    return curve;
}

/* Applies the curve's affine transform to a point in place (no-op when the
 * transform is exactly the identity). */
void curv2d_internal_transform(const curv2d_curve_t *curve,
                               curv2d_point_t *out_point)
{
    if (curve->has_transform) {
        const curv2d_affine_t *m = &curve->transform;
        const double x = m->m00 * out_point->x + m->m01 * out_point->y + m->m02;
        const double y = m->m10 * out_point->x + m->m11 * out_point->y + m->m12;
        out_point->x = x;
        out_point->y = y;
    }
}

/* Evaluates the raw family point and applies the curve's affine transform. */
void curv2d_internal_eval(const curv2d_curve_t *curve,
                          double t, curv2d_point_t *out_point)
{
    curve->eval(curve, t, out_point);
    curv2d_internal_transform(curve, out_point);
}

/* ---- Introspection --------------------------------------------------------- */

curv2d_status_t curv2d_curve_get_info(const curv2d_curve_t *curve,
                                      curv2d_curve_info_t  *out_info)
{
    if (curve == NULL || out_info == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    out_info->type = curve->type;
    out_info->name = curve->name;
    out_info->suggested_domain = curve->suggested_domain;
    out_info->closure = curve->closure;
    return CURV2D_OK;
}

curv2d_curve_type_t curv2d_curve_type(const curv2d_curve_t *curve)
{
    /* Precondition: curve must be non-NULL (no error channel on this accessor). */
    return curve->type;
}

curv2d_status_t curv2d_curve_suggested_domain(const curv2d_curve_t *curve,
                                              curv2d_interval_t    *out_domain)
{
    if (curve == NULL || out_domain == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_domain = curve->suggested_domain;
    return CURV2D_OK;
}

/* ---- Evaluation ------------------------------------------------------------ */

curv2d_status_t curv2d_curve_evaluate(const curv2d_curve_t *curve,
                                      double                t,
                                      curv2d_point_t       *out_point)
{
    curv2d_point_t pt;

    if (curve == NULL || out_point == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }

    curv2d_internal_eval(curve, t, &pt);

    if (!isfinite(pt.x) || !isfinite(pt.y)) {
        return CURV2D_ERR_NON_FINITE;
    }

    *out_point = pt;
    return CURV2D_OK;
}

/* ---- Destruction ----------------------------------------------------------- */

void curv2d_curve_destroy(curv2d_curve_t *curve)
{
    free(curve); /* free(NULL) is well-defined and does nothing. */
}

/* ---- Sampling -------------------------------------------------------------- */

/* Largest point count we accept, expressed as a double that is both <= SIZE_MAX
 * and exactly representable (< 2^53). Converting a double at or above this bound
 * to size_t could be undefined or lossy, so we compare before casting. */
static double curv2d_internal_max_count_d(void)
{
    const double two_pow_53 = 9007199254740992.0; /* 2^53 */
    const double size_max_d = (double)SIZE_MAX;    /* may round up; only used when small */
    return (size_max_d < two_pow_53) ? size_max_d : two_pow_53;
}

/* Shared count computation and validation used by curv2d_sample_count, both
 * samplers and the bounding-box code, guaranteeing they never disagree. */
curv2d_status_t curv2d_internal_compute_count(
    const curv2d_sample_params_t *params, size_t *out_count)
{
    if (params == NULL || out_count == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }

    if (!isfinite(params->t_start) || !isfinite(params->t_end)) {
        return CURV2D_ERR_INVALID_PARAM;
    }

    switch (params->mode) {
    case CURV2D_SAMPLE_BY_COUNT:
        if (params->count == 0) {
            return CURV2D_ERR_INVALID_PARAM;
        }
        *out_count = params->count;
        return CURV2D_OK;

    case CURV2D_SAMPLE_BY_STEP: {
        double span;
        double ratio;
        double snapped;
        double n_as_double;

        if (!isfinite(params->step) || params->step <= 0.0) {
            return CURV2D_ERR_INVALID_PARAM;
        }
        if (params->t_end < params->t_start) {
            return CURV2D_ERR_INVALID_PARAM;
        }

        span = params->t_end - params->t_start; /* finite, >= 0 */
        ratio = span / params->step;            /* finite, >= 0 */

        snapped = ratio;
        if (fabs(ratio - round(ratio)) <= CURV2D_SAMPLE_EPS * fmax(1.0, fabs(ratio))) {
            snapped = round(ratio);
        }

        n_as_double = floor(snapped) + 1.0;

        /* Overflow guard BEFORE the double -> size_t conversion.
         * The negated form also rejects NaN. */
        if (!(n_as_double <= curv2d_internal_max_count_d())) {
            return CURV2D_ERR_OVERFLOW;
        }

        *out_count = (size_t)n_as_double;
        return CURV2D_OK;
    }

    default:
        return CURV2D_ERR_INVALID_PARAM; /* unknown mode */
    }
}

/* BY_COUNT stride between consecutive interior parameters: hoisted out of the
 * sampling loops so each point costs one multiply, not a divide. */
double curv2d_internal_count_stride(const curv2d_sample_params_t *params,
                                    size_t                       count)
{
    if (params->mode != CURV2D_SAMPLE_BY_COUNT || count < 2u) {
        return 0.0;
    }
    return (params->t_end - params->t_start) / (double)(count - 1u);
}

/* Computes the parameter value for sample index i (0 <= i < count). `stride`
 * must come from curv2d_internal_count_stride(params, count). */
double curv2d_internal_param_at(const curv2d_sample_params_t *params,
                                size_t count, size_t i, double stride)
{
    if (params->mode == CURV2D_SAMPLE_BY_COUNT) {
        if (count <= 1u || i == 0u) {
            return params->t_start;
        }
        if (i == count - 1u) {
            return params->t_end; /* exact endpoint, no FP drift */
        }
        /* Interior: within one ulp of i*(t_end - t_start)/(count - 1). */
        return params->t_start + (double)i * stride;
    } else {
        /* BY_STEP */
        double t = params->t_start + (double)i * params->step;
        if (i == count - 1u && t > params->t_end) {
            t = params->t_end; /* clamp: never exceed the final bound */
        }
        return t;
    }
}

curv2d_status_t curv2d_sample_count(const curv2d_sample_params_t *params,
                                    size_t                       *out_count)
{
    return curv2d_internal_compute_count(params, out_count);
}

curv2d_status_t curv2d_curve_sample(const curv2d_curve_t         *curve,
                                    const curv2d_sample_params_t *params,
                                    curv2d_point_t               *out_points,
                                    size_t                        capacity,
                                    size_t                       *out_count)
{
    size_t required = 0;
    size_t i;
    curv2d_status_t status;

    if (curve == NULL || params == NULL || out_count == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    /* out_points may be NULL only for a capacity == 0 sizing query. */
    if (out_points == NULL && capacity != 0) {
        return CURV2D_ERR_NULL_POINTER;
    }

    status = curv2d_internal_compute_count(params, &required);
    if (status != CURV2D_OK) {
        return status;
    }

    if (capacity < required) {
        *out_count = required; /* report needed size; do not touch out_points */
        return CURV2D_ERR_BUFFER_TOO_SMALL;
    }

    /* Fast path: uniform-grid batch evaluation (trig recurrence) for the
     * families that have a kernel, on grids whose double resolution is fine
     * enough to keep the recurrence faithful to the per-point reference
     * (see CURV2D_TRIG_FAST_T_MAX). */
    if (curve->batch != NULL && required > 1u
        && fmax(fabs(params->t_start), fabs(params->t_end))
               <= CURV2D_TRIG_FAST_T_MAX) {
        const double stride = (params->mode == CURV2D_SAMPLE_BY_COUNT)
            ? curv2d_internal_count_stride(params, required)
            : params->step;
        const size_t interior = required - 1u;

        /* Raw points for parameters t_start + i*stride, i in [0, interior). */
        curve->batch(curve, params->t_start, stride, interior, out_points);
        for (i = 0; i < interior; ++i) {
            curv2d_internal_transform(curve, &out_points[i]);
            if (!isfinite(out_points[i].x) || !isfinite(out_points[i].y)) {
                *out_count = i; /* documented partial result: finite prefix */
                return CURV2D_ERR_NON_FINITE;
            }
        }

        /* The final parameter is pinned by the mode conventions (t_end for
         * BY_COUNT, the clamped value for BY_STEP): evaluate it exactly,
         * never via the recurrence. */
        {
            const double t_last =
                curv2d_internal_param_at(params, required, interior, stride);
            curv2d_point_t pt;
            curv2d_internal_eval(curve, t_last, &pt);
            if (!isfinite(pt.x) || !isfinite(pt.y)) {
                *out_count = interior;
                return CURV2D_ERR_NON_FINITE;
            }
            out_points[interior] = pt;
        }
        *out_count = required;
        return CURV2D_OK;
    }

    /* Generic per-point path (reference implementation). */
    {
        const double stride = curv2d_internal_count_stride(params, required);
        for (i = 0; i < required; ++i) {
            double t = curv2d_internal_param_at(params, required, i, stride);
            curv2d_point_t pt;
            curv2d_internal_eval(curve, t, &pt);
            if (!isfinite(pt.x) || !isfinite(pt.y)) {
                *out_count = i; /* documented partial result: finite prefix length */
                return CURV2D_ERR_NON_FINITE;
            }
            out_points[i] = pt;
        }
    }

    *out_count = required;
    return CURV2D_OK;
}

curv2d_status_t curv2d_curve_sample_alloc(const curv2d_curve_t         *curve,
                                          const curv2d_sample_params_t *params,
                                          curv2d_point_buffer_t        *out_buffer)
{
    size_t required = 0;
    size_t written = 0;
    curv2d_point_t *buf;
    curv2d_status_t status;

    if (out_buffer == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    out_buffer->points = NULL;
    out_buffer->count = 0;

    if (curve == NULL || params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }

    status = curv2d_internal_compute_count(params, &required);
    if (status != CURV2D_OK) {
        return status;
    }

    /* Guard the byte-size multiplication against size_t overflow. */
    if (required > SIZE_MAX / sizeof(curv2d_point_t)) {
        return CURV2D_ERR_OVERFLOW;
    }

    buf = (curv2d_point_t *)malloc(required * sizeof(curv2d_point_t));
    if (buf == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    /* All-or-nothing: on any error (including NON_FINITE) free and stay zeroed. */
    status = curv2d_curve_sample(curve, params, buf, required, &written);
    if (status != CURV2D_OK) {
        free(buf);
        return status;
    }

    out_buffer->points = buf;
    out_buffer->count = written;
    return CURV2D_OK;
}

void curv2d_point_buffer_free(curv2d_point_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }
    free(buffer->points);
    buffer->points = NULL;
    buffer->count = 0;
}
