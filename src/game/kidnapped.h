#ifndef EGG_GAME_MAIN_H
#define EGG_GAME_MAIN_H

#include "egg/egg.h"
#include "util/stdlib/egg-stdlib.h"
#include "util/graf/graf.h"
#include "util/font/font.h"
#include "util/res/res.h"
#include "util/text/text.h"
#include "egg_res_toc.h"
#include "shared_symbols.h"
#include "map.h"
#include "modal/modal.h"
#include "sprite/sprite.h"
#include "whodun/whodun.h"
#include "game.h"

#define FBW 320
#define FBH 192

extern struct g {
  void *rom;
  int romc;
  struct graf graf;
  struct font *font;
  struct font *tinyfont;
  struct font *midfont; // man i gotta make up my mind...
  int input,pvinput;
  uint8_t physics[256]; // tilesheet:world; all terrain on the one tilesheet.
  struct rom_entry *resv;
  int resc,resa;
  struct map *mapv;
  int mapc,mapa;
  int framec;
  int song_playing;
  
  // The game is not a modal. Maybe it should be? But main.c treats it as a general no-modals fallback.
  struct game *game; // Corresponds to one campaign of play. Globals, etc. Does not exist at Hello.
  struct modal **modalv;
  int modalc,modala;
  
  // Lazy cache of sprites' principal tile. We need this for the things page in the pause menu.
  // Only the first 255 sprites can participate. If we have more sprites than that, god help us.
  uint8_t tileid_for_spriteidv[256];
} g;

int res_init();
int res_search(int tid,int rid);
int res_get(void *dstpp,int tid,int rid);

void play_song(int rid);

uint8_t tileid_for_spriteid(int spriteid);

#endif
