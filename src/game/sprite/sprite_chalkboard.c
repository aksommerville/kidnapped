#include "game/kidnapped.h"

struct sprite_chalkboard {
  struct sprite hdr;
  int suspectid; // Zero by default, or the guy that wrote on me.
  int writer_spriteid; // Who did the writing?
  uint8_t tileid0;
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

/* Update.
 */
 
static void _chalkboard_update(struct sprite *sprite,double elapsed) {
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
