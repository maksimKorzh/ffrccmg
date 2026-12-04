/*

    ===============================================
     Full FIDE rules compact move generator by CMK
    ===============================================

    Initial

    1	20
    2	400
    3	8,902
    4	197,281
    5	4,865,609
    6	119,060,324

    Kiwipete
        
    1	48
    2	2039
    3	97862
    4	4085603
    5	193690690

*/

#include <stdio.h>
#include <stdlib.h>

#define KIWIPETE

#define ROOKS -16, -1,  16,  1
#define BISHOPS -17, -15, 17, 15
#define PAWNS 15, 16, 17
#define KNIGHTS -33, -31, 33, 31, -18, -14, 18, 14

int offsets[7][8] = {
    {0}, {ROOKS, BISHOPS}, {PAWNS},
    {KNIGHTS}, {BISHOPS}, {ROOKS},
    {ROOKS, BISHOPS}
};

#ifdef KIWIPETE
// DEBUG r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 
int board[128] = {
    21,  0,  0,  0, 17,  0,  0, 21,    7, 15, 15, 15,  3, 15, 15, 11,
    18,  0, 18, 18, 22, 18, 20,  0,   15, 15, 15, 15, 15, 15, 15, 15,
    20, 19,  0,  0, 18, 19, 18,  0,   15, 15, 15, 15, 15, 15, 15, 15,
     0,  0,  0, 10, 11,  0,  0,  0,   15, 15, 15, 15, 15, 15, 15, 15,
     0, 18,  0,  0, 10,  0,  0,  0,   15, 15, 15, 15, 15, 15, 15, 15,
     0,  0, 11,  0,  0, 14,  0, 18,   15, 15, 15, 15, 15, 15, 15, 15,
    10, 10, 10, 12, 12, 10, 10, 10,   15, 15, 15, 15, 15, 15, 15, 15,
    13,  0,  0,  0,  9,  0,  0, 13,   13, 15, 15, 15, 12, 15, 15, 14
};
#else
int board[128];
#endif

int side = 8, ep = -1, castle = 15;
int prom = 6;
int nodes = 0;

typedef struct {
  int src, dst, prom;
} Move;

typedef struct {
  Move moves[256];
  int count;
} MList;

