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

  srand_auto();

  //TODO Hello
  if (!(g.game=game_new())) return -1;

  return 0;
}

/* Notify.
 */

void egg_client_notify(int k,int v) {
}

/* Update.
 */

void egg_client_update(double elapsed) {
  g.pvinput=g.input;
  g.input=egg_input_get_one(0);
  if (g.input!=g.pvinput) {
  }
  
  //XXX TEMP dpad to scroll camera
  if (g.game) {
    const double speed=6.0;
    switch (g.input&(EGG_BTN_LEFT|EGG_BTN_RIGHT)) {
      case EGG_BTN_LEFT: g.game->herox-=speed*elapsed; break;
      case EGG_BTN_RIGHT: g.game->herox+=speed*elapsed; break;
    }
    switch (g.input&(EGG_BTN_UP|EGG_BTN_DOWN)) {
      case EGG_BTN_UP: g.game->heroy-=speed*elapsed; break;
      case EGG_BTN_DOWN: g.game->heroy+=speed*elapsed; break;
    }
  }
  
  if (g.game) {
    game_update(g.game,elapsed);
  }
}

/* Render.
 */

void egg_client_render() {
  graf_reset(&g.graf);
  if (g.game) {
    game_render(g.game);
  }
  graf_flush(&g.graf);
}
