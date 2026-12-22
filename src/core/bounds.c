/*
 * libcurv2d - core/bounds.c
 *
 * Axis-aligned bounding boxes: exact (dispatched to a per-family function) and
 * sampled (generic).
 */
#include <curv2d/bounds.h>

#include <math.h>

#include "internal/curve_internal.h"

curv2d_status_t curv2d_curve_bounds_exact(const curv2d_curve_t *curve,
                                          curv2d_bounds_t      *out_bounds)
{
    if (curve == NULL || out_bounds == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->bounds_exact == NULL) {
        return CURV2D_ERR_UNSUPPORTED;
    }
    return curve->bounds_exact(curve, out_bounds);
}

curv2d_status_t curv2d_curve_bounds_sampled(const curv2d_curve_t         *curve,
                                            const curv2d_sample_params_t *params,
                                            curv2d_bounds_t              *out_bounds)
{
    size_t count = 0;
    size_t i;
    curv2d_status_t status;
    double min_x = 0.0, min_y = 0.0, max_x = 0.0, max_y = 0.0;

    if (curve == NULL || params == NULL || out_bounds == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }

    status = curv2d_internal_compute_count(params, &count);
    if (status != CURV2D_OK) {
        return status;
    }

    {
        const double stride = curv2d_internal_count_stride(params, count);
        /* The conventions guarantee count >= 1. */
        for (i = 0; i < count; ++i) {
            double t = curv2d_internal_param_at(params, count, i, stride);
            curv2d_point_t pt;
            curv2d_internal_eval(curve, t, &pt);
            if (!isfinite(pt.x) || !isfinite(pt.y)) {
                return CURV2D_ERR_NON_FINITE;
            }
            if (i == 0) {
                min_x = max_x = pt.x;
                min_y = max_y = pt.y;
            } else {
                /* Branchless min/max (compiles to minsd/maxsd on x86).
                 * No NaN can reach here: finiteness was checked above. */
                min_x = fmin(min_x, pt.x);
                max_x = fmax(max_x, pt.x);
                min_y = fmin(min_y, pt.y);
                max_y = fmax(max_y, pt.y);
            }
        }
    }

    out_bounds->min.x = min_x;
    out_bounds->min.y = min_y;
    out_bounds->max.x = max_x;
    out_bounds->max.y = max_y;
    return CURV2D_OK;
}
