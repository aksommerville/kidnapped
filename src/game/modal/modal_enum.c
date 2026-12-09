#include "game/kidnapped.h"

#define OPTION_LIMIT 8
#define OMARGIN 20 /* Horizontal offset for options compared to prompt; room for the cursor. */

struct modal_enum {
  struct modal hdr;
  int boxx,boxy,boxw,boxh;
  int texid;
  int texw,texh;
  int texx,texy;
  struct option {
    int strix;
    int texid;
    int w,h;
    int x,y;
    int enable;
  } optionv[OPTION_LIMIT];
  int optionc;
  int optionp;
  void (*cb)(struct modal *modal,int result);
  void *userdata;
};

#define MODAL ((struct modal_enum*)modal)

/* Cleanup.
 */
 
static void _enum_del(struct modal *modal) {
  egg_texture_del(MODAL->texid);
  struct option *option=MODAL->optionv;
  int i=MODAL->optionc;
  for (;i-->0;option++) {
    egg_texture_del(option->texid);
  }
}

/* Set prompt.
 */
 
static int enum_set_prompt(struct modal *modal,int strix,const struct text_insertion *insv,int insc) {
  if (!strix) return 0;
  char msg[256];
  int msgc=text_format_res(msg,sizeof(msg),1,strix,insv,insc);
  if ((msgc<0)||(msgc>sizeof(msg))) return -1;
  MODAL->texid=font_render_to_texture(0,g.font,msg,msgc,250,FBH,0xffffffff);
  egg_texture_get_size(&MODAL->texw,&MODAL->texh,MODAL->texid);
  return 0;
}

/* Recompute layout.
 */
 
static void enum_layout(struct modal *modal) {
  int wmax=MODAL->texw;
  int hsum=MODAL->texh;
  struct option *option=MODAL->optionv;
  int i=MODAL->optionc;
  for (;i-->0;option++) {
    int qw=OMARGIN+option->w;
    if (qw>wmax) wmax=qw;
    hsum+=option->h;
  }
  MODAL->boxx=(FBW>>1)-(wmax>>1)-2;
  MODAL->boxw=wmax+4;
  MODAL->boxy=(FBH>>1)-(hsum>>1)-2;
  MODAL->boxh=hsum+3;
  MODAL->texx=MODAL->boxx+2;
  MODAL->texy=MODAL->boxy+2;
  int x=MODAL->boxx+2+OMARGIN;
  int y=MODAL->texy+MODAL->texh;
  for (option=MODAL->optionv,i=MODAL->optionc;i-->0;option++) {
    option->x=x;
    option->y=y;
    y+=option->h;
  }
}

/* Init.
 */
 
static int _enum_init(struct modal *modal,const void *args,int argslen) {
  if (!args||(argslen!=sizeof(struct modal_args_enum))) return -1;
  const struct modal_args_enum *ARGS=args;
  modal->opaque=0;
  modal->capture=1;
  MODAL->cb=ARGS->cb;
  MODAL->userdata=ARGS->userdata;
  if (enum_set_prompt(modal,ARGS->prompt_strix,ARGS->prompt_insv,ARGS->prompt_insc)<0) return -1;
  enum_layout(modal);
  sfx(dialogue_begin);
  //TODO animate arrival?
  return 0;
}

/* Trigger callback.
 */
 
static void enum_cb(struct modal *modal,int result) {
  if (MODAL->cb) MODAL->cb(modal,result);
  MODAL->cb=0;
}

/* Dismiss.
 */
 
static void enum_dismiss(struct modal *modal) {
  modal->defunct=1;
  //TODO animate?
  sfx(dialogue_end);
}

/* Activate.
 */
 
