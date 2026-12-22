/*
 * libcurv2d - bindings/wasm/curv2d.mjs
 *
 * Ergonomic ES-module wrapper over the Emscripten module. It is deliberately
 * decoupled from the generated glue: pass the module factory (the default export
 * of the generated `curv2d_wasm.mjs`) to `loadCurv2d`.
 *
 *   import createCurv2dModule from "./curv2d_wasm.mjs";
 *   import { loadCurv2d } from "./curv2d.mjs";
 *   const curv2d = await loadCurv2d(createCurv2dModule);
 *   const c = curv2d.hypotrochoid(5, 3, 2);
 *   const pts = c.sampleByCount(0, 6 * Math.PI, 1000); // Float64Array [x0,y0,...]
 *   c.destroy();
 */

export const SampleMode = Object.freeze({ BY_COUNT: 0, BY_STEP: 1 });

/*
 * Affine transforms are plain 6-element arrays [m00, m01, m02, m10, m11, m12],
 * mapping (x, y) -> (m00*x + m01*y + m02, m10*x + m11*y + m12).
 */
export const Affine = Object.freeze({
    identity: () => [1, 0, 0, 0, 1, 0],
    translation: (tx, ty) => [1, 0, tx, 0, 1, ty],
    rotation: (rad) => {
        const c = Math.cos(rad);
        const s = Math.sin(rad);
        return [c, -s, 0, s, c, 0];
    },
    scaling: (sx, sy) => [sx, 0, 0, 0, sy, 0],
    // multiply(a, b) applies b first, then a.
    multiply: (a, b) => [
        a[0] * b[0] + a[1] * b[3],
        a[0] * b[1] + a[1] * b[4],
        a[0] * b[2] + a[1] * b[5] + a[2],
        a[3] * b[0] + a[4] * b[3],
        a[3] * b[1] + a[4] * b[4],
        a[3] * b[2] + a[4] * b[5] + a[5],
    ],
});

