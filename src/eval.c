#include "eval.h"

/*
          Rank mask            File mask           Isolated mask        Passed pawn mask
        for square a6        for square f2         for square g2          for square c4

    8  0 0 0 0 0 0 0 0    8  0 0 0 0 0 1 0 0    8  0 0 0 0 0 1 0 1     8  0 1 1 1 0 0 0 0
    7  0 0 0 0 0 0 0 0    7  0 0 0 0 0 1 0 0    7  0 0 0 0 0 1 0 1     7  0 1 1 1 0 0 0 0
    6  1 1 1 1 1 1 1 1    6  0 0 0 0 0 1 0 0    6  0 0 0 0 0 1 0 1     6  0 1 1 1 0 0 0 0
    5  0 0 0 0 0 0 0 0    5  0 0 0 0 0 1 0 0    5  0 0 0 0 0 1 0 1     5  0 1 1 1 0 0 0 0
    4  0 0 0 0 0 0 0 0    4  0 0 0 0 0 1 0 0    4  0 0 0 0 0 1 0 1     4  0 0 0 0 0 0 0 0
    3  0 0 0 0 0 0 0 0    3  0 0 0 0 0 1 0 0    3  0 0 0 0 0 1 0 1     3  0 0 0 0 0 0 0 0
    2  0 0 0 0 0 0 0 0    2  0 0 0 0 0 1 0 0    2  0 0 0 0 0 1 0 1     2  0 0 0 0 0 0 0 0
    1  0 0 0 0 0 0 0 0    1  0 0 0 0 0 1 0 0    1  0 0 0 0 0 1 0 1     1  0 0 0 0 0 0 0 0

       a b c d e f g h       a b c d e f g h       a b c d e f g h        a b c d e f g h 
*/

// file masks [square]
U64 file_masks[64];

// rank masks [square]
U64 rank_masks[64];

// isolated pawn masks [square]
U64 isolated_masks[64];

// white passed pawn masks [square]
U64 white_passed_masks[64];

// black passed pawn masks [square]
U64 black_passed_masks[64];

// extract rank from a square [square]
const int GET_RANK[64] = {
    7, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 5, 5, 5, 5,
    4, 4, 4, 4, 4, 4, 4, 4,
    3, 3, 3, 3, 3, 3, 3, 3,
    2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 0, 0, 0
};

// material score

/*
    ♙ =   100   = ♙
    ♘ =   300   = ♙ * 3
    ♗ =   350   = ♙ * 3 + ♙ * 0.5
    ♖ =   500   = ♙ * 5
    ♕ =   1000  = ♙ * 10
    ♔ =   10000 = ♙ * 100
    
*/

// material score [game phase][piece]
const int MATERIAL_SCORE[2][12] = {
    // opening material score
    82, 337, 365, 477, 1025, 12000, -82, -337, -365, -477, -1025, -12000,
    
    // endgame material score
    94, 281, 297, 512,  936, 12000, -94, -281, -297, -512,  -936, -12000
};

// game phase scores
const int OPENING_PHASE_SCORE = 6192;
const int ENDGAME_PHASE_SCORE = 518;

