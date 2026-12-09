#include "game/kidnapped.h"

#define LABEL_LIMIT 3

struct system_extra {
  struct label {
    int texid;
    int x,y,w,h;
    int strix;
  } labelv[LABEL_LIMIT];
  int labelc;
  int labelp; // <0 if no focus
};

#define EXTRA ((struct system_extra*)(page->extra))

/* Cleanup.
 */
 
static void _system_del(struct page *page) {
  struct label *label=EXTRA->labelv;
  int i=EXTRA->labelc;
  for (;i-->0;label++) {
    egg_texture_del(label->texid);
  }
}

/* Lose focus.
 */
 
static void _system_unfocus(struct page *page) {
  EXTRA->labelp=-1;
}

/* Move cursor.
 */
 
static void _system_move(struct page *page,int dx,int dy) {
  if (dy) {
    EXTRA->labelp+=dy;
    if (EXTRA->labelp<0) EXTRA->labelp=0;
    else if (EXTRA->labelp>=EXTRA->labelc) EXTRA->labelp=EXTRA->labelc-1;
  } else if (dx<0) {
    modal_pause_focus_page_list(page->owner);
  } else if (EXTRA->labelp<0) {
    EXTRA->labelp=0;
  }
}

/* Warp home.
 */
 
static void system_warp_home(struct page *page) {
  if (g.game) {
    struct sprite **p=g.game->spritev;
    int i=g.game->spritec;
    for (;i-->0;p++) {
      struct sprite *sprite=*p;
      if (sprite->type==&sprite_type_chalkboard) {
        sprite->defunct=1;
      } else if (sprite->type==&sprite_type_hero) {
        sprite->x=g.game->startx;
        sprite->y=g.game->starty;
      }
    }
  }
  sfx(dialogue_begin);
  modal_pause_dismiss(page->owner);
}

/* Activate.
 */
 
static void _system_activate(struct page *page) {
  if ((EXTRA->labelp<0)||(EXTRA->labelp>=EXTRA->labelc)) return;
  switch (EXTRA->labelv[EXTRA->labelp].strix) {
    
    case 142: { // Warp home
        system_warp_home(page);
      } break;
      
    case 143: { // Main menu
        page->owner->defunct=1;
        modal_spawn(&modal_type_hello,0,0);
      } break;
      
    case 144: { // Quit
        egg_terminate(0);
      } break;
  }
}

/* Update.
 */
 
static void _system_update(struct page *page,double elapsed) {
}

/* Render.
 */
 
static void _system_render(struct page *page,int x,int y,int w,int h) {
  struct label *label=EXTRA->labelv;
  int i=EXTRA->labelc;
  for (;i-->0;label++) {
    graf_set_input(&g.graf,label->texid);
    graf_decal(&g.graf,x+label->x,y+label->y,0,0,label->w,label->h);
  }
  if ((EXTRA->labelp>=0)&&(EXTRA->labelp<EXTRA->labelc)) {
    label=EXTRA->labelv+EXTRA->labelp;
    graf_set_image(&g.graf,RID_image_sprites);
    graf_tile(&g.graf,x+label->x-10,y+label->y+(label->h>>1),0x2a,0);
  }
}

/* Add label.
 */
 
static struct label *system_add_label(struct page *page,int strix,uint32_t color) {
  if (EXTRA->labelc>=LABEL_LIMIT) return 0;
  struct label *label=EXTRA->labelv+EXTRA->labelc++;
  label->strix=strix;
  const char *src;
  int srcc=text_get_string(&src,1,strix);
  label->texid=font_render_to_texture(0,g.font,src,srcc,FBW,FBH,color);
  egg_texture_get_size(&label->w,&label->h,label->texid);
  return label;
}

/* Init.
 */
 
int page_system_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x3b;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct system_extra)))) return -1;
  EXTRA->labelp=-1;
  
  struct label *label;
  if (label=system_add_label(page,142,0x000000ff)) {
    label->x=40;
    label->y=20;
  }
  if (label=system_add_label(page,143,0x000000ff)) {
    label->x=40;
    label->y=29;
  }
  if (label=system_add_label(page,144,0x000000ff)) {
    label->x=40;
    label->y=38;
  }
  
  page->del=_system_del;
  page->unfocus=_system_unfocus;
  page->move=_system_move;
  page->activate=_system_activate;
  page->update=_system_update;
  page->render=_system_render;
  return 0;
}
