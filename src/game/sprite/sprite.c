#include "game/kidnapped.h"

/* Delete.
 */
 
void sprite_del(struct sprite *sprite) {
  if (!sprite) return;
  if (sprite->type->del) sprite->type->del(sprite);
  free(sprite);
}

/* Type from ID.
 */
 
static const struct sprite_type *sprite_type_by_id(int id) {
  switch (id) {
    #define _(tag) case NS_sprtype_##tag: return &sprite_type_##tag;
    FOR_EACH_SPRTYPE
    #undef _
  }
  fprintf(stderr,"!!! sprite type %d not found !!!\n",id);
  return 0;
}

/* Extract live type from serial resource.
 */
 
static const struct sprite_type *sprite_type_from_serial(const void *src,int srcc) {
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,src,srcc)<0) return &sprite_type_dummy;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    switch (cmd.opcode) {
      case CMD_sprite_type: {
          int tid=(cmd.arg[0]<<8)|cmd.arg[1];
          return sprite_type_by_id(tid); // <-- This can fail, and it should.
        }
    }
  }
  return &sprite_type_dummy;
}

/* New.
 */
 
struct sprite *sprite_new(
  struct game *game,
  double x,double y,
  int rid,
  const void *arg,
  const struct sprite_type *type,
  const void *serial,int serialc
) {
  if (!game) return 0;
  
  // If we don't have (serial), get it from (rid). Don't fail yet if absent; we might not need it.
  if (!serial) {
    serialc=res_get(&serial,EGG_TID_sprite,rid);
  }
  if ((serialc<0)||(serialc&&!serial)) return 0;
  
  // If we don't have (type), read it from (serial). Fail if we don't get one.
  if (!type) {
    if (!(type=sprite_type_from_serial(serial,serialc))) return 0;
  }
  
  // OK, instantiate it.
  struct sprite *sprite=calloc(1,type->objlen);
  if (!sprite) return 0;
  sprite->game=game;
  sprite->spriteid=game->spriteid_next++;
  sprite->x=x;
  sprite->y=y;
  sprite->rid=rid;
  if (arg) memcpy(sprite->argv,arg,4);
  sprite->type=type;
  sprite->res=serial;
  sprite->resc=serialc;
  sprite->layer=100;
  
  // Apply generic commands.
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)>=0) {
    struct cmdlist_entry cmd;
    while (cmdlist_reader_next(&cmd,&reader)>0) {
      switch (cmd.opcode) {
        case CMD_sprite_pushable: {
            sprite->pushable=1;
          } break;
        case CMD_sprite_tile: {
            sprite->tileid=cmd.arg[0];
            sprite->xform=cmd.arg[1];
          } break;
        case CMD_sprite_layer: {
            sprite->layer=(cmd.arg[0]<<8)|cmd.arg[1];
          } break;
        case CMD_sprite_solid: {
            sprite->solid=1;
            sprite->hbl=(double)(int8_t)cmd.arg[0]/(double)NS_sys_tilesize;
            sprite->hbr=(double)(int8_t)cmd.arg[1]/(double)NS_sys_tilesize;
            sprite->hbt=(double)(int8_t)cmd.arg[2]/(double)NS_sys_tilesize;
            sprite->hbb=(double)(int8_t)cmd.arg[3]/(double)NS_sys_tilesize;
          } break;
      }
    }
  }
  
  // If (init) fails or sets (defunct), kill it immediately and fail.
  if (type->init) {
    if ((type->init(sprite)<0)||sprite->defunct) {
      sprite_del(sprite);
      return 0;
    }
  }
  
  return sprite;
}

/* Spawn.
 */

struct sprite *sprite_spawn(
  struct game *game,
  double x,double y,
  int rid,
  const void *arg,
  const struct sprite_type *type,
  const void *serial,int serialc
) {
  struct sprite *sprite=sprite_new(game,x,y,rid,arg,type,serial,serialc);
  if (!sprite) return 0;
  
  if (game->spritec>=game->spritea) {
    int na=game->spritea+128;
    if (na>INT_MAX/sizeof(void*)) return 0;
    void *nv=realloc(game->spritev,sizeof(void*)*na);
    if (!nv) return 0;
    game->spritev=nv;
    game->spritea=na;
  }
  
  /* It's tempting to apply render order and insert in the right place but don't.
   * Sprites routinely get spawned during other sprites' updates.
   * Best to put them at the end so they don't interfere with that iteration.
   * The generic render sorting will take care of it anyway.
   */
  game->spritev[game->spritec++]=sprite;
  
  return sprite;
}

