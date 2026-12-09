#include "game/kidnapped.h"

struct sprite_thing {
  struct sprite hdr;
};

#define SPRITE ((struct sprite_thing*)sprite)

/* Cleanup.
 */
 
static void _thing_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _thing_init(struct sprite *sprite) {
  return 0;
}

/* Update.
 */
 
static void _thing_update(struct sprite *sprite,double elapsed) {
  // Get got?
  if (sprite->game->hero) {
    const double thresh=0.500;
    double dx=sprite->game->hero->x-sprite->x;
    double dy=sprite->game->hero->y-sprite->y;
    if ((dx>=-thresh)&&(dx<=thresh)&&(dy>=-thresh)&&(dy<=thresh)) {
      if (game_thingv_add(sprite->game,sprite->rid)>0) {
        sprite->defunct=1;
        sfx(pickup);
        sprite_hero_highlight_pickup(sprite->game->hero,sprite->tileid);
      }
    }
  }
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_thing={
  .name="thing",
  .objlen=sizeof(struct sprite_thing),
  .del=_thing_del,
  .init=_thing_init,
  .update=_thing_update,
};
