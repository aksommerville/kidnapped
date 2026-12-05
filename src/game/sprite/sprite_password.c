/* sprite_password.c
 * Troll that blocks a doorway until you answer a silly tautological riddle.
 * Must spawn in the middle of a 2x2 vacancy (so at integer coords, not the usual +0.5).
 * Furthermore, that vacancy must be in an H shape:
 *     _ X X _         _ _ _ _
 *     _ _ _ _    or   X _ _ X
 *     _ _ _ _         X _ _ X
 *     _ X X _         _ _ _ _
 * We'll pick one of those vacant corners as the safe spot for after the player dismisses us.
 */

#include "game/kidnapped.h"

struct sprite_password {
  struct sprite hdr;
  uint8_t tileid0;
  int strix; // Clue. Answer is +1.
  char orient; // 'x' if our passage is open horizontally or 'y' if vertically.
  int satisfied;
  double safex,safey; // Chosen safe spot.
  char safeleg; // 'x', 'y', or 0 if we're there. Starts same as (orient).
  double animclock;
  int animframe;
  
  // Two options for the safe spot, so we can pick one regardless of which side Dot approaches from.
  // '0' is the lower and '1' the higher, per (orient).
  int safex0,safey0;
  int safex1,safey1;
  
  // Before the challenge, we cheat out a little into the room.
  // It's ugly to stand directly on the boundaries, as our default would be.
  double xlo,xhi,ylo,yhi;
};

#define SPRITE ((struct sprite_password*)sprite)

/* Examine 4x4 submap.
 */
 
static int password_is_horizontal_door(const uint8_t *src,int w) {
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_solid) return 0;
  if (g.physics[src[2]]!=NS_physics_solid) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_solid) return 0;
  if (g.physics[src[2]]!=NS_physics_solid) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  return 1;
}

static int password_is_vertical_door(const uint8_t *src,int w) {
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_solid) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_solid) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_solid) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_solid) return 0;
  src+=w;
  if (g.physics[src[0]]!=NS_physics_vacant) return 0;
  if (g.physics[src[1]]!=NS_physics_vacant) return 0;
  if (g.physics[src[2]]!=NS_physics_vacant) return 0;
  if (g.physics[src[3]]!=NS_physics_vacant) return 0;
  return 1;
}

/* Init.
 */
 
static int _password_init(struct sprite *sprite) {
  SPRITE->tileid0=sprite->tileid;
  
  // Pick a random question.
  SPRITE->strix=120+(rand()%5)*2;
  
  /* Examine the map.
   * Ensure they've given us a kosher starting point.
   * And choose the two candidates for our safe position.
   */
  SPRITE->xlo=SPRITE->xhi=sprite->x;
  SPRITE->ylo=SPRITE->yhi=sprite->y;
  int x=(int)(sprite->x+0.250); // Lower right corner of our main 2x2.
  int y=(int)(sprite->y+0.250);
  if ((x<2)||(y<2)||(x>sprite->game->w-2)||(y>sprite->game->h-2)) {
    fprintf(stderr,"Password troll OOB. (%d,%d in %d,%d map)\n",x,y,sprite->game->w,sprite->game->h);
    return -1;
  }
  const uint8_t *submap=sprite->game->map+(y-2)*sprite->game->w+(x-2); // Top left of the 4x4 we need to examine.
  if (password_is_horizontal_door(submap,sprite->game->w)) {
    SPRITE->orient='x';
    SPRITE->safex0=x-2;
    SPRITE->safex1=x+1;
    SPRITE->safey0=(rand()&1)?(y-2):(y+1);
    SPRITE->safey1=(rand()&1)?(y-2):(y+1);
    SPRITE->xlo-=1.25;
    SPRITE->xhi+=1.25;
  } else if (password_is_vertical_door(submap,sprite->game->w)) {
    SPRITE->orient='y';
    SPRITE->safex0=(rand()&1)?(x-2):(x+1);
    SPRITE->safex1=(rand()&1)?(x-2):(x+1);
    SPRITE->safey0=y-2;
    SPRITE->safey1=y+1;
    SPRITE->ylo-=1.25;
    SPRITE->yhi+=1.25;
  } else {
    fprintf(stderr,"Password troll at %d,%d, doesn't look like a doorway.\n",x,y);
    return -1;
  }
  SPRITE->safeleg=SPRITE->orient;
  
  return 0;
}

/* Update.
 */
 