int engine(MList *mList, int uSrc, int uDst, int uProm) {
    if (mList) mList->count = 0;
    int src = -1; while (++src < 120) {
        int pce = board[src];
        if (!(pce & side) || (src & 0x88)) continue;
        int pceType = pce & 7;
        for (int i = 0; i < 8; i++) {
            int dir =  offsets[pceType][i];
            if (!dir) break;
            if (pce == 10) dir *= -1;
            int dst = src + dir;
            while (!(dst & 0x88)) {
                int capSq = dst;
                if (pceType == 2 && dst == ep) capSq ^= 16;
                int capPce = board[capSq];                
                if (capPce & side) break;
                if (ep > 0 && board[ep] && ((dst-ep)<2) && ((ep-dst)<2)) return 0;
                if (pceType == 2 && !(dir&7)!=!capPce) break;                
                if ((capPce & 7) == 1) return 0;
                
                // Make move
                int oldCastle = castle; int oldEp = ep;
                ep = -1; castle &= board[src + 8]; castle &= board[dst + 8];
                board[capSq] = 0; board[src] = 0; board[dst] = pce;
                
                /*if (pceType == 1 && ((src == 116) || (src == 4))) {
                    switch(dst) {
                        case 118: board[117] = 13; board[119] = 0; break;
                        case 114: board[115] = 13; board[112] = 0; break;
                        case 6: board[5] = 21; board[7] = 0; break;
                        case 2: board[3] = 21; board[0] = 0; break;
                    }
                }*/
                
                if (pceType == 1 && abs(src-dst) == 2) {
                    int rookSrc = dst > src ? src + 3 : src - 4;
                    int rookDst = dst > src ? src + 1 : src - 1;
                    board[rookDst] = board[rookSrc];
                    board[rookSrc] = 0;
                }
                
                
                if (pceType == 2 && ((dst >> 4) == (side == 8 ? 0 : 7))) {
                    board[dst] = ((uProm > 0) ? uProm : 6) | side;
                    for (int p = 6; p > 2; p--)
                        if (mList) mList->moves[mList->count++] = (Move) {src, dst, p};
                } else if (mList) mList->moves[mList->count++] = (Move) {src, dst, 0};
                if (pceType == 2) {
                    if (((src >> 4) == ((side == 8) ? 6 : 1)) &&
                       ((dst >> 4) == ((side == 8) ? 4 : 3))) ep = dst ^ 16;   
                } else if (pceType == 1) {
                    if (src == 116) {
                        if (dst == 118) ep = 117;
                        if (dst == 114) ep = 115;
                    } else if (src == 4) {
                        if (dst == 6) ep = 5;
                        if (dst == 2) ep = 3;
                    }
                }

                // Leave move on board
                if (src == uSrc && dst == uDst) { side = 24 - side; return -1; }
                
                // Take back
                castle = oldCastle; ep = oldEp;
                board[dst] = 0; board[src] = pce; board[capSq] = capPce;
                
                /*if (pceType == 1 && ((src == 116) || (src == 4))) {
                    switch(dst) {
                        case 118: board[119] = 13; board[117] = 0; break;
                        case 114: board[112] = 13; board[115] = 0; break;
                        case 6: board[7] = 21; board[5] = 0; break;
                        case 2: board[0] = 21; board[3] = 0; break;
                    }
                }*/
                
                if (pceType == 1 && abs(src-dst) == 2) {
                    int rookSrc = dst > src ? src + 3 : src - 4;
                    int rookDst = dst > src ? src + 1 : src - 1;
                    board[rookSrc] = board[rookDst];
                    board[rookDst] = 0;
                }
                
                // Generate double pawn push
                if (pceType == 2) {
                    if ((src >> 4) != ((side == 8) ? 6 : 1)) break;
                    if ((dst >> 4) != ((side == 8) ? 5 : 2)) break;
                }
                
                // Generate castling
                else if (pceType == 1) {
                    if ((dir != 1) && (dir != -1)) break;
                    if (dir == 1) {
                        if (board[src + 2]) break;
                        if (side == 8 && !(castle & 1)) break;
                        if (side == 16 && !(castle & 4)) break;
                    } if (dir == -1) {
                        if (board[src - 2]) break;
                        if (board[src - 3]) break;
                        if (side == 8 && !(castle & 2)) break;
                        if (side == 16 && !(castle & 8)) break;
                    } if (src != ((side == 8) ? 116: 4)) break;
                    if (abs(src-dst) > 1) break;
                }
                
                if (capPce & (24 - side)) break;
                if (!(pceType & 4) && pceType != 2 && pceType != 1) break;
                dst += dir;
            }
        }
    } return 1;
}
        
void print() {
  for (int row = 0; row < 8; row++) {
      for (int col = 0; col < 8; col++) {
          int sq = row * 16 + col;
          if (sq & 0x88) continue;
          printf("%c ", ".kpnbrq--KPNBRQ"[board[sq]&15]);
      } printf("\n");
  } printf("\nnodes %d\n", nodes);
}

void perft(int depth) {
    if (!depth) { nodes++; return; }
    MList mList; engine(&mList, -1, -1, -1);
    for (int i = 0; i < mList.count; i++) {
        int oldBoard[128]; int oldSide = side, oldEp = ep, oldCastle = castle;
        for (int sq = 0; sq < 128; sq++) oldBoard[sq] = board[sq];
        Move move = mList.moves[i]; engine(0, move.src, move.dst, move.prom);
        //print(); getchar();
        if (!engine(0, -1, -1, -1)) {
            for (int sq = 0; sq < 128; sq++) board[sq] = oldBoard[sq];
            side = oldSide, ep = oldEp, castle = oldCastle;
            continue;
        } perft(depth - 1);
        for (int sq = 0; sq < 128; sq++) board[sq] = oldBoard[sq];
        side = oldSide, ep = oldEp, castle = oldCastle;
        //print(); getchar();
    }
}

int main() {
    #ifndef KIWIPETE
    int i = 8; while (i--) {
        int white[] = {13, 11, 12, 14, 9, 12, 11, 13};
        board[i] = (board[i+112] = white[i])+8;
        board[i+16] = 18; board[i+32] = 0; board[i+48] = 0; board[i+64] = 0;
        board[i+80] = 0; board[i+96] = 10;
    } board[8] = 7; board[12] = 3; board[15] = 11;
    board[120] = 13; board[124] = 12; board[127] = 14;
    #endif

    perft(4);
    print();  
    return 0;
}