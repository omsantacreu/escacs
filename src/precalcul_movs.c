#include "posicio.h"
#include "precalcul_movs.h"

U64 Cavall_movs[64];
U64 Rei_movs[64];
U64 Peo_atacs[2][64];
U64 TaulaAtacs[107648];
SMagic mAlfilT[64];
SMagic mTorreT[64];

U64 En_mitg[64][64];

/* ============================= PEÓ ================================ */
static U64 atacs_peo(U64 casella, _Bool color)
{
	U64
	movs  = (color ? NOT_A_COL : NOT_H_COL) & (color ? casella >> 7 : casella << 7);
	movs |= (color ? NOT_H_COL : NOT_A_COL) & (color ? casella >> 9 : casella << 9);
	return movs;
}

/* ============================= REI ================================ */
static U64 moviments_rei(unsigned casella) {
	
  U64 movs = 0ULL, pos = 1ULL << casella;
	
  if ((pos >> 1) & NOT_H_COL) movs |= pos >> 1;
  if ((pos >> 7) & NOT_A_COL) movs |= pos >> 7;
  if (pos >> 8)               movs |= pos >> 8;
  if ((pos >> 9) & NOT_H_COL) movs |= pos >> 9;

  if ((pos << 1) & NOT_A_COL) movs |= pos << 1;
  if ((pos << 7) & NOT_H_COL) movs |= pos << 7;
  if (pos << 8)               movs |= pos << 8;
  if ((pos << 9) & NOT_A_COL) movs |= pos << 9;
	
  return movs;
}

/* ============================= CABALL ============================= */
static U64 moviments_caball(unsigned casella) {
	
  U64 movs = 0ULL, pos = 1ULL << casella;

  if ((pos >> 17) & NOT_H_COL)  movs |= (pos >> 17);
  if ((pos >> 15) & NOT_A_COL)  movs |= (pos >> 15);
  if ((pos >> 10) & NOT_HG_COL) movs |= (pos >> 10);
  if ((pos >> 6)  & NOT_AB_COL) movs |= (pos >> 6);
  if ((pos << 17) & NOT_A_COL)  movs |= (pos << 17);
  if ((pos << 15) & NOT_H_COL)  movs |= (pos << 15);
  if ((pos << 10) & NOT_AB_COL) movs |= (pos << 10);
  if ((pos << 6)  & NOT_HG_COL) movs |= (pos << 6);
	
  return movs;
}


/* ============== PECES LLISCANT (ALFIL I TORRE) ==================== */

static U64 Alfil_no_colisions(unsigned pos) {
  
  U64 movs = 0ULL;
	
  int fila = pos/8, col = pos%8, f, c;
  for (f=fila+1, c=col+1; f<=6 && c<=6; f++, c++)
    movs |= (1ULL << (c + f*8));
  for (f=fila+1, c=col-1; f<=6 && c>=1; f++, c--)
    movs |= (1ULL << (c + f*8));
  for (f=fila-1, c=col+1; f>=1 && c<=6; f--, c++)
    movs |= (1ULL << (c + f*8));
  for (f=fila-1, c=col-1; f>=1 && c>=1; f--, c--)
    movs |= (1ULL << (c + f*8));
	
  return movs;
}

static U64 Torre_no_colisions(unsigned pos) {
	
  U64 movs = 0ULL;
	
  int fila = pos/8, col = pos%8, f, c;
  for (f = fila+1; f <= 6; f++) movs |= 1ULL << (col + f*8);
  for (f = fila-1; f >= 1; f--) movs |= 1ULL << (col + f*8);
  for (c = col+1; c <= 6; c++)  movs |= 1ULL << (c + fila*8);
  for (c = col-1; c >= 1; c--)  movs |= 1ULL << (c + fila*8);
	
  return movs;
}

static U64 Torre_atacs(unsigned pos, U64 obstacles) {
	
  U64 movs = 0ULL;
	
  static const int dirc_f[4] = { 0,  0,  1, -1};
  static const int dirc_c[4] = { 1, -1,  0,  0};
	
  unsigned fila = pos/8, col = pos%8, f, c;
  for (unsigned i = 0; i < 4; ++i) {
    for (f = fila+dirc_f[i], c = col+dirc_c[i];
	 f < 8 && c < 8;
	 f += dirc_f[i], c += dirc_c[i]) {
			
      movs |= (1ULL << (c + f*8));
      if(obstacles & (1ULL << (c + f * 8))) break;
    }
  }
	
  return movs;
}

static U64 Alfil_atacs(unsigned pos, U64 obstacles) {
	
  U64 movs = 0ULL;
	
  static const int dirc_f[4] = { 1, -1,  1, -1};
  static const int dirc_c[4] = { 1, -1, -1,  1};
	
  unsigned fila = pos/8, col = pos%8, f, c;
  for (unsigned i = 0; i < 4; ++i) {
    for (f = fila+dirc_f[i], c = col+dirc_c[i];
	 f < 8 && c < 8;
	 f += dirc_f[i], c += dirc_c[i]) {
			
      movs |= (1ULL << (c + f*8));
      if(obstacles & (1ULL << (c + f * 8))) break;
    }
  }
	
  return movs;
}

