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

export async function loadCurv2d(moduleFactory) {
    const Module = await moduleFactory();
    const cwrap = Module.cwrap;
    const DBL = 8; /* bytes per double */
    const PT = 2 * DBL; /* bytes per curv2d_point_t */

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
        destroy: cwrap("curv2d_wasm_destroy", null, ["number"]),
        evaluate: cwrap("curv2d_wasm_evaluate", "number",
            ["number", "number", "number"]),
        getInfo: cwrap("curv2d_wasm_get_info", "number", ["number", "number"]),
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
         */
        _sample(mode, tStart, tEnd, count, step) {
            const countPtr = Module._malloc(4); /* size_t (wasm32) */
            try {
                let st = fn.sampleCount(mode, tStart, tEnd, count, step, countPtr);
                if (st !== 0) throw fail("sampleCount", st);
                const needed = Module.HEAPU32[countPtr >> 2];

                const buf = Module._malloc(needed * PT);
                try {
                    st = fn.sampleInto(this._ptr, mode, tStart, tEnd, count, step,
                        buf, needed, countPtr);
                    if (st !== 0 && st !== 5 /* CURV2D_ERR_NON_FINITE */) {
                        throw fail("sample", st);
                    }
                    const written = Module.HEAPU32[countPtr >> 2];
                    const base = buf / DBL;
                    const out = new Float64Array(written * 2);
                    out.set(Module.HEAPF64.subarray(base, base + written * 2));
                    return out;
                } finally {
                    Module._free(buf);
                }
            } finally {
                Module._free(countPtr);
            }
        }

        /** Releases the underlying curve. Safe to call more than once. */
        destroy() {
            if (this._ptr) {
                fn.destroy(this._ptr);
                this._ptr = 0;
            }
        }
    }

    return {
        version: () => fn.version(),
        statusString: (status) => fn.statusString(status),
        Curve,
        circle: (cx, cy, r) => new Curve(fn.circle(cx, cy, r)),
        ellipse: (cx, cy, a, b) => new Curve(fn.ellipse(cx, cy, a, b)),
        hypotrochoid: (R, r, d) => new Curve(fn.hypotrochoid(R, r, d)),
        epitrochoid: (R, r, d) => new Curve(fn.epitrochoid(R, r, d)),
        spiralArchimedean: (cx, cy, a, b, tMin, tMax) =>
            new Curve(fn.spiralArchimedean(cx, cy, a, b, tMin, tMax)),
        spiralLogarithmic: (cx, cy, a, b, tMin, tMax) =>
            new Curve(fn.spiralLogarithmic(cx, cy, a, b, tMin, tMax)),
    };
}
