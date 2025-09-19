#include "search.h"

// leaf nodes (number of positions reached during the test of the move generator at a given depth)
U64 nodes;

// half move counter
int ply;

// MVV LVA [attacker][victim]
static int mvv_lva[12][12] = {
 	105, 205, 305, 405, 505, 605,  105, 205, 305, 405, 505, 605,
	104, 204, 304, 404, 504, 604,  104, 204, 304, 404, 504, 604,
	103, 203, 303, 403, 503, 603,  103, 203, 303, 403, 503, 603,
	102, 202, 302, 402, 502, 602,  102, 202, 302, 402, 502, 602,
	101, 201, 301, 401, 501, 601,  101, 201, 301, 401, 501, 601,
	100, 200, 300, 400, 500, 600,  100, 200, 300, 400, 500, 600,

	105, 205, 305, 405, 505, 605,  105, 205, 305, 405, 505, 605,
	104, 204, 304, 404, 504, 604,  104, 204, 304, 404, 504, 604,
	103, 203, 303, 403, 503, 603,  103, 203, 303, 403, 503, 603,
	102, 202, 302, 402, 502, 602,  102, 202, 302, 402, 502, 602,
	101, 201, 301, 401, 501, 601,  101, 201, 301, 401, 501, 601,
	100, 200, 300, 400, 500, 600,  100, 200, 300, 400, 500, 600
};

// killer moves [id][ply]
int killer_moves[2][MAX_PLY];

// history moves [piece][square]
int history_moves[12][64];

/*
      ================================
            Triangular PV table
      --------------------------------
        PV line: e2e4 e7e5 g1f3 b8c6
      ================================

           0    1    2    3    4    5
      
      0    m1   m2   m3   m4   m5   m6
      
      1    0    m2   m3   m4   m5   m6 
      
      2    0    0    m3   m4   m5   m6
      
      3    0    0    0    m4   m5   m6
       
      4    0    0    0    0    m5   m6
      
      5    0    0    0    0    0    m6
*/

// PV length [ply]
int pv_length[MAX_PLY];

// PV table [ply][ply]
int pv_table[MAX_PLY][MAX_PLY];

// follow PV & score PV move
int follow_pv;
int score_pv;

// read hash entry data
static inline int read_hash_entry(int alpha, int beta, int depth) {
    // create a TT instance pointer to particular hash entry storing
    // the scoring data for the current board position if available
    tt *hash_entry = &hash_table[hash_key % hash_entries];
    
    // make sure we're dealing with the exact position we need
    if (hash_entry->hash_key == hash_key) {
        // make sure that we match the exact depth our search is now at
        if (hash_entry->depth >= depth) {
            // extract stored score from TT entry
            int score = hash_entry->score;
            
            // retrieve score independent from the actual path
            // from root node (position) to current node (position)
            if (score < -MATE_SCORE) {
                score += ply;
            }
            if (score > MATE_SCORE) {
                score -= ply;
            }
        
            // match the exact (PV node) score 
            if (hash_entry->flag == HASH_FLAG_EXACT) {
                // return exact (PV node) score
                return score;
            }
            
            // match alpha (fail-low node) score
            if ((hash_entry->flag == HASH_FLAG_ALPHA) && (score <= alpha)) {
                // return alpha (fail-low node) score
                return alpha;
            }
            
            // match beta (fail-high node) score
            if ((hash_entry->flag == HASH_FLAG_BETA) && (score >= beta)) {
                // return beta (fail-high node) score
                return beta;
            }
        }
    }
    
    // if hash entry doesn't exist
    return NO_HASH_ENTRY;
}

// write hash entry data
static inline void write_hash_entry(int score, int depth, int hash_flag) {
    // create a TT instance pointer to particular hash entry storing
    // the scoring data for the current board position if available
    tt *hash_entry = &hash_table[hash_key % hash_entries];

    // store score independent from the actual path
    // from root node (position) to current node (position)
    if (score < -MATE_SCORE) {
        score -= ply;
    }
    if (score > MATE_SCORE) {
        score += ply;
    }

    // write hash entry data 
    hash_entry->hash_key = hash_key;
    hash_entry->score = score;
    hash_entry->flag = hash_flag;
    hash_entry->depth = depth;
}

