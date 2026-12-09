#include "game/kidnapped.h"

struct sprite_fruit {
  struct sprite hdr;
  double dx,dy;
  double bottom;
  int next_spriteid;
  int next_is_thing;
};

#define SPRITE ((struct sprite_fruit*)sprite)

/* Init.
 */
 
static int _fruit_init(struct sprite *sprite) {

  // Get my tileid from the sprite we turn into.
  SPRITE->next_spriteid=(sprite->argv[1]<<8)|sprite->argv[2];
  const void *serial=0;
  int serialc=res_get(&serial,EGG_TID_sprite,SPRITE->next_spriteid);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)<0) return -1;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    switch (cmd.opcode) {
      case CMD_sprite_type: {
          int t=(cmd.arg[0]<<8)|cmd.arg[1];
          if (t==NS_sprtype_thing) SPRITE->next_is_thing=1;
        } break;
      case CMD_sprite_tile: {
          sprite->tileid=cmd.arg[0];
          sprite->xform=cmd.arg[1];
        } break;
    }
  }
  
  int d=(int8_t)(sprite->argv[0]);
  SPRITE->dx=(double)d;
  SPRITE->dy=-1.0-((rand()&0xffff)*1.0)/65535.0;
  SPRITE->bottom=sprite->y+1.0;
  return 0;
}

/* Update.
 */
 
static void _fruit_update(struct sprite *sprite,double elapsed) {
  sprite->x+=SPRITE->dx*elapsed;
  sprite->y+=SPRITE->dy*elapsed;
  if (sprite->y>=SPRITE->bottom) {
    if (SPRITE->dy>0.0) {
      SPRITE->dy*=-0.500;
    }
    if (SPRITE->dy>=-1.0) { // Going slow, let's finish.
      sprite->defunct=1;
      struct sprite *next=sprite_spawn(sprite->game,sprite->x,sprite->y,SPRITE->next_spriteid,0,0,0,0);
      if (next) {
        sprite_force_legal_position(next);
      }
      return;
    }
  } else {
    SPRITE->dy+=8.0*elapsed;
  }
  
  /* If we're very near the hero, and our next sprite is a thing (as opposed to chalkboard), convert immediately.
   * The idea is you can catch fruit in the air.
   * But we don't do the things logic; let sprite_thing handle that.
   */
  if (SPRITE->next_is_thing&&sprite->game->hero) {
    const double thresh=0.400; // A little narrower than sprite_thing's threshold, to be on the safe side.
    double dx=sprite->game->hero->x-sprite->x;
    double dy=sprite->game->hero->y-sprite->y;
    if ((dx>=-thresh)&&(dx<=thresh)&&(dy>=-thresh)&&(dy<=thresh)) {
      // No need for sprite_force_legal_position() because this is only for things, not chalkboards.
      if (sprite_spawn(sprite->game,sprite->x,sprite->y,SPRITE->next_spriteid,0,0,0,0)) {
        sprite->defunct=1;
      }
    }
  }
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_fruit={
  .name="fruit",
  .objlen=sizeof(struct sprite_fruit),
  .init=_fruit_init,
  .update=_fruit_update,
};

/* Public accessors.
 */
 
int sprite_fruit_get_final_rid(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_fruit)) return 0;
  return SPRITE->next_spriteid;
}
