#include "game/kidnapped.h"

struct clues_extra {
  int texid,texw,texh;
  double scroll;
  double scroll_limit;
  double animclock;
  int animframe;
  int focus;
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

/* Input focus.
 */
 
static void _clues_unfocus(struct page *page) {
  EXTRA->focus=0;
}

static void _clues_move(struct page *page,int dx,int dy) {
  if (dx>0) {
    EXTRA->focus=1;
  } else if (dx<0) {
    modal_pause_focus_page_list(page->owner);
  }
}

/* Adjust scroll.
 */
 
static void clues_scroll(struct page *page,double elapsed,int d) {
  const double speed=100.0; // px/s
  EXTRA->scroll+=d*elapsed*speed;
  if (EXTRA->scroll<0.0) {
    EXTRA->scroll=0.0;
  } else if (EXTRA->scroll>EXTRA->scroll_limit) {
    EXTRA->scroll=EXTRA->scroll_limit;
  }
}

/* Update.
 */
 
static void _clues_update(struct page *page,double elapsed) {
  if ((EXTRA->animclock-=elapsed)<=0.0) {
    EXTRA->animclock+=0.250;
    if (++(EXTRA->animframe)>=2) EXTRA->animframe=0;
  }
  if (EXTRA->focus) {
    switch (g.input&(EGG_BTN_UP|EGG_BTN_DOWN)) {
      case EGG_BTN_UP: clues_scroll(page,elapsed,-1); break;
      case EGG_BTN_DOWN: clues_scroll(page,elapsed,1); break;
    }
  }
}

/* Render.
 */
 
static void _clues_render(struct page *page,int x,int y,int w,int h) {
  if (w>EXTRA->texw) w=EXTRA->texw;
  if (h>EXTRA->texh) h=EXTRA->texh;
  graf_set_input(&g.graf,EXTRA->texid);
  int srcy=(int)EXTRA->scroll;
  int srch=EXTRA->texh-srcy;
  int cph=11*NS_sys_tilesize;
  if (cph>srch) cph=srch;
  graf_decal(&g.graf,x,y,0,srcy,w,cph);
  
  if (EXTRA->animframe&&EXTRA->focus) {
    graf_set_image(&g.graf,RID_image_sprites);
    if (EXTRA->scroll>0.0) {
      graf_tile(&g.graf,x+(w>>1),y+4,0x2f,0);
    }
    if (EXTRA->scroll<EXTRA->scroll_limit) {
      graf_tile(&g.graf,x+(w>>1),y+h-4,0x2f,EGG_XFORM_YREV);
    }
  }
}

/* Generate texture.
 */
 
static int clues_generate_texture(struct page *page) {
  if (!g.game) return -1;

  /* Combine all of the game's clues, and pass that in one shot to font.
   */
  char text[4096];
  int textc=0;
  const struct clue *clue=g.game->cluev;
  int i=g.game->cluec;
  for (;i-->0;clue++) {
    if (textc>=sizeof(text)-clue->c-2) return -1;
    memcpy(text+textc,clue->v,clue->c);
    textc+=clue->c;
    text[textc++]=0x0a;
    text[textc++]=0x0a;
  }
  // I thought we were going to need tinyfont for this, but regular font seems to fit ok. Reassess once we know the game's size.
  // midfont holds 19 lines comfortably. It's just a little short for a 12-suspect game, depending on the clues.
  // tinyfont gets us to 25. That should be enough.
  egg_texture_del(EXTRA->texid);
  EXTRA->texid=font_render_to_texture(0,g.monofont,text,textc,14*NS_sys_tilesize,1024,0x000000ff);
  egg_texture_get_size(&EXTRA->texw,&EXTRA->texh,EXTRA->texid);
  
  int pageh=158;
  if ((EXTRA->scroll_limit=EXTRA->texh-pageh)<0.0) EXTRA->scroll_limit=0.0;
  //else EXTRA->scroll_limit+=4.0;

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
  page->unfocus=_clues_unfocus;
  page->move=_clues_move;
  page->focus=_clues_focus;
  page->update=_clues_update;
  page->render=_clues_render;
  return 0;
}
