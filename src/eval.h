#pragma once
#include "defs.h"
#include "board.h"

// game phases
enum { OPENING, ENDGAME, MIDDLEGAME };

// piece types
enum { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };

extern const int MATERIAL_SCORE[2][12];

void init_evaluation_masks();
int evaluate();