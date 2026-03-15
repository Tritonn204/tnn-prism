# tnn-prism

**Split one source into a spectrum of SIMD tiers.**

tnn-prism is a build-time code generation tool that splits `.spec.cpp` files into per-SIMD-tier translation units. Each tier gets its own compilation unit with:

- **Section attributes** for icache locality (related tiers cluster together in the binary)
- **Tier-suffixed function names** (e.g., `prefix_sum_avx2`, `prefix_sum_avx512`)
- **Cross-reference rewriting** (intra-tier calls automatically use the tier-local variant)
- **Runtime dispatcher** (`get_prefix_sum()` returns a cached function pointer to the best available tier)

The result: your hot-path functions from different SIMD tiers live in contiguous memory, the compiler can inline across functions within the same tier, and there's zero per-call dispatch overhead after the first resolution.

## The problem

Traditional GCC/Clang **Function Multi-Versioning** (FMV) uses ifunc resolvers, which:

1. Scatter each variant into separate sections with no locality guarantees
2. Add per-call indirection through the PLT/GOT on every invocation
3. Force you to duplicate entire function bodies with `__attribute__((target(...)))` annotations
4. Don't allow the compiler to inline between functions that share the same tier

When your hot loop calls an FMV-dispatched function 278 times per iteration, that overhead adds up.

## The solution

Write a **spec file** — one source with `//@ directives` marking which code belongs to which tier:

```cpp
//@ spec prefix_sum
//@ section pfxsum
//@ guard __x86_64__

//@ tier avx512 avx512f
//@ tier avx2 avx2
//@ tier fallback default

//@ common
#include <cstdint>
#include <cstddef>
void prefix_sum(const int32_t *in, int32_t *out, size_t n);
//@ end

//@ begin avx512
#include <immintrin.h>

__attribute__((target("avx512f")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  // AVX-512 implementation...
}
//@ end

//@ begin avx2
#include <immintrin.h>

__attribute__((target("avx2")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  // AVX2 implementation...
}
//@ end

//@ begin fallback
__attribute__((target("default")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  // Scalar implementation — compiles on all platforms
}
//@ end
```

At build time, `gen_tiers.py` produces:

| File | Contents |
|---|---|
| `prefix_sum.gen.h` | Declarations + `get_prefix_sum()` dispatcher |
| `prefix_sum_avx512.gen.cpp` | `prefix_sum_avx512()` with `PRISM_SECTION("pfxsum_avx512")` |
| `prefix_sum_avx2.gen.cpp` | `prefix_sum_avx2()` with `PRISM_SECTION("pfxsum_avx2")` |
| `prefix_sum_fallback.gen.cpp` | `prefix_sum_fallback()` with `PRISM_SECTION("pfxsum_fallback")` |

The consumer calls `get_prefix_sum()` once, gets a function pointer to the best tier, and calls it directly with zero overhead from that point on.

## Integration

### CMake with CPM

```cmake
include(cmake/CPM.cmake)
CPMAddPackage("gh:user/tnn-prism@1.0")

include(SimdTiers)
target_link_libraries(mylib PRIVATE tnn::prism)

simd_tiers_generate(
  SPEC   src/myalgo.spec.cpp
  OUTDIR ${CMAKE_CURRENT_BINARY_DIR}/simd_sources
  OUTPUT_SOURCES  my_generated_srcs
)

target_sources(mylib PRIVATE ${my_generated_srcs})
target_include_directories(mylib PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/simd_sources)
```

### CMake with add_subdirectory

```cmake
add_subdirectory(extern/tnn-prism)
include(SimdTiers)
target_link_libraries(mylib PRIVATE tnn::prism)
# ... same simd_tiers_generate() call as above
```

### Manual (no CMake)

```bash
python scripts/gen_tiers.py src/myalgo.spec.cpp src/simd_sources/
```

Then add the generated `.gen.cpp` files to your build and include `simd_sources/` in your header search path.

## Spec reference

### Directives

| Directive | Required | Description |
|---|---|---|
| `//@ spec <name>` | Yes | Base name for generated files (`<name>.gen.h`, `<name>_<tier>.gen.cpp`) |
| `//@ section <prefix>` | No | Enable section placement. Generated code uses `PRISM_SECTION("<prefix>_<tier>")` |
| `//@ guard <condition>` | No | Preprocessor guard for non-default tiers (e.g., `__x86_64__`, `__aarch64__`). Default tier TUs are never guarded, so they compile on all platforms. |
| `//@ tier <id> <features>` | Yes | Declare a tier. `<features>` is the GCC target string (e.g., `avx2`, `avx512f,avx512bw`) or `default` for the fallback tier. |
| `//@ common` ... `//@ end` | No | Code block included in all generated TUs and the header. Good for shared includes and extern declarations. |
| `//@ decl` ... `//@ end` | No | Bare declarations emitted only in the header (no target attributes). |
| `//@ begin <tier_id>` ... `//@ end` | Yes | Code block for one tier. Contains the actual function implementations with `__attribute__((target(...)))`. |

### Cross-reference rewriting

When section mode is enabled, `gen_tiers.py` scans tier blocks for function definitions (both `__attribute__((target(...)))` style and `PRISM_TARGET_CLONE` macro) and collects their names. All references to these names within the same tier block are rewritten to use tier-suffixed versions.

This means if tier block `avx2` contains:

```cpp
void helper(...) { ... }
void compute(...) { helper(...); }
```

The generated code will have:

