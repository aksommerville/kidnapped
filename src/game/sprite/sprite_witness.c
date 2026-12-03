/* sprite_witness.c
 */
 
#include "game/kidnapped.h"

struct sprite_witness {
  struct sprite hdr;
  int suspectid;
};

#define SPRITE ((struct sprite_witness*)sprite)

/* Cleanup.
 */
 
static void _witness_del(struct sprite *sprite) {
}

/* Init.
 */
 
static int _witness_init(struct sprite *sprite) {
  SPRITE->suspectid=(sprite->argv[0]<<8)|sprite->argv[1];
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (!suspect) return -1;
  sprite->tileid=suspect->tileid;
  return 0;
}

/* Update.
 */
 
static void _witness_update(struct sprite *sprite,double elapsed) {
  if (sprite->game->hero) {
    double dx=sprite->game->hero->x-sprite->x;
    if (dx<-0.500) sprite->xform=EGG_XFORM_XREV;
    else if (dx>0.500) sprite->xform=0;
  }
}

/* Talk.
 */
 
static void witness_talk(struct sprite *sprite,struct sprite *hero) {
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (!suspect) return;
  begin_witness_dialogue(sprite->game,suspect,sprite);
  /*
int begin_witness_dialogue(struct game *game,struct whodun_suspect *suspect,struct sprite *witness);
  int variation=0;//TODO
  char msg[256];
  int msgc=whodun_compose_text(
    msg,sizeof(msg),
    sprite->game->whodun,
    suspect,
    variation,
    sprite->game
  );
  if ((msgc<0)||(msgc>sizeof(msg))) return; // sic "<0", zero itself is a perfectly legal message.
  //TODO modal
  fprintf(stderr,"THUS SPAKE YE WITNESSE: %.*s\n",msgc,msg);
  */
}

/* Context action.
 */
 
static int _witness_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return 92; // Always "Talk"
}

static void _witness_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  switch (action) {
    case 92: witness_talk(sprite,hero); break;
    default: {
        // (action) might name some inventory, for the bribe gag.
      }
  }
}

/* Render.
 */
 
static void _witness_render(struct sprite *sprite,int x,int y) {
  graf_set_input(&g.graf,sprite->game->whodun->texid);
  graf_tile(&g.graf,x,y,sprite->tileid,sprite->xform);
  graf_set_image(&g.graf,RID_image_sprites);
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_witness={
  .name="witness",
  .objlen=sizeof(struct sprite_witness),
  .del=_witness_del,
  .init=_witness_init,
  .update=_witness_update,
  .get_context_action=_witness_get_context_action,
  .context_action=_witness_context_action,
  .render=_witness_render,
};