// positional piece scores [game phase][piece][square]
const int POSITIONAL_SCORE[2][6][64] = {
    // opening positional piece scores //
    //pawn
    0,   0,   0,   0,   0,   0,  0,   0,
    98, 134,  61,  95,  68, 126, 34, -11,
    -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
    0,   0,   0,   0,   0,   0,  0,   0,
    
    // knight
    -167, -89, -34, -49,  61, -97, -15, -107,
    -73, -41,  72,  36,  23,  62,   7,  -17,
    -47,  60,  37,  65,  84, 129,  73,   44,
    -9,  17,  19,  53,  37,  69,  18,   22,
    -13,   4,  16,  13,  28,  19,  21,   -8,
    -23,  -9,  12,  10,  19,  17,  25,  -16,
    -29, -53, -12,  -3,  -1,  18, -14,  -19,
    -105, -21, -58, -33, -17, -28, -19,  -23,
    
    // bishop
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
    -4,   5,  19,  50,  37,  37,   7,  -2,
    -6,  13,  13,  26,  34,  12,  10,   4,
    0,  15,  15,  15,  14,  27,  18,  10,
    4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21,
    
    // rook
    32,  42,  32,  51, 63,  9,  31,  43,
    27,  32,  58,  62, 80, 67,  26,  44,
    -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26,
    
    // queen
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
    -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
    -1, -18,  -9,  10, -15, -25, -31, -50,
    
    // king
    -65,  23,  16, -15, -56, -34,   2,  13,
    29,  -1, -20,  -7,  -8,  -4, -38, -29,
    -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
    1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14,


    // Endgame positional piece scores //

    //pawn
    0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
    94, 100,  85,  67,  56,  53,  82,  84,
    32,  24,  13,   5,  -2,   4,  17,  17,
    13,   9,  -3,  -7,  -7,  -8,   3,  -1,
    4,   7,  -6,   1,   0,  -5,  -1,  -8,
    13,   8,   8,  10,  13,   0,   2,  -7,
    0,   0,   0,   0,   0,   0,   0,   0,
    
    // knight
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64,
    
    // bishop
    -14, -21, -11,  -8, -7,  -9, -17, -24,
    -8,  -4,   7, -12, -3, -13,  -4, -14,
    2,  -8,   0,  -1, -2,   6,   0,   4,
    -3,   9,  12,   9, 14,  10,   3,   2,
    -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17,
    
    // rook
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
    7,  7,  7,  5,  4,  -3,  -5,  -3,
    4,  3, 13,  1,  2,   1,  -1,   2,
    3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20,
    
    // queen
    -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
    3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41,
    
    // king
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
    10,  17,  23,  15,  20,  45,  44,  13,
    -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

// mirror positional score tables for opposite side
const int MIRROR_SCORE[128] = {
	a1, b1, c1, d1, e1, f1, g1, h1,
	a2, b2, c2, d2, e2, f2, g2, h2,
	a3, b3, c3, d3, e3, f3, g3, h3,
	a4, b4, c4, d4, e4, f4, g4, h4,
	a5, b5, c5, d5, e5, f5, g5, h5,
	a6, b6, c6, d6, e6, f6, g6, h6,
	a7, b7, c7, d7, e7, f7, g7, h7,
	a8, b8, c8, d8, e8, f8, g8, h8
};

// mobility units (values from engine Fruit reloaded)
static const int BISHOP_UNIT = 4;
static const int QUEEN_UNIT = 9;

// mobility bonuses (values from engine Fruit reloaded)
static const int BISHOP_MOBILITY_OPENING = 5;
static const int BISHOP_MOBILITY_ENDGAME = 5;
static const int QUEEN_MOBILITY_OPENING = 1;
static const int QUEEN_MOBILITY_ENDGAME = 2;

// double pawns penalty
const int DOUBLE_PAWN_PENALTY_OPENING = -5;
const int DOUBLE_PAWN_PENALTY_ENDGAME = -10;

// isolated pawn penalty
const int ISOLATED_PAWN_PENALTY_OPENING = -5;
const int ISOLATED_PAWN_PENALTY_ENDGAME = -10;

// passed pawn bonus
const int PASSED_PAWN_BONUS[8] = { 0, 10, 30, 50, 75, 100, 150, 200 }; 

// semi open file score
const int SEMI_OPEN_FILE_BONUS = 10;

// open file score
const int OPEN_FILE_SCORE = 15;

// king's shield bonus
const int KING_SHIELD_BONUS = 5;

// set file or rank mask
U64 set_file_rank_mask(int file_number, int rank_number) {
    // file or rank mask
    U64 mask = 0ULL;
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            if (file_number != -1) {
                // on file match
                if (file == file_number) {
                    // set bit on mask
                    SET_BIT(mask, square);
                }
            } else if (rank_number != -1) {
                // on rank match
                if (rank == rank_number) {
                    // set bit on mask
                    SET_BIT(mask, square);
                }
            }
        }
    }
    
    // return mask
    return mask;
}

