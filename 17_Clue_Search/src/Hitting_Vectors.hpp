#include <array>
#include <iostream>
#include <cstring> // Für std::memset
#include <immintrin.h>

// ==========================================
// 1. Hitting_Vector_128 (128 Bits)
// Benötigt 2 Chunks. Aufgerundet auf 4 für AVX-Sicherheit.
// ==========================================
struct alignas(32) Hitting_Vector_128 {
    static constexpr int MAX_CHUNKS = 4; // 4 * 64 = 256 bits capacity (safe for 128)
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) {
            std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        }
        if (chunks_used > MAX_CHUNKS) {
            std::cerr << "Error: Too many sets for Hitting_Vector_128!" << std::endl;
            std::terminate();
        }
    }

    inline void clone_and_or(const Hitting_Vector_128& source, const Hitting_Vector_128& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        int limit = (chunks_used + 3) & ~3;

        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();

        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    void set_bit(int index) {
        if (index < 0) return;
        data[index / 64] |= (1ULL << (index % 64));
    }

    inline void bitwise_OR(const Hitting_Vector_128& source, const Hitting_Vector_128& mask) {
        this->chunks_used = source.chunks_used;
        this->bit_count   = source.bit_count; 
        int limit = (chunks_used + 3) & ~3;

        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();

        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    bool is_all_ones() const {
        if (bit_count == 0) return true;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) {
            if (data[i] != ~0ULL) return false; 
        }
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }
        return true;
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) {
            if (data[i] != ~0ULL) return true;
        }
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }
        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { 
                uint64_t inverted = ~val;
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    // Callback muss 'bool func(int index)' sein
    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; 
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                if (!((val >> b) & 1ULL)) {
                    if (!callback(index)) return; 
                }
            }
        }
    }
};

// ==========================================
// 2. Hitting_Vector_384 (384 Bits)
// Benötigt 6 Chunks. Aufgerundet auf 8 für AVX.
// ==========================================
struct alignas(32) Hitting_Vector_384 {
    static constexpr int MAX_CHUNKS = 8; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_384!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector_384& source, const Hitting_Vector_384& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_384& source, const Hitting_Vector_384& mask) {
        this->chunks_used = source.chunks_used;
        this->bit_count   = source.bit_count; 
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    bool is_all_ones() const {
        if (bit_count == 0) return true;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return false; 
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }
        return true;
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return true;
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }
        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { 
                uint64_t inverted = ~val;
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; 
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                if (!((val >> b) & 1ULL)) if (!callback(index)) return; 
            }
        }
    }
};

// ==========================================
// 3. Hitting_Vector_1280 (1280 Bits)
// Benötigt 20 Chunks. (20 ist durch 4 teilbar, passt perfekt für AVX)
// ==========================================
struct alignas(32) Hitting_Vector_1280 {
    static constexpr int MAX_CHUNKS = 20; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_1280!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector_1280& source, const Hitting_Vector_1280& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_1280& source, const Hitting_Vector_1280& mask) {
        this->chunks_used = source.chunks_used;
        this->bit_count   = source.bit_count; 
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    bool is_all_ones() const {
        if (bit_count == 0) return true;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return false; 
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }
        return true;
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return true;
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }
        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { 
                uint64_t inverted = ~val;
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; 
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                if (!((val >> b) & 1ULL)) if (!callback(index)) return; 
            }
        }
    }
};

// ==========================================
// 4. Hitting_Vector_1536 (1536 Bits)
// Benötigt 24 Chunks. (24 ist durch 4 teilbar, passt perfekt für AVX)
// ==========================================
struct alignas(32) Hitting_Vector_1536 {
    static constexpr int MAX_CHUNKS = 24; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_1536!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector_1536& source, const Hitting_Vector_1536& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_1536& source, const Hitting_Vector_1536& mask) {
        this->chunks_used = source.chunks_used;
        this->bit_count   = source.bit_count; 
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    bool is_all_ones() const {
        if (bit_count == 0) return true;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return false; 
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }
        return true;
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return true;
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }
        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { 
                uint64_t inverted = ~val;
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; 
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                if (!((val >> b) & 1ULL)) if (!callback(index)) return; 
            }
        }
    }
};

