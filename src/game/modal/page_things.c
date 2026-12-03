#include "game/kidnapped.h"

/* Move cursor.
 */
 
static void _things_move(struct page *page,int dx,int dy) {
  fprintf(stderr,"%s %+d,%+d\n",__func__,dx,dy);//TODO
}

/* Activate.
 */
 
static void _things_activate(struct page *page) {
  fprintf(stderr,"%s\n",__func__);//TODO
}

/* Update.
 */
 
static void _things_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _things_render(struct page *page,int x,int y,int w,int h) {
  //TODO
  graf_fill_rect(&g.graf,x,y,w,h,0x00ffff80);
}

/* Init.
 */
 
int page_things_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x39;
  page->owner=owner;
  page->move=_things_move;
  page->activate=_things_activate;
  page->update=_things_update;
  page->render=_things_render;
  return 0;
}