static void _password_update(struct sprite *sprite,double elapsed) {

  // Face the hero.
  if (sprite->game->hero) {
    double dx=sprite->game->hero->x-sprite->x;
    if (dx<-0.500) sprite->xform=EGG_XFORM_XREV;
    else if (dx>0.500) sprite->xform=0;
  }
  
  // If we're not satisfied yet, slide out toward the hero, so as not to stand half-offscreen.
  if (!SPRITE->satisfied&&sprite->game->hero) {
    const double speed=4.0;
    double dx=sprite->game->hero->x-sprite->x;
    double dy=sprite->game->hero->y-sprite->y;
         if ((dx<-0.100)&&(sprite->x>SPRITE->xlo)) sprite_move(sprite,-speed*elapsed,0.0);
    else if ((dx>0.100)&&(sprite->x<SPRITE->xhi)) sprite_move(sprite,speed*elapsed,0.0);
         if ((dy<-0.100)&&(sprite->y>SPRITE->ylo)) sprite_move(sprite,0.0,-speed*elapsed);
    else if ((dy>0.100)&&(sprite->y<SPRITE->yhi)) sprite_move(sprite,0.0,speed*elapsed);
  }
  
  // Walk to my out-of-the-way spot if we're doing that.
  if (SPRITE->satisfied&&SPRITE->safeleg) {
    const double speed=4.0;
    switch (SPRITE->safeleg) {
      case 'x': {
          double dx=SPRITE->safex-sprite->x;
          if (dx<-0.050) sprite_move(sprite,-speed*elapsed,0.0);
          else if (dx>0.050) sprite_move(sprite,speed*elapsed,0.0);
          else {
            sprite->x=SPRITE->safex;
            double dy=SPRITE->safey-sprite->y;
            if ((dy<-0.050)||(dy>0.050)) {
              SPRITE->safeleg='y';
            } else {
              sprite->y=SPRITE->safey;
              SPRITE->safeleg=0;
            }
          }
        } break;
      case 'y': {
          double dy=SPRITE->safey-sprite->y;
          if (dy<-0.050) sprite_move(sprite,0.0,-speed*elapsed);
          else if (dy>0.050) sprite_move(sprite,0.0,speed*elapsed);
          else {
            sprite->y=SPRITE->safey;
            double dx=SPRITE->safex-sprite->x;
            if ((dx<-0.050)||(dx>0.050)) {
              SPRITE->safeleg='x';
            } else {
              sprite->x=SPRITE->safex;
              SPRITE->safeleg=0;
            }
          }
        } break;
    }
  }
  
  // Animate and set the appropriate frame.
  if (!SPRITE->satisfied) { // Menacing.
    sprite->tileid=SPRITE->tileid0;
  } else if (SPRITE->safeleg) { // Walking.
    if ((SPRITE->animclock-=elapsed)<=0.0) {
      SPRITE->animclock+=0.200;
      if (++(SPRITE->animframe)>=3) SPRITE->animframe=0;
      sprite->tileid=SPRITE->tileid0+1;
      switch (SPRITE->animframe) {
        case 1: sprite->tileid+=1; break;
        case 3: sprite->tileid+=2; break;
      }
    }
  } else { // Chilling.
    sprite->tileid=SPRITE->tileid0+1;
  }
}

/* Make the necessary arrangements to walk out of the hero's way; she guessed right.
 */
 
static void password_get_out_of_way(struct sprite *sprite) {
  struct sprite *hero=sprite;
  if (sprite->game->hero) hero=sprite->game->hero;
  if (SPRITE->orient=='x') {
    if (hero->x<sprite->x) {
      SPRITE->safex=SPRITE->safex1+0.5;
      SPRITE->safey=SPRITE->safey1+0.5;
    } else {
      SPRITE->safex=SPRITE->safex0+0.5;
      SPRITE->safey=SPRITE->safey0+0.5;
    }
  } else {
    if (hero->y<sprite->y) {
      SPRITE->safex=SPRITE->safex1+0.5;
      SPRITE->safey=SPRITE->safey1+0.5;
    } else {
      SPRITE->safex=SPRITE->safex0+0.5;
      SPRITE->safey=SPRITE->safey0+0.5;
    }
  }
  SPRITE->safeleg=SPRITE->orient;
  SPRITE->satisfied=1;
}

/* Dialogue after completion.
 */
 
