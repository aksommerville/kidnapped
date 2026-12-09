#include "game/kidnapped.h"

#define COLC 4
#define COLW 30
#define ROWH COLW
#define XTRA_MARGIN 10
#define YTRA_MARGIN 6

struct suspects_extra {
  int selp;
  int rowc;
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
    EXTRA->texid=font_render_to_texture(0,g.font,text,textc,NS_sys_tilesize*14-COLW*COLC-XTRA_MARGIN,FBH,0x000000ff);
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
  int x=EXTRA->selp%COLC+dx;
  int y=EXTRA->selp/COLC+dy;
  if (x<0) { // Going off the left edge is special; it unfocuses the page.
    modal_pause_focus_page_list(page->owner);
    return;
  }
  // Then for consistency's sake, don't wrap in the other directions.
  if ((x>=COLC)||(y<0)||(y>=EXTRA->rowc)) return;
  EXTRA->selp=y*COLC+x;
  suspects_refresh_details(page);
}

/* Activate.
 */
 
static void _suspects_activate(struct page *page) {
  if (EXTRA->selp>=0) {
    if (g.game&&g.game->whodun) {
      if (EXTRA->selp<g.game->whodun->suspectc) {
        struct whodun_suspect *suspect=g.game->whodun->suspectv+EXTRA->selp;
        if (suspect->crossout) {
          suspect->crossout=0;
          sfx(uncrossin);
        } else {
          suspect->crossout=1;
          sfx(crossout);
        }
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
  int bx0=x+(COLW>>1);
  int by0=y+(ROWH>>1);
  
  // Details if we have any. Do this first in case of overlap.
  if (EXTRA->texw) {
    graf_set_input(&g.graf,EXTRA->texid);
    graf_decal(&g.graf,x+COLC*COLW+XTRA_MARGIN,y+YTRA_MARGIN,0,0,EXTRA->texw,EXTRA->texh);
  }
  
  // Iterate once for those that have been seen. Different pass because it's a different tilesheet.
  graf_set_input(&g.graf,g.game->whodun->texid);
  struct whodun_suspect *suspect=g.game->whodun->suspectv;
  int i=g.game->whodun->suspectc;
  int col=0,row=0,bx=bx0,by=by0;
  for (;i-->0;suspect++) {
    if (suspect->visited&&(suspect->trick!=TRICK_SILENCE)) {
      graf_tile(&g.graf,bx,by,suspect->tileid,0);
    }
    bx+=COLW;
    if (++col>=COLC) {
      col=0;
      row++;
      bx=bx0;
      by+=ROWH;
    }
  }
  
  // And once more with the mystery icon and cross-out.
  // Also nuns in this pass, because those tiles are in image:sprites.
  bx=bx0;
  by=by0;
  col=row=0;
  graf_set_image(&g.graf,RID_image_sprites);
  for (suspect=g.game->whodun->suspectv,i=0;i<g.game->whodun->suspectc;i++,suspect++) {
    if (!suspect->visited) {
      graf_tile(&g.graf,bx,by,0x11,0);
    } else if (suspect->trick==TRICK_SILENCE) {
      uint8_t tileid=(suspect->propv[PROP_BUILD]==BUILD_FAT)?0x70:0x71;
      graf_tile(&g.graf,bx,by,tileid,0);
    }
    if (suspect->crossout) {
      graf_tile(&g.graf,bx,by,0x12,0);
    }
    bx+=COLW;
    if (++col>=COLC) {
      col=0;
      row++;
      bx=bx0;
      by+=ROWH;
    }
  }
  
  // Then the cursor on top of it all.
  // Don't render if negative, but DO render if above the suspect count.
  // That's possible if the suspect count is not a multiple of 3.
  if (EXTRA->selp>=0) {
    int penx=EXTRA->selp%COLC;
    int peny=EXTRA->selp/COLC;
    penx=bx0+penx*COLW;
    peny=by0+peny*ROWH-11;
    uint8_t tileid=0x13;
    uint8_t xform=0;
    suspect=(EXTRA->selp<g.game->whodun->suspectc)?(g.game->whodun->suspectv+EXTRA->selp):0;
    if (suspect&&suspect->crossout) {
      penx+=4;
      tileid=0x07;
    } else {
      penx+=10;
    }
    graf_tile(&g.graf,penx,peny,tileid,xform);
  }
}

/* Init.
 */
 
int page_suspects_init(struct page *page,struct modal *owner) {
  if (!g.game||!g.game->whodun) return -1;
  page->title_tileid=0x47;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct suspects_extra)))) return -1;
  EXTRA->selp=-1;
  EXTRA->rowc=(g.game->whodun->suspectc+COLC-1)/COLC;
  
  page->del=_suspects_del;
  page->move=_suspects_move;
  page->activate=_suspects_activate;
  page->unfocus=_suspects_unfocus;
  page->update=_suspects_update;
  page->render=_suspects_render;
  return 0;
}
