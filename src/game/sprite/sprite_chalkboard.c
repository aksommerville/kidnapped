#include "game/kidnapped.h"

struct sprite_chalkboard {
  struct sprite hdr;
  int suspectid; // Zero by default, or the guy that wrote on me.
  int writer_spriteid; // Who did the writing?
  uint8_t tileid0;
  double pushtime; // Timestamp at the last frame when I got pushed.
  int candidate_spriteid; // Nearby sprite that might be eligible to write on me.
  double rewrite_clock; // Counts down from when we start writing, until the tile should update. It reverts to blank briefly.
};

#define SPRITE ((struct sprite_chalkboard*)sprite)

/* Cleanup.
 */
 
static void _chalkboard_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _chalkboard_init(struct sprite *sprite) {
  SPRITE->tileid0=sprite->tileid;
  return 0;
}

/* If this named sprite exists, is a nun, and is reasonably close to me, let her write on me.
 */
 
static void chalkboard_maybe_get_wrote(struct sprite *sprite,int nun_spriteid) {
  struct sprite *nun=sprite_by_id(sprite->game,nun_spriteid);
  if (!sprite_witness_is_nun(nun)) return; // eg null
  double dx=nun->x-sprite->x;
  double dy=nun->y-sprite->y;
  double d2=dx*dx+dy*dy;
  if (d2>=1.25) return; // Too far away. We need to be pretty much adjacent.
  int suspectid=sprite_witness_get_suspectid(nun);
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,suspectid);
  if (!suspect) return; // oops?
  if (suspect->trick!=TRICK_SILENCE) return; // oops? Why does the witness think she's a nun? She's an imposter! Must be Whoopi Goldberg.
  if ((SPRITE->suspectid==suspectid)&&(SPRITE->writer_spriteid==nun_spriteid)) return; // Already got this message, don't trigger it again.
  sfx(chalkboard);
  SPRITE->suspectid=suspectid;
  SPRITE->writer_spriteid=nun->spriteid;
  sprite_witness_write_on_chalkboard(nun,sprite);
  sprite->tileid=SPRITE->tileid0;
  SPRITE->rewrite_clock=0.500;
}

/* Update.
 */
 
static void _chalkboard_update(struct sprite *sprite,double elapsed) {

  if (SPRITE->rewrite_clock>0.0) {
    SPRITE->rewrite_clock-=elapsed;
    if (SPRITE->rewrite_clock<=0.0) {
      sprite->tileid=SPRITE->tileid0+1;
    }
  }

  /* After a push ends, consider taking new text from a nun.
   */
  if (SPRITE->candidate_spriteid) {
    double time_since_push=sprite->game->playtime-SPRITE->pushtime;
    if (time_since_push>0.250) { // Much longer than a frame, but short enough to feel natural.
      chalkboard_maybe_get_wrote(sprite,SPRITE->candidate_spriteid);
      SPRITE->candidate_spriteid=0;
      SPRITE->pushtime=0.0;
    }
  }
}

/* Context action.
 */
 
static int _chalkboard_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return 113; // "Read"
}

static void _chalkboard_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  if (action==113) { // "Read"
    char msg[256];
    int msgc=0;
    if (SPRITE->suspectid&&sprite->game&&sprite->game->whodun) {
      struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
      if (suspect) {
        msgc=whodun_compose_text(msg,sizeof(msg),sprite->game->whodun,suspect,1,sprite->game);
        if ((msgc<0)||(msgc>sizeof(msg))) msgc=0;
        game_record_clue(sprite->game,msg,msgc,SPRITE->writer_spriteid);
      }
    }
    const char *myname;
    int mynamec=text_get_string(&myname,1,114);
    struct modal_args_dialogue args={
      .text=msg,
      .textc=msgc,
      .fgcolor=0xcbc5b5ff, // match the sprite
      .bgcolor=0x0f1411ff, // ''
      .speaker=sprite,
      .caption=myname,
      .captionc=mynamec,
      .captioncolor=0xffff00ff,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    //if (!msgc)sprite_chalkboard_set_suspectid(sprite,3,sprite->spriteid);//XXX get a message ...looking good
  }
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_chalkboard={
  .name="chalkboard",
  .objlen=sizeof(struct sprite_chalkboard),
  .del=_chalkboard_del,
  .init=_chalkboard_init,
  .update=_chalkboard_update,
  .get_context_action=_chalkboard_get_context_action,
  .context_action=_chalkboard_context_action,
};

/* Set my suspect, and therefore my message.
 */
 
void sprite_chalkboard_set_suspectid(struct sprite *sprite,int suspectid,int writer_spriteid) {
  if (!sprite||(sprite->type!=&sprite_type_chalkboard)) return;
  SPRITE->writer_spriteid=writer_spriteid;
  if (suspectid) {
    SPRITE->suspectid=suspectid;
    sprite->tileid=SPRITE->tileid0+1;
  } else if (SPRITE->suspectid) {
    SPRITE->suspectid=0;
    sprite->tileid=SPRITE->tileid0;
  }
}

/* Look for eligible writers nearby.
 * This is called by hero while she pushes me.
 */
 
void sprite_chalkboard_check_writers(struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_chalkboard)) return;
  SPRITE->pushtime=sprite->game->playtime;
  SPRITE->candidate_spriteid=0;
  double bestd2=999.999;
  struct sprite **otherp=sprite->game->spritev;
  int otheri=sprite->game->spritec;
  for (;otheri-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->defunct) continue;
    if (!sprite_witness_is_nun(other)) continue;
    double dx=other->x-sprite->x;
    double dy=other->y-sprite->y;
    double d2=dx*dx+dy*dy;
    if (d2>1.5) continue; // Must be very close.
    if (d2<bestd2) {
      bestd2=d2;
      SPRITE->candidate_spriteid=other->spriteid;
    }
  }
}
