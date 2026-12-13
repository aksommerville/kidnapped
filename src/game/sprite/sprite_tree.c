#include "game/kidnapped.h"

struct sprite_tree {
  struct sprite hdr;
  double shakeclock; // Counts down per frame.
  int shakeframe; // Counts down for the whole shake face's life.
  int throw_frame;
  int throw_spriteid;
  int rendezvous_spriteid; // Witness who's going to pop out from behind us.
  double rendezvous_time; // Compare to game->playtime.
  uint8_t rendezvous_tileid; // Witness's tile, in the whodun sheet. Only used for the pre-rendez-vous peek.
};

#define SPRITE ((struct sprite_tree*)sprite)

/* Cleanup.
 */
 
static void _tree_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _tree_init(struct sprite *sprite) {
  SPRITE->throw_spriteid=(sprite->argv[0]<<8)|sprite->argv[1];
  return 0;
}

/* Check that there's room for my fruit.
 */
 
static int tree_has_throw_room(struct sprite *sprite,double dx) {
  double x=sprite->x+dx;
  double y=sprite->y;
  
  int cola=(int)(x-1.0); if (cola<0) return 0;
  int colz=(int)(x+1.0); if (colz>=sprite->game->w) return 0;
  int rowa=(int)(y-1.0); if (rowa<0) return 0;
  int rowz=(int)(y>1.0); if (rowz>=sprite->game->h) return 0;
  const uint8_t *mrow=sprite->game->map+rowa*sprite->game->w+cola;
  int row=rowa; for (;row<=rowz;row++,mrow+=sprite->game->w) {
    const uint8_t *mp=mrow;
    int col=cola; for (;col<=colz;col++,mp++) {
      switch (g.physics[*mp]) {
        case NS_physics_solid: return 0;
      }
    }
  }
  
  struct sprite **otherp=sprite->game->spritev;
  int otheri=sprite->game->spritec;
  for (;otheri-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->defunct) continue;
    if (other==sprite) continue;
    if (!other->solid) continue;
    double odx=other->x-x;
    if ((odx<=-1.0)||(odx>=1.0)) continue;
    double ody=other->y-y;
    if ((ody<=-1.0)||(ody>=1.0)) continue;
    return 0;
  }
  return 1;
}

/* Spawn my fruit.
 */
 
static void tree_spawn_fruit(struct sprite *sprite) {
  double x,y=sprite->y-1.0;
  int d;
  if ((SPRITE->shakeframe&3)==1) { // leftward
    if (!tree_has_throw_room(sprite,-1.5)) return;
    x=sprite->x-0.5;
    d=-1;
  } else { // rightward
    if (!tree_has_throw_room(sprite,1.5)) return;
    x=sprite->x+0.5;
    d=1;
  }
  uint8_t fruitargs[4]={d,SPRITE->throw_spriteid>>8,SPRITE->throw_spriteid,0};
  struct sprite *fruit=sprite_spawn(sprite->game,x,y,0,fruitargs,&sprite_type_fruit,0,0);
}

/* Spawn a decorative leaf.
 */
 
static void tree_spawn_leaf(struct sprite *sprite,int dx) {
  double x=sprite->x+dx*0.5;
  double y=sprite->y-1.0;
  uint8_t argv[4]={dx,0,0,0};
  struct sprite *leaf=sprite_spawn(sprite->game,x,y,RID_sprite_leaf,argv,0,0,0);
}

/* Spawn the rendez-vous witness and blank my rendez-vous state.
 */
 
static void tree_spawn_rendezvous(struct sprite *sprite) {
  struct sprite *original=sprite_by_id(sprite->game,SPRITE->rendezvous_spriteid);
  if (original) {
    sprite_witness_clone(original,sprite->x+0.5,sprite->y+1.0);
  }
  SPRITE->rendezvous_spriteid=0;
  SPRITE->rendezvous_time=0.0;
  SPRITE->rendezvous_tileid=0;
}

/* Play one of the three shake sounds.
 */
 
static void tree_noise(struct sprite *sprite) {
  switch (rand()%3) {
    case 0: sfx(tree_shake1); break;
    case 1: sfx(tree_shake2); break;
    case 2: sfx(tree_shake3); break;
  }
}

/* Update.
 */
 
static void _tree_update(struct sprite *sprite,double elapsed) {

  // Continue shaking?
  if (SPRITE->shakeframe>0) {
    if ((SPRITE->shakeclock-=elapsed)<=0.0) {
      SPRITE->shakeclock+=0.100;
      SPRITE->shakeframe--;
      if (SPRITE->shakeframe==SPRITE->throw_frame) {
        tree_spawn_fruit(sprite);
      } else switch (SPRITE->shakeframe&3) {
        case 1: tree_spawn_leaf(sprite,-1); tree_noise(sprite); break;
        case 3: tree_spawn_leaf(sprite,1); tree_noise(sprite); break;
      }
    }
  }
  
  // Spawn a witness at the rendez-vous time.
  if (SPRITE->rendezvous_spriteid) {
    if (sprite->game->playtime>=SPRITE->rendezvous_time) {
      tree_spawn_rendezvous(sprite);
    }
  }
}

/* Start shaking.
 */
 
