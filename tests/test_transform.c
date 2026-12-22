#include <curv2d/curv2d.h>

#include <math.h>
#include <string.h>

#include "test_util.h"

#define PI 3.14159265358979323846

/* --- Affine builders ----------------------------------------------------- */

static void test_affine_builders(void)
{
    curv2d_affine_t id = curv2d_affine_identity();
    CHECK_APPROX(id.m00, 1.0, 0.0);
    CHECK_APPROX(id.m11, 1.0, 0.0);
    CHECK_APPROX(id.m01, 0.0, 0.0);
    CHECK_APPROX(id.m02, 0.0, 0.0);

    /* multiply is associative with identity. */
    {
        curv2d_affine_t t = curv2d_affine_translation(3.0, -2.0);
        curv2d_affine_t r = curv2d_affine_multiply(t, id);
        CHECK_APPROX(r.m02, 3.0, 1e-12);
        CHECK_APPROX(r.m12, -2.0, 1e-12);
    }

    /* rotation by 90 degrees maps (1,0) -> (0,1). */
    {
        curv2d_affine_t rot = curv2d_affine_rotation(PI / 2.0);
        double x = rot.m00 * 1.0 + rot.m01 * 0.0 + rot.m02;
        double y = rot.m10 * 1.0 + rot.m11 * 0.0 + rot.m12;
        CHECK_APPROX(x, 0.0, 1e-12);
        CHECK_APPROX(y, 1.0, 1e-12);
    }

    /* composition order: multiply(A, B) applies B first, then A.
     * Here: scale by 2 first, then translate by (1,0). Point (1,0) -> (3,0). */
    {
        curv2d_affine_t scale = curv2d_affine_scaling(2.0, 2.0);
        curv2d_affine_t trans = curv2d_affine_translation(1.0, 0.0);
        curv2d_affine_t m = curv2d_affine_multiply(trans, scale);
        double x = m.m00 * 1.0 + m.m01 * 0.0 + m.m02;
        double y = m.m10 * 1.0 + m.m11 * 0.0 + m.m12;
        CHECK_APPROX(x, 3.0, 1e-12);
        CHECK_APPROX(y, 0.0, 1e-12);
    }
}

/* --- Transformed curves -------------------------------------------------- */

