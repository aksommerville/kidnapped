#include "game/kidnapped.h"

#define SUSPECT_LIMIT 20

struct modal_gameover {
  struct modal hdr;
  int suspectid_arrested;
  int victory; // Did we arrest the right guy?
  double blackout;
  double introclock; // Countdown until we reveal the outcome.
  double afterclock; // Counts up after the reveal.
  
  struct suspect {
    double x;
    double dx;
    uint8_t tileid; // ff,fe=fat,skinny nun. fd=skip
    uint8_t xform;
    int suspectid;
  } suspectv[SUSPECT_LIMIT];
  int suspectc;
  
  char dottext[64];
  int dottextc;
  const char *sustext;
  int sustextc;
  int sustextx;
  
  int goatx;
  uint8_t goattile;
  int escaping;
  uint8_t escape_tileid;
  int escapex;
  
  int msg_texid;
  int msgw,msgh;
};

#define MODAL ((struct modal_gameover*)modal)

/* Cleanup.
 */
 
static void _gameover_del(struct modal *modal) {
  egg_texture_del(MODAL->msg_texid);
}

/* Init.
 */
 
static int _gameover_init(struct modal *modal,const void *args,int argslen) {
  if (!g.game||!g.game->whodun) return -1;
  modal->opaque=1;
  modal->capture=1;
  MODAL->blackout=0.500;
  
  if (!args||(argslen!=sizeof(struct modal_args_gameover))) return -1;
  const struct modal_args_gameover *ARGS=args;
  MODAL->suspectid_arrested=ARGS->suspectid_arrested;
  MODAL->victory=(MODAL->suspectid_arrested==g.game->whodun->culprit);
  MODAL->introclock=3.0;
  
  /* Line up all the suspects.
   */
  double x=100.0-g.game->whodun->suspectc*5.0;
  double dx=10.0;
  struct whodun_suspect *src=g.game->whodun->suspectv;
  int i=g.game->whodun->suspectc;
  for (;i-->0;src++,x+=dx) {
    if (MODAL->suspectc>=SUSPECT_LIMIT) break;
    struct suspect *suspect=MODAL->suspectv+MODAL->suspectc++;
    suspect->x=x;
    suspect->tileid=src->tileid;
    suspect->xform=0; // all facing right initially
    suspect->suspectid=src->suspectid;
    if (src->trick==TRICK_SILENCE) {
      suspect->tileid=(src->propv[PROP_BUILD]==BUILD_FAT)?0xff:0xfe;
    }
  }
  
  /* Generate the dynamic message.
   * NB It won't appear until a few seconds have passed.
   */
  const char *msg=MODAL->victory?"You win!":"You lose!";
  MODAL->msg_texid=font_render_to_texture(0,g.font,msg,-1,FBW,FBH,0xffffffff);
  egg_texture_get_size(&MODAL->msgw,&MODAL->msgh,MODAL->msg_texid);
  
  play_song(0);
  
  return 0;
}

/* Intro: Dot accuses the suspect. Other suspects turn and back away.
 */
 
static void gameover_accuse(struct modal *modal) {

  struct whodun_suspect *nabbed=whodun_suspect_by_id(g.game->whodun,MODAL->suspectid_arrested);
  if (!nabbed) return;
  
  struct text_insertion insv[]={
    {.mode='r',.r={.rid=1,.strix=nabbed->name}},
  };
  MODAL->dottextc=text_format_res(MODAL->dottext,sizeof(MODAL->dottext),1,141,insv,sizeof(insv)/sizeof(insv[0]));
  if ((MODAL->dottextc<1)||(MODAL->dottextc>sizeof(MODAL->dottext))) {
    MODAL->dottext[0]='!';
    MODAL->dottextc=1;
  }
  
  uint8_t xform=0;
  struct suspect *suspect=MODAL->suspectv;
  int i=MODAL->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->suspectid==MODAL->suspectid_arrested) {
      // The target doesn't move and keeps facing right.
      xform=EGG_XFORM_XREV;
    } else if (xform) {
      suspect->xform=xform;
      suspect->dx=10.0;
    } else {
      suspect->xform=0;
      suspect->dx=-10.0;
    }
  }
}

/* Intro: Reveal suspect's guilt.
 */
 
