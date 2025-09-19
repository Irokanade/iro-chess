#include "board.h"
#include "eval.h"
#include "uci.h"

void init_all() {
    // init leaper pieces attacks
    init_leapers_attacks();
    
    // init slider pieces attacks
    init_sliders_attacks(SLIDER_BISHOP);
    init_sliders_attacks(SLIDER_ROOK);
    
    // init magic numbers
    //init_magic_numbers();

    // init random keys for hashing purposes
    init_random_keys();

    // init evaluation masks
    init_evaluation_masks();

    // init hash table with default 64 MB
    init_hash_table(64);
}

int main() {
    // init all
    init_all();
    
    // connect to GUI
    uci_loop();
    
    // free hash table memory on exit
    free(hash_table);

    return 0;
}