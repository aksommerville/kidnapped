#include "game/kidnapped.h"

struct sprite_leaf {
  struct sprite hdr;
  double dx,dy;
  double ttl;
};

#define SPRITE ((struct sprite_leaf*)sprite)

/* Init.
 */
 
static int _leaf_init(struct sprite *sprite) {
  if (rand()&1) sprite->tileid++;
  sprite->xform=rand()&7;
  SPRITE->dx=(int8_t)sprite->argv[0];
  SPRITE->dy=-1.0-((rand()&0xffff)*1.0)/65535.0;
  SPRITE->ttl=1.0;
  return 0;
}

/* Update.
 */
 
static void _leaf_update(struct sprite *sprite,double elapsed) {
  if ((SPRITE->ttl-=elapsed)<=0.0) {
    sprite->defunct=1;
  }
  sprite->x+=SPRITE->dx*elapsed;
  sprite->y+=SPRITE->dy*elapsed;
  SPRITE->dy+=6.0*elapsed;
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_leaf={
  .name="leaf",
  .objlen=sizeof(struct sprite_leaf),
  .init=_leaf_init,
  .update=_leaf_update,
};
