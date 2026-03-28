#include <immintrin.h>
int main() {
    // Will only succeed at runtime if CPU supports AVX2
    __m256i a = _mm256_set1_epi32(1);
    __m256i b = _mm256_add_epi32(a, a);
    // Extract to prevent optimization away
    return _mm256_extract_epi32(b, 0) == 2 ? 0 : 1;
}
