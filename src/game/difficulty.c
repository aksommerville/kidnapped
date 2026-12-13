/* difficulty.c
 * All the configuration for the 5 difficulty levels should live here, if possible.
 */

#include "kidnapped.h"

// I guess a table is more legible than spreading the logic over all these accessor functions.
// Wish I'd thought of that fifteen minutes ago.
const struct difprops {
  int suspectc,extrac,colc,rowc;
  int password,signs,elsewhere;
  int bribec,abroadc,quantumc,nunc;
} difpropsv[]={
  // susc xtra w h pswd sign else brib abrd qntm nun
  {     8,   3,2,2,   0,   0,   0,   0,   0,   0,  0},
  {    10,   2,3,2,   0,   1,   0,   1,   0,   0,  1},
  {    12,   1,3,3,   1,   1,   1,   2,   1,   1,  2},
  {    16,   0,4,3,   1,   1,   1,   3,   2,   3,  2},
  {    20,   0,4,3,   1,   0,   1,   5,   5,   5,  3},
};

#define SANE { if (dif<0) dif=0; else if (dif>4) dif=4; }

int difficulty_suspectc(int dif) { SANE return difpropsv[dif].suspectc; }
int difficulty_extra_clues(int dif) { SANE return difpropsv[dif].extrac; }
int difficulty_can_use_password_troll(int dif) { SANE return difpropsv[dif].password; }
int difficulty_can_use_signs(int dif) { SANE return difpropsv[dif].signs; }
int difficulty_bribec(int dif) { SANE return difpropsv[dif].bribec; }
int difficulty_abroadc(int dif) { SANE return difpropsv[dif].abroadc; }
int difficulty_quantumc(int dif) { SANE return difpropsv[dif].quantumc; }
int difficulty_can_use_elsewhere(int dif) { SANE return difpropsv[dif].elsewhere; }
int difficulty_nunc(int dif) { SANE return difpropsv[dif].nunc; }
int difficulty_can_use_extra_entangle_hint(int dif) { return (dif<=2); }

int difficulty_can_use_gags(int dif) {
  SANE
  const struct difprops *p=difpropsv+dif;
  return (p->elsewhere||p->bribec||p->abroadc||p->quantumc||p->nunc)?1:0;
}

void difficulty_world_size(int *colc,int *rowc,int dif) {
  SANE
  *colc=difpropsv[dif].colc;
  *rowc=difpropsv[dif].rowc;
}

int difficulty_get_abroadish_positions(int *dstv,int dsta,int dif) {
  SANE
  int dstc=0;
  #define APPEND(p) { if (dstc<dsta) dstv[dstc++]=(p); }
  APPEND(0) // Leftmost position is always in play. (tho Abroadish itself only starts at 2 peppers)
  if (dif>=3) {
    APPEND(3) // Rightmost is also not crazy.
    if (dif>=4) { // When the peppers burn, we use inner positions too.
      APPEND(1)
      APPEND(2)
      APPEND(4)
      APPEND(5)
    }
  }
  #undef APPEND
  return dstc;
}