// ==========================================
// 5. Hitting_Vector (Original / Max Bits)
// Behält 512 Chunks (ca. 32768 Bits)
// ==========================================
struct alignas(32) Hitting_Vector {
    static constexpr int MAX_CHUNKS = 512; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        if (chunks_used > MAX_CHUNKS) { std::cerr << "Error: Too many sets for Hitting_Vector_Large!" << std::endl; std::terminate(); }
    }

    inline void clone_and_or(const Hitting_Vector& source, const Hitting_Vector& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector& source, const Hitting_Vector& mask) {
        this->chunks_used = source.chunks_used;
        this->bit_count   = source.bit_count; 
        int limit = (chunks_used + 3) & ~3;
        uint64_t* __restrict d = this->data.data();
        const uint64_t* __restrict s = source.data.data();
        const uint64_t* __restrict m = mask.data.data();
        for (int i = 0; i < limit; i += 4) {
            __m256i v_src  = _mm256_load_si256((const __m256i*)&s[i]);
            __m256i v_mask = _mm256_load_si256((const __m256i*)&m[i]);
            __m256 v_res_ps = _mm256_or_ps(_mm256_castsi256_ps(v_src), _mm256_castsi256_ps(v_mask));
            _mm256_store_si256((__m256i*)&d[i], _mm256_castps_si256(v_res_ps));
        }
    }

    bool is_all_ones() const {
        if (bit_count == 0) return true;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return false; 
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }
        return true;
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        size_t full_chunks = bit_count / 64;
        for (size_t i = 0; i < full_chunks; ++i) if (data[i] != ~0ULL) return true;
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }
        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { 
                uint64_t inverted = ~val;
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; 
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                if (!((val >> b) & 1ULL)) if (!callback(index)) return; 
            }
        }
    }
};

// ==========================================
// NEU: Hitting_Vector_2560 (für C5)
// Benötigt 40 Chunks (2560 / 64)
// ==========================================
struct alignas(32) Hitting_Vector_2560 {
    static constexpr int MAX_CHUNKS = 40; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_2560& source, const Hitting_Vector_2560& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = source.data[i] | mask.data[i];
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_2560& other, const Hitting_Vector_2560& mask) {
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = other.data[i] | mask.data[i];
        }
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        for (size_t i = 0; i < chunks_used - 1; ++i) {
            if (data[i] != ~0ULL) return true;
        }
        // Letzter Chunk
        int remaining_bits = bit_count % 64;
        uint64_t mask = (remaining_bits == 0) ? ~0ULL : (1ULL << remaining_bits) - 1;
        return (data[chunks_used - 1] & mask) != mask;
    }
};

// ==========================================
// NEU: Hitting_Vector_5120 (für C4)
// Benötigt 80 Chunks (5120 / 64)
// ==========================================
struct alignas(32) Hitting_Vector_5120 {
    static constexpr int MAX_CHUNKS = 80; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_5120& source, const Hitting_Vector_5120& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = source.data[i] | mask.data[i];
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_5120& other, const Hitting_Vector_5120& mask) {
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = other.data[i] | mask.data[i];
        }
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        for (size_t i = 0; i < chunks_used - 1; ++i) {
            if (data[i] != ~0ULL) return true;
        }
        int remaining_bits = bit_count % 64;
        uint64_t mask = (remaining_bits == 0) ? ~0ULL : (1ULL << remaining_bits) - 1;
        return (data[chunks_used - 1] & mask) != mask;
    }
};

// ==========================================
// NEU: Hitting_Vector_8192 (für C3)
// Benötigt 128 Chunks (8192 / 64)
// ==========================================
struct alignas(32) Hitting_Vector_8192 {
    static constexpr int MAX_CHUNKS = 128; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_8192& source, const Hitting_Vector_8192& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = source.data[i] | mask.data[i];
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_8192& other, const Hitting_Vector_8192& mask) {
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = other.data[i] | mask.data[i];
        }
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        for (size_t i = 0; i < chunks_used - 1; ++i) {
            if (data[i] != ~0ULL) return true;
        }
        int remaining_bits = bit_count % 64;
        uint64_t mask = (remaining_bits == 0) ? ~0ULL : (1ULL << remaining_bits) - 1;
        return (data[chunks_used - 1] & mask) != mask;
    }
};

// ==========================================
// NEU: Hitting_Vector_10240 (für C2)
// Benötigt 160 Chunks (10240 / 64)
// ==========================================
struct alignas(32) Hitting_Vector_10240 {
    static constexpr int MAX_CHUNKS = 160; 
    
    alignas(32) std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        bit_count = n;
        chunks_used = (n + 63) / 64;
        if (chunks_used > 0) std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
    }

    inline void clone_and_or(const Hitting_Vector_10240& source, const Hitting_Vector_10240& mask) {
        bit_count = source.bit_count;
        chunks_used = source.chunks_used;
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = source.data[i] | mask.data[i];
        }
    }

    void set_bit(int index) { if (index < 0) return; data[index / 64] |= (1ULL << (index % 64)); }

    inline void bitwise_OR(const Hitting_Vector_10240& other, const Hitting_Vector_10240& mask) {
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = other.data[i] | mask.data[i];
        }
    }

    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        for (size_t i = 0; i < chunks_used - 1; ++i) {
            if (data[i] != ~0ULL) return true;
        }
        int remaining_bits = bit_count % 64;
        uint64_t mask = (remaining_bits == 0) ? ~0ULL : (1ULL << remaining_bits) - 1;
        return (data[chunks_used - 1] & mask) != mask;
    }
};