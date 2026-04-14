/****************************************************************\
**  BB_Sudoku  Instrumented Bit Based Sudoku Solver             **
\****************************************************************/

#ifndef BB_SUDOKU_SOLVER_METRICS_H
#define BB_SUDOKU_SOLVER_METRICS_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "bb_sudoku_tables.h"

struct Instrumented_Grid_Type
   {
   int      CellsLeft;
   unsigned Grid[81];
   unsigned Grp[27];
   };

struct BritSolverMetrics
   {
   int givens;
   int queuedSingles;
   int processedSingles;
   int nakedSinglesFound;
   int hiddenSinglesFound;
   int guessedSingles;
   int guessesMade;
   int backtrackSteps;
   int contradictions;
   int maxDepthReached;
   int solutionsFound;
   int cellsSolved;
   int puzzlesSolved;
   int puzzlesTested;
   };

inline BritSolverMetrics MakeEmptyBritSolverMetrics()
   {
   BritSolverMetrics metrics = {};
   return metrics;
   }

inline int ComputeBritSolverDifficultyScore( const BritSolverMetrics& metrics )
   {
   if ( metrics.guessesMade == 0 )
      {
      if ( metrics.hiddenSinglesFound == 0 )
         return 1;
      if ( metrics.hiddenSinglesFound <= 2 )
         return 2;
      if ( metrics.hiddenSinglesFound <= 4 )
         return 3;
      if ( metrics.hiddenSinglesFound <= 6 )
         return 4;
      if ( metrics.hiddenSinglesFound <= 8 )
         return 5;
      return 6;
      }

   int score = 6 + ( metrics.guessesMade < 6 ? metrics.guessesMade : 6 );
   if ( metrics.backtrackSteps > 0 )
      score += 1;
   if ( metrics.maxDepthReached >= 4 )
      score += 1;
   if ( metrics.contradictions > 0 )
      score += 1;
   if ( score > 12 )
      score = 12;
   return score;
   }

inline const char* ClassifyBritSolverDifficulty( const BritSolverMetrics& metrics )
   {
   int score = ComputeBritSolverDifficultyScore( metrics );
   if ( score <= 2 )
      return "easy";
   if ( score <= 5 )
      return "medium";
   if ( score <= 8 )
      return "hard";
   if ( score <= 10 )
      return "expert";
   return "extreme";
   }

