#pragma once
#include "defs.h"
#include "board.h"
#include "eval.h"
#include "uci.h"

/* 
These are the score bounds for the range of the mating scores
[-INFINITY_SCORE, -MATE_VALUE ... -MATE_SCORE, ... score ... MATE_SCORE ... MATE_VALUE, INFINITY_SCORE]
*/
#define INFINITY_SCORE 50000
#define MATE_VALUE 49000
#define MATE_SCORE 48000

// max ply that we can reach within a search
#define MAX_PLY 64

extern U64 nodes;
extern int ply;

extern int pv_table[MAX_PLY][MAX_PLY];

extern int follow_pv;
extern int score_pv;

void search_position(int depth);