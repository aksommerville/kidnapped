#include "game/kidnapped.h"

#define LABEL_LIMIT 3

struct accuse_extra {
  struct label {
    int texid,w,h;
    int x,y; // Relative to the page.
    uint8_t icon;
  } labelv[LABEL_LIMIT];
  int labelc;
  int suspectid;
};

#define EXTRA ((struct accuse_extra*)page->extra)

/* Cleanup.
 */
 
static void _accuse_del(struct page *page) {
  if (page->extra) {
    struct label *label=EXTRA->labelv;
    int i=EXTRA->labelc;
    for (;i-->0;label++) {
      egg_texture_del(label->texid);
    }
    free(page->extra);
  }
}

/* Activate.
 */
 
static void _accuse_activate(struct page *page) {
  if (!EXTRA->suspectid) return;
  struct whodun_suspect *suspect=whodun_suspect_by_id(g.game->whodun,EXTRA->suspectid);
  if (!suspect) return;
  fprintf(stderr,"%s:%d:TODO: Begin a long chain of increasingly desparate 'are you sure' modals. For now, proceed directly with the arrest...\n",__FILE__,__LINE__);//TODO
  if (suspect->suspectid==g.game->whodun->culprit) {//XXX The actual reporting etc will be done by modal_gameover
    fprintf(stderr,"!!! CONGRATULATIONS !!! You caught the kidnapper.\n");
  } else {
    const char *genderstring=(suspect->propv[PROP_GENDER]==GENDER_MALE)?"man":"woman";
    const char *name=0;
    int namec=text_get_string(&name,1,suspect->name);
    fprintf(stderr,"!!! INCORRECT !!! You sent an innocent %s, %.*s, to prison!\n",genderstring,namec,name);
  }
  modals_drop_all();
  struct modal_args_gameover args={
    .suspectid_arrested=suspect->suspectid,
  };
  struct modal *modal=modal_spawn(&modal_type_gameover,&args,sizeof(args));
}

/* Unfocus.
 */
 
static void _accuse_unfocus(struct page *page) {
}

/* Update.
 */
 
static void _accuse_update(struct page *page,double elapsed) {
}

/* Render.
 */
 
static void _accuse_render(struct page *page,int x,int y,int w,int h) {

  // First the labels, text only.
  int have_icon=0;
  struct label *label=EXTRA->labelv;
  int i=EXTRA->labelc;
  for (;i-->0;label++) {
    graf_set_input(&g.graf,label->texid);
    graf_decal(&g.graf,x+label->x,y+label->y,0,0,label->w,label->h);
    if (label->icon) have_icon=1;
  }
  
  // Then if any label has an icon, draw them.
  if (have_icon) {
    graf_set_image(&g.graf,RID_image_sprites);
    for (label=EXTRA->labelv,i=EXTRA->labelc;i-->0;label++) {
      if (!label->icon) continue;
      graf_tile(&g.graf,x+label->x-12,y+label->y+(label->h>>1),label->icon,0);
    }
  }
}

/* Add one label.
 * These can get the suspect's name. Zero if not applicable.
 * (icon,x,y) default to zero.
 */
 
static struct label *accuse_add_label(struct page *page,int strix,int suspect_name_strix) {
  if (EXTRA->labelc>=LABEL_LIMIT) return 0;
  struct label *label=EXTRA->labelv+EXTRA->labelc++;
  
  struct text_insertion insv[]={
    {.mode='r',.r={.rid=1,.strix=suspect_name_strix}},
  };
  char text[256];
  int textc=text_format_res(text,sizeof(text),1,strix,insv,sizeof(insv)/sizeof(insv[0]));
  if ((textc<0)||(textc>sizeof(text))) textc=0;
  label->texid=font_render_to_texture(0,g.font,text,textc,NS_sys_tilesize*12,FBH,0x000000ff);
  egg_texture_get_size(&label->w,&label->h,label->texid);
  
  return label;
}

/* Generate labels.
 * Also resets (suspectid).
 */
 
static int accuse_generate_labels(struct page *page) {
  struct label *label;
  EXTRA->suspectid=0;
  
  struct whodun_suspect *suspect=game_get_fingered_suspect(g.game);
  if (suspect&&suspect->visited) { // If you haven't talked to him, pretend he's not there.
    EXTRA->suspectid=suspect->suspectid;
    if (!(label=accuse_add_label(page,102,suspect->name))) return -1; // "Press your button to arrest"
    if (suspect->crossout) { // "But you crossed him out!"
      if (!(label=accuse_add_label(page,104,suspect->name))) return -1;
      label->icon=0x26;
    }
    if (whodun_count_unvisited_suspects(g.game->whodun)) { // "There are some you haven't seen!"
      if (!(label=accuse_add_label(page,103,suspect->name))) return -1;
      label->icon=0x26;
    }
  } else {
    if (!(label=accuse_add_label(page,101,0))) return -1; // "Come back when ready"
  }
  
  /* Center labels horizontally based on the widest.
   * They all align against a common left, but the aggregate is centered.
   * No affordance for icons; they are supposed to look tacked-on.
   * Vertically, work top-down with space between each.
   */
  int widest=0;
  int i=EXTRA->labelc;
  for (label=EXTRA->labelv;i-->0;label++) {
    if (label->w>widest) widest=label->w;
  }
  int x0=((NS_sys_tilesize*14)>>1)-(widest>>1);
  int y=20;
  for (i=EXTRA->labelc,label=EXTRA->labelv;i-->0;label++) {
    label->x=x0;
    label->y=y;
    y+=label->h;
    y+=10;
  }
  
  return 0;
}

/* Focus.
 * Rebuild the label list every time we gain focus.
 * Two reasons: (1) it's expensive, so it's better not to do when the page isn't even viewed.
 * And (2) the set of crossed-out suspects can change during one pause session.
 */
 
static void _accuse_focus(struct page *page) {
  while (EXTRA->labelc>0) {
    struct label *label=EXTRA->labelv+(--(EXTRA->labelc));
    egg_texture_del(label->texid);
  }
  accuse_generate_labels(page);
}

/* Init.
 */
 
int page_accuse_init(struct page *page,struct modal *owner) {
  if (!g.game||!g.game->whodun) return -1;
  page->title_tileid=0x4b;
  page->owner=owner;
  if (!(page->extra=calloc(1,sizeof(struct accuse_extra)))) return -1;
  
  page->del=_accuse_del;
  page->activate=_accuse_activate;
  page->unfocus=_accuse_unfocus;
  page->focus=_accuse_focus;
  page->update=_accuse_update;
  page->render=_accuse_render;
  return 0;
}
