#include "gen_movs.h"
#include "precalcul_movs.h"

void imprimir_llista_movs(llista_movs *ll) {

	for (int i = 0; i < ll->mida; ++i) {
		casella_cordenades(ll->llista[i]&63);
		casella_cordenades((ll->llista[i]>>6)&63);
		printf(" ");
	}

	printf("\n");
}

static U64 caselles_atacades(Posicio *p, unsigned *c_atacant) {

	_Bool col = p->info&1;
	U64 pos_rei = p->peces[col ? _r : _R];
	U64 ocupades = p->totes ^ pos_rei; // ATENCIÓ   aquí em vaig equivocar

	int peca_i = col ? _C : _c;
	int peca_f = col ? _R : _r;

	U64 atacs = 0ULL;

	_Bool escac = false;
	for (; peca_i < peca_f; ++peca_i) {

		U64 peces = p->peces[peca_i];
		while (peces) {

			unsigned casella_p = lsb(peces);
			U64 atacs_peca = bit_movs_peca(peca_i, ocupades, casella_p);

			atacs |= atacs_peca;

			if (atacs_peca & pos_rei) {
				*c_atacant = escac ? C_NULA : casella_p;
				escac = true;
			}

			peces &= peces - 1;
		}
	}

	U64 peces = p->peces[col ? _P : _p];
	U64 atacs_peca = ATACS_PEO_ESQ(!col, peces) | ATACS_PEO_DRT(!col, peces);

	if (atacs_peca & pos_rei){

		if (escac)
			*c_atacant = C_NULA;
		else {
			U64
			atacant = ATACS_PEO_ESQ(col, pos_rei) | ATACS_PEO_DRT(col, pos_rei);  // ATENCIÓ
			atacant &= peces;

			*c_atacant = lsb(atacant);
		}
	}

	atacs |= atacs_peca;

	return atacs;
}

/*
  Per les peces clabades fa falta:
    1. bitboard de les peces clabades
    2. array 64 elements. cada element casella de la peca que la clava
*/

// potser incrementalment

static void pClv(Posicio *p, U64 *clv, U8 clvr[64], unsigned cR) {

	unsigned d = (p->info&1) ? _D : _d;
	U64 k, x;

	// posibles clavadores
	k  = (p->peces[d-2] | p->peces[d]) & (mAlfilT[cR].aptr)[0];
	k |= (p->peces[d-1] | p->peces[d]) & (mTorreT[cR].aptr)[0];
	
	for (; k; k &= k-1) {
		d = lsb(k);
		x = p->totes & En_mitg[cR][d];
		if (contar_bits(x) != 2) continue;
		x &= ~k;
		*clv |= x;
		clvr[lsb(x)] = d;
	}
}


static void posar_movs_peons_no_clavats(llista_movs *ll, U64 moviments, U64 llocs_posibles, unsigned direc, U16 mascara) {
	U64 movs = moviments & llocs_posibles;

	// no coronacions
	moviments = movs & ~FILA_1i8;
	while (moviments) {

		unsigned
		cD = lsb(moviments),
		cO = cD+direc;

		ll->llista[ll->mida++] = cO | (cD << 6) | mascara;

		moviments &= moviments - 1;
	}

	// coronacions
	moviments = movs & FILA_1i8;
	while (moviments) {

		unsigned
		cD = lsb(moviments),
		cO = cD+direc;

		ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_C;
		ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_A;
		ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_T;
		ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_D;

		moviments &= moviments - 1;
	}
}

static void posar_movs_peons_clavats (llista_movs *ll,
                                      U64 m,
                                      unsigned direc,
                                      U16 mascara,
                                      U8 clvr[64],
                                      U64 posibles[64]) {

	U64 movs = m;

	// no coronacions
	m = movs & ~FILA_1i8;
	while (m) {
		unsigned
		cD = lsb(m),
		cO = cD+direc;

		if (posibles[clvr[cO]] & (1ULL << cD))
			ll->llista[ll->mida++] = cO | (cD << 6) | mascara;

		m &= m - 1;
	}

	// coronacions
	m = movs & FILA_1i8;
	while (m) {
		unsigned
		cD = lsb(m),
		cO = cD+direc;

		if (posibles[clvr[cO]] & (1ULL << cD)) {
			ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_C;
			ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_A;
			ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_T;
			ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_D;
		}

		m &= m-1;
	}
}

