#include <fstream>
#include <iostream>
#include <string>

#include "bb_sudoku_solver_metrics.h"

namespace
{
bool LoadPuzzleFromBinaryFile( const char* path, std::string& puzzle )
   {
   std::ifstream input( path, std::ios::binary );
   if ( !input )
      return false;

   puzzle.assign( std::istreambuf_iterator<char>( input ), std::istreambuf_iterator<char>() );
   return puzzle.size() == 81;
   }

void PrintGrid( const unsigned solution[81] )
   {
   for ( int row = 0; row < 9; ++row )
      {
      for ( int col = 0; col < 9; ++col )
         {
         unsigned value = B2V[solution[row * 9 + col]];
         std::cout << value;
         if ( col < 8 )
            std::cout << ' ';
         }
      std::cout << '\n';
      }
   }

void PrintMetrics( const BritSolverMetrics& metrics )
   {
   std::cout << "difficulty: " << ClassifyBritSolverDifficulty( metrics ) << '\n';
   std::cout << "givens: " << metrics.givens << '\n';
   std::cout << "queued singles: " << metrics.queuedSingles << '\n';
   std::cout << "processed singles: " << metrics.processedSingles << '\n';
   std::cout << "naked singles found: " << metrics.nakedSinglesFound << '\n';
   std::cout << "hidden singles found: " << metrics.hiddenSinglesFound << '\n';
   std::cout << "guessed singles: " << metrics.guessedSingles << '\n';
   std::cout << "guesses made: " << metrics.guessesMade << '\n';
   std::cout << "backtrack steps: " << metrics.backtrackSteps << '\n';
   std::cout << "contradictions: " << metrics.contradictions << '\n';
   std::cout << "max depth reached: " << metrics.maxDepthReached << '\n';
   std::cout << "cells solved: " << metrics.cellsSolved << '\n';
   std::cout << "solutions found: " << metrics.solutionsFound << '\n';
   }
}

int main()
   {
   // Name der Puzzle-Datei im aktuellen Ordner.
   // Hier einfach die Datei eintragen, die bewertet werden soll.
   const char* puzzlePath = "17_clue_puzzle.txt";
   std::string puzzle;

   if ( !LoadPuzzleFromBinaryFile( puzzlePath, puzzle ) )
      {
      std::cerr << "failed to read 81-byte puzzle from " << puzzlePath << '\n';
      return 1;
      }

   BritSolverInstrumented solver;
   BritSolverMetrics metrics = {};
   unsigned completions[2][81] = {};

   int solutionCount = solver.GetNumberOfCompletions( puzzle.c_str(), completions, metrics );

   std::cout << "puzzle file: " << puzzlePath << '\n';
   std::cout << "puzzle: " << puzzle << '\n';
   std::cout << "solution count: " << solutionCount << '\n';
   PrintMetrics( metrics );

   if ( solutionCount > 0 )
      {
      std::cout << "solution:\n";
      PrintGrid( completions[0] );
      }

   return 0;
   }
