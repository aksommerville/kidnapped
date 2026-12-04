#include "game/kidnapped.h"

#define COLC 4
#define ROWC 5

struct things_extra {
  int selx,sely;
};

#define EXTRA ((struct things_extra*)(page->extra))

/* Cleanup.
 */
 
static void _things_del(struct page *page) {
  if (page->extra) {
    free(page->extra);
  }
}

/* Lose focus.
 */
 
static void _things_unfocus(struct page *page) {
  EXTRA->selx=-1;
  EXTRA->sely=0;
}

/* Move cursor.
 */
 
static void _things_move(struct page *page,int dx,int dy) {
  int nx=EXTRA->selx+dx;
  if (nx<0) {
    modal_pause_focus_page_list(page->owner);
    return;
  }
  if (nx>=COLC) return;
  int ny=EXTRA->sely+dy;
  if ((ny<0)||(ny>=ROWC)) return;
  EXTRA->selx=nx;
  EXTRA->sely=ny;
}

/* Activate.
 */
 
static void _things_activate(struct page *page) {
  int thingp=-1;
  if (g.game&&(EXTRA->selx>=0)&&(EXTRA->selx<COLC)&&(EXTRA->sely>=0)&&(EXTRA->sely<ROWC)) {
    thingp=EXTRA->sely*COLC+EXTRA->selx;
    if (thingp>=g.game->thingc) thingp=-1;
  }
  if (thingp<0) {
    return;
  }
  int spriteid=g.game->thingv[thingp];
  //TODO Present a modal: "Give", "Drop", "Cancel"
  fprintf(stderr,"%s:%d:TODO: Use sprite:%d\n",__FILE__,__LINE__,spriteid);
  game_thingv_remove(g.game,spriteid);
}

/* Update.
 */
 
static void _things_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _things_render(struct page *page,int x,int y,int w,int h) {
  const int spacing=30;
  int x0=x+(w>>1)-((spacing*COLC)>>1)+(NS_sys_tilesize>>1);
  int y0=y+(NS_sys_tilesize>>1)+10;
  graf_set_image(&g.graf,RID_image_sprites);
  if ((EXTRA->selx>=0)&&(EXTRA->selx<COLC)&&(EXTRA->sely>=0)&&(EXTRA->sely<ROWC)) {
    graf_tile(&g.graf,x0+EXTRA->selx*spacing,y0+EXTRA->sely*spacing,0x29,0);
  }
  if (!g.game) return;
  int i=0;
  for (;i<g.game->thingc;i++) {
    int col=i%COLC;
    int row=i/COLC;
    uint8_t tileid=tileid_for_spriteid(g.game->thingv[i]);
    graf_tile(&g.graf,x0+col*spacing,y0+row*spacing,tileid,0);
  }
}

/* Init.
 */
 
int page_things_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x39;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct things_extra)))) return -1;
  EXTRA->selx=-1;
  EXTRA->sely=0;
  
  page->del=_things_del;
  page->unfocus=_things_unfocus;
  page->move=_things_move;
  page->activate=_things_activate;
  page->update=_things_update;
  page->render=_things_render;
  return 0;
}