static void gen_movs_peons(Posicio *p, llista_movs *ll, U64 llocs_posibles, U64 peces) {

	_Bool col = p->info & 1;
	unsigned C_enpassant = (p->info >> 1) & 63;

	U64 ocup_altr_col = p->ocupades[!col] | (C_enpassant ? 1ULL << C_enpassant : 0ULL);
	U64 buides = ~p->totes;
	U16 mascara  = 0;
	U64 m;
	int direc;

	direc = col ? 8 : -8;
	m = buides & (col ? (peces >> 8) : (peces << 8));
	posar_movs_peons_no_clavats(ll, m, llocs_posibles, direc, mascara);

	m = ocup_altr_col & ATACS_PEO_ESQ(col, peces);
	direc  = col ? 7 : -7;
	mascara = MOV_CAPTURA_P;
	posar_movs_peons_no_clavats(ll, m, llocs_posibles, direc, mascara);

	m = ocup_altr_col & ATACS_PEO_DRT(col, peces);
	direc = col ? 9 : -9;
	posar_movs_peons_no_clavats(ll, m, llocs_posibles, direc, mascara);

	direc = col ? 16 : -16;
	m = DOBLE_AVENCOS(col, peces, buides);
	mascara = MOV_DOBLE_PAS;
	posar_movs_peons_no_clavats(ll, m, llocs_posibles, direc, mascara);
}

static void gen_movs_peons_c(Posicio *p,
                             llista_movs *ll,
                             U64 pEscac, // caselles que paren l'escac
                             U64 peces,  // peons clavats
                             U8 clvr[64],
                             U64 posibles[64]) {

	_Bool col = p->info & 1;
	unsigned C_enpassant = (p->info >> 1) & 63;

	U64 ocup_altr_col = p->ocupades[!col] | (C_enpassant ? 1ULL << C_enpassant : 0ULL);
	U64 buides = ~p->totes;
	U64 m;
	U16 mascara  = 0;
	int direc;

	direc = col ? 8 : -8;
	m = pEscac & buides & (col ? (peces >> 8) : (peces << 8));
	posar_movs_peons_clavats(ll, m, direc, mascara, clvr, posibles);

	direc  = col ? 7 : -7;
	m = pEscac & ocup_altr_col & ATACS_PEO_ESQ(col, peces);
	mascara = MOV_CAPTURA_P;
	posar_movs_peons_clavats(ll, m, direc, mascara, clvr, posibles);

	direc = col ? 9 : -9;
	m = pEscac & ocup_altr_col & ATACS_PEO_DRT(col, peces);
	posar_movs_peons_clavats(ll, m, direc, mascara, clvr, posibles);

	direc = col ? 16 : -16;
	m = pEscac & DOBLE_AVENCOS(col, peces, buides);
	mascara = MOV_DOBLE_PAS;
	posar_movs_peons_clavats(ll, m, direc, mascara, clvr, posibles);
}

static void gen_movs_no_peons(Posicio * p, llista_movs *ll, U64 llocs_posibles, U64 peces_no_clavades) {

	int peca_i = (p->info&1) ? _c : _C;
	int peca_f = (p->info&1) ? _r : _R;

	U64 c_posibles = ~p->ocupades[p->info&1] & llocs_posibles;

	for (; peca_i < peca_f; ++peca_i) {

		U64 peces = p->peces[peca_i] & peces_no_clavades;
		while (peces) {

			unsigned cO = lsb(peces);
			peces &= peces - 1;

			U64 m = bit_movs_peca(peca_i, p->totes, cO) & c_posibles;
			while (m) {
				ll->llista[ll->mida++] = cO | (lsb(m) << 6);
				m &= m - 1;
			}
		}
	}
}