// enable PV move scoring
static inline void enable_pv_scoring(moves *move_list) {
    // disable following PV
    follow_pv = 0;
    
    // loop over the moves within a move list
    for (int count = 0; count < move_list->count; ++count) {
        // make sure we hit PV move
        if (pv_table[0][ply] == move_list->moves[count]) {
            // enable move scoring
            score_pv = 1;
            
            // enable following PV
            follow_pv = 1;
        }
    }
}

/*  =======================
         Move ordering
    =======================
    
    1. PV move
    2. Captures in MVV/LVA
    3. 1st killer move
    4. 2nd killer move
    5. History moves
    6. Unsorted moves
*/

// score moves
static inline int score_move(int move) {
    // if PV move scoring is allowed
    if (score_pv) {
        // make sure we are dealing with PV move
        if (pv_table[0][ply] == move) {
            // disable score PV flag
            score_pv = 0;
            
            // give PV move the highest score to search it first
            return 20000;
        }
    }

    // score capture move
    if (get_move_capture(move)) {
        // init target piece
        int target_piece = P;
        
        // pick up bitboard piece index ranges depending on side
        int start_piece;
        int end_piece;
        
        // pick up side to move
        if (side == WHITE) { 
            start_piece = p; 
            end_piece = k; 
        } else { 
            start_piece = P; 
            end_piece = K; 
        }
        
        // loop over bitboards opposite to the current side to move
        for (int bb_piece = start_piece; bb_piece <= end_piece; ++bb_piece) {
            // if there's a piece on the target square
            if (GET_BIT(bitboards[bb_piece], get_move_target(move))) {
                // remove it from corresponding bitboard
                target_piece = bb_piece;
                break;
            }
        }
                
        // score move by MVV LVA lookup [source piece][target piece]
        return mvv_lva[get_move_piece(move)][target_piece] + 10000;
    } else {
        // score quiet move
        if (killer_moves[0][ply] == move) {
            // score 1st killer move
            return 9000;
        } else if (killer_moves[1][ply] == move) {
            // score 2nd killer move
            return 8000;
        } else {
            // score history move
            return history_moves[get_move_piece(move)][get_move_target(move)];
        }
    }
    
    return 0;
}

// sort moves in descending order
static inline void sort_moves(moves *move_list) {
    // move scores
    int move_scores[move_list->count];
    
    // score all the moves within a move list
    for (int count = 0; count < move_list->count; ++count) {
        // score move
        move_scores[count] = score_move(move_list->moves[count]);
    }
    
    // loop over current move within a move list
    for (int current_move = 0; current_move < move_list->count; ++current_move) {
        // loop over next move within a move list
        for (int next_move = current_move + 1; next_move < move_list->count; ++next_move) {
            // compare current and next move scores
            if (move_scores[current_move] < move_scores[next_move]) {
                // swap scores
                int temp_score = move_scores[current_move];
                move_scores[current_move] = move_scores[next_move];
                move_scores[next_move] = temp_score;
                
                // swap moves
                int temp_move = move_list->moves[current_move];
                move_list->moves[current_move] = move_list->moves[next_move];
                move_list->moves[next_move] = temp_move;
            }
        }
    }
}

// print move scores
void print_move_scores(moves *move_list) {
    printf("     Move scores:\n\n");
        
    // loop over moves within a move list
    for (int count = 0; count < move_list->count; ++count) {
        printf("     move: ");
        print_move(move_list->moves[count]);
        printf(" score: %d\n", score_move(move_list->moves[count]));
    }
}

// position repetition detection
static inline int is_repetition() {
    // loop over repetition indicies range
    for (int index = 0; index < repetition_index; ++index) {
        // if we found the hash key same with a current
        if (repetition_table[index] == hash_key) {
            // we found a repetition
            return 1;
        }
    }
    
    // if no repetition found
    return 0;
}

