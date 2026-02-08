#include "bb_sudoku_solver.h"
#include "bb_sudoku_tables.h"
#include "../../ED_Generator/src/Sudoku_Definitions.hpp"

static bool IsValidCompletion( char const* puzzle, unsigned const* completion )
   {
   // first make sure that the completion actually is a correctly completed Sudoku
   for ( int g = 0;  g < 27;  g++ )
      {  
      unsigned digits = 0;
      for ( int i = 0;  i < 9;  i++ )
         digits |= completion[ Group[ g ][ i ] ];
      if ( digits != 0x1FF )
         return false;
      }
   // now check that the completion is a completion of the given puzzle
   for ( int i = 0;  i < 81;  i++ )
      if ( puzzle[ i ] != '0'  &&  puzzle[ i ] != (B2V[ completion[ i ] ] + '0') )
         return false;
   return true;
   }

int GetNumberOfCompletionsOfPuzzle( char const* puzzle )
   {
   BritSolver solver;
   unsigned completions[ 2 ][ 81 ];
   int const numcomp = solver.GetNumberOfCompletions( puzzle, completions );
   // if two completions were found make sure that
   //   (i)  the completions are in fact valid completions of the given puzzle;
   //   (ii) the completions are different.
   if ( numcomp > 1  &&  (! IsValidCompletion( puzzle, completions[ 0 ] )  ||
        ! IsValidCompletion( puzzle, completions[ 1 ] )  ||  0 == memcmp( completions[ 0 ], completions[ 1 ], 81 * 4 )) )
      return -1;
   return numcomp;
   }


   // New helper function to extract the two conflicting solutions
// Returns true if 2 different solutions were found, false otherwise.
bool GetTwoDifferentSolutions(char const* puzzle, Grid& out1, Grid& out2)
{
    BritSolver solver;
    unsigned completions[2][81];
    
    // The solver already stops after finding 2 solutions
    int numcomp = solver.GetNumberOfCompletions(puzzle, completions);

    if (numcomp < 2) {
        return false; // Unique or no solution
    }

    
    if (!IsValidCompletion(puzzle, completions[0]) || 
        !IsValidCompletion(puzzle, completions[1]) || 
        0 == memcmp(completions[0], completions[1], 81 * sizeof(unsigned))) 
    {
        return false;
    }

    for (int i = 0; i < 81; ++i) {
        out1[i] = static_cast<uint8_t>(B2V[completions[0][i]]);
        out2[i] = static_cast<uint8_t>(B2V[completions[1][i]]);
    }

    return true;
}