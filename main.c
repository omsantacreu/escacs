#include "posicio.h"
#include "fer_desfer.h"
#include "gen_movs.h"
#include "precalcul_movs.h"

#include <stdlib.h>

#include <string.h>

Posicio pos;

U64 perft (int depth) {

	llista_movs ll;
	gen_ll_movs(&pos, &ll);

	if (depth <= 1)
		return ll.mida;

	U64 cont = 0ULL;
	
	Info g;
	for (int i = 0; i < ll.mida; ++i) {
		fer_mov(&pos, ll.llista[i], &g);
		cont += perft(depth-1);
		dfer_mov(&pos, ll.llista[i], &g);
	}

	return cont;
}

U64 cont = 0;

void imprimir_perft(int depth) {
	llista_movs ll;
	gen_ll_movs(&pos, &ll);
	
	Info g;
	for (int i = 0; i < ll.mida; ++i) {
		fer_mov(&pos, ll.llista[i], &g);
		casella_cordenades(ll.llista[i]&63);
		casella_cordenades((ll.llista[i]>>6)&63);
		U64 num = perft(depth-1);
		printf(": %lld\n", num);
	//	printf("\n");
		cont += num;
		dfer_mov(&pos, ll.llista[i], &g);
	}
	
}

int main(int argc, char ** argv) {

	if(argc <= 1) {
		printf("Falten arguments\n");
		return 0;
	}

	inicialitzar_moviments();

	llegir_fen(&pos, POSICIO_INICIAL);
	
//	imprimir_perft(atoi(argv[1]));
	printf("%ld\n", perft (atoi(argv[1])));
/*	imprimir_bitboard((U64)pos.info);
	
	
	// "8/2p5/3p4/KP5r/1R2Pp1k/8/6P1/8 b - e3 0 1"
	
	imprimir_posicio(&pos);
	llista_movs ll;
	gen_ll_movs(&pos, &ll);
	Info g;
	fer_mov(&pos, ll.llista[2], &g);
	imprimir_posicio(&pos);
	imprimir_bitboard(pos.peces[_p]);
	
//	printf("%ld\n", perft (atoi(argv[1])));
	imprimir_perft(atoi(argv[1]));
	
	dfer_mov(&pos, ll.llista[2], &g);
	imprimir_posicio(&pos);
	
//	printf("%d\n", IEBR & pos.info);
	*/
//	

//	imprimir_perft(atoi(argv[1]));
	
	printf("cont: %ld\n", cont);
	return 0;
}
