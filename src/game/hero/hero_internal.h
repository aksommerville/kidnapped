#ifndef HERO_INTERNAL_H
#define HERO_INTERNAL_H

#include "game/kidnapped.h"

struct sprite_hero {
  struct sprite hdr;
  int push_in_progress;
  int action;
  int action_spriteid;
  int indx,indy; // Tracks dpad state.
  int facedx,facedy; // Most recent motion. Never zero.
  double animclock;
  int animframe;
  double pushing;
  double footfallclock;
  uint8_t pickup_tileid;
  double pickup_clock;
};

#define SPRITE ((struct sprite_hero*)sprite)

#endif
