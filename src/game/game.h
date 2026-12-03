/* game.h
 * Represents one campaign of play.
 * All game-related globals live here.
 * Technical globals live in (g), see kidnapped.h.
 */
 
#ifndef GAME_H
#define GAME_H

struct game {
  int w,h; // Size of world in meters. Always multiples of (NS_sys_mapw,NS_sys_maph).
  uint8_t *map;
  
  struct {
    int x,y; // Top left of view, in world pixels.
  } camera;
  
  /* One flat list of sprites.
   * Reorders frequently, for render order.
   */
  struct sprite **spritev;
  int spritec,spritea;
  int sortdir;
  int spriteid_next;
  
  /* A convenience, because it's so common for other sprites to examine the hero sprite.
   * We populate this at the start of the update cycle each time.
   * May be null.
   */
  struct sprite *hero;
  
  struct whodun *whodun;
};

void game_del(struct game *game);
struct game *game_new();

void game_update(struct game *game,double elapsed);

/* Fills framebuffer (assuming all terrain tiles are opaque).
 */
void game_render(struct game *game);

#endif
