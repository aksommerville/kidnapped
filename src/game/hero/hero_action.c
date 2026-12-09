#include "hero_internal.h"

/* Am I looking at some sprite?
 */
 
struct sprite *sprite_hero_looking_at(struct sprite *sprite,int (*filter)(struct sprite *sprite,void *userdata),void *userdata) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return 0;
  
  // If we've already queued something up, return it.
  // This is relevant for when action_spriteid gets set by _hero_bump.
  if (SPRITE->action&&SPRITE->action_spriteid) {
    struct sprite *target=sprite_by_id(sprite->game,SPRITE->action_spriteid);
    if (target) return target;
  }
  
  // Search in my last direction of motion.
  double x=sprite->x+SPRITE->facedx;
  double y=sprite->y+SPRITE->facedy;
  struct sprite **otherp=sprite->game->spritev;
  int i=sprite->game->spritec;
  for (;i-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->defunct) continue;
    if (other==sprite) continue;
    double dx=other->x-x;
    if ((dx<-0.400)||(dx>0.400)) continue;
    double dy=other->y-y;
    if ((dy<-0.400)||(dy>0.400)) continue;
    if (filter&&!filter(other,userdata)) continue;
    return other;
  }
  return 0;
}

/* Populate (action,action_spriteid) if there's something actionable in front of us.
 */
 
static int possible_context(struct sprite *sprite,void *userdata) {
  if (!sprite->type->get_context_action) return 0;
  return 1;
}
 
static void hero_force_action_context(struct sprite *sprite) {
  struct sprite *other=sprite_hero_looking_at(sprite,possible_context,0);
  if (!other||!other->type->get_context_action) return;
  if (SPRITE->action=other->type->get_context_action(other,sprite)) {
    SPRITE->action_spriteid=other->spriteid;
  }
}

/* Trigger action, main entry point.
 */
 
void hero_trigger_action(struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return;
  // If no action is armed, do a more invasive check, maybe there's something interactable right in front of us.
  if (!SPRITE->action||!SPRITE->action_spriteid) {
    hero_force_action_context(sprite);
    if (!SPRITE->action||!SPRITE->action_spriteid) return;
  }
  struct sprite *target=sprite_by_id(sprite->game,SPRITE->action_spriteid);
  if (!target) return;
  if (target->type->context_action) {
    target->type->context_action(target,SPRITE->action,sprite);
    SPRITE->action=0;
    SPRITE->action_spriteid=0;
  } else {
    // Will there be generic activation too, for targets that don't do it?
  }
}
