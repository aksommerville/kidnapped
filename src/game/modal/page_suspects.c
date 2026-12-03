#include "game/kidnapped.h"

struct suspects_extra {
  int selp;
  int suspectid; // Whose details are we showing. Zero if none.
  int texid,texw,texh; // Details.
};

#define EXTRA ((struct suspects_extra*)(page->extra))

/* Cleanup.
 */
 
static void _suspects_del(struct page *page) {
  if (page->extra) {
    egg_texture_del(EXTRA->texid);
    free(page->extra);
  }
}

/* Generate details text.
 */
 
static int strix_gender(int v) {
  switch (v) {
    case GENDER_FEMALE: return 96;
    case GENDER_MALE: return 95;
  }
  return 0;
}

static int strix_build(int v) {
  switch (v) {
    case BUILD_SKINNY: return 98;
    case BUILD_FAT: return 99;
  }
  return 0;
}

static int strix_color(int v) {
  switch (v) {
    case COLOR_NONE: return 84;
    case COLOR_BLACK: return 85;
    case COLOR_WHITE: return 86;
    case COLOR_BROWN: return 87;
    case COLOR_BLUE: return 88;
    case COLOR_RED: return 89;
    case COLOR_GREEN: return 90;
    case COLOR_YELLOW: return 91;
  }
  return 0;
}

static int strix_hair(int v) {
  if (v==COLOR_NONE) return 97;
  return strix_color(v);
}

static int strix_shoes(int v) {
  if (v==COLOR_NONE) return 100;
  return strix_color(v);
}
 
static int suspects_generate_text(char *dst,int dsta,const struct whodun_suspect *suspect) {
  // 94 "Name: %0\nGender: %1\nBuild: %2\nHair: %3\nShirt: %4\nPants: %5\nShoes: %6"
  struct text_insertion insv[]={
    {.mode='r',.r={.rid=1,.strix=suspect->name}},
    {.mode='r',.r={.rid=1,.strix=strix_gender(suspect->propv[PROP_GENDER])}},
    {.mode='r',.r={.rid=1,.strix=strix_build(suspect->propv[PROP_BUILD])}},
    {.mode='r',.r={.rid=1,.strix=strix_hair(suspect->propv[PROP_HAIRCOLOR])}},
    {.mode='r',.r={.rid=1,.strix=strix_color(suspect->propv[PROP_SHIRTCOLOR])}},
    {.mode='r',.r={.rid=1,.strix=strix_color(suspect->propv[PROP_PANTSCOLOR])}},
    {.mode='r',.r={.rid=1,.strix=strix_shoes(suspect->propv[PROP_SHOESCOLOR])}},
  };
  return text_format_res(dst,dsta,1,94,insv,sizeof(insv)/sizeof(insv[0]));
}

/* Refresh details texture.
 */
 
static int suspects_refresh_details(struct page *page) {
  struct whodun_suspect *suspect=0;
  if (g.game&&g.game->whodun&&(EXTRA->selp>=0)&&(EXTRA->selp<g.game->whodun->suspectc)) {
    suspect=g.game->whodun->suspectv+EXTRA->selp;
    if (!suspect->visited) suspect=0;
  }
  if (!EXTRA->suspectid&&!suspect) return 0; // Already none.
  if (suspect&&(EXTRA->suspectid==suspect->suspectid)) return 0; // Already this nonzero suspect.
  if (suspect) {
    EXTRA->suspectid=suspect->suspectid;
    char text[1024];
    int textc=suspects_generate_text(text,sizeof(text),suspect);
    if ((textc<0)||(textc>sizeof(text))) textc=0;
    egg_texture_del(EXTRA->texid);
    EXTRA->texid=font_render_to_texture(0,g.font,text,textc,NS_sys_tilesize*14,FBH,0x000000ff);
    egg_texture_get_size(&EXTRA->texw,&EXTRA->texh,EXTRA->texid);
  } else {
    EXTRA->suspectid=0;
    EXTRA->texw=0;
  }
  return 0;
}

/* Move cursor.
 */
 
static void _suspects_move(struct page *page,int dx,int dy) {
  EXTRA->selp+=dx;
  if (EXTRA->selp<0) {
    modal_pause_focus_page_list(page->owner);
  } else if (g.game&&g.game->whodun) {
    if (EXTRA->selp>=g.game->whodun->suspectc) {
      EXTRA->selp=g.game->whodun->suspectc-1;
    }
  }
  suspects_refresh_details(page);
}

/* Activate.
 */
 
static void _suspects_activate(struct page *page) {
  if (EXTRA->selp>=0) {
    if (g.game&&g.game->whodun) {
      if (EXTRA->selp<g.game->whodun->suspectc) {
        struct whodun_suspect *suspect=g.game->whodun->suspectv+EXTRA->selp;
        suspect->crossout=suspect->crossout?0:1;
      }
    }
  }
}

/* Unfocus.
 */
 
static void _suspects_unfocus(struct page *page) {
  EXTRA->selp=-1;
  EXTRA->texw=0;
  EXTRA->suspectid=0;
}

/* Update.
 */
 
static void _suspects_update(struct page *page,double elapsed) {
}

/* Render.
 */
 
static void _suspects_render(struct page *page,int x,int y,int w,int h) {
  if (!g.game||!g.game->whodun) return;
  const int spacing=18;
  int bx0=x+(NS_sys_tilesize>>1);
  int bx=bx0;
  int by0=y+(NS_sys_tilesize>>1);
  int by=by0;
  int xstop=x+w-(NS_sys_tilesize>>1);
  
  // Iterate once for those that have been seen.
  graf_set_input(&g.graf,g.game->whodun->texid);
  struct whodun_suspect *suspect=g.game->whodun->suspectv;
  int i=g.game->whodun->suspectc;
  for (;i-->0;suspect++) {
    if (bx>=xstop) {
      bx=bx0;
      by+=spacing;
    }
    if (suspect->visited) {
      graf_tile(&g.graf,bx,by,suspect->tileid,0);
    }
    bx+=spacing;
  }
  
  // And once more with the mystery icon and cross-out.
  bx=bx0;
  by=by0;
  graf_set_image(&g.graf,RID_image_sprites);
  for (suspect=g.game->whodun->suspectv,i=0;i<g.game->whodun->suspectc;i++,suspect++) {
    if (bx>=xstop) {
      bx=bx0;
      by+=spacing;
    }
    if (!suspect->visited) {
      graf_tile(&g.graf,bx,by,0x11,0);
    }
    if (suspect->crossout) {
      graf_tile(&g.graf,bx,by,0x12,0);
    }
    if (i==EXTRA->selp) {
      int penx=bx;
      uint8_t xform=0;
      if (suspect->crossout) { // eraser side down, if already crossed out, and on the left.
        xform=EGG_XFORM_YREV;
        penx-=10;
      } else {
        penx+=10;
      }
      graf_tile(&g.graf,penx,by-11,0x13,xform);
    }
    bx+=spacing;
  }
  
  // Details if we have any.
  if (EXTRA->texw) {
    graf_set_input(&g.graf,EXTRA->texid);
    graf_decal(&g.graf,x+10,y+40,0,0,EXTRA->texw,EXTRA->texh);
  }
}

/* Init.
 */
 
int page_suspects_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x47;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct suspects_extra)))) return -1;
  EXTRA->selp=-1;
  
  page->del=_suspects_del;
  page->move=_suspects_move;
  page->activate=_suspects_activate;
  page->unfocus=_suspects_unfocus;
  page->update=_suspects_update;
  page->render=_suspects_render;
  return 0;
}
