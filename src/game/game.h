/* game.h
 * Represents one campaign of play.
 * All game-related globals live here.
 * Technical globals live in (g), see kidnapped.h.
 */
 
#ifndef GAME_H
#define GAME_H

#define GMAP_FEATURE_MAN 0x01
#define GMAP_FEATURE_TREE 0x02

#define THING_LIMIT 20
#define GMAP_NOTE_LIMIT 8

struct gmap {
  int visited;
  uint8_t doors;
  uint8_t features; // XXX Not used anymore.
  uint8_t suspectv[GMAP_NOTE_LIMIT]; // tileid in whodun->texid. BUT: 0xff,0xfe are the fat and skinny nun from image:sprites
  uint8_t treev[GMAP_NOTE_LIMIT]; // tileid in image:sprites
  int suspectc,treec;
};

struct game {
  int w,h; // Size of world in meters. Always multiples of (NS_sys_mapw,NS_sys_maph).
  uint8_t *map;
  
  // "Gross map"; the map in screenfuls, for annotation and whatnot.
  // This is what participates in the pause menu.
  int gmapw,gmaph;
  struct gmap *gmap;
  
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
  
  // Capture all clues seen by the player, plain text.
  struct clue {
    char *v;
    int c;
    int spriteid;
  } *cluev;
  int cluec,cluea;
  
  /* Inventory is an array of sprite rid.
   */
  int thingv[THING_LIMIT];
  int thingc;
  
  double playtime;
  int difficulty; // Just for reference; I don't think we'll need it after construction.
  double startx,starty; // Hero's starting position, for warping back to.
};

void game_del(struct game *game);
struct game *game_new(int difficulty);

void game_update(struct game *game,double elapsed);

/* Fills framebuffer (assuming all terrain tiles are opaque).
 */
void game_render(struct game *game);

/* We'll only keep one clue per nonzero (spriteid); any existing one gets dropped.
 * We also scan for duplicates, we won't record the same text twice.
 * (if Alice and Bob both feel that Tuesday is their favorite day, well, hearing it once is plenty).
 */
int game_record_clue(struct game *game,const char *src,int srcc,int spriteid);

/* If the hero is looking at a suspect, and suspect is visited, return them.
 * Also a more generic version for any sprite.
 */
struct whodun_suspect *game_get_fingered_suspect(struct game *game);
struct sprite *game_get_fingered_sprite(struct game *game,int (*filter)(struct sprite *sprite,void *userdata),void *userdata);

int game_thingv_search(struct game *game,int rid);
int game_thingv_add(struct game *game,int rid);
int game_thingv_remove(struct game *game,int rid);

int game_generate_gags(struct game *game);

#endif
