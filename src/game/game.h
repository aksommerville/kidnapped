/* game.h
 */
 
#ifndef GAME_H
#define GAME_H

struct game {
  int w,h; // Size of world in meters. Always multiples of (NS_sys_mapw,NS_sys_maph).
  uint8_t *map;
  
  struct {
    int x,y; // Top left of view, in world pixels.
  } camera;
  
  double herox,heroy;//XXX TEMP, will be a sprite once there's such a thing as sprites.
};

void game_del(struct game *game);
struct game *game_new();

void game_update(struct game *game,double elapsed);

/* Fills framebuffer (assuming all terrain tiles are opaque).
 */
void game_render(struct game *game);

#endif
