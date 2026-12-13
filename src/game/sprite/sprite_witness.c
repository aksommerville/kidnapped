/* sprite_witness.c
 */
 
#include "game/kidnapped.h"

struct sprite_witness {
  struct sprite hdr;
  int suspectid;
  int variation;
  int entangled;
  int elsewhere_tree; // spriteid of a tree sprite
  double elsewhere_time; // Compare to game->playtime, must be in the future.
  int kill_if_offscreen; // For Elsewhere, the one that gets spawned by the tree.
  uint8_t nun_tileid; // Nun if nonzero, or none if zero.
  double writeclock; // For nun animation.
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

  // Face the hero.
  if (sprite->game->hero) {
    double dx=sprite->game->hero->x-sprite->x;
    if (dx<-0.500) sprite->xform=EGG_XFORM_XREV;
    else if (dx>0.500) sprite->xform=0;
  }
  
  // For an Elsewhere witness at his rendez-vous point, kill me the moment we go offscreen.
  if (SPRITE->kill_if_offscreen) {
    double caml=(double)sprite->game->camera.x/(double)NS_sys_tilesize;
    double camt=(double)sprite->game->camera.y/(double)NS_sys_tilesize;
    if ((sprite->x<caml)||(sprite->x>caml+NS_sys_mapw)||(sprite->y<camt)||(sprite->y>camt+NS_sys_maph)) {
      sprite->defunct=1;
    }
  }
  
  if (SPRITE->writeclock>0.0) SPRITE->writeclock-=elapsed;
}

/* Generate text describing the rendez-vous, and present it in a modal.
 */
 
static void witness_describe_rendezvous(struct sprite *sprite,struct sprite *tree,const char *fruit,int fruitc,double when) {
  
  char timestr[16];
  int timestrc=0;
  int sec=(int)when;
  if (sec<0) sec=0;
  int min=sec/60;
  sec%=60;
  if (min>99) { // If you've been playing for an hour and a half and still haven't solved this puzzle, it gets much harder.
    min=sec=99;
  }
  if (min>=10) timestr[timestrc++]='0'+min/10;
  timestr[timestrc++]='0'+min%10;
  timestr[timestrc++]=':';
  timestr[timestrc++]='0'+sec/10;
  timestr[timestrc++]='0'+sec%10;
  
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  const char *name=0;
  int namec=0;
  if (suspect) {
    namec=text_get_string(&name,1,suspect->name);
    suspect->visited=1; // This surely counts as a visit.
  }
  
  int tmpl_strix=135+(sprite->spriteid&1); // Two equivalent options, but always use the same one per sprite.
  
  struct text_insertion insv[]={
    {.mode='s',.s={.v=fruit,.c=fruitc}},
    {.mode='s',.s={.v=timestr,.c=timestrc}},
  };
  char msg[256];
  int msgc=text_format_res(msg,sizeof(msg),1,tmpl_strix,insv,sizeof(insv)/sizeof(insv[0]));
  if ((msgc<0)||(msgc>sizeof(msg))) msgc=0;
  
  struct modal_args_dialogue args={
    .text=msg,
    .textc=msgc,
    .fgcolor=0xffffffff,
    .bgcolor=0x000000ff,
    .speaker=sprite,
    .caption=name,
    .captionc=namec,
    .captioncolor=0xffff00ff,
    .skip_fade_in=0,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  
  game_record_clue(sprite->game,msg,msgc,sprite->spriteid);
}

/* What proportion of suspects are crossed out? Strictly 0..1
 */
 
static double normalize_crossout_count(struct game *game) {
  int coc=0;
  if (game->whodun->suspectc<1) return 0.0; // wha?
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) if (suspect->crossout) coc++;
  return (double)coc/(double)game->whodun->suspectc;
}

/* Talk to an unsatisfied Elsewhere witness.
 * Arrange the rendezvous if we haven't yet, or if it expired.
 * Returns 1 if we produced the dialogue or 0 to fall thru.
 */
 
