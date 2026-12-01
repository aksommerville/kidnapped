#include "kidnapped.h"

/* Render game, main entry point.
 */
 
void game_render(struct game *game) {
  // We don't draw a blotter. It's memory-safe if you scroll outside the world, but may render garbage.
  
  /* Start with map tiles.
   */
  {
    int cola=game->camera.x/NS_sys_tilesize;
    int colz=(game->camera.x+FBW-1)/NS_sys_tilesize;
    int rowa=game->camera.y/NS_sys_tilesize;
    int rowz=(game->camera.y+FBH-1)/NS_sys_tilesize;
    if (cola<0) cola=0;
    if (colz>=game->w) colz=game->w-1;
    if (rowa<0) rowa=0;
    if (rowz>=game->h) rowz=game->h-1;
    graf_set_image(&g.graf,RID_image_world);
    const uint8_t *srcrow=game->map+rowa*game->w+cola;
    int y=rowa*NS_sys_tilesize+(NS_sys_tilesize>>1)-game->camera.y;
    int x0=cola*NS_sys_tilesize+(NS_sys_tilesize>>1)-game->camera.x;
    int row=rowa;
    for (;row<=rowz;row++,srcrow+=game->w,y+=NS_sys_tilesize) {
      const uint8_t *srcp=srcrow;
      int col=cola;
      int x=x0;
      for (;col<=colz;col++,srcp++,x+=NS_sys_tilesize) {
        graf_tile(&g.graf,x,y,*srcp,0);
      }
    }
  }
  
  /* Then sprites.
   * TODO sprites. For now, there's just one hard-coded sprite position.
   */
  {
    graf_set_image(&g.graf,RID_image_sprites);
    int x=(int)(game->herox*NS_sys_tilesize)-game->camera.x;
    int y=(int)(game->heroy*NS_sys_tilesize)-game->camera.y;
    graf_tile(&g.graf,x,y,0x00,0);
  }
}
