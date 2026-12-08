/* difficulty.c
 * All the configuration for the 5 difficulty levels should live here, if possible.
 */

#include "kidnapped.h"

// I guess a table is more legible than spreading the logic over all these accessor functions.
// Wish I'd thought of that fifteen minutes ago.
const struct difprops {
  int suspectc,extrac,colc,rowc;
  int password,gags,signs,elsewhere;
  int bribec,abroadc,quantumc,nunc;
} difpropsv[]={
  // susc xtra w h pswd gag sign else brib abrd qntm nun
  {     8,   3,2,2,   0,  0,   0,   0,   0,   0,   0,  0},
  {    10,   2,3,2,   0,  1,   1,   0,   1,   0,   0,  1},
  {    12,   1,3,3,   1,  1,   1,   1,   2,   0,   1,  2},
  {    14,   0,4,3,   1,  1,   1,   1,   3,   2,   3,  2},
  {    16,   0,4,4,   1,  1,   0,   1,   5,   5,   5,  5},
};
// The suspects page can now hold 20, but the clues page fills up around 18.
// To do this right, we really need a scrolling clues page.

#define SANE { if (dif<0) dif=0; else if (dif>4) dif=4; }

int difficulty_suspectc(int dif) { SANE return difpropsv[dif].suspectc; }
int difficulty_extra_clues(int dif) { SANE return difpropsv[dif].extrac; }
int difficulty_can_use_password_troll(int dif) { SANE return difpropsv[dif].password; }
int difficulty_can_use_gags(int dif) { SANE return difpropsv[dif].gags; }
int difficulty_can_use_signs(int dif) { SANE return difpropsv[dif].signs; }
int difficulty_bribec(int dif) { SANE return difpropsv[dif].bribec; }
int difficulty_abroadc(int dif) { SANE return difpropsv[dif].abroadc; }
int difficulty_quantumc(int dif) { SANE return difpropsv[dif].quantumc; }
int difficulty_can_use_elsewhere(int dif) { SANE return difpropsv[dif].elsewhere; }
int difficulty_nunc(int dif) { SANE return difpropsv[dif].nunc; }

void difficulty_world_size(int *colc,int *rowc,int dif) {
  SANE
  *colc=difpropsv[dif].colc;
  *rowc=difpropsv[dif].rowc;
}
