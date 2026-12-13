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
  if (!(g.midfont=font_new())) return -1;
  if (font_add_image(g.midfont,RID_image_midfont,0x0020)<0) return -1;
  if (!(g.monofont=font_new())) return -1;
  if (font_add_image(g.monofont,RID_image_monofont,0x0020)<0) return -1;

  srand_auto();
  
  //srand(0x6b1985c1);
  uint32_t seed=get_rand_seed();
  fprintf(stderr,"%s: Random seed 0x%08x\n",__func__,seed);
  
  /* XXX Generate all possible clues for inspection.
   * Not the garbage clues, or mangled by a trick, just the general assembled ones.
   * ...looking good. The only weird ones now are "none shirt" and "none pants", which are actually never used (for decency's sake!)
  {
    struct whodun_config config={.suspectc=12};
    struct whodun *whodun=whodun_new(&config);
    struct game game={.whodun=whodun};
    whodun->suspectv[0].cluec=1;
    whodun->suspectv[0].cluev[0].suspectid=SUSPECTID_CULPRIT;
    int prop=0; for (;prop<=5;prop++) {
      whodun->suspectv[0].cluev[0].propid=prop;
      int proptop;
      if ((prop==PROP_GENDER)||(prop==PROP_BUILD)) proptop=1;
      else proptop=7;
      int value=0; for (;value<=proptop;value++) {
        whodun->suspectv[0].cluev[0].value=value;
        int suspectid=0; for (;suspectid<2;suspectid++) { // Some have alternate phrasings per speaker's suspectid.
          whodun->suspectv[0].suspectid=suspectid;
          int negative=0; for (;negative<2;negative++) {
            whodun->suspectv[0].cluev[0].negative=negative;
            // Not iterating (variation). It's only meaningful when tricks in play.
            char msg[256];
            int msgc=whodun_compose_text(msg,sizeof(msg),whodun,whodun->suspectv,0,&game);
            if ((msgc<1)||(msgc>sizeof(msg))) {
              fprintf(stderr,"!!! (%d,%d,%d,%d) msgc=%d\n",prop,value,suspectid,negative,msgc);
            } else {
              fprintf(stderr,"%.*s\n",msgc,msg);
            }
          }
        }
      }
    }
    whodun_del(whodun);
    return -1;
  }
  /**/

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
  } else { // Begin pause if there's no capture modal.
    // It's important to check for capture and not just defunct or (modalc==0) because we DO want to be pausable while a dialogue is dismissing.
    int have_capture=0;
    int i=g.modalc;
    struct modal **p=g.modalv;
    for (;i-->0;p++) {
      modal=*p;
      if (modal->capture&&!modal->defunct) {
        have_capture=1;
        break;
      }
    }
    if (!have_capture) {
      modal=modal_spawn(&modal_type_pause,0,0);
    }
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
    int x=8;
    int y=FBH-8;
    if (min>=10) graf_tile(&g.graf,x,y,'0'+min/10,0); x+=8;
    graf_tile(&g.graf,x,y,'0'+min%10,0); x+=8;
    if (ms<750) graf_tile(&g.graf,x,y,':',0); x+=8;
    graf_tile(&g.graf,x,y,'0'+sec/10,0); x+=8;
    graf_tile(&g.graf,x,y,'0'+sec%10,0);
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

void kidnapped_sfx(int rid) {
  
  /* Drop defunct blackouts and check whether this one is already blacked out.
   */
  double now=egg_time_real();
  double old_enough=now-0.050; // No faster than 20 Hz.
  struct sfx_blackout *blackout=g.sfx_blackoutv+g.sfx_blackoutc-1;
  int i=g.sfx_blackoutc;
  for (;i-->0;blackout--) {
    if (blackout->when<=old_enough) {
      g.sfx_blackoutc--;
      memmove(blackout,blackout+1,sizeof(struct sfx_blackout)*(g.sfx_blackoutc-i));
    } else if (blackout->rid==rid) {
      return; // Too soon.
    }
  }
  
  /* If we have too many blackouts, it means we have too many sounds playing.
   * Nix the new one.
   */
  if (g.sfx_blackoutc>=SFX_BLACKOUT_LIMIT) return;
  blackout=g.sfx_blackoutv+g.sfx_blackoutc++;
  blackout->rid=rid;
  blackout->when=now;
  
  egg_play_sound(rid,1.000,0.000);
}
