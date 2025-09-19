#include "hashkeys.h"

// "almost" unique position identifier aka hash key or position key
U64 hash_key;

// positions repetition table
// 1000 is a number of plies (500 moves) in the entire game
U64 repetition_table[1000];

// repetition index
int repetition_index;

// random piece keys [piece][square]
U64 piece_keys[12][64];

// random enpassant keys [square]
U64 enpassant_keys[64];

// random castling keys
U64 castle_keys[16];

// random side key
U64 side_key;

// number hash table entries
int hash_entries = 0;

// define TT instance
tt *hash_table = NULL;

// init random hash keys
void init_random_keys() {
    // update pseudo random number state
    int random_state = 1804289383;

    // loop over piece codes
    for (int piece = P; piece <= k; ++piece) {
        // loop over board squares
        for (int square = 0; square < 64; ++square) {
            // init random piece keys
            piece_keys[piece][square] = get_random_U64_number();
        }
    }
    
    // loop over board squares
    for (int square = 0; square < 64; ++square) {
        // init random enpassant keys
        enpassant_keys[square] = get_random_U64_number();
    }
    
    // loop over castling keys
    for (int index = 0; index < 16; ++index) {
        // init castling keys
        castle_keys[index] = get_random_U64_number();
    }
        
    // init random side key
    side_key = get_random_U64_number();
}

// generate "almost" unique position ID aka hash key from scratch
U64 generate_hash_key() {
    // final hash key
    U64 final_key = 0ULL;
    
    // temp piece bitboard copy
    U64 bitboard;
    
    // loop over piece bitboards
    for (int piece = P; piece <= k; ++piece) {
        // init piece bitboard copy
        bitboard = bitboards[piece];
        
        // loop over the pieces within a bitboard
        while (bitboard) {
            // init square occupied by the piece
            int square = get_ls1b_index(bitboard);
            
            // hash piece
            final_key ^= piece_keys[piece][square];
            
            // pop LS1B
            POP_BIT(bitboard, square);
        }
    }
    
    // if enpassant square is on board
    if (enpassant != no_sq) {
        // hash enpassant
        final_key ^= enpassant_keys[enpassant];
    }
    
    // hash castling rights
    final_key ^= castle_keys[castle];
    
    // hash the side only if black is to move
    if (side == BLACK) {
        final_key ^= side_key;
    }
    
    // return generated hash key
    return final_key;
}
// clear TT (hash table)
void clear_hash_table() {
    // init hash table entry pointer
    tt *hash_entry;

    // loop over TT elements
    for (hash_entry = hash_table; hash_entry < hash_table + hash_entries; ++hash_entry) {
        // reset TT inner fields
        hash_entry->hash_key = 0;
        hash_entry->depth = 0;
        hash_entry->flag = 0;
        hash_entry->score = 0;
    }
}

// dynamically allocate memory for hash table
void init_hash_table(int mb) {
    // init hash size
    int hash_size = 0x100000 * mb;
    
    // init number of hash entries
    hash_entries =  hash_size / sizeof(tt);

    // free hash table if not empty
    if (hash_table != NULL) {
        printf("    Clearing hash memory...\n");
          
        // free hash table dynamic memory
        free(hash_table);
    }
     
    // allocate memory
    hash_table = (tt *) malloc(hash_entries * sizeof(tt));

    // if allocation has failed
    if (hash_table == NULL) {
        printf("    Couldn't allocate memory for hash table, tryinr %dMB...", mb / 2);
        
        // try to allocate with half size
        init_hash_table(mb / 2);
    } else {
        // if allocation succeeded
        // clear hash table
        clear_hash_table();
        
        printf("    Hash table is initialied with %d entries\n", hash_entries);
    }
}