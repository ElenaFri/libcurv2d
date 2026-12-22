# libcurv2d - WebAssembly binding

A thin WebAssembly binding over the public libcurv2d C API. The core library has
no browser/OS dependencies; this directory only adds the glue needed to use it
from JavaScript, and is built only under Emscripten.

- `curv2d_wasm.c` — C shim: JS-friendly entry points (handles returned directly;
  sampling writes into WASM linear memory).
- `curv2d.mjs` — ergonomic ES-module wrapper (`loadCurv2d`, `Curve`, `Sampler`).
- `test_smoke.mjs` — Node smoke test (run in CI).
- `demo.html` — minimal canvas demo.

## Build

Requires the Emscripten SDK (`emcc`) on the `PATH`.

```sh
emcmake cmake -S . -B build-wasm -G Ninja
cmake --build build-wasm
node build-wasm/bindings/wasm/test_smoke.mjs   # smoke test
```

The build emits, in `build-wasm/bindings/wasm/`: the generated ES module
`curv2d_wasm.mjs` + `curv2d_wasm.wasm`, with `curv2d.mjs` and `test_smoke.mjs`
copied next to it so their imports resolve.

If Emscripten's default cache (`~/.cache/emscripten`) is not writable, point it
at a writable directory: `EM_CACHE="$PWD/.emcache" cmake --build build-wasm`.

## Use from JavaScript

```js
import createCurv2dModule from "./curv2d_wasm.mjs";
import { loadCurv2d, Affine } from "./curv2d.mjs";

const curv2d = await loadCurv2d(createCurv2dModule);

const curve = curv2d.hypotrochoid(5, 3, 2);
const pts = curve.sampleByCount(0, 6 * Math.PI, 1000); // Float64Array [x0,y0,...]
const p = curve.evaluate(0);                            // { x, y }
const moved = curve.transformed(Affine.translation(10, -5));
curve.destroy();
```

Factories: `circle(cx,cy,r)`, `ellipse(cx,cy,a,b)`, `hypotrochoid(R,r,d)`,
`epitrochoid(R,r,d)`, `hypocycloid(R,r)`, `epicycloid(R,r)`,
`spiralArchimedean(cx,cy,a,b,thetaMin,thetaMax)`,
`spiralLogarithmic(cx,cy,a,b,thetaMin,thetaMax)`, and
`trochoidPeriod(Rint,rint)` (exact closing domain for integer gear ratios).

`Curve` methods: `evaluate(t)`, `sampleByCount(tStart,tEnd,count)`,
`sampleByStep(tStart,tEnd,step)`, `info()`, `boundsExact()` (or `null` if the
family has no closed-form AABB), `boundsSampledByCount(...)`,
`boundsSampledByStep(...)`, `transformed(affine)`, `destroy()`. Affine
transforms are 6-element arrays `[m00,m01,m02,m10,m11,m12]`, built with the
`Affine` helpers (`identity`, `translation`, `rotation`, `scaling`,
`multiply`); `transformed()` returns a new independent curve.

### Reusable sampler (animation hot path)

The `Curve#sampleBy*` methods hand the caller an owned copy, allocating on
every call. An animation loop that redraws every frame should instead keep a
`Sampler` — a persistent WASM-side buffer that grows only when needed and
returns **zero-copy views**:

```js
const sampler = curv2d.createSampler();

function frame(curve) {
    const pts = sampler.sampleByCount(curve, tMin, tMax, 4000);
    // Float64Array view [x0,y0,...]; valid until the next sample call on
    // this sampler overwrites the buffer in place.
    for (let i = 0; i < pts.length; i += 2) { /* draw pts[i], pts[i+1] */ }
}
```

A `Sampler` can serve several curves, is not thread-safe, and must be
`destroy()`ed when done. On a non-finite result the view holds the valid finite
prefix (its length shrinks accordingly). Combined with the engine's
trigonometric-recurrence fast path (see `docs/API_DESIGN.md` section 10), a
4000-point resample costs a few tens of microseconds with no per-call
allocation or copying.

## Browser demo

```sh
cp bindings/wasm/demo.html build-wasm/bindings/wasm/
( cd build-wasm/bindings/wasm && python3 -m http.server )
# open http://localhost:8000/demo.html
```
