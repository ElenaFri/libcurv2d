/*
 * libcurv2d - core/trig.c
 *
 * Shared trigonometric kernel for the four "trig families" (circle, ellipse,
 * hypotrochoid, epitrochoid). Instead of one eval function per family, every
 * trig family expresses its raw point as a fixed linear combination of
 * cos/sin at t and (for trochoids) at k*t:
 *
 *   x = x0 + ax1*cos(t) + ax2*sin(t) + ax3*cos(k t) + ax4*sin(k t)
 *   y = y0 + ay1*cos(t) + ay2*sin(t) + ay3*cos(k t) + ay4*sin(k t)
 *
 * The coefficients are precomputed once at construction (curves are
 * immutable), which also removes the per-point (R-r)/r divide the trochoid
 * evaluation used to perform. Adding zero coefficients never changes a
 * value, so the kernel reproduces the historical per-family formulas
 * bit-for-bit.
 *
 * curv2d_trig_batch is the sampling hot path: on a uniform parameter grid the
 * (cos, sin) pairs are advanced with the angle-addition theorem instead of
 * calling libm per point. The recurrence drifts, so it is re-anchored with
 * exact libm calls every CURV2D_TRIG_ANCHOR_EVERY points, bounding the
 * deviation from direct evaluation to a few 1e-14 (relative). The generic
 * per-point loop (src/core/curve.c) remains the reference path and the
 * fallback for families without a kernel and for extreme parameter grids.
 */
#include <math.h>

#include "internal/curve_internal.h"

/* Recurrence segment length: exact re-anchor every N points. Cost: 2-4 libm
 * calls per N points (amortised ~3%); error within a segment ~ N*eps. */
#define CURV2D_TRIG_ANCHOR_EVERY ((size_t)64)

/* ---- Coefficient initialisers -------------------------------------------- */

/* Single-angle families: x = cx + x_cos*cos(t), y = cy + y_sin*sin(t)
 * (circle: x_cos == y_sin == r; ellipse: x_cos == a, y_sin == b). */
void curv2d_internal_trig_init_single(curv2d_curve_t *curve,
                                      double cx, double cy,
                                      double x_cos, double y_sin)
{
    curv2d_trig_coeffs_t *c = &curve->trig;

    c->x0 = cx;
    c->y0 = cy;
    c->ax1 = x_cos; c->ax2 = 0.0;  c->ax3 = 0.0; c->ax4 = 0.0;
    c->ay1 = 0.0;   c->ay2 = y_sin; c->ay3 = 0.0; c->ay4 = 0.0;
    c->k = 0.0;
    c->has_k = 0;
}

/* Trochoids: x = base*cos(t) + dx*cos(k t), y = base*sin(t) - d*sin(k t),
 * with dx = +d (hypotrochoid) or -d (epitrochoid). */
void curv2d_internal_trig_init_trochoid(curv2d_curve_t *curve,
                                         double base, double ratio, double d,
                                         int epitrochoid)
{
    curv2d_trig_coeffs_t *c = &curve->trig;
    const double dx = epitrochoid ? -d : d;

    c->x0 = 0.0;
    c->y0 = 0.0;
    c->ax1 = base; c->ax2 = 0.0; c->ax3 = dx;  c->ax4 = 0.0;
    c->ay1 = 0.0;  c->ay2 = base; c->ay3 = 0.0; c->ay4 = -d;
    c->k = ratio;
    c->has_k = 1;
}

/* ---- Evaluation kernel ---------------------------------------------------- */

void curv2d_trig_eval(const curv2d_curve_t *curve,
                      double t, curv2d_point_t *out_point)
{
    const curv2d_trig_coeffs_t *c = &curve->trig;
    const double ct = cos(t);
    const double st = sin(t);
    double x = c->x0 + c->ax1 * ct + c->ax2 * st;
    double y = c->y0 + c->ay1 * ct + c->ay2 * st;

    if (c->has_k) {
        const double kt = c->k * t;
        const double ck = cos(kt);
        const double sk = sin(kt);
        x += c->ax3 * ck + c->ax4 * sk;
        y += c->ay3 * ck + c->ay4 * sk;
    }
    out_point->x = x;
    out_point->y = y;
}

/* ---- Batch fast path ------------------------------------------------------ */

void curv2d_trig_batch(const curv2d_curve_t *curve,
                       double t_start, double stride, size_t count,
                       curv2d_point_t *out_points)
{
    const curv2d_trig_coeffs_t *c = &curve->trig;
    const int has_k = c->has_k;
    const double k = c->k;
    /* Step multipliers of the angle-addition recurrence. */
    const double cd = cos(stride);
    const double sd = sin(stride);
    const double ck_step = has_k ? cos(k * stride) : 0.0;
    const double sk_step = has_k ? sin(k * stride) : 0.0;
    size_t i = 0;

    while (i < count) {
        /* Exact anchor on the double grid, then at most
         * CURV2D_TRIG_ANCHOR_EVERY recurrence steps before re-anchoring. */
        size_t seg = count - i;
        const double t0 = t_start + (double)i * stride;
        double c1 = cos(t0);
        double s1 = sin(t0);
        double c2 = has_k ? cos(k * t0) : 0.0;
        double s2 = has_k ? sin(k * t0) : 0.0;
        size_t j;

        if (seg > CURV2D_TRIG_ANCHOR_EVERY) {
            seg = CURV2D_TRIG_ANCHOR_EVERY;
        }
        for (j = 0; j < seg; ++j) {
            double x = c->x0 + c->ax1 * c1 + c->ax2 * s1;
            double y = c->y0 + c->ay1 * c1 + c->ay2 * s1;
            double nc;
            double ns;

            if (has_k) {
                x += c->ax3 * c2 + c->ax4 * s2;
                y += c->ay3 * c2 + c->ay4 * s2;
            }
            out_points[i + j].x = x;
            out_points[i + j].y = y;

            /* Advance to the next (cos, sin) pair: rotation by `stride`. */
            nc = c1 * cd - s1 * sd;
            ns = s1 * cd + c1 * sd;
            c1 = nc;
            s1 = ns;
            if (has_k) {
                nc = c2 * ck_step - s2 * sk_step;
                ns = s2 * ck_step + c2 * sk_step;
                c2 = nc;
                s2 = ns;
            }
        }
        i += seg;
    }
}