// quiescence search
static inline int quiescence(int alpha, int beta) {
    // every 2047 nodes
    if((nodes & 2047 ) == 0) {
        // "listen" to the GUI/user input
		communicate();
    }

    // increment nodes count
    ++nodes;

    // we are too deep, hence there's an overflow of arrays relying on max ply constant
    if (ply > MAX_PLY - 1) {
        // evaluate position
        return evaluate();
    }

    // evaluate position
    int evaluation = evaluate();
    
    // fail-hard beta cutoff
    if (evaluation >= beta) {
        // node (move) fails high
        return beta;
    }
    
    // found a better move
    if (evaluation > alpha) {
        // PV node (move)
        alpha = evaluation;
    }
    
    // create move list instance
    moves move_list;
    
    // generate moves
    generate_moves(&move_list);
    
    // sort moves
    sort_moves(&move_list);
    
    // loop over moves within a movelist
    for (int count = 0; count < move_list.count; ++count) {
        // preserve board state
        COPY_BOARD();
        
        // increment ply
        ++ply;

        // increment repetition index & store hash key
        ++repetition_index;
        repetition_table[repetition_index] = hash_key;
        
        // make sure to make only legal moves
        if (make_move(move_list.moves[count], ONLY_CAPTURES) == 0) {
            // decrement ply
            --ply;

            // decrement repetition index
            repetition_index--;
            
            // skip to next move
            continue;
        }

        // score current move
        int score = -quiescence(-beta, -alpha);
        
        // decrement ply
        --ply;

        // decrement repetition index
        repetition_index--;

        // take move back
        TAKE_BACK();

        // return 0 if time is up
        if(stopped == 1) {
            return 0;
        }
        
        // found a better move
        if (score > alpha) {
            // PV node (position)
            alpha = score;
            
            // fail-hard beta cutoff
            if (score >= beta) {
                // node (position) fails high
                return beta;
            }
        }
    }
    
    // node (move) fails low
    return alpha;
}

const int FULL_DEPTH_MOVES = 4;
const int REDUCTION_LIMIT = 3;

