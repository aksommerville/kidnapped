#include "game/kidnapped.h"

/* Delete modal.
 */
 
void modal_del(struct modal *modal) {
  if (!modal) return;
  if (modal->type->del) modal->type->del(modal);
  free(modal);
}

/* New modal.
 */
 
struct modal *modal_new(const struct modal_type *type,const void *args,int argslen) {
  if (!type||(argslen<0)||(argslen&&!args)) return 0;
  struct modal *modal=calloc(1,type->objlen);
  if (!modal) return 0;
  modal->type=type;
  if (type->init&&(type->init(modal,args,argslen)<0)) {
    modal_del(modal);
    return 0;
  }
  return modal;
}

/* Spawn.
 */

struct modal *modal_spawn(const struct modal_type *type,const void *args,int argslen) {
  struct modal *modal=modal_new(type,args,argslen);
  if (!modal) return 0;
  if (g.modalc>=g.modala) {
    int na=g.modala+8;
    if (na>INT_MAX/sizeof(void*)) { modal_del(modal); return 0; }
    void *nv=realloc(g.modalv,sizeof(void*)*na);
    if (!nv) { modal_del(modal); return 0; }
    g.modalv=nv;
    g.modala=na;
  }
  g.modalv[g.modalc++]=modal;
  return modal;
}

/* Stack accessors.
 */
 
struct modal *topmost_modal() {
  // It's just narrowly not (g.modalv[g.modalc-1]); we need to skip defunct modals.
  int i=g.modalc;
  while (i-->0) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    return modal;
  }
  return 0;
}
 
struct modal *topmost_modal_of_type(const struct modal_type *type) {
  int i=g.modalc;
  while (i-->0) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    if (modal->type==type) return modal;
  }
  return 0;
}

void modals_drop_all() {
  int i=g.modalc;
  while (i-->0) {
    g.modalv[i]->defunct=1;
  }
}

int modals_should_suppress_clock() {
  int i=g.modalc;
  while (i-->0) {
    struct modal *modal=g.modalv[i];
    if (modal->type==&modal_type_hello) return 1;
    if (modal->type==&modal_type_gameover) return 1;
  }
  return 0;
}

/* Update entire modal stack.
 */

int modals_update(double elapsed) {
  int i,result=0;
  
  // If there are no modals and no game, spin up the Hello modal.
  if (!g.modalc&&!g.game) {
    // Hello does work right now but it's just a dummy. Change this once it's ready. During heavy dev, I'd rather start the game right away anyhow.
    fprintf(stderr,"%s:%d:TODO: Spawn Hello. Starting game instead.\n",__FILE__,__LINE__);
    g.game=game_new();
    //modal_spawn(&modal_type_hello,0,0);
  }
  
  // Update down to the first "interactive".
  for (i=g.modalc;i-->0;) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    int capture=modal->capture; // Sample (capture) before updating. If they change during the update, we want the before value.
    if (modal->type->update) modal->type->update(modal,elapsed);
    if (capture) { // Don't update anything below. And tell our caller.
      result=1;
      break;
    }
  }
  
  // Remove any defunct modals.
  for (i=g.modalc;i-->0;) {
    struct modal *modal=g.modalv[i];
    if (!modal->defunct) continue;
    g.modalc--;
    memmove(g.modalv+i,g.modalv+i+1,sizeof(void*)*(g.modalc-i));
    modal_del(modal);
  }
  return result;
}

/* Render entire modal stack.
 */
 
void modals_render(int bgpresent) {

  // Find the lowest opaque modal.
  int opaquep=-1,i=g.modalc;
  while (i-->0) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    if (modal->opaque) {
      opaquep=i;
      break;
    }
  }
  
  // If nothing is opaque and no external background was rendered, black it out.
  if (opaquep<0) {
    opaquep=0;
    if (!bgpresent) graf_fill_rect(&g.graf,0,0,FBW,FBH,0x000000ff);
  }
  
  // Render modals from (opaquep) up.
  for (i=opaquep;i<g.modalc;i++) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    if (modal->type->render) modal->type->render(modal);
  }
}

/* Test framebuffer overwrite.
 */
 
int modals_will_overwrite_framebuffer() {
  int i=g.modalc;
  while (i-->0) {
    struct modal *modal=g.modalv[i];
    if (modal->defunct) continue;
    if (modal->opaque) return 1;
  }
  return 0;
}
