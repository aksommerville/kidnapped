#include "game/kidnapped.h"

// Dimensions of the notepad background. Must be smaller than the framebuffer (20x12).
#define BGCOLC 15
#define BGROWC 11

#define PAGE_LIMIT 6

struct modal_pause {
  struct modal hdr;
  int blackout;
  struct egg_render_tile bgvtxv[BGCOLC*BGROWC];
  int transition; // >0=enter, <0=exit
  double blotter; // Opacity of blotter and also vertical rise of notepad.
  struct page pagev[PAGE_LIMIT];
  int pagec;
  int pagep;
  int have_focus;
};

#define MODAL ((struct modal_pause*)modal)

static int g_pause_pagep=0; // to preserve across visits

/* Cleanup.
 */
 
static void _pause_del(struct modal *modal) {
  g_pause_pagep=MODAL->pagep;
  struct page *page=MODAL->pagev;
  int i=MODAL->pagec;
  for (;i-->0;page++) if (page->del) page->del(page);
}

/* Init.
 */
 
static int _pause_init(struct modal *modal,const void *args,int argslen) {
  modal->opaque=0;
  modal->capture=1;
  MODAL->blackout=1;
  MODAL->transition=1;
  MODAL->blotter=0.0;
  MODAL->have_focus=1;
  MODAL->pagep=g_pause_pagep;
  
  /* (bgvtxv) starts in its final positions.
   * When we scroll in or out, render adjusts them and cleans up after itself.
   */
  struct egg_render_tile *vtx=MODAL->bgvtxv;
  uint8_t srctileid=0x30;
  int x0=(FBW>>1)-((BGCOLC*NS_sys_tilesize)>>1)+(NS_sys_tilesize>>1)+NS_sys_tilesize;
  int yi=BGROWC,y=FBH-BGROWC*NS_sys_tilesize+(NS_sys_tilesize>>1);
  for (;yi-->0;y+=NS_sys_tilesize,srctileid=0x40) {
    int xi=BGCOLC,x=x0;
    for (;xi-->0;x+=NS_sys_tilesize,vtx++) {
      vtx->x=x;
      vtx->y=y;
      vtx->tileid=(xi==BGCOLC-1)?srctileid:xi?(srctileid+1):(srctileid+2);
      vtx->xform=0;
    }
  }
  
  /* Initialize pages.
   */
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_clues_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_suspects_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_things_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_map_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_accuse_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  if (MODAL->pagec<PAGE_LIMIT) {
    if (page_system_init(MODAL->pagev+MODAL->pagec++,modal)<0) return -1;
  }
  
  /* Tell the initial page about its focus.
   */
  if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    if (page->focus) page->focus(page);
  }
  
  sfx(dialogue_begin);
  
  return 0;
}

/* Cursor motion.
 */
 
static void pause_move(struct modal *modal,int dx,int dy) {
  if (MODAL->have_focus) {
    if (dx>0) {
      if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
        struct page *page=MODAL->pagev+MODAL->pagep;
        if (page->move) {
          MODAL->have_focus=0;
          page->move(page,1,0);
          sfx(uimotion); // Debatable. I think pages will always want the motion sound, so we take care of it across the board.
        }
      }
    } else if (dy&&(MODAL->pagec>0)) {
      MODAL->pagep+=dy;
      if (MODAL->pagep<0) MODAL->pagep=MODAL->pagec-1;
      else if (MODAL->pagep>=MODAL->pagec) MODAL->pagep=0;
      if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
        struct page *page=MODAL->pagev+MODAL->pagep;
        if (page->focus) page->focus(page);
      }
      sfx(uimotion);
    }
  } else {
    if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
      struct page *page=MODAL->pagev+MODAL->pagep;
      if (page->move) {
        page->move(page,dx,dy);
        sfx(uimotion); // Debatable. I think pages will always want the motion sound, so we take care of it across the board.
      }
    }
  }
}

/* Activate cursor.
 */
 
static void pause_activate(struct modal *modal) {
  if (MODAL->have_focus) {
    // If the focussed page has an (activate) hook but no (move), trigger it. eg accuse.
    if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
      struct page *page=MODAL->pagev+MODAL->pagep;
      if (page->activate&&!page->move) {
        page->activate(page);
      }
    }
  } else if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    if (page->activate) {
      page->activate(page);
    }
  }
}

/* Cancel: Return focus to the page list.
 */
 
static void pause_cancel(struct modal *modal) {

  if (MODAL->have_focus) {
    // If the focussed page has an (activate) and (unfocus) hook but no (move), trigger it. eg accuse.
    if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
      struct page *page=MODAL->pagev+MODAL->pagep;
      if (page->activate&&page->unfocus&&!page->move) {
        page->unfocus(page);
        sfx(uimotion);
      }
    }
    return;
  }

  if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    if (page->unfocus) {
      page->unfocus(page);
      sfx(uimotion);
    }
  }
  MODAL->have_focus=1;
}