// init evaluation masks
void init_evaluation_masks() {
    /******** Init file masks ********/
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // init file mask for a current square
            file_masks[square] |= set_file_rank_mask(file, -1);
        }
    }
    
    /******** Init rank masks ********/
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // init file mask for a current square
            rank_masks[square] |= set_file_rank_mask(-1, rank);
        }
    }
    
    /******** Init isolated masks ********/
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // init file mask for a current square
            isolated_masks[square] |= set_file_rank_mask(file - 1, -1);
            isolated_masks[square] |= set_file_rank_mask(file + 1, -1);
        }
    }
    
    /******** White passed masks ********/
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // init file mask for a current square
            white_passed_masks[square] |= set_file_rank_mask(file - 1, -1);
            white_passed_masks[square] |= set_file_rank_mask(file, -1);
            white_passed_masks[square] |= set_file_rank_mask(file + 1, -1);
            
            // loop over redudant ranks
            for (int i = 0; i < (8 - rank); ++i) {
                // reset redudant bits 
                white_passed_masks[square] &= ~rank_masks[(7 - i) * 8 + file];
            }
        }
    }
    
    /******** Black passed masks ********/
    
    // loop over ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // init file mask for a current square
            black_passed_masks[square] |= set_file_rank_mask(file - 1, -1);
            black_passed_masks[square] |= set_file_rank_mask(file, -1);
            black_passed_masks[square] |= set_file_rank_mask(file + 1, -1);
            
            // loop over redudant ranks
            for (int i = 0; i < rank + 1; ++i) {
                // reset redudant bits 
                black_passed_masks[square] &= ~rank_masks[i * 8 + file];
            }
        }
    }
}

// get game phase score
static inline int get_game_phase_score() {
    /*
        The game phase score of the game is derived from the pieces
        (not counting pawns and kings) that are still on the board.
        The full material starting position game phase score is:
        
        4 * knight material score in the opening +
        4 * bishop material score in the opening +
        4 * rook material score in the opening +
        2 * queen material score in the opening
    */
    
    // white & black game phase scores
    int white_piece_scores = 0;
    int black_piece_scores = 0;
    
    // loop over white pieces
    for (int piece = N; piece <= Q; ++piece) {
        white_piece_scores += count_bits(bitboards[piece]) * MATERIAL_SCORE[OPENING][piece];
    }
    
    // loop over black pieces
    for (int piece = n; piece <= q; ++piece) {
        black_piece_scores += count_bits(bitboards[piece]) * -MATERIAL_SCORE[OPENING][piece];
    }
    
    // return game phase score
    return white_piece_scores + black_piece_scores;
}

