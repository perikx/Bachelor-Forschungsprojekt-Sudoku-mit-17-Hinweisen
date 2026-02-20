#pragma once
#include <bitset>
#include <bit>
#include <vector>
#include <cstring>
#include <cstdint>
/*
Unavoidable Set Blue prints von Gary Mcguire
Bzw. den Autoren von:
There is no 16-Clue Sudoku: Solving the Sudoku Minimum
Number of Clues Problem via Hitting Set Enumeration

kompletter code kann hier gefunden werden:
http://www.math.ie/checker.html
*/

struct SmallSet
   {
   int size;
   int data[ 9 ];
   };


struct UnavPat
   {
   int digits;             // # of different digits occurring
   SmallSet groups[ 9 ];   // each group consists of those cells containing the same digit
   // we only use groups[ 0 ], ..., groups[ digits - 1 ]
   int GetSize() const
      {
      int size = 0;
      for ( int i = 0;  i < digits;  i++ )
         size += groups[ i ].size;
      return size;
      }
   };


struct alignas(16) UnavoidableSet {
    // bits[0] holds indices 0-63
    // bits[1] holds indices 64-127 (we only use up to 80)
    uint64_t bits[2] = {0, 0}; 

    inline void AddClue(int index) {
        bits[index >> 6] |= (1ULL << (index & 63));
    }

    inline UnavoidableSet WithClue(int index) const {
        UnavoidableSet copy = *this;
        copy.bits[index >> 6] |= (1ULL << (index & 63));
        return copy;
    }

    inline UnavoidableSet WithClue(int index) const {
        UnavoidableSet copy = *this;
        copy.bits[index >> 6] |= (1ULL << (index & 63));
        return copy;
    }
    inline bool isDisjointFrom(const UnavoidableSet& other) const {
        return ((bits[0] & other.bits[0]) || (bits[1] & other.bits[1])==0) ;
    }

    bool HasClue(int index) const {
        return (bits[index >> 6] & (1ULL << (index & 63))) != 0;
    }

    //Für die Dead Clue Vectoren
    inline int EffectiveSize(const UnavoidableSet& dead_clues) const {
        uint64_t eff0 = bits[0] & ~dead_clues.bits[0];
        uint64_t eff1 = bits[1] & ~dead_clues.bits[1];
        return __builtin_popcountll(eff0) + __builtin_popcountll(eff1);
    }

    //fürs sortieren
    bool operator<(const UnavoidableSet& other) const {
        if (bits[1] != other.bits[1]) {
            return bits[1] < other.bits[1];
        }
        return bits[0] < other.bits[0];
    }

    int size() const {
        return __builtin_popcountll(bits[0]) + __builtin_popcountll(bits[1]);
    }

    //Um duplikate zu prunen
    bool operator==(const UnavoidableSet& other) const {
        return bits[0] == other.bits[0] && bits[1] == other.bits[1];
    }

    //Replacement für std::vector<int> cells
    template <typename Func>
    void ForEachCell(Func func) const {
        uint64_t temp0 = bits[0];
        while (temp0) {
            int idx = std::countr_zero(temp0); 
            func(idx);
            temp0 &= (temp0 - 1); 
        }

        uint64_t temp1 = bits[1];
        while (temp1) {
            int idx = std::countr_zero(temp1);
            func(idx + 64); 
            temp1 &= (temp1 - 1);
        }
    }

    //Für Higher Degree Unavoidable Sets (Cliquen)
    inline UnavoidableSet Union(const UnavoidableSet& other) const {
    UnavoidableSet result;
    result.bits[0] = bits[0] | other.bits[0];
    result.bits[1] = bits[1] | other.bits[1];
    return result;
}
};

extern int const Perms[ 6*6*6*6 ][ 9 ];

extern UnavPat const unavpat1x2[]; 
extern UnavPat const unavpat1x3[];
extern UnavPat const unavpat2x2[4][250];
extern UnavPat const unavpat2x3[4][744];
extern UnavPat const unavpat3x3[4][155];

extern int const cntpat2x2[4];
extern int const cntpat2x3[4];
extern int const cntpat3x3[4];


void FindUnavoidableSetsUsingOneBand( uint8_t const* A, std::vector< UnavoidableSet >& sets, bool transpose = false );
void FindUnavoidableSetsUsingTwoOrMoreBands( uint8_t const* A, std::vector< UnavoidableSet >& sets, bool transpose = false );
