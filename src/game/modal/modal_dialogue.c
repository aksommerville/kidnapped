#include "game/kidnapped.h"

#define WLIMIT 250

struct modal_dialogue {
  struct modal hdr;
  int blackout;
  int texid,texw,texh;
  int texx,texy;
  int boxx,boxy,boxw,boxh;
  uint32_t bgcolor;
  int transition; // >0=enter <0=dismiss
  double blotter; // 0..1
  int ctexid,ctexw,ctexh;
  uint32_t captioncolor;
  int skip_fade_out;
};

#define MODAL ((struct modal_dialogue*)modal)

/* Cleanup.
 */
 
static void _dialogue_del(struct modal *modal) {
  egg_texture_del(MODAL->texid);
  egg_texture_del(MODAL->ctexid);
}

/* Set initial position.
 * (texw,texh) are set in advance. We set (texx,texy,boxx,boxy,boxw,boxh).
 */
 
static void dialogue_position_screen_pixels(struct modal *modal,int x,int y) {
  const int xmargin=2;
  const int yoffset=-11;
  // Even if the text is empty, we need some amount of blank space. Enforce a minimum.
  int effw=MODAL->texw;
  int effh=MODAL->texh;
  if (effw<60) effw=60;
  if (effh<9) effh=9;
  MODAL->texy=y+yoffset-effh;
  if (MODAL->texy<10) MODAL->texy=y+yoffset;
  MODAL->texx=x-(effw>>1);
  if (MODAL->texx<xmargin) MODAL->texx=xmargin;
  else if (MODAL->texx+effw>FBW-xmargin) MODAL->texx=FBW-xmargin-effw;
  MODAL->boxx=MODAL->texx-2;
  MODAL->boxy=MODAL->texy-2;
  MODAL->boxw=effw+4;
  MODAL->boxh=effh+3;
}

static void dialogue_position_default(struct modal *modal) {
  dialogue_position_screen_pixels(modal,FBW>>1,FBH>>1);
}

static void dialogue_position_world_meters(struct modal *modal,double x,double y) {
  if (!g.game) {
    dialogue_position_default(modal);
  } else {
    int screenx=(int)(x*NS_sys_tilesize)-g.game->camera.x;
    int screeny=(int)(y*NS_sys_tilesize)-g.game->camera.y;
    dialogue_position_screen_pixels(modal,screenx,screeny);
  }
}

/* Init.
 */
 
static int _dialogue_init(struct modal *modal,const void *args,int argslen) {
  modal->opaque=0;
  modal->capture=1;
  MODAL->blackout=1;
  MODAL->transition=1;
  
  if (!args||(argslen!=sizeof(struct modal_args_dialogue))) return -1;
  const struct modal_args_dialogue *ARGS=args;
  MODAL->skip_fade_out=ARGS->skip_fade_out;
  MODAL->bgcolor=ARGS->bgcolor;
  MODAL->texid=font_render_to_texture(0,g.font,ARGS->text,ARGS->textc,WLIMIT,FBH,ARGS->fgcolor);
  egg_texture_get_size(&MODAL->texw,&MODAL->texh,MODAL->texid);
  if (ARGS->captionc>0) {
    MODAL->ctexid=font_render_to_texture(0,g.tinyfont,ARGS->caption,ARGS->captionc,WLIMIT,6,ARGS->captioncolor);
    egg_texture_get_size(&MODAL->ctexw,&MODAL->ctexh,MODAL->ctexid);
  }
  if (ARGS->speaker) dialogue_position_world_meters(modal,ARGS->speaker->x,ARGS->speaker->y);
  else if (ARGS->speakerx>0.0) dialogue_position_world_meters(modal,ARGS->speakerx,ARGS->speakery);
  else if (ARGS->screenx>0) dialogue_position_screen_pixels(modal,ARGS->screenx,ARGS->screeny);
  else dialogue_position_default(modal);
  
  if (ARGS->skip_fade_in) {
    MODAL->transition=0;
    MODAL->blotter=1.0;
  }
  
  sfx(dialogue_begin);
  
  return 0;
}

