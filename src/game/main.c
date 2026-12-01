#include "kidnapped.h"

struct g g={0};

/* Quit.
 */

void egg_client_quit(int status) {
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

  srand_auto();

  //TODO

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
  //TODO
}

/* Render.
 */

void egg_client_render() {
  graf_reset(&g.graf);
  //TODO
  graf_flush(&g.graf);
}
