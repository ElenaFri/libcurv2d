/*
 * libcurv2d - bindings/wasm/test_smoke.mjs
 *
 * Minimal runtime check of the WebAssembly binding under Node. The CMake build
 * copies this file (and curv2d.mjs) next to the generated curv2d_wasm.mjs, so the
 * relative imports resolve. Exits non-zero on failure.
 */
import createCurv2dModule from "./curv2d_wasm.mjs";
import { loadCurv2d, Affine } from "./curv2d.mjs";

const curv2d = await loadCurv2d(createCurv2dModule);

let failures = 0;
function check(cond, msg) {
    if (!cond) {
        console.error("FAIL:", msg);
        failures += 1;
    }
}
const approx = (a, b, eps = 1e-12) => Math.abs(a - b) <= eps;

console.log("libcurv2d wasm version:", curv2d.version());
check(typeof curv2d.version() === "string" && curv2d.version().length > 0,
    "version string");

/* Circle: evaluation and sampling. */
const circle = curv2d.circle(0, 0, 2);
const p0 = circle.evaluate(0);
check(approx(p0.x, 2) && approx(p0.y, 0), "circle evaluate(0) == (2, 0)");

const pts = circle.sampleByCount(0, 2 * Math.PI, 8);
check(pts instanceof Float64Array, "sample returns Float64Array");
check(pts.length === 16, "8 points -> 16 doubles");
check(approx(pts[0], 2) && approx(pts[1], 0), "first sampled point == (2, 0)");
/* Every sampled point is at radius 2 from the centre. */
let onCircle = true;
for (let i = 0; i < pts.length; i += 2) {
    if (!approx(Math.hypot(pts[i], pts[i + 1]), 2, 1e-9)) onCircle = false;
}
check(onCircle, "all sampled points lie on the circle");
circle.destroy();

/* Hypotrochoid reference point: ((R-r)+d, 0) at t = 0. */
const hypo = curv2d.hypotrochoid(5, 3, 2);
const hp = hypo.evaluate(0);
check(approx(hp.x, 4) && approx(hp.y, 0), "hypotrochoid evaluate(0) == (4, 0)");
const info = hypo.info();
check(info.closure === 0 /* UNKNOWN */, "hypotrochoid closure == UNKNOWN");
hypo.destroy();

/* Logarithmic spiral: radius a at theta = 0. */
const spiral = curv2d.spiralLogarithmic(0, 0, 0.5, 0.2, 0, 4 * Math.PI);
const sp = spiral.evaluate(0);
check(approx(sp.x, 0.5) && approx(sp.y, 0), "log spiral evaluate(0) == (0.5, 0)");
spiral.destroy();

/* Cycloids (trochoid d == r) and the integer-ratio period helper. */
const epi = curv2d.epicycloid(3, 1);
const ep0 = epi.evaluate(0);
check(approx(ep0.x, 3) && approx(ep0.y, 0), "epicycloid evaluate(0) == (3, 0)");
epi.destroy();

const per = curv2d.trochoidPeriod(5, 3);
check(per.closed && approx(per.tMax, 6 * Math.PI, 1e-9),
    "trochoidPeriod(5,3) -> [0, 6*pi], closed");

/* Bounding boxes: exact for a circle, unsupported (null) for a trochoid. */
const bc = curv2d.circle(0, 0, 2);
const be = bc.boundsExact();
check(be !== null && approx(be.minX, -2) && approx(be.maxX, 2)
    && approx(be.minY, -2) && approx(be.maxY, 2), "circle boundsExact");
const bs = bc.boundsSampledByCount(0, 2 * Math.PI, 2000);
check(approx(bs.maxX, 2, 1e-5), "circle boundsSampled maxX ~ 2");
bc.destroy();

const btr = curv2d.hypotrochoid(5, 3, 2);
check(btr.boundsExact() === null, "hypotrochoid boundsExact unsupported -> null");
btr.destroy();

