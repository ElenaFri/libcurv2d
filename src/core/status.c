/*
 * libcurv2d - core/status.c
 *
 * Human-readable descriptions for status codes.
 */
#include <curv2d/types.h>

const char *curv2d_status_string(curv2d_status_t status)
{
    switch (status) {
    case CURV2D_OK:
        return "success";
    case CURV2D_ERR_NULL_POINTER:
        return "a required pointer argument was NULL";
    case CURV2D_ERR_INVALID_PARAM:
        return "a structurally invalid argument was provided";
    case CURV2D_ERR_DOMAIN:
        return "a geometric parameter is mathematically invalid";
    case CURV2D_ERR_BUFFER_TOO_SMALL:
        return "the provided buffer is too small for the requested points";
    case CURV2D_ERR_NON_FINITE:
        return "a computation produced a non-finite result (NaN or Inf)";
    case CURV2D_ERR_OVERFLOW:
        return "a size or count computation would overflow";
    case CURV2D_ERR_ALLOC:
        return "memory allocation failed";
    case CURV2D_ERR_TYPE_MISMATCH:
        return "the operation does not apply to this curve family";
    case CURV2D_ERR_UNSUPPORTED:
        return "the requested feature is not supported";
    }
    return "unknown error";
}