static void password_reminisce(struct sprite *sprite) {
  const char *text;
  int textc=text_get_string(&text,1,130); // You so smart.
  const char *caption="Troll";
  int captionc=5;
  struct modal_args_dialogue args={
    .text=text,
    .textc=textc,
    .speaker=sprite,
    .bgcolor=0x000000ff,
    .fgcolor=0xffffffff,
    .captioncolor=0xffff00ff,
    .caption=caption,
    .captionc=captionc,
    .skip_fade_in=1,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
}

/* Respond to incorrect password.
 */
 
static void password_incorrect(struct sprite *sprite) {
  const char *text;
  int textc=text_get_string(&text,1,119); // Wrong!
  const char *caption="Troll";
  int captionc=5;
  struct modal_args_dialogue args={
    .text=text,
    .textc=textc,
    .speaker=sprite,
    .bgcolor=0x000000ff,
    .fgcolor=0xffffffff,
    .captioncolor=0xffff00ff,
    .caption=caption,
    .captionc=captionc,
    .skip_fade_in=1,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
}

/* Modal response.
 */
 
static int skippable(char ch) {
  if ((ch>='0')&&(ch<='9')) return 0;
  if ((ch>='a')&&(ch<='z')) return 0;
  if ((ch>='A')&&(ch<='Z')) return 0;
  return 1;
}
 
static void password_cb_dialogue(struct modal *modal,int result,const char *src,int srcc) {
  struct sprite *sprite=modal_text_get_userdata(modal);
  if (!result) {
    return;
  }
  const char *answer;
  int answerc=text_get_string(&answer,1,SPRITE->strix+1);
  int srcp=0,answerp=0,ok=1;
  for (;;) {
    
    // Skip whitespace and punctuation on both sides.
    if ((srcp<srcc)&&skippable(src[srcp])) { srcp++; continue; }
    if ((answerp<answerc)&&skippable(answer[answerp])) { answerp++; continue; }
    
    // If they're both exhausted, you win. Or if just one exhausted, you lose.
    if (srcp>=srcc) {
      if (answerp<answerc) ok=0;
      break;
    }
    if (answerp>=answerc) {
      ok=0;
      break;
    }
    
    // Compare case-insensitively.
    char cha=answer[answerp++]; if ((cha>='a')&&(cha<='z')) cha-=0x20;
    char chb=src[srcp++]; if ((chb>='a')&&(chb<='z')) chb-=0x20;
    if (cha!=chb) {
      ok=0;
      break;
    }
  }
  
  /* Some hard-coded exceptions, if they didn't say the intended answer.
   * Note that (src) can only be uppercase. We handled lowercase earlier but really don't need to.
   */
  if (!ok) switch (SPRITE->strix) {
    case 128: { // "How many letters in the alphabet?"
        // I say 11: T-H-E-A-L-...
        // But 7 is also rational and it's the same joke; just 7 means "unique letters".
        // Also if they spell out the number, that's ok too.
        // But if they say "26" or "TWENTY SIX", shame on them!
        if ((srcc==1)&&!memcmp(src,"7",1)) ok=1;
        else if ((srcc==6)&&!memcmp(src,"ELEVEN",6)) ok=1;
        else if ((srcc==5)&&!memcmp(src,"SEVEN",5)) ok=1;
      } break;
  }
  
  if (ok) {
    password_get_out_of_way(sprite);
  } else {
    password_incorrect(sprite);
  }
}

/* Context actions.
 */
 
static void password_talk(struct sprite *sprite) {
  if (SPRITE->satisfied) {
    password_reminisce(sprite);
  } else {
    struct modal_args_text args={
      .prompt_strix=SPRITE->strix,
      .cb=password_cb_dialogue,
      .userdata=sprite,
      .promptcolor=0x3b9031ff,
      .entrycolor=0x8710bdff, // Not Dot's real color; lightened for black background.
    };
    struct modal *modal=modal_spawn(&modal_type_text,&args,sizeof(args));
  }
}
 
static int _password_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return 92; // Talk
}

static void _password_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  switch (action) {
    case 92: password_talk(sprite); break;
  }
}

static int _password_give_item(struct sprite *sprite,int spriteid) {
  const char *text;
  int textc=text_get_string(&text,1,115); // I don't want.
  const char *caption="Troll";
  int captionc=5;
  struct modal_args_dialogue args={
    .text=text,
    .textc=textc,
    .speaker=sprite,
    .bgcolor=0x000000ff,
    .fgcolor=0xffffffff,
    .captioncolor=0xffff00ff,
    .caption=caption,
    .captionc=captionc,
    .skip_fade_in=1,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  return 0;
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_password={
  .name="password",
  .objlen=sizeof(struct sprite_password),
  .init=_password_init,
  .update=_password_update,
  .get_context_action=_password_get_context_action,
  .context_action=_password_context_action,
  .give_item=_password_give_item,
};