/* ========================= PECES EN MITG ========================== */

/*
 * Són les caselles on es pot moure una peca clabada
 * En_mitg[clavadora][rei]
 * 
 * 
 * En_mitg[posicio_rei][clavadora]
 */
static void inicialitzar_en_mitg() {
	
  static const int direcs_files[8] = { 0,  0,  1, -1,  1, -1,  1, -1};
  static const int direcs_cols [8] = { 1, -1,  0,  0,  1, -1, -1,  1};
	
  for (int f1 = 0; f1 < 8; ++f1)
    for (int c1 = 0; c1 < 8; ++c1) {
			
      int casella = f1*8+c1;
      En_mitg[casella][casella] = ~0ULL;
      for (int i = 0; i < 64; i++)
	En_mitg[i][casella] |= 1ULL << casella;
			
      for (int i = 0; i < 8; ++i) {
				
	int C_ant = casella;
	U64 caselles = 0ULL;
				
	for (unsigned f2 = f1 + direcs_files[i], c2 = c1 + direcs_cols[i];
	     f2 < 8 && c2 < 8;
	     f2 += direcs_files[i], c2 += direcs_cols[i]) {
					
	  caselles |= 1ULL << C_ant;
	  C_ant = f2*8+c2;
	  En_mitg[C_ant][casella] = caselles;
	}
      }
    }
}


/* ============================= MAGICS ============================= */
static U64 Index_peca(unsigned index, unsigned bits, U64 m) {
	
  U64 result = 0ULL;
	
  unsigned i, j;
  for(i = 0; i < bits; i++)
    {
      j = lsb(m);
      m &= m-1;
      if(index & (1 << i)) result |= (1ULL << j);
    }
	
  return result;
}



static void inicalitzar_magics(unsigned pos, unsigned num, unsigned alfil) {
	
  for(unsigned i = 0; i < (1U << num); i++) {
		
    U64 obstacles = Index_peca(i, num, 
			       (alfil ? mAlfilT : mTorreT)[pos].mascara);


    unsigned idx = (obstacles *
		    (alfil ? mAlfilT : mTorreT)[pos].magic) >>
      (alfil ? AlfilBits[pos] : TorreBits[pos]);

    ((alfil ? mAlfilT : mTorreT)[pos].aptr)[idx] =
      (alfil ? Alfil_atacs : Torre_atacs)(pos, obstacles);
  }
}


int TorreBits[64] = {
  52, 53, 53, 53, 53, 53, 53, 52,
  53, 54, 54, 54, 54, 54, 54, 53,
  53, 54, 54, 54, 54, 54, 54, 53,
  53, 54, 54, 54, 54, 54, 54, 53,
  53, 54, 54, 54, 54, 54, 54, 53,
  53, 54, 54, 54, 54, 54, 54, 53,
  53, 54, 54, 54, 54, 54, 54, 53,
  52, 53, 53, 53, 53, 53, 53, 52,};


int AlfilBits[64] = {
  58, 59, 59, 59, 59, 59, 59, 58,
  59, 59, 59, 59, 59, 59, 59, 59,
  59, 59, 57, 57, 57, 57, 59, 59,
  59, 59, 57, 55, 55, 57, 59, 59,
  59, 59, 57, 55, 55, 57, 59, 59,
  59, 59, 57, 57, 57, 57, 59, 59,
  59, 59, 59, 59, 59, 59, 59, 59,
  58, 59, 59, 59, 59, 59, 59, 58,};

