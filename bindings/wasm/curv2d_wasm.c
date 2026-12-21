/*
 * libcurv2d - bindings/wasm/curv2d_wasm.c
 *
 * Thin WebAssembly shim over the public libcurv2d C API. Its only job is to make
 * the API comfortable to call from JavaScript and to minimise JS <-> WASM
 * crossings:
 *
 *   - creation functions return the opaque handle directly (NULL on failure),
 *     instead of the out-parameter convention used by the core API;
 *   - sampling writes straight into WASM linear memory, which JavaScript can read
 *     as a zero-copy Float64Array view (curv2d_point_t is two contiguous
 *     doubles).
 *
 * No browser/OS specifics live here, and nothing here leaks back into the core
 * library.
 */
#include <stddef.h>

#include <curv2d/curv2d.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
/* Allows host compilation (e.g. a GCC syntax check) without Emscripten. */
#define EMSCRIPTEN_KEEPALIVE
#endif

/* ---- Creation (return the handle, or NULL on failure) ------------------- */

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_circle_create(double cx, double cy, double r)
{
    curv2d_circle_params_t p;
    curv2d_curve_t *curve = NULL;
    p.cx = cx;
    p.cy = cy;
    p.r = r;
    curv2d_circle_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_ellipse_create(double cx, double cy, double a, double b)
{
    curv2d_ellipse_params_t p;
    curv2d_curve_t *curve = NULL;
    p.cx = cx;
    p.cy = cy;
    p.a = a;
    p.b = b;
    curv2d_ellipse_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_hypotrochoid_create(double R, double r, double d)
{
    curv2d_hypotrochoid_params_t p;
    curv2d_curve_t *curve = NULL;
    p.R = R;
    p.r = r;
    p.d = d;
    curv2d_hypotrochoid_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_epitrochoid_create(double R, double r, double d)
{
    curv2d_epitrochoid_params_t p;
    curv2d_curve_t *curve = NULL;
    p.R = R;
    p.r = r;
    p.d = d;
    curv2d_epitrochoid_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_spiral_archimedean_create(double cx, double cy,
                                                      double a, double b,
                                                      double theta_min,
                                                      double theta_max)
{
    curv2d_spiral_archimedean_params_t p;
    curv2d_curve_t *curve = NULL;
    p.cx = cx;
    p.cy = cy;
    p.a = a;
    p.b = b;
    p.theta_min = theta_min;
    p.theta_max = theta_max;
    curv2d_spiral_archimedean_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_spiral_logarithmic_create(double cx, double cy,
                                                      double a, double b,
                                                      double theta_min,
                                                      double theta_max)
{
    curv2d_spiral_logarithmic_params_t p;
    curv2d_curve_t *curve = NULL;
    p.cx = cx;
    p.cy = cy;
    p.a = a;
    p.b = b;
    p.theta_min = theta_min;
    p.theta_max = theta_max;
    curv2d_spiral_logarithmic_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_hypocycloid_create(double R, double r)
{
    curv2d_hypocycloid_params_t p;
    curv2d_curve_t *curve = NULL;
    p.R = R;
    p.r = r;
    curv2d_hypocycloid_create(&p, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_epicycloid_create(double R, double r)
{
    curv2d_epicycloid_params_t p;
    curv2d_curve_t *curve = NULL;
    p.R = R;
    p.r = r;
    curv2d_epicycloid_create(&p, &curve);
    return curve;
}

/* Creates a new curve applying the affine transform [m00..m12] to `base`.
 * Returns the new handle (or NULL on failure). */
EMSCRIPTEN_KEEPALIVE
curv2d_curve_t *curv2d_wasm_transformed_create(const curv2d_curve_t *base,
                                               double m00, double m01, double m02,
                                               double m10, double m11, double m12)
{
    curv2d_affine_t m;
    curv2d_curve_t *curve = NULL;
    m.m00 = m00;
    m.m01 = m01;
    m.m02 = m02;
    m.m10 = m10;
    m.m11 = m11;
    m.m12 = m12;
    curv2d_curve_transformed_create(base, &m, &curve);
    return curve;
}

EMSCRIPTEN_KEEPALIVE
void curv2d_wasm_destroy(curv2d_curve_t *curve)
{
    curv2d_curve_destroy(curve);
}

/* ---- Evaluation -------------------------------------------------------- */

/* Writes x,y into out_xy[0..1]. Returns the curv2d_status_t as an int. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_evaluate(const curv2d_curve_t *curve, double t, double *out_xy)
{
    curv2d_point_t pt;
    curv2d_status_t status = curv2d_curve_evaluate(curve, t, &pt);
    if (status == CURV2D_OK) {
        out_xy[0] = pt.x;
        out_xy[1] = pt.y;
    }
    return (int)status;
}

/* Writes [type, closure, t_min, t_max] into out4[0..3]. Returns status. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_get_info(const curv2d_curve_t *curve, double *out4)
{
    curv2d_curve_info_t info;
    curv2d_status_t status = curv2d_curve_get_info(curve, &info);
    if (status == CURV2D_OK) {
        out4[0] = (double)info.type;
        out4[1] = (double)info.closure;
        out4[2] = info.suggested_domain.t_min;
        out4[3] = info.suggested_domain.t_max;
    }
    return (int)status;
}

/* ---- Sampling ---------------------------------------------------------- */

/* Computes the point count for these params, into *out_count. Returns status. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_sample_count(int mode, double t_start, double t_end,
                             size_t count, double step, size_t *out_count)
{
    curv2d_sample_params_t sp;
    sp.mode = (curv2d_sample_mode_t)mode;
    sp.t_start = t_start;
    sp.t_end = t_end;
    sp.count = count;
    sp.step = step;
    return (int)curv2d_sample_count(&sp, out_count);
}

/* Samples into a caller-provided buffer of `capacity` points (2*capacity
 * doubles). Writes the number of points produced into *out_count. Returns
 * status. This is the allocation-free path the animation loop should use. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_sample_into(const curv2d_curve_t *curve, int mode,
                            double t_start, double t_end, size_t count,
                            double step, curv2d_point_t *out_points,
                            size_t capacity, size_t *out_count)
{
    curv2d_sample_params_t sp;
    sp.mode = (curv2d_sample_mode_t)mode;
    sp.t_start = t_start;
    sp.t_end = t_end;
    sp.count = count;
    sp.step = step;
    return (int)curv2d_curve_sample(curve, &sp, out_points, capacity, out_count);
}

/* Library-managed sampling: returns a pointer to the point buffer (NULL on
 * failure) and writes the count into *out_count. Release it with
 * curv2d_wasm_free_points. */
EMSCRIPTEN_KEEPALIVE
curv2d_point_t *curv2d_wasm_sample_alloc(const curv2d_curve_t *curve, int mode,
                                         double t_start, double t_end,
                                         size_t count, double step,
                                         size_t *out_count)
{
    curv2d_sample_params_t sp;
    curv2d_point_buffer_t buffer;
    sp.mode = (curv2d_sample_mode_t)mode;
    sp.t_start = t_start;
    sp.t_end = t_end;
    sp.count = count;
    sp.step = step;
    if (curv2d_curve_sample_alloc(curve, &sp, &buffer) != CURV2D_OK) {
        if (out_count != NULL) {
            *out_count = 0;
        }
        return NULL;
    }
    if (out_count != NULL) {
        *out_count = buffer.count;
    }
    return buffer.points;
}

EMSCRIPTEN_KEEPALIVE
void curv2d_wasm_free_points(curv2d_point_t *points)
{
    curv2d_point_buffer_t buffer;
    buffer.points = points;
    buffer.count = 0;
    curv2d_point_buffer_free(&buffer);
}

/* ---- Bounding boxes ---------------------------------------------------- */

/* Writes [min.x, min.y, max.x, max.y] into out4. Returns status. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_bounds_exact(const curv2d_curve_t *curve, double *out4)
{
    curv2d_bounds_t b;
    curv2d_status_t status = curv2d_curve_bounds_exact(curve, &b);
    if (status == CURV2D_OK) {
        out4[0] = b.min.x;
        out4[1] = b.min.y;
        out4[2] = b.max.x;
        out4[3] = b.max.y;
    }
    return (int)status;
}

EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_bounds_sampled(const curv2d_curve_t *curve, int mode,
                               double t_start, double t_end, size_t count,
                               double step, double *out4)
{
    curv2d_sample_params_t sp;
    curv2d_bounds_t b;
    curv2d_status_t status;
    sp.mode = (curv2d_sample_mode_t)mode;
    sp.t_start = t_start;
    sp.t_end = t_end;
    sp.count = count;
    sp.step = step;
    status = curv2d_curve_bounds_sampled(curve, &sp, &b);
    if (status == CURV2D_OK) {
        out4[0] = b.min.x;
        out4[1] = b.min.y;
        out4[2] = b.max.x;
        out4[3] = b.max.y;
    }
    return (int)status;
}

/* ---- Misc -------------------------------------------------------------- */

/* Exact closing domain for an integer-ratio trochoid. Writes
 * [t_min, t_max, closure] into out3. Returns status. */
EMSCRIPTEN_KEEPALIVE
int curv2d_wasm_trochoid_period_rational(int R_int, int r_int, double *out3)
{
    curv2d_interval_t dom;
    curv2d_closure_t cl;
    curv2d_status_t status =
        curv2d_trochoid_period_rational((long)R_int, (long)r_int, &dom, &cl);
    if (status == CURV2D_OK) {
        out3[0] = dom.t_min;
        out3[1] = dom.t_max;
        out3[2] = (double)cl;
    }
    return (int)status;
}

EMSCRIPTEN_KEEPALIVE
const char *curv2d_wasm_version(void)
{
    return curv2d_version_string();
}

EMSCRIPTEN_KEEPALIVE
const char *curv2d_wasm_status_string(int status)
{
    return curv2d_status_string((curv2d_status_t)status);
}
