#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

// Gemeinsame Typ-Definitionen
using Band = std::array<uint8_t, 27>;
using Grid = std::array<uint8_t, 81>;

// Gemeinsame Hash-Funktion für die raw bands map
struct BandHash {
    std::size_t operator()(const Band& b) const {
        size_t hash = 14695981039346656037UL;
        for (uint8_t byte : b) {
            hash ^= byte;
            hash *= 1099511628211UL;
        }
        return hash;
    }
};