void inicialitzar_moviments() {
  /*	U64 mem_nec = 0ULL;
	for (int i = 0; i < 64; ++i) {
	mem_nec += 1ULL << (64 - AlfilBits[i]);
	mem_nec += 1ULL << (64 - TorreBits[i]);
	}
	printf("%llu\n", mem_nec);
  */
  U64 Torre_magics[64] = {
    0xa8002c000108020ULL,  0x6c00049b0002001ULL,  0x100200010090040ULL,  0x2480041000800801ULL, 0x280028004000800ULL,  0x900410008040022ULL,  0x280020001001080ULL,  0x2880002041000080ULL,
    0xa000800080400034ULL, 0x4808020004000ULL,    0x2290802004801000ULL, 0x411000d00100020ULL,  0x402800800040080ULL,  0xb000401004208ULL,    0x2409000100040200ULL, 0x1002100004082ULL,
    0x22878001e24000ULL,   0x1090810021004010ULL, 0x801030040200012ULL,  0x500808008001000ULL,  0xa08018014000880ULL,  0x8000808004000200ULL, 0x201008080010200ULL,  0x801020000441091ULL,
    0x800080204005ULL,     0x1040200040100048ULL, 0x120200402082ULL,     0xd14880480100080ULL,  0x12040280080080ULL,   0x100040080020080ULL,  0x9020010080800200ULL, 0x813241200148449ULL,
    0x491604001800080ULL,  0x100401000402001ULL,  0x4820010021001040ULL, 0x400402202000812ULL,  0x209009005000802ULL,  0x810800601800400ULL,  0x4301083214000150ULL, 0x204026458e001401ULL,
    0x40204000808000ULL,   0x8001008040010020ULL, 0x8410820820420010ULL, 0x1003001000090020ULL, 0x804040008008080ULL,  0x12000810020004ULL,   0x1000100200040208ULL, 0x430000a044020001ULL,
    0x280009023410300ULL,  0xe0100040002240ULL,   0x200100401700ULL,     0x2244100408008080ULL, 0x8000400801980ULL,    0x2000810040200ULL,    0x8010100228810400ULL, 0x2000009044210200ULL,
    0x4080008040102101ULL, 0x40002080411d01ULL,   0x2005524060000901ULL, 0x502001008400422ULL,  0x489a000810200402ULL, 0x1004400080a13ULL,    0x4000011008020084ULL, 0x26002114058042ULL};

  U64 Alfil_magics[64] = {
    0x89a1121896040240ULL, 0x2004844802002010ULL, 0x2068080051921000ULL, 0x62880a0220200808ULL, 0x4042004000000ULL,    0x100822020200011ULL,  0xc00444222012000aULL, 0x28808801216001ULL,
    0x400492088408100ULL,  0x201c401040c0084ULL,  0x840800910a0010ULL,   0x82080240060ULL,      0x2000840504006000ULL, 0x30010c4108405004ULL, 0x1008005410080802ULL, 0x8144042209100900ULL,
    0x208081020014400ULL,  0x4800201208ca00ULL,   0xf18140408012008ULL,  0x1004002802102001ULL, 0x841000820080811ULL,  0x40200200a42008ULL,   0x800054042000ULL,     0x88010400410c9000ULL,
    0x520040470104290ULL,  0x1004040051500081ULL, 0x2002081833080021ULL, 0x400c00c010142ULL,    0x941408200c002000ULL, 0x658810000806011ULL,  0x188071040440a00ULL,  0x4800404002011c00ULL,
    0x104442040404200ULL,  0x511080202091021ULL,  0x4022401120400ULL,    0x80c0040400080120ULL, 0x8040010040820802ULL, 0x480810700020090ULL,  0x102008e00040242ULL,  0x809005202050100ULL,
    0x8002024220104080ULL, 0x431008804142000ULL,  0x19001802081400ULL,   0x200014208040080ULL,  0x3308082008200100ULL, 0x41010500040c020ULL,  0x4012020c04210308ULL, 0x208220a202004080ULL,
    0x111040120082000ULL,  0x6803040141280a00ULL, 0x2101004202410000ULL, 0x8200000041108022ULL, 0x21082088000ULL,      0x2410204010040ULL,    0x40100400809000ULL,   0x822088220820214ULL,
    0x40808090012004ULL,   0x910224040218c9ULL,   0x402814422015008ULL,  0x90014004842410ULL,   0x1000042304105ULL,    0x10008830412a00ULL,   0x2520081090008908ULL, 0x40102000a0a60140ULL};

	
	
  inicialitzar_en_mitg();
  U64 mem_nec = 0ULL;
  
  for (int i = 8; i < 56; i++) {
    Peo_atacs[0][i] = atacs_peo(1ULL << i, 0);
    Peo_atacs[1][i] = atacs_peo(1ULL << i, 1);
  }
  
  for (unsigned i = 0; i < 64; i++) {
    mTorreT[i].aptr    = TaulaAtacs + mem_nec;
    mTorreT[i].mascara = Torre_no_colisions(i);
    mTorreT[i].magic   = Torre_magics[i];
    mem_nec += 1ULL << (64 - TorreBits[i]);
		
    mAlfilT[i].aptr    = TaulaAtacs + mem_nec;
    mAlfilT[i].mascara = Alfil_no_colisions(i);
    mAlfilT[i].magic   = Alfil_magics[i];
    mem_nec += 1ULL << (64 - AlfilBits[i]);
		
    Cavall_movs[i] = moviments_caball(i);
    Rei_movs[i] = moviments_rei(i);
    //		Alfil_mascara[i]= Alfil_no_colisions(i);
    //		Torre_mascara[i] = Torre_no_colisions(i); //
  }
  

  // magics
  for (unsigned i = 0; i < 64; i++) {
		
    inicalitzar_magics(i, 64-AlfilBits[i], 1);
    inicalitzar_magics(i, 64-TorreBits[i], 0);
  }
	
  printf("inicialitzat\n");
}

U64 bit_movs_peca(Tipus_peces peca, U64 ocupades, unsigned casella) {
	
  switch (peca) {
    //	case _P: return 0;
  case _C: return moviment_caball(casella);
  case _A: return moviment_alfil(casella, ocupades);
  case _T: return moviment_torre(casella, ocupades);
  case _D: return moviment_dama(casella, ocupades);
  case _R: return moviment_rei(casella);
    //	case _p: return 0;
  case _c: return moviment_caball(casella);
  case _a: return moviment_alfil(casella, ocupades);
  case _t: return moviment_torre(casella, ocupades);
  case _d: return moviment_dama(casella, ocupades);
  case _r: return moviment_rei(casella);
  default: return 0;
  }
}