// position evaluation
int evaluate() {
    // get game phase score
    int game_phase_score = get_game_phase_score();
    
    // game phase (opening, middle game, endgame)
    int game_phase = -1;
    
    // pick up game phase based on game phase score
    if (game_phase_score > OPENING_PHASE_SCORE) {
        game_phase = OPENING;
    } else if (game_phase_score < ENDGAME_PHASE_SCORE) {
        game_phase = ENDGAME;
    } else {
        game_phase = MIDDLEGAME;
    }

    // static evaluation score
    int score = 0;
    int score_opening = 0;
    int score_endgame = 0;
    
    // current pieces bitboard copy
    U64 bitboard;
    
    // init piece & square
    int piece;
    int square;

    // penalties
    int double_pawns = 0;
    
    // loop over piece bitboards
    for (int bb_piece = P; bb_piece <= k; ++bb_piece) {
        // init piece bitboard copy
        bitboard = bitboards[bb_piece];
        
        // loop over pieces within a bitboard
        while (bitboard) {
            // init piece
            piece = bb_piece;
            
            // init square
            square = get_ls1b_index(bitboard);
            
            // get opening/endgame material score
            score_opening += MATERIAL_SCORE[OPENING][piece];
            score_endgame += MATERIAL_SCORE[ENDGAME][piece];
            
            // score positional piece scores
            switch (piece) {
                // evaluate white pawns
                case P:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][PAWN][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][PAWN][square];

                    // double pawn penalty
                    double_pawns = count_bits(bitboards[P] & file_masks[square]);
                    
                    // on double pawns (tripple, etc)
                    if (double_pawns > 1) {
                        score_opening += (double_pawns - 1) * DOUBLE_PAWN_PENALTY_OPENING;
                        score_endgame += (double_pawns - 1) * DOUBLE_PAWN_PENALTY_ENDGAME;
                    }
                    
                    // on isolated pawn
                    if ((bitboards[P] & isolated_masks[square]) == 0) {
                        // give an isolated pawn penalty
                        score_opening += ISOLATED_PAWN_PENALTY_OPENING;
                        score_endgame += ISOLATED_PAWN_PENALTY_ENDGAME;
                    }
                    // on passed pawn
                    if ((white_passed_masks[square] & bitboards[p]) == 0) {
                        // give passed pawn bonus
                        score_opening += PASSED_PAWN_BONUS[GET_RANK[square]];
                        score_endgame += PASSED_PAWN_BONUS[GET_RANK[square]];
                    }
                    
                    break;
                
                // evaluate white knights
                case N:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][KNIGHT][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][KNIGHT][square];
                    
                    break;
                
                // evaluate white bishops
                case B:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][BISHOP][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][BISHOP][square];
                    
                    // mobility
                    score_opening += (count_bits(get_bishop_attacks(square, occupancies[BOTH])) - BISHOP_UNIT) * BISHOP_MOBILITY_OPENING;
                    score_endgame += (count_bits(get_bishop_attacks(square, occupancies[BOTH])) - BISHOP_UNIT) * BISHOP_MOBILITY_ENDGAME;                    
                    break;
                
                // evaluate white rooks
                case R:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][ROOK][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][ROOK][square];
                    
                    // semi open file
                    if ((bitboards[P] & file_masks[square]) == 0) {
                        // add semi open file bonus
                        score_opening += SEMI_OPEN_FILE_BONUS;
                        score_endgame += SEMI_OPEN_FILE_BONUS;
                    }
                    
                    // open file
                    if (((bitboards[P] | bitboards[p]) & file_masks[square]) == 0) {
                        // add open file bonus
                        score_opening += OPEN_FILE_SCORE;
                        score_endgame += OPEN_FILE_SCORE;
                    }
                    
                    break;
                
                // evaluate white queens
                case Q:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][QUEEN][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][QUEEN][square];
                    
                    // mobility
                    score_opening += (count_bits(get_queen_attacks(square, occupancies[BOTH])) - QUEEN_UNIT) * QUEEN_MOBILITY_OPENING;
                    score_endgame += (count_bits(get_queen_attacks(square, occupancies[BOTH])) - QUEEN_UNIT) * QUEEN_MOBILITY_ENDGAME;                    
                    break;
                
                // evaluate white king
                case K:
                    // get opening/endgame positional score
                    score_opening += POSITIONAL_SCORE[OPENING][KING][square];
                    score_endgame += POSITIONAL_SCORE[ENDGAME][KING][square];
                    
                    // semi open file
                    if ((bitboards[P] & file_masks[square]) == 0) {
                        // add semi open file penalty
                        score_opening -= SEMI_OPEN_FILE_BONUS;
                        score_endgame -= SEMI_OPEN_FILE_BONUS;
                    }
                    
                    // open file
                    if (((bitboards[P] | bitboards[p]) & file_masks[square]) == 0) {
                        // add open file penalty
                        score_opening -= OPEN_FILE_SCORE;
                        score_endgame -= OPEN_FILE_SCORE;
                    }
                    
                    // king safety bonus
                    score_opening += count_bits(king_attacks[square] & occupancies[WHITE]) * KING_SHIELD_BONUS;
                    score_endgame += count_bits(king_attacks[square] & occupancies[WHITE]) * KING_SHIELD_BONUS;
                    
                    break;

                // evaluate black pawns
                case p:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][PAWN][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][PAWN][MIRROR_SCORE[square]];
                    
                    // double pawn penalty
                    double_pawns = count_bits(bitboards[p] & file_masks[square]);
                    
                    // on double pawns (tripple, etc)
                    if (double_pawns > 1) {
                        score_opening -= (double_pawns - 1) * DOUBLE_PAWN_PENALTY_OPENING;
                        score_endgame -= (double_pawns - 1) * DOUBLE_PAWN_PENALTY_ENDGAME;
                    }
                    
                    // on isolated pawn
                    if ((bitboards[p] & isolated_masks[square]) == 0) {
                        // give an isolated pawn penalty
                        score_opening -= ISOLATED_PAWN_PENALTY_OPENING;
                        score_endgame -= ISOLATED_PAWN_PENALTY_ENDGAME;
                    }
                    // on passed pawn
                    if ((black_passed_masks[square] & bitboards[P]) == 0) {
                        // give passed pawn bonus
                        score_opening -= PASSED_PAWN_BONUS[GET_RANK[square]];
                        score_endgame -= PASSED_PAWN_BONUS[GET_RANK[square]];
                    }
                    
                    break;
                
                // evaluate black knights
                case n:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][KNIGHT][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][KNIGHT][MIRROR_SCORE[square]];
                    
                    break;
                
                // evaluate black bishops
                case b:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][BISHOP][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][BISHOP][MIRROR_SCORE[square]];
                    
                    // mobility
                    score_opening -= (count_bits(get_bishop_attacks(square, occupancies[BOTH])) - BISHOP_UNIT) * BISHOP_MOBILITY_OPENING;
                    score_endgame -= (count_bits(get_bishop_attacks(square, occupancies[BOTH])) - BISHOP_UNIT) * BISHOP_MOBILITY_ENDGAME;                    
                    break;
                
                // evaluate black rooks
                case r:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][ROOK][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][ROOK][MIRROR_SCORE[square]];
                    
                    // semi open file
                    if ((bitboards[p] & file_masks[square]) == 0) {
                        // add semi open file bonus
                        score_opening -= SEMI_OPEN_FILE_BONUS;
                        score_endgame -= SEMI_OPEN_FILE_BONUS;
                    }
                    
                    // open file
                    if (((bitboards[P] | bitboards[p]) & file_masks[square]) == 0) {
                        // add open file bonus
                        score_opening -= OPEN_FILE_SCORE;
                        score_endgame -= OPEN_FILE_SCORE;
                    }
                    
                    break;
                
                // evaluate black queens
                case q:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][QUEEN][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][QUEEN][MIRROR_SCORE[square]];
                    
                    // mobility
                    score_opening -= (count_bits(get_queen_attacks(square, occupancies[BOTH])) - QUEEN_UNIT) * QUEEN_MOBILITY_OPENING;
                    score_endgame -= (count_bits(get_queen_attacks(square, occupancies[BOTH])) - QUEEN_UNIT) * QUEEN_MOBILITY_ENDGAME;                    
                    break;
                
                // evaluate black king
                case k:
                    // get opening/endgame positional score
                    score_opening -= POSITIONAL_SCORE[OPENING][KING][MIRROR_SCORE[square]];
                    score_endgame -= POSITIONAL_SCORE[ENDGAME][KING][MIRROR_SCORE[square]];
                    
                    // semi open file
                    if ((bitboards[p] & file_masks[square]) == 0) {
                        // add semi open file penalty
                        score_opening += SEMI_OPEN_FILE_BONUS;
                        score_endgame += SEMI_OPEN_FILE_BONUS;
                    }
                    
                    // open file
                    if (((bitboards[P] | bitboards[p]) & file_masks[square]) == 0) {
                        // semi open file penalty
                        score_opening += OPEN_FILE_SCORE;
                        score_endgame += OPEN_FILE_SCORE;
                    }
                    
                    // king safety bonus
                    score_opening -= count_bits(king_attacks[square] & occupancies[BLACK]) * KING_SHIELD_BONUS;
                    score_endgame -= count_bits(king_attacks[square] & occupancies[BLACK]) * KING_SHIELD_BONUS;
                    break;
            }

            // pop ls1b
            POP_BIT(bitboard, square);
        }
    }
    
    /*          
        Now in order to calculate interpolated score
        for a given game phase we use this formula
        (same for material and positional scores):
        
        (
          score_opening * game_phase_score + 
          score_endgame * (opening_phase_score - game_phase_score)
        ) / opening_phase_score

        E.g. the score for pawn on d4 at phase say 5000 would be
        interpolated_score = (12 * 5000 + (-7) * (6192 - 5000)) / 6192 = 8,342377261
    */
    
    // interpolate score in the middlegame
    if (game_phase == MIDDLEGAME) {
        score = (
            score_opening * game_phase_score +
            score_endgame * (OPENING_PHASE_SCORE - game_phase_score)
        ) / OPENING_PHASE_SCORE;
    } else if (game_phase == OPENING) {
        // return pure opening score in opening
        score = score_opening;
    } else if (game_phase == ENDGAME) {
        // return pure endgame score in endgame
        score = score_endgame;
    }
    
    // return final evaluation based on side
    return (side == WHITE) ? score : -score;
}
