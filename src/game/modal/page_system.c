#include "game/kidnapped.h"

/* Move cursor.
 */
 
static void _system_move(struct page *page,int dx,int dy) {
  fprintf(stderr,"%s %+d,%+d\n",__func__,dx,dy);//TODO
}

/* Activate.
 */
 
static void _system_activate(struct page *page) {
  fprintf(stderr,"%s\n",__func__);//TODO
}

/* Update.
 */
 
static void _system_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _system_render(struct page *page,int x,int y,int w,int h) {
  //TODO
  graf_fill_rect(&g.graf,x,y,w,h,0x00ffff80);
}

/* Init.
 */
 
int page_system_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x3b;
  page->owner=owner;
  page->move=_system_move;
  page->activate=_system_activate;
  page->update=_system_update;
  page->render=_system_render;
  return 0;
}
