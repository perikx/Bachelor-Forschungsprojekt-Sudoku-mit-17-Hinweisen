#pragma once
#include <array>
#include <iostream>
#include <cstring>
#include <immintrin.h>

// ==========================================
// AVX2 Helper: OR two aligned arrays of uint64_t using 256-bit SIMD
// Works for any chunk count that is a multiple of 4 (padded if needed)
// ==========================================
static inline void avx2_or_arrays(uint64_t* __restrict dst,
                                  const uint64_t* __restrict a,
                                  const uint64_t* __restrict b,
                                  int chunks_used) {
    int limit = (chunks_used + 3) & ~3; // round up to multiple of 4
    for (int i = 0; i < limit; i += 4) {
        __m256i va = _mm256_load_si256((const __m256i*)&a[i]);
        __m256i vb = _mm256_load_si256((const __m256i*)&b[i]);
        _mm256_store_si256((__m256i*)&dst[i], _mm256_or_si256(va, vb));
    }
}

// AVX2 check: are all full chunks == ~0ULL?
// Returns true if there exists at least one unhit bit (i.e. NOT all ones)
static inline bool avx2_has_unhit(const uint64_t* data, int chunks_used, int bit_count) {
    if (bit_count == 0) return false;

    const __m256i all_ones = _mm256_set1_epi64x(~0ULL);
    int full_chunks = bit_count / 64;

    // Check full chunks in groups of 4 using AVX2
    int i = 0;
    for (; i + 4 <= full_chunks; i += 4) {
        __m256i v = _mm256_load_si256((const __m256i*)&data[i]);
        __m256i cmp = _mm256_cmpeq_epi64(v, all_ones);
        int mask = _mm256_movemask_epi8(cmp);
        if (mask != -1) return true; // at least one chunk is not all-ones
    }
    // Remaining full chunks (scalar)
    for (; i < full_chunks; ++i) {
        if (data[i] != ~0ULL) return true;
    }
    // Last partial chunk
    int remaining_bits = bit_count % 64;
    if (remaining_bits != 0) {
        uint64_t last_mask = (1ULL << remaining_bits) - 1;
        if ((data[full_chunks] & last_mask) != last_mask) return true;
    }
    return false;
}

// Fast bit-scan iteration: calls callback(index) for each 0-bit
// callback returns false to stop iteration early
template <typename Func>
static inline void fast_for_each_unhit(const uint64_t* data, int chunks_used, int bit_count, Func callback) {
    for (int i = 0; i < chunks_used; ++i) {
        uint64_t val = data[i];
        if (val == ~0ULL) continue;
        uint64_t unhit = ~val;
        // For last chunk, mask out bits beyond bit_count
        int base = i * 64;
        if (i == chunks_used - 1) {
            int remaining = bit_count - base;
            if (remaining < 64) {
                unhit &= (1ULL << remaining) - 1;
            }
        }
        while (unhit) {
            int bit_idx = __builtin_ctzll(unhit);
            int index = base + bit_idx;
            if (index >= bit_count) break;
            if (!callback(index)) return;
            unhit &= unhit - 1; // clear lowest set bit
        }
    }
}

// ==========================================
// Hitting_Vector_1280 (1280 Bits, 20 Chunks)
// ==========================================
struct alignas(32) Hitting_Vector_1280 {
    static constexpr int MAX_CHUNKS = 20;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        // Zero the full padded area so AVX2 reads are safe
        int padded = (chunks_used + 3) & ~3;
        std::memset(data.data(), 0, padded * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_1280!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector_1280& source, const Hitting_Vector_1280& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_1280& source, const Hitting_Vector_1280& mask) {
        chunks_used = source.chunks_used;
        bit_count = source.bit_count;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    bool is_all_ones() const {
        return !avx2_has_unhit(data.data(), chunks_used, bit_count);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }

    int get_first_unhit_index() const {
        for (int i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) {
                int bit_idx = __builtin_ctzll(~val);
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        fast_for_each_unhit(data.data(), chunks_used, bit_count, callback);
    }
};

// ==========================================
//  Hitting_Vector (Original / Max Bits, 512 Chunks = 32768 Bits)
// ==========================================
struct alignas(32) Hitting_Vector {
    static constexpr int MAX_CHUNKS = 512;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        int padded = (chunks_used + 3) & ~3;
        if (padded > MAX_CHUNKS) padded = MAX_CHUNKS;
        if (chunks_used > 0) std::memset(data.data(), 0, padded * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_Large!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector& source, const Hitting_Vector& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector& source, const Hitting_Vector& mask) {
        chunks_used = source.chunks_used;
        bit_count = source.bit_count;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    bool is_all_ones() const {
        return !avx2_has_unhit(data.data(), chunks_used, bit_count);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }

    int get_first_unhit_index() const {
        for (int i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) {
                int bit_idx = __builtin_ctzll(~val);
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        fast_for_each_unhit(data.data(), chunks_used, bit_count, callback);
    }
};

// ==========================================
// Hitting_Vector_2560 (für C5, 40 Chunks)
// ==========================================
struct alignas(32) Hitting_Vector_2560 {
    static constexpr int MAX_CHUNKS = 40;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        int padded = (chunks_used + 3) & ~3;
        if (chunks_used > 0) std::memset(data.data(), 0, padded * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_2560& source, const Hitting_Vector_2560& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_2560& other, const Hitting_Vector_2560& mask) {
        avx2_or_arrays(data.data(), other.data.data(), mask.data.data(), chunks_used);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }
};

// ==========================================
// Hitting_Vector_5120 (für C4, 80 Chunks)
// ==========================================
struct alignas(32) Hitting_Vector_5120 {
    static constexpr int MAX_CHUNKS = 80;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        int padded = (chunks_used + 3) & ~3;
        if (chunks_used > 0) std::memset(data.data(), 0, padded * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_5120& source, const Hitting_Vector_5120& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_5120& other, const Hitting_Vector_5120& mask) {
        avx2_or_arrays(data.data(), other.data.data(), mask.data.data(), chunks_used);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }
};

// ==========================================
// Hitting_Vector_8192 (für C3, 128 Chunks)
// ==========================================
struct alignas(32) Hitting_Vector_8192 {
    static constexpr int MAX_CHUNKS = 128;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        int padded = (chunks_used + 3) & ~3;
        if (chunks_used > 0) std::memset(data.data(), 0, padded * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_8192& source, const Hitting_Vector_8192& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_8192& other, const Hitting_Vector_8192& mask) {
        avx2_or_arrays(data.data(), other.data.data(), mask.data.data(), chunks_used);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }
};

// ==========================================
// Hitting_Vector_10240 (für C2, 160 Chunks)
// ==========================================
struct alignas(32) Hitting_Vector_10240 {
    static constexpr int MAX_CHUNKS = 160;

    alignas(32) std::array<uint64_t, MAX_CHUNKS> data;
    int chunks_used = 0;
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        int padded = (chunks_used + 3) & ~3;
        if (chunks_used > 0) std::memset(data.data(), 0, padded * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_10240& source, const Hitting_Vector_10240& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        avx2_or_arrays(data.data(), source.data.data(), mask.data.data(), chunks_used);
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_10240& other, const Hitting_Vector_10240& mask) {
        avx2_or_arrays(data.data(), other.data.data(), mask.data.data(), chunks_used);
    }

    bool has_unhit_sets() const {
        return avx2_has_unhit(data.data(), chunks_used, bit_count);
    }
};