/* Affine transform: translate a unit circle by (10, -5). */
const base = curv2d.circle(0, 0, 1);
const moved = base.transformed(Affine.translation(10, -5));
const mp = moved.evaluate(0);
check(approx(mp.x, 11) && approx(mp.y, -5), "transformed circle evaluate(0) == (11, -5)");
base.destroy();
moved.destroy();

/* Invalid parameters surface as a creation failure (null handle -> throw). */
let threw = false;
try {
    curv2d.circle(0, 0, -1);
} catch {
    threw = true;
}
check(threw, "invalid circle (r < 0) throws");

/* Reusable sampler: persistent buffer, zero-copy views, growth, partial. */
{
    const sc = curv2d.circle(0, 0, 2);
    const sampler = curv2d.createSampler();

    /* Basic use: BY_COUNT view with the right length and values. */
    let v = sampler.sampleByCount(sc, 0, 2 * Math.PI, 4);
    check(v instanceof Float64Array && v.length === 8,
        "sampler BY_COUNT view: 4 points -> 8 doubles");
    check(approx(v[0], 2) && approx(v[1], 0), "sampler view first point == (2, 0)");

    /* Zero copy: an earlier view aliases the persistent buffer, so it sees the
     * data written by the next call. The 3rd point differs between the two
     * sweeps: t = 2*pi/3 -> x = -1, vs t = pi/3 -> x = 1. */
    const before = v[2];
    const v1 = sampler.sampleByCount(sc, 0, Math.PI, 4);
    check(approx(v1[2], 1, 1e-9), "sampler BY_COUNT over [0, pi]: 3rd point x == 1");
    check(approx(v[2], 1, 1e-9) && !approx(before, v[2], 1e-9),
        "earlier sampler view aliases the buffer (zero copy)");

    /* Reuse with a smaller count: shorter view over the same buffer. */
    v = sampler.sampleByCount(sc, 0, 2 * Math.PI, 2);
    check(v.length === 4 && sampler.count === 2, "sampler reuse with fewer points");

    /* Growth beyond the current capacity. */
    v = sampler.sampleByCount(sc, 0, 2 * Math.PI, 1000);
    check(v.length === 2000 && sampler.capacity >= 1000,
        "sampler grows to 1000 points");
    let onCircle = true;
    for (let i = 0; i < v.length; i += 2) {
        if (!approx(Math.hypot(v[i], v[i + 1]), 2, 1e-9)) onCircle = false;
    }
    check(onCircle, "sampler grown buffer: all points on the circle");

    /* BY_STEP through the sampler. */
    v = sampler.sampleByStep(sc, 0, 1, 0.25);
    check(v.length === 10, "sampler BY_STEP: 5 points over [0,1] step 0.25");
    check(approx(v[0], 2) && approx(v[8], 2 * Math.cos(1), 1e-12),
        "sampler BY_STEP endpoints");

    /* Non-finite result: the view holds the valid finite prefix. */
    const nh = curv2d.hypotrochoid(3, 1, 1); /* ratio (R-r)/r = 2 */
    v = sampler.sampleByCount(nh, 0, 1e308, 3);
    check(v.length === 4, "sampler partial result: 2 of 3 points finite");
    check(Number.isFinite(v[0]) && Number.isFinite(v[3]),
        "sampler partial points are finite");
    nh.destroy();

    /* A destroyed sampler refuses further use; destroy is repeatable. */
    sampler.destroy();
    sampler.destroy();
    threw = false;
    try {
        sampler.sampleByCount(sc, 0, 1, 4);
    } catch {
        threw = true;
    }
    check(threw, "sampling through a destroyed sampler throws");

    /* The one-shot API still returns an independent, caller-owned copy. */
    const owned = sc.sampleByCount(0, 2 * Math.PI, 8);
    check(owned instanceof Float64Array && owned.length === 16 && approx(owned[0], 2),
        "one-shot sampleByCount still returns an owned copy");
    sc.destroy();
}

if (failures > 0) {
    console.error(`${failures} check(s) failed`);
    process.exit(1);
}
console.log("wasm smoke test: all checks passed");
