#include "game/kidnapped.h"

#define LABEL_LIMIT 5

struct modal_hello {
  struct modal hdr;
  int blackout;
  int difficulty;
  int pepperx,peppery;
  
  struct label {
    int texid;
    int x,y,w,h;
    int blink;
  } labelv[LABEL_LIMIT];
  int labelc;
};

#define MODAL ((struct modal_hello*)modal)

static int g_restore_difficulty=DIFFICULTY_MAX-1;

/* Cleanup.
 */
 
static void _hello_del(struct modal *modal) {
  g_restore_difficulty=MODAL->difficulty;
  struct label *label=MODAL->labelv;
  int i=MODAL->labelc;
  for (;i-->0;label++) {
    egg_texture_del(label->texid);
  }
}

/* Add label.
 * Caller sets (x,y) after.
 */
 
static struct label *hello_add_label(struct modal *modal,const char *src,uint32_t color) {
  if (MODAL->labelc>=LABEL_LIMIT) return 0;
  struct label *label=MODAL->labelv+MODAL->labelc++;
  label->texid=font_render_to_texture(0,g.font,src,-1,FBW,FBH,color);
  egg_texture_get_size(&label->w,&label->h,label->texid);
  return label;
}

/* Init.
 */
 
static int _hello_init(struct modal *modal,const void *args,int argslen) {
  modal->opaque=1;
  modal->capture=1;
  MODAL->blackout=1;
  MODAL->difficulty=g_restore_difficulty;
  
  struct label *label;
  if (!(label=hello_add_label(modal,"Difficulty:",0xffffffff))) return -1;
    label->x=110;
    label->y=140;
    MODAL->pepperx=label->x+label->w+20;
    MODAL->peppery=label->y+(label->h>>1);
  if (!(label=hello_add_label(modal,"Press button to start.",0xffffffff))) return -1;
    label->x=(FBW>>1)-(label->w>>1);
    label->y=155;
    label->blink=1;
  if (!(label=hello_add_label(modal,"By AK Sommerville",0x79abdaff))) return -1;
    label->x=4;
    label->y=FBH-19;
  if (!(label=hello_add_label(modal,"Uplifting Jam #10, December 2026",0x79abdaff))) return -1;
    label->x=4;
    label->y=FBH-10;
  
  play_song(RID_song_dust_devil);
  return 0;
}

/* Move cursor.
 */
 
static void hello_move(struct modal *modal,int dx) {
  MODAL->difficulty+=dx;
  if (MODAL->difficulty<DIFFICULTY_MIN) MODAL->difficulty=DIFFICULTY_MIN;
  else if (MODAL->difficulty>DIFFICULTY_MAX) MODAL->difficulty=DIFFICULTY_MAX;
  else sfx(uimotion);
}

/* Update.
 */
 
static void _hello_update(struct modal *modal,double elapsed) {
  if (MODAL->blackout) {
    if (!(g.input&(EGG_BTN_SOUTH|EGG_BTN_AUX1))) MODAL->blackout=0;
  } else {
  
    if ((g.input&EGG_BTN_LEFT)&&!(g.pvinput&EGG_BTN_LEFT)) hello_move(modal,-1);
    if ((g.input&EGG_BTN_RIGHT)&&!(g.pvinput&EGG_BTN_RIGHT)) hello_move(modal,1);
  
    if (
      ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH))||
      ((g.input&EGG_BTN_AUX1)&&!(g.pvinput&EGG_BTN_AUX1))
    ) {
      // Dismiss me and create the game.
      modal->defunct=1;
      game_del(g.game);
      if (!(g.game=game_new(MODAL->difficulty))) {
        fprintf(stderr,"ERROR: Failed to instantiate game.\n");
        egg_terminate(1);
      }
      sfx(start_game);
      // Game needs an update to establish its camera bounds.
      // There must be better ways to handle this, but meh. Just fake an update.
      game_update(g.game,0.016666);
    }
  }
}

/* Render.
 */
 
static void _hello_render(struct modal *modal) {
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x256aabff);
  graf_set_image(&g.graf,RID_image_title);
  graf_decal(&g.graf,0,10,0,0,320,128);
  
  /* Labels.
   */
  {
    int blinknow=(g.framec&32);
    struct label *label=MODAL->labelv;
    int i=MODAL->labelc;
    for (;i-->0;label++) {
      graf_set_input(&g.graf,label->texid);
      if (label->blink&&blinknow) graf_set_alpha(&g.graf,0x40);
      graf_decal(&g.graf,label->x,label->y,0,0,label->w,label->h);
      if (label->blink&&blinknow) graf_set_alpha(&g.graf,0xff);
    }
  }
  
  /* Difficulty meter.
   */
  {
    graf_set_image(&g.graf,RID_image_sprites);
    const int xspacing=17;
    const int pepperc=DIFFICULTY_MAX-1;;
    int x=MODAL->pepperx;//(FBW>>1)-((xspacing*pepperc)>>1)+(xspacing>>1);
    int y=MODAL->peppery;//FBH>>1;
    int i=0;
    uint8_t firetile=(g.framec&8)?0x94:0x95;
    for (;i<pepperc;i++,x+=xspacing) {
      uint8_t tileid=(i<MODAL->difficulty)?0x85:0x84;
      graf_tile(&g.graf,x,y,tileid,0);
      if (MODAL->difficulty>=DIFFICULTY_MAX) { // The highest level, instead of a fourth pepper, the three peppers are ON FIRE!
        graf_tile(&g.graf,x,y-8,firetile,0);
      }
    }
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_hello={
  .name="hello",
  .objlen=sizeof(struct modal_hello),
  .del=_hello_del,
  .init=_hello_init,
  .update=_hello_update,
  .render=_hello_render,
};
