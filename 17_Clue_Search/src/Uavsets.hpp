#pragma once
#include <bitset>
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

   

struct UnavoidableSet {
    std::bitset<128> mask; 
    
    void AddClue(int index) {
        mask.set(index);
    }

    bool HasClue(int index) const {
        return mask.test(index);
    }

    // Comparison for std::sort and std::unique
    bool operator<(const UnavoidableSet& other) const {
       for (int i = 127; i >= 0; --i) {
            bool a = mask[i];
            bool b = other.mask[i];
            if (a != b) return b; // If b is 1 and a is 0, then a < b
        }
        return false;
    }
    
    int size() const {
        return mask.count();
    }

    // REQUIRED FOR std::unique 
    bool operator==(const UnavoidableSet& other) const {
        return mask == other.mask;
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