static void gen_movs_no_peons_c(Posicio * p, llista_movs *ll, U64 llocs_posibles, U64 peces_clavades, U8 clvr[64], U64 posibles[64]) {

	int peca_i = (p->info&1) ? _a : _A;  // ATENCIÓ.  el cavall clavat mai es pot moure
	int peca_f = (p->info&1) ? _r : _R;

	U64 c_posibles = ~p->ocupades[p->info&1] & llocs_posibles;

	for (; peca_i < peca_f; ++peca_i) {

		U64 peces = p->peces[peca_i] & peces_clavades;
		while (peces) {

			unsigned casella_o = lsb(peces);
			peces &= peces - 1;

			U64 m = bit_movs_peca(peca_i, p->totes, casella_o)
			      & c_posibles
			      & posibles[clvr[casella_o]];

			while (m) {
				ll->llista[ll->mida++] = casella_o | (lsb(m) << 6);
				m &= m - 1;
			}
		}
	}
}


static void gen_movs_rei(Posicio *p, llista_movs *ll, U64 atacades, U64 p_rei) {

	unsigned c_rei = lsb(p_rei);
	U64 m = Rei_movs[c_rei] & ~atacades & ~p->ocupades[p->info&1];

	while (m) {
		ll->llista[ll->mida++] = c_rei | (lsb(m) << 6);
		m &= m - 1;
	}
}


static void gen_enrrocs(Posicio *p, llista_movs *ll, U64 atacades) {
	
	atacades = ~atacades & ~p->totes;
	if (p->info&INFO_COLOR) { // negres
		if ((p->info & IENR) && (0x6000000000000000ULL & atacades) == 0x6000000000000000ULL)
			ll->llista[ll->mida++] = 60 | (62 << 6) | MOV_ENRROC_NR;
		if ((p->info & IEND) && (0x0C00000000000000ULL & atacades) == 0x0C00000000000000ULL && ((1ULL << 57)&~p->totes))
			ll->llista[ll->mida++] = 60 | (58 << 6) | MOV_ENRROC_ND;
	} else { // blanques
		if ((p->info & IEBR) && (0x60ULL & atacades) == 0x60ULL)
			ll->llista[ll->mida++] = 4 | (6 << 6) | MOV_ENRROC_BR;
		if ((p->info & IEBD) && (0xCULL & atacades) == 0xCULL && (2 & ~p->totes))
			ll->llista[ll->mida++] = 4 | (2 << 6) | MOV_ENRROC_BD;
	}
}


void gen_ll_movs(Posicio * p, llista_movs *ll) {

	ll->mida = 0;

	unsigned atacant = C_NULA;
	U64 atacades = caselles_atacades(p, &atacant);
	U64 c_parar_escac = 0xFFFFFFFFFFFFFFFFULL;

	U64 p_rei = p->peces[(p->info&1) ? _r : _R];
	unsigned c_rei = lsb(p_rei);

	if (p_rei & atacades) {

		if (atacant == C_NULA)
			goto calcul_movs_rei;

		c_parar_escac = En_mitg[c_rei][atacant];
	} else gen_enrrocs(p, ll, atacades);

	U64 clavades = 0ULL;
	U8 clvr[64];
	pClv(p, &clavades, clvr, c_rei);

	_Bool col = p->info & 1;
	U64 peons = (col ? p->peces[_p] : p->peces[_P]);

	U64 p_clavats = clavades & peons;
	if (p_clavats)
		gen_movs_peons_c(p, ll, c_parar_escac, p_clavats, clvr, En_mitg[c_rei]);

	p_clavats = clavades & ~peons;
	if (p_clavats)
		gen_movs_no_peons_c(p, ll, c_parar_escac, p_clavats, clvr, En_mitg[c_rei]);

	if (peons & ~clavades)
		gen_movs_peons    (p, ll, c_parar_escac, peons & ~clavades);

	gen_movs_no_peons (p, ll, c_parar_escac, ~clavades);

calcul_movs_rei:
	gen_movs_rei(p, ll, atacades, p_rei);
	return;
}