/* Update.
 */
 
static void _dialogue_update(struct modal *modal,double elapsed) {

  if (g.game) g.game->playtime+=elapsed;

  if (MODAL->transition>0) {
    if ((MODAL->blotter+=2.000*elapsed)>=1.0) MODAL->blotter=1.0;
  } else if (MODAL->transition<0) {
    if (MODAL->skip_fade_out||((MODAL->blotter-=2.000*elapsed)<=0.0)) {
      MODAL->blotter=0.0;
      modal->defunct=1;
      return;
    }
  }

  if (MODAL->blackout) {
    if (!(g.input&EGG_BTN_SOUTH)) MODAL->blackout=0;
  } else {
    if (
      ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH))||
      ((g.input&EGG_BTN_WEST)&&!(g.pvinput&EGG_BTN_WEST))
    ) {
      if (MODAL->transition>=0) {
        MODAL->transition=-1;
        modal->capture=0;
        sfx(dialogue_end);
      }
    }
  }
}

/* Render.
 */
 
static void _dialogue_render(struct modal *modal) {
  int alpha=(int)(MODAL->blotter*192.0);
  if (alpha>0) {
    if (alpha>0xff) alpha=0xff;
    graf_fill_rect(&g.graf,0,0,FBW,FBH,0x00000000|alpha);
  }
  if (MODAL->transition<0) return; // Dismissing, render only the blotter.
  
  graf_fill_rect(&g.graf,MODAL->boxx,MODAL->boxy,MODAL->boxw,MODAL->boxh,MODAL->bgcolor);
  if (MODAL->ctexh) {
    graf_fill_rect(&g.graf,MODAL->boxx,MODAL->boxy-MODAL->ctexh-3,MODAL->ctexw+4,MODAL->ctexh+3,MODAL->bgcolor);
  }
  graf_set_input(&g.graf,MODAL->texid);
  graf_decal(&g.graf,MODAL->texx,MODAL->texy,0,0,MODAL->texw,MODAL->texh);
  if (MODAL->ctexh) {
    graf_set_input(&g.graf,MODAL->ctexid);
    graf_decal(&g.graf,MODAL->boxx+2,MODAL->boxy-MODAL->ctexh-1,0,0,MODAL->ctexw,MODAL->ctexh);
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_dialogue={
  .name="dialogue",
  .objlen=sizeof(struct modal_dialogue),
  .del=_dialogue_del,
  .init=_dialogue_init,
  .update=_dialogue_update,
  .render=_dialogue_render,
};

/* Generate modal for a witness's dialogue.
 */
 
struct modal *begin_witness_dialogue(struct game *game,struct whodun_suspect *suspect,struct sprite *witness,int skip_fade_in,int variation) {

  // Acquire the text.
  char msg[256];
  int msgc=whodun_compose_text(
    msg,sizeof(msg),
    game->whodun,
    suspect,
    variation,
    game
  );
  if ((msgc<0)||(msgc>sizeof(msg))) return 0; // sic "<0", zero itself is a perfectly legal message.
  
  // Also the suspect's name, for a caption.
  const char *name=0;
  int namec=text_get_string(&name,1,suspect->name);
  
  // Record the clue. (maybe shouldn't be our problem? but this is a convenient spot for it).
  game_record_clue(game,msg,msgc,sprite_witness_get_canonical_spriteid(witness));
  suspect->visited=1;
  
  // Pass to a new modal.
  struct modal_args_dialogue args={
    .text=msg,
    .textc=msgc,
    .fgcolor=0xffffffff,
    .bgcolor=0x000000ff,
    .speaker=witness,
    .caption=name,
    .captionc=namec,
    .captioncolor=0xffff00ff,
    .skip_fade_in=skip_fade_in,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return 0;
  
  return modal;
}
