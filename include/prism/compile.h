#pragma once
/*
 * tnn/compile.h - Macros for SIMD tier code generation and section placement.
 *
 * Part of tnn-prism: splits .spec.cpp into per-SIMD-tier translation units
 * with section attributes for icache locality.
 *
 * Provides:
 *   PRISM_SECTION(name)             - platform-correct section attribute
 *   PRISM_TARGET_CLONE(...)         - FMV clone expansion (up to 16 targets)
 *   PRISM_SECTION_CLONE(...)        - section-aware clone expansion (up to 8 pairs)
 *   PRISM_FEATURES_*                - common x86 feature string bundles
 *   PRISM_TARGETS_X86_*             - pre-built target lists for PRISM_TARGET_CLONE
 */

// ============================================================================
// Section placement for code layout optimization
//
// PRISM_SECTION(name) builds the platform-correct section attribute.
// Names sort alphabetically to control layout order.
//
// PE/COFF (Windows): .text$<name>  -- sorted by $ suffix automatically
// ELF (Linux):       .text.<name>  -- sorted by --sort-section=name (lld)
// ============================================================================

#ifdef _WIN32
  #define PRISM_SECTION(name) __attribute__((section(".text$" name)))
#elif defined(__APPLE__)
  // Mach-O doesn't support arbitrary named text sections; no-op on macOS
  #define PRISM_SECTION(name)
#else
  #define PRISM_SECTION(name) __attribute__((section(".text." name)))
#endif

// General-purpose tiers
#define PRISM_SECTION_HOT   PRISM_SECTION("b_hot")
#define PRISM_SECTION_COLD  PRISM_SECTION("z_cold")

// No-section placeholder for clones that should stay in default .text
#define PRISM_SECTION_DEFAULT /* no section attribute */

// ============================================================================
// PRISM_TARGET_CLONE -- expand one function body into N target-attributed copies.
// Supports up to 16 targets.
//
// Usage:
//   PRISM_TARGET_CLONE(myFunc, void, (int x), { ... },
//       "avx2", "sse4.2", "default")
// ============================================================================

#define PRISM_TARGET_CLONE(NAME, RET_TYPE, ARGS, BODY, ...) \
    PRISM_EXPAND_CLONE_(NAME, RET_TYPE, ARGS, BODY, __VA_ARGS__)

#define PRISM_EXPAND_CLONE_(NAME, RET_TYPE, ARGS, BODY, ...) \
    PRISM_FOR_EACH_CLONE_(NAME, RET_TYPE, ARGS, BODY, __VA_ARGS__)

#define PRISM_FOR_EACH_CLONE_(NAME, RET_TYPE, ARGS, BODY, ...) \
    PRISM_GET_CLONE_MACRO_(__VA_ARGS__, \
        PRISM_CLONE_16_, PRISM_CLONE_15_, PRISM_CLONE_14_, PRISM_CLONE_13_, \
        PRISM_CLONE_12_, PRISM_CLONE_11_, PRISM_CLONE_10_, \
        PRISM_CLONE_9_,  PRISM_CLONE_8_,  PRISM_CLONE_7_, \
        PRISM_CLONE_6_,  PRISM_CLONE_5_,  PRISM_CLONE_4_, \
        PRISM_CLONE_3_,  PRISM_CLONE_2_,  PRISM_CLONE_1_) \
        (NAME, RET_TYPE, ARGS, BODY, __VA_ARGS__)

#define PRISM_GET_CLONE_MACRO_( \
    _1,_2,_3,_4,_5,_6,_7,_8,_9,_10,_11,_12,_13,_14,_15,_16,NAME,...) NAME

#define PRISM_CLONE_1_(NAME, RET_TYPE, ARGS, BODY, T1) \
    __attribute__((target(T1))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_2_(NAME, RET_TYPE, ARGS, BODY, T1, T2) \
    PRISM_CLONE_1_(NAME, RET_TYPE, ARGS, BODY, T1) \
    __attribute__((target(T2))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_3_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3) \
    PRISM_CLONE_2_(NAME, RET_TYPE, ARGS, BODY, T1, T2) \
    __attribute__((target(T3))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_4_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4) \
    PRISM_CLONE_3_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3) \
    __attribute__((target(T4))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_5_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5) \
    PRISM_CLONE_4_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4) \
    __attribute__((target(T5))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_6_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6) \
    PRISM_CLONE_5_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5) \
    __attribute__((target(T6))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_7_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7) \
    PRISM_CLONE_6_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6) \
    __attribute__((target(T7))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_8_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8) \
    PRISM_CLONE_7_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7) \
    __attribute__((target(T8))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_9_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9) \
    PRISM_CLONE_8_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8) \
    __attribute__((target(T9))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_10_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) \
    PRISM_CLONE_9_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9) \
    __attribute__((target(T10))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_11_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11) \
    PRISM_CLONE_10_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) \
    __attribute__((target(T11))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_12_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12) \
    PRISM_CLONE_11_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11) \
    __attribute__((target(T12))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_13_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13) \
    PRISM_CLONE_12_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12) \
    __attribute__((target(T13))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_14_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14) \
    PRISM_CLONE_13_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13) \
    __attribute__((target(T14))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_15_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15) \
    PRISM_CLONE_14_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14) \
    __attribute__((target(T15))) RET_TYPE NAME ARGS BODY

