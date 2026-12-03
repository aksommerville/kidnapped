#include "game/kidnapped.h"

/* Move cursor.
 */
 
static void _map_move(struct page *page,int dx,int dy) {
  fprintf(stderr,"%s %+d,%+d\n",__func__,dx,dy);//TODO
}

/* Activate.
 */
 
static void _map_activate(struct page *page) {
  fprintf(stderr,"%s\n",__func__);//TODO
}

/* Update.
 */
 
static void _map_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _map_render(struct page *page,int x,int y,int w,int h) {
  //TODO
  graf_fill_rect(&g.graf,x,y,w,h,0x00ffff80);
}

/* Init.
 */
 
int page_map_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x49;
  page->owner=owner;
  page->move=_map_move;
  page->activate=_map_activate;
  page->update=_map_update;
  page->render=_map_render;
  return 0;
}
