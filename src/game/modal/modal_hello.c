#include "game/kidnapped.h"

struct modal_hello {
  struct modal hdr;
  int blackout;
};

#define MODAL ((struct modal_hello*)modal)

/* Cleanup.
 */
 
static void _hello_del(struct modal *modal) {
}

/* Init.
 */
 
static int _hello_init(struct modal *modal,const void *args,int argslen) {
  modal->opaque=1;
  modal->capture=1;
  MODAL->blackout=1;
  play_song(RID_song_dust_devil);
  return 0;
}

/* Update.
 */
 
static void _hello_update(struct modal *modal,double elapsed) {
  if (MODAL->blackout) {
    if (!(g.input&(EGG_BTN_SOUTH|EGG_BTN_AUX1))) MODAL->blackout=0;
  } else {
    if (
      ((g.input&EGG_BTN_SOUTH)&&!(g.pvinput&EGG_BTN_SOUTH))||
      ((g.input&EGG_BTN_AUX1)&&!(g.pvinput&EGG_BTN_AUX1))
    ) {
      // Dismiss me and create the game.
      modal->defunct=1;
      game_del(g.game);
      if (!(g.game=game_new())) {
        fprintf(stderr,"ERROR: Failed to instantiate game.\n");
        egg_terminate(1);
      }
      // Game needs an update to establish its camera bounds.
      // There must be better ways to handle this, but meh. Just fake an update.
      game_update(g.game,0.016666);
    }
  }
}

/* Render.
 */
 
static void _hello_render(struct modal *modal) {
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x804000ff);//TODO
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
