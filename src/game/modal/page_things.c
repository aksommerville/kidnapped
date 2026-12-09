#include "game/kidnapped.h"

#define COLC 4
#define ROWC 5

struct things_extra {
  int selx,sely;
  
  // These three are applicable during the modal callback:
  int thingp_focus;
  int spriteid_focus;
  int spriteid_recipient;
};

#define EXTRA ((struct things_extra*)(page->extra))

/* Cleanup.
 */
 
static void _things_del(struct page *page) {
  if (page->extra) {
    free(page->extra);
  }
}

/* Lose focus.
 */
 
static void _things_unfocus(struct page *page) {
  EXTRA->selx=-1;
  EXTRA->sely=0;
}

/* Move cursor.
 */
 
static void _things_move(struct page *page,int dx,int dy) {
  int nx=EXTRA->selx+dx;
  if (nx<0) {
    modal_pause_focus_page_list(page->owner);
    return;
  }
  if (nx>=COLC) return;
  int ny=EXTRA->sely+dy;
  if ((ny<0)||(ny>=ROWC)) return;
  EXTRA->selx=nx;
  EXTRA->sely=ny;
}

/* Thing was just eaten.
 * There is never a reason to eat things, we're just not that kind of game.
 * But it's a great opportunity to say something funny.
 */
 
static void describe_thing_consumption(struct page *page,int spriteid) {
  const void *serial;
  int serialc=res_get(&serial,EGG_TID_sprite,spriteid);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)>=0) {
    struct cmdlist_entry entry;
    while (cmdlist_reader_next(&entry,&reader)>0) {
      if (entry.opcode==CMD_sprite_eat) {
        struct modal_args_dialogue args={
          .text=(char*)entry.arg,
          .textc=entry.argc,
          .fgcolor=0xffffffff,
          .bgcolor=0x000000ff,
          .skip_fade_in=1,
        };
        struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
        return;
      }
    }
  }
  fprintf(stderr,"no eating text for sprite:%d\n",spriteid);
}

/* Modal callback.
 */
 
static int is_giveable(struct sprite *sprite,void *userdata) {
  //if (sprite->type==&sprite_type_witness) return 1;
  if (sprite->type->give_item) return 1;
  return 0;
}

static void things_cb_activate(struct modal *modal,int strix) {
  struct page *page=modal_enum_get_userdata(modal);
  if (!page) return;
  switch (strix) {
    case 116: { // Drop
        game_thingv_remove(g.game,EXTRA->spriteid_focus);
      } break;
    case 117: { // Eat
        game_thingv_remove(g.game,EXTRA->spriteid_focus);
        describe_thing_consumption(page,EXTRA->spriteid_focus);
      } break;
    case 118: { // Give
        struct sprite *recipient=sprite_by_id(g.game,EXTRA->spriteid_recipient);
        if (!recipient) return; // oops
        if (!recipient->type->give_item) return; // oops
        int err=recipient->type->give_item(recipient,EXTRA->spriteid_focus);
        if (err>0) {
          game_thingv_remove(g.game,EXTRA->spriteid_focus);
          page->owner->defunct=1; // Debatable: Dismiss the pause menu instantly when they accept it.
        }
      } break;
  }
}

/* Activate.
 */
 
static void _things_activate(struct page *page) {
  int thingp=-1;
  if (g.game&&(EXTRA->selx>=0)&&(EXTRA->selx<COLC)&&(EXTRA->sely>=0)&&(EXTRA->sely<ROWC)) {
    thingp=EXTRA->sely*COLC+EXTRA->selx;
    if (thingp>=g.game->thingc) thingp=-1;
  }
  if (thingp<0) {
    return;
  }
  EXTRA->thingp_focus=thingp;
  EXTRA->spriteid_focus=g.game->thingv[thingp];
  EXTRA->spriteid_recipient=0;
  struct sprite *recipient=game_get_fingered_sprite(g.game,is_giveable,0);
  if (recipient) {
    EXTRA->spriteid_recipient=recipient->spriteid;
  }
  
  struct modal_args_enum args={
    .cb=things_cb_activate,
    .userdata=page,
  };
  struct modal *modal=modal_spawn(&modal_type_enum,&args,sizeof(args));
  if (!modal) return;
  modal_enum_add_option(modal,116,1); // Drop
  modal_enum_add_option(modal,117,1); // Eat
  modal_enum_add_option(modal,118,recipient?1:0); // Give
}

/* Update.
 */
 
static void _things_update(struct page *page,double elapsed) {
  //TODO
}

/* Render.
 */
 
static void _things_render(struct page *page,int x,int y,int w,int h) {
  const int spacing=30;
  int x0=x+(w>>1)-((spacing*COLC)>>1)+(NS_sys_tilesize>>1);
  int y0=y+(NS_sys_tilesize>>1)+10;
  graf_set_image(&g.graf,RID_image_sprites);
  if ((EXTRA->selx>=0)&&(EXTRA->selx<COLC)&&(EXTRA->sely>=0)&&(EXTRA->sely<ROWC)) {
    graf_tile(&g.graf,x0+EXTRA->selx*spacing,y0+EXTRA->sely*spacing,0x29,0);
  }
  if (!g.game) return;
  int i=0;
  for (;i<g.game->thingc;i++) {
    int col=i%COLC;
    int row=i/COLC;
    uint8_t tileid=tileid_for_spriteid(g.game->thingv[i]);
    graf_tile(&g.graf,x0+col*spacing,y0+row*spacing,tileid,0);
  }
}

/* Init.
 */
 
int page_things_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x39;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct things_extra)))) return -1;
  EXTRA->selx=-1;
  EXTRA->sely=0;
  
  page->del=_things_del;
  page->unfocus=_things_unfocus;
  page->move=_things_move;
  page->activate=_things_activate;
  page->update=_things_update;
  page->render=_things_render;
  return 0;
}