```cpp
void helper_avx2(...) { ... }
void compute_avx2(...) { helper_avx2(...); }
```

This ensures intra-tier calls go directly to the tier-local variant, enabling the compiler to inline them.

**Important:** The rewriter operates at the text level before preprocessing. If a function name appears inside a macro body (defined in a header), the rewriter can't see it. To handle this, parameterize the macro:

```cpp
// In the header:
#define MY_HOT_LOOP(HELPER_FN)  \
  for (int i = 0; i < N; i++) { HELPER_FN(data[i]); }

// In the spec tier block (rewriter sees "helper" token and rewrites it):
void compute(...) {
  MY_HOT_LOOP(helper)
}
```

### The `//@ guard` directive

For projects that build for multiple architectures (x86 + ARM), use `//@ guard`:

```
//@ guard __x86_64__
```

This wraps **non-default** tier TUs and the dispatcher in `#if defined(__x86_64__)`. The `default` tier TU is **never guarded** — it compiles on all platforms, making it safe for ARM, RISC-V, or any other target.

The generated header places default-tier declarations outside the guard, so non-x86 code can reference `foo_fallback()` directly without pulling in x86-specific headers.

### The `//@ alignas(N)` tag

When an `extern` declaration in a `//@ common` block needs `alignas` on the definition but not the declaration (since `alignas` on `extern` is invalid in C++), tag it:

```cpp
//@ common
extern uint32_t MyLUT[256]; //@ alignas(32)
//@ end
```

The generator strips both the tag and the `alignas(32)` token when emitting to the header, producing a valid `extern uint32_t MyLUT[256];` declaration. The actual definition (in a separate `.cpp` file) retains `alignas(32)`.

## Header macros (`prism/compile.h`)

Link against `tnn::prism` to get these macros:

| Macro | Description |
|---|---|
| `PRISM_SECTION(name)` | Platform-correct section attribute. PE/COFF: `.text$<name>`, ELF: `.text.<name>`, Mach-O: no-op. |
| `PRISM_SECTION_HOT` | Shorthand for `PRISM_SECTION("b_hot")` |
| `PRISM_SECTION_COLD` | Shorthand for `PRISM_SECTION("z_cold")` |
| `PRISM_TARGET_CLONE(name, ret, args, body, targets...)` | Expand one function body into up to 16 `__attribute__((target(...)))` copies. |
| `PRISM_SECTION_CLONE(name, ret, args, body, pairs...)` | Like `PRISM_TARGET_CLONE` but each copy gets its own section. Up to 8 (section, target) pairs. |
| `PRISM_FEATURES_ZNVER1` | Feature string for AMD Zen 1 (AVX2 baseline) |
| `PRISM_FEATURES_ZNVER4` | Feature string for AMD Zen 4 (AVX-512 baseline) |
| `PRISM_FEATURES_ZNVER5` | Feature string for AMD Zen 5 |
| `PRISM_TARGETS_X86_AVX2` | Pre-built target list expanding to `"avx2", PRISM_FEATURES_ZNVER1` |
| `PRISM_TARGETS_X86_AVX512` | Pre-built target list for AVX-512 |
| `PRISM_TARGETS_X86_AVX512BW` | Pre-built target list for AVX-512BW |

Generated TUs also define `PRISM_TIER_SECTION` — a section attribute matching the current tier, so helper functions included from headers can opt into the same section.

## How it works

```
                    ┌─────────────────────┐
                    │  myalgo.spec.cpp    │
                    │                     │
                    │  //@ tier avx512    │
                    │  //@ tier avx2     │
                    │  //@ tier fallback │
                    └────────┬────────────┘
                             │
                      gen_tiers.py
                             │
              ┌──────────────┼──────────────┐
              │              │              │
              ▼              ▼              ▼
    myalgo_avx512.gen.cpp  myalgo_avx2.gen.cpp  myalgo_fallback.gen.cpp
    ┌──────────────────┐  ┌─────────────────┐  ┌────────────────────┐
    │ PRISM_SECTION(   │  │ PRISM_SECTION(  │  │ PRISM_SECTION(     │
    │  "algo_avx512")  │  │  "algo_avx2")   │  │  "algo_fallback")  │
    │                  │  │                 │  │                    │
    │ foo_avx512()     │  │ foo_avx2()      │  │ foo_fallback()     │
    │ bar_avx512()     │  │ bar_avx2()      │  │ bar_fallback()     │
    └──────────────────┘  └─────────────────┘  └────────────────────┘
                             │
                      myalgo.gen.h
                    ┌────────┴────────────┐
                    │ declarations        │
                    │ get_foo() dispatcher│
                    │ get_bar() dispatcher│
                    └─────────────────────┘
```

In the final binary, section attributes cause the linker to group all `algo_avx2` functions together, all `algo_avx512` functions together, etc. The result is contiguous icache-friendly clusters:

```
.text
  ├── algo_avx2:      foo_avx2 + bar_avx2     (contiguous)
  ├── algo_avx512:    foo_avx512 + bar_avx512  (contiguous)
  └── algo_fallback:  foo_fallback + bar_fallback
```

## Examples

See [`examples/prefix_sum/`](examples/prefix_sum/) for a complete working example with AVX-512, AVX2, and scalar tiers.

## Requirements

- **Python 3.6+** (for `gen_tiers.py`)
- **CMake 3.14+** (for the CMake integration)
- **GCC or Clang** with `__attribute__((target(...)))` support
- C++17 or later recommended

## License

MIT
