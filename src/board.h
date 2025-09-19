#pragma once
#include "defs.h"
#include "hashkeys.h"
#include "search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// FEN dedug positions
#define EMPTY_BOARD "8/8/8/8/8/8/8/8 b - - "
#define START_POSITION "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 "
#define TRICKY_POSITION "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1 "
#define KILLER_POSITION "rnbqkb1r/pp1p1pPp/8/2p1pP2/1P1P4/3P3P/P1P1P3/RNBQKBNR w KQkq e6 0 1"
#define CMK_POSITION "r2q1rk1/ppp2ppp/2n1bn2/2b1p3/3pP3/3P1NPP/PPP1NPB1/R1BQ1RK1 b - - 0 9 "
#define REPETITIONS "2r3k1/R7/8/1R6/8/8/P4KPP/8 w - - 0 40 "

// board squares
enum {
    a8, b8, c8, d8, e8, f8, g8, h8,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a1, b1, c1, d1, e1, f1, g1, h1, no_sq
};

// encode pieces
enum { P, N, B, R, Q, K, p, n, b, r, q, k };

// sides to move (colors)
enum { WHITE, BLACK, BOTH };

// bishop and rook
enum { SLIDER_ROOK, SLIDER_BISHOP };

enum { WK = 1, WQ = 2, BK = 4, BQ = 8 };

// move list structure
typedef struct {
    // moves
    int moves[256];
    
    // move count
    int count;
} moves;

// move types
enum { ALL_MOVES, ONLY_CAPTURES };

extern const char *SQUARE_TO_COORDINATES[];
extern char promoted_pieces[];

extern U64 bitboards[12];
extern U64 occupancies[3];

extern int side;
extern int castle;
extern int enpassant; 

// set/get/pop bit macros
#define SET_BIT(bitboard, square) ((bitboard) |= (1ULL << (square)))
#define GET_BIT(bitboard, square) ((bitboard) & (1ULL << (square)))
#define POP_BIT(bitboard, square) ((bitboard) &= ~(1ULL << (square)))

// preserve board state
#define COPY_BOARD()                                                      \
    U64 bitboards_copy[12], occupancies_copy[3];                          \
    int side_copy, enpassant_copy, castle_copy;                           \
    memcpy(bitboards_copy, bitboards, 96);                                \
    memcpy(occupancies_copy, occupancies, 24);                            \
    side_copy = side, enpassant_copy = enpassant, castle_copy = castle;   \
    U64 hash_key_copy = hash_key;                                         \

// restore board state
#define TAKE_BACK()                                                       \
    memcpy(bitboards, bitboards_copy, 96);                                \
    memcpy(occupancies, occupancies_copy, 24);                            \
    side = side_copy, enpassant = enpassant_copy, castle = castle_copy;   \
    hash_key = hash_key_copy;                                             \


/*
          binary move bits                               hexidecimal constants
    
    0000 0000 0000 0000 0011 1111    source square       0x3f
    0000 0000 0000 1111 1100 0000    target square       0xfc0
    0000 0000 1111 0000 0000 0000    piece               0xf000
    0000 1111 0000 0000 0000 0000    promoted piece      0xf0000
    0001 0000 0000 0000 0000 0000    capture flag        0x100000
    0010 0000 0000 0000 0000 0000    double push flag    0x200000
    0100 0000 0000 0000 0000 0000    enpassant flag      0x400000
    1000 0000 0000 0000 0000 0000    castling flag       0x800000
*/

// encode move
#define encode_move(source, target, piece, promoted, capture, double, enpassant, castling) \
    (source) |          \
    (target << 6) |     \
    (piece << 12) |     \
    (promoted << 16) |  \
    (capture << 20) |   \
    (double << 21) |    \
    (enpassant << 22) | \
    (castling << 23)    \
    
// extract source square
#define get_move_source(move) (move & 0x3f)

// extract target square
#define get_move_target(move) ((move & 0xfc0) >> 6)

// extract piece
#define get_move_piece(move) ((move & 0xf000) >> 12)

// extract promoted piece
#define get_move_promoted(move) ((move & 0xf0000) >> 16)

// extract capture flag
#define get_move_capture(move) (move & 0x100000)

// extract double pawn push flag
#define get_move_double(move) (move & 0x200000)

// extract enpassant flag
#define get_move_enpassant(move) (move & 0x400000)

// extract castling flag
#define get_move_castling(move) (move & 0x800000)

// count bits within a bitboard (Brian Kernighan's way)
static inline int count_bits(U64 bitboard) {
    // bit counter
    int count = 0;
    
    // consecutively reset least significant 1st bit
    while (bitboard) {
        // increment count
        ++count;
        
        // reset least significant 1st bit
        bitboard &= bitboard - 1;
    }
    
    // return bit count
    return count;
}

