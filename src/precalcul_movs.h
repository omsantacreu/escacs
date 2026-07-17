#ifndef PRECALCUL_MOVS_H
#define PRECALCUL_MOVS_H

#include "posicio.h"

extern U64 Caball_movs[64];

extern U64 Rei_movs[64];
extern U64 En_mitg[64][64];

extern U64 TaulaAtacs[107648];
extern int TorreBits[64];
extern int AlfilBits[64];

typedef struct {
	U64 *aptr;
	U64 mascara;
	U64 magic;
} SMagic;

extern SMagic mAlfilT[64];
extern SMagic mTorreT[64];


void inicialitzar_moviments();
U64 bit_movs_peca(Tipus_peces peca, U64 ocupades, unsigned casella);


#define FILA_4		0x00000000FF000000ULL
#define FILA_5		0x000000FF00000000ULL
#define FILA_1i8	0xFF000000000000FFULL
#define NOT_A_COL	0xFEFEFEFEFEFEFEFEULL
#define NOT_H_COL	0x7F7F7F7F7F7F7F7FULL
#define NOT_HG_COL	0x3F3F3F3F3F3F3F3FULL
#define NOT_AB_COL	0xFCFCFCFCFCFCFCFCULL

#define ATACS_PEO_ESQ(color, peces)            \
    ((color) ? ((peces) >> 7) & NOT_A_COL      \
             : ((peces) << 7) & NOT_H_COL)

#define ATACS_PEO_DRT(color, peces)            \
    ((color) ? ((peces) >> 9) & NOT_H_COL      \
             : ((peces) << 9) & NOT_A_COL)

#define DOBLE_AVENCOS(color, peces, buides)             \
    buides &                                            \
    (color ? (FILA_5 & (peces >> 16) & (buides >> 8))   \
	       : (FILA_4 & (peces << 16) & (buides << 8)))

#define moviment_alfil(pos, a)            \
({  U64 *occ = mAlfilT[pos].aptr;         \
    U64 obstacles = a;                    \
    obstacles  &= mAlfilT[pos].mascara;   \
    obstacles  *= mAlfilT[pos].magic;     \
    obstacles >>= AlfilBits[pos];         \
    occ[obstacles];                       \
})

#define moviment_torre(pos, a)            \
({  U64 *occ = mTorreT[pos].aptr;         \
    U64 obstacles = a;                    \
    obstacles  &= mTorreT[pos].mascara;   \
    obstacles  *= mTorreT[pos].magic;     \
    obstacles >>= TorreBits[pos];         \
    occ[obstacles];                       \
})

#define moviment_rei(pos)                 \
    Rei_movs[pos];

#define moviment_caball(pos)              \
    Caball_movs[pos];

#define moviment_dama(pos, obstacles)     \
    moviment_alfil(pos, obstacles) |      \
    moviment_torre(pos, obstacles);

#endif
