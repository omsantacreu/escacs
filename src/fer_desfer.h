#ifndef FER_DESFER_H
#define FER_DESFER_H

#include "posicio.h"

/*
 * primers  6 bits: casella origen
 * següents 6 bits: casella destí
 * seguents 4 bits:
 *     la info seguent
 */
#define MOV_C_ORIG(mov) ((mov)&63)
#define MOV_C_DEST(mov) (((mov)>>6)&63)

#define MOV_CORONAR_C 0b0001000000000000
#define MOV_CORONAR_A 0b0010000000000000
#define MOV_CORONAR_T 0b0011000000000000
#define MOV_CORONAR_D 0b0100000000000000
#define MOV_ENRROC_BR 0b0101000000000000
#define MOV_ENRROC_BD 0b0110000000000000
#define MOV_ENRROC_NR 0b0111000000000000
#define MOV_ENRROC_ND 0b1000000000000000
#define MOV_CAPTURA_P 0b1001000000000000
#define MOV_DOBLE_PAS 0b1010000000000000

#define CDI_CORONAR_C 1
#define CDI_CORONAR_A 2
#define CDI_CORONAR_T 3
#define CDI_CORONAR_D 4
#define CDI_ENRROC_BR 5
#define CDI_ENRROC_BD 6
#define CDI_ENRROC_NR 7
#define CDI_ENRROC_ND 8
#define CDI_CAPTURA_P 9
#define CDI_DOBLE_PAS 10

typedef U16 Moviment;


typedef struct {
  U64 exepas;
  unsigned P_matada;
  U32 inf;
} Info;


void fer_mov  (Posicio *p, Moviment jugada, Info *g);
void dfer_mov (Posicio *p, Moviment jugada, Info *g);


#endif
