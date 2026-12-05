#include "kidnapped.h"

/* Update, main entry point.
 */
 
void game_update(struct game *game,double elapsed) {

  game->playtime+=elapsed;

  /* Run the sprites.
   */
  sprites_update(game,elapsed);
  
  /* Place the camera.
   * If the hero sprite disappears, just stay wherever we were last.
   */
  if (game->hero) {
    int herocol=(int)game->hero->x; // Hero position in quantized world meters.
    int herorow=(int)game->hero->y;
    int heromx=herocol%NS_sys_mapw; // Hero position in quantized screen meters.
    int heromy=herorow%NS_sys_maph;
    int herosx=herocol/NS_sys_mapw; // Hero position in screens.
    int herosy=herorow/NS_sys_maph;
    
    /* Repeatedly check the gross map; maybe mark (herosx,herosy) visited.
     */
    if ((herosx>=0)&&(herosy>=0)&&(herosx<game->gmapw)&&(herosy<game->gmaph)) {
      struct gmap *gmap=game->gmap+herosy*game->gmapw+herosx;
      if (!gmap->visited) {
        gmap->visited=1;
      }
    }
  
    /* First approximation: Snap camera to the hero's screen.
     */
    game->camera.x=herosx*NS_sys_mapw*NS_sys_tilesize;
    game->camera.y=herosy*NS_sys_maph*NS_sys_tilesize;
  
    /* If she's in the outermost column or row, slide in that direction proportionately.
     */
    if (heromx==0) {
      double t=1.0-(game->hero->x-herocol);
      game->camera.x-=(FBW*0.5*t);
    } else if (heromx==NS_sys_mapw-1) {
      double t=game->hero->x-herocol;
      game->camera.x+=(FBW*0.5*t);
    }
    if (heromy==0) {
      double t=1.0-(game->hero->y-herorow);
      game->camera.y-=(FBH*0.5*t);
    } else if (heromy==NS_sys_maph-1) {
      double t=game->hero->y-herorow;
      game->camera.y+=(FBH*0.5*t);
    }
  }
}
