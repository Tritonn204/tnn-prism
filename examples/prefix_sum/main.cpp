// Example: using a tnn-prism spec-generated prefix_sum with runtime dispatch.
//
// On x86, get_prefix_sum() returns the best available tier (AVX-512 > AVX2 > scalar).
// On ARM or other platforms, the fallback (scalar) variant is used directly.

#include "prefix_sum.gen.h"
#include <cstdio>
#include <cstdlib>

int main() {
  constexpr int N = 32;
  int32_t input[N], output[N];

  // Fill with 1s: prefix sum should produce 1, 2, 3, ...
  for (int i = 0; i < N; i++) input[i] = 1;

#if defined(__x86_64__)
  // Runtime dispatch to best SIMD tier
  auto fn = get_prefix_sum();
  fn(input, output, N);
  printf("Dispatched to best x86 tier.\n");
#else
  // On non-x86, call the fallback directly
  prefix_sum_fallback(input, output, N);
  printf("Using scalar fallback.\n");
#endif

  // Verify
  bool ok = true;
  for (int i = 0; i < N; i++) {
    if (output[i] != i + 1) {
      printf("FAIL at [%d]: expected %d, got %d\n", i, i + 1, output[i]);
      ok = false;
    }
  }

  printf("%s\n", ok ? "PASSED" : "FAILED");
  return ok ? 0 : 1;
}
