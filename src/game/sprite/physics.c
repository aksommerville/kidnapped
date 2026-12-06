#include "game/kidnapped.h"

/* Move sprite, main entry point.
 */
 
int sprite_move(struct sprite *sprite,double dx,double dy) {

  /* Pick the sign of each axis.
   * If they're both zero, we're on a weird edge. Call the result zero.
   */
  int idx=(dx<-0.0)?-1:(dx>0.0)?1:0;
  int idy=(dy<-0.0)?-1:(dy>0.0)?1:0;
  if (!idx&&!idy) return 0;

  /* If we don't participate in physics, just do it.
   */
  if (!sprite->solid) {
    sprite->x+=dx;
    sprite->y+=dy;
    return 1;
  }
  
  /* If both axes have motion, resolve them independently and report true if either moved.
   */
  if (idx&&idy) {
    int rx=sprite_move(sprite,dx,0.0);
    int ry=sprite_move(sprite,0.0,dy);
    return (rx||ry)?1:0;
  }
  
  /* Record the original position.
   * And flatten to a single scalar for direction.
   */
  double x0=sprite->x;
  double y0=sprite->y;
  uint8_t dir=(idx<0)?0x10:(idx>0)?0x08:(idy<0)?0x40:0x02;
  
  /* Eagerly apply the motion.
   * Macro to check against an arbitrary rectangle.
   */
  sprite->x+=dx;
  sprite->y+=dy;
  double sl=sprite->x+sprite->hbl;
  double sr=sprite->x+sprite->hbr;
  double st=sprite->y+sprite->hbt;
  double sb=sprite->y+sprite->hbb;
  struct sprite *other=0;
  #define ABORT { \
    sprite->x=x0; \
    sprite->y=y0; \
    if (other) { \
      if (sprite->type->bump) sprite->type->bump(sprite,other,1,dx,dy); \
      if (other->type->bump) other->type->bump(other,sprite,0,dx,dy); \
    } \
    return 0; \
  }
  #define BOX(l,r,t,b) { \
    if ((sl<(r))&&(sr>(l))&&(st<(b))&&(sb>(t))) { \
      switch (dir) { \
        case 0x10: if ((sprite->x=(r)-sprite->hbl)>=x0) ABORT break; \
        case 0x08: if ((sprite->x=(l)-sprite->hbr)<=x0) ABORT break; \
        case 0x40: if ((sprite->y=(b)-sprite->hbt)>=y0) ABORT break; \
        case 0x02: if ((sprite->y=(t)-sprite->hbb)<=y0) ABORT break; \
      } \
      sl=sprite->x+sprite->hbl; \
      sr=sprite->x+sprite->hbr; \
      st=sprite->y+sprite->hbt; \
      sb=sprite->y+sprite->hbb; \
    } \
  }
  
  /* Check the map.
   */
  {
    const double SMIDGE=0.001;
    int cola=(int)(sl);
    int colz=(int)(sr-SMIDGE);
    int rowa=(int)(st);
    int rowz=(int)(sb-SMIDGE);
    if (cola<0) cola=0;
    if (colz>=sprite->game->w) colz=sprite->game->w-1;
    if (rowa<0) rowa=0;
    if (rowz>=sprite->game->h) rowz=sprite->game->h-1;
    if ((cola<=colz)&&(rowa<=rowz)) {
      const uint8_t *mrow=sprite->game->map+rowa*sprite->game->w+cola;
      int row=rowa;
      for (;row<=rowz;row++,mrow+=sprite->game->w) {
        const uint8_t *mp=mrow;
        int col=cola;
        for (;col<=colz;col++,mp++) {
          switch (g.physics[*mp]) {
            case NS_physics_solid: {
                BOX(col,col+1.0,row,row+1.0)
              } break;
          }
        }
      }
    }
  }
  
  /* Check other solid sprites.
   */
  {
    struct sprite **otherp=sprite->game->spritev;
    int otheri=sprite->game->spritec;
    for (;otheri-->0;otherp++) {
      other=*otherp;
      if (!other->solid) continue;
      if (other->defunct) continue;
      if (other==sprite) continue;
      BOX(other->x+other->hbl,other->x+other->hbr,other->y+other->hbt,other->y+other->hbb)
    }
    other=0;
  }
  
  /* If we lasted this long, there remains nonzero motion. Report it.
   */
  #undef ABORT
  #undef BOX
  return 1;
}

/* Generic off-axis fudge.
 */
 
