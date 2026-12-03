#include "hero_internal.h"

/* Trigger action, main entry point.
 */
 
void hero_trigger_action(struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return;
  if (!SPRITE->action||!SPRITE->action_spriteid) {
    //TODO rejection?
    return;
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
