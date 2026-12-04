#include "game/kidnapped.h"

struct modal_gameover {
  struct modal hdr;
  int suspectid_arrested;
  int victory; // Did we arrest the right guy?
  double blackout;
};

#define MODAL ((struct modal_gameover*)modal)

/* Cleanup.
 */
 
static void _gameover_del(struct modal *modal) {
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
  
  play_song(RID_song_dust_devil);
  
  return 0;
}

/* Update.
 */
 
static void _gameover_update(struct modal *modal,double elapsed) {
  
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
  }
}

/* Render.
 */
 
static void _gameover_render(struct modal *modal) {
  uint32_t bgcolor=MODAL->victory?0x008000ff:0x800000ff;
  graf_fill_rect(&g.graf,0,0,FBW,FBH,bgcolor);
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
