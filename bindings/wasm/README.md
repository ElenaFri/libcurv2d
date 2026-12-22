# libcurv2d - WebAssembly binding

A thin WebAssembly binding over the public libcurv2d C API. The core library has
no browser/OS dependencies; this directory only adds the glue needed to use it
from JavaScript, and is built only under Emscripten.

Files:

- `curv2d_wasm.c` — C shim: JS-friendly entry points (handles returned directly;
  sampling writes into WASM linear memory).
- `curv2d.mjs` — ergonomic ES-module wrapper (`loadCurv2d`, a `Curve` class).
- `test_smoke.mjs` — Node smoke test (run in CI).
- `demo.html` — minimal canvas demo.

## Build

Requires the Emscripten SDK (`emcc`) on the `PATH`.

```sh
emcmake cmake -S . -B build-wasm -G Ninja
cmake --build build-wasm
```

This produces, in `build-wasm/bindings/wasm/`:

- `curv2d_wasm.mjs` + `curv2d_wasm.wasm` — the generated ES module,
- `curv2d.mjs`, `test_smoke.mjs` — copied next to it so their imports resolve.

## Use from JavaScript

```js
import createCurv2dModule from "./curv2d_wasm.mjs";
import { loadCurv2d } from "./curv2d.mjs";

const curv2d = await loadCurv2d(createCurv2dModule);

const curve = curv2d.hypotrochoid(5, 3, 2);
const pts = curve.sampleByCount(0, 6 * Math.PI, 1000); // Float64Array [x0,y0,x1,y1,...]
const p = curve.evaluate(0);                            // { x, y }
curve.destroy();
```

Factory functions: `circle(cx,cy,r)`, `ellipse(cx,cy,a,b)`,
`hypotrochoid(R,r,d)`, `epitrochoid(R,r,d)`,
`spiralArchimedean(cx,cy,a,b,thetaMin,thetaMax)`,
`spiralLogarithmic(cx,cy,a,b,thetaMin,thetaMax)`.

`Curve` methods: `evaluate(t)`, `sampleByCount(tStart,tEnd,count)`,
`sampleByStep(tStart,tEnd,step)`, `info()`, `boundsExact()` (returns
`{minX,minY,maxX,maxY}` or `null` if unsupported), `boundsSampledByCount(...)`,
`boundsSampledByStep(...)`, `transformed(affine)`, `destroy()`.

Sampling returns a `Float64Array` of interleaved `x,y` pairs; this layout matches
`curv2d_point_t`, so the data is read directly out of WASM memory with no
per-point marshalling.

### Reusable sampler (animation hot path)

The `Curve#sampleBy*` methods are one-shot: they hand the caller an owned
copy, allocating on every call. An animation loop that redraws every frame
should instead keep a `Sampler` — a persistent WASM-side point buffer that
grows only when a larger capacity is needed and returns **zero-copy views**:

```js
const sampler = curv2d.createSampler();

function frame(curve) {
    const pts = sampler.sampleByCount(curve, tMin, tMax, 4000);
    // pts: Float64Array view [x0,y0,x1,y1,...]; valid until the next
    // sample call on this sampler overwrites the buffer in place.
    for (let i = 0; i < pts.length; i += 2) { /* draw pts[i], pts[i+1] */ }
}
```

A `Sampler` can serve several curves, is not thread-safe, and must be
`destroy()`ed when done. On a non-finite result the view holds the valid
finite prefix (its length shrinks accordingly). Measured on the Node smoke
build, a 4000-point resample costs ~13 % less than the one-shot path and
performs no per-call allocation or copying.

Affine transforms are 6-element arrays `[m00,m01,m02,m10,m11,m12]`; build them with
the exported `Affine` helpers (`identity`, `translation`, `rotation`, `scaling`,
`multiply`) and apply with `curve.transformed(...)`, which returns a new
independent curve:

```js
import { loadCurv2d, Affine } from "./curv2d.mjs";
const moved = curve.transformed(Affine.translation(10, -5));
```

## Smoke test

```sh
node build-wasm/bindings/wasm/test_smoke.mjs
```

## Browser demo

```sh
cp bindings/wasm/demo.html build-wasm/bindings/wasm/
( cd build-wasm/bindings/wasm && python3 -m http.server )
# open http://localhost:8000/demo.html
```

## Sandboxed / offline builds

If Emscripten's default cache (`~/.cache/emscripten`) is not writable, point it
at a writable directory:

```sh
EM_CACHE="$PWD/.emcache" cmake --build build-wasm
```
