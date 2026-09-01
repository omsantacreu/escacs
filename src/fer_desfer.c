#include "posicio.h"
#include "fer_desfer.h"

static const U16 act_drets_e[64] = {
  [0 ... 63] = 0xFFFF,
  [60]       = ~IENA,
  [63]       = ~IENR,
  [56]       = ~IEND,
  [4]        = ~IEBA,
  [7]        = ~IEBR,
  [0]        = ~IEBD
};


static void moure_P(Posicio *p, unsigned C_origen, unsigned C_desti) {
	
  U64 mascara = (1ULL << C_origen) | (1ULL << C_desti);
	
  unsigned peca = p->tauler[C_origen];
	
  p->peces[peca] ^= mascara;
  p->ocupades[COLOR_TIPUS(peca)] ^= mascara;
	
  p->tauler[C_origen] = _res;
  p->tauler[C_desti]  = peca;
}


static void matar_P(Posicio *p, unsigned casella, Info *g, U16 inf) {
	
  g->P_matada = p->tauler[casella];
	
  if (g->P_matada < _res) {
    // drets enrroc
    p->info &= act_drets_e[casella];

    p->peces[g->P_matada] ^= 1ULL << casella;
    p->ocupades[COLOR_TIPUS(g->P_matada)] ^= 1ULL << casella;
  } else if (inf == CDI_CAPTURA_P) { // la captura al pas
    unsigned color = (p->info&1);
    unsigned C_m = casella + (color ? 8 : -8);
    unsigned peca = color ? _P : _p;
    p->tauler[C_m] = _res;
    p->peces[peca] ^= 1ULL << C_m;
    p->ocupades[!color] ^= 1ULL << C_m; //
		
  }
}

static void reviure_P(Posicio *p, unsigned casella, Info *g, U16 inf) {
	
  p->tauler[casella] = g->P_matada;
	
  if (g->P_matada < _res) {
    p->peces[g->P_matada]     ^= 1ULL << casella;
    p->ocupades[COLOR_TIPUS(g->P_matada)] ^= 1ULL << casella;
  } else if (inf == CDI_CAPTURA_P) { // la captura al pas
    _Bool color = (p->info&1);
    unsigned C_m = casella + (color ? 8 : -8 );
    unsigned peca = color ? _P : _p;
    p->tauler[C_m] = peca;
    p->peces[peca] ^= 1ULL << C_m;
    p->ocupades[!color] ^= 1ULL << C_m;
  }
}


static const U64 enrocs[4] = {
  (1ULL << 7)  | (1ULL << 5),    // enroc rei blanques
  (1ULL << 0)  | (1ULL << 3),    // enroc dama blanques
  (1ULL << 63) | (1ULL << 61),   // enroc rei negres
  (1ULL << 56) | (1ULL << 59),   // enroc dama negres
};

static const U8 enrocs_c[4][2] = {
  { 7,   5  },
  { 0,   3  },
  { 63,  61 },
  { 56,  59 }
}; // U8 per ficar a la cache si es pot


static void especial_fer(Posicio *p, U16 inf, unsigned C_origen) {
  if (!inf)
    return;

  if (inf <= CDI_CORONAR_D) {
    unsigned peca = p->tauler[C_origen];
    p->peces[peca] ^= 1ULL << C_origen;
    peca += inf;
    p->tauler[C_origen] = peca;
    p->peces[peca] ^= 1ULL << C_origen;
    return;
  }
	
  if (inf <= CDI_ENRROC_ND) {
    inf -= CDI_ENRROC_BR;
    unsigned casella = enrocs_c[inf][0];
    unsigned peca = p->tauler[casella];
		
    p->ocupades[p->info&1] ^= enrocs[inf];
    p->peces[peca] ^= enrocs[inf];
		
    p->tauler[casella] = _res;
    casella = enrocs_c[inf][1];
    p->tauler[casella] = peca;
    return;
  }
}

// això dins de matar_P
static void especial_dfer(Posicio *p, U16 inf, unsigned C_origen) {
  
  if (!inf)
    return;
	
  if (inf <= CDI_CORONAR_D) {
    unsigned peca = p->tauler[C_origen];
    p->peces[peca] ^= 1ULL << C_origen;
    peca -= inf;
    p->tauler[C_origen] = peca;
    p->peces[peca] ^= 1ULL << C_origen; // això pot petar
    return;
  }
	
  if (inf <= CDI_ENRROC_ND) {
    inf -= CDI_ENRROC_BR;
    unsigned casella = enrocs_c[inf][1];
    unsigned peca = p->tauler[casella];
		
    p->ocupades[p->info&1] ^= enrocs[inf];
    p->peces[peca] ^= enrocs[inf];
		
    p->tauler[casella] = _res;
    casella = enrocs_c[inf][0];
    p->tauler[casella] = peca;
    return;
  }
}

void fer_mov(Posicio *p, Moviment jugada, Info *g) {
	
  g->inf = p->info;
	
  unsigned C_origen = MOV_C_ORIG(jugada);
  unsigned C_desti  = MOV_C_DEST(jugada);
	
  jugada >>= 12;
  especial_fer(p, jugada, C_origen);
	
  // drets enrroc
  p->info &= act_drets_e[C_origen];
	
  matar_P(p, C_desti, g, jugada);
	
  // per la captura del pas                  ATENCIÓ
  p->info &= ~126;
  if (jugada == CDI_DOBLE_PAS) {
    // exepció de la captura del pas clavada
		
    // si es fa  potser no
		
    p->info |= C_origen+C_desti;
  }
	
  moure_P(p, C_origen, C_desti);

  p->totes = p->ocupades[0] | p->ocupades[1];
  p->info ^= 1;
}

void dfer_mov(Posicio *p, Moviment jugada, Info *g) {
	
  p->info = g->inf;
	
  unsigned C_origen = MOV_C_ORIG(jugada);
  unsigned C_desti  = MOV_C_DEST(jugada);
	
  moure_P(p, C_desti, C_origen);
	
  jugada >>= 12;
  especial_dfer(p, jugada, C_origen);
	
  reviure_P(p, C_desti, g, jugada);
	
  p->totes = p->ocupades[0] | p->ocupades[1];
}
