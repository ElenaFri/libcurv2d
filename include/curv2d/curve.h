/*
 * libcurv2d - curve.h
 *
 * The generic curve interface: the opaque curve handle, evaluation,
 * introspection, destruction, and sampling (both memory modes).
 * See docs/API_DESIGN.md sections 4 and 7 for the full contract.
 */
#ifndef CURV2D_CURVE_H
#define CURV2D_CURVE_H

#include <stddef.h>

#include <curv2d/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque curve handle.
 *
 * The concrete definition is private to the implementation. A curve is created
 * by a curv2d_<family>_create() function, is immutable afterwards, and must be
 * released by exactly one call to curv2d_curve_destroy(). */
typedef struct curv2d_curve curv2d_curve_t;

/* Read-only description of a curve. */
typedef struct {
    curv2d_curve_type_t type;             /* Which family. */
    const char         *name;             /* Static name, e.g. "circle". Never
                                             NULL, never to be freed. */
    curv2d_interval_t   suggested_domain; /* A convenient DEFAULT sampling
                                             interval, NOT a constraint:
                                             evaluation is valid for any real t. */
    curv2d_closure_t    closure;          /* Exact analytic closure, or UNKNOWN. */
} curv2d_curve_info_t;

/* Fills *out_info with the curve's description.
 * Returns CURV2D_OK, or CURV2D_ERR_NULL_POINTER if curve or out_info is NULL. */
curv2d_status_t curv2d_curve_get_info(const curv2d_curve_t *curve,
                                      curv2d_curve_info_t  *out_info);

/* Returns the curve's family. The curve must be non-NULL. */
curv2d_curve_type_t curv2d_curve_type(const curv2d_curve_t *curve);

/* Writes the curve's suggested (default) sampling domain to *out_domain.
 * Returns CURV2D_OK, or CURV2D_ERR_NULL_POINTER if curve or out_domain is NULL. */
curv2d_status_t curv2d_curve_suggested_domain(const curv2d_curve_t *curve,
                                              curv2d_interval_t    *out_domain);

/* Evaluates the curve at parameter t, writing the point to *out_point.
 * t is accepted over the whole real line (never clamped to suggested_domain).
 * Returns:
 *   CURV2D_OK                : success,
 *   CURV2D_ERR_NULL_POINTER  : curve or out_point is NULL,
 *   CURV2D_ERR_NON_FINITE    : the computed result is not finite
 *                              (*out_point is not written in this case). */
curv2d_status_t curv2d_curve_evaluate(const curv2d_curve_t *curve,
                                      double                t,
                                      curv2d_point_t       *out_point);

/* Releases a curve created by any curv2d_<family>_create function.
 * Passing NULL is a no-op. After this call the pointer is dangling. */
void curv2d_curve_destroy(curv2d_curve_t *curve);

/* ---- Sampling -------------------------------------------------------------- */

/* How a parameter interval is discretised into sample points. */
typedef enum {
    CURV2D_SAMPLE_BY_COUNT = 0, /* Exactly `count` points over [t_start, t_end],
                                   including both endpoints. */
    CURV2D_SAMPLE_BY_STEP       /* Points at t_start + i*step, never exceeding
                                   t_end. */
} curv2d_sample_mode_t;

/* Parameters controlling a sampling request. */
typedef struct {
    curv2d_sample_mode_t mode;
    double               t_start;
    double               t_end;
    size_t               count;  /* Used when mode == CURV2D_SAMPLE_BY_COUNT. */
    double               step;   /* Used when mode == CURV2D_SAMPLE_BY_STEP. */
} curv2d_sample_params_t;

/* A library-allocated buffer of points (see curv2d_curve_sample_alloc). */
typedef struct {
    curv2d_point_t *points; /* Library-owned until freed. */
    size_t          count;  /* Number of valid points. */
} curv2d_point_buffer_t;

/* Computes the number of points a sample with these params would produce,
 * without touching any curve. Uses exactly the same arithmetic (and validation)
 * as the samplers, so a buffer sized from this is always exactly large enough.
 * Returns CURV2D_OK, CURV2D_ERR_NULL_POINTER (params/out_count NULL),
 * CURV2D_ERR_INVALID_PARAM, or CURV2D_ERR_OVERFLOW. */
curv2d_status_t curv2d_sample_count(const curv2d_sample_params_t *params,
                                    size_t                       *out_count);

/* Samples `curve` into a caller-provided buffer. The library never allocates.
 *
 * out_points : caller-owned array of at least `capacity` curv2d_point_t. May be
 *              NULL only when capacity == 0 (a pure sizing query).
 * capacity   : the buffer's size measured in POINTS (not bytes).
 * out_count  : receives the number of points WRITTEN (see below).
 *
 * Returns:
 *   CURV2D_OK                  : all required points were written;
 *                                *out_count == required (<= capacity).
 *   CURV2D_ERR_NULL_POINTER    : curve, params or out_count is NULL; or
 *                                out_points is NULL while capacity != 0.
 *   CURV2D_ERR_INVALID_PARAM   : invalid sample params.
 *   CURV2D_ERR_OVERFLOW        : the required count overflows size_t.
 *   CURV2D_ERR_BUFFER_TOO_SMALL: capacity < required count. *out_count is set to
 *                                the required count (so the caller can grow and
 *                                retry); out_points is NOT modified. A
 *                                capacity == 0 sizing query reports its needed
 *                                size this way.
 *   CURV2D_ERR_NON_FINITE      : a computed coordinate was NaN/Inf. A PARTIAL
 *                                result is kept: *out_count holds the number of
 *                                leading finite points written (indices
 *                                0 .. *out_count-1 are valid). */
curv2d_status_t curv2d_curve_sample(const curv2d_curve_t         *curve,
                                    const curv2d_sample_params_t *params,
                                    curv2d_point_t               *out_points,
                                    size_t                        capacity,
                                    size_t                       *out_count);

/* Allocates exactly the needed buffer and samples into it.
 * On success returns CURV2D_OK and *out_buffer owns heap memory; release it
 * with curv2d_point_buffer_free. On ANY failure returns the error and zeroes
 * *out_buffer (points = NULL, count = 0) -- this path is all-or-nothing, so on
 * CURV2D_ERR_NON_FINITE the partial buffer is freed (use curv2d_curve_sample
 * with your own buffer if you want the valid prefix).
 * Possible errors: CURV2D_ERR_NULL_POINTER, CURV2D_ERR_INVALID_PARAM,
 * CURV2D_ERR_OVERFLOW, CURV2D_ERR_ALLOC, CURV2D_ERR_NON_FINITE. */
curv2d_status_t curv2d_curve_sample_alloc(const curv2d_curve_t         *curve,
                                          const curv2d_sample_params_t *params,
                                          curv2d_point_buffer_t        *out_buffer);

/* Frees a buffer produced by curv2d_curve_sample_alloc and zeroes the struct.
 * Passing NULL, or a zeroed/already-freed buffer, is a safe no-op. */
void curv2d_point_buffer_free(curv2d_point_buffer_t *buffer);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_CURVE_H */
