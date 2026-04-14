#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cctype>

#include "bb_sudoku_solver_metrics.h"

namespace
{
std::string TrimWhitespace( const std::string& s )
   {
   std::string out;
   out.reserve( s.size() );
   for ( char c : s )
      if ( !std::isspace( static_cast<unsigned char>( c ) ) )
         out.push_back( c );
   return out;
   }

bool IsValidPuzzleString( const std::string& s )
   {
   if ( s.size() != 81 )
      return false;
   for ( char c : s )
      if ( c != '.' && ( c < '1' || c > '9' ) )
         return false;
   return true;
   }

bool LoadPuzzlesFromTextFile( const char* path, std::vector<std::string>& puzzles )
   {
   std::ifstream input( path );
   if ( !input )
      return false;

   std::string line;
   while ( std::getline( input, line ) )
      {
      std::string cleaned = TrimWhitespace( line );
      if ( cleaned.empty() )
         continue;
      if ( cleaned.size() == 81 )
         {
         if ( IsValidPuzzleString( cleaned ) )
            puzzles.push_back( cleaned );
         continue;
         }
      if ( cleaned.size() > 81 && cleaned.size() % 81 == 0 )
         {
         for ( size_t pos = 0; pos < cleaned.size(); pos += 81 )
            {
            std::string puzzle = cleaned.substr( pos, 81 );
            if ( IsValidPuzzleString( puzzle ) )
               puzzles.push_back( puzzle );
            }
         continue;
         }
      }

   return !puzzles.empty();
   }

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
   std::cout << "difficulty score: " << ComputeBritSolverDifficultyScore( metrics ) << " (1 = easy, 12 = hard)" << '\n';
   std::cout << "difficulty: " << ClassifyBritSolverDifficulty( metrics ) << '\n';
   std::cout << "queued singles: " << metrics.queuedSingles << '\n';
   std::cout << "processed singles: " << metrics.processedSingles << '\n';
   std::cout << "naked singles found: " << metrics.nakedSinglesFound << '\n';
   std::cout << "hidden singles found: " << metrics.hiddenSinglesFound << '\n';
   std::cout << "guessed singles: " << metrics.guessedSingles << '\n';
   std::cout << "guesses made: " << metrics.guessesMade << '\n';
   std::cout << "backtrack steps: " << metrics.backtrackSteps << '\n';
   std::cout << "contradictions: " << metrics.contradictions << '\n';
   std::cout << "max depth reached: " << metrics.maxDepthReached << '\n';
   std::cout << "solutions found: " << metrics.solutionsFound << '\n';
   }
}

int main( int argc, char* argv[] )
   {
   const char* puzzlePath = argc >= 2 ? argv[1] : "17_Clue_Puzzles.txt";
   std::vector<std::string> puzzles;

   if ( !LoadPuzzlesFromTextFile( puzzlePath, puzzles ) )
      {
      std::string singlePuzzle;
      if ( !LoadPuzzleFromBinaryFile( puzzlePath, singlePuzzle ) )
         {
         std::cerr << "failed to read puzzles from " << puzzlePath << '\n';
         return 1;
         }
      if ( IsValidPuzzleString( singlePuzzle ) )
         puzzles.push_back( singlePuzzle );
      }

   BritSolverInstrumented solver;
   unsigned completions[2][81] = {};

   std::cout << "index\tscore\tguesses\tbacktracks\thiddenSingles\tsolutions\n";
   for ( size_t i = 0; i < puzzles.size(); ++i )
      {
      BritSolverMetrics metrics = {};
      int solutionCount = solver.GetNumberOfCompletions( puzzles[i].c_str(), completions, metrics );
      int score = ComputeBritSolverDifficultyScore( metrics );
      std::cout << (i + 1)
                << '\t' << score
                << '\t' << metrics.guessesMade
                << '\t' << metrics.backtrackSteps
                << '\t' << metrics.hiddenSinglesFound
                << '\t' << solutionCount
                << '\n';
      }

   return 0;
   }
