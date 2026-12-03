#include "hero_internal.h"

/* Delete.
 */
 
static void _hero_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _hero_init(struct sprite *sprite) {
  return 0;
}

/* Move.
 */
 
static void hero_move(struct sprite *sprite,double dx,double dy) {
  if (sprite_move(sprite,dx,dy)) {
    // OK, moving.
  } else if (sprite_fudge_off_axis(sprite,dx,dy)) {
    // OK, sliding into place.
  } else {
    //TODO bump activities
  }
}

/* Update.
 */

static void _hero_update(struct sprite *sprite,double elapsed) {
  SPRITE->push_in_progress=0;
  const double walkspeed=6.0;
  int stilly=0,stillx=0;
  int restore_action=SPRITE->action;
  SPRITE->action=0;
  switch (g.input&(EGG_BTN_UP|EGG_BTN_DOWN)) {
    case EGG_BTN_UP: hero_move(sprite,0.0,-walkspeed*elapsed); break;
    case EGG_BTN_DOWN: hero_move(sprite,0.0,walkspeed*elapsed); break;
    default: stilly=1; break;
  }
  switch (g.input&(EGG_BTN_LEFT|EGG_BTN_RIGHT)) {
    case EGG_BTN_LEFT: sprite->xform=EGG_XFORM_XREV; hero_move(sprite,-walkspeed*elapsed,0.0); break;
    case EGG_BTN_RIGHT: sprite->xform=0; hero_move(sprite,walkspeed*elapsed,0.0); break;
    default: stillx=1; break;
  }
  if (stillx&&stilly) {
    // Not walking.
    SPRITE->action=restore_action;
  } else {
    //TODO Animate.
  }
}

/* Bump.
 */
 
static void _hero_bump(struct sprite *sprite,struct sprite *other,int my_initiative,double dx,double dy) {
  //fprintf(stderr,"%s other=%p(%s) my_initiative=%d d=%+f,%+f\n",__func__,other,other->type->name,my_initiative,dx,dy);
  if (!other) {
    // We're not doing this today, but we might in the future call (bump) for walls and such.
    
  } else if (other->pushable&&!SPRITE->push_in_progress) {
    SPRITE->push_in_progress=1;
    dx*=0.5;//TODO vary per mass?
    dy*=0.5;
    sprite_move(other,dx,dy);
    sprite_move(sprite,dx,dy);
    sprite_fudge_off_axis(other,dx,dy); // We are going to fudge due to the blocked move; fudge the pumpkin too.
    SPRITE->push_in_progress=0;
    
  } else if (other->type->get_context_action) {
    if (SPRITE->action=other->type->get_context_action(other,sprite)) {
      SPRITE->action_spriteid=other->spriteid;
    } else {
      SPRITE->action_spriteid=0;
    }
  }
}

/* Render.
 */
 
static void _hero_render(struct sprite *sprite,int x,int y) {
  if ((x<-20)||(x>FBW+20)||(y<-20)||(y>FBH+20)) return;
  graf_tile(&g.graf,x,y,sprite->tileid,sprite->xform);
}

/* Post-render, after all sprites.
 */
 
void hero_render_post(struct sprite *sprite,int x,int y) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return;
  uint8_t tileid=0;
  switch (SPRITE->action) {
    case 92: tileid=0x22; break; // Talk
    case 93: tileid=0x24; break; // Shake
  }
  if (tileid) {
    graf_tile(&g.graf,x,y-NS_sys_tilesize,tileid,0);
    graf_tile(&g.graf,x+NS_sys_tilesize,y-NS_sys_tilesize,tileid+1,0);
    graf_tile(&g.graf,x,y-NS_sys_tilesize,(g.framec&0x10)?0x21:0x20,0);
  }
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_hero={
  .name="hero",
  .objlen=sizeof(struct sprite_hero),
  .del=_hero_del,
  .init=_hero_init,
  .update=_hero_update,
  .render=_hero_render,
  .bump=_hero_bump,
};
