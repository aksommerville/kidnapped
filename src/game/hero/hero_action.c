#include "hero_internal.h"

/* Populate (action,action_spriteid) if there's something actionable in front of us.
 */
 
static void hero_force_action_context(struct sprite *sprite) {
  double x=sprite->x+SPRITE->facedx;
  double y=sprite->y+SPRITE->facedy;
  struct sprite **otherp=sprite->game->spritev;
  int i=sprite->game->spritec;
  for (;i-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->defunct) continue;
    double dx=other->x-x;
    if ((dx<-0.400)||(dx>0.400)) continue;
    double dy=other->y-y;
    if ((dy<-0.400)||(dy>0.400)) continue;
    if (!other->type->get_context_action) continue;
    if (SPRITE->action=other->type->get_context_action(other,sprite)) {
      SPRITE->action_spriteid=other->spriteid;
      return;
    }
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
