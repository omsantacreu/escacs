#include "gen_movs.h"
#include "precalcul_movs.h"
#include <string.h>

void imprimir_llista_movs(llista_movs *ll) {

  for (unsigned i = 0; i < ll->mida; ++i) {
    casella_cordenades(ll->llista[i]&63);
    casella_cordenades((ll->llista[i]>>6)&63);
    printf(" ");
  }

  printf("\n");
}

static U64 casellesAtacades(Posicio *p, unsigned *c_atacant) {

  _Bool col = p->info&1;
  U64 pos_rei = p->peces[col ? _r : _R];
  U64 ocupades = p->totes ^ pos_rei; // ATENCIÓ   aquí em vaig equivocar

  unsigned peca_i = col ? _C : _c;
  unsigned peca_f = col ? _R : _r;

  U64 atacs = 0ULL;

  _Bool escac = false;
  for (; peca_i <= peca_f; ++peca_i) {

    U64 peces = p->peces[peca_i];
    while (peces) {

      unsigned casella_p = lsb(peces);
      U64 atacs_peca = bit_movs_peca(peca_i, ocupades, casella_p);

      atacs |= atacs_peca;

      if (atacs_peca & pos_rei) {
	*c_atacant = escac ? C_NULA : casella_p;
	p->info &= ~126;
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
      if ((p->info>>1) & 63 != *c_atacant + (col ? 8 : -8))
        p->info &= ~126;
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

static U64 pClv (Posicio *p, U8 clvr[64], unsigned cR) {

  unsigned d = (p->info&1) ? _D : _d;
  U64 k, x, clv = 0ULL;

  // posibles clavadores
  k  = (p->peces[d-2] | p->peces[d]) & (mAlfilT[cR].aptr)[0];
  k |= (p->peces[d-1] | p->peces[d]) & (mTorreT[cR].aptr)[0];

  for (; k; k &= k-1) {
    d = lsb(k);
    x = p->totes & En_mitg[cR][d];
    if (contar_bits(x) != 2) continue;
    x &= ~k;
    clv |= x;
    clvr[lsb(x)] = d;
  }

  return clv;
}


static void posarMovsPeonsNoClavats (llista_movs *ll,
				     U64 movs,
				     unsigned direc,
				     U16 mascara) {
  
  // no coronacions
  U64 moviments = movs & ~FILA_1i8;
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

static void posarMovsPeonsClavats (llista_movs *ll,
				   U64 m,
				   unsigned direc,
				   U16 mascara,
				   U8 clvr[64],
				   unsigned cR) {

  U64 movs = m;

  // CLAVATS
  // no coronacions
  m = movs & ~FILA_1i8;
  while (m) {
    unsigned
      cD = lsb(m),
      cO = cD+direc;

    if (En_mitg[cR][clvr[cO]] & (1ULL << cD))
      ll->llista[ll->mida++] = cO | (cD << 6) | mascara;

    m &= m - 1;
  }

  // coronacions
  m = movs & FILA_1i8;
  while (m) {
    unsigned
      cD = lsb(m),
      cO = cD+direc;

    if (En_mitg[cR][clvr[cO]] & (1ULL << cD)) {
      ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_C;
      ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_A;
      ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_T;
      ll->llista[ll->mida++] = cO | (cD << 6) | MOV_CORONAR_D;
    }

    m &= m-1;
  }
}

static void genMovsPeons(Posicio *p, llista_movs *ll, U64 pEscac, U64 peces, U64 exepas) {

  _Bool col = p->info & 1;
  unsigned C_enpassant = (p->info >> 1) & 63;

  U64 ocup_altr_col = C_enpassant ? 1ULL << C_enpassant : 0ULL;
  pEscac |= ocup_altr_col;
  ocup_altr_col |= p->ocupades[!col];

  U64 buides = ~p->totes;
  U16 mascara  = 0;
  U64 m;
  int direc;

  direc = col ? 8 : -8;
  m = pEscac & buides & (col ? (peces >> 8) : (peces << 8));
  posarMovsPeonsNoClavats(ll, m, direc, mascara);

  m = pEscac & ocup_altr_col & ATACS_PEO_ESQ(col, peces);
  direc  = col ? 7 : -7;
  mascara = MOV_CAPTURA_P;
  posarMovsPeonsNoClavats(ll, m, direc, mascara);

  m = pEscac & ocup_altr_col & ATACS_PEO_DRT(col, peces);
  direc = col ? 9 : -9;
  posarMovsPeonsNoClavats(ll, m, direc, mascara);

  direc = col ? 16 : -16;
  m = pEscac & DOBLE_AVENCOS(col, peces, buides);
  mascara = MOV_DOBLE_PAS;
//  posarMovsPeonsNoClavats(ll, m, direc, mascara);
  posarMovsPeonsNoClavats(ll, m & ~exepas, direc, mascara);
// imprimir_bitboard(p->exepas);
  if (m & exepas) {
    mascara = 0;
    posarMovsPeonsNoClavats(ll, m & exepas, direc, mascara);
  }
}

static void genMovsPeonsC (Posicio *p,
			   llista_movs *ll,
			   U64 pEscac, // caselles que paren l'escac
			   U64 peces,  // peons clavats
			   U64 exepas,
			   U8 clvr[64],
			   unsigned cR) {

  _Bool col = p->info & 1;
  unsigned C_enpassant = (p->info >> 1) & 63;

  U64 ocup_altr_col = C_enpassant ? 1ULL << C_enpassant : 0ULL;
  pEscac |= ocup_altr_col;
  ocup_altr_col |= p->ocupades[!col];
  
  U64 buides = ~p->totes;
  U64 m;
  U16 mascara  = 0;
  int direc;

  direc = col ? 8 : -8;
  m = pEscac & buides & (col ? (peces >> 8) : (peces << 8));
  posarMovsPeonsClavats(ll, m, direc, mascara, clvr, cR);

  direc  = col ? 7 : -7;
  m = pEscac & ocup_altr_col & ATACS_PEO_ESQ(col, peces);
  mascara = MOV_CAPTURA_P;
  posarMovsPeonsClavats(ll, m, direc, mascara, clvr, cR);

  direc = col ? 9 : -9;
  m = pEscac & ocup_altr_col & ATACS_PEO_DRT(col, peces);
  posarMovsPeonsClavats(ll, m, direc, mascara, clvr, cR);

  direc = col ? 16 : -16;
  m = pEscac & DOBLE_AVENCOS(col, peces, buides);
  mascara = MOV_DOBLE_PAS;
//  posarMovsPeonsClavats(ll, m, direc, mascara, clvr, cR);
  posarMovsPeonsClavats(ll, m & ~exepas, direc, mascara, clvr, cR);
  if (m & exepas){
    mascara = 0;
    posarMovsPeonsClavats(ll, m & exepas, direc, mascara, clvr, cR);
  }
}


static void genMovsNP (Posicio * p,
		       llista_movs *ll,
		       U64 pEscac,
		       U64 clv,
		       U8 clvr[64],
		       unsigned cR) {

  unsigned peca_i = (p->info&1) ? _c : _C;
  unsigned peca_f = (p->info&1) ? _r : _R;

  U64 c_posibles = ~p->ocupades[p->info&1] & pEscac;

  for (; peca_i < peca_f; ++peca_i) {
    
    U64 peces = p->peces[peca_i] & ~clv;
    while (peces) {

      unsigned cO = lsb(peces);
      peces &= peces - 1;

      U64 m = bit_movs_peca(peca_i, p->totes, cO) & c_posibles;
      while (m) {
	ll->llista[ll->mida++] = cO | (lsb(m) << 6);
	m &= m - 1;
      }
    }

    peces = p->peces[peca_i] & clv;
    
    while (peces) {

      unsigned cO = lsb(peces);
      peces &= peces - 1;

      U64 m = bit_movs_peca(peca_i, p->totes, cO)
	& c_posibles
	& En_mitg[cR][clvr[cO]];

      while (m) {
	ll->llista[ll->mida++] = cO | (lsb(m) << 6);
	m &= m - 1;
      }
    }
  }
}


static void genMovsRei(Posicio *p, llista_movs *ll, U64 atacades, U64 p_rei) {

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
    if ((p->info & IEND) && (0x0C00000000000000ULL & atacades) == 0x0C00000000000000ULL && ((1ULL << 57) & ~p->totes))
      ll->llista[ll->mida++] = 60 | (58 << 6) | MOV_ENRROC_ND;
  } else { // blanques
    if ((p->info & IEBR) && (0x60ULL & atacades) == 0x60ULL)
      ll->llista[ll->mida++] = 4 | (6 << 6) | MOV_ENRROC_BR;
    if ((p->info & IEBD) && (0xCULL & atacades) == 0xCULL && (2 & ~p->totes))
      ll->llista[ll->mida++] = 4 | (2 << 6) | MOV_ENRROC_BD;
  }
}

U64 ep_estrany(Posicio *p) {
  _Bool col = p->info&1;
  U64 ops = (col ? FILA_5 : FILA_4);
  U64 pRContr = p->peces[col ? _R : _r];
  
  if (!(ops & pRContr))
    return 0ULL;
  
  unsigned cRcontr = lsb(pRContr);
  unsigned d = col ? _d : _D;

  U64 clv = 0ULL;
  U64 k = (p->peces[d-1] | p->peces[d]) & ops;

  for (; k; k &= k-1) {
    d = lsb(k);
    U64 x = p->totes & En_mitg[cRcontr][d];
    if (contar_bits(x) != 2) continue;
    x &= ~k;
    clv |= x;
  }

  return (clv >> 1) | (clv << 1);
}

void gen_ll_movs(Posicio * p, llista_movs *ll) {

  ll->mida = 0;

  unsigned atacant = C_NULA;
  U64 atacades = casellesAtacades(p, &atacant);
  U64 pEscac = 0xFFFFFFFFFFFFFFFFULL; // parar l'escac

  U64 p_rei = p->peces[(p->info&1) ? _r : _R];
  unsigned c_rei = lsb(p_rei);

  if (p_rei & atacades) {

    if (atacant == C_NULA)
      goto calcul_movs_rei;

    pEscac = En_mitg[c_rei][atacant];
  } else gen_enrrocs(p, ll, atacades);

  U8 clvr[64];
  U64 clavades = pClv(p, clvr, c_rei);

  _Bool col = p->info & 1;
  U64 peons = (col ? p->peces[_p] : p->peces[_P]);
  U64 exepas = ep_estrany(p);

  U64 p_clavats = clavades & peons;
  if (p_clavats)
    genMovsPeonsC(p, ll, pEscac, p_clavats, exepas, clvr, c_rei);

  if (peons & ~clavades)
    genMovsPeons (p, ll, pEscac, peons & ~clavades, exepas);

  genMovsNP(p, ll, pEscac, clavades, clvr, c_rei);
  
 calcul_movs_rei:
  genMovsRei(p, ll, atacades, p_rei);
  return;
}
