#include "board.h"

// convert squares to coordinates
const char *SQUARE_TO_COORDINATES[] = {
    "a8", "b8", "c8", "d8", "e8", "f8", "g8", "h8",
    "a7", "b7", "c7", "d7", "e7", "f7", "g7", "h7",
    "a6", "b6", "c6", "d6", "e6", "f6", "g6", "h6",
    "a5", "b5", "c5", "d5", "e5", "f5", "g5", "h5",
    "a4", "b4", "c4", "d4", "e4", "f4", "g4", "h4",
    "a3", "b3", "c3", "d3", "e3", "f3", "g3", "h3",
    "a2", "b2", "c2", "d2", "e2", "f2", "g2", "h2",
    "a1", "b1", "c1", "d1", "e1", "f1", "g1", "h1",
};

// ASCII pieces
char ascii_pieces[13] = "PNBRQKpnbrqk";

// unicode pieces
char *unicode_pieces[12] = {"♙", "♘", "♗", "♖", "♕", "♔", "♟︎", "♞", "♝", "♜", "♛", "♚"};

// convert ASCII character pieces to encoded constants
int char_pieces[] = {
    ['P'] = P,
    ['N'] = N,
    ['B'] = B,
    ['R'] = R,
    ['Q'] = Q,
    ['K'] = K,
    ['p'] = p,
    ['n'] = n,
    ['b'] = b,
    ['r'] = r,
    ['q'] = q,
    ['k'] = k
};

// promoted pieces
char promoted_pieces[] = {
    [Q] = 'q',
    [R] = 'r',
    [B] = 'b',
    [N] = 'n',
    [q] = 'q',
    [r] = 'r',
    [b] = 'b',
    [n] = 'n'
};

// piece bitboards
U64 bitboards[12];

// occupancy bitboards
U64 occupancies[3];

// side to move
int side;

// enpassant square
int enpassant = no_sq; 

// castling rights
int castle;

// not A file constant
const U64 NOT_A_FILE = 18374403900871474942ULL;

// not H file constant
const U64 NOT_H_FILE = 9187201950435737471ULL;

// not HG file constant
const U64 NOT_HG_FILE = 4557430888798830399ULL;

// not AB file constant
const U64 NOT_AB_FILE = 18229723555195321596ULL;

// bishop relevant occupancy bit count for every square on board
const int BISHOP_RELEVANT_BITS[64] = {
    6, 5, 5, 5, 5, 5, 5, 6, 
    5, 5, 5, 5, 5, 5, 5, 5, 
    5, 5, 7, 7, 7, 7, 5, 5, 
    5, 5, 7, 9, 9, 7, 5, 5, 
    5, 5, 7, 9, 9, 7, 5, 5, 
    5, 5, 7, 7, 7, 7, 5, 5, 
    5, 5, 5, 5, 5, 5, 5, 5, 
    6, 5, 5, 5, 5, 5, 5, 6
};

// rook relevant occupancy bit count for every square on board
const int ROOK_RELEVANT_BITS[64] = {
    12, 11, 11, 11, 11, 11, 11, 12, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    11, 10, 10, 10, 10, 10, 10, 11, 
    12, 11, 11, 11, 11, 11, 11, 12
};

// rook magic numbers
U64 rook_magic_numbers[64] = {
    0x8a80104000800020ULL,
    0x140002000100040ULL,
    0x2801880a0017001ULL,
    0x100081001000420ULL,
    0x200020010080420ULL,
    0x3001c0002010008ULL,
    0x8480008002000100ULL,
    0x2080088004402900ULL,
    0x800098204000ULL,
    0x2024401000200040ULL,
    0x100802000801000ULL,
    0x120800800801000ULL,
    0x208808088000400ULL,
    0x2802200800400ULL,
    0x2200800100020080ULL,
    0x801000060821100ULL,
    0x80044006422000ULL,
    0x100808020004000ULL,
    0x12108a0010204200ULL,
    0x140848010000802ULL,
    0x481828014002800ULL,
    0x8094004002004100ULL,
    0x4010040010010802ULL,
    0x20008806104ULL,
    0x100400080208000ULL,
    0x2040002120081000ULL,
    0x21200680100081ULL,
    0x20100080080080ULL,
    0x2000a00200410ULL,
    0x20080800400ULL,
    0x80088400100102ULL,
    0x80004600042881ULL,
    0x4040008040800020ULL,
    0x440003000200801ULL,
    0x4200011004500ULL,
    0x188020010100100ULL,
    0x14800401802800ULL,
    0x2080040080800200ULL,
    0x124080204001001ULL,
    0x200046502000484ULL,
    0x480400080088020ULL,
    0x1000422010034000ULL,
    0x30200100110040ULL,
    0x100021010009ULL,
    0x2002080100110004ULL,
    0x202008004008002ULL,
    0x20020004010100ULL,
    0x2048440040820001ULL,
    0x101002200408200ULL,
    0x40802000401080ULL,
    0x4008142004410100ULL,
    0x2060820c0120200ULL,
    0x1001004080100ULL,
    0x20c020080040080ULL,
    0x2935610830022400ULL,
    0x44440041009200ULL,
    0x280001040802101ULL,
    0x2100190040002085ULL,
    0x80c0084100102001ULL,
    0x4024081001000421ULL,
    0x20030a0244872ULL,
    0x12001008414402ULL,
    0x2006104900a0804ULL,
    0x1004081002402ULL
};

