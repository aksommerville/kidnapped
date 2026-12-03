#include "game/kidnapped.h"

/* Render.
 */
 
static void _map_render(struct page *page,int x,int y,int w,int h) {
  if (!g.game) return;
  const int colw=NS_sys_tilesize,rowh=12;
  int herox=-1,heroy=-1;
  if (g.game->hero) {
    herox=(int)g.game->hero->x/NS_sys_mapw;
    heroy=(int)g.game->hero->y/NS_sys_maph;
  }
  int mapw=g.game->gmapw*colw;
  int maph=g.game->gmaph*rowh;
  int x0=x+(w>>1)-(mapw>>1)+(colw>>1);
  int y0=y+(h>>1)-(maph>>1)+(rowh>>1);
  graf_set_image(&g.graf,RID_image_sprites);
  const struct gmap *gmap=g.game->gmap;
  int yi=g.game->gmaph,ty=y0,row=0;
  for (;yi-->0;ty+=rowh,row++) {
    int xi=g.game->gmapw,tx=x0,col=0;
    for (;xi-->0;tx+=colw,gmap++,col++) {
      if (gmap->visited) {
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x10)?0x16:0x15,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x08)?0x18:0x17,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x40)?0x1a:0x19,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x02)?0x1c:0x1b,0);
        if (gmap->features&GMAP_FEATURE_MAN) graf_tile(&g.graf,tx,ty,0x1e,0);
        if (gmap->features&GMAP_FEATURE_TREE) graf_tile(&g.graf,tx,ty,0x1f,0);
      } else {
        graf_tile(&g.graf,tx,ty,0x14,0);
      }
      if ((g.framec&16)&&(col==herox)&&(row==heroy)) {
        graf_tile(&g.graf,tx,ty,0x1d,0);
      }
    }
  }
}

/* Init.
 */
 
int page_map_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x49;
  page->owner=owner;
  page->render=_map_render;
  return 0;
}
