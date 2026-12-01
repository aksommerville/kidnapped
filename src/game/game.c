#include "kidnapped.h"

/* Delete.
 */
 
void game_del(struct game *game) {
  if (!game) return;
  if (game->map) free(game->map);
  free(game);
}

/* Generate map.
 */
 
static void copy_map(uint8_t *dst,int dststride,const uint8_t *src) {
  int yi=NS_sys_maph;
  for (;yi-->0;dst+=dststride,src+=NS_sys_mapw) {
    memcpy(dst,src,NS_sys_mapw);
  }
}
 
static int game_generate_map(struct game *game) {
  /*XXX TEMP: Just to get things cooking, make a 4x4-screen world by copying map:1.
   */
  const void *mserial=0;
  int mserialc=res_get(&mserial,EGG_TID_map,1);
  struct map_res mres={0};
  if (map_res_decode(&mres,mserial,mserialc)<0) return -1;
  if ((mres.w!=NS_sys_mapw)||(mres.h!=NS_sys_maph)) return -1;
  const int COLC=5,ROWC=5;
  game->w=NS_sys_mapw*COLC;
  game->h=NS_sys_maph*ROWC;
  if (!(game->map=calloc(game->w,game->h))) return -1;
  int row=0; for (;row<ROWC;row++) {
    int col=0; for (;col<COLC;col++) {
      uint8_t *dstbase=game->map+row*NS_sys_maph*NS_sys_mapw*COLC+col*NS_sys_mapw;
      copy_map(dstbase,game->w,mres.v);
      dstbase[6*game->w+8]=0x50+col;
      dstbase[6*game->w+9]=0x50+row;
    }
  }
  return 0;
}

/* New.
 */
 
struct game *game_new() {
  struct game *game=calloc(1,sizeof(struct game));
  if (!game) return 0;
  
  if (game_generate_map(game)<0) {
    game_del(game);
    return 0;
  }
  
  //TODO
  game->herox=game->w*0.5;
  game->heroy=game->h*0.5;
  
  return game;
}