// bishop magic numbers
U64 bishop_magic_numbers[64] = {
    0x40040844404084ULL,
    0x2004208a004208ULL,
    0x10190041080202ULL,
    0x108060845042010ULL,
    0x581104180800210ULL,
    0x2112080446200010ULL,
    0x1080820820060210ULL,
    0x3c0808410220200ULL,
    0x4050404440404ULL,
    0x21001420088ULL,
    0x24d0080801082102ULL,
    0x1020a0a020400ULL,
    0x40308200402ULL,
    0x4011002100800ULL,
    0x401484104104005ULL,
    0x801010402020200ULL,
    0x400210c3880100ULL,
    0x404022024108200ULL,
    0x810018200204102ULL,
    0x4002801a02003ULL,
    0x85040820080400ULL,
    0x810102c808880400ULL,
    0xe900410884800ULL,
    0x8002020480840102ULL,
    0x220200865090201ULL,
    0x2010100a02021202ULL,
    0x152048408022401ULL,
    0x20080002081110ULL,
    0x4001001021004000ULL,
    0x800040400a011002ULL,
    0xe4004081011002ULL,
    0x1c004001012080ULL,
    0x8004200962a00220ULL,
    0x8422100208500202ULL,
    0x2000402200300c08ULL,
    0x8646020080080080ULL,
    0x80020a0200100808ULL,
    0x2010004880111000ULL,
    0x623000a080011400ULL,
    0x42008c0340209202ULL,
    0x209188240001000ULL,
    0x400408a884001800ULL,
    0x110400a6080400ULL,
    0x1840060a44020800ULL,
    0x90080104000041ULL,
    0x201011000808101ULL,
    0x1a2208080504f080ULL,
    0x8012020600211212ULL,
    0x500861011240000ULL,
    0x180806108200800ULL,
    0x4000020e01040044ULL,
    0x300000261044000aULL,
    0x802241102020002ULL,
    0x20906061210001ULL,
    0x5a84841004010310ULL,
    0x4010801011c04ULL,
    0xa010109502200ULL,
    0x4a02012000ULL,
    0x500201010098b028ULL,
    0x8040002811040900ULL,
    0x28000010020204ULL,
    0x6000020202d0240ULL,
    0x8918844842082200ULL,
    0x4010011029020020ULL
};

// pawn attacks table [side][square]
U64 pawn_attacks[2][64];

// knight attacks table [square]
U64 knight_attacks[64];

// king attacks table [square]
U64 king_attacks[64];

// bishop attack masks
U64 bishop_masks[64];

// rook attack masks
U64 rook_masks[64];

// bishop attacks table [square][occupancies]
U64 bishop_attacks[64][512];

// rook attacks rable [square][occupancies]
U64 rook_attacks[64][4096];

// print bitboard
void print_bitboard(U64 bitboard) {
    // print offset
    printf("\n");

    // loop over board ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over board files
        for (int file = 0; file < 8; ++file) {
            // convert file & rank into square index
            int square = rank * 8 + file;
            
            // print ranks
            if (!file) {
                printf("  %d ", 8 - rank);
            }
            
            // print bit state (either 1 or 0)
            printf(" %d", GET_BIT(bitboard, square) ? 1 : 0);
            
        }
        
        // print new line every rank
        printf("\n");
    }
    
    // print board files
    printf("\n     a b c d e f g h\n\n");
    
    // print bitboard as unsigned decimal number
    printf("     Bitboard: %llud\n\n", bitboard);
}

// print board
void print_board() {
    // print offset
    printf("\n");

    // loop over board ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop ober board files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // print ranks
            if (!file)
                printf("  %d ", 8 - rank);
            
            // define piece variable
            int piece = -1;
            
            // loop over all piece bitboards
            for (int bb_piece = P; bb_piece <= k; ++bb_piece) {
                // if there is a piece on current square
                if (GET_BIT(bitboards[bb_piece], square)) {
                    // get piece code
                    piece = bb_piece;
                }
            }
            
            // print different piece set depending on OS
            #ifdef WIN64
                printf(" %c", (piece == -1) ? '.' : ascii_pieces[piece]);
            #else
                printf(" %s", (piece == -1) ? "." : unicode_pieces[piece]);
            #endif
        }
        
        // print new line every rank
        printf("\n");
    }
    
    // print board files
    printf("\n     a b c d e f g h\n\n");
    
    // print side to move
    printf("     Side:     %s\n", !side ? "white" : "black");
    
    // print enpassant square
    printf("     Enpassant:   %s\n", (enpassant != no_sq) ? SQUARE_TO_COORDINATES[enpassant] : "no");
    
    // print castling rights
    printf("     Castling:  %c%c%c%c\n\n", (castle & WK) ? 'K' : '-',
                                           (castle & WQ) ? 'Q' : '-',
                                           (castle & BK) ? 'k' : '-',
                                           (castle & BQ) ? 'q' : '-');

    // print hash key
    printf("     Hash key:  %llx\n\n", hash_key);
}

// generate pawn attacks
U64 mask_pawn_attacks(int side, int square) {
    // result attacks bitboard
    U64 attacks = 0ULL;

    // piece bitboard
    U64 bitboard = 0ULL;

    // set piece on board
    SET_BIT(bitboard, square);

    // white pawns
    if (!side) {
        // generate pawn attacks
        if ((bitboard >> 7) & NOT_A_FILE) {
            attacks |= (bitboard >> 7);
        }
        if ((bitboard >> 9) & NOT_H_FILE) {
            attacks |= (bitboard >> 9);
        }
    } else {
        // black pawns
        // generate pawn attacks
        if ((bitboard << 7) & NOT_H_FILE) {
            attacks |= (bitboard << 7);
        }
        if ((bitboard << 9) & NOT_A_FILE) {
            attacks |= (bitboard << 9);    
        }
    }
    // return attack map
    return attacks;
}

