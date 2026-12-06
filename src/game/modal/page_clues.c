#include "game/kidnapped.h"

struct clues_extra {
  int texid,texw,texh;
};

#define EXTRA ((struct clues_extra*)(page->extra))

/* Cleanup.
 */
 
static void _clues_del(struct page *page) {
  if (page->extra) {
    egg_texture_del(EXTRA->texid);
    free(page->extra);
  }
}

/* Update.
 */
 
static void _clues_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _clues_render(struct page *page,int x,int y,int w,int h) {
  if (w>EXTRA->texw) w=EXTRA->texw;
  if (h>EXTRA->texh) h=EXTRA->texh;
  graf_set_input(&g.graf,EXTRA->texid);
  graf_decal(&g.graf,x,y,0,0,w,h);
}

/* Generate texture.
 */
 
static int clues_generate_texture(struct page *page) {
  if (!g.game) return -1;

  /* Combine all of the game's clues, and pass that in one shot to font.
   */
  char text[1024];
  int textc=0;
  const struct clue *clue=g.game->cluev;
  int i=g.game->cluec;
  for (;i-->0;clue++) {
    if (textc>=sizeof(text)-clue->c) return -1;
    memcpy(text+textc,clue->v,clue->c);
    textc+=clue->c;
    text[textc++]=0x0a;
  }
  // I thought we were going to need tinyfont for this, but regular font seems to fit ok. Reassess once we know the game's size.
  // midfont holds 19 lines comfortably. It's just a little short for a 12-suspect game, depending on the clues.
  // tinyfont gets us to 25. That should be enough.
  egg_texture_del(EXTRA->texid);
  EXTRA->texid=font_render_to_texture(0,g.tinyfont,text,textc,14*NS_sys_tilesize,FBH*2,0x000000ff);
  egg_texture_get_size(&EXTRA->texw,&EXTRA->texh,EXTRA->texid);

  return 0;
}

/* Come into view.
 */
 
static void _clues_focus(struct page *page) {
  clues_generate_texture(page);
}

/* Init.
 */
 
int page_clues_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x37;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct clues_extra)))) return -1;
  
  // Don't assign the hooks until we're ready, just to be safe.
  page->del=_clues_del;
  page->focus=_clues_focus;
  page->update=_clues_update;
  page->render=_clues_render;
  return 0;
}