int sprite_fudge_off_axis(struct sprite *sprite,double dx,double dy) {
  int result=0;
  const double thresh=0.400; // Must be so close to the tile's center to fudge at all.
  const double scale=0.250; // Fudge at a speed so much of the attempted on-axis speed.
  if ((dx<-0.0)||(dx>0.0)) { // Fudge vertically...
    double sub=sprite->y-(int)sprite->y;
    if ((sub>0.500-thresh)&&(sub<0.500+thresh)) {
      double max=0.500-sub;
      dy=dx*scale;
      if (max>0.0) {
        if (dy<0.0) dy=-dy;
        if (dy>max) dy=max;
      } else {
        if (dy>0.0) dy=-dy;
        if (dy<max) dy=max;
      }
      result=sprite_move(sprite,0.0,dy);
    }
  } else if ((dy<-0.0)||(dy>0.0)) { // Fudge horizontally...
    double sub=sprite->x-(int)sprite->x;
    if ((sub>0.500-thresh)&&(sub<0.500+thresh)) {
      double max=0.500-sub;
      dx=dy*scale;
      if (max>0.0) {
        if (dx<0.0) dx=-dx;
        if (dx>max) dx=max;
      } else {
        if (dx>0.0) dx=-dx;
        if (dx<max) dx=max;
      }
      result=sprite_move(sprite,dx,0.0);
    }
  }
  return result;
}

/* Force legal position.
 */
 
void sprite_force_legal_position(struct sprite *sprite) {
  if (!sprite||!sprite->solid) return;
  if (!sprite_collision_exists(sprite,0)) return;
  /* Not going to bother working out a smart way to do this.
   * Just iterate on an increasing radius until we find something valid, then stay there.
   */
  const struct deltas { double dx,dy; } deltav[8]={
    {-1.0,-1.0},{0.0,-1.0},{1.0,-1.0},
    {-1.0,0.0},{1.0,0.0},
    {-1.0,1.0},{0.0,1.0},{1.0,1.0},
  };
  double x0=sprite->x;
  double y0=sprite->y;
  double r=0.250;
  for (;r<=1.5;r+=0.250) {
    int deltap=rand()&7; // Start from a random delta, so we don't always try the same corner first.
    int i=8;
    while (i-->0) {
      sprite->x=x0+deltav[deltap].dx*r;
      sprite->y=y0+deltav[deltap].dy*r;
      if (!sprite_collision_exists(sprite,0)) return;
      if (++deltap>=8) deltap=0;
    }
  }
  sprite->x=x0;
  sprite->y=y0;
  // Didn't find one? OK, kill it.
  sprite->defunct=1;
}

/* Check collisions without changing anything.
 */
 
int sprite_collision_exists(struct sprite *sprite,struct sprite **other_return) {
  if (other_return) *other_return=0;
  if (!sprite||!sprite->solid) return 0;
  double sl=sprite->x+sprite->hbl;
  double sr=sprite->x+sprite->hbr;
  double st=sprite->y+sprite->hbt;
  double sb=sprite->y+sprite->hbb;
  
  {
    const double SMIDGE=0.001;
    int cola=(int)(sl);
    int colz=(int)(sr-SMIDGE);
    int rowa=(int)(st);
    int rowz=(int)(sb-SMIDGE);
    if (cola<0) cola=0;
    if (colz>=sprite->game->w) colz=sprite->game->w-1;
    if (rowa<0) rowa=0;
    if (rowz>=sprite->game->h) rowz=sprite->game->h-1;
    if ((cola<=colz)&&(rowa<=rowz)) {
      const uint8_t *mrow=sprite->game->map+rowa*sprite->game->w+cola;
      int row=rowa;
      for (;row<=rowz;row++,mrow+=sprite->game->w) {
        const uint8_t *mp=mrow;
        int col=cola;
        for (;col<=colz;col++,mp++) {
          switch (g.physics[*mp]) {
            case NS_physics_solid: return 1;
          }
        }
      }
    }
  }
  
  {
    struct sprite **otherp=sprite->game->spritev;
    int otheri=sprite->game->spritec;
    for (;otheri-->0;otherp++) {
      struct sprite *other=*otherp;
      if (!other->solid) continue;
      if (other->defunct) continue;
      if (other==sprite) continue;
      if (other->x+other->hbl>=sr) continue;
      if (other->x+other->hbr<=sl) continue;
      if (other->y+other->hbt>=sb) continue;
      if (other->y+other->hbb<=st) continue;
      if (other_return) *other_return=other;
      return 1;
    }
  }
  
  return 0;
}

/* Test position, without a sprite.
 */
 
int sprite_test_position(struct game *game,double x,double y,double r) {
  // Rather than repeating the tests from sprite_collision_exists(), we'll make a fake sprite and test it.
  struct sprite ghost={
    .game=game,
    .x=x,
    .y=y,
    .solid=1,
    .hbl=-r,
    .hbr=r,
    .hbt=-r,
    .hbb=r,
  };
  if (sprite_collision_exists(&ghost,0)) return 0;
  return 1;
}
