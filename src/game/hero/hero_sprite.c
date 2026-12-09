#include "hero_internal.h"

/* Delete.
 */
 
static void _hero_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _hero_init(struct sprite *sprite) {
  SPRITE->facedx=1; // Natural orientation.
  return 0;
}

/* Check for motion.
 */
 
static void hero_update_motion(struct sprite *sprite,double elapsed) {

  // Zero unless we set it during the actual move later.
  SPRITE->push_in_progress=0;
  
  // Collect new input state.
  int nindx=0,nindy=0;
  switch (g.input&(EGG_BTN_LEFT|EGG_BTN_RIGHT)) {
    case EGG_BTN_LEFT: nindx=-1; break;
    case EGG_BTN_RIGHT: nindx=1; break;
  }
  switch (g.input&(EGG_BTN_UP|EGG_BTN_DOWN)) {
    case EGG_BTN_UP: nindy=-1; break;
    case EGG_BTN_DOWN: nindy=1; break;
  }
  
  // Changes to input state may change (faced).
  if ((nindx!=SPRITE->indx)||(nindy!=SPRITE->indy)) {
    // An axis changes to something nonzero, face that way.
    if (nindx&&(nindx!=SPRITE->indx)) { SPRITE->facedx=nindx; SPRITE->facedy=0; }
    else if (nindy&&(nindy!=SPRITE->indy)) { SPRITE->facedx=0; SPRITE->facedy=nindy; }
    // An axis goes from nonzero to zero with the other nonzero, face the nonzero way.
    else if (!nindx&&SPRITE->indx&&nindy) { SPRITE->facedx=0; SPRITE->facedy=nindy; }
    else if (!nindy&&SPRITE->indy&&nindx) { SPRITE->facedx=nindx; SPRITE->facedy=0; }
    // Change my transform to match facedx.
    if (SPRITE->facedx<0) sprite->xform=EGG_XFORM_XREV;
    else if (SPRITE->facedx>0) sprite->xform=0;
    SPRITE->indx=nindx;
    SPRITE->indy=nindy;
  }
  
  // If no motion was requested, we're done.
  if (!SPRITE->indx&&!SPRITE->indy) {
    SPRITE->animclock=0.0;
    SPRITE->animframe=0;
    SPRITE->footfallclock=0.030; // Don't revert to zero -- if the next motion begins with a push, we want the first sound to be squeaky_wheel
    return;
  }
  
  // Animate.
  if ((SPRITE->animclock-=elapsed)<=0.0) {
    SPRITE->animclock+=0.200;
    if (++(SPRITE->animframe)>=4) SPRITE->animframe=0;
  }
  
  // Footfall sounds, which I guess are a class of animation.
  if ((SPRITE->footfallclock-=elapsed)<=0.0) {
    SPRITE->footfallclock+=0.150;
    if (SPRITE->pushing>0.0) sfx(squeaky_wheel);
    else sfx(footfall);
  }
  
  // Zero the context action. While moving, it needs to get rediscovered each frame.
  SPRITE->action=0;
  SPRITE->action_spriteid=0;
  
  // Effect the motion.
  const double speed=6.0*elapsed;
  if (SPRITE->indx) {
    if (!sprite_move(sprite,speed*SPRITE->indx,0.0)) {
      if (!SPRITE->indy) {
        sprite_fudge_off_axis(sprite,speed*SPRITE->indx,0.0);
      }
    }
  }
  if (SPRITE->indy) {
    if (!sprite_move(sprite,0.0,speed*SPRITE->indy)) {
      if (!SPRITE->indx) {
        sprite_fudge_off_axis(sprite,0.0,speed*SPRITE->indy);
      }
    }
  }
}

/* Update.
 */

static void _hero_update(struct sprite *sprite,double elapsed) {
  if (SPRITE->pushing>0.0) SPRITE->pushing-=elapsed;
  if (SPRITE->pickup_clock>0.0) SPRITE->pickup_clock-=elapsed;
  hero_update_motion(sprite,elapsed);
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
    SPRITE->pushing=0.250;
    
    /* If we're pushing a chalkboard, tell it to look for nuns.
     * That search doesn't happen all the time, only here while it's moving.
     */
    if (other->type==&sprite_type_chalkboard) {
      sprite_chalkboard_check_writers(other);
    }
    
  }
  if (other->type->get_context_action) {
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
  uint8_t tileid=sprite->tileid;
  switch (SPRITE->animframe) {
    case 1: tileid+=1; break;
    case 3: tileid+=2; break;
  }
  if (SPRITE->pushing>0.0) tileid+=4;
  graf_tile(&g.graf,x,y,tileid,sprite->xform);
}

/* Post-render, after all sprites.
 */
 
void hero_render_post(struct sprite *sprite,int x,int y) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return;
  
  /* Blinking thing if we just picked it up.
   */
  if (SPRITE->pickup_clock>0.0) {
    if (((int)(SPRITE->pickup_clock*8.000))&1) {
      graf_tile(&g.graf,x,y-NS_sys_tilesize,SPRITE->pickup_tileid,0);
    }
  }
  
  /* Action indicator.
   */
  uint8_t tileid=0;
  switch (SPRITE->action) {
    case 92: tileid=0x22; break; // Talk
    case 93: tileid=0x24; break; // Shake
    case 113: tileid=0x27; break; // Read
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

/* Odd public entry points.
 */

void sprite_hero_highlight_pickup(struct sprite *sprite,uint8_t tileid) {
  if (!sprite||(sprite->type!=&sprite_type_hero)) return;
  SPRITE->pickup_tileid=tileid;
  SPRITE->pickup_clock=1.500;
}