#define PRISM_CLONE_16_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15, T16) \
    PRISM_CLONE_15_(NAME, RET_TYPE, ARGS, BODY, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15) \
    __attribute__((target(T16))) RET_TYPE NAME ARGS BODY

// ============================================================================
// PRISM_SECTION_CLONE -- like PRISM_TARGET_CLONE but each clone gets its section.
// Supports up to 8 pairs (section_attr, target_string).
//
// Usage:
//   PRISM_SECTION_CLONE(stage_3, static void, (uint64_t *sp), { ... },
//       PRISM_SECTION("myalgo_aes"), "aes,sse4.1",
//       PRISM_SECTION_COLD,          "default")
// ============================================================================

#define PRISM_SECTION_CLONE(NAME, RET_TYPE, ARGS, BODY, ...) \
    PRISM_EXPAND_SPCLONE_(NAME, RET_TYPE, ARGS, BODY, __VA_ARGS__)

#define PRISM_EXPAND_SPCLONE_(NAME, RET_TYPE, ARGS, BODY, ...) \
    PRISM_GET_SPCLONE_MACRO_(__VA_ARGS__, \
        PRISM_SPCLONE_8_, _psp15, PRISM_SPCLONE_7_, _psp13, \
        PRISM_SPCLONE_6_, _psp11, PRISM_SPCLONE_5_, _psp9, \
        PRISM_SPCLONE_4_, _psp7,  PRISM_SPCLONE_3_, _psp5, \
        PRISM_SPCLONE_2_, _psp3,  PRISM_SPCLONE_1_, _psp1) \
        (NAME, RET_TYPE, ARGS, BODY, __VA_ARGS__)

#define PRISM_GET_SPCLONE_MACRO_( \
    _1,_2,_3,_4,_5,_6,_7,_8,_9,_10,_11,_12,_13,_14,_15,_16, NAME, ...) NAME

#define PRISM_SPCLONE_1_(NAME, RET_TYPE, ARGS, BODY, S1, T1) \
    __attribute__((target(T1))) S1 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_2_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2) \
    PRISM_SPCLONE_1_(NAME, RET_TYPE, ARGS, BODY, S1, T1) \
    __attribute__((target(T2))) S2 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_3_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3) \
    PRISM_SPCLONE_2_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2) \
    __attribute__((target(T3))) S3 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_4_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4) \
    PRISM_SPCLONE_3_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3) \
    __attribute__((target(T4))) S4 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_5_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5) \
    PRISM_SPCLONE_4_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4) \
    __attribute__((target(T5))) S5 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_6_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5, S6, T6) \
    PRISM_SPCLONE_5_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5) \
    __attribute__((target(T6))) S6 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_7_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5, S6, T6, S7, T7) \
    PRISM_SPCLONE_6_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5, S6, T6) \
    __attribute__((target(T7))) S7 RET_TYPE NAME ARGS BODY

#define PRISM_SPCLONE_8_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5, S6, T6, S7, T7, S8, T8) \
    PRISM_SPCLONE_7_(NAME, RET_TYPE, ARGS, BODY, S1, T1, S2, T2, S3, T3, S4, T4, S5, T5, S6, T6, S7, T7) \
    __attribute__((target(T8))) S8 RET_TYPE NAME ARGS BODY

// ============================================================================
// Feature string bundles for common x86 microarchitectures
// ============================================================================

#define PRISM_FEATURES_ZNVER1  "sse4.2,popcnt,avx,avx2,bmi,bmi2,fma"
#define PRISM_FEATURES_ZNVER4  "sse4.2,popcnt,avx,avx2,bmi,bmi2,fma,avx512f,avx512dq,avx512bw,avx512vl,avx512vbmi,avx512vbmi2,avx512vnni,avx512bitalg"
#define PRISM_FEATURES_ZNVER5 \
    "avx512f,avx512dq,avx512bw,avx512vl,avx512vbmi,avx512vbmi2," \
    "avx512vnni,avx512bitalg,avx512ifma," \
    "sse4.2,popcnt,avx,avx2,bmi,bmi2,fma"

// Pre-built target lists for PRISM_TARGET_CLONE
#define PRISM_TARGETS_X86_AVX2      "avx2", PRISM_FEATURES_ZNVER1
#define PRISM_TARGETS_X86_AVX512    "avx512f", PRISM_FEATURES_ZNVER4, PRISM_FEATURES_ZNVER5
#define PRISM_TARGETS_X86_AVX512BW  "avx512f,avx512bw", PRISM_FEATURES_ZNVER4, PRISM_FEATURES_ZNVER5
