#ifndef POSICIO_H
#define POSICIO_H

#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>

#define contar_bits __builtin_popcountll
#define lsb __builtin_ctzll


typedef uint64_t U64;
typedef uint32_t U32;
typedef uint16_t U16;
typedef uint8_t  U8;

typedef enum {_P,_C,_A,_T,_D,_R, _p,_c,_a,_t,_d,_r, _res} Tipus_peces;
typedef enum {BLANC, NEGRE} Torn;

#define COLOR_TIPUS(tip) ((tip) > _R)
#define C_NULA 128

#define INFO_COLOR 1
#define INFO_ENPASSANT 126
#define INFO_DRETS_ENROC 1920

#define IEBD 128
#define IEBR 256
#define IEBA 384
#define IEND 512
#define IENR 1024
#define IENA 1536


#define POSICIO_INICIAL "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

typedef struct {
	
  U8  tauler[64];
  U64 peces[12];
	
  // les caselles ocupades
  U64 ocupades[2];      // per cada color
  U64 totes;            // totes

  U64 hash;
  
  // primer bit el color
  // seguents 6 bits casella enpassant
  // següents 4 drets enroc
  // següents 6 casella destí de l'últim moviment
  U32 info;
	
  //	int material; // només contar el material
} Posicio;


// zobrist
extern U64 claus_color;
extern U64 claus_peces[12][64];
extern U64 claus_enpassant[64];
extern U64 claus_enrrocs[16];

extern char caracter_peca[];
extern unsigned char_peces[];


void imprimir_posicio(Posicio *p);
void llegir_fen(Posicio *p, char *clau);

void casella_cordenades(unsigned a);
void imprimir_bitboard(U64 a);
void inicalitzar_claus();
U64 rand64(void);

#endif