static void gameover_reveal(struct modal *modal) {
  play_song(RID_song_dust_devil);
  MODAL->dottextc=0;
  struct suspect *suspect=MODAL->suspectv;
  int i=MODAL->suspectc;
  for (;i-->0;suspect++) {
    suspect->dx=0.0;
    if (suspect->suspectid==MODAL->suspectid_arrested) {
      MODAL->sustextx=suspect->x;
    }
  }
  
  if (MODAL->victory) {
    MODAL->sustext="You got me!";
    MODAL->sustextc=11;
  } else {
    MODAL->sustext="Nope!";
    MODAL->sustextc=5;
  }
}

/* Lil timed actions.
 */
 
static void gameover_spawn_goat(struct modal *modal) {
  struct suspect *suspect=MODAL->suspectv;
  int i=MODAL->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->suspectid==MODAL->suspectid_arrested) {
      MODAL->goatx=suspect->x+13;
      MODAL->goattile=0x74;
      return;
    }
  }
}

static void gameover_bleat(struct modal *modal) {
  MODAL->goattile=0x75;
  sfx(bleat);
}

static void gameover_escape(struct modal *modal) {
  MODAL->escaping=1;
  struct suspect *suspect=MODAL->suspectv;
  int i=MODAL->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->suspectid==g.game->whodun->culprit) {
      MODAL->escape_tileid=suspect->tileid;
      suspect->tileid=0xfd;
      MODAL->escapex=(int)suspect->x-8;
      break;
    }
  }
}

/* Update.
 */
 
static void _gameover_update(struct modal *modal,double elapsed) {

  if (MODAL->introclock>0.0) {
    MODAL->introclock-=elapsed;
    if (MODAL->introclock<=0.0) {
      gameover_reveal(modal);
    } else if ((MODAL->introclock<=2.0)&&!MODAL->dottextc) {
      gameover_accuse(modal);
    }
  } else {
    MODAL->afterclock+=elapsed;
    if (MODAL->victory) {
      if ((MODAL->afterclock>=1.000)&&!MODAL->goatx) gameover_spawn_goat(modal);
      else if (MODAL->afterclock>4.000) MODAL->goattile=0x74;
      else if ((MODAL->afterclock>3.000)&&(MODAL->goattile==0x74)) gameover_bleat(modal);
    } else {
      if ((MODAL->afterclock>2.0)&&!MODAL->escaping) gameover_escape(modal);
    }
  }
  
  // Slide suspects.
  {
    struct suspect *suspect=MODAL->suspectv;
    int i=MODAL->suspectc;
    for (;i-->0;suspect++) {
      suspect->x+=suspect->dx*elapsed;
    }
  }
  
  // Tick down a blackout initially.
  if (MODAL->blackout>0.0) {
    MODAL->blackout-=elapsed;
    return;
  }
  
  // Then press A or Start to return to Hello.
  if (
    ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH))||
    ((g.input&EGG_BTN_AUX1)&&!(g.pvinput&EGG_BTN_AUX1))
  ) {
    modal->defunct=1;
    modal_spawn(&modal_type_hello,0,0);
    sfx(dialogue_begin);
  }
}

/* Render.
 */
 
