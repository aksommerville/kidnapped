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

#define SFX_BLACKOUT_LIMIT 8

extern struct g {
  void *rom;
  int romc;
  struct graf graf;
  struct font *font;
  struct font *tinyfont;
  struct font *midfont; // man i gotta make up my mind...
  struct font *monofont;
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
  
  struct sfx_blackout {
    int rid;
    double when; // egg_time_real(), when it played.
  } sfx_blackoutv[SFX_BLACKOUT_LIMIT];
  int sfx_blackoutc;
} g;

int res_init();
int res_search(int tid,int rid);
int res_get(void *dstpp,int tid,int rid);

void play_song(int rid);
void kidnapped_sfx(int rid);
#define sfx(tag) kidnapped_sfx(RID_sound_##tag)

uint8_t tileid_for_spriteid(int spriteid);

// difficulty.c
int difficulty_suspectc(int dif);
int difficulty_extra_clues(int dif); // Whodun can add redundant clues after it's solvable, to nerf the puzzle.
void difficulty_world_size(int *colc,int *rowc,int dif); // In screens, not meters.
int difficulty_can_use_password_troll(int dif); // If yes, we should only play it once per game.
int difficulty_can_use_gags(int dif); // Nonzero if any gags at all might be in play; game can short-circuit early if not.
int difficulty_can_use_signs(int dif); // Maybe at higher difficulty we don't give hints? Signs are static, they don't really help after the first time if at all.
int difficulty_bribec(int dif); // Max count of witnesses demanding payment.
int difficulty_abroadc(int dif); // Max count of encrypted witnesses.
int difficulty_quantumc(int dif); // Max count of quantum-entangled witnesses (pairs).
int difficulty_can_use_elsewhere(int dif); // The "meet me by the tree" gag never gets played more than once, a technical limit.
int difficulty_nunc(int dif); // Max count of nuns.
int difficulty_get_abroadish_positions(int *dstv,int dsta,int dif); // 0..5 at the limit
int difficulty_can_use_extra_entangle_hint(int dif);

#endif
