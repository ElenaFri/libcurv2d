/*
 * libcurv2d - curv2d.h
 *
 * Umbrella header. Including this gives access to the whole public API shipped
 * in the current milestone.
 *
 * NOTE: this header includes ONLY the family headers that actually exist in the
 * current milestone. It currently ships circle, ellipse, the trochoids and the
 * spirals, plus affine transforms and bounding boxes.
 */
#ifndef CURV2D_CURV2D_H
#define CURV2D_CURV2D_H

#define CURV2D_VERSION_MAJOR 0
#define CURV2D_VERSION_MINOR 1
#define CURV2D_VERSION_PATCH 0

/* Encoded as MMmmpp for easy numeric comparison, e.g. 0.1.0 -> 100. */
#define CURV2D_VERSION \
    (CURV2D_VERSION_MAJOR * 10000 + CURV2D_VERSION_MINOR * 100 + CURV2D_VERSION_PATCH)

#include <curv2d/types.h>
#include <curv2d/curve.h>
#include <curv2d/circle.h>
#include <curv2d/ellipse.h>
#include <curv2d/trochoid.h>
#include <curv2d/spiral.h>
#include <curv2d/transform.h>
#include <curv2d/bounds.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns the library version as a static string, e.g. "0.1.0".
 * The returned string is owned by the library and must not be freed. */
const char *curv2d_version_string(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_CURV2D_H */
