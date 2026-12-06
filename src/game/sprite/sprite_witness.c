/* sprite_witness.c
 */
 
#include "game/kidnapped.h"

struct sprite_witness {
  struct sprite hdr;
  int suspectid;
  int variation;
  int entangled;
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
 
static void witness_talk(struct sprite *sprite,struct sprite *hero,int skip_fade_in) {
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (!suspect) return;
  begin_witness_dialogue(sprite->game,suspect,sprite,skip_fade_in,SPRITE->variation);
}

/* Context action.
 */
 
static int _witness_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return 92; // Always "Talk"
}

static void _witness_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  switch (action) {
    case 92: witness_talk(sprite,hero,0); break;
    default: {
        // (action) might name some inventory, for the bribe gag.
      }
  }
}

static int _witness_give_item(struct sprite *sprite,int spriteid) {

  const char *caption=0;
  int captionc=0;
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (suspect) {
    captionc=text_get_string(&caption,1,suspect->name);
  }
  
  if (!suspect->satisfied&&(suspect->trick==TRICK_BRIBE)&&(spriteid==suspect->trick_qual)) {
    suspect->satisfied=1;
    witness_talk(sprite,sprite->game->hero,1);
    return 1;
  }
  
  const char *text;
  int textc=text_get_string(&text,1,115); // I don't want.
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

/* Render.
 */
 
static void _witness_render(struct sprite *sprite,int x,int y) {
  if (SPRITE->entangled) graf_set_alpha(&g.graf,0x60);
  graf_set_input(&g.graf,sprite->game->whodun->texid);
  graf_tile(&g.graf,x,y,sprite->tileid,sprite->xform);
  graf_set_image(&g.graf,RID_image_sprites);
  if (SPRITE->entangled) graf_set_alpha(&g.graf,0xff);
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
  .give_item=_witness_give_item,
  .render=_witness_render,
};

/* Public accessors.
 */
 
int sprite_witness_get_suspectid(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_witness)) return 0;
  return SPRITE->suspectid;
}

struct sprite *sprite_witness_by_suspectid(struct game *game,int suspectid) {
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->defunct) continue;
    if (sprite->type!=&sprite_type_witness) continue;
    if (SPRITE->suspectid!=suspectid) continue;
    return sprite;
  }
  return 0;
}

void sprite_witness_set_variation(struct sprite *sprite,int variation) {
  if (!sprite||(sprite->type!=&sprite_type_witness)) return;
  SPRITE->variation=variation;
  
  // Also take this opportunity to check for quantum-entanglement.
  // It won't exist during construction. But I'd rather not poll it every render.
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (suspect&&(suspect->trick==TRICK_ENTANGLED)) {
    SPRITE->entangled=1;
  } else {
    SPRITE->entangled=0;
  }
}