// generate knight attacks
U64 mask_knight_attacks(int square) {
    // result attacks bitboard
    U64 attacks = 0ULL;

    // piece bitboard
    U64 bitboard = 0ULL;
    
    // set piece on board
    SET_BIT(bitboard, square);
    
    // generate knight attacks
    if ((bitboard >> 17) & NOT_H_FILE) attacks |= (bitboard >> 17);
    if ((bitboard >> 15) & NOT_A_FILE) attacks |= (bitboard >> 15);
    if ((bitboard >> 10) & NOT_HG_FILE) attacks |= (bitboard >> 10);
    if ((bitboard >> 6) & NOT_AB_FILE) attacks |= (bitboard >> 6);
    if ((bitboard << 17) & NOT_A_FILE) attacks |= (bitboard << 17);
    if ((bitboard << 15) & NOT_H_FILE) attacks |= (bitboard << 15);
    if ((bitboard << 10) & NOT_AB_FILE) attacks |= (bitboard << 10);
    if ((bitboard << 6) & NOT_HG_FILE) attacks |= (bitboard << 6);

    // return attack map
    return attacks;
}

// generate king attacks
U64 mask_king_attacks(int square) {
    // result attacks bitboard
    U64 attacks = 0ULL;

    // piece bitboard
    U64 bitboard = 0ULL;
    
    // set piece on board
    SET_BIT(bitboard, square);
    
    // generate king attacks
    if (bitboard >> 8) {
        attacks |= (bitboard >> 8);
    }
    if ((bitboard >> 9) & NOT_H_FILE) {
        attacks |= (bitboard >> 9);
    }
    if ((bitboard >> 7) & NOT_A_FILE) {
        attacks |= (bitboard >> 7);
    }
    if ((bitboard >> 1) & NOT_H_FILE) {
        attacks |= (bitboard >> 1);
    }
    if (bitboard << 8) {
        attacks |= (bitboard << 8);
    }
    if ((bitboard << 9) & NOT_A_FILE) {
        attacks |= (bitboard << 9);
    }
    if ((bitboard << 7) & NOT_H_FILE) {
        attacks |= (bitboard << 7);
    }
    if ((bitboard << 1) & NOT_A_FILE) {
        attacks |= (bitboard << 1);
    }
    // return attack map
    return attacks;
}

// mask bishop attacks
U64 mask_bishop_attacks(int square) {
    // result attacks bitboard
    U64 attacks = 0ULL;
    
    // init ranks & files
    int r;
    int f;
    
    // init target rank & files
    int tr = square / 8;
    int tf = square % 8;
    
    // mask relevant bishop occupancy bits
    for (r = tr + 1, f = tf + 1; r <= 6 && f <= 6; ++r, ++f) {
        attacks |= (1ULL << (r * 8 + f));
    }
    for (r = tr - 1, f = tf + 1; r >= 1 && f <= 6; --r, ++f) {
        attacks |= (1ULL << (r * 8 + f));
    }
    for (r = tr + 1, f = tf - 1; r <= 6 && f >= 1; ++r, --f) {
        attacks |= (1ULL << (r * 8 + f));
    }
    for (r = tr - 1, f = tf - 1; r >= 1 && f >= 1; --r, --f) {
        attacks |= (1ULL << (r * 8 + f));
    }
    
    // return attack map
    return attacks;
}

// mask rook attacks
U64 mask_rook_attacks(int square) {
    // result attacks bitboard
    U64 attacks = 0ULL;
    
    // init ranks & files
    int r;
    int f;
    
    // init target rank & files
    int tr = square / 8;
    int tf = square % 8;
    
    // mask relevant rook occupancy bits
    for (r = tr + 1; r <= 6; ++r) {
        attacks |= (1ULL << (r * 8 + tf));
    }
    for (r = tr - 1; r >= 1; --r) {
        attacks |= (1ULL << (r * 8 + tf));
    }
    for (f = tf + 1; f <= 6; ++f) {
        attacks |= (1ULL << (tr * 8 + f));
    }
    for (f = tf - 1; f >= 1; --f) {
        attacks |= (1ULL << (tr * 8 + f));
    }
    
    // return attack map
    return attacks;
}

// generate bishop attacks on the fly
U64 bishop_attacks_on_the_fly(int square, U64 block) {
    // result attacks bitboard
    U64 attacks = 0ULL;
    
    // init ranks & files
    int r;
    int f;
    
    // init target rank & files
    int tr = square / 8;
    int tf = square % 8;
    
    // generate bishop atacks
    for (r = tr + 1, f = tf + 1; r <= 7 && f <= 7; ++r, ++f) {
        attacks |= (1ULL << (r * 8 + f));
        if ((1ULL << (r * 8 + f)) & block) {
            break;
        }
    }
    
    for (r = tr - 1, f = tf + 1; r >= 0 && f <= 7; --r, ++f) {
        attacks |= (1ULL << (r * 8 + f));
        if ((1ULL << (r * 8 + f)) & block) {
            break;
        }
    }
    
    for (r = tr + 1, f = tf - 1; r <= 7 && f >= 0; ++r, --f) {
        attacks |= (1ULL << (r * 8 + f));
        if ((1ULL << (r * 8 + f)) & block) {
            break;
        }
    }
    
    for (r = tr - 1, f = tf - 1; r >= 0 && f >= 0; --r, --f) {
        attacks |= (1ULL << (r * 8 + f));
        if ((1ULL << (r * 8 + f)) & block) {
            break;
        }
    }
    
    // return attack map
    return attacks;
}

// generate rook attacks on the fly
U64 rook_attacks_on_the_fly(int square, U64 block) {
    // result attacks bitboard
    U64 attacks = 0ULL;
    
    // init ranks & files
    int r;
    int f;
    
    // init target rank & files
    int tr = square / 8;
    int tf = square % 8;
    
    // generate rook attacks
    for (r = tr + 1; r <= 7; ++r) {
        attacks |= (1ULL << (r * 8 + tf));
        if ((1ULL << (r * 8 + tf)) & block) {
            break;
        }
    }
    
    for (r = tr - 1; r >= 0; --r) {
        attacks |= (1ULL << (r * 8 + tf));
        if ((1ULL << (r * 8 + tf)) & block) {
            break;
        }
    }
    
    for (f = tf + 1; f <= 7; ++f) {
        attacks |= (1ULL << (tr * 8 + f));
        if ((1ULL << (tr * 8 + f)) & block) {
            break;
        }
    }
    
    for (f = tf - 1; f >= 0; --f) {
        attacks |= (1ULL << (tr * 8 + f));
        if ((1ULL << (tr * 8 + f)) & block) {
            break;
        }
    }
    
    // return attack map
    return attacks;
}

