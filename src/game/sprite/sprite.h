/* sprite.h
 * Generic sprite framework.
 */
 
#ifndef SPRITE_H
#define SPRITE_H

struct game;
struct sprite;
struct sprite_type;

/* Sprite type.
 *****************************************************************************/
 
struct sprite_type {
  const char *name;
  int objlen;
  void (*del)(struct sprite *sprite);
  
  /* Return <0 or set (sprite->defunct) to abort construction.
   */
  int (*init)(struct sprite *sprite);
  
  /* If present, we call it every frame.
   * It's safe to spawn sprites during update.
   */
  void (*update)(struct sprite *sprite,double elapsed);
  
  /* Implement only if a single tile isn't adequate.
   * We don't know your render bounds, so this gets called even if you're way offscreen.
   * Do not spawn sprites.
   */
  void (*render)(struct sprite *sprite,int x,int y);
  
  /* Some enumerated action for the player's "interact" button.
   */
  int (*get_context_action)(struct sprite *sprite,struct sprite *hero);
  void (*context_action)(struct sprite *sprite,int action,struct sprite *hero);
};

/* Sprite instance.
 ******************************************************************************/
 
struct sprite {
  const struct sprite_type *type;
  struct game *game; // WEAK reference to my owner.
  double x,y; // In world meters.
  uint8_t tileid,xform; // Relevant if (type->render) unset.
  int layer; // Lower layers render first. Default 100, put the hero there.
  int solid;
  double hbl,hbr,hbt,hbb; // Hitbox distances from center, if (solid). (hbl,hbt) are normally negative.
  int defunct; // Set nonzero to delete at the end of the update cycle. Don't delete sprites directly.
  int rid; // If instantiated from a resource, just for reference.
  const void *res; // If instantiated from a resource.
  int resc;
  uint8_t argv[4]; // If instantiated from a map spawn point; default zeroes.
  int pushable;
};

/* These should only be invoked by other sprite functions.
 * They don't interact with the global list.
 * Normally if you want to delete a sprite, set its (defunct) nonzero.
 */
void sprite_del(struct sprite *sprite);
struct sprite *sprite_new(
  struct game *game,
  double x,double y,
  int rid,
  const void *arg,
  const struct sprite_type *type,
  const void *serial,int serialc
);

/* Instantiate a sprite, add it to the game's list, and return a WEAK reference.
 */
struct sprite *sprite_spawn(
  struct game *game,
  double x,double y,
  int rid,
  const void *arg,
  const struct sprite_type *type,
  const void *serial,int serialc
);

/* Update all sprites that need it, remove defunct ones, and sort for render.
 */
void sprites_update(struct game *game,double elapsed);

void sprites_render(struct game *game);

/* Specific types.
 ******************************************************************************/

#define _(tag) extern const struct sprite_type sprite_type_##tag;
FOR_EACH_SPRTYPE
#undef _

#endif