/* Render order.
 */
 
static int sprite_rendercmp(const struct sprite *a,const struct sprite *b) {
  if (a->layer<b->layer) return -1;
  if (a->layer>b->layer) return 1;
  if (a->y<b->y) return -1;
  if (a->y>b->y) return 1;
  return 0;
}

/* Update all.
 */

void sprites_update(struct game *game,double elapsed) {
  int i;
  struct sprite **p;
  
  /* Locate the hero sprite.
   */
  game->hero=0;
  for (i=game->spritec,p=game->spritev;i-->0;p++) {
    struct sprite *q=*p;
    if (q->defunct) continue;
    if (q->type==&sprite_type_hero) {
      game->hero=q;
      break;
    }
  }

  /* (spritev) may get reallocated and appended to while we're iterating.
   * So we count backward and dereference the list at each step, to keep it safe.
   * Things appended in this cycle will get their first update *next* cycle.
   */
  for (i=game->spritec;i-->0;) {
    struct sprite *sprite=game->spritev[i];
    if (!sprite->type->update) continue;
    if (sprite->defunct) continue;
    sprite->type->update(sprite,elapsed);
  }
  
  /* Drop any defunct sprites.
   */
  for (i=game->spritec,p=game->spritev+game->spritec-1;i-->0;p--) {
    struct sprite *sprite=*p;
    if (!sprite->defunct) continue;
    game->spritec--;
    memmove(p,p+1,sizeof(void*)*(game->spritec-i));
    sprite_del(sprite);
  }
  
  /* Apply one pass of a cocktail sort to approach render order.
   * We explicitly tolerate missorting for a little while, in exchange for this linear-time sort.
   * When just one sprite is out of order, it takes a maximum of two passes to reach proper order.
   */
  if (game->spritec>1) {
    int first,last,i;
    if (game->sortdir==1) {
      first=0;
      last=game->spritec-1;
    } else {
      game->sortdir=-1;
      first=game->spritec-1;
      last=0;
    }
    for (i=first;i!=last;i+=game->sortdir) {
      struct sprite *a=game->spritev[i];
      struct sprite *b=game->spritev[i+game->sortdir];
      if (sprite_rendercmp(a,b)==game->sortdir) {
        game->spritev[i]=b;
        game->spritev[i+game->sortdir]=a;
      }
    }
    if (game->sortdir==1) game->sortdir=-1;
    else game->sortdir=1;
  }
}

/* Render all.
 */

void sprites_render(struct game *game) {
  if (game->spritec<1) return;
  
  /* First a sweep of all sprites, rendering in order if they seem within range.
   * Capture the hero if we find one. Don't depend on (game->hero).
   */
  struct sprite *hero=0;
  graf_set_image(&g.graf,RID_image_sprites);
  const int margin=NS_sys_tilesize>>1;
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->defunct) continue; // Really shouldn't be possible but ok.
    int x=(int)(sprite->x*NS_sys_tilesize)-game->camera.x;
    int y=(int)(sprite->y*NS_sys_tilesize)-game->camera.y;
    if (sprite->type->render) {
      sprite->type->render(sprite,x,y);
    } else {
      if ((x<-margin)||(x>FBW+margin)) continue;
      if ((y<-margin)||(y>FBH+margin)) continue;
      graf_tile(&g.graf,x,y,sprite->tileid,sprite->xform);
    }
    if (sprite->type==&sprite_type_hero) {
      hero=sprite;
    }
  }
  
  /* Hero sprite is privileged with a post-render pass, to show her context action.
   */
  if (hero) {
    int x=(int)(hero->x*NS_sys_tilesize)-game->camera.x;
    int y=(int)(hero->y*NS_sys_tilesize)-game->camera.y;
    hero_render_post(hero,x,y);
  }
}

/* Fetch live sprite by id.
 */
 
struct sprite *sprite_by_id(const struct game *game,int spriteid) {
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->spriteid==spriteid) return sprite;
  }
  return 0;
}

struct sprite *game_get_hero(const struct game *game) {
  if (!game) return 0;
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->type==&sprite_type_hero) return sprite;
  }
  return 0;
}
