/*
 * libcurv2d - core/version.c
 *
 * Library version string, derived from the version macros so it never drifts.
 */
#include <curv2d/curv2d.h>

#define CURV2D_STR_HELPER(x) #x
#define CURV2D_STR(x) CURV2D_STR_HELPER(x)

const char *curv2d_version_string(void)
{
    return CURV2D_STR(CURV2D_VERSION_MAJOR) "."
           CURV2D_STR(CURV2D_VERSION_MINOR) "."
           CURV2D_STR(CURV2D_VERSION_PATCH);
}