// init leaper pieces attacks
void init_leapers_attacks() {
    // loop over 64 board squares
    for (int square = 0; square < 64; ++square) {
        // init pawn attacks
        pawn_attacks[WHITE][square] = mask_pawn_attacks(WHITE, square);
        pawn_attacks[BLACK][square] = mask_pawn_attacks(BLACK, square);
        
        // init knight attacks
        knight_attacks[square] = mask_knight_attacks(square);
        
        // init king attacks
        king_attacks[square] = mask_king_attacks(square);
    }
}

// set occupancies
U64 set_occupancy(int index, int bits_in_mask, U64 attack_mask) {
    // occupancy map
    U64 occupancy = 0ULL;
    
    // loop over the range of bits within attack mask
    for (int count = 0; count < bits_in_mask; ++count) {
        // get LS1B index of attacks mask
        int square = get_ls1b_index(attack_mask);
        
        // pop LS1B in attack map
        POP_BIT(attack_mask, square);
        
        // make sure occupancy is on board
        if (index & (1 << count)) {
            // populate occupancy map
            occupancy |= (1ULL << square);
        }
    }
    
    // return occupancy map
    return occupancy;
}

// init slider piece's attack tables
void init_sliders_attacks(int bishop) {
    // loop over 64 board squares
    for (int square = 0; square < 64; ++square) {
        // init bishop & rook masks
        bishop_masks[square] = mask_bishop_attacks(square);
        rook_masks[square] = mask_rook_attacks(square);
        
        // init current mask
        U64 attack_mask = bishop ? bishop_masks[square] : rook_masks[square];
        
        // init relevant occupancy bit count
        int relevant_bits_count = count_bits(attack_mask);
        
        // init occupancy indicies
        int occupancy_indicies = (1 << relevant_bits_count);
        
        // loop over occupancy indicies
        for (int index = 0; index < occupancy_indicies; ++index) {
            // bishop
            if (bishop) {
                // init current occupancy variation
                U64 occupancy = set_occupancy(index, relevant_bits_count, attack_mask);
                
                // init magic index
                int magic_index = (occupancy * bishop_magic_numbers[square]) >> (64 - BISHOP_RELEVANT_BITS[square]);
                
                // init bishop attacks
                bishop_attacks[square][magic_index] = bishop_attacks_on_the_fly(square, occupancy);
            } else {
                // rook
                // init current occupancy variation
                U64 occupancy = set_occupancy(index, relevant_bits_count, attack_mask);
                
                // init magic index
                int magic_index = (occupancy * rook_magic_numbers[square]) >> (64 - ROOK_RELEVANT_BITS[square]);
                
                // init rook attacks
                rook_attacks[square][magic_index] = rook_attacks_on_the_fly(square, occupancy);
            }
        }
    }
}

// print attacked squares
void print_attacked_squares(int side) {
    printf("\n");
    
    // loop over board ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over board files
        for (int file = 0; file < 8; ++file) {
            // init square
            int square = rank * 8 + file;
            
            // print ranks
            if (!file) {
                printf("  %d ", 8 - rank);
            }
            
            // check whether current square is attacked or not
            printf(" %d", is_square_attacked(square, side) ? 1 : 0);
        }
        
        // print new line every rank
        printf("\n");
    }
    
    // print files
    printf("\n     a b c d e f g h\n\n");
}

// add move to the move list
static inline void add_move(moves *move_list, int move) {
    // strore move
    move_list->moves[move_list->count] = move;
    
    // increment move count
    move_list->count++;
}

// print move (for UCI purposes)
void print_move(int move) {
    if (get_move_promoted(move)) {
        printf("%s%s%c", SQUARE_TO_COORDINATES[get_move_source(move)],
                           SQUARE_TO_COORDINATES[get_move_target(move)],
                           promoted_pieces[get_move_promoted(move)]);
    } else {
        printf("%s%s", SQUARE_TO_COORDINATES[get_move_source(move)],
                           SQUARE_TO_COORDINATES[get_move_target(move)]);
    }
}

// print move list
void print_move_list(moves *move_list) {
    // do nothing on empty move list
    if (!move_list->count) {
        printf("\n     No move in the move list!\n");
        return;
    }
    
    printf("\n     move    piece     capture   double    enpass    castling\n\n");
    
    // loop over moves within a move list
    for (int move_count = 0; move_count < move_list->count; ++move_count) {
        // init move
        int move = move_list->moves[move_count];
        
        #ifdef WIN64
            // print move
            printf("      %s%s%c   %c         %d         %d         %d         %d\n", square_to_coordinates[get_move_source(move)],
                                                                                  square_to_coordinates[get_move_target(move)],
                                                                                  get_move_promoted(move) ? promoted_pieces[get_move_promoted(move)] : ' ',
                                                                                  ascii_pieces[get_move_piece(move)],
                                                                                  get_move_capture(move) ? 1 : 0,
                                                                                  get_move_double(move) ? 1 : 0,
                                                                                  get_move_enpassant(move) ? 1 : 0,
                                                                                  get_move_castling(move) ? 1 : 0);
        #else
            // print move
            printf("     %s%s%c   %s         %d         %d         %d         %d\n", SQUARE_TO_COORDINATES[get_move_source(move)],
                                                                                  SQUARE_TO_COORDINATES[get_move_target(move)],
                                                                                  get_move_promoted(move) ? promoted_pieces[get_move_promoted(move)] : ' ',
                                                                                  unicode_pieces[get_move_piece(move)],
                                                                                  get_move_capture(move) ? 1 : 0,
                                                                                  get_move_double(move) ? 1 : 0,
                                                                                  get_move_enpassant(move) ? 1 : 0,
                                                                                  get_move_castling(move) ? 1 : 0);
        #endif
        
    }
    
    // print total number of moves
    printf("\n\n     Total number of moves: %d\n\n", move_list->count);
}

