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

//#define KIWIPETE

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
    int src, pce, pceType, dir, i, dst, capSq, capPce,
    oldCastle, oldEp, rookSrc, rookDst, prom, p;
    src = -1; while (++src < 120) {
        pce = board[src];
        if (!(pce & side) || (src & 0x88)) continue;
        pceType = pce & 7;
        for (i = 0; i < 8; i++) {
            dir =  offsets[pceType][i];
            if (!dir) break;
            if (pce == 10) dir *= -1;
            dst = src + dir;
            while (!(dst & 0x88)) {
                capSq = dst;
                if (pceType == 2 && dst == ep) capSq ^= 16;
                capPce = board[capSq];                
                if (capPce & side) break;
                if (ep > 0 && board[ep] && ((dst-ep)<2) && ((ep-dst)<2)) return 0;
                if (pceType == 2 && !(dir&7)!=!capPce) break;                
                if ((capPce & 7) == 1) return 0;
                oldCastle = castle; oldEp = ep;
                ep = -1; castle &= board[src + 8]; castle &= board[dst + 8];
                board[capSq] = 0; board[src] = 0; board[dst] = pce;
                rookSrc = -1;
                if (pceType == 1 && ((src-dst) == 2 || (dst - src) == 2)) {
                    rookSrc = dst > src ? src + 3 : src - 4;
                    rookDst = dst > src ? src + 1 : src - 1;    
                    board[rookDst] = board[rookSrc];
                    board[rookSrc] = 0;
                } prom = pceType == 2 && (dst >> 4) == (side == 8 ? 0 : 7);
                if (prom) board[dst] = (uProm > 0 ? uProm : 6) | side;
                if (mList) {
                    if (prom) for (p = 6; p > 2; p--)
                        mList->moves[mList->count++] = (Move) {src, dst, p};
                    else mList->moves[mList->count++] = (Move) {src, dst, 0};
                } if (pceType == 2 &&
                  (src >> 4) == (side == 8 ? 6 : 1) && (dst >> 4) == ((src >> 4) ^ 2)) ep = dst ^ 16;
                else if (pceType == 1 && ((src-dst) == 2 || (dst - src) == 2)) ep = dst + (dst > src ? -1 : 1);
                if (src == uSrc && dst == uDst) { side = 24 - side; return -1; }
                castle = oldCastle; ep = oldEp;
                board[dst] = 0; board[src] = pce; board[capSq] = capPce;
                if (rookSrc >= 0) {
                    board[rookSrc] = board[rookDst];
                    board[rookDst] = 0;
                } if (pceType == 2 &&
                ((src >> 4) != (side == 8 ? 6 : 1) || (dst >> 4) != ((src >> 4) ^ 3))) break;
                else if (pceType == 1) {
                    if ((dir != 1 && dir != -1) || src != (side == 8 ? 116 : 4) || ((src-dst) > 1 || (dst-src) > 1) ||
                        board[src+dir*2] || (dir < 0 && board[src-3]) ||
                        !(castle & ((dir < 0 ? 2 : 1) << (side == 8 ? 0 : 2)))) break;
                } if (capPce & (24 - side)) break;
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
    for (int i = 0; i < 128; i++) board[i] = 15;
    int i = 8; while (i--) {
        int white[] = {13, 11, 12, 14, 9, 12, 11, 13};
        board[i] = (board[i+112] = white[i])+8;
        board[i+16] = 18; board[i+32] = 0; board[i+48] = 0; board[i+64] = 0;
        board[i+80] = 0; board[i+96] = 10;
    } board[8] = 7; board[12] = 3; board[15] = 11;
    board[120] = 13; board[124] = 12; board[127] = 14;
    #endif

    perft(6);
    print();  
    return 0;
}
