#include "game/kidnapped.h"

struct sprite_dialogue {
  struct sprite hdr;
  int strix;
  int face_hero;
  int action; // 92=talk, 113=read
  const char *name;
  int namec;
  const char *text;
  int textc;
};

#define SPRITE ((struct sprite_dialogue*)sprite)

static int _dialogue_init(struct sprite *sprite) {
  SPRITE->strix=(sprite->argv[0]<<8)|sprite->argv[1];
  SPRITE->face_hero=sprite->argv[2];
  SPRITE->action=sprite->argv[3];
  if (!SPRITE->action) SPRITE->action=92;
  
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,sprite->res,sprite->resc)>=0) {
    struct cmdlist_entry cmd;
    while (cmdlist_reader_next(&cmd,&reader)>0) {
      switch (cmd.opcode) {
        case CMD_sprite_name: {
            SPRITE->name=(char*)cmd.arg;
            SPRITE->namec=cmd.argc;
          } break;
        case CMD_sprite_clue: if (!SPRITE->strix) {
            SPRITE->text=(char*)cmd.arg;
            SPRITE->textc=cmd.argc;
          } break;
        case CMD_sprite_face_hero: SPRITE->face_hero=1; break;
      }
    }
  }
  
  return 0;
}

static void _dialogue_update(struct sprite *sprite,double elapsed) {
  if (SPRITE->face_hero&&sprite->game->hero) {
    double dx=sprite->game->hero->x-sprite->x;
    if (dx<-0.5) sprite->xform=EGG_XFORM_XREV;
    else sprite->xform=0;
  }
}

static int _dialogue_get_context_action(struct sprite *sprite,struct sprite *hero) {
  return SPRITE->action;
}

static void _dialogue_context_action(struct sprite *sprite,int action,struct sprite *hero) {
  if (action==SPRITE->action) {
    const char *msg=SPRITE->text;
    int msgc=SPRITE->textc;
    if (SPRITE->strix) msgc=text_get_string(&msg,1,SPRITE->strix);
    struct modal_args_dialogue args={
      .text=msg,
      .textc=msgc,
      .fgcolor=0xffffffff,
      .bgcolor=0x000000ff,
      .speaker=sprite,
      .caption=SPRITE->name,
      .captionc=SPRITE->namec,
      .captioncolor=0xffff00ff,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    if (!modal) return;
  }
}

const struct sprite_type sprite_type_dialogue={
  .name="dialogue",
  .objlen=sizeof(struct sprite_dialogue),
  .init=_dialogue_init,
  .update=_dialogue_update,
  .get_context_action=_dialogue_get_context_action,
  .context_action=_dialogue_context_action,
};
