#include "game/kidnapped.h"

#define COLC 10
#define ROWC 4
#define KEYSPACING 12
#define ENTRY_LIMIT 40 /* Figure 8 pixels per glyph and a 320 pixel framebuffer. We're not going to scroll. */

static const char keyboard[COLC*ROWC]=
  "0123456789"
  "ABCDEFGHIJ"
  "JKLMNOPQRS"
  "TUVWXYZ  \n"
;

struct modal_text {
  struct modal hdr;
  int boxx,boxy,boxw,boxh;
  int texid;
  int texw,texh;
  int texx,texy;
  int kbx0,kby0; // Center of top-left key.
  int enx0,eny; // Center of first entry glyph.
  int selx,sely;
  char entry[ENTRY_LIMIT];
  int entryc;
  void (*cb)(struct modal *modal,int result,const char *text,int textc);
  void *userdata;
  int blackout;
  uint32_t entrycolor;
};

#define MODAL ((struct modal_text*)modal)

/* Cleanup.
 */
 
static void _text_del(struct modal *modal) {
  egg_texture_del(MODAL->texid);
}

/* Compute layout.
 */
 
static void text_layout(struct modal *modal) {
  MODAL->boxw=COLC*KEYSPACING;
  if (MODAL->boxw<MODAL->texw) MODAL->boxw=MODAL->texw;
  MODAL->boxw+=6;
  MODAL->boxh=MODAL->texh+KEYSPACING+KEYSPACING*ROWC+5;
  MODAL->boxx=(FBW>>1)-(MODAL->boxw>>1);
  MODAL->boxy=(FBH>>1)-(MODAL->boxh>>1);
  MODAL->texx=MODAL->boxx+(MODAL->boxw>>1)-(MODAL->texw>>1);
  MODAL->texy=MODAL->boxy+3;
  MODAL->enx0=MODAL->boxx+3+(KEYSPACING>>1);
  MODAL->eny=MODAL->texy+MODAL->texh+(KEYSPACING>>1);
  MODAL->kbx0=MODAL->boxx+(MODAL->boxw>>1)-((KEYSPACING*COLC)>>1)+(KEYSPACING>>1);
  MODAL->kby0=MODAL->eny+KEYSPACING;
}

/* Init.
 */
 
static int _text_init(struct modal *modal,const void *args,int argslen) {
  if (!args||(argslen!=sizeof(struct modal_args_text))) return -1;
  const struct modal_args_text *ARGS=args;
  modal->opaque=0;
  modal->capture=1;
  MODAL->cb=ARGS->cb;
  MODAL->userdata=ARGS->userdata;
  MODAL->selx=COLC-1; // Start on Enter, bottom right corner.
  MODAL->sely=ROWC-1;
  MODAL->blackout=1;
  MODAL->entrycolor=ARGS->entrycolor;
  
  if (ARGS->prompt_strix) {
    const char *msg;
    int msgc=text_get_string(&msg,1,ARGS->prompt_strix);
    MODAL->texid=font_render_to_texture(0,g.font,msg,msgc,FBW,FBH,ARGS->promptcolor);
    egg_texture_get_size(&MODAL->texw,&MODAL->texh,MODAL->texid);
  }
  text_layout(modal);
  
  sfx(dialogue_begin);
  
  return 0;
}

/* Trigger callback, then neutralize it.
 */
 
static void text_cb(struct modal *modal,int result) {
  if (MODAL->cb) {
    const char *src=0;
    int srcc=0;
    if (result>0) {
      src=MODAL->entry;
      srcc=MODAL->entryc;
    }
    MODAL->cb(modal,result,src,srcc);
    MODAL->cb=0;
  }
}

/* Cancel: Delete one entry character, or if it's empty, dismiss.
 */
 
static void text_cancel(struct modal *modal) {
  if (MODAL->entryc>0) {
    MODAL->entryc--;
    sfx(text_delete);
  } else {
    text_cb(modal,0);
    modal->defunct=1;
    sfx(dialogue_end);
  }
}

/* Activate.
 */
 