// castling rights update constants
const int CASTLING_RIGHTS[64] = {
     7, 15, 15, 15,  3, 15, 15, 11,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    13, 15, 15, 15, 12, 15, 15, 14
};

// make move on chess board
int make_move(int move, int move_flag) {
    // quiet moves
    if (move_flag == ALL_MOVES) {
        // preserve board state
        COPY_BOARD();
        
        // parse move
        int source_square = get_move_source(move);
        int target_square = get_move_target(move);
        int piece = get_move_piece(move);
        int promoted_piece = get_move_promoted(move);
        int capture = get_move_capture(move);
        int double_push = get_move_double(move);
        int enpass = get_move_enpassant(move);
        int castling = get_move_castling(move);
        
        // move piece
        POP_BIT(bitboards[piece], source_square);
        SET_BIT(bitboards[piece], target_square);

        // hash piece
        hash_key ^= piece_keys[piece][source_square]; // remove piece from source square in hash key
        hash_key ^= piece_keys[piece][target_square]; // set piece to the target square in hash key
        
        // handling capture moves
        if (capture) {
            // pick up bitboard piece index ranges depending on side
            int start_piece;
            int end_piece;
            
            // white to move
            if (side == WHITE) {
                start_piece = p;
                end_piece = k;
            } else {
                // black to move
                start_piece = P;
                end_piece = K;
            }
            
            // loop over bitboards opposite to the current side to move
            for (int bb_piece = start_piece; bb_piece <= end_piece; ++bb_piece) {
                // if there's a piece on the target square
                if (GET_BIT(bitboards[bb_piece], target_square)) {
                    // remove it from corresponding bitboard
                    POP_BIT(bitboards[bb_piece], target_square);

                    // remove the piece from hash key
                    hash_key ^= piece_keys[bb_piece][target_square];

                    break;
                }
            }
        }
        
        // handle pawn promotions
        if (promoted_piece) {
            // erase the pawn from the target square

            // white to move
            if (side == WHITE) {
                // erase the pawn from the target square
                POP_BIT(bitboards[P], target_square);
                
                // remove pawn from hash key
                hash_key ^= piece_keys[P][target_square];
            } else {
                // black to move
                // erase the pawn from the target square
                POP_BIT(bitboards[p], target_square);
                
                // remove pawn from hash key
                hash_key ^= piece_keys[p][target_square];
            }
            
            // set up promoted piece on chess board
            SET_BIT(bitboards[promoted_piece], target_square);
            
            // add promoted piece into the hash key
            hash_key ^= piece_keys[promoted_piece][target_square];
        }
        
        // handle enpassant captures
        if (enpass) {
            // erase the pawn depending on side to move

            // white to move
            if (side == WHITE) {
                // remove captured pawn
                POP_BIT(bitboards[p], target_square + 8);
                
                // remove pawn from hash key
                hash_key ^= piece_keys[p][target_square + 8];
            } else {
                // black to move
                // remove captured pawn
                POP_BIT(bitboards[P], target_square - 8);
                
                // remove pawn from hash key
                hash_key ^= piece_keys[P][target_square - 8];
            }
        }

        // hash enpassant if available (remove enpassant square from hash key )
        if (enpassant != no_sq) {
            hash_key ^= enpassant_keys[enpassant];
        }
        
        // reset enpassant square
        enpassant = no_sq;
        
        // handle double pawn push
        if (double_push) {
            // set enpassant aquare depending on side to move
                              
            // white to move
            if (side == WHITE) {
                // set enpassant square
                enpassant = target_square + 8;
                
                // hash enpassant
                hash_key ^= enpassant_keys[target_square + 8];
            } else {
                // black to move
                // set enpassant square
                enpassant = target_square - 8;
                
                // hash enpassant
                hash_key ^= enpassant_keys[target_square - 8];
            }
        }
        
        // handle castling moves
        if (castling) {
            // switch target square
            switch (target_square) {
                // white castles king side
                case (g1):
                    // move H rook
                    POP_BIT(bitboards[R], h1);
                    SET_BIT(bitboards[R], f1);

                    // hash rook
                    hash_key ^= piece_keys[R][h1];  // remove rook from h1 from hash key
                    hash_key ^= piece_keys[R][f1];  // put rook on f1 into a hash key
                    break;
                
                // white castles queen side
                case (c1):
                    // move A rook
                    POP_BIT(bitboards[R], a1);
                    SET_BIT(bitboards[R], d1);

                    // hash rook
                    hash_key ^= piece_keys[R][a1];  // remove rook from a1 from hash key
                    hash_key ^= piece_keys[R][d1];  // put rook on d1 into a hash key
                    break;
                
                // black castles king side
                case (g8):
                    // move H rook
                    POP_BIT(bitboards[r], h8);
                    SET_BIT(bitboards[r], f8);

                    // hash rook
                    hash_key ^= piece_keys[r][h8];  // remove rook from h8 from hash key
                    hash_key ^= piece_keys[r][f8];  // put rook on f8 into a hash key
                    break;
                
                // black castles queen side
                case (c8):
                    // move A rook
                    POP_BIT(bitboards[r], a8);
                    SET_BIT(bitboards[r], d8);

                    // hash rook
                    hash_key ^= piece_keys[r][a8];  // remove rook from a8 from hash key
                    hash_key ^= piece_keys[r][d8];  // put rook on d8 into a hash key
                    break;
            }
        }

        // hash castling
        hash_key ^= castle_keys[castle];
        
        // update castling rights
        castle &= CASTLING_RIGHTS[source_square];
        castle &= CASTLING_RIGHTS[target_square];

        // hash castling
        hash_key ^= castle_keys[castle];
        
        // reset occupancies
        memset(occupancies, 0ULL, 24);
        
        // loop over white pieces bitboards
        for (int bb_piece = P; bb_piece <= K; ++bb_piece) {
            // update white occupancies
            occupancies[WHITE] |= bitboards[bb_piece];
        }

        // loop over black pieces bitboards
        for (int bb_piece = p; bb_piece <= k; ++bb_piece) {
            // update black occupancies
            occupancies[BLACK] |= bitboards[bb_piece];
        }

        // update both sides occupancies
        occupancies[BOTH] |= occupancies[WHITE];
        occupancies[BOTH] |= occupancies[BLACK];
        
        // change side
        side ^= 1;

        // hash side
        hash_key ^= side_key;
        
        // make sure that king has not been exposed into a check
        if (is_square_attacked((side == WHITE) ? get_ls1b_index(bitboards[k]) : get_ls1b_index(bitboards[K]), side)) {
            // take move back
            TAKE_BACK();
            
            // return illegal move
            return 0;
        } else {
            // return legal move
            return 1;
        }   
    } else {
        // capture moves
        // make sure move is the capture
        if (get_move_capture(move)) {
            return make_move(move, ALL_MOVES);
        } else {
            // otherwise the move is not a capture
            // don't make it
            return 0;
        }
    }
}