static void _gameover_render(struct modal *modal) {
  uint32_t bgcolor;
  if (MODAL->introclock>0.0) bgcolor=0x78797fff;
  else if (MODAL->victory) bgcolor=0x139949ff;
  else bgcolor=0xb22c1eff;
  graf_fill_rect(&g.graf,0,0,FBW,FBH,bgcolor);
  
  const int horizon=160;
  const int spritey=horizon-(NS_sys_tilesize>>1)+1;
  graf_fill_rect(&g.graf,0,horizon,FBW,FBH-horizon,0x75809aff);
  graf_fill_rect(&g.graf,0,horizon,FBW,1,0x000000ff);
  
  /* Suspects.
   */
  graf_set_input(&g.graf,g.game->whodun->texid);
  const struct suspect *suspect=MODAL->suspectv;
  int i=MODAL->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->tileid==0xfd) continue;
    if (suspect->tileid>=0xfe) {
      graf_set_image(&g.graf,RID_image_sprites);
      graf_tile(&g.graf,(int)suspect->x,spritey,(suspect->tileid==0xff)?0x70:0x71,suspect->xform);
      graf_set_input(&g.graf,g.game->whodun->texid);
    } else {
      graf_tile(&g.graf,(int)suspect->x,spritey,suspect->tileid,suspect->xform);
    }
  }
  
  /* Goat.
   */
  if (MODAL->goatx) {
    graf_set_image(&g.graf,RID_image_sprites);
    graf_tile(&g.graf,MODAL->goatx,spritey,MODAL->goattile,0);
  }
  
  /* Dot and Bernadette.
   */
  int dotx=230;
  uint8_t dot_tile=0x00;
  if (MODAL->dottextc) dot_tile=0x03;
  uint8_t victim_tile=0x72;
  if (MODAL->victory&&(MODAL->afterclock>=1.500)) victim_tile=0x82;
  graf_set_image(&g.graf,RID_image_sprites);
  graf_tile(&g.graf,dotx,spritey,dot_tile,EGG_XFORM_XREV);
  graf_tile(&g.graf,dotx+20,spritey,victim_tile,EGG_XFORM_XREV);
  if (victim_tile==0x82) {
    graf_tile(&g.graf,dotx+20,spritey-16,0x92,EGG_XFORM_XREV);
  }
  if (MODAL->dottextc) {
    graf_set_image(&g.graf,RID_image_fonttiles);
    int x=dotx-(MODAL->dottextc*4)+4;
    const char *src=MODAL->dottext;
    for (i=MODAL->dottextc;i-->0;src++,x+=8) {
      graf_tile(&g.graf,x,spritey-NS_sys_tilesize,*src,0);
    }
  }
  
  /* Surrender or repudiation text from the suspect.
   */
  if (MODAL->sustextc) {
    graf_set_image(&g.graf,RID_image_fonttiles);
    int x=MODAL->sustextx-(MODAL->sustextc*4)+4;
    if (x<5) x=5; // Can go OOB left, if it's one of the first suspects. OOB right isn't possible.
    const char *src=MODAL->sustext;
    for (i=MODAL->sustextc;i-->0;src++,x+=8) {
      graf_tile(&g.graf,x,spritey-NS_sys_tilesize,*src,0);
    }
  }
  
  /* Real kidnapper gets away, plus the escapegoat.
   */
  if (MODAL->escaping) {
    int y2=spritey-(MODAL->afterclock-2.0)*40.0;
    int y1=y2-NS_sys_tilesize;
    int y0=y1-NS_sys_tilesize;
    int x0=MODAL->escapex;
    int x1=x0+NS_sys_tilesize;
    if (MODAL->escape_tileid>=0xfe) {
      graf_set_image(&g.graf,RID_image_sprites);
      graf_tile(&g.graf,x0+8,y2-3,(MODAL->escape_tileid==0xff)?0x70:0x71,0);
    } else {
      graf_set_input(&g.graf,g.game->whodun->texid);
      graf_tile(&g.graf,x0+8,y2-3,MODAL->escape_tileid,0);
      graf_set_image(&g.graf,RID_image_sprites);
    }
    graf_tile(&g.graf,x1,y2-5,0x74,0);
    graf_tile(&g.graf,x0,y0,0x76,0);
    graf_tile(&g.graf,x1,y0,0x77,0);
    graf_tile(&g.graf,x0,y1,0x86,0);
    graf_tile(&g.graf,x1,y1,0x87,0);
    graf_tile(&g.graf,x0,y2,0x96,0);
    graf_tile(&g.graf,x1,y2,0x97,0);
  }
  
  /* Five seconds after the reveal, display the final "You win!" or "You lose!"
   */
  if (MODAL->afterclock>=5.0) {
    int dstx=(FBW>>1)-(MODAL->msgw>>1);
    int dsty=(FBH>>1)-(MODAL->msgh>>1);
    graf_set_input(&g.graf,MODAL->msg_texid);
    graf_set_tint(&g.graf,0x000000ff);
    graf_set_alpha(&g.graf,0x80);
    graf_decal(&g.graf,dstx+1,dsty+1,0,0,MODAL->msgw,MODAL->msgh);
    graf_set_tint(&g.graf,0);
    graf_set_alpha(&g.graf,0xff);
    graf_decal(&g.graf,dstx,dsty,0,0,MODAL->msgw,MODAL->msgh);
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_gameover={
  .name="gameover",
  .objlen=sizeof(struct modal_gameover),
  .del=_gameover_del,
  .init=_gameover_init,
  .update=_gameover_update,
  .render=_gameover_render,
};