static int witness_elsewhere(struct sprite *sprite,struct whodun_suspect *suspect) {

  /* Need a fresh rendez-vous.
   */
  if (!SPRITE->elsewhere_tree||(SPRITE->elsewhere_time<=sprite->game->playtime)) {
    #define TREE_LIMIT 20
    struct sprite *treev[TREE_LIMIT];
    int treec=0;
    struct sprite **otherp=sprite->game->spritev;
    int otheri=sprite->game->spritec;
    for (;otheri-->0;otherp++) {
      struct sprite *other=*otherp;
      if (other->defunct) continue;
      if (other->type!=&sprite_type_tree) continue;
      double dx=other->x-sprite->x; if (dx<0.0) dx=-dx;
      double dy=other->y-sprite->y; if (dy<0.0) dy=-dy;
      double md=dx+dy;
      if (md<30.0) continue; // Only rendez-vous at trees at least 30 meters away, by Manhattan distance. ie a different screen.
      if (sprite_tree_get_rendezvous_spriteid(other)) continue; // Unlikely, but if another witness is already using it, find another.
      treev[treec++]=other;
      if (treec>=TREE_LIMIT) break;
    }
    #undef TREE_LIMIT
    if (treec>=1) {
      /* Pick one tree at random from the list.
       * Pick a time in the future.
       * The more suspects you've crossed off, the nearer nearer the range for time.
       * Reasoning that if you're almost done with the puzzle, you've nothing to do between now and then.
       */
      struct sprite *tree=treev[rand()%treec];
      SPRITE->elsewhere_tree=tree->spriteid;
      double completion=normalize_crossout_count(sprite->game);
      double mintime=40.0*(1.0-completion)+20.0*completion;
      double addtime=40.0*(1.0-completion)+20.0*completion;
      SPRITE->elsewhere_time=sprite->game->playtime+mintime+((rand()&0xffff)*addtime)/65535.0;
      sprite_tree_set_rendezvous(tree,sprite->spriteid,SPRITE->elsewhere_time);
    }
  }
  
  /* Do have have a rendez-vous planned?
   * If so, discuss it and return 1.
   */
  if (SPRITE->elsewhere_tree&&(SPRITE->elsewhere_time>sprite->game->playtime)) {
    struct sprite *tree=sprite_by_id(sprite->game,SPRITE->elsewhere_tree);
    const char *fruit=0;
    int fruitc=sprite_tree_get_fruit_name(&fruit,tree);
    if (fruitc>0) {
      witness_describe_rendezvous(sprite,tree,fruit,fruitc,SPRITE->elsewhere_time);
      return 1;
    }
  }

  /* Couldn't arrange it.
   * Oh well, nix the trick and revert to a plain witness.
   * This is certainly possible, in unusual RNG cases. But I didn't see it once in several dozen runs.
   */
  suspect->trick=0;
  return 0;
}

/* Talk.
 */
 
