#ifndef HERO_INTERNAL_H
#define HERO_INTERNAL_H

#include "game/kidnapped.h"

struct sprite_hero {
  struct sprite hdr;
  int push_in_progress;
  int action;
  int action_spriteid;
};

#define SPRITE ((struct sprite_hero*)sprite)

#endif
