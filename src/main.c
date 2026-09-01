#include "posicio.h"
#include "fer_desfer.h"
#include "gen_movs.h"
#include "precalcul_movs.h"

#include <stdlib.h>

#include <string.h>

Posicio pos;
U64 perft (unsigned depth) {

  llista_movs ll;
  gen_ll_movs(&pos, &ll);

  if (depth <= 1)
    return ll.mida;

  U64 cont = 0ULL;

  Info g;
  for (unsigned i = 0; i < ll.mida; ++i) {
    fer_mov(&pos, ll.llista[i], &g);
    cont += perft(depth-1);
    dfer_mov(&pos, ll.llista[i], &g);
  }

  return cont;
}

U64 cont = 0;

void imprimir_perft(unsigned depth) {
  llista_movs ll;
  gen_ll_movs(&pos, &ll);

  Info g;
  for (unsigned i = 0; i < ll.mida; ++i) {
    fer_mov(&pos, ll.llista[i], &g);
    casella_cordenades(ll.llista[i]&63);
    casella_cordenades((ll.llista[i]>>6)&63);
    U64 num = perft(depth-1);
    printf(": %lu\n", num);
    //	printf("\n");
    cont += num;
    dfer_mov(&pos, ll.llista[i], &g);
  }
  
}

int main(int argc, char ** argv) {
  if (argc <= 1){
    fprintf(stderr, "Falten arguments\n");
    return 1;
  }  
  inicialitzar_moviments();

  llegir_fen(&pos, POSICIO_INICIAL);
  //llegir_fen(&pos, "8/8/3p4/1Ppr4/1K3p1k/8/4P1P1/1R6 w - c6 0 3");
  imprimir_posicio(&pos);
	
  //  imprimir_perft(atoi(argv[1]));
  printf("cont: %ld\n", perft (atoi(argv[1])));
  return 0;
}
