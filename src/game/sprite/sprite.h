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
  
  /* Report a collision against some other solid sprite.
   * Both participants in the collision receive this report.
   * (my_initiative) true if (dx,dy) refers to motion (sprite) was attempting.
   * Or false if (other) was attempting the motion.
   */
  void (*bump)(struct sprite *sprite,struct sprite *other,int my_initiative,double dx,double dy);
  
  /* Implement so the player can give you things via pause menu.
   * Return >0 if you accept or 0 if you decline.
   * You are expected to produce some dialogue, if warranted.
   * If you do produce a modal, skip its fade-in.
   */
  int (*give_item)(struct sprite *sprite,int item_spriteid);
};

/* Sprite instance.
 ******************************************************************************/
 
struct sprite {
  const struct sprite_type *type;
  struct game *game; // WEAK reference to my owner.
  int spriteid; // Positive and unique, unless we've instantiated 2**31 of them, in which case you have bigger problems.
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

struct sprite *sprite_by_id(const struct game *game,int spriteid);
struct sprite *game_get_hero(const struct game *game);

/* Generic physics.
 ******************************************************************************/

/* Nonzero if we moved at all.
 */
int sprite_move(struct sprite *sprite,double dx,double dy);

/* Call after sprite_move() returns zero, with the same (dx,dy), to fudge toward map-friendly intervals.
 */
int sprite_fudge_off_axis(struct sprite *sprite,double dx,double dy);

/* If I'm in a collision, move me somewhere nearby.
 * If we fail in that, we'll set (defunct).
 * Non-solid sprites immediately noop.
 */
void sprite_force_legal_position(struct sprite *sprite);

int sprite_collision_exists(struct sprite *sprite,struct sprite **other);

/* Nonzero if a square of radius (r) centered on (x,y) is completely unoccupied.
 */
int sprite_test_position(struct game *game,double x,double y,double r);

/* Specific types.
 ******************************************************************************/

#define _(tag) extern const struct sprite_type sprite_type_##tag;
FOR_EACH_SPRTYPE
#undef _

void hero_render_post(struct sprite *sprite,int x,int y);
void hero_trigger_action(struct sprite *sprite);
struct sprite *sprite_hero_looking_at(struct sprite *sprite,int (*filter)(struct sprite *sprite,void *userdata),void *userdata);
void sprite_hero_highlight_pickup(struct sprite *sprite,uint8_t tileid);

int sprite_witness_get_suspectid(const struct sprite *sprite);
struct sprite *sprite_witness_by_suspectid(struct game *game,int suspectid);
void sprite_witness_set_variation(struct sprite *sprite,int variation);
struct sprite *sprite_witness_clone(struct sprite *sprite,double x,double y); // Make a copy of this witness which will expire when offscreen.
int sprite_witness_get_canonical_spriteid(struct sprite *sprite); // The spriteid one should use for recording clues. Not necessarily (sprite->spriteid). Safe for non-witness too.
void sprite_witness_nunnify(struct sprite *sprite,struct whodun_suspect *suspect); // Notify that my suspect has joined a convent.
int sprite_witness_is_nun(const struct sprite *sprite);
void sprite_witness_write_on_chalkboard(struct sprite *sprite,struct sprite *chalkboard); // Entirely decorative.

void sprite_chalkboard_set_suspectid(struct sprite *sprite,int suspectid,int writer_spriteid);
void sprite_chalkboard_check_writers(struct sprite *sprite); // Scan my surroundings; is there a nun nearby to write on me? Hero calls while pushing.

int sprite_tree_get_fruit_spriteid(const struct sprite *sprite); // Really should have called this "rid". It's not the live "spriteid".
int sprite_tree_get_rendezvous_spriteid(const struct sprite *sprite);
void sprite_tree_set_rendezvous(struct sprite *sprite,int witness_spriteid,double when);
int sprite_tree_get_fruit_name(void *dstpp,const struct sprite *sprite);
uint8_t sprite_tree_get_fruit_tileid(const struct sprite *sprite);

int sprite_fruit_get_final_rid(const struct sprite *sprite);

#endif