// get least significant 1st bit index
static inline int get_ls1b_index(U64 bitboard) {
    // make sure bitboard is not 0
    if (bitboard) {
        // count trailing bits before LS1B
        return count_bits((bitboard & -bitboard) - 1);
    } else {
        // return illegal index
        return -1;
    }
}

extern const int ROOK_RELEVANT_BITS[64];
extern const int BISHOP_RELEVANT_BITS[64];
extern U64 rook_magic_numbers[64];
extern U64 bishop_magic_numbers[64];

extern U64 bishop_masks[64];
extern U64 rook_masks[64];
extern U64 pawn_attacks[2][64];
extern U64 knight_attacks[64];
extern U64 king_attacks[64];
extern U64 bishop_attacks[64][512];
extern U64 rook_attacks[64][4096];

extern U64 mask_pawn_attacks(int side, int square);
extern U64 mask_knight_attacks(int square);
extern U64 mask_king_attacks(int square);
extern U64 mask_bishop_attacks(int square);
extern U64 mask_rook_attacks(int square);
extern U64 bishop_attacks_on_the_fly(int square, U64 block);
extern U64 rook_attacks_on_the_fly(int square, U64 block);

U64 set_occupancy(int index, int bits_in_mask, U64 attack_mask);

void init_leapers_attacks();
void init_sliders_attacks(int bishop);
int make_move(int move, int move_flag);
void generate_moves(moves *move_list);

void parse_fen(char *fen);
void print_board();
void print_move(int move);

// get bishop attacks
static inline U64 get_bishop_attacks(int square, U64 occupancy) {
    // get bishop attacks assuming current board occupancy
    occupancy &= bishop_masks[square];
    occupancy *= bishop_magic_numbers[square];
    occupancy >>= 64 - BISHOP_RELEVANT_BITS[square];
    
    // return bishop attacks
    return bishop_attacks[square][occupancy];
}

// get rook attacks
static inline U64 get_rook_attacks(int square, U64 occupancy) {
    // get rook attacks assuming current board occupancy
    occupancy &= rook_masks[square];
    occupancy *= rook_magic_numbers[square];
    occupancy >>= 64 - ROOK_RELEVANT_BITS[square];
    
    // return rook attacks
    return rook_attacks[square][occupancy];
}

// get queen attacks
static inline U64 get_queen_attacks(int square, U64 occupancy) {
    // init result attacks bitboard
    U64 queen_attacks = 0ULL;
    
    // init bishop occupancies
    U64 bishop_occupancy = occupancy;
    
    // init rook occupancies
    U64 rook_occupancy = occupancy;
    
    // get bishop attacks assuming current board occupancy
    bishop_occupancy &= bishop_masks[square];
    bishop_occupancy *= bishop_magic_numbers[square];
    bishop_occupancy >>= 64 - BISHOP_RELEVANT_BITS[square];
    
    // get bishop attacks
    queen_attacks = bishop_attacks[square][bishop_occupancy];
    
    // get rook attacks assuming current board occupancy
    rook_occupancy &= rook_masks[square];
    rook_occupancy *= rook_magic_numbers[square];
    rook_occupancy >>= 64 - ROOK_RELEVANT_BITS[square];
    
    // get rook attacks
    queen_attacks |= rook_attacks[square][rook_occupancy];
    
    // return queen attacks
    return queen_attacks;
}

// is square current given attacked by the current given side
static inline int is_square_attacked(int square, int side) {
    // attacked by white pawns
    if ((side == WHITE) && (pawn_attacks[BLACK][square] & bitboards[P])) {
        return 1;
    }
    
    // attacked by black pawns
    if ((side == BLACK) && (pawn_attacks[WHITE][square] & bitboards[p])) {
        return 1;
    }
    
    // attacked by knights
    if (knight_attacks[square] & ((side == WHITE) ? bitboards[N] : bitboards[n])) {
        return 1;
    }
    
    // attacked by bishops
    if (get_bishop_attacks(square, occupancies[BOTH]) & ((side == WHITE) ? bitboards[B] : bitboards[b])) {
        return 1;
    }

    // attacked by rooks
    if (get_rook_attacks(square, occupancies[BOTH]) & ((side == WHITE) ? bitboards[R] : bitboards[r])) {
        return 1;
    }

    // attacked by bishops
    if (get_queen_attacks(square, occupancies[BOTH]) & ((side == WHITE) ? bitboards[Q] : bitboards[q])) {
        return 1;
    }
    
    // attacked by kings
    if (king_attacks[square] & ((side == WHITE) ? bitboards[K] : bitboards[k])) {
        return 1;
    }

    // by default return false
    return 0;
}