#include "kidnapped.h"

/* Update, main entry point.
 */
 
void game_update(struct game *game,double elapsed) {
  //XXX TEMP: Place camera. Hopefully this is the real logic.
  int herocol=(int)game->herox; // Hero position in quantized world meters.
  int herorow=(int)game->heroy;
  int heromx=herocol%NS_sys_mapw; // Hero position in quantized screen meters.
  int heromy=herorow%NS_sys_maph;
  int herosx=herocol/NS_sys_mapw; // Hero position in screens.
  int herosy=herorow/NS_sys_maph;
  
  /* First approximation: Snap camera to the hero's screen.
   */
  game->camera.x=herosx*NS_sys_mapw*NS_sys_tilesize;
  game->camera.y=herosy*NS_sys_maph*NS_sys_tilesize;
  
  /* If she's in the outermost column or row, slide in that direction proportionately.
   */
  if (heromx==0) {
    double t=1.0-(game->herox-herocol);
    game->camera.x-=(FBW*0.5*t);
  } else if (heromx==NS_sys_mapw-1) {
    double t=game->herox-herocol;
    game->camera.x+=(FBW*0.5*t);
  }
  if (heromy==0) {
    double t=1.0-(game->heroy-herorow);
    game->camera.y-=(FBH*0.5*t);
  } else if (heromy==NS_sys_maph-1) {
    double t=game->heroy-herorow;
    game->camera.y+=(FBH*0.5*t);
  }
}
