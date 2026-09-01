#ifndef GEN_MOVS_H
#define GEN_MOVS_H

#include "posicio.h"
#include "fer_desfer.h"

#define LL_MIDA 256

typedef struct {
  unsigned mida;
	
  Moviment llista[LL_MIDA];
} llista_movs;

void gen_ll_movs(Posicio *p, llista_movs *ll);
void imprimir_llista_movs(llista_movs *ll);

#endif