class BritSolverInstrumented
   {
   private:
      enum SingleSource
         {
         SingleSourceGiven,
         SingleSourceNaked,
         SingleSourceHidden,
         SingleSourceGuess
         };

      Instrumented_Grid_Type G[128];
      unsigned int SolGrid[81];
      int   SingleCnt;
      char  SinglePos[1024];
      unsigned int SingleVal[1024];
      SingleSource SingleOrigin[1024];
      int  Changed;
      char ChangedGroup[27];
      char ChangedLC[27];
      int  SingleGroup[27];
      char GuessPos[128];
      unsigned GuessVal[128];
      long  PuzzleCnt;
      long  SolvedCnt;
      int   No_Sol;
      int   PIdx;
      int   LastPos;
      BritSolverMetrics* ActiveMetrics;

   public:
      BritSolverInstrumented() : ActiveMetrics( NULL ) {}

      int GetNumberOfCompletions( char const* puzzle, unsigned completions[][ 81 ], BritSolverMetrics& metrics )
         {
         metrics = MakeEmptyBritSolverMetrics();
         ActiveMetrics = &metrics;
         int PuzSolCnt = 0;

         SingleCnt = 0;
         PuzzleCnt = 0;
         SolvedCnt = 0;
         LastPos = 0;
         G[ 0 ].CellsLeft = 81;
         PIdx = 0;
         Changed = 1;
         No_Sol = 0;
         for ( int i = 0;  i < 81;  i++ )
            {
            G[0].Grid[ i ] = 0x1FF;
            SolGrid[ i ] = 0;
            }
         for ( int i = 0;  i < 27;  i++ )
            G[ 0 ].Grp[ i ] = ChangedGroup[ i ] = ChangedLC[ i ] = SingleGroup[ i ] = 0;

         for ( int c = 0;  c < 81;  c++ )
            if ( puzzle[ c ] >= '1'  &&  puzzle[ c ] <= '9' )
               {
               metrics.givens++;
               PushSingle( static_cast< char >( c ), V2B[ puzzle[ c ] - '0' ], SingleSourceGiven );
               }

         while ( Changed )
            {
            if ( !No_Sol )
               {
               if ( SingleCnt )
                  {
                  if ( SingleCnt > 2 )
                     ProcessInitSingles();
                  if ( SingleCnt )
                     ProcessSingles();
                  if ( ! G[PIdx].CellsLeft )
                     {
                     if ( ! No_Sol )
                        {
                        memcpy( completions[ PuzSolCnt++ ], SolGrid, 81 * 4 );
                        metrics.solutionsFound = PuzSolCnt;
                        metrics.puzzlesSolved = ++SolvedCnt > 0 ? 1 : 0;
                        metrics.puzzlesTested = ++PuzzleCnt > 0 ? 1 : 0;
                        if ( PuzSolCnt > 1 )
                           {
                           ActiveMetrics = NULL;
                           return 2;
                           }
                        }
                     No_Sol = Changed = 1;
                     continue;
                     }
                  }

               if ( Changed )
                  {
                  FindHiddenSingles();
                  if ( SingleCnt )
                     continue;
                  }
               }

            MakeGuess();
            if ( No_Sol )
               break;
            if ( PIdx > 62 ) { printf( "Max Depth exceeded, recompile for more depth.\n\n" ); exit( 0 ); }
            }

         metrics.solutionsFound = PuzSolCnt;
         metrics.puzzlesSolved = PuzSolCnt > 0 ? 1 : 0;
         metrics.puzzlesTested = 1;
         ActiveMetrics = NULL;
         return PuzSolCnt;
         }

   private:
      void PushSingle( char p, unsigned b, SingleSource source )
         {
         SinglePos[SingleCnt] = p;
         SingleVal[SingleCnt] = b;
         SingleOrigin[SingleCnt] = source;
         SingleCnt++;
         Changed = 1;
         if ( ActiveMetrics )
            {
            ActiveMetrics->queuedSingles++;
            if ( source == SingleSourceNaked )
               ActiveMetrics->nakedSinglesFound++;
            else if ( source == SingleSourceHidden )
               ActiveMetrics->hiddenSinglesFound++;
            else if ( source == SingleSourceGuess )
               ActiveMetrics->guessedSingles++;
            }
         }

      void MarkChanged( int x )
         {
         ChangedGroup[C2Grp[x][0]] = ChangedGroup[C2Grp[x][1]] = ChangedGroup[C2Grp[x][2]] = Changed = 1;
         }

      void RecordProcessedSingle( int index )
         {
         if ( !ActiveMetrics )
            return;
         ActiveMetrics->processedSingles++;
         ActiveMetrics->cellsSolved++;
         if ( SingleOrigin[index] == SingleSourceGuess && PIdx > ActiveMetrics->maxDepthReached )
            ActiveMetrics->maxDepthReached = PIdx;
         if ( PIdx > ActiveMetrics->maxDepthReached )
            ActiveMetrics->maxDepthReached = PIdx;
         }

      void RecordContradiction()
         {
         if ( ActiveMetrics )
            ActiveMetrics->contradictions++;
         }

      void ProcessInitSingles()
         {
         while ( SingleCnt > 2 )
            {
            for ( int i = 0;  i < SingleCnt;  i++ )
               {
               int t = SinglePos[ i ];
               unsigned b = SingleVal[ i ];
               if ( G[PIdx].Grid[t] == 0 )
                  continue;
               if ( (G[PIdx].Grid[t] & b) == 0 )
                  {
                  RecordContradiction();
                  No_Sol = 1;
                  SingleCnt = Changed = 0;
                  return;
                  }
               RecordProcessedSingle( i );
               SolGrid[SinglePos[i]] = SingleVal[i];
               G[PIdx].CellsLeft--;
               G[PIdx].Grid[t] = 0;
               for ( int g = 0;  g < 3;  g++ )
                  {
                  if ( G[PIdx].Grp[C2Grp[t][g]] & b )
                     {
                     RecordContradiction();
                     No_Sol = 1;
                     SingleCnt = Changed = 0;
                     return;
                     }
                  G[PIdx].Grp[C2Grp[t][g]] |= b;
                  SingleGroup[C2Grp[t][g]]  = 1;
                  }
               }
            SingleCnt = 0;
            for ( int i = 0;  i < 27;  i++ )
               if ( SingleGroup[i] )
                  {
                  SingleGroup[i] = 0;
                  for ( int j = 0;  j < 9;  j++ )
                     {
                     int t2 = Group[i][j];
                     unsigned b = G[PIdx].Grp[i];
                     if ( G[PIdx].Grid[t2] & b )
                        {
                        G[PIdx].Grid[t2] &= ~b;
                        if ( G[PIdx].Grid[t2] == 0 )
                           {
                           RecordContradiction();
                           No_Sol = 1;
                           SingleCnt = 0;
                           Changed = 0;
                           return;
                           }
                        if ( B2V[G[PIdx].Grid[t2]] )
                           PushSingle( static_cast< char >( t2 ), G[PIdx].Grid[t2], SingleSourceNaked );
                        MarkChanged(t2);
                        }
                     }
                  }
            }
         }

      void ProcessSingles()
         {
         for ( int i = 0;  i < SingleCnt;  i++ )
            {
            int t = SinglePos[i];
            unsigned b = SingleVal[i];
            if ( G[PIdx].Grid[t] == 0 )
               continue;
            if ( (G[PIdx].Grid[t] & b) == 0 )
               {
               RecordContradiction();
               No_Sol = 1;
               SingleCnt = Changed = 0;
               return;
               }
            RecordProcessedSingle( i );
            SolGrid[SinglePos[i]] = SingleVal[i];
            G[PIdx].CellsLeft--;
            G[PIdx].Grid[t] = 0;
            for ( int g = 0;  g < 3;  g++ )
               G[PIdx].Grp[C2Grp[t][g]] |= b;
            for ( int g = 0;  g < 20;  g++ )
               {
               int t2 = In_Groups[t][g];
               if ( G[PIdx].Grid[t2] & b )
                  {
                  G[PIdx].Grid[t2] ^= b;
                  if ( G[PIdx].Grid[t2] == 0 )
                     {
                     RecordContradiction();
                     No_Sol = 1;
                     SingleCnt = 0;
                     Changed = 0;
                     return;
                     }
                  if ( B2V[G[PIdx].Grid[t2]] )
                     PushSingle( static_cast< char >( t2 ), G[PIdx].Grid[t2], SingleSourceNaked );
                  MarkChanged(t2);
                  }
               }
            }
         SingleCnt = 0;
         }

      void FindHiddenSingles()
         {
         for ( int i = 0;  i < 27;  i++ )
            if ( ChangedGroup[i] )
               {
               ChangedLC[i] = 1;
               unsigned t1 = 0;
               unsigned t2 = 0;
               for ( int j = 0;  j < 9;  j++ )
                  {
                  unsigned b = G[PIdx].Grid[Group[i][j]];
                  t2 |= (t1 & b);
                  t1 |= b;
                  }
               if ( (t1 | G[PIdx].Grp[i]) != 0x01FF )
                  {
                  RecordContradiction();
                  No_Sol = 1;
                  SingleCnt = 0;
                  Changed = 0;
                  return;
                  }
               unsigned t3 = t2 ^ t1;
               if ( t3 )
                  {
                  for ( int j = 0;  j < 9;  j++ )
                     if ( t3 & G[PIdx].Grid[Group[i][j]] )
                        {
                        unsigned t = t3 & G[PIdx].Grid[Group[i][j]];
                        if ( B2V[t] == 0 )
                           {
                           RecordContradiction();
                           No_Sol = 1;
                           SingleCnt = 0;
                           Changed = 0;
                           return;
                           }
                        PushSingle( static_cast< char >( Group[i][j] ), t, SingleSourceHidden );
                        if ( t3 == t )
                           return;
                        t3 ^= t;
                        }
                  }
               ChangedGroup[i] = 0;
               }
         Changed = 0;
         }

      void MakeGuess()
         {
         Changed = 1;
         SingleCnt = 0;
         while ( No_Sol )
            {
            if ( PIdx == 0 )
               return;
            if ( ActiveMetrics )
               ActiveMetrics->backtrackSteps++;
            G[PIdx-1].Grid[GuessPos[PIdx]] ^= GuessVal[PIdx];
            if ( G[PIdx-1].Grid[GuessPos[PIdx]] )
               {
               if ( B2V[G[PIdx-1].Grid[GuessPos[PIdx]]] )
                  PushSingle( GuessPos[PIdx], G[PIdx-1].Grid[GuessPos[PIdx]], SingleSourceNaked );
               No_Sol = 0;
               MarkChanged( GuessPos[PIdx] );
               PIdx--;
               return;
               }
            PIdx--;
            }

         G[PIdx+1] = G[PIdx];
         PIdx++;
         if ( ActiveMetrics )
            {
            ActiveMetrics->guessesMade++;
            if ( PIdx > ActiveMetrics->maxDepthReached )
               ActiveMetrics->maxDepthReached = PIdx;
            }

         char mt = 99;
         int i = LastPos;
         do
            {
            if ( NSet[G[PIdx].Grid[i]] < mt  &&  NSet[G[PIdx].Grid[i]] > 1 )
               {
               GuessPos[PIdx] = i;
               mt = NSet[G[PIdx].Grid[i]];
               if ( mt == 2 )
                  break;
               }
            if ( ++i == 81 )
               i = 0;
            }
         while ( i != LastPos );
         LastPos = i;

         No_Sol = 1;
         unsigned v = G[PIdx].Grid[GuessPos[PIdx]];
         if ( v )
            {
            v &= -v;
            GuessVal[PIdx] = v;
            PushSingle( GuessPos[PIdx], v, SingleSourceGuess );
            Changed = 1;
            No_Sol = 0;
            }
         }
   };

#endif
