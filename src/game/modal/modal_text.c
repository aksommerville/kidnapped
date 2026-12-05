#include "game/kidnapped.h"

struct modal_text {
  struct modal hdr;
  void (*cb)(struct modal *modal,int result,const char *text,int textc);
  void *userdata;
};

#define MODAL ((struct modal_text*)modal)

/* Cleanup.
 */
 
static void _text_del(struct modal *modal) {
}

/* Init.
 */
 
static int _text_init(struct modal *modal,const void *args,int argslen) {
  if (!args||(argslen!=sizeof(struct modal_args_text))) return -1;
  const struct modal_args_text *ARGS=args;
  modal->opaque=0;
  modal->capture=1;
  MODAL->cb=ARGS->cb;
  MODAL->userdata=ARGS->userdata;
  return 0;
}

/* Update.
 */
 
static void _text_update(struct modal *modal,double elapsed) {
}

/* Render.
 */
 
static void _text_render(struct modal *modal) {
  graf_fill_rect(&g.graf,0,0,FBW,FBH,0x00ffff80);
}

/* Type definition.
 */
 
const struct modal_type modal_type_text={
  .name="text",
  .objlen=sizeof(struct modal_text),
  .del=_text_del,
  .init=_text_init,
  .update=_text_update,
  .render=_text_render,
};

/* Accessors.
 */

void *modal_text_get_userdata(const struct modal *modal) {
  if (!modal||(modal->type!=&modal_type_text)) return 0;
  return MODAL->userdata;
}
