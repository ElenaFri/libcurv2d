/*
 * libcurv2d - types.h
 *
 * Fundamental value types and the library-wide status (error) enumeration.
 * See docs/API_DESIGN.md sections 3 for the full contract.
 */
#ifndef CURV2D_TYPES_H
#define CURV2D_TYPES_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A point in the 2D plane.
 *
 * An array of curv2d_point_t is layout-compatible with a flat double[2*n]
 * array (x0, y0, x1, y1, ...), so bindings may reinterpret a sampled buffer
 * without copying. */
typedef struct {
    double x;
    double y;
} curv2d_point_t;

/* A closed parameter interval [t_min, t_max].
 *
 * Used both for a curve's suggested default domain and for a caller's chosen
 * sampling interval; these are distinct concepts (see API_DESIGN.md section 7). */
typedef struct {
    double t_min;
    double t_max;
} curv2d_interval_t;

/* The single error-reporting mechanism for the whole library.
 *
 * CURV2D_OK is guaranteed to be 0, so testing `if (status)` detects any error.
 * New codes are only ever appended; existing values never change. */
typedef enum {
    CURV2D_OK = 0,               /* Success. */
    CURV2D_ERR_NULL_POINTER,     /* A required pointer argument was NULL. */
    CURV2D_ERR_INVALID_PARAM,    /* Structurally invalid, non-geometric argument
                                    (e.g. count == 0, step <= 0, t_end < t_start
                                    in BY_STEP, non-finite t_start/t_end/step). */
    CURV2D_ERR_DOMAIN,           /* Geometrically invalid parameter (e.g. radius
                                    <= 0, r == 0 in a trochoid, or a non-finite
                                    geometric parameter). */
    CURV2D_ERR_BUFFER_TOO_SMALL, /* Caller buffer capacity < required points. */
    CURV2D_ERR_NON_FINITE,       /* A computation produced NaN or Inf. */
    CURV2D_ERR_OVERFLOW,         /* A size/count computation would overflow
                                    size_t. */
    CURV2D_ERR_ALLOC,            /* Library-managed allocation failed. */
    CURV2D_ERR_TYPE_MISMATCH,    /* A family-specific accessor was called on a
                                    curve of a different family. */
    CURV2D_ERR_UNSUPPORTED       /* Feature not implemented / not available. */
} curv2d_status_t;

/* The family of a curve. New families are appended; existing values never
 * change. */
typedef enum {
    CURV2D_CURVE_CIRCLE = 0,
    CURV2D_CURVE_ELLIPSE,
    CURV2D_CURVE_HYPOTROCHOID,
    CURV2D_CURVE_EPITROCHOID,
    CURV2D_CURVE_SPIRAL
} curv2d_curve_type_t;

/* Whether a curve forms a closed loop is an exact analytic property; it may
 * also be unknown (the library does not infer rationality from floating-point
 * ratios). See API_DESIGN.md section 7. */
typedef enum {
    CURV2D_CLOSURE_UNKNOWN = 0, /* Not determined by the library (default). */
    CURV2D_CLOSURE_OPEN,        /* Proven open over the suggested domain. */
    CURV2D_CLOSURE_CLOSED       /* Proven closed over the suggested domain. */
} curv2d_closure_t;

/* Returns a static, human-readable description of a status code.
 * Never returns NULL (returns a generic string for out-of-range values).
 * The returned string is owned by the library and must not be freed. */
const char *curv2d_status_string(curv2d_status_t status);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_TYPES_H */