static void enum_activate(struct modal *modal) {
  if (MODAL->optionc<1) {
    enum_cb(modal,0);
    enum_dismiss(modal);
  } else if ((MODAL->optionp<0)||(MODAL->optionp>=MODAL->optionc)) {
    // Reject.
  } else {
    struct option *option=MODAL->optionv+MODAL->optionp;
    if (!option->enable) {
      // Reject.
    } else {
      enum_cb(modal,option->strix);
      enum_dismiss(modal);
    }
  }
}

static void enum_cancel(struct modal *modal) {
  enum_cb(modal,0);
  enum_dismiss(modal);
}

/* Move cursor.
 */
 
static void enum_move(struct modal *modal,int d) {
  if (MODAL->optionc<1) return;
  MODAL->optionp+=d;
  if (MODAL->optionp<0) MODAL->optionp=0;
  else if (MODAL->optionp>=MODAL->optionc) MODAL->optionp=MODAL->optionc-1;
  else sfx(uimotion);
}

/* Update.
 */
 
static void _enum_update(struct modal *modal,double elapsed) {

  if (g.game) g.game->playtime+=elapsed;
  
  if ((g.input&EGG_BTN_UP)&&!(g.pvinput&EGG_BTN_UP)) enum_move(modal,-1);
  if ((g.input&EGG_BTN_DOWN)&&!(g.pvinput&EGG_BTN_DOWN)) enum_move(modal,1);
  if ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH)) enum_activate(modal);
  if ((g.input&EGG_BTN_WEST)&&!(g.pvinput&EGG_BTN_WEST)) enum_cancel(modal);
}

/* Render.
 */
 
static void _enum_render(struct modal *modal) {
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x000000c0);//TODO animate?
  graf_fill_rect(&g.graf,MODAL->boxx,MODAL->boxy,MODAL->boxw,MODAL->boxh,0x000000ff);
  if (MODAL->texid) {
    graf_set_input(&g.graf,MODAL->texid);
    graf_decal(&g.graf,MODAL->texx,MODAL->texy,0,0,MODAL->texw,MODAL->texh);
  }
  struct option *option=MODAL->optionv;
  int i=MODAL->optionc;
  for (;i-->0;option++) {
    graf_set_input(&g.graf,option->texid);
    graf_decal(&g.graf,option->x,option->y,0,0,option->w,option->h);
  }
  if ((MODAL->optionp>=0)&&(MODAL->optionp<MODAL->optionc)) {
    option=MODAL->optionv+MODAL->optionp;
    graf_set_image(&g.graf,RID_image_sprites);
    graf_tile(&g.graf,option->x-(OMARGIN>>1),option->y+(option->h>>1),0x2a,0);
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_enum={
  .name="enum",
  .objlen=sizeof(struct modal_enum),
  .del=_enum_del,
  .init=_enum_init,
  .update=_enum_update,
  .render=_enum_render,
};

/* Add option.
 */
 
int modal_enum_add_option(struct modal *modal,int strix,int enable) {
  if (!modal||(modal->type!=&modal_type_enum)) return -1;
  if (MODAL->optionc>=OPTION_LIMIT) return -1;
  struct option *option=MODAL->optionv+MODAL->optionc++;
  option->strix=strix;
  option->enable=enable;
  const char *src;
  int srcc=text_get_string(&src,1,strix);
  option->texid=font_render_to_texture(0,g.font,src,srcc,250-OMARGIN,FBH,enable?0xffffffff:0x808080ff);
  egg_texture_get_size(&option->w,&option->h,option->texid);
  enum_layout(modal);
  return 0;
}

/* Trivial accessors.
 */
 
int modal_enum_set_default(struct modal *modal,int strix) {
  if (!modal||(modal->type!=&modal_type_enum)) return -1;
  struct option *option=MODAL->optionv;
  int i=0;
  for (;i<MODAL->optionc;i++,option++) {
    if (option->strix==strix) {
      MODAL->optionp=i;
      return 0;
    }
  }
  return -1;
}

void *modal_enum_get_userdata(const struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_enum)) return 0;
  return MODAL->userdata;
}