static void witness_talk(struct sprite *sprite,struct sprite *hero,int skip_fade_in) {
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (!suspect) return;
  
  if (!suspect->satisfied&&(suspect->trick==TRICK_ELSEWHERE)) {
    if (SPRITE->kill_if_offscreen) {
      // I'm the guy by the tree. Proceed with my clue. And next time they talk to me at home, I'll just talk.
      suspect->satisfied=1;
    } else {
      // Pick a tree and time if we don't have one right now.
      // If we fail to locate one, nix the trick and fall thru.
      if (witness_elsewhere(sprite,suspect)) return;
    }
  }
  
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
  
  /* Nuns have taken a vow of silence, so their rejection message is in the third person; they're not the ones saying it.
   * The Lord is saying it.
   * Also they've taken a vow of poverty, so it's always rejection here.
   */
  if (suspect->trick==TRICK_SILENCE) {
    const char *text;
    int textc=text_get_string(&text,1,154); // Tempteth not my nuns!
    struct modal_args_dialogue args={
      .text=text,
      .textc=textc,
      .bgcolor=0x000000ff,
      .fgcolor=0xffffffff,
      .skip_fade_in=1,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    return 0;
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

  // Nun tiles are in the main tilesheet.
  if (SPRITE->nun_tileid) {
    uint8_t tileid=SPRITE->nun_tileid;
    if (SPRITE->writeclock>0.0) {
      if (((int)(SPRITE->writeclock*5.000))&1) tileid+=0x20;
      else tileid+=0x10;
    }
    graf_tile(&g.graf,x,y,tileid,sprite->xform);
    return;
  }
  
  // Quantum-entangled sprites draw the odd or even rows, as 8 decals.
  if (SPRITE->entangled) {
    int variation=SPRITE->variation;
    if ((g.framec&0x1f)<7) variation=variation?0:1;
    int yi=8;
    int srcx=(sprite->tileid&0x0f)*NS_sys_tilesize;
    int srcy=(sprite->tileid>>4)*NS_sys_tilesize;
    int dstx=x-(NS_sys_tilesize>>1);
    int dsty=y-(NS_sys_tilesize>>1);
    int srcy0=srcy,dsty0=dsty;
    if (variation) {
      srcy++;
      dsty++;
    }
    graf_set_input(&g.graf,sprite->game->whodun->texid);
    for (;yi-->0;srcy+=2,dsty+=2) {
      graf_decal(&g.graf,dstx,dsty,srcx,srcy,NS_sys_tilesize,1);
    }
    graf_set_image(&g.graf,RID_image_sprites);
    return;
  }

  // Most witnesses: Simple tile from the whodun's tilesheet.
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

/* Clone me for the rendez-vous.
 */
 
struct sprite *sprite_witness_clone(struct sprite *sprite,double x,double y) {
  if (!sprite||(sprite->type!=&sprite_type_witness)) return 0;
  
  // If the position is offscreen, don't bother.
  double caml=(double)sprite->game->camera.x/(double)NS_sys_tilesize;
  double camt=(double)sprite->game->camera.y/(double)NS_sys_tilesize;
  if ((x<caml)||(x>caml+NS_sys_mapw)) return 0;
  if ((y<camt)||(y>camt+NS_sys_maph)) return 0;
  
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (!suspect) return 0;
  if (suspect->trick!=TRICK_ELSEWHERE) return 0; // Not an elsewhere witness. Fishy. Get out.
  
  uint8_t arg[4]={suspect->suspectid>>8,suspect->suspectid,0,0};
  struct sprite *clone=sprite_spawn(sprite->game,x,y,RID_sprite_witness,arg,0,0,0);
  if (!clone) return 0;
  struct sprite_witness *CLONE=(struct sprite_witness*)clone;
  CLONE->kill_if_offscreen=1;
  
  // It's actually very likely that the hero is standing in our clone zone.
  sprite_force_legal_position(clone);
  if (clone->defunct) return 0;
  
  return clone;
}

/* Canonical spriteid.
 */

int sprite_witness_get_canonical_spriteid(struct sprite *sprite) {
  if (!sprite) return 0;
  if (sprite->type==&sprite_type_witness) {
    if (SPRITE->kill_if_offscreen) { // I'm the rendez-vous end of an Elsewhere pair.
      struct sprite **otherp=sprite->game->spritev;
      int otheri=sprite->game->spritec;
      for (;otheri-->0;otherp++) {
        struct sprite *other=*otherp;
        if (other==sprite) continue;
        if (other->defunct) continue;
        if (other->type!=&sprite_type_witness) continue;
        struct sprite_witness *OTHER=(struct sprite_witness*)other;
        if (OTHER->suspectid==SPRITE->suspectid) return other->spriteid;
      }
    }
    // Quantum entanglement also creates an extra sprite, but we do want to record both of them separately.
  }
  return sprite->spriteid;
}

/* Turn into a nun.
 * The suspect is taken care of, we just need to set sprite things.
 */

void sprite_witness_nunnify(struct sprite *sprite,struct whodun_suspect *suspect) {
  if (!sprite||(sprite->type!=&sprite_type_witness)||!suspect) return;
  if (suspect->propv[PROP_BUILD]==BUILD_FAT) {
    SPRITE->nun_tileid=0x70;
  } else {
    SPRITE->nun_tileid=0x71;
  }
}

int sprite_witness_is_nun(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_witness)) return 0;
  return SPRITE->nun_tileid?1:0;
}

void sprite_witness_write_on_chalkboard(struct sprite *sprite,struct sprite *chalkboard) {
  if (!sprite||(sprite->type!=&sprite_type_witness)) return;
  SPRITE->writeclock=1.000;
  
  // Writing counts as a visit.
  // Once the player notices how nuns work, he's not likely to talk to the other ones.
  struct whodun_suspect *suspect=whodun_suspect_by_id(sprite->game->whodun,SPRITE->suspectid);
  if (suspect) {
    suspect->visited=1;
  }
}
