#include "posicio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

U64 rand64(void) {
  uint64_t r = 0;
  for (unsigned i = 0; i < 8; i++)
    r = (r << 8) ^ (rand() & 0xFFFF);
  return r;
}

U64 claus_color;
U64 claus_peces[12][64];
U64 claus_enpassant[64];
U64 claus_enrrocs[16];

void inicalitzar_claus(){
  claus_color = rand64();
	
  for (unsigned b = 0; b < 12; ++b)
    for (unsigned a = 0; a < 64; ++a)
      claus_peces[b][a] = rand64();
	
  for (unsigned a = 0; a < 64; ++a)
    claus_enpassant[a] = rand64();
	
  for (unsigned a = 0; a < 16; ++a)
    claus_enrrocs[a] = rand64();
}

void imprimir_bitboard(U64 a){
  for (int i = 7; i >= 0; --i)
    for (int j = 0; j < 8; ++j){
      U64 pos = 1ULL << (i*8 + j);
      printf(j == 7 ? "%B\n" : "%B ", (pos & a) != 0);
    }
}

char caracter_peca[] = "PCATDRpcatdr.";

unsigned char_peces[] = {
  ['P'] = _P, ['N'] = _C, ['B'] = _A, ['R'] = _T, ['Q'] = _D, ['K'] = _R,
  ['p'] = _p, ['n'] = _c, ['b'] = _a, ['r'] = _t, ['q'] = _d, ['k'] = _r
};

void casella_cordenades(unsigned a) {
	
  printf("%c%c", 'a'+(a&7), '1'+((a>>3)&7));
}

unsigned girar(unsigned a) {
	
  return (~a & 7) | (a & 56);
}

void imprimir_posicio(Posicio *p) {
	
  for (int f = 7; f >= 0; --f)
    for (int c = 0; c < 8; ++c)
      printf(c == 7 ? " %c\n" : " %c", caracter_peca[p->tauler[f*8+c]]);
	
  printf("\n");
}

static unsigned char_enroc[] =
  {['K'] = IEBR,
   ['Q'] = IEBD,
   ['k'] = IENR,
   ['q'] = IEND};

void llegir_fen(Posicio *p, char *clau) {
	
  p->info = 0;

  for (unsigned i = 0; i < 64; ++i)
    p->tauler[i] = _res;
	
  for (int casella = 63; *clau && casella >= 0; ++clau) {
		
    if (*clau == ' ' || *clau == '/')
      continue;
		
    if (*clau >= '1' && *clau <= '8') {
			
      casella -= *clau - '0';
      continue;
    }
		
    unsigned pos = girar(casella);
    U8 tipus = char_peces[(unsigned char)*clau];
    p->tauler[pos] = tipus;
    p->peces[tipus] |= 1ULL << pos;
    p->ocupades[COLOR_TIPUS(tipus)] |= 1ULL << pos;
		
    --casella;
  }
	
  p->totes = p->ocupades[0] | p->ocupades[1];
	
  // color
  while (*clau) {
		
    if (*clau == ' ') {clau++; continue;}
    p->info |= *clau == 'b' ? INFO_COLOR : 0;
    clau++;
    break;
  }

  // enroc
  while (*(clau++) == ' ');
  clau--;
  while (*clau) {
		
    if (*clau == ' ' || *clau == '-') break;
    p->info |= char_enroc[(unsigned char)*clau];
    clau++;
  }

  // enpassant
  while (*(clau++) == ' ');
  clau--;
  while (*clau) {
		
    if (*clau == ' ') {clau++; continue;}
    if (*clau == '-') break;
    p->info |= (*clau - 'a') << 1;
    clau++;
    p->info |= (*clau-'1') << 4;
    break;
  }
  return;
}