static void text_activate(struct modal *modal) {
  if ((MODAL->selx<0)||(MODAL->selx>=COLC)||(MODAL->sely<0)||(MODAL->sely>=ROWC)) return;
  char ch=keyboard[MODAL->sely*COLC+MODAL->selx];
  if (ch==0x0a) {
    text_cb(modal,1);
    modal->defunct=1;
    sfx(dialogue_end);
  } else if (MODAL->entryc<ENTRY_LIMIT) {
    MODAL->entry[MODAL->entryc++]=ch;
    sfx(text_entry);
  }
}

/* Move cursor.
 */
 
static void text_move(struct modal *modal,int dx,int dy) {
  MODAL->selx+=dx;
  if (MODAL->selx<0) MODAL->selx=COLC-1;
  else if (MODAL->selx>=COLC) MODAL->selx=0;
  MODAL->sely+=dy;
  if (MODAL->sely<0) MODAL->sely=ROWC-1;
  else if (MODAL->sely>=ROWC) MODAL->sely=0;
  sfx(uimotion);
}

/* Update.
 */
 
static void _text_update(struct modal *modal,double elapsed) {

  if (g.game) g.game->playtime+=elapsed;
  
  if (MODAL->blackout) {
    if (!(g.input&(EGG_BTN_SOUTH|EGG_BTN_WEST))) MODAL->blackout=0;
  } else {
    if ((g.input&EGG_BTN_LEFT)&&!(g.pvinput&EGG_BTN_LEFT)) text_move(modal,-1,0);
    if ((g.input&EGG_BTN_RIGHT)&&!(g.pvinput&EGG_BTN_RIGHT)) text_move(modal,1,0);
    if ((g.input&EGG_BTN_UP)&&!(g.pvinput&EGG_BTN_UP)) text_move(modal,0,-1);
    if ((g.input&EGG_BTN_DOWN)&&!(g.pvinput&EGG_BTN_DOWN)) text_move(modal,0,1);
    if ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH)) text_activate(modal);
    if ((g.input&EGG_BTN_WEST)&&!(g.pvinput&EGG_BTN_WEST)) text_cancel(modal);
  }
}

/* Render.
 */
 
static void _text_render(struct modal *modal) {

  // Blotter and box.
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x00000080);
  graf_fill_rect(&g.graf,MODAL->boxx,MODAL->boxy,MODAL->boxw,MODAL->boxh,0x000000ff);
  
  // Prompt.
  if (MODAL->texid) {
    graf_set_input(&g.graf,MODAL->texid);
    graf_decal(&g.graf,MODAL->texx,MODAL->texy,0,0,MODAL->texw,MODAL->texh);
  }
  
  // Cursor.
  graf_set_image(&g.graf,RID_image_sprites);
  graf_tile(&g.graf,MODAL->kbx0+MODAL->selx*KEYSPACING,MODAL->kby0+MODAL->sely*KEYSPACING,0x29,0);
  
  // Entry.
  graf_set_image(&g.graf,RID_image_fonttiles);
  graf_set_tint(&g.graf,MODAL->entrycolor);
  int x=MODAL->enx0;
  int y=MODAL->eny;
  const char *src=MODAL->entry;
  int i=MODAL->entryc;
  for (;i-->0;src++,x+=8) {
    graf_tile(&g.graf,x,y,*src,0);
  }
  graf_set_tint(&g.graf,0);
  
  // Keyboard. This could be a batch if we want. I doubt it makes much difference.
  int yi=ROWC;
  for (y=MODAL->kby0,src=keyboard;yi-->0;y+=KEYSPACING) {
    int xi=COLC;
    for (x=MODAL->kbx0;xi-->0;x+=KEYSPACING,src++) {
      graf_tile(&g.graf,x,y,*src,0);
    }
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_text={
  .name="text",
  .objlen=sizeof(struct modal_text),
  .del=_text_del,
  .init=_text_init,
  .update=_text_update,
  .render=_text_render,
};

/* Accessors.
 */

void *modal_text_get_userdata(const struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_text)) return 0;
  return MODAL->userdata;
}