static void tree_shake(struct sprite *sprite) {
  if (SPRITE->shakeframe>0) return; // Already shaking, lay off already!
  SPRITE->shakeclock=0.0;
  SPRITE->shakeframe=10;
  SPRITE->throw_frame=11; // By default, >shakeframe to not throw anything.
  if (!SPRITE->throw_spriteid) return; // We don't bear fruit, so that's easy. Done.
  
  /* If the hero already has my thing, don't drop a new one.
   */
  if (game_thingv_search(sprite->game,SPRITE->throw_spriteid)>=0) return;
  
  /* If my fruit is already in the air, don't create a new one.
   * If we bear chalkboards, defunct any currently extant chalkboard.
   * This is kind of a safety measure, in case you push a chalkboard such that it blocks movement.
   * For non-chalkboard trees, if we see an instance of our fruit afield, just decline to drop another.
   */
  struct sprite **otherp=sprite->game->spritev;
  int otheri=sprite->game->spritec;
  if (SPRITE->throw_spriteid==RID_sprite_chalkboard) {
    for (;otheri-->0;otherp++) {
      struct sprite *other=*otherp;
      if (other->defunct) continue;
      if (other->type==&sprite_type_fruit) { // No new fruit until this one lands.
        if (sprite_fruit_get_final_rid(other)==RID_sprite_chalkboard) return;
        continue;
      }
      if (other->type==&sprite_type_chalkboard) {
        other->defunct=1;
      }
    }
  } else {
    for (;otheri-->0;otherp++) {
      struct sprite *other=*otherp;
      if (other->defunct) continue;
      if (other->type==&sprite_type_fruit) { // If it's my fruit, decline to drop another.
        if (sprite_fruit_get_final_rid(other)==SPRITE->throw_spriteid) return;
        continue;
      }
      if (other->rid==SPRITE->throw_spriteid) return;
    }
  }

  /* Check for clearance on my horizontal sides.
   * If they're both clear -- likely enough -- pick randomly.
   */
  int lok=tree_has_throw_room(sprite,-1.5);
  int rok=tree_has_throw_room(sprite,1.5);
  if (lok&&rok) {
    if (rand()&1) lok=0; else rok=0;
  }
  if (lok) SPRITE->throw_frame=1;
  else if (rok) SPRITE->throw_frame=3;
}

/* Context action.
 */
 
static int _tree_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return 93; // Shake
}

static void _tree_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  if (action==93) { // Shake
    tree_shake(sprite);
  }
}

/* Render.
 */
 
static void _tree_render(struct sprite *sprite,int x,int y1) {

  if ((x<-20)||(y1<-20)||(x>=FBW+20)||(y1>=FBH+30)) return;

  /* If a rendez-vous is planned and we're within say 5 seconds of it, show the witness peeking out from behind me.
   */
  if (SPRITE->rendezvous_tileid) {
    double remaining=SPRITE->rendezvous_time-sprite->game->playtime;
    if ((remaining>0.0)&&(remaining<5.0)) {
      graf_set_input(&g.graf,sprite->game->whodun->texid);
      graf_tile(&g.graf,x+8,y1-2,SPRITE->rendezvous_tileid,0);
      graf_set_image(&g.graf,RID_image_sprites);
    }
  }

  // My stated tileid is the top left of a 2x2.
  // Reference position is between the vertical centers of the bottom row tiles.
  int x0=x-(NS_sys_tilesize>>1);
  int y0=y1-NS_sys_tilesize;
  int x1=x0+NS_sys_tilesize;
  uint8_t tileid=sprite->tileid;
  switch (SPRITE->shakeframe&3) {
    case 1: tileid+=2; break;
    case 3: tileid+=4; break;
  }
  graf_tile(&g.graf,x0,y0,tileid+0x00,0);
  graf_tile(&g.graf,x1,y0,tileid+0x01,0);
  graf_tile(&g.graf,x0,y1,tileid+0x10,0);
  graf_tile(&g.graf,x1,y1,tileid+0x11,0);
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_tree={
  .name="tree",
  .objlen=sizeof(struct sprite_tree),
  .del=_tree_del,
  .init=_tree_init,
  .update=_tree_update,
  .get_context_action=_tree_get_context_action,
  .context_action=_tree_context_action,
  .render=_tree_render,
};

/* Public accessors.
 */
 
int sprite_tree_get_fruit_spriteid(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_tree)) return 0;
  return SPRITE->throw_spriteid;
}

int sprite_tree_get_fruit_name(void *dstpp,const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_tree)) return 0;
  const void *serial=0;
  int serialc=res_get(&serial,EGG_TID_sprite,SPRITE->throw_spriteid);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)<0) return 0;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    if (cmd.opcode==CMD_sprite_name) {
      *(const void**)dstpp=(char*)cmd.arg;
      return cmd.argc;
    }
  }
  return 0;
}

uint8_t sprite_tree_get_fruit_tileid(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_tree)) return 0;
  const void *serial=0;
  int serialc=res_get(&serial,EGG_TID_sprite,SPRITE->throw_spriteid);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)<0) return 0;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    if (cmd.opcode==CMD_sprite_tile) return cmd.arg[0];
  }
  return 0;
}

int sprite_tree_get_rendezvous_spriteid(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_tree)) return 0;
  return SPRITE->rendezvous_spriteid;
}

void sprite_tree_set_rendezvous(struct sprite *sprite,int witness_spriteid,double when) {
  if (!sprite||(sprite->type!=&sprite_type_tree)) return;
  SPRITE->rendezvous_spriteid=witness_spriteid;
  SPRITE->rendezvous_time=when;
  
  // Then the arduous adventure to acquire the witness's tile, in the whodun tilesheet.
  // Default to zero if anything goes wrong.
  SPRITE->rendezvous_tileid=0;
  struct sprite *witness=sprite_by_id(sprite->game,witness_spriteid);
  int suspectid=sprite_witness_get_suspectid(witness);
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,suspectid);
  if (suspect) {
    SPRITE->rendezvous_tileid=suspect->tileid;
  }
}
