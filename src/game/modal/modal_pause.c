#include "game/kidnapped.h"

struct modal_pause {
  struct modal hdr;
  int blackout;
};

#define MODAL ((struct modal_pause*)modal)

/* Cleanup.
 */
 
static void _pause_del(struct modal *modal) {
}

/* Init.
 */
 
static int _pause_init(struct modal *modal,const void *args,int argslen) {
  modal->opaque=0;
  modal->capture=1;
  MODAL->blackout=1;
  return 0;
}

/* Update.
 */
 
static void _pause_update(struct modal *modal,double elapsed) {
  if (MODAL->blackout) {
    if (!(g.input&(EGG_BTN_SOUTH|EGG_BTN_AUX1))) MODAL->blackout=0;
  } else {
  }
}

/* Render.
 */
 
static void _pause_render(struct modal *modal) {
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x000000c0);//TODO blotter
  //TODO the rest of it
}

/* Type definition.
 */
 
const struct modal_type modal_type_pause={
  .name="pause",
  .objlen=sizeof(struct modal_pause),
  .del=_pause_del,
  .init=_pause_init,
  .update=_pause_update,
  .render=_pause_render,
};

/* Dismiss.
 */
 
void modal_pause_dismiss(struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_pause)) return;
  //TODO animate arrival and dismissal
  modal->defunct=1;
}
