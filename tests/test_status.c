#include <curv2d/types.h>

#include <string.h>

#include "test_util.h"

int main(void)
{
    const curv2d_status_t codes[] = {
        CURV2D_OK, CURV2D_ERR_NULL_POINTER, CURV2D_ERR_INVALID_PARAM,
        CURV2D_ERR_DOMAIN, CURV2D_ERR_BUFFER_TOO_SMALL, CURV2D_ERR_NON_FINITE,
        CURV2D_ERR_OVERFLOW, CURV2D_ERR_ALLOC, CURV2D_ERR_TYPE_MISMATCH,
        CURV2D_ERR_UNSUPPORTED
    };
    const size_t n = sizeof(codes) / sizeof(codes[0]);
    size_t i;
    const char *s;

    /* CURV2D_OK must be zero so `if (status)` detects errors. */
    CHECK(CURV2D_OK == 0);

    for (i = 0; i < n; ++i) {
        s = curv2d_status_string(codes[i]);
        CHECK(s != NULL);
        CHECK(strlen(s) > 0);
    }

    /* Out-of-range value yields a generic, non-NULL string. */
    s = curv2d_status_string((curv2d_status_t)9999);
    CHECK(s != NULL);
    CHECK(strlen(s) > 0);

    TEST_RETURN();
}