static void test_translation(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 2.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;
    curv2d_affine_t t = curv2d_affine_translation(10.0, -5.0);
    curv2d_point_t pt;
    curv2d_curve_info_t info;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_OK);

    /* The transformed curve keeps the family/metadata of the base. */
    CHECK(curv2d_curve_get_info(moved, &info) == CURV2D_OK);
    CHECK(info.type == CURV2D_CURVE_CIRCLE);
    CHECK(strcmp(info.name, "circle") == 0);
    CHECK(info.closure == CURV2D_CLOSURE_CLOSED);

    /* Circle point at t=0 is (2,0); translated it is (12,-5). */
    CHECK(curv2d_curve_evaluate(moved, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 12.0, 1e-12);
    CHECK_APPROX(pt.y, -5.0, 1e-12);

    /* The base is unchanged (immutability). */
    CHECK(curv2d_curve_evaluate(base, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 2.0, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(moved);
}

static void test_base_independent_lifetime(void)
{
    /* Destroying the base must not affect the transformed copy. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *moved = NULL;
    curv2d_affine_t t = curv2d_affine_translation(5.0, 0.0);
    curv2d_point_t pt;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &t, &moved) == CURV2D_OK);
    curv2d_curve_destroy(base); /* moved must still work */

    CHECK(curv2d_curve_evaluate(moved, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 6.0, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    curv2d_curve_destroy(moved);
}

static void test_rotation_and_sampling(void)
{
    /* Rotate a unit circle by 90 degrees; every sampled point still has r=1. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *rotated = NULL;
    curv2d_affine_t rot = curv2d_affine_rotation(PI / 2.0);
    curv2d_point_t pt;
    curv2d_point_buffer_t pb;
    curv2d_sample_params_t sp;
    size_t i;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &rot, &rotated) == CURV2D_OK);

    /* (1,0) rotated 90 degrees -> (0,1). */
    CHECK(curv2d_curve_evaluate(rotated, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 0.0, 1e-12);
    CHECK_APPROX(pt.y, 1.0, 1e-12);

    sp.mode = CURV2D_SAMPLE_BY_COUNT;
    sp.t_start = 0.0;
    sp.t_end = 2.0 * PI;
    sp.count = 64;
    sp.step = 0.0;
    CHECK(curv2d_curve_sample_alloc(rotated, &sp, &pb) == CURV2D_OK);
    for (i = 0; i < pb.count; ++i) {
        CHECK_APPROX(sqrt(pb.points[i].x * pb.points[i].x
                          + pb.points[i].y * pb.points[i].y), 1.0, 1e-12);
    }
    curv2d_point_buffer_free(&pb);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(rotated);
}

static void test_composition_of_transforms(void)
{
    /* Wrapping a transformed curve again composes on the outside. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *scaled = NULL;
    curv2d_curve_t *scaled_then_moved = NULL;
    curv2d_affine_t scale = curv2d_affine_scaling(3.0, 3.0);
    curv2d_affine_t move = curv2d_affine_translation(1.0, 0.0);
    curv2d_point_t pt;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &scale, &scaled) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(scaled, &move, &scaled_then_moved) == CURV2D_OK);

    /* base(0) = (1,0); scaled -> (3,0); then moved -> (4,0). */
    CHECK(curv2d_curve_evaluate(scaled_then_moved, 0.0, &pt) == CURV2D_OK);
    CHECK_APPROX(pt.x, 4.0, 1e-12);
    CHECK_APPROX(pt.y, 0.0, 1e-12);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(scaled);
    curv2d_curve_destroy(scaled_then_moved);
}

static void test_identity_transform(void)
{
    /* An exact-identity transform must fold back to the untransformed fast
     * path: identical evaluation to the base curve. */
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *same = NULL;
    curv2d_affine_t id = curv2d_affine_identity();
    curv2d_point_t a, b;

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);
    CHECK(curv2d_curve_transformed_create(base, &id, &same) == CURV2D_OK);

    CHECK(curv2d_curve_evaluate(same, 0.7, &a) == CURV2D_OK);
    CHECK(curv2d_curve_evaluate(base, 0.7, &b) == CURV2D_OK);
    CHECK_APPROX(a.x, b.x, 0.0);
    CHECK_APPROX(a.y, b.y, 0.0);

    curv2d_curve_destroy(base);
    curv2d_curve_destroy(same);
}

static void test_invalid(void)
{
    curv2d_circle_params_t cp = { 0.0, 0.0, 1.0 };
    curv2d_curve_t *base = NULL;
    curv2d_curve_t *out = NULL;
    curv2d_affine_t ok = curv2d_affine_identity();
    curv2d_affine_t bad = curv2d_affine_identity();

    CHECK(curv2d_circle_create(&cp, &base) == CURV2D_OK);

    /* non-finite transform coefficient */
    bad.m02 = NAN;
    CHECK(curv2d_curve_transformed_create(base, &bad, &out) == CURV2D_ERR_DOMAIN);
    CHECK(out == NULL);

    /* NULL arguments */
    CHECK(curv2d_curve_transformed_create(NULL, &ok, &out) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_transformed_create(base, NULL, &out) == CURV2D_ERR_NULL_POINTER);
    CHECK(curv2d_curve_transformed_create(base, &ok, NULL) == CURV2D_ERR_NULL_POINTER);

    curv2d_curve_destroy(base);
}

int main(void)
{
    test_affine_builders();
    test_translation();
    test_base_independent_lifetime();
    test_rotation_and_sampling();
    test_composition_of_transforms();
    test_identity_transform();
    test_invalid();
    TEST_RETURN();
}