// generate all moves
void generate_moves(moves *move_list) {
    // init move count
    move_list->count = 0;

    // define source & target squares
    int source_square;
    int target_square;
    
    // define current piece's bitboard copy & it's attacks
    U64 bitboard;
    U64 attacks;
    
    // loop over all the bitboards
    for (int piece = P; piece <= k; ++piece) {
        // init piece bitboard copy
        bitboard = bitboards[piece];
        
        // generate white pawns & white king castling moves
        if (side == WHITE) {
            // pick up white pawn bitboards index
            if (piece == P) {
                // loop over white pawns within white pawn bitboard
                while (bitboard) {
                    // init source square
                    source_square = get_ls1b_index(bitboard);
                    
                    // init target square
                    target_square = source_square - 8;
                    
                    // generate quite pawn moves
                    if (!(target_square < a8) && !GET_BIT(occupancies[BOTH], target_square)) {
                        // pawn promotion
                        if (source_square >= a7 && source_square <= h7) {
                            add_move(move_list, encode_move(source_square, target_square, piece, Q, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, R, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, B, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, N, 0, 0, 0, 0));
                        } else {
                            // one square ahead pawn move
                            add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                            
                            // two squares ahead pawn move
                            if ((source_square >= a2 && source_square <= h2) && !GET_BIT(occupancies[BOTH], target_square - 8)) {
                                add_move(move_list, encode_move(source_square, (target_square - 8), piece, 0, 0, 1, 0, 0));
                            }
                                
                        }
                    }
                    
                    // init pawn attacks bitboard
                    attacks = pawn_attacks[side][source_square] & occupancies[BLACK];
                    
                    // generate pawn captures
                    while (attacks) {
                        // init target square
                        target_square = get_ls1b_index(attacks);
                        
                        // pawn promotion
                        if (source_square >= a7 && source_square <= h7) {
                            add_move(move_list, encode_move(source_square, target_square, piece, Q, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, R, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, B, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, N, 1, 0, 0, 0));
                        } else {
                            // one square ahead pawn capture
                            add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                        }
                        
                        // pop ls1b of the pawn attacks
                        POP_BIT(attacks, target_square);
                    }
                    
                    // generate enpassant captures
                    if (enpassant != no_sq) {
                        // lookup pawn attacks and bitwise AND with enpassant square (bit)
                        U64 enpassant_attacks = pawn_attacks[side][source_square] & (1ULL << enpassant);
                        
                        // make sure enpassant capture available
                        if (enpassant_attacks) {
                            // init enpassant capture target square
                            int target_enpassant = get_ls1b_index(enpassant_attacks);
                            add_move(move_list, encode_move(source_square, target_enpassant, piece, 0, 1, 0, 1, 0));
                        }
                    }
                    
                    // pop ls1b from piece bitboard copy
                    POP_BIT(bitboard, source_square);
                }
            }
            
            // castling moves
            if (piece == K) {
                // king side castling is available
                if (castle & WK) {
                    // make sure square between king and king's rook are empty
                    if (!GET_BIT(occupancies[BOTH], f1) && !GET_BIT(occupancies[BOTH], g1)) {
                        // make sure king and the f1 squares are not under attacks
                        if (!is_square_attacked(e1, BLACK) && !is_square_attacked(f1, BLACK)) {
                            add_move(move_list, encode_move(e1, g1, piece, 0, 0, 0, 0, 1));
                        }
                    }
                }
                
                // queen side castling is available
                if (castle & WQ) {
                    // make sure square between king and queen's rook are empty
                    if (!GET_BIT(occupancies[BOTH], d1) && !GET_BIT(occupancies[BOTH], c1) && !GET_BIT(occupancies[BOTH], b1)) {
                        // make sure king and the d1 squares are not under attacks
                        if (!is_square_attacked(e1, BLACK) && !is_square_attacked(d1, BLACK)) {
                            add_move(move_list, encode_move(e1, c1, piece, 0, 0, 0, 0, 1));
                    }
                }
            }
        }
        
        } else {
            // pick up black pawn bitboards index
            if (piece == p) {
                // loop over white pawns within white pawn bitboard
                while (bitboard) {
                    // init source square
                    source_square = get_ls1b_index(bitboard);
                    
                    // init target square
                    target_square = source_square + 8;
                    
                    // generate quite pawn moves
                    if (!(target_square > h1) && !GET_BIT(occupancies[BOTH], target_square)) {
                        // pawn promotion
                        if (source_square >= a2 && source_square <= h2) {
                            add_move(move_list, encode_move(source_square, target_square, piece, q, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, r, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, b, 0, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, n, 0, 0, 0, 0));
                        } else {
                            // one square ahead pawn move
                            add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                            
                            // two squares ahead pawn move
                            if ((source_square >= a7 && source_square <= h7) && !GET_BIT(occupancies[BOTH], target_square + 8)) {
                                add_move(move_list, encode_move(source_square, (target_square + 8), piece, 0, 0, 1, 0, 0));
                            }
                        }
                    }
                    
                    // init pawn attacks bitboard
                    attacks = pawn_attacks[side][source_square] & occupancies[WHITE];
                    
                    // generate pawn captures
                    while (attacks) {
                        // init target square
                        target_square = get_ls1b_index(attacks);
                        
                        // pawn promotion
                        if (source_square >= a2 && source_square <= h2) {
                            add_move(move_list, encode_move(source_square, target_square, piece, q, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, r, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, b, 1, 0, 0, 0));
                            add_move(move_list, encode_move(source_square, target_square, piece, n, 1, 0, 0, 0));
                        } else {
                            // one square ahead pawn move
                            add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                        }
                        
                        // pop ls1b of the pawn attacks
                        POP_BIT(attacks, target_square);
                    }
                    
                    // generate enpassant captures
                    if (enpassant != no_sq) {
                        // lookup pawn attacks and bitwise AND with enpassant square (bit)
                        U64 enpassant_attacks = pawn_attacks[side][source_square] & (1ULL << enpassant);
                        
                        // make sure enpassant capture available
                        if (enpassant_attacks) {
                            // init enpassant capture target square
                            int target_enpassant = get_ls1b_index(enpassant_attacks);
                            add_move(move_list, encode_move(source_square, target_enpassant, piece, 0, 1, 0, 1, 0));
                        }
                    }
                    
                    // pop ls1b from piece bitboard copy
                    POP_BIT(bitboard, source_square);
                }
            }
            
            // castling moves
            if (piece == k) {
                // king side castling is available
                if (castle & BK) {
                    // make sure square between king and king's rook are empty
                    if (!GET_BIT(occupancies[BOTH], f8) && !GET_BIT(occupancies[BOTH], g8)) {
                        // make sure king and the f8 squares are not under attacks
                        if (!is_square_attacked(e8, WHITE) && !is_square_attacked(f8, WHITE)) {
                            add_move(move_list, encode_move(e8, g8, piece, 0, 0, 0, 0, 1));
                        }
                    }
                }
                
                // queen side castling is available
                if (castle & BQ) {
                    // make sure square between king and queen's rook are empty
                    if (!GET_BIT(occupancies[BOTH], d8) && !GET_BIT(occupancies[BOTH], c8) && !GET_BIT(occupancies[BOTH], b8)) {
                        // make sure king and the d8 squares are not under attacks
                        if (!is_square_attacked(e8, WHITE) && !is_square_attacked(d8, WHITE)) {
                            add_move(move_list, encode_move(e8, c8, piece, 0, 0, 0, 0, 1));
                        }
                    }
                }
            }
        }
        
        // genarate knight moves
        if ((side == WHITE) ? piece == N : piece == n) {
            // loop over source squares of piece bitboard copy
            while (bitboard) {
                // init source square
                source_square = get_ls1b_index(bitboard);
                
                // init piece attacks in order to get set of target squares
                attacks = knight_attacks[source_square] & ((side == WHITE) ? ~occupancies[WHITE] : ~occupancies[BLACK]);
                
                // loop over target squares available from generated attacks
                while (attacks) {
                    // init target square
                    target_square = get_ls1b_index(attacks);    
                    
                    // quite move
                    if (!GET_BIT(((side == WHITE) ? occupancies[BLACK] : occupancies[WHITE]), target_square)) {
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                    } else {
                        // capture move
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                    }
                    
                    // pop ls1b in current attacks set
                    POP_BIT(attacks, target_square);
                }
                
                
                // pop ls1b of the current piece bitboard copy
                POP_BIT(bitboard, source_square);
            }
        }
        
        // generate bishop moves
        if ((side == WHITE) ? piece == B : piece == b) {
            // loop over source squares of piece bitboard copy
            while (bitboard) {
                // init source square
                source_square = get_ls1b_index(bitboard);
                
                // init piece attacks in order to get set of target squares
                attacks = get_bishop_attacks(source_square, occupancies[BOTH]) & ((side == WHITE) ? ~occupancies[WHITE] : ~occupancies[BLACK]);
                
                // loop over target squares available from generated attacks
                while (attacks) {
                    // init target square
                    target_square = get_ls1b_index(attacks);    
                    
                    // quite move
                    if (!GET_BIT(((side == WHITE) ? occupancies[BLACK] : occupancies[WHITE]), target_square)) {
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                    } else {
                        // capture move
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                    }
                    
                    // pop ls1b in current attacks set
                    POP_BIT(attacks, target_square);
                }
                
                // pop ls1b of the current piece bitboard copy
                POP_BIT(bitboard, source_square);
            }
        }
        
        // generate rook moves
        if ((side == WHITE) ? piece == R : piece == r) {
            // loop over source squares of piece bitboard copy
            while (bitboard) {
                // init source square
                source_square = get_ls1b_index(bitboard);
                
                // init piece attacks in order to get set of target squares
                attacks = get_rook_attacks(source_square, occupancies[BOTH]) & ((side == WHITE) ? ~occupancies[WHITE] : ~occupancies[BLACK]);
                
                // loop over target squares available from generated attacks
                while (attacks) {
                    // init target square
                    target_square = get_ls1b_index(attacks);    
                    
                    // quite move
                    if (!GET_BIT(((side == WHITE) ? occupancies[BLACK] : occupancies[WHITE]), target_square)) {
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                    } else {
                        // capture move
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                    }
                    
                    // pop ls1b in current attacks set
                    POP_BIT(attacks, target_square);
                }
                
                
                // pop ls1b of the current piece bitboard copy
                POP_BIT(bitboard, source_square);
            }
        }
        
        // generate queen moves
        if ((side == WHITE) ? piece == Q : piece == q) {
            // loop over source squares of piece bitboard copy
            while (bitboard) {
                // init source square
                source_square = get_ls1b_index(bitboard);
                
                // init piece attacks in order to get set of target squares
                attacks = get_queen_attacks(source_square, occupancies[BOTH]) & ((side == WHITE) ? ~occupancies[WHITE] : ~occupancies[BLACK]);
                
                // loop over target squares available from generated attacks
                while (attacks) {
                    // init target square
                    target_square = get_ls1b_index(attacks);    
                    
                    // quite move
                    if (!GET_BIT(((side == WHITE) ? occupancies[BLACK] : occupancies[WHITE]), target_square)) {
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                    } else {
                        // capture move
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                    }
                    
                    // pop ls1b in current attacks set
                    POP_BIT(attacks, target_square);
                }
                
                // pop ls1b of the current piece bitboard copy
                POP_BIT(bitboard, source_square);
            }
        }

        // generate king moves
        if ((side == WHITE) ? piece == K : piece == k) {
            // loop over source squares of piece bitboard copy
            while (bitboard) {
                // init source square
                source_square = get_ls1b_index(bitboard);
                
                // init piece attacks in order to get set of target squares
                attacks = king_attacks[source_square] & ((side == WHITE) ? ~occupancies[WHITE] : ~occupancies[BLACK]);
                
                // loop over target squares available from generated attacks
                while (attacks) {
                    // init target square
                    target_square = get_ls1b_index(attacks);    
                    
                    // quite move
                    if (!GET_BIT(((side == WHITE) ? occupancies[BLACK] : occupancies[WHITE]), target_square)) {
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 0, 0, 0, 0));
                    } else {
                        // capture move
                        add_move(move_list, encode_move(source_square, target_square, piece, 0, 1, 0, 0, 0));
                    }
                    // pop ls1b in current attacks set
                    POP_BIT(attacks, target_square);
                }

                // pop ls1b of the current piece bitboard copy
                POP_BIT(bitboard, source_square);
            }
        }
    }
}

