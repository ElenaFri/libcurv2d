#include <curv2d/curv2d.h>

#include <string.h>

#include "test_util.h"

int main(void)
{
    CHECK(strcmp(curv2d_version_string(), "0.1.0") == 0);
    CHECK(CURV2D_VERSION_MAJOR == 0);
    CHECK(CURV2D_VERSION_MINOR == 1);
    CHECK(CURV2D_VERSION_PATCH == 0);
    CHECK(CURV2D_VERSION == 100);
    TEST_RETURN();
}