export async function loadCurv2d(moduleFactory) {
    const Module = await moduleFactory();
    const cwrap = Module.cwrap;
    const DBL = 8; /* bytes per double */
    const PT = 2 * DBL; /* bytes per curv2d_point_t */
    const ERR_NON_FINITE = 5; /* CURV2D_ERR_NON_FINITE, see include/curv2d/types.h */

    const fn = {
        circle: cwrap("curv2d_wasm_circle_create", "number",
            ["number", "number", "number"]),
        ellipse: cwrap("curv2d_wasm_ellipse_create", "number",
            ["number", "number", "number", "number"]),
        hypotrochoid: cwrap("curv2d_wasm_hypotrochoid_create", "number",
            ["number", "number", "number"]),
        epitrochoid: cwrap("curv2d_wasm_epitrochoid_create", "number",
            ["number", "number", "number"]),
        spiralArchimedean: cwrap("curv2d_wasm_spiral_archimedean_create", "number",
            ["number", "number", "number", "number", "number", "number"]),
        spiralLogarithmic: cwrap("curv2d_wasm_spiral_logarithmic_create", "number",
            ["number", "number", "number", "number", "number", "number"]),
        hypocycloid: cwrap("curv2d_wasm_hypocycloid_create", "number",
            ["number", "number"]),
        epicycloid: cwrap("curv2d_wasm_epicycloid_create", "number",
            ["number", "number"]),
        trochoidPeriod: cwrap("curv2d_wasm_trochoid_period_rational", "number",
            ["number", "number", "number"]),
        transformed: cwrap("curv2d_wasm_transformed_create", "number",
            ["number", "number", "number", "number", "number", "number", "number"]),
        destroy: cwrap("curv2d_wasm_destroy", null, ["number"]),
        evaluate: cwrap("curv2d_wasm_evaluate", "number",
            ["number", "number", "number"]),
        getInfo: cwrap("curv2d_wasm_get_info", "number", ["number", "number"]),
        boundsExact: cwrap("curv2d_wasm_bounds_exact", "number", ["number", "number"]),
        boundsSampled: cwrap("curv2d_wasm_bounds_sampled", "number",
            ["number", "number", "number", "number", "number", "number", "number"]),
        sampleCount: cwrap("curv2d_wasm_sample_count", "number",
            ["number", "number", "number", "number", "number", "number"]),
        sampleInto: cwrap("curv2d_wasm_sample_into", "number",
            ["number", "number", "number", "number", "number", "number",
                "number", "number", "number"]),
        version: cwrap("curv2d_wasm_version", "string", []),
        statusString: cwrap("curv2d_wasm_status_string", "string", ["number"]),
    };

    function fail(prefix, status) {
        return new Error(`${prefix}: ${fn.statusString(status)} (status ${status})`);
    }

    function readBounds(ptr) {
        const base = ptr / DBL;
        return {
            minX: Module.HEAPF64[base],
            minY: Module.HEAPF64[base + 1],
            maxX: Module.HEAPF64[base + 2],
            maxY: Module.HEAPF64[base + 3],
        };
    }

    class Curve {
        constructor(ptr) {
            if (!ptr) {
                throw new Error("curv2d: curve creation failed (invalid parameters)");
            }
            this._ptr = ptr;
        }

        /** Returns { x, y } at parameter t. */
        evaluate(t) {
            const scratch = Module._malloc(PT);
            try {
                const st = fn.evaluate(this._ptr, t, scratch);
                if (st !== 0) throw fail("evaluate", st);
                const base = scratch / DBL;
                return { x: Module.HEAPF64[base], y: Module.HEAPF64[base + 1] };
            } finally {
                Module._free(scratch);
            }
        }

        /** Returns { type, closure, tMin, tMax }. */
        info() {
            const scratch = Module._malloc(4 * DBL);
            try {
                const st = fn.getInfo(this._ptr, scratch);
                if (st !== 0) throw fail("getInfo", st);
                const base = scratch / DBL;
                return {
                    type: Module.HEAPF64[base],
                    closure: Module.HEAPF64[base + 1],
                    tMin: Module.HEAPF64[base + 2],
                    tMax: Module.HEAPF64[base + 3],
                };
            } finally {
                Module._free(scratch);
            }
        }

        /** N evenly spaced points over [tStart, tEnd] (endpoints included). */
        sampleByCount(tStart, tEnd, count) {
            return this._sample(SampleMode.BY_COUNT, tStart, tEnd, count, 0);
        }

        /** Points at tStart + i*step, never exceeding tEnd. */
        sampleByStep(tStart, tEnd, step) {
            return this._sample(SampleMode.BY_STEP, tStart, tEnd, 0, step);
        }

    /**
         * Returns a Float64Array laid out as [x0, y0, x1, y1, ...]. On a
         * non-finite result the returned array holds the valid finite prefix.
         *
         * One-shot convenience: the samples are written through a shared,
         * persistent internal sampler, then copied out so the caller owns the
         * result indefinitely. For animation loops that resample every frame,
         * prefer a dedicated Sampler (see createSampler) which skips the copy.
         */
        _sample(mode, tStart, tEnd, count, step) {
            if (sharedSampler === null) sharedSampler = new Sampler();
            const view = sharedSampler._sample(this, mode, tStart, tEnd, count, step);
            return new Float64Array(view); /* copy: the caller owns the result */
        }

        /** Exact AABB { minX, minY, maxX, maxY }, or null if the family has no
         *  closed form (use boundsSampledBy*). */
        boundsExact() {
            const scratch = Module._malloc(4 * DBL);
            try {
                const st = fn.boundsExact(this._ptr, scratch);
                if (st === 9 /* CURV2D_ERR_UNSUPPORTED */) return null;
                if (st !== 0) throw fail("boundsExact", st);
                return readBounds(scratch);
            } finally {
                Module._free(scratch);
            }
        }

        /** Estimated AABB from N samples over [tStart, tEnd]. */
        boundsSampledByCount(tStart, tEnd, count) {
            return this._boundsSampled(SampleMode.BY_COUNT, tStart, tEnd, count, 0);
        }

        /** Estimated AABB from fixed-step samples over [tStart, tEnd]. */
        boundsSampledByStep(tStart, tEnd, step) {
            return this._boundsSampled(SampleMode.BY_STEP, tStart, tEnd, 0, step);
        }

        _boundsSampled(mode, tStart, tEnd, count, step) {
            const scratch = Module._malloc(4 * DBL);
            try {
                const st = fn.boundsSampled(this._ptr, mode, tStart, tEnd,
                    count, step, scratch);
                if (st !== 0) throw fail("boundsSampled", st);
                return readBounds(scratch);
            } finally {
                Module._free(scratch);
            }
        }

        /**
         * Returns a NEW independent Curve with `affine` (a 6-element array
         * [m00,m01,m02,m10,m11,m12], e.g. from Affine.*) applied on top of this
         * curve. This curve is left unchanged.
         */
        transformed(affine) {
            return new Curve(fn.transformed(this._ptr,
                affine[0], affine[1], affine[2], affine[3], affine[4], affine[5]));
        }

        /** Releases the underlying curve. Safe to call more than once. */
        destroy() {
            if (this._ptr) {
                fn.destroy(this._ptr);
                this._ptr = 0;
            }
        }
    }

    /**
     * A reusable sampling buffer for animation loops.
     *
     * The one-shot Curve#sampleBy* methods hand the caller an owned copy, so
     * they allocate and copy on every call. A Sampler instead keeps a
     * persistent point buffer in WASM linear memory, grows it only when a
     * larger capacity is needed, and returns zero-copy views of it:
     *
     *   const sampler = curv2d.createSampler();
     *   const pts = sampler.sampleByCount(curve, tMin, tMax, 4000);
     *   // pts: Float64Array view [x0,y0,x1,y1,...], pts.length/2 points
     *
     * The view is only valid until the next sample call on this sampler (the
     * buffer is overwritten in place). On a non-finite result the view holds
     * the valid finite prefix, so its length shrinks accordingly. A Sampler can
     * serve several curves; never use one from several threads at once.
     */
    class Sampler {
        constructor(minCapacity = 0) {
            this._countPtr = Module._malloc(4); /* size_t (wasm32) */
            this._buf = 0;
            this._capacity = 0;
            this._view = null; /* full-capacity view, rebuilt lazily */
            this.count = 0; /* points written by the last sample call */
            if ((minCapacity | 0) > 0) {
                this._ensure(minCapacity | 0);
            }
        }

        /** Current buffer capacity, in points. */
        get capacity() {
            return this._capacity;
        }

        /** Grows the persistent buffer to hold at least `points` points.
         * Growth is amortised: the capacity at least doubles each time. */
        _ensure(points) {
            if (points <= this._capacity) {
                return;
            }
            const grown = Math.max(points, this._capacity * 2);
            const buf = Module._malloc(grown * PT);
            if (!buf) {
                throw new Error("curv2d: sampler buffer allocation failed");
            }
            if (this._buf) {
                Module._free(this._buf);
            }
            this._buf = buf;
            this._capacity = grown;
            this._view = null;
        }

        /* (Re)builds the cached view. ALLOW_MEMORY_GROWTH is on: growing the
         * WASM heap detaches the old ArrayBuffer, so detect it via the buffer
         * identity instead of trusting the cached view. */
        _ensureView() {
            if (this._view === null || this._view.buffer !== Module.HEAPF64.buffer) {
                this._view = new Float64Array(Module.HEAPF64.buffer,
                    this._buf, this._capacity * 2);
            }
            return this._view;
        }

        _sample(curve, mode, tStart, tEnd, count, step) {
            if (!this._countPtr) {
                throw new Error("curv2d: sampler already destroyed");
            }
            if (!(curve instanceof Curve)) {
                throw new Error("curv2d: expected a Curve instance");
            }

            let st = fn.sampleCount(mode, tStart, tEnd, count, step, this._countPtr);
            if (st !== 0) throw fail("sampleCount", st);
            const needed = Module.HEAPU32[this._countPtr >> 2];

            this._ensure(needed);
            st = fn.sampleInto(curve._ptr, mode, tStart, tEnd, count, step,
                this._buf, this._capacity, this._countPtr);
            if (st !== 0 && st !== ERR_NON_FINITE) throw fail("sample", st);

            const written = Module.HEAPU32[this._countPtr >> 2];
            if (written > this._capacity) {
                throw new Error("curv2d: sampler overrun (library bug?)");
            }
            this.count = written;
            /* Zero-copy view of exactly the points written. */
            return this._ensureView().subarray(0, written * 2);
        }

        /** N evenly spaced points over [tStart, tEnd] (endpoints included).
         * Returns a Float64Array view valid until the next sample call. */
        sampleByCount(curve, tStart, tEnd, count) {
            return this._sample(curve, SampleMode.BY_COUNT, tStart, tEnd, count, 0);
        }

        /** Points at tStart + i*step, never exceeding tEnd. Returns a
         * Float64Array view valid until the next sample call. */
        sampleByStep(curve, tStart, tEnd, step) {
            return this._sample(curve, SampleMode.BY_STEP, tStart, tEnd, 0, step);
        }

        /** Releases the WASM-side buffer and count slot. Safe to repeat. */
        destroy() {
            if (this._countPtr) {
                Module._free(this._countPtr);
                this._countPtr = 0;
            }
            if (this._buf) {
                Module._free(this._buf);
                this._buf = 0;
            }
            this._capacity = 0;
            this._view = null;
            this.count = 0;
        }
    }

    /* Shared internal sampler backing the one-shot Curve#sampleBy* methods: a
     * single reused buffer instead of a malloc/copy/free per call. */
    let sharedSampler = null;

    return {
        version: () => fn.version(),
        statusString: (status) => fn.statusString(status),
        Curve,
        Sampler,
        circle: (cx, cy, r) => new Curve(fn.circle(cx, cy, r)),
        ellipse: (cx, cy, a, b) => new Curve(fn.ellipse(cx, cy, a, b)),
        hypotrochoid: (R, r, d) => new Curve(fn.hypotrochoid(R, r, d)),
        epitrochoid: (R, r, d) => new Curve(fn.epitrochoid(R, r, d)),
        spiralArchimedean: (cx, cy, a, b, tMin, tMax) =>
            new Curve(fn.spiralArchimedean(cx, cy, a, b, tMin, tMax)),
        spiralLogarithmic: (cx, cy, a, b, tMin, tMax) =>
            new Curve(fn.spiralLogarithmic(cx, cy, a, b, tMin, tMax)),
        hypocycloid: (R, r) => new Curve(fn.hypocycloid(R, r)),
        epicycloid: (R, r) => new Curve(fn.epicycloid(R, r)),
        /** A reusable sampling buffer (see the Sampler class). Grows to at
         *  least `minCapacity` points up front; pass 0 to allocate lazily. */
        createSampler: (minCapacity = 0) => new Sampler(minCapacity),
        /** Exact closing domain for an integer-ratio trochoid:
         *  returns { tMin, tMax, closed }. */
        trochoidPeriod: (Rint, rint) => {
            const scratch = Module._malloc(3 * DBL);
            try {
                const st = fn.trochoidPeriod(Rint, rint, scratch);
                if (st !== 0) throw fail("trochoidPeriod", st);
                const base = scratch / DBL;
                return {
                    tMin: Module.HEAPF64[base],
                    tMax: Module.HEAPF64[base + 1],
                    closed: Module.HEAPF64[base + 2] === 2, // CURV2D_CLOSURE_CLOSED
                };
            } finally {
                Module._free(scratch);
            }
        },
    };
}