// parse FEN string
void parse_fen(char *fen) {
    // reset board position (bitboards)
    memset(bitboards, 0ULL, sizeof(bitboards));
    
    // reset occupancies (bitboards)
    memset(occupancies, 0ULL, sizeof(occupancies));
    
    // reset game state variables
    side = 0;
    enpassant = no_sq;
    castle = 0;

    // reset repetition index
    repetition_index = 0;
    
    // reset repetition table
    memset(repetition_table, 0ULL, sizeof(repetition_table));
    
    printf("ply: %d\n", ply);
    
    // loop over board ranks
    for (int rank = 0; rank < 8; ++rank) {
        // loop over board files
        for (int file = 0; file < 8; ++file) {
            // init current square
            int square = rank * 8 + file;
            
            // match ascii pieces within FEN string
            if ((*fen >= 'a' && *fen <= 'z') || (*fen >= 'A' && *fen <= 'Z')) {
                // init piece type
                int piece = char_pieces[*fen];
                
                // set piece on corresponding bitboard
                SET_BIT(bitboards[piece], square);
                
                // increment pointer to FEN string
                ++fen;
            }
            
            // match empty square numbers within FEN string
            if (*fen >= '0' && *fen <= '9') {
                // init offset (convert char 0 to int 0)
                int offset = *fen - '0';
                
                // define piece variable
                int piece = -1;
                
                // loop over all piece bitboards
                for (int bb_piece = P; bb_piece <= k; ++bb_piece) {
                    // if there is a piece on current square
                    if (GET_BIT(bitboards[bb_piece], square)) {
                        // get piece code
                        piece = bb_piece;
                    }
                }
                
                // on empty current square
                if (piece == -1) {
                    // decrement file
                    --file;
                }
                
                // adjust file counter
                file += offset;
                
                // increment pointer to FEN string
                ++fen;
            }
            
            // match rank separator
            if (*fen == '/') {
                // increment pointer to FEN string
                ++fen;
            }
        }
    }
    
    // got to parsing side to move (increment pointer to FEN string)
    ++fen;
    
    // parse side to move
    (*fen == 'w') ? (side = WHITE) : (side = BLACK);
    
    // go to parsing castling rights
    fen += 2;
    
    // parse castling rights
    while (*fen != ' ') {
        switch (*fen) {
            case 'K': castle |= WK; break;
            case 'Q': castle |= WQ; break;
            case 'k': castle |= BK; break;
            case 'q': castle |= BQ; break;
            case '-': break;
        }

        // increment pointer to FEN string
        ++fen;
    }
    
    // got to parsing enpassant square (increment pointer to FEN string)
    ++fen;
    
    // parse enpassant square
    if (*fen != '-') {
        // parse enpassant file & rank
        int file = fen[0] - 'a';
        int rank = 8 - (fen[1] - '0');
        
        // init enpassant square
        enpassant = rank * 8 + file;
    } else {
        // no enpassant square
        enpassant = no_sq;
    }
    
    // loop over white pieces bitboards
    for (int piece = P; piece <= K; ++piece) {
        // populate white occupancy bitboard
        occupancies[WHITE] |= bitboards[piece];
    }
    
    // loop over black pieces bitboards
    for (int piece = p; piece <= k; ++piece) {
        // populate white occupancy bitboard
        occupancies[BLACK] |= bitboards[piece];
    }
    
    // init all occupancies
    occupancies[BOTH] |= occupancies[WHITE];
    occupancies[BOTH] |= occupancies[BLACK];

    // init hash key
    hash_key = generate_hash_key();
}