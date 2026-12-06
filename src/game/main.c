#include "kidnapped.h"

struct g g={0};

/* Quit.
 */

void egg_client_quit(int status) {
  game_del(g.game);
  g.game=0;
}

/* Init.
 */

int egg_client_init() {

  int fbw=0,fbh=0;
  egg_texture_get_size(&fbw,&fbh,1);
  if ((fbw!=FBW)||(fbh!=FBH)) {
    fprintf(stderr,"Framebuffer size mismatch! metadata=%dx%d header=%dx%d\n",fbw,fbh,FBW,FBH);
    return -1;
  }

  g.romc=egg_rom_get(0,0);
  if (!(g.rom=malloc(g.romc))) return -1;
  egg_rom_get(g.rom,g.romc);
  text_set_rom(g.rom,g.romc);
  if (res_init()<0) return -1;
  
  if (!(g.font=font_new())) return -1;
  if (font_add_image(g.font,RID_image_font9_0020,0x0020)<0) return -1;
  if (!(g.tinyfont=font_new())) return -1;
  if (font_add_image(g.tinyfont,RID_image_tinyfont,0x0020)<0) return -1;

  srand_auto();
  
  //srand(0x6b14af6c);
  uint32_t seed=get_rand_seed();
  fprintf(stderr,"%s: Random seed 0x%08x\n",__func__,seed);

  //TODO Hello
  //if (!(g.game=game_new())) return -1;
  
  /* XXX Dump the generated whodun.
   */
  if (g.game) {
    fprintf(stderr,"Generated puzzle with %d suspects:\n",g.game->whodun->suspectc);
    struct whodun_suspect *s=g.game->whodun->suspectv;
    int i=g.game->whodun->suspectc;
    for (;i-->0;s++) {
      const char *name=0;
      int namec=text_get_string(&name,1,s->name);
      fprintf(stderr,
        "  %.*s: hair=%d shirt=%d pants=%d shoes=%d build=%d gender=%d honesty=%d\n",
        namec,name,s->propv[PROP_HAIRCOLOR],s->propv[PROP_SHIRTCOLOR],s->propv[PROP_PANTSCOLOR],s->propv[PROP_SHOESCOLOR],s->propv[PROP_BUILD],s->propv[PROP_GENDER],s->propv[PROP_HONESTY]
      );
    }
    fprintf(stderr,"Clues:\n");
    for (s=g.game->whodun->suspectv,i=g.game->whodun->suspectc;i-->0;s++) {
      char tmp[256];
      int tmpc=whodun_compose_text(tmp,sizeof(tmp),g.game->whodun,s,0,g.game);
      if ((tmpc<0)||(tmpc>sizeof(tmp))) fprintf(stderr,"  !!!ERROR!!!\n");
      else fprintf(stderr,"  \"%.*s\"\n",tmpc,tmp);
    }
  }

  return 0;
}

/* Notify.
 */

void egg_client_notify(int k,int v) {
}

/* Toggle pause menu.
 */
 
static void toggle_pause() {
  if (!g.game) return; // Nothing to pause...
  struct modal *modal=topmost_modal_of_type(&modal_type_pause);
  if (modal) {
    if (modal==topmost_modal()) {
      modal_pause_dismiss(modal);
    } else {
      // eg if you have a Things sub-modal open; ignore the Start stroke.
    }
  } else {
    modal=modal_spawn(&modal_type_pause,0,0);
  }
}

/* Trigger activation for hero sprite, if no modal present.
 */
 
static void activate() {
  if (g.modalc) return;
  struct sprite *hero=game_get_hero(g.game);
  if (hero) {
    hero_trigger_action(hero);
  }
}

/* Update.
 */

void egg_client_update(double elapsed) {
  g.pvinput=g.input;
  g.input=egg_input_get_one(0);
  if (g.input!=g.pvinput) {
    if ((g.input&EGG_BTN_AUX1)&&!(g.pvinput&EGG_BTN_AUX1)) toggle_pause();
    if ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH)) activate();
  }
  if (modals_update(elapsed)) {
    // A modal is in control. Leave it be.
  } else if (g.game) {
    game_update(g.game,elapsed);
  } else {
    fprintf(stderr,"%s:%d: Who's driving the bus?\n",__FILE__,__LINE__);
    egg_terminate(1);
  }
}

/* Render.
 */

void egg_client_render() {
  g.framec++;
  graf_reset(&g.graf);
  int bgpresent=0;
  if (g.game&&!modals_will_overwrite_framebuffer()) {
    game_render(g.game);
    bgpresent=1;
  }
  modals_render(bgpresent);
  
  /* Clock is special. I want to draw it above any modals, so users understand it keeps running.
   * Don't draw if there's a gameover or hello modal in play. (g.game) can exist at those times.
   */
  if (g.game&&!modals_should_suppress_clock()) {
    int ms=(int)(g.game->playtime*1000.0);
    if (ms<0) ms=0;
    int sec=ms/1000; ms%=1000;
    int min=sec/60; sec%=60;
    if (min>99) {
      sec=min=99;
      ms=999;
    }
    graf_set_image(&g.graf,RID_image_fonttiles);
    int x=FBW-8;
    int y=FBH-8;
    graf_tile(&g.graf,x,y,'0'+sec%10,0); x-=8;
    graf_tile(&g.graf,x,y,'0'+sec/10,0); x-=8;
    if (ms<750) graf_tile(&g.graf,x,y,':',0); x-=8;
    graf_tile(&g.graf,x,y,'0'+min%10,0); x-=8;
    if (min>=10) graf_tile(&g.graf,x,y,'0'+min/10,0);
  }
  
  graf_flush(&g.graf);
}

/* Audio support.
 */
 
void play_song(int rid) {
  if (rid==g.song_playing) return;
  g.song_playing=rid;
  egg_play_song(1,rid,1,0.500,0.0);
}
