//@ spec prefix_sum
//@ section pfxsum
//@ guard __x86_64__

//@ tier avx512 avx512f
//@ tier avx2 avx2
//@ tier fallback default

// Shared declarations available to all tiers and the consumer.
//@ common
#include <cstdint>
#include <cstddef>

// Forward-declare the function all tiers implement.
void prefix_sum(const int32_t *in, int32_t *out, size_t n);
//@ end

// =========================================================================
// AVX-512 tier -- process 16 int32s at a time
// =========================================================================
//@ begin avx512

#include <immintrin.h>

__attribute__((target("avx512f")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  int32_t carry = 0;
  size_t i = 0;

  for (; i + 16 <= n; i += 16) {
    __m512i v = _mm512_loadu_si512(&in[i]);

    // Tree reduction for prefix sum within 16-element lane
    v = _mm512_add_epi32(v, _mm512_maskz_alignr_epi32(0xFFFE, v, _mm512_setzero_si512(), 15));
    v = _mm512_add_epi32(v, _mm512_maskz_alignr_epi32(0xFFFC, v, _mm512_setzero_si512(), 14));
    v = _mm512_add_epi32(v, _mm512_maskz_alignr_epi32(0xFFF0, v, _mm512_setzero_si512(), 12));
    v = _mm512_add_epi32(v, _mm512_maskz_alignr_epi32(0xFF00, v, _mm512_setzero_si512(), 8));

    // Add running carry
    v = _mm512_add_epi32(v, _mm512_set1_epi32(carry));
    _mm512_storeu_si512(&out[i], v);

    carry = _mm512_cvtsi512_si32(
        _mm512_maskz_compress_epi32(0x8000, v));
  }

  // Scalar tail
  for (; i < n; i++) {
    carry += in[i];
    out[i] = carry;
  }
}

//@ end

// =========================================================================
// AVX2 tier -- process 8 int32s at a time
// =========================================================================
//@ begin avx2

#include <immintrin.h>

__attribute__((target("avx2")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  int32_t carry = 0;
  size_t i = 0;

  for (; i + 8 <= n; i += 8) {
    __m256i v = _mm256_loadu_si256((__m256i*)&in[i]);

    // Prefix sum within 8-element lane
    v = _mm256_add_epi32(v, _mm256_slli_si256(v, 4));
    v = _mm256_add_epi32(v, _mm256_slli_si256(v, 8));

    // Cross-lane: add high of low lane to entire high lane
    __m256i cross = _mm256_permutevar8x32_epi32(v, _mm256_set_epi32(3,3,3,3,7,7,7,7));
    cross = _mm256_blend_epi32(_mm256_setzero_si256(), cross, 0xF0);
    v = _mm256_add_epi32(v, cross);

    v = _mm256_add_epi32(v, _mm256_set1_epi32(carry));
    _mm256_storeu_si256((__m256i*)&out[i], v);

    // Extract last element as new carry
    carry = _mm256_extract_epi32(v, 7);
  }

  for (; i < n; i++) {
    carry += in[i];
    out[i] = carry;
  }
}

//@ end

// =========================================================================
// Fallback -- plain scalar loop (works on all platforms including ARM)
// =========================================================================
//@ begin fallback

__attribute__((target("default")))
void prefix_sum(const int32_t *in, int32_t *out, size_t n) {
  int32_t carry = 0;
  for (size_t i = 0; i < n; i++) {
    carry += in[i];
    out[i] = carry;
  }
}

//@ end