// negamax alpha beta search
static inline int negamax(int alpha, int beta, int depth) {
    // init PV length
    pv_length[ply] = ply;

    // variable to store current move's score (from the static evaluation perspective)
    int score;
    
    // define hash flag
    int hash_flag = HASH_FLAG_ALPHA;

    // if position repetition occurs
    if (ply && is_repetition()) {
        // return draw score
        return 0;
    }

    // a hack by Pedro Castro to figure out whether the current node is PV node or not 
    int pv_node = beta - alpha > 1;
    
    /* 
    read hash entry if we're not in a root ply and hash entry is available
    and current node is not a PV node
    */
    if (ply && (score = read_hash_entry(alpha, beta, depth)) != NO_HASH_ENTRY && pv_node == 0) {
        // if the move has already been searched (hence has a value)
        // we just return the score for this move without searching it
        return score;
    }

    // every 2047 nodes
    if((nodes & 2047 ) == 0) {
        // "listen" to the GUI/user input
		communicate();
    }

    // recursion escapre condition
    if (depth == 0) {
        // run quiescence search
        return quiescence(alpha, beta);
    }

    // we are too deep, hence there's an overflow of arrays relying on max ply constant
    if (ply > MAX_PLY - 1) {
        // evaluate position
        return evaluate();
    }
    
    // increment nodes count
    ++nodes;

    // is king in check
    int in_check = is_square_attacked((side == WHITE) ? get_ls1b_index(bitboards[K]) : 
                                                        get_ls1b_index(bitboards[k]),
                                                        side ^ 1);
    
    // increase search depth if the king has been exposed into a check
    if (in_check) {
        ++depth;
    }
    
    // legal moves counter
    int legal_moves = 0;

    // null move pruning
    if (depth >= 3 && in_check == 0 && ply) {
        // preserve board state
        COPY_BOARD();

        // increment ply
        ++ply;

        // increment repetition index & store hash key
        ++repetition_index;
        repetition_table[repetition_index] = hash_key;
        
        // hash enpassant if available
        if (enpassant != no_sq) {
            hash_key ^= enpassant_keys[enpassant];
        }
        
        // reset enpassant capture square
        enpassant = no_sq;

        // switch the side, literally giving opponent an extra move to make
        side ^= 1;

        // hash the side
        hash_key ^= side_key;
        
        /* search moves with reduced depth to find beta cutoffs
           depth - 1 - R where R is a reduction limit */
        score = -negamax(-beta, -beta + 1, depth - 1 - 2);

        // decrement ply
        --ply;

        // decrement repetition index
        repetition_index--;
            
        // restore board state
        TAKE_BACK();

        // reutrn 0 if time is up
        if(stopped == 1) {
            return 0;
        }

        // fail-hard beta cutoff
        if (score >= beta) {
            // node (position) fails high
            return beta;
        }
    }
    
    // create move list instance
    moves move_list;
    
    // generate moves
    generate_moves(&move_list);

    // if we are now following PV line
    if (follow_pv) {
        // enable PV move scoring
        enable_pv_scoring(&move_list);
    }
    
    // sort moves
    sort_moves(&move_list);

    // number of moves searched in a move list
    int moves_searched = 0;
    
    // loop over moves within a movelist
    for (int count = 0; count < move_list.count; ++count) {
        // preserve board state
        COPY_BOARD();
        
        // increment ply
        ++ply;

        // increment repetition index & store hash key
        ++repetition_index;
        repetition_table[repetition_index] = hash_key;
        
        // make sure to make only legal moves
        if (make_move(move_list.moves[count], ALL_MOVES) == 0) {
            // decrement ply
            --ply;

            // decrement repetition index
            repetition_index--;
            
            // skip to next move
            continue;
        }
        
        // increment legal moves
        ++legal_moves;
        
        // full depth search
        if (moves_searched == 0) {
            // do normal alpha beta search
            score = -negamax(-beta, -alpha, depth - 1);
        } else {
            // late move reduction (LMR)
            // condition to consider LMR
            if(
                moves_searched >= FULL_DEPTH_MOVES &&
                depth >= REDUCTION_LIMIT &&
                in_check == 0 && 
                get_move_capture(move_list.moves[count]) == 0 &&
                get_move_promoted(move_list.moves[count]) == 0
            ) {
                // search current move with reduced depth:
                score = -negamax(-alpha - 1, -alpha, depth - 2);
            } else {
                // hack to ensure that full-depth search is done
                score = alpha + 1;
            }
            
            // principle variation search PVS
            if(score > alpha) {
                /* 
                Once you've found a move with a score that is between alpha and beta,
                the rest of the moves are searched with the goal of proving that they are all bad.
                It's possible to do this a bit faster than a search that worries that one
                of the remaining moves might be good.
                */
                score = -negamax(-alpha - 1, -alpha, depth-1);
            
                /* 
                If the algorithm finds out that it was wrong, and that one of the
                subsequent moves was better than the first PV move, it has to search again,
                in the normal alpha-beta manner.  This happens sometimes, and it's a waste of time,
                but generally not often enough to counteract the savings gained from doing the
                "bad move proof" search referred to earlier. 
                */
                if((score > alpha) && (score < beta)) {
                    /* re-search the move that has failed to be proved to be bad
                    with normal alpha beta score bounds*/
                    score = -negamax(-beta, -alpha, depth-1);
                }
            }
        }
        
        // decrement ply
        --ply;

        // decrement repetition index
        repetition_index--;

        // take move back
        TAKE_BACK();

        // reutrn 0 if time is up
        if(stopped == 1) {
            return 0;
        }

        // increment the counter of moves searched so far
        ++moves_searched;
        
        // found a better move
        if (score > alpha) {
            // switch hash flag from storing score for fail-low node
            // to the one storing score for PV node
            hash_flag = HASH_FLAG_EXACT;

            // on quiet moves
            if (get_move_capture(move_list.moves[count]) == 0) {
                // store history moves
                history_moves[get_move_piece(move_list.moves[count])][get_move_target(move_list.moves[count])] += depth;
            }

            // PV node (position)
            alpha = score;

            // write PV move
            pv_table[ply][ply] = move_list.moves[count];
            
            // loop over the next ply
            for (int next_ply = ply + 1; next_ply < pv_length[ply + 1]; ++next_ply) {
                // copy move from deeper ply into a current ply's line
                pv_table[ply][next_ply] = pv_table[ply + 1][next_ply];
            }
            
            // adjust PV length
            pv_length[ply] = pv_length[ply + 1];
            
            // fail-hard beta cutoff
            if (score >= beta) {
                // store hash entry with the score equal to beta
                write_hash_entry(beta, depth, HASH_FLAG_BETA);
            
                // on quiet moves
                if (get_move_capture(move_list.moves[count]) == 0) {
                    // store killer moves
                    killer_moves[1][ply] = killer_moves[0][ply];
                    killer_moves[0][ply] = move_list.moves[count];
                }
                
                // node (position) fails high
                return beta;
            }            
        }
    }
    
    // we don't have any legal moves to make in the current postion
    if (legal_moves == 0) {
        // king is in check
        if (in_check) {
            // return mating score (assuming closest distance to mating position)
            return -MATE_VALUE + ply;
        } else {
            // king is not in check
            // return stalemate score
            return 0;
        }
    }

    // store hash entry with the score equal to alpha
    write_hash_entry(alpha, depth, hash_flag);
    
    // node (position) fails low
    return alpha;
}