/* Update.
 */
 
static void _pause_update(struct modal *modal,double elapsed) {

  if (g.game) g.game->playtime+=elapsed;

  if (MODAL->transition>0) {
    if ((MODAL->blotter+=3.000*elapsed)>=1.0) {
      MODAL->blotter=1.0;
      MODAL->transition=0;
    }
  } else if (MODAL->transition<0) {
    if ((MODAL->blotter-=3.000*elapsed)<=0.0) {
      modal->defunct=1;
    }
    return;
  }

  if (MODAL->blackout) {
    if (!(g.input&(EGG_BTN_SOUTH|EGG_BTN_AUX1))) MODAL->blackout=0;
  } else {
    if ((g.input&EGG_BTN_LEFT)&&!(g.pvinput&EGG_BTN_LEFT)) pause_move(modal,-1,0);
    if ((g.input&EGG_BTN_RIGHT)&&!(g.pvinput&EGG_BTN_RIGHT)) pause_move(modal,1,0);
    if ((g.input&EGG_BTN_UP)&&!(g.pvinput&EGG_BTN_UP)) pause_move(modal,0,-1);
    if ((g.input&EGG_BTN_DOWN)&&!(g.pvinput&EGG_BTN_DOWN)) pause_move(modal,0,1);
    if ((g.input&EGG_BTN_WEST)&&!(g.pvinput&EGG_BTN_WEST)) pause_cancel(modal);
    if ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH)) pause_activate(modal);
  }
  
  if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    if (page->update) page->update(page,elapsed);
  }
}

/* Render.
 */
 
static void _pause_render(struct modal *modal) {

  /* Blotter.
   */
  int alpha=(int)(MODAL->blotter*192.0);
  if (alpha>0) {
    if (alpha>0xff) alpha=0xff;
    graf_fill_rect(&g.graf,0,0,FBW,FBH,0x00000000|alpha);
  }
  
  /* Notepad.
   */
  int offset=0;
  if (MODAL->blotter<1.0) {
    offset=(int)((1.0-MODAL->blotter)*(BGROWC*NS_sys_tilesize));
    if (offset>0) {
      struct egg_render_tile *vtx=MODAL->bgvtxv;
      int i=BGCOLC*BGROWC;
      for (;i-->0;vtx++) vtx->y+=offset;
    }
  }
  graf_set_image(&g.graf,RID_image_sprites);
  graf_tile_batch(&g.graf,MODAL->bgvtxv,BGCOLC*BGROWC);
  if (offset>0) { // If we scrolled, undo it.
    struct egg_render_tile *vtx=MODAL->bgvtxv;
    int i=BGCOLC*BGROWC;
    for (;i-->0;vtx++) vtx->y-=offset;
  }
  
  /* Page selector, if fully raised.
   */
  if (!offset) {
    int x=MODAL->bgvtxv[BGCOLC].x-NS_sys_tilesize*2;
    int y=MODAL->bgvtxv[BGCOLC].y;
    struct page *page=MODAL->pagev;
    int i=0;
    for (;i<MODAL->pagec;i++,page++,y+=12) {
      uint8_t bgtile=0x33;
      if (i==MODAL->pagep) bgtile+=0x10;
      if (!MODAL->have_focus) bgtile+=2;
      graf_tile(&g.graf,x,y,bgtile,0);
      graf_tile(&g.graf,x+NS_sys_tilesize,y,bgtile+1,0);
      graf_tile(&g.graf,x,y,page->title_tileid,0);
      graf_tile(&g.graf,x+NS_sys_tilesize,y,page->title_tileid+1,0);
    }
  }
  
  /* Page content.
   */
  if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    int x=MODAL->bgvtxv[0].x;
    int y=MODAL->bgvtxv[BGCOLC].y-6;
    int w=MODAL->bgvtxv[BGCOLC-1].x-x;
    int h=FBH-y;
    y+=offset;
    page->render(page,x,y,w,h);
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_pause={
  .name="pause",
  .objlen=sizeof(struct modal_pause),
  .del=_pause_del,
  .init=_pause_init,
  .update=_pause_update,
  .render=_pause_render,
};

/* Focus page list.
 */
 
void modal_pause_focus_page_list(struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_pause)) return;
  MODAL->have_focus=1;
  if ((MODAL->pagep>=0)&&(MODAL->pagep<MODAL->pagec)) {
    struct page *page=MODAL->pagev+MODAL->pagep;
    if (page->unfocus) page->unfocus(page);
  }
}

/* Dismiss.
 */
 
void modal_pause_dismiss(struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_pause)) return;
  MODAL->transition=-1;
  modal->capture=0;
  sfx(dialogue_end);
}
