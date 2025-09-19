#pragma once
#include "defs.h"
#include "util.h"

// no hash entry found constant
#define NO_HASH_ENTRY 100000

// transposition table hash flags
#define HASH_FLAG_EXACT 0
#define HASH_FLAG_ALPHA 1
#define HASH_FLAG_BETA 2

// transposition table data structure
typedef struct {
    U64 hash_key;   // "almost" unique chess position identifier
    int depth;      // current search depth
    int flag;       // flag the type of node (fail-low/fail-high/PV) 
    int score;      // score (alpha/beta/PV)
} tt;               // transposition table (TT aka hash table)


extern U64 repetition_table[1000];
extern int repetition_index;

extern U64 piece_keys[12][64];
extern U64 enpassant_keys[64];
extern U64 castle_keys[16];
extern U64 side_key;
extern U64 hash_key;
extern int hash_entries;
extern tt *hash_table;

void init_random_keys();
U64 generate_hash_key();
void clear_hash_table();
void init_hash_table(int mb);