// search position for the best move
void search_position(int depth) {
    // define best score variable
    int score = 0;
    
    // reset nodes counter
    nodes = 0;

    // reset "time is up" flag
    stopped = 0;

    // reset follow PV flags
    follow_pv = 0;
    score_pv = 0;
    
    // clear helper data structures for search
    memset(killer_moves, 0, sizeof(killer_moves));
    memset(history_moves, 0, sizeof(history_moves));
    memset(pv_table, 0, sizeof(pv_table));
    memset(pv_length, 0, sizeof(pv_length));
    
    // define initial alpha beta bounds
    int alpha = -INFINITY_SCORE;
    int beta = INFINITY_SCORE;

    // iterative deepening
    for (int current_depth = 1; current_depth <= depth; ++current_depth) {
        // if time is up
        if(stopped == 1) {
            // stop calculating and return best move so far 
			break;
        }

        // enable follow PV flag
        follow_pv = 1;
        
        // find best move within a given position
        score = negamax(alpha, beta, current_depth);
 
        // we fell outside the window, so try again with a full-width window (and the same depth)
        if ((score <= alpha) || (score >= beta)) {
            alpha = -INFINITY_SCORE;
            beta = INFINITY_SCORE;
            continue;
        }
        
        // set up the window for the next iteration
        alpha = score - 50;
        beta = score + 50;

        // if PV is available
        if (pv_length[0]) {
            if (score > -MATE_VALUE && score < -MATE_SCORE) {
                printf("info score mate %d depth %d nodes %lld time %d pv ", -(score + MATE_VALUE) / 2 - 1, current_depth, nodes, get_time_ms() - starttime);
            } else if (score > MATE_SCORE && score < MATE_VALUE) {
                printf("info score mate %d depth %d nodes %lld time %d pv ", (MATE_VALUE - score) / 2 + 1, current_depth, nodes, get_time_ms() - starttime);   
            } else {
                printf("info score cp %d depth %d nodes %lld time %d pv ", score, current_depth, nodes, get_time_ms() - starttime);
            }

            // loop over the moves within a PV line
            for (int count = 0; count < pv_length[0]; ++count) {
                // print PV move
                print_move(pv_table[0][count]);
                printf(" ");
            }
            
            // print new line
            printf("\n");
        }
    }

    // best move placeholder
    printf("bestmove ");
    print_move(pv_table[0][0]);
    printf("\n");